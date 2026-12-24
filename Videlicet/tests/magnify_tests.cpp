#include "videlicet/magnify.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace videlicet;
namespace magnify=runtime::magnify;

namespace {
void require(bool ok,const std::string& message) {if(!ok) throw std::runtime_error(message);}
bool near(float a,float b) {return std::abs(a-b)<1e-6f;}
std::size_t add(scene::Scene& s,std::string name,std::optional<std::size_t> parent,std::string image={}) {
    scene::Container c;c.name=std::move(name);c.parent=parent;
    if(!image.empty()) {c.texture_refs={std::move(image)};c.texture_state.emplace();}
    const auto index=s.containers.size();
    s.containers.push_back(std::move(c));
    if(parent) s.containers[*parent].children.push_back(index);else s.roots.push_back(index);
    return index;
}
scene::FunctionPlugin magnifier(std::size_t container,float scale,std::uint32_t effect,float value,float alpha) {
    scene::FunctionPlugin p;p.name="Magnify";p.container=container;p.stored_flag=1;
    p.parameters={{"scale",1,scale},{"effect_type",5,effect},{"effect_value",1,value},{"alpha",1,alpha}};
    return p;
}
// Back.peak shape: back-image (texture) with the Magnify child (Rectangle, own texture, alpha).
scene::Scene scene_with(std::uint32_t effect,float value,float alpha) {
    scene::Scene s;
    const auto top=add(s,"top",std::nullopt);
    const auto parent=add(s,"back-image",top,"IMAGE*parent");
    auto& state=*s.containers[parent].texture_state;
    state.x=0.5f;state.y=-0.25f;state.scale_x=2;state.scale_y=3;state.rotation=30;state.quality=1;state.wrap=0x2900;
    const auto child=add(s,"child",parent,"IMAGE*child");
    s.containers[child].alpha_active=true;
    add(s,"orphan",std::nullopt,"IMAGE*x");
    s.function_plugins.push_back(magnifier(child,1,effect,value,alpha));
    s.function_plugins.push_back(magnifier(3,1,0,0,100)); // root container: no parent texture
    return s;
}

void test_first_field() {
    runtime::Instance instance(scene_with(1,40,100));
    require((magnify::plugins(instance)==std::vector<std::size_t>{0,1}),"plugins");
    instance.set_override(2,1,{20,10,0});
    instance.set_override(2,3,{2,4,1});
    magnify::Session session(instance,0);
    std::vector<std::string> log;
    session.field(&log);
    require(log.empty(),"no diagnostics: "+(log.empty()?std::string():log.front()));
    // TEXTURE::operator=: the parent's image and settings, quality 3.
    require(instance.texture_image(2)=="IMAGE*parent","parent image copied");
    const auto m=*instance.texture_mapping(2);
    require(m.quality==3 && instance.texture_quality(2)==3 && m.wrap==0x2900,"copied settings, quality 3");
    // k = scale / container scaling: kx 0.5, ky 0.25.
    require(near(m.scale_x,1.0f) && near(m.scale_y,0.75f),"map scale");
    require(near(m.x,-0.75f) && near(m.y,-0.3125f),"map position: -p*k/10 + parent*k");
    require(near(m.rotation,30),"rot z follows the parent");
    // Blur: effect type 0, resolution value 40 / 100.
    require(m.resolution_type==0 && near(m.resolution,0.4f),"blur resolution");
    require(instance.pose()[2].alpha && near(*instance.pose()[2].alpha,1.0f),"alpha 100 -> 1");
    // The container moves: the map position follows every field.
    instance.set_override(2,1,{40,10,0});
    session.field();
    require(near(instance.texture_mapping(2)->x,-1.75f),"per-field update");
}

void test_effects_and_alpha() {
    runtime::Instance instance(scene_with(2,25,50));
    magnify::Session session(instance,0);
    session.field();
    auto m=*instance.texture_mapping(2);
    require(m.resolution_type==1 && near(m.resolution,0.25f),"pixel: resolution type 1");
    require(near(*instance.pose()[2].alpha,0.5f),"alpha 50");
    instance.set_function_integer(0,"effect_type",0);
    session.field();
    m=*instance.texture_mapping(2);
    require(m.resolution_type==0 && near(m.resolution,0.0f),"no effect: value 0, type 0");
    instance.set_function_float(0,"alpha",150);
    session.field();
    require(near(*instance.pose()[2].alpha,1.0f),"alpha clamped to 1");
}

void test_no_parent_texture() {
    runtime::Instance instance(scene_with(1,40,100));
    magnify::Session session(instance,1);
    std::vector<std::string> log;
    session.field(&log);
    require(log.size()==1 && log[0].find("Texture needed on parent")!=std::string::npos,"error message");
    require(!instance.texture_mapping(3),"nothing changed");
}

void test_rebuild_recopies() {
    runtime::Instance instance(scene_with(1,40,100));
    magnify::Session session(instance,0);
    session.field();
    instance.set_texture_image(1,"IMAGE*new");
    session.field();
    require(instance.texture_image(2)=="IMAGE*parent","image copied only at init (ImageLink keeps it in sync)");
    session.rebuild();
    require(instance.texture_image(2)=="IMAGE*new","rebuild copies again");
}
}

int main() {
    try {
        test_first_field();
        test_effects_and_alpha();
        test_no_parent_texture();
        test_rebuild_recopies();
    } catch(const std::exception& e) {std::cerr<<"magnify_tests: "<<e.what()<<'\n';return 1;}
    std::cout<<"magnify_tests passed\n";
    return 0;
}
