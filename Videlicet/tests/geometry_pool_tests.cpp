#include "videlicet/geometry_pool.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/scene.hpp"

#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace videlicet;

namespace {
void require(bool ok,const std::string& message) {if(!ok) throw std::runtime_error(message);}

std::size_t add(scene::Scene& s,std::string name,std::optional<std::size_t> parent) {
    scene::Container c;c.name=std::move(name);c.parent=parent;
    const auto index=s.containers.size();
    s.containers.push_back(std::move(c));
    if(parent) s.containers[*parent].children.push_back(index);else s.roots.push_back(index);
    return index;
}
scene::Channel lane(std::uint8_t property,float t0,float v0,float t1,float v1) {
    scene::Channel c;c.property=property;
    scene::Keyframe a;a.time=t0;a.value={v0};scene::Keyframe b;b.time=t1;b.value={v1};
    c.keys={a,b};return c;
}

void test_group_geometry() {
    scene::Scene host;
    const auto top=add(host,"Top",std::nullopt);
    const auto icon=add(host,"skyIconCode",top);
    const auto sibling=add(host,"After",top);
    host.containers[icon].director_name="Looping";
    host.timelines.push_back({"Default",0,10});
    host.timelines.push_back({"Looping",2,10});
    runtime::Instance instance(std::move(host));

    scene::Scene geom;
    const auto wx=add(geom,"Wx",std::nullopt);
    const auto layer=add(geom,"Cloudy",wx);
    geom.containers[layer].texture_refs={"IMAGE*x"};
    geom.containers[layer].texture_state=scene::Container::TextureState{};
    geom.containers[layer].texture_channels.push_back(lane(0x37,0,0,10,100));
    geom.containers[layer].texture_channels.push_back(lane(0x4b,0,0,1,36));
    scene::FunctionPlugin plugin;plugin.name="Temo";plugin.container=layer;geom.function_plugins.push_back(plugin);

    const auto containers=instance.source().containers.size();
    instance.set_group_geometry(icon,geom,"GEOM*a/Cld");
    const auto& s=instance.source();
    const auto& node=s.containers[icon];
    require(node.geometry_active,"GEOM SET activates the geometry (57B9D0)");
    require(node.geometry_location==std::optional<std::string>("GEOM*a/Cld"),"pool location retained");
    require(node.geometry_children==std::vector<std::size_t>{containers},"group roots appended at stable indices");
    require(s.containers[top].children==std::vector<std::size_t>{icon,sibling},"geometry tree is not a scene-tree child");
    const auto grafted_layer=containers+1;
    require(s.containers[grafted_layer].in_geometry && s.containers[grafted_layer].parent==containers,"subtree linked inside the geometry");
    require(s.containers[containers].parent==icon,"geometry roots report the host as parent (transform chain)");
    require(s.function_plugins.back().container==grafted_layer,"plugins follow their copied containers");

    // Grafted containers animate on the host's director (AN_GEOMETRY::Animate
    // is called from the host's AN_CONTAINER::Animate): local time = t - 2.
    instance.seek_stage(7);
    const auto mapping=instance.texture_mapping(grafted_layer);
    require(mapping && std::abs(mapping->x-50)<1e-3f,"map_pos_x sampled on the host director");
    require(std::abs(mapping->resolution-0.36f)<1e-5f,"resolution_value /100 (AN_TEXTURE::Animate 465250)");

    // Replacing releases the previous tree (Poolpool::delete_reference).
    instance.set_group_geometry(icon,geom,"GEOM*a/Fog");
    require(instance.removed(containers) && instance.removed(grafted_layer),"previous geometry tree released");
    require(s.containers[icon].geometry_children.size()==1 && s.containers[icon].geometry_children[0]!=containers,"new tree attached");

    // Copying the host copies the geometry (GEOMETRY::operator= 4B1020).
    const auto copy=instance.copy_container(icon,sibling,runtime::TreePlace::next_sibling);
    const auto& copied=instance.source().containers[copy];
    require(copied.geometry_children.size()==1 && copied.geometry_children!=s.containers[icon].geometry_children,"copy owns its own tree");
    require(copied.geometry_location==std::optional<std::string>("GEOM*a/Fog"),"copy keeps the pool location");

    // GEOM DELETE: geometry released and deactivated.
    const auto root=s.containers[icon].geometry_children[0];
    instance.delete_group_geometry(icon);
    require(instance.removed(root) && !s.containers[icon].geometry_active && s.containers[icon].geometry_children.empty(),"GEOM DELETE");

    // Non-group geometry replacement stays explicitly unreconstructed.
    scene::Scene plain;const auto r=add(plain,"R",std::nullopt);plain.containers[r].geometry_kind=4;
    runtime::Instance with_plugin(std::move(plain));
    bool threw=false;try {with_plugin.set_group_geometry(r,geom,"GEOM*x");} catch(const std::invalid_argument&) {threw=true;}
    require(threw,"replacing plugin geometry throws");
}

// The SD reference pool (an i2Jr's viz/data), wherever it is mounted; read only.
std::filesystem::path reference_pool() {
    for(const char* candidate:{"G:/viz/data","E:/Program Files (x86)/vizrt/viz/data"})
        if(std::filesystem::is_regular_file(std::filesystem::path(candidate)/"GEOM/domesticSD/icons/weather_animations/Cld.peak")) return candidate;
    return {};
}

// Opt-in against the real pool: weather_animations/Cld.peak is a group geometry.
void test_real_pool() {
    const std::filesystem::path pool=reference_pool();
    if(!std::filesystem::is_regular_file(pool/"GEOM/domesticSD/icons/weather_animations/Cld.peak")) {
        std::cout<<"skip: reference pool not mounted\n";return;
    }
    runtime::GeometryPool geometries(pool);
    const auto cld=geometries.load("GEOM*domesticSD/icons/weather_animations/Cld");
    require(cld && !cld->roots.empty(),"Cld loads as a group geometry");
    require(cld->containers[cld->roots.front()].name=="Wx","root container name");
    bool keyed=false;for(const auto& c:cld->containers) keyed=keyed||!c.texture_channels.empty();
    require(keyed,"weather animation carries keyed texture lanes");
    require(geometries.load("GEOM*domesticSD/icons/weather_animations/Cld")==cld,"pool caches by location");
    require(!geometries.load("GEOM*domesticSD/icons/weather_animations/NoSuchIcon"),"missing location -> GEOMETRY location invalid");
    require(!geometries.load("GEOM*../scene/x"),"traversal rejected");
}

// CONTAINER::Load 578FF0 case 0x309 at scene load (apply_pool_geometry_references).
void test_load_references() {
    const std::filesystem::path pool=reference_pool();
    const auto scene_path=pool/"scene/domesticSD/Azul/Main/Detailed36hrTextForecast3.peak";
    if(pool.empty() || !std::filesystem::is_regular_file(scene_path)) {
        std::cout<<"skip: reference pool not mounted\n";return;
    }
    // The scene reader keeps every 0309 location with its GEOM* prefix.
    const auto file=peak::load(scene_path);
    const auto read=scene::read(file,peak::parse_tags(file.payload));
    std::size_t references=0;
    for(const auto& c:read.containers) if(c.pool_geometry_reference) {
        ++references;
        require(c.pool_geometry_reference->rfind("GEOM*domesticSD/icons/",0)==0,"0309 location read: "+*c.pool_geometry_reference);
        require(!c.geometry_kind,"a pooled geometry is not an inline one");
    }
    require(references==3,"Detailed36hrTextForecast3 holds three 0309 icons, got "+std::to_string(references));
    runtime::Instance loaded(read);
    runtime::GeometryPool geometries(pool);
    const auto before=loaded.source().containers.size();
    const auto diagnostics=runtime::apply_pool_geometry_references(loaded,geometries);
    require(diagnostics.empty(),"every icon of the scene is in the pool");
    std::size_t attached=0;
    for(std::size_t i=0;i<before;++i) {
        const auto& c=loaded.source().containers[i];
        if(!c.pool_geometry_reference) continue;
        require(!c.geometry_children.empty() && c.geometry_location==c.pool_geometry_reference,"pooled geometry attached at load");
        ++attached;
    }
    require(attached==3 && loaded.source().containers.size()>before,"three trees grafted");

    // Saved 0306 kept on success; a location the pool cannot create clears it (LABEL_28).
    scene::Scene s;
    const auto off=add(s,"off",std::nullopt);
    const auto missing=add(s,"missing",std::nullopt);
    const auto inline_geometry=add(s,"inline",std::nullopt);
    s.containers[off].pool_geometry_reference="GEOM*domesticSD/icons/weather_animations/Cld";s.containers[off].geometry_active=false;
    s.containers[missing].pool_geometry_reference="GEOM*domesticSD/icons/weather_animations/NoSuchIcon";s.containers[missing].geometry_active=true;
    s.containers[inline_geometry].pool_geometry_reference="GEOM*domesticSD/icons/weather_animations/Cld";s.containers[inline_geometry].geometry_kind=4;
    runtime::Instance instance(std::move(s));
    const auto lines=runtime::apply_pool_geometry_references(instance,geometries);
    const auto& out=instance.source().containers;
    require(!out[off].geometry_children.empty() && !out[off].geometry_active,"attached, saved inactive state kept");
    require(out[missing].geometry_children.empty() && !out[missing].geometry_active,"missing pool geometry deactivates the container");
    require(lines.size()==1 && lines[0].find("NoSuchIcon")!=std::string::npos,"one diagnostic for the missing location");
    require(out[inline_geometry].geometry_children.empty(),"a later inline 0600 geometry is left alone");
}
}

int main() {
    try {
        test_group_geometry();
        test_real_pool();
        test_load_references();
    } catch(const std::exception& e) {std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
    std::cout<<"geometry pool tests passed\n";
    return 0;
}
