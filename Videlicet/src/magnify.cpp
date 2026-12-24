#include "videlicet/magnify.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace videlicet::runtime::magnify {
namespace {
bool has_texture(const Instance& instance,std::size_t container) {
    if(container>=instance.source().containers.size() || instance.removed(container)) return false;
    const auto& node=instance.source().containers[container];
    return node.texture_state || !node.texture_refs.empty() || node.embedded_image;
}
scene::Container::TextureState mapping_of(const Instance& instance,std::size_t container) {
    if(auto runtime=instance.texture_mapping(container)) return *runtime;
    return instance.source().containers[container].texture_state.value_or(scene::Container::TextureState{});
}
}

std::vector<std::size_t> plugins(const Instance& instance) {
    std::vector<std::size_t> result;
    const auto& list=instance.source().function_plugins;
    for(std::size_t i=0;i<list.size();++i)
        if(list[i].name=="Magnify" && list[i].stored_flag && list[i].container) result.push_back(i);
    return result;
}

Session::Session(Instance& instance,std::size_t plugin):instance_(instance),plugin_(plugin) {
    const auto& p=instance.source().function_plugins.at(plugin);
    if(p.name!="Magnify" || !p.container) throw std::invalid_argument("expected container Magnify");
    container_=*p.container;
}

float Session::parameter(const char* name,float fallback) const {
    if(const auto value=instance_.function_float(plugin_,name)) return *value;
    return fallback;
}

// Init branch of 10001177.
void Session::initialize(std::vector<std::string>* log) {
    const auto say=[&](std::string text) {if(log) log->push_back("Magnify #"+std::to_string(plugin_)+": "+std::move(text));};
    const auto& source=instance_.source();
    parent_.reset();
    // get_objectid_local + api__container_level_up, then the parent's TEXTURE.
    const auto parent=source.containers[container_].parent;
    if(!parent || !has_texture(instance_,*parent)) {
        // api__gui_send_error_msg("PLUGIN Magnify: Texture needed on parent...");
        // every later call on the invalid id fails and the per-field update
        // reads uninitialised locals, which is not reproduced.
        say("PLUGIN Magnify: Texture needed on parent container (no update)");
        initialize_=false;
        return;
    }
    const auto parent_mapping=mapping_of(instance_,*parent);
    // api__get_texture_map_type (TEXTURE::vector_type) must be 1; only a message.
    if(parent_mapping.type!=1) say("PLUGIN Magnify: Parent texture needs linear mapping");
    if(!source.containers[*parent].texture_channels.empty())
        say("parent texture animation is copied by TEXTURE::operator= 66DEC0; not modelled");
    // api__container_set_texture 5EB610: TEXTURE::operator= copies the parent's
    // texture (mapping, quality, resolution, the image) into the container's.
    const auto& reference=instance_.texture_image(*parent);
    if(instance_.texture_created_picture(*parent)) say("sharing a created (non-pool) parent picture is not reconstructed");
    else if(!source.containers[container_].texture_refs.empty() || source.containers[container_].texture_state)
        instance_.set_texture_image(container_,reference);
    else say("the container has no texture slot; creating one is not modelled");
    auto copy=parent_mapping;
    // api__set_texture_qual_type(local texture, 3).
    copy.quality=3;
    instance_.set_texture_mapping(container_,copy);
    instance_.set_texture_quality(container_,3);
    // api__container_create_alpha when the container has no ALPHA object.
    alpha_object_=source.containers[container_].alpha_active;
    if(!alpha_object_) say("creating the container's ALPHA object is not modelled; alpha left unchanged");
    parent_=*parent;
    // +0x24 = effect_type - 1, +0x28 = alpha - 1: both apply on the first field.
    last_effect_=float(instance_.function_integer(plugin_,"effect_type").value_or(0)-1);
    last_alpha_=parameter("alpha",100.0f)-1.0f;
    initialize_=false;
}

void Session::field(std::vector<std::string>* log) {
    if(initialize_) initialize(log);
    if(!parent_ || instance_.removed(container_) || instance_.removed(*parent_)) return;
    const float scale=parameter("scale",1.0f);
    const std::int32_t effect=instance_.function_integer(plugin_,"effect_type").value_or(0);
    const float effect_value=parameter("effect_value",0.0f);
    const float alpha=parameter("alpha",100.0f);
    // api__get_position / api__get_scaling of the container's TRANSFORMATION.
    const auto& pose=instance_.pose()[container_];
    const auto position=pose.position.value_or(scene::Vec3{});
    const auto scaling=pose.scaling.value_or(scene::Vec3{1,1,1});
    const auto parent=mapping_of(instance_,*parent_);
    auto local=mapping_of(instance_,container_);
    // x87 sequence 10001346..100013C5: the ratios are stored as float, the
    // position terms are evaluated in extended precision and stored as float.
    const float kx=float((long double)scale/(long double)scaling.x);
    const float ky=float((long double)scale/(long double)scaling.y);
    local.scale_x=float((long double)kx*(long double)parent.scale_x);
    local.scale_y=float((long double)ky*(long double)parent.scale_y);
    local.x=float(-(long double)position.x*(long double)kx/10.0L+(long double)parent.x*(long double)kx);
    local.y=float(-(long double)position.y*(long double)ky/10.0L+(long double)parent.y*(long double)ky);
    local.rotation=parent.rotation; // map_rot_z
    // Effect = TEXTURE resolution: api__set_texture_effect_type 5F03F0 writes
    // resolution_type (+0x94, then PICTURE::Set_Redefine), the value setter
    // 5F0860 resolution_value (+0x90) = value / 100. Radio: 0 No Effect,
    // 1 Blur, 2 Pixel; only Pixel selects type 1.
    if(float(effect)!=last_effect_) {
        local.resolution_type=effect==2?1u:0u;
        last_effect_=float(effect);
    }
    local.resolution=float(double(effect!=0?effect_value:0.0f)/100.0);
    instance_.set_texture_mapping(container_,local);
    // api__set_alpha 5EFAF0 on the ALPHA object when the parameter changed.
    if(alpha!=last_alpha_) {
        if(alpha_object_) {
            float value=float(double(alpha)/100.0);
            if(value<0.0f) value=0.0f;
            else if(value>1.0f) value=1.0f;
            const auto& channels=instance_.source().containers[container_].channels;
            if(std::any_of(channels.begin(),channels.end(),[](const auto& c){return c.property==5 && !c.keys.empty();})) {
                if(log) log->push_back("Magnify #"+std::to_string(plugin_)+": alpha is keyed; the animation's next write wins (not modelled)");
            } else instance_.set_override(container_,5,Point{value,0,0});
        }
        last_alpha_=alpha;
    }
}
}
