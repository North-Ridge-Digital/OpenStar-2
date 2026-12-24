#include "videlicet/image_link.hpp"
#include <iostream>
#include <stdexcept>
#include <string>

using namespace videlicet;
namespace link=runtime::image_link;

namespace {
void require(bool ok,const std::string& message) {if(!ok) throw std::runtime_error(message);}
std::size_t add(scene::Scene& s,std::string name,std::optional<std::size_t> parent,std::string image={}) {
    scene::Container c;c.name=std::move(name);c.parent=parent;
    if(!image.empty()) {c.texture_refs={std::move(image)};c.texture_state.emplace();}
    const auto index=s.containers.size();
    s.containers.push_back(std::move(c));
    if(parent) s.containers[*parent].children.push_back(index);else s.roots.push_back(index);
    return index;
}
scene::FunctionPlugin image_link(std::size_t container,std::vector<std::string> links) {
    scene::FunctionPlugin p;p.name="ImageLink";p.container=container;p.stored_flag=1;
    links.resize(10);
    for(std::size_t i=0;i<10;++i) {
        scene::PluginParameter value;value.name="container_"+std::to_string(i+1);value.type=16;value.value=links[i];
        p.parameters.push_back(std::move(value));
    }
    return p;
}
// Back.peak (domesticSD/Enhanced/LOT8/Back): DataImage drives back-image's
// texture; ImageLink on back-image names "T0/1/1/2/1", its child, whose
// Magnify-blurred copy is drawn under the blur mask.
scene::Scene back_scene() {
    scene::Scene s;
    const auto top=add(s,"TopNode",std::nullopt);
    const auto back=add(s,"BACK-image",top);
    add(s,"blur-mask",back);
    const auto image=add(s,"back-image",back,"IMAGE*domesticSD/backgrounds/Enhanced//generic_generic_229");
    add(s,"child",image,"IMAGE*domesticSD/backgrounds/Enhanced//generic_generic_229");
    add(s,"no-texture",image);
    add(s,"other",top,"IMAGE*other");
    s.function_plugins.push_back(image_link(image,{"T0/1/1/2/1"}));
    return s;
}

void test_resolve() {
    runtime::Instance instance(back_scene());
    require(link::plugins(instance)==std::vector<std::size_t>{0},"stored container plugin");
    require(link::resolve_link(instance,3,"T0/1/1/2/1")==4,"saved T0 level path");
    require(!link::resolve_link(instance,3,"T1/1/1/2/1"),"T1: no geometry nesting modeled");
    require(!link::resolve_link(instance,3,"T0/1/1/9"),"missing level");
    require(!link::resolve_link(instance,3,""),"empty name");
    require(link::resolve_link(instance,3,"#6")==6,"#id");
    require(!link::resolve_link(instance,3,"#x"),"bad #id");
    // Names search below the plugin container only (search_for_container_name 65B470).
    require(link::resolve_link(instance,3,"child")==4,"name below the plugin container");
    require(link::resolve_link(instance,3,"$no-texture")==5,"leading $ trimmed");
    require(!link::resolve_link(instance,3,"other"),"names outside the plugin container's subtree are not found");
    require(link::resolve_link(instance,0,"other")==6,"subtree and following siblings");
    // A later level starts at the node found, not its children.
    require(link::resolve_link(instance,0,"back-image$no-texture")==5,"$ levels");
    require(link::resolve_link(instance,0,"back-image$back-image")==3,"a level may match the node it starts from");
}

void test_field() {
    runtime::Instance instance(back_scene());
    link::Session session(instance,0);
    // Equal images: no change, no redraw.
    require(!session.field(),"same image");
    require(session.links()[0]==4 && !session.links()[1],"links resolved on the first field");
    // DataImage replaces back-image's picture; the next field hands it to the child.
    instance.set_texture_image(3,"IMAGE*domesticSD/backgrounds/Enhanced//local_1");
    require(session.field(),"changed image copied");
    require(instance.texture_image(4)=="IMAGE*domesticSD/backgrounds/Enhanced//local_1","linked texture image");
    require(!session.field(),"idempotent");
    // A linked texture without an image is skipped (100011DC checks both ids).
    instance.set_texture_image(4,"");
    instance.set_texture_image(3,"IMAGE*x");
    require(!session.field() && instance.texture_image(4).empty(),"linked texture without image");
    // An empty local image does nothing.
    instance.set_texture_image(4,"IMAGE*y");
    instance.set_texture_image(3,"");
    require(!session.field() && instance.texture_image(4)=="IMAGE*y","no local image");
}

void test_reinitialize() {
    // Links are resolved once; a new value takes effect at Initialize or the
    // changed callback. (Authored values here; test_runtime_set covers a SET.)
    auto source=back_scene();
    auto& parameters=source.function_plugins[0].parameters;
    parameters[1].value=std::string("#5"); // no texture: invalid link
    parameters[2].value=std::string("#6");
    runtime::Instance instance(source);
    link::Session session(instance,0);
    session.initialize();
    require(session.links()[0]==4 && !session.links()[1] && session.links()[2]==6,"links");
    instance.set_texture_image(3,"IMAGE*w");
    require(session.field() && instance.texture_image(6)=="IMAGE*w" && instance.texture_image(4)=="IMAGE*w","both links");
    // A removed linked container is skipped.
    instance.delete_container(6,runtime::TreeDelete::all);
    instance.set_texture_image(3,"IMAGE*v");
    require(session.field() && instance.texture_image(4)=="IMAGE*v","removed link skipped");
}

void test_runtime_set() {
    // Plugin::Set_Parameter 6078F0 case 16 stores the text as given; the link changes at the
    // next initialisation (the changed callback), by name or "#id".
    runtime::Instance instance(back_scene());
    link::Session session(instance,0);
    session.initialize();
    require(session.links()[0]==4,"saved link");
    require(instance.function_container(0,"container_1")==std::optional<std::string>("T0/1/1/2/1"),"saved text served");
    require(!instance.function_string(0,"container_1"),"type 16 is not a 7/8 string");
    instance.set_function_container(0,"container_1","other");
    require(instance.function_container(0,"container_1")==std::optional<std::string>("other"),"SET stored verbatim");
    require(session.links()[0]==4,"no resolution before the callback");
    session.initialize();
    require(!session.links()[0],"name search starts below the plugin container: 'other' is not found");
    instance.set_function_container(0,"container_2","#6");
    instance.set_function_container(0,"container_1","child");
    session.initialize();
    require(session.links()[0]==4 && session.links()[1]==6,"name and #id links after SET");
    instance.set_texture_image(3,"IMAGE*u");
    require(session.field() && instance.texture_image(6)=="IMAGE*u","copied to the SET link");
    bool threw=false;
    try {instance.set_function_container(0,"no_such","x");} catch(const std::invalid_argument&) {threw=true;}
    require(threw,"undeclared container parameter");
}
}

int main() {
    try {
        test_resolve();
        test_field();
        test_reinitialize();
        test_runtime_set();
    } catch(const std::exception& e) {std::cerr<<"image_link_tests: "<<e.what()<<'\n';return 1;}
    std::cout<<"image_link_tests passed\n";
    return 0;
}
