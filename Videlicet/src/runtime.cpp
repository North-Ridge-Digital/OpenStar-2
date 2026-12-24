#include "videlicet/runtime.hpp"
#include "videlicet/event_section.hpp"
#include "videlicet/still_picture.hpp"
#include "videlicet/image_pool.hpp"
#include "position_rebuild.hpp"
#include "runtime_spline.hpp"
#include "runtime_tangent.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>
#include <iostream>
#include <set>
#include <stdexcept>

namespace videlicet::runtime {
namespace {

template<std::size_t N> using V = std::array<double, N>;
template<std::size_t N> V<N> add(V<N> a, const V<N>& b) {
    for (std::size_t i = 0; i < N; ++i) a[i] += b[i];
    return a;
}
template<std::size_t N> V<N> mul(V<N> a, double s) {
    for (auto& value : a) value *= s;
    return a;
}
template<std::size_t N> V<N> sub(V<N> a, const V<N>& b) { return add(a, mul(b, -1)); }

Point point(const scene::Keyframe& key) {
    return {key.value[0], key.value[1], key.value[2]};
}
double sample_curve(const std::vector<V<2>>& pts, double x) {
    if (x <= pts.front()[0]) return pts.front()[1];
    if (x >= pts.back()[0]) return pts.back()[1];
    for (std::size_t i = 1; i < pts.size(); ++i) {
        const auto& a = pts[i-1]; const auto& b = pts[i];
        if (a[0] <= x && x <= b[0]) {
            return a[0] == b[0] ? b[1] : double(float(b[1]-a[1]))/float(b[0]-a[0])*float(x-a[0])+a[1];
        }
    }
    return pts.back()[1];
}

void validate_handle(const scene::BezierHandle& h) {
    if (!std::isfinite(h.left_angle) || !std::isfinite(h.right_angle) ||
        !std::isfinite(h.left_weight) || !std::isfinite(h.right_weight)) {
        throw std::invalid_argument("non-finite Bezier handle");
    }
}

void write(scene::Transform& transform, std::uint8_t property, Point value) {
    const scene::Vec3 xyz{static_cast<float>(value[0]), static_cast<float>(value[1]),
                         static_cast<float>(value[2])};
    switch (property) {
        case 1: transform.position = xyz; break;
        case 2: transform.rotation = xyz; break;
        case 3: transform.scaling = xyz; break;
        case 4: transform.center = xyz; break;
        case 5: transform.alpha = static_cast<float>(std::clamp(value[0], 0.0, 1.0)); break;
        default: throw std::invalid_argument("unsupported transform property");
    }
}

} // namespace

PositionTrack::PositionTrack(const scene::Channel& channel) : channel_(channel) {
    for (std::size_t i = 0; i < channel_.keys.size(); ++i) {
        const auto& key = channel_.keys[i];
        if (key.value.size() != 3 || !std::isfinite(key.time) ||
            !std::all_of(key.value.begin(), key.value.end(), [](float v) { return std::isfinite(v); })) {
            throw std::invalid_argument("invalid position key");
        }
        if (i && key.time < channel_.keys[i-1].time) throw std::invalid_argument("unsorted keys");
        validate_handle(key.shape);
        validate_handle(key.speed);
    }
    if (channel_.keys.size() < 2) return;
    // AN_CHANNEL_POS::rebuild_frame_values 426C10 (src/position_rebuild.hpp, shared with the document layer); the retimed key times stay local to the track.
    std::vector<detail::PosKeyIn> keys;
    const auto handle = [](const scene::BezierHandle& h) {
        return detail::HandleIn{h.left_angle, h.left_weight, h.left_mode, h.right_angle, h.right_weight, h.right_mode};
    };
    for (const auto& key : channel_.keys)
        keys.push_back({key.time, {key.value[0], key.value[1], key.value[2]}, key.time_locked != 0, key.speed_enabled != 0, handle(key.shape), handle(key.speed)});
    auto rebuilt = detail::rebuild_position_channel(keys);
    for (auto& run : rebuilt.runs) {
        Segment segment;
        segment.start = run.start;
        segment.end = run.end;
        segment.length = run.length;
        segment.points = std::move(run.points);
        segment.distance = std::move(run.distance);
        segment.speed = std::move(run.speed);
        segments_.push_back(std::move(segment));
    }
}

std::optional<Point> PositionTrack::sample(double seconds) const {
    if (!std::isfinite(seconds)) throw std::invalid_argument("non-finite scene time");
    if (channel_.keys.size() < 2) return std::nullopt; // original holds loaded state
    double span = channel_.keys.back().time * (channel_.swing ? 2 : 1);
    if (channel_.loop && span > 0) {
        const auto total = channel_.loop_count * span;
        if (seconds > total) seconds = total - 0.0001; // 0x417690
        seconds = (seconds/span - std::trunc(seconds/span))*span;
    }
    if (channel_.swing && span > 0 && seconds > span*0.5) seconds = span-seconds;
    for (const auto& segment : segments_) {
        if (seconds > segment.end) continue;
        if (seconds < segment.start) return segment.points.front();
        const auto u = (seconds-segment.start)/(segment.end-segment.start);
        // 4246E0 receives Calculate's output through a float, then scales
        // by the double segment length.
        const auto distance = double(float(sample_curve(segment.speed, u)))*segment.length;
        if (distance <= 0) return segment.points.front();
        for (std::size_t i = 1; i < segment.points.size(); ++i) {
            const auto a = segment.distance[i-1], b = segment.distance[i];
            if (a <= distance && distance <= b) {
                const auto fraction = b == a ? 0 : (distance-a)/(b-a);
                Point value{};
                for(unsigned k=0;k<3;++k) {
                    const float start=float(segment.points[i-1][k]);
                    const float delta=float(segment.points[i][k])-start;
                    const float step=float(double(delta)*fraction);
                    value[k]=float(start+step);
                }
                return value;
            }
        }
        return segment.points.back();
    }
    return point(channel_.keys.back());
}

void Instance::set_image_size(std::size_t container,unsigned width,unsigned height) {
    if(container>=source_.containers.size() || source_.containers[container].geometry_kind!=3)
        throw std::invalid_argument("image size target is not image geometry");
    // Make_geom uses the picture aspect if either supplied dimension is zero.
    if(!width || !height) image_sizes_.erase(container);
    else image_sizes_[container]={width,height};
}
std::optional<std::array<unsigned,2>> Instance::image_size(std::size_t container) const {
    if(container>=source_.containers.size()) throw std::invalid_argument("invalid image size target");
    const auto it=image_sizes_.find(container);
    return it==image_sizes_.end()?std::nullopt:std::optional(it->second);
}
const scene::Container::ExpertState* Instance::resolved_expert(std::size_t container) const {
    // Bound traversal for malformed programmatically constructed graphs.
    for(std::size_t depth=0;depth<source_.containers.size();++depth) {
        if(container>=source_.containers.size()) throw std::invalid_argument("invalid expert target");
        const auto& node=source_.containers[container];
        if(node.expert) return &*node.expert;
        if(!node.parent) return nullptr;
        container=*node.parent;
    }
    if(container>=source_.containers.size()) throw std::invalid_argument("invalid expert target");
    throw std::invalid_argument("cyclic expert inheritance");
}

const scene::Container::KeyState* Instance::resolved_key(std::size_t container) const {
    for(std::size_t steps=0;steps<source_.containers.size();++steps) {
        if(container>=source_.containers.size()) throw std::invalid_argument("invalid key target");
        const auto& node=source_.containers[container];
        if(node.key_active && node.key) return &*node.key;
        if(!node.parent) return nullptr;
        container=*node.parent;
    }
    if(container>=source_.containers.size()) throw std::invalid_argument("invalid key target");
    throw std::invalid_argument("cyclic key inheritance");
}

void Instance::set_texture_mapping(std::size_t container,const scene::Container::TextureState& mapping) {
    if(container>=source_.containers.size()) throw std::invalid_argument("invalid texture mapping target");
    for(float value:{mapping.x,mapping.y,mapping.rotation,mapping.scale_x,mapping.scale_y,
                       mapping.center_x,mapping.center_y,mapping.rotation_x,mapping.rotation_y,mapping.resolution,mapping.sharpen,mapping.blend_factor})
        if(!std::isfinite(value)) throw std::invalid_argument("nonfinite texture mapping override");
    texture_mappings_[container]=mapping;
    // A plugin write (Temo tile selection, CWM basemap) lands after this field's
    // AN_TEXTURE::Animate 465250 and replaces the animated lanes for the field; the
    // next animation sample writes a lane again. Without this the stale lane value
    // overlays the plugin's mapping and sprite-sheet icons scroll instead of stepping.
    for(auto at=texture_values_.lower_bound(Target{container,0});at!=texture_values_.end() && at->first.first==container;)
        at=texture_values_.erase(at);
    set_texture_quality(container,mapping.quality);
}
void Instance::clear_texture_mapping(std::size_t container) {
    if(container>=source_.containers.size()) throw std::invalid_argument("invalid texture mapping target");
    texture_mappings_.erase(container);
    set_texture_quality(container,source_.containers[container].texture_state.value_or(scene::Container::TextureState{}).quality);
}
std::optional<scene::Container::TextureState> Instance::texture_mapping(std::size_t container) const {
    if(container>=source_.containers.size()) throw std::invalid_argument("invalid texture mapping target");
    const auto it=texture_mappings_.find(container);
    auto result=it==texture_mappings_.end()?std::nullopt:std::optional(it->second);
    // AN_TEXTURE::Animate 465250 writes each changed lane into the TEXTURE:
    // position/rotation/scale as stored, blend factor and resolution /100.
    for(auto at=texture_values_.lower_bound(Target{container,0});at!=texture_values_.end() && at->first.first==container;++at) {
        if(!result) result=source_.containers[container].texture_state.value_or(scene::Container::TextureState{});
        const float value=at->second;
        switch(at->first.second) {
            case 0x37:result->x=value;break;
            case 0x38:result->y=value;break;
            case 0x39:result->rotation_x=value;break;
            case 0x3a:result->rotation_y=value;break;
            case 0x3b:result->rotation=value;break;
            case 0x3c:result->scale_x=value;break;
            case 0x3d:result->scale_y=value;break;
            case 0x49:result->blend_factor=value/100.0f;break;
            case 0x4b:result->resolution=value/100.0f;break;
        }
    }
    return result;
}
void Instance::set_texture_quality(std::size_t container,std::uint32_t quality) {
    if(container>=source_.containers.size()) throw std::invalid_argument("invalid texture quality target");
    texture_qualities_[container]=quality;
    if(const auto& picture=texture_created_pictures_[container]) {
        if(affect_image_quality_[container]) picture->set_quality(quality);
        return;
    }
    const auto& ref=texture_images_[container];
    if(!ref.empty() && affect_image_quality_[container]) image_qualities_[ref]=quality;
}
std::uint32_t Instance::texture_quality(std::size_t container) const {
    if(container>=source_.containers.size()) throw std::invalid_argument("invalid texture quality target");
    if(const auto& picture=texture_created_pictures_[container])
        return affect_image_quality_[container]?picture->quality():texture_qualities_[container];
    const auto& ref=texture_images_[container];
    if(!ref.empty() && affect_image_quality_[container]) return image_qualities_.at(ref);
    return texture_qualities_[container];
}
const std::string& Instance::texture_image(std::size_t container) const {
    if(container>=source_.containers.size()) throw std::invalid_argument("invalid texture image target");
    return texture_images_[container];
}
const std::shared_ptr<StillPicture>& Instance::texture_created_picture(std::size_t container) const {
    return texture_created_pictures_.at(container).shared();
}
void Instance::set_texture_picture(std::size_t container,std::shared_ptr<StillPicture> picture,bool capability11) {
    const auto& node=source_.containers.at(container);
    auto& current=texture_created_pictures_.at(container);
    if(current.shared()==picture && (picture || texture_images_[container].empty()))return;
    if(picture && picture->closed())throw std::invalid_argument("cannot attach closed image");
    const auto overridden=texture_mappings_.find(container);
    auto settings=overridden!=texture_mappings_.end()?overridden->second:node.texture_state.value_or(scene::Container::TextureState{});
    if(node.texture_refs.empty() || node.embedded_image || !settings.secondary_image.empty())
        throw std::invalid_argument("ordinary picture attachment requires an existing noncombined texture slot");
    if(!current && !texture_images_[container].empty())
        throw std::invalid_argument("static image owner must be resolved before pointer attachment");
    const auto quality=texture_quality(container);
    // TEXTURE::set_image captures effective old settings before releasing its
    // native lease. This Instance path has no combined-image reconstruction.
    if(current && affect_image_quality_[container]) {
        settings.color_quality=current->color_quality();
        settings.optimize=current->requested_optimization();
        settings.compression=current->compression();
    }
    settings.quality=quality;
    current.assign_unreferenced(std::move(picture));
    texture_images_[container].clear();
    texture_mappings_[container]=settings;
    texture_qualities_[container]=quality;
    if(current) {
        current.acquire();
        if(affect_image_quality_[container]) {
            current->set_quality(quality);current->set_color_quality(settings.color_quality);
            current->select_optimization(capability11);current->set_compression(settings.compression);
        }
    }
    // No texture-object registry/notification is invented here. Renderer takes
    // a fresh pixel snapshot; persistent TEXTURE change dispatch remains open.
}
void Instance::set_texture_image(std::size_t container,const std::string& reference) {
    if(container>=source_.containers.size()) throw std::invalid_argument("invalid texture image target");
    if(!reference.empty() && !reference.starts_with("IMAGE*"))
        throw std::invalid_argument("runtime image binding requires a static IMAGE reference");
    if(texture_images_[container]==reference && !texture_created_pictures_[container]) return;
    const auto quality=texture_quality(container); // 669930 captures before replacing image.
    texture_created_pictures_[container].reset();
    texture_images_[container]=reference;
    if(!reference.empty()) {
        image_qualities_.try_emplace(reference,3);
        set_texture_quality(container,quality);
    }
    restart_container_animation(container);
}
// A container whose picture is replaced restarts the animation that drives it.
// The scenes' sprite animations are one-shot director runs: the UpNext strip's
// icon flipbook is the Icon1/Icon2 director's Temo show_tile lane (1..90 tiles
// over 3.003 s), and an item change replaces the slot's picture. Without the
// replay the new icon keeps the previous run's last tile and looks static.
// Only containers that own animated function-plugin lanes are affected, and
// only when the image really changed.
void Instance::restart_container_animation(std::size_t container) {
    if(playback_.empty()) return;
    std::set<std::size_t> directors;
    const auto collect=[&](const auto& tracks) {
        for(const auto& [target,track]:tracks) {
            (void)track;
            if(target.first>=source_.function_plugins.size()) continue;
            const auto& plugin=source_.function_plugins[target.first];
            if(!plugin.container || *plugin.container!=container) continue;
            if(target.first<function_owners_.size())
                if(const auto owner=function_owners_[target.first]) directors.insert(*owner);
        }
    };
    collect(function_integer_tracks_);
    collect(function_float_tracks_);
    if(std::getenv("VIDELICET_DEBUG_SPRITE"))
        std::cerr << "[sprite] container " << container << " image " << texture_images_[container]
                  << " directors " << directors.size() << " field_ticks " << field_ticks_ << std::endl;
    for(const auto director:directors) {
        if(director>=playback_.size()) continue;
        show_director(director,animation_bounds().at(director).first);
        continue_director(director,tick_retrace_);  // the counter the next tick() will see, so the delta is one field
    }
}
void Instance::set_affect_image_quality(std::size_t container,bool enabled) {
    if(container>=source_.containers.size()) throw std::invalid_argument("invalid texture quality target");
    affect_image_quality_[container]=enabled; // 6686A0 changes only the flag.
}
bool Instance::texture_affects_image_quality(std::size_t container) const {
    if(container>=source_.containers.size()) throw std::invalid_argument("invalid texture quality target");
    return affect_image_quality_[container];
}
std::uint32_t Instance::texture_picture_quality(std::size_t container) const {
    if(container>=source_.containers.size()) throw std::invalid_argument("invalid texture quality target");
    if(const auto& picture=texture_created_pictures_[container]) return picture->quality();
    const auto& reference=texture_images_[container];
    if(reference.empty()) throw std::invalid_argument("texture has no pooled picture quality");
    return image_qualities_.at(reference);
}
DynamicImageResource& Instance::dynamic_image(std::size_t container) {
    for(auto& image:dynamic_images_) if(image.owner()==container) return image;
    throw std::invalid_argument("container has no embedded dynamic subscene image");
}
std::optional<std::size_t> Instance::request_next_auto_image(DynamicImageScheduler& scheduler) {
    const auto selected=scheduler.request_next_auto(dynamic_images_);
    return selected?std::optional<std::size_t>(dynamic_images_[*selected].owner()):std::nullopt;
}
std::optional<bool> Instance::function_bool(std::size_t plugin,const std::string& name) const {
    const auto& source=source_.function_plugins.at(plugin);
    if(auto found=function_bool_values_.find({plugin,name});found!=function_bool_values_.end()) return found->second;
    for(const auto& p:source.parameters) if(p.name==name && p.type==3)
        if(auto value=std::get_if<bool>(&p.value)) return *value;
    return std::nullopt;
}
void Instance::set_function_bool(std::size_t plugin,const std::string& name,bool value) {
    if(!function_bool(plugin,name).has_value()) throw std::invalid_argument("function parameter is not a boolean");
    function_bool_values_[{plugin,name}]=value;
}
std::optional<std::int32_t> Instance::function_integer(std::size_t plugin,const std::string& name) const {
    if(plugin>=source_.function_plugins.size()) throw std::invalid_argument("invalid function plugin index");
    const auto found=function_integer_values_.find({plugin,name});
    if(found!=function_integer_values_.end()) return found->second;
    for(const auto& p:source_.function_plugins[plugin].parameters) if(p.name==name) {
        if(p.type!=2 && p.type!=5) return std::nullopt;
        if(const auto* value=std::get_if<std::uint32_t>(&p.value)) return std::bit_cast<std::int32_t>(*value);
        return std::nullopt;
    }
    return std::nullopt;
}
void Instance::set_function_integer(std::size_t plugin,const std::string& name,std::int32_t value) {
    if(!function_integer(plugin,name)) throw std::invalid_argument("function parameter is not an integer/radio");
    function_integer_values_[{plugin,name}]=value;
}

std::optional<float> Instance::function_float(std::size_t plugin,const std::string& name) const {
    if(plugin>=source_.function_plugins.size()) throw std::invalid_argument("invalid function plugin index");
    if(const auto found=function_float_values_.find({plugin,name});found!=function_float_values_.end()) return found->second;
    for(const auto& p:source_.function_plugins[plugin].parameters) if(p.name==name) {
        if(p.type==1) if(const auto* value=std::get_if<float>(&p.value)) return *value;
        return std::nullopt;
    }
    return std::nullopt;
}
void Instance::set_function_float(std::size_t plugin,const std::string& name,float value) {
    if(!function_float(plugin,name)) throw std::invalid_argument("function parameter is not a float");
    function_float_values_[{plugin,name}]=value;
}

std::optional<std::string> Instance::function_string(std::size_t plugin,const std::string& name) const {
    const auto& p=source_.function_plugins.at(plugin);
    for(const auto& value:p.parameters) if(value.name==name && (value.type==7 || value.type==8))
        if(const auto text=std::get_if<std::string>(&value.value)) {
            if(const auto found=function_string_values_.find({plugin,name});found!=function_string_values_.end()) return found->second;
            return *text;
        }
    return {};
}
void Instance::set_function_string(std::size_t plugin,const std::string& name,std::string value) {
    if(!function_string(plugin,name)) throw std::invalid_argument("function parameter is not a string");
    if(value.find('\0')!=value.npos) throw std::invalid_argument("NUL in function string");
    function_string_values_[{plugin,name}]=std::move(value);
}
std::optional<std::string> Instance::function_container(std::size_t plugin,const std::string& name) const {
    const auto& p=source_.function_plugins.at(plugin);
    for(const auto& value:p.parameters) if(value.name==name && value.type==16)
        if(const auto text=std::get_if<std::string>(&value.value)) {
            if(const auto found=function_string_values_.find({plugin,name});found!=function_string_values_.end()) return found->second;
            return *text;
        }
    return {};
}
void Instance::set_function_container(std::size_t plugin,const std::string& name,std::string value) {
    if(!function_container(plugin,name)) throw std::invalid_argument("function parameter is not a container");
    if(value.find('\0')!=value.npos) throw std::invalid_argument("NUL in function container text");
    function_string_values_[{plugin,name}]=std::move(value);
}
std::optional<std::string> Instance::function_multiline(std::size_t plugin,const std::string& name) const {
    const auto& p=source_.function_plugins.at(plugin);
    for(const auto& value:p.parameters) if(value.name==name && value.type==11)
        if(const auto text=std::get_if<std::string>(&value.value)) {
            if(const auto found=function_string_values_.find({plugin,name});found!=function_string_values_.end()) return found->second;
            return *text;
        }
    return {};
}
void Instance::set_function_multiline(std::size_t plugin,const std::string& name,std::string value) {
    if(!function_multiline(plugin,name)) throw std::invalid_argument("function parameter is not multiline text");
    if(value.find('\0')!=value.npos) throw std::invalid_argument("NUL in function multiline text");
    function_string_values_[{plugin,name}]=std::move(value);
}
bool Instance::visible(std::size_t container) const {
    if(container>=source_.containers.size()) throw std::invalid_argument("invalid visibility target");
    if(removed_[container]) return false;
    const auto found=visibility_.find(container);
    return found==visibility_.end()?source_.containers[container].visible:found->second;
}
void Instance::set_visible(std::size_t container,bool value) {
    (void)visible(container);visibility_[container]=value;
}
void Instance::settle_wposition(std::size_t container,float longitude,float latitude) {
    (void)visible(container);settled_wposition_[container]={longitude,latitude};
}
std::optional<std::array<float,2>> Instance::settled_wposition(std::size_t container) const {
    const auto found=settled_wposition_.find(container);
    if(found==settled_wposition_.end()) return std::nullopt;
    return found->second;
}
const std::string& Instance::text(std::size_t container) const {
    if(container>=source_.containers.size() || !source_.containers[container].text_state)
        throw std::invalid_argument("invalid runtime text target");
    const auto found=texts_.find(container);
    return found==texts_.end()?source_.containers[container].text_state->text:found->second;
}
void Instance::set_text(std::size_t container,std::string value) {
    (void)text(container); // Validate without altering authored state.
    texts_[container]=std::move(value);
}
Instance::Instance(scene::Scene source,std::shared_ptr<ObjectRegistry> objects,std::shared_ptr<ImagePool> image_pool)
    : source_(std::move(source)),objects_(std::move(objects)),image_pool_(std::move(image_pool)) {
    if(image_pool_) {
        if(objects_ && objects_!=image_pool_->objects())throw std::invalid_argument("instance image pool belongs to a different registry");
        objects_=image_pool_->objects();
    }
    texture_qualities_.resize(source_.containers.size(),3);
    texture_images_.resize(source_.containers.size());
    texture_created_pictures_.resize(source_.containers.size());
    container_changes_.resize(source_.containers.size());
    transform_changes_.resize(source_.containers.size());
    transform_vector_changes_.resize(source_.containers.size());
    affect_image_quality_.resize(source_.containers.size(),true);
    std::vector<std::size_t> order;
    for(std::size_t i=0;i<source_.containers.size();++i) order.push_back(i);
    std::stable_sort(order.begin(),order.end(),[&](auto a,auto b) {
        return source_.containers[a].texture_load_order.value_or(a)<source_.containers[b].texture_load_order.value_or(b);
    });
    for(auto i:order) {
        const auto& node=source_.containers[i];
        if(node.embedded_image) {
            const auto picture=scene::read_dynamic_image(*node.embedded_image);
            const auto viewer=scene::read_subscene_image(*node.embedded_image);
            if(picture && picture->type==2 && viewer)
                dynamic_images_.emplace_back(i,*picture,*viewer);
        }
        initialize_texture(i);
    }
    directors_ = source_.timelines;
    // AN_STAGE constructor creates Default. Load clears it, even for an
    // explicitly empty stage. Do not invent a director after that clear.
    if (directors_.empty() && source_.stage_count == 0) directors_.push_back({"Default", 0, 0});
    for (const auto& director : directors_) {
        if (!std::isfinite(director.start) || !std::isfinite(director.duration))
            throw std::invalid_argument("non-finite director timing");
    }
    for (std::size_t i = 0; i < source_.containers.size(); ++i) initialize_container(i);
    for(std::size_t i=0;i<source_.function_plugins.size();++i) initialize_function_plugin(i);
}

// Load-time texture ownership; per-index vectors must already be sized.
void Instance::initialize_texture(std::size_t i) {
    const auto& node=source_.containers[i];
    if(!node.texture_refs.empty()) {
        const auto& ref=node.texture_refs.front();texture_images_[i]=ref;
        if(ref.empty() || (ref.size()>1 && ref.front()=='#'))
            texture_created_pictures_[i]=image_pool_?image_pool_->create():std::make_shared<StillPicture>(false,objects_);
    }
    set_texture_quality(i,node.texture_state.value_or(scene::Container::TextureState{}).quality);
    if(const auto& picture=texture_created_pictures_[i]) {
        // Ordinary Load attaches the fresh image after reading local
        // color/compression settings, just as it already does for quality.
        const auto settings=node.texture_state.value_or(scene::Container::TextureState{});
        picture->set_color_quality(settings.color_quality);
        picture->set_compression(settings.compression);
    }
}

// Constructor per-container state after the texture pass; also used for
// containers appended by runtime tree mutation (always the next index).
void Instance::initialize_container(std::size_t i) {
    const auto& container = source_.containers[i];
    std::optional<std::size_t> owner;
    if (container.director_name && !directors_.empty()) {
        const auto& name = *container.director_name;
        // # references encode original runtime object IDs, not list indices.
        // Those IDs cannot safely be reconstructed from this file view.
        if (!name.empty() && name[0] == '#')
            throw std::invalid_argument("unresolved serialized director object ID");
        owner = 0; // add_object 0x45ccf0 falls back to the first director.
        for (std::size_t d = 0; !name.empty() && d < directors_.size(); ++d) {
            if (directors_[d].name == name) { owner = d; break; }
        }
    }
    owners_.push_back(owner);
    pose_.push_back(container.transform); // inactive directors retain rest pose
    evaluated_pose_.push_back(container.transform);
    removed_.push_back(false);
    window_masks_.push_back(container.window_mask);
    if(container.animation_offset!=0) animation_offsets_[i]=container.animation_offset;
    if(container.window_mask) for(std::uint8_t p=0;p<4;++p)
        if(!container.window_mask->channels[p].keys.empty())
            window_mask_tracks_.emplace(Target{i,p},FloatTrack(container.window_mask->channels[p]));
    for (const auto& channel : container.channels) {
        if (!channel.keys.empty()) {
            if(channel.property==5) {float_tracks_.emplace(Target{i,5},FloatTrack(channel));continue;}
            if (channel.property == 3) {
                // 4:3 scaling track; AN_CHANNEL_SCALE 42B280 samples per-component.
                scale_tracks_.emplace(Target{i, 3}, ScaleTrack(channel));
                continue;
            }
            if (channel.property == 2) {
                // AN_CHANNEL_ROTATE 4296C0: three scalar splines, not the position path
                rotation_tracks_.emplace(Target{i, 2}, RotationTrack(channel));
                continue;
            }
            if (channel.property < 1 || channel.property > 4) {
                throw std::invalid_argument("unsupported keyed channel family");
            }
            tracks_.emplace(Target{i, channel.property}, PositionTrack(channel));
        }
    }
    geometry_values_.push_back(container.geometry_parameters);
    shader_floats_.push_back(container.shader?container.shader->floats:std::map<std::string,float>{});
    // AN_SHADER_PLUGIN::Animate 459C80 walks the plugin's parameters; a lane binds
    // only to a parameter of that name. Float lanes (0C03, type 1) are case 1.
    if(container.shader) for(const auto& lane:container.shader->parameter_channels)
        if(lane.kind==3 && !lane.channel.keys.empty() && container.shader->floats.contains(lane.name))
            shader_float_tracks_.try_emplace({i,lane.name},lane.channel);
    for(const auto& lane:container.geometry_parameter_channels) {
        if(lane.channel.keys.empty() || !container.geometry_parameters.contains(lane.name)) continue;
        if(lane.kind==3) geometry_float_tracks_.try_emplace({i,lane.name},lane.channel);
        else if(lane.kind==8) geometry_integer_tracks_.try_emplace({i,lane.name},lane.channel);
    }
    for(const auto& lane:container.texture_channels)
        texture_tracks_.insert_or_assign(Target{i,lane.property},FloatTrack(lane));
}
void Instance::initialize_function_plugin(std::size_t i) {
    const auto& plugin=source_.function_plugins[i];
    if(plugin.container && *plugin.container>=owners_.size()) throw std::invalid_argument("invalid function plugin owner");
    // AN_FUNC_PLUGIN::get_director 4405F0 delegates to its container;
    // scene-owned plugins do not acquire an implicit Default director.
    function_owners_.push_back(plugin.container?owners_[*plugin.container]:std::nullopt);
    for(const auto& lane:plugin.push_button_channels)
        push_button_lanes_.push_back({i,lane.name,EventState(lane.keys)});
    for(const auto& binding:plugin.parameter_channels) {
        if(binding.kind==8 && !binding.channel.keys.empty() && function_integer(i,binding.name))
            function_integer_tracks_.try_emplace({i,binding.name},binding.channel);
        if(binding.kind==3 && !binding.channel.keys.empty() && function_float(i,binding.name))
            function_float_tracks_.try_emplace({i,binding.name},binding.channel);
    }
}

bool Instance::removed(std::size_t container) const {
    if(container>=removed_.size()) throw std::invalid_argument("invalid container");
    return removed_[container];
}
void Instance::set_container_name(std::size_t container,std::string name) {
    if(container>=source_.containers.size() || removed_[container]) throw std::invalid_argument("invalid container");
    if(name.find('\0')!=name.npos) throw std::invalid_argument("NUL in container name");
    source_.containers[container].name=std::move(name);
}
std::vector<std::size_t>& Instance::sibling_list(std::size_t container) {
    const auto& parent=source_.containers[container].parent;
    return parent?source_.containers[*parent].children:source_.roots;
}
void Instance::unlink(std::size_t node) {
    auto& list=sibling_list(node);
    list.erase(std::remove(list.begin(),list.end(),node),list.end());
    source_.containers[node].parent.reset();
}
void Instance::link(std::size_t node,std::optional<std::size_t> base,TreePlace place) {
    auto& c=source_.containers[node];
    if(!base) {
        if(!source_.roots.empty()) throw std::invalid_argument("adding a node with base NULL and root not NULL");
        c.parent.reset();source_.roots.push_back(node);return;
    }
    if(*base>=source_.containers.size() || removed_[*base]) throw std::invalid_argument("invalid tree placement base");
    switch(place) {
    case TreePlace::next_sibling:
    case TreePlace::previous_sibling: {
        c.parent=source_.containers[*base].parent;
        auto& list=sibling_list(*base);
        auto at=std::find(list.begin(),list.end(),*base);
        if(place==TreePlace::next_sibling) ++at;
        list.insert(at,node);
        return;
    }
    case TreePlace::first_child: {
        c.parent=*base;auto& list=source_.containers[*base].children;list.insert(list.begin(),node);return;
    }
    case TreePlace::last_child:
        c.parent=*base;source_.containers[*base].children.push_back(node);return;
    }
    throw std::invalid_argument("invalid where parameter in add_node of SCENETREE");
}
std::size_t Instance::add_container(std::optional<std::size_t> base,TreePlace place) {
    // CONTAINER::CONTAINER 57A500: name "noname", active, open, no geometry.
    scene::Container fresh;
    fresh.name="noname";
    const auto index=source_.containers.size();
    source_.containers.push_back(std::move(fresh));
    texture_qualities_.push_back(3);texture_images_.emplace_back();texture_created_pictures_.emplace_back();
    container_changes_.push_back(0);transform_changes_.push_back(0);transform_vector_changes_.push_back({});
    affect_image_quality_.push_back(true);
    initialize_container(index);
    try {link(index,base,place);} catch(...) {removed_[index]=true;throw;}
    ++scene_changes_;
    return index;
}
std::size_t Instance::add_function_plugin(std::size_t container,scene::FunctionPlugin plugin) {
    if(container>=source_.containers.size() || removed_[container]) throw std::invalid_argument("invalid function plugin container");
    plugin.container=container;
    const auto index=source_.function_plugins.size();
    source_.function_plugins.push_back(std::move(plugin));
    initialize_function_plugin(index);
    ++scene_changes_;
    return index;
}
// CONTAINER::operator= 5786B0 copies the current (runtime) object state.
void Instance::copy_state(std::size_t from,std::size_t to) {
    if(texts_.contains(from)) texts_[to]=texts_.at(from);
    if(visibility_.contains(from)) visibility_[to]=visibility_.at(from);
    if(image_sizes_.contains(from)) image_sizes_[to]=image_sizes_.at(from);
    if(texture_mappings_.contains(from)) texture_mappings_[to]=texture_mappings_.at(from);
    texture_images_[to]=texture_images_[from];
    texture_qualities_[to]=texture_qualities_[from];
    affect_image_quality_[to]=affect_image_quality_[from];
    // TEXTURE::operator= 66DEC0 shares the picture (OBJECTBASE::create_reference; the PictureReference copy
    // acquires one). Its other branch, a non-database dynamic picture copied into a new pool picture named
    // "Dynamic", is not reached: copy_one refuses embedded dynamic images.
    texture_created_pictures_[to]=texture_created_pictures_[from];
    geometry_values_[to]=geometry_values_[from];
    shader_floats_[to]=shader_floats_[from];
    pose_[to]=pose_[from];evaluated_pose_[to]=evaluated_pose_[from];
    window_masks_[to]=window_masks_[from];
}
std::size_t Instance::copy_container(std::size_t source,std::size_t target,TreePlace place) {
    if(source>=source_.containers.size() || removed_[source]) throw std::invalid_argument("invalid copy source");
    if(target>=source_.containers.size() || removed_[target]) throw std::invalid_argument("invalid copy target");
    std::optional<std::size_t> work_node;
    const auto copy_one=[&](std::size_t from,std::size_t base,TreePlace where)->std::size_t {
        if(source_.containers[from].embedded_image && scene::read_dynamic_image(*source_.containers[from].embedded_image))
            throw std::invalid_argument("copying an embedded dynamic image is not reconstructed");
        const auto to=add_container(base,where);
        auto copied=source_.containers[from];
        copied.parent=source_.containers[to].parent;copied.children.clear();
        copied.geometry_children.clear();copied.geometry_location.reset();
        copied.texture_load_order.reset();
        // Current transformation becomes the copy's rest transformation.
        copied.transform=pose_[from];
        source_.containers[to]=std::move(copied);
        // Compile tracks for the copied channels.
        const auto& c=source_.containers[to];
        owners_[to]=std::nullopt;
        if(c.animation_offset!=0) animation_offsets_[to]=c.animation_offset;
        else animation_offsets_.erase(to);
        if(c.director_name && !directors_.empty()) {
            owners_[to]=0;
            for(std::size_t d=0;!c.director_name->empty() && d<directors_.size();++d)
                if(directors_[d].name==*c.director_name) {owners_[to]=d;break;}
        }
        for(const auto& channel:c.channels) {
            if(channel.keys.empty()) continue;
            if(channel.property==5) float_tracks_.insert_or_assign(Target{to,5},FloatTrack(channel));
            else if(channel.property==3) scale_tracks_.insert_or_assign(Target{to,3},ScaleTrack(channel));
            else if(channel.property==2) rotation_tracks_.insert_or_assign(Target{to,2},RotationTrack(channel));
            else if(channel.property>=1 && channel.property<=4) tracks_.insert_or_assign(Target{to,channel.property},PositionTrack(channel));
            else throw std::invalid_argument("unsupported keyed channel family");
        }
        if(c.window_mask) for(std::uint8_t p=0;p<4;++p)
            if(!c.window_mask->channels[p].keys.empty())
                window_mask_tracks_.insert_or_assign(Target{to,p},FloatTrack(c.window_mask->channels[p]));
        for(const auto& lane:c.geometry_parameter_channels) {
            if(lane.channel.keys.empty() || !c.geometry_parameters.contains(lane.name)) continue;
            if(lane.kind==3) geometry_float_tracks_.insert_or_assign({to,lane.name},FloatTrack(lane.channel));
            else if(lane.kind==8) geometry_integer_tracks_.insert_or_assign({to,lane.name},IntegerTrack(lane.channel));
        }
        for(const auto& lane:c.texture_channels)
            texture_tracks_.insert_or_assign(Target{to,lane.property},FloatTrack(lane));
        if(c.shader) for(const auto& lane:c.shader->parameter_channels)
            if(lane.kind==3 && !lane.channel.keys.empty() && c.shader->floats.contains(lane.name))
                shader_float_tracks_.insert_or_assign({to,lane.name},FloatTrack(lane.channel));
        copy_state(from,to);
        // FUNCTION::operator=: the container's plugins with their current values.
        const auto plugin_count=source_.function_plugins.size();
        for(std::size_t p=0;p<plugin_count;++p) {
            if(source_.function_plugins[p].container!=from) continue;
            auto plugin=source_.function_plugins[p];plugin.container=to;
            const auto q=source_.function_plugins.size();
            source_.function_plugins.push_back(std::move(plugin));
            initialize_function_plugin(q);
            const auto copy_values=[&](auto& values) {
                std::vector<std::pair<FunctionTarget,typename std::decay_t<decltype(values)>::mapped_type>> add;
                for(const auto& [key,value]:values) if(key.first==p) add.push_back({{q,key.second},value});
                for(auto& [key,value]:add) values.insert_or_assign(key,value);
            };
            copy_values(function_integer_values_);copy_values(function_bool_values_);
            copy_values(function_float_values_);copy_values(function_string_values_);
        }
        // GEOMETRY::operator= 4B1020 copies the group tree. The copy is taken
        // from the pooled source, so the tree's runtime state is not carried.
        if(const auto group=group_geometries_.find(from);group!=group_geometries_.end())
            set_group_geometry(to,*group->second,*source_.containers[from].geometry_location);
        return to;
    };
    const auto root=copy_one(source,target,place);
    work_node=root;
    // copy_node_loop 6580A0: live sibling chain; first child RIGHT, then BOTTOM.
    const auto loop=[&](auto&& self,std::size_t from,std::size_t to)->void {
        std::optional<std::size_t> previous;
        for(std::size_t k=0;k<source_.containers[from].children.size();++k) {
            const auto child=source_.containers[from].children[k];
            if(child==work_node) continue;
            const auto copied=previous?copy_one(child,*previous,TreePlace::next_sibling):
                                       copy_one(child,to,TreePlace::first_child);
            previous=copied;
            self(self,child,copied);
        }
    };
    loop(loop,source,root);
    return root;
}
void Instance::move_container(std::size_t source,std::size_t target,TreePlace place) {
    if(source>=source_.containers.size() || removed_[source] || target>=source_.containers.size() || removed_[target])
        throw std::invalid_argument("invalid move");
    for(std::optional<std::size_t> at=target;at;at=source_.containers[*at].parent)
        if(*at==source) return;
    if(place==TreePlace::last_child)
        throw std::invalid_argument("MOVE RIGHT_BOTTOM leaves the node unlinked in the original (move_node 65A210)");
    unlink(source);
    link(source,target,place);
    ++scene_changes_;
}
void Instance::delete_container(std::size_t container,TreeDelete mode) {
    if(container>=source_.containers.size() || removed_[container]) throw std::invalid_argument("invalid delete target");
    const auto remove_tree=[&](auto&& self,std::size_t node)->void {
        remove_group_geometry(node);
        for(const auto child:source_.containers[node].children) self(self,child);
        source_.containers[node].children.clear();
        source_.containers[node].parent.reset();
        removed_[node]=true;
    };
    if(mode==TreeDelete::under) {
        for(const auto child:source_.containers[container].children) remove_tree(remove_tree,child);
        source_.containers[container].children.clear();
    } else if(mode==TreeDelete::all) {
        unlink(container);
        remove_tree(remove_tree,container);
    } else {
        // delete_node 657510: the children take the node's place.
        auto& list=sibling_list(container);
        const auto at=std::find(list.begin(),list.end(),container);
        const auto parent=source_.containers[container].parent;
        auto children=std::move(source_.containers[container].children);
        source_.containers[container].children.clear();
        for(const auto child:children) source_.containers[child].parent=parent;
        const auto position=list.erase(at);
        list.insert(position,children.begin(),children.end());
        source_.containers[container].parent.reset();
        remove_group_geometry(container);
        removed_[container]=true;
    }
    ++scene_changes_;
}
// Poolpool::delete_reference on the previous geometry: its tree is never
// drawn or animated again. Released nodes lose their director so they leave
// director bounds; indices are never reused.
void Instance::remove_group_geometry(std::size_t container) {
    auto& host=source_.containers[container];
    const auto release=[&](auto&& self,std::size_t node)->void {
        remove_group_geometry(node);
        for(const auto child:source_.containers[node].children) self(self,child);
        removed_[node]=true;owners_[node].reset();
    };
    const auto roots=std::move(host.geometry_children);
    host.geometry_children.clear();
    for(const auto root:roots) release(release,root);
    host.geometry_location.reset();
    group_geometries_.erase(container);
}
void Instance::set_group_geometry(std::size_t container,const scene::Scene& geometry,std::string location) {
    if(container>=source_.containers.size() || removed_[container]) throw std::invalid_argument("invalid geometry target");
    if(source_.containers[container].geometry_kind)
        throw std::invalid_argument("replacing non-group container geometry is not reconstructed");
    if(geometry.containers.empty() || geometry.roots.empty()) throw std::invalid_argument("empty group geometry");
    for(const auto& node:geometry.containers) {
        if(node.embedded_image && scene::read_dynamic_image(*node.embedded_image))
            throw std::invalid_argument("dynamic image inside pooled geometry is not reconstructed");
        if(node.director_name) throw std::invalid_argument("director object inside pooled geometry is not reconstructed");
    }
    for(const auto& plugin:geometry.function_plugins)
        if(!plugin.container) throw std::invalid_argument("scene-owned plugin inside pooled geometry");
    auto shared=std::make_shared<const scene::Scene>(geometry);
    remove_group_geometry(container);
    const auto base=source_.containers.size();
    for(const auto& from:shared->containers) {
        auto node=from;
        node.parent=node.parent?std::optional<std::size_t>(base+*node.parent):std::optional<std::size_t>(container);
        for(auto& child:node.children) child+=base;
        node.geometry_children.clear();node.geometry_location.reset();
        node.in_geometry=true;
        node.texture_load_order.reset();
        source_.containers.push_back(std::move(node));
        texture_qualities_.push_back(3);texture_images_.emplace_back();texture_created_pictures_.emplace_back();
        container_changes_.push_back(0);transform_changes_.push_back(0);transform_vector_changes_.push_back({});
        affect_image_quality_.push_back(true);
    }
    const auto host_owner=owners_[container];
    for(std::size_t i=base;i<source_.containers.size();++i) {
        initialize_texture(i);
        initialize_container(i);
        owners_[i]=host_owner;
    }
    for(const auto& from:shared->function_plugins) {
        auto plugin=from;plugin.container=base+*plugin.container;
        const auto index=source_.function_plugins.size();
        source_.function_plugins.push_back(std::move(plugin));
        initialize_function_plugin(index);
    }
    auto& host=source_.containers[container];
    for(const auto root:shared->roots) host.geometry_children.push_back(base+root);
    host.geometry_location=std::move(location);
    host.geometry_active=true;
    group_geometries_[container]=std::move(shared);
    ++container_changes_[container];
    ++scene_changes_;
}
void Instance::set_geometry_active(std::size_t container,bool value) {
    if(container>=source_.containers.size() || removed_[container]) throw std::invalid_argument("invalid geometry target");
    if(source_.containers[container].geometry_active==value) return;
    source_.containers[container].geometry_active=value;
    ++container_changes_[container];
    ++scene_changes_;
}
void Instance::delete_group_geometry(std::size_t container) {
    if(container>=source_.containers.size() || removed_[container]) throw std::invalid_argument("invalid geometry target");
    if(source_.containers[container].geometry_kind)
        throw std::invalid_argument("deleting non-group container geometry is not reconstructed");
    remove_group_geometry(container);
    source_.containers[container].geometry_active=false;
    ++container_changes_[container];
    ++scene_changes_;
}

bool Instance::retime_geometry_key(std::size_t container,const std::string& parameter,
                                  const std::string& name,float seconds) {
    if(!std::isfinite(seconds) || seconds<0 || name.empty() || name.find('\0')!=name.npos)
        throw std::invalid_argument("invalid geometry key retiming");
    const auto& c=source_.containers.at(container);
    const FunctionTarget target{container,parameter};
    const auto lane=std::find_if(c.geometry_parameter_channels.begin(),c.geometry_parameter_channels.end(),
                               [&](const auto& item){return item.name==parameter;});
    if(lane==c.geometry_parameter_channels.end()) return false;
    if(!geometry_float_tracks_.contains(target) && !geometry_integer_tracks_.contains(target))
        throw std::invalid_argument("geometry key lane has no supported runtime track");
    auto channel=geometry_channel_overrides_.contains(target)?geometry_channel_overrides_.at(target):lane->channel;
    const auto key=std::find_if(channel.keys.begin(),channel.keys.end(),[&](const auto& k){return k.name==name;});
    if(key==channel.keys.end()) return false;
    key->time=seconds;
    // API set_time only dirties the curve; its rebuild retains list order.
    // Do not invoke the separate sort_channel operation implicitly.
    if(!std::is_sorted(channel.keys.begin(),channel.keys.end(),[](const auto& a,const auto& b){return a.time<b.time;}))
        throw std::invalid_argument("crossing geometry-key times require unordered-curve reconstruction");
    // Compile before publishing: malformed curves must not partially mutate state.
    if(lane->kind==3) {
        FloatTrack rebuilt(channel);
        geometry_channel_overrides_.insert_or_assign(target,channel);
        geometry_float_tracks_.insert_or_assign(target,std::move(rebuilt));
    } else {
        IntegerTrack rebuilt(channel);
        geometry_channel_overrides_.insert_or_assign(target,channel);
        geometry_integer_tracks_.insert_or_assign(target,std::move(rebuilt));
    }
    return true;
}

void Instance::seek(double seconds) {
    evaluate(seconds, false);
}

void Instance::seek_stage(double seconds) {
    evaluate(seconds, true);
}

void Instance::evaluate(double seconds, bool stage) {
    if (!std::isfinite(seconds)) throw std::invalid_argument("non-finite scene time");
    if (stage && source_.stage_count > 1)
        throw std::invalid_argument("multiple stage blocks require explicit stage routing");
    function_integer_values_.clear(); // diagnostic seeks restart from authored parameters
    function_bool_values_.clear();
    function_float_values_.clear();
    for(std::size_t i=0;i<geometry_values_.size();++i) geometry_values_[i]=source_.containers[i].geometry_parameters;
    const auto geometry_sample=[&](const auto& tracks) {
        for(const auto& [target,track]:tracks) {
            double local=seconds;
            if(stage) {
                if(!owners_[target.first]) continue;
                local=std::max(0.0,seconds-directors_[*owners_[target.first]].start);
            }
            if(const auto value=track.sample(local-container_offset(target.first))) geometry_values_[target.first][target.second]=static_cast<float>(*value);
        }
    };
    geometry_sample(geometry_float_tracks_);geometry_sample(geometry_integer_tracks_);
    for(std::size_t i=0;i<shader_floats_.size();++i)
        shader_floats_[i]=source_.containers[i].shader?source_.containers[i].shader->floats:std::map<std::string,float>{};
    for(const auto& [target,track]:shader_float_tracks_) {
        double local=seconds;
        if(stage) {if(!owners_[target.first]) continue;local=std::max(0.0,seconds-directors_[*owners_[target.first]].start);}
        if(const auto value=track.sample(local-container_offset(target.first))) shader_floats_[target.first][target.second]=float(*value);
    }
    for(std::size_t i=0;i<window_masks_.size();++i) window_masks_[i]=source_.containers[i].window_mask;
    for(const auto& [target,track]:window_mask_tracks_) {
        double local=seconds;
        if(stage) {if(!owners_[target.first]) continue;local=std::max(0.0,seconds-directors_[*owners_[target.first]].start);}
        if(const auto value=track.sample(local-container_offset(target.first))) {
            auto& mask=*window_masks_[target.first];
            const std::array<float*,4> fields{&mask.x,&mask.y,&mask.width,&mask.height};
            *fields[target.second]=*value;
        }
    }
    texture_values_.clear();
    for(const auto& [target,track]:texture_tracks_) {
        double local=seconds;
        if(stage) {if(!owners_[target.first]) continue;local=std::max(0.0,seconds-directors_[*owners_[target.first]].start);}
        if(const auto value=track.sample(local-container_offset(target.first))) texture_values_[target]=*value;
    }
    for(const auto& [target,track]:function_float_tracks_) {
        double local=seconds;
        if(stage) {
            const auto owner=function_owners_[target.first];
            if(!owner) continue;
            local=std::max(0.0,seconds-directors_[*owner].start);
        }
        if(const auto value=track.sample(local-function_offset(target.first))) function_float_values_[target]=*value;
    }
    for(const auto& [target,track]:function_integer_tracks_) {
        double local=seconds;
        if(stage) {
            const auto owner=function_owners_[target.first];
            if(!owner) continue;
            local=std::max(0.0,seconds-directors_[*owner].start);
        }
        if(const auto value=track.sample(local-function_offset(target.first))) function_integer_values_[target]=*value;
    }
    for (std::size_t i = 0; i < pose_.size(); ++i) pose_[i] = source_.containers[i].transform;
    for (const auto& [target, track] : tracks_) {
        auto local = seconds;
        if (stage) {
            const auto owner = owners_[target.first];
            if (!owner) continue;
            local = std::max(0.0, seconds - directors_[*owner].start);
        }
        if (const auto value = track.sample(local-container_offset(target.first))) write(pose_[target.first], target.second, *value);
    }
    for (const auto& [target, track] : scale_tracks_) {
        auto local = seconds;
        if (stage) {
            const auto owner = owners_[target.first];
            if (!owner) continue;
            local = std::max(0.0, seconds - directors_[*owner].start);
        }
        if (const auto value = track.sample(local-container_offset(target.first))) write(pose_[target.first], target.second, *value);
    }
    for (const auto& [target, track] : rotation_tracks_) {
        auto local = seconds;
        if (stage) {
            const auto owner = owners_[target.first];
            if (!owner) continue;
            local = std::max(0.0, seconds - directors_[*owner].start);
        }
        if (const auto value = track.sample(local-container_offset(target.first))) write(pose_[target.first], target.second, *value);
    }
    for(const auto& [target,track]:float_tracks_) {
        double local=seconds;
        if(stage) {const auto owner=owners_[target.first];if(!owner) continue;local=std::max(0.0,seconds-directors_[*owner].start);}
        if(const auto value=track.sample(local-container_offset(target.first))) pose_[target.first].alpha=std::clamp(*value/100.0f,0.0f,1.0f);
    }
    evaluated_pose_ = pose_;
    for (const auto& [target, value] : overrides_) write(pose_[target.first], target.second, value);
    time_ = seconds;
    playback_.clear(); // direct diagnostics invalidate the clock/pose relationship
    playback_configured_ = false;
}

void Instance::sample_function_plugin(std::size_t plugin,double stage_seconds) {
    if(!std::isfinite(stage_seconds)) throw std::invalid_argument("non-finite scene time");
    if(plugin>=function_owners_.size()) throw std::invalid_argument("invalid function plugin index");
    const auto owner=function_owners_[plugin];
    if(!owner) return;
    const double local=std::max(0.0,stage_seconds-directors_[*owner].start)-function_offset(plugin);
    for(const auto& [target,track]:function_float_tracks_)
        if(target.first==plugin) if(const auto value=track.sample(local)) function_float_values_[target]=*value;
    for(const auto& [target,track]:function_integer_tracks_)
        if(target.first==plugin) if(const auto value=track.sample(local)) function_integer_values_[target]=*value;
}

std::vector<std::pair<double,double>> Instance::animation_bounds() const {
    if (source_.stage_count > 1) throw std::invalid_argument("multiple stages unsupported for playback");
    std::vector<std::pair<double,double>> bounds;
    for (std::size_t d = 0; d < directors_.size(); ++d) {
        double start = 1e13, end = 0;
        for (std::size_t i = 0; i < source_.containers.size(); ++i) {
            if (owners_[i] != d) continue;
            for(const auto& lane:source_.containers[i].geometry_parameter_channels) {
                if(lane.channel.keys.empty() || (!geometry_float_tracks_.contains({i,lane.name}) &&
                    !geometry_integer_tracks_.contains({i,lane.name}))) continue;
                const FunctionTarget target{i,lane.name};
                const auto& channel=geometry_channel_overrides_.contains(target)?geometry_channel_overrides_.at(target):lane.channel;
                start=std::min(start,double(channel.keys.front().time)+container_offset(i)+directors_[d].start);
                double last=channel.keys.back().time;
                if(channel.swing) last*=2;
                if(channel.loop) last*=std::bit_cast<std::int32_t>(channel.loop_count);
                if(last>0) end=std::max(end,last+container_offset(i)+directors_[d].start);
            }
            for (const auto& channel : source_.containers[i].channels) {
                if (channel.keys.empty()) continue;
                // AN_CONTAINER::Get_animation_start/end add the director
                // offset before AN_DIRECTOR aggregates its actor bounds.
                start = std::min(start, static_cast<double>(channel.keys.front().time) + container_offset(i) + directors_[d].start);
                auto last = static_cast<double>(channel.keys.back().time);
                if (channel.swing) last *= 2;
                if (channel.loop) last *= channel.loop_count;
                if (last > 0) end = std::max(end, last + container_offset(i) + directors_[d].start);
            }
            // AN_CONTAINER::Get_animation_end 430670 includes AN_TEXTURE
            // (463FE0); AN_CHANNEL_BASE::Get_animation_end 417340 is 0 below two keys.
            for(const auto& lane:source_.containers[i].texture_channels) {
                if(lane.keys.size()<2) continue;
                start=std::min(start,double(lane.keys.front().time)+container_offset(i)+directors_[d].start);
                double last=lane.keys.back().time;
                if(lane.swing) last*=2;
                if(lane.loop) last*=std::bit_cast<std::int32_t>(lane.loop_count);
                if(last>0) end=std::max(end,last+container_offset(i)+directors_[d].start);
            }
        }
        const auto collect_bounds=[&](const auto& tracks,unsigned kind) {
        for(const auto& [target,track]:tracks) {
            if(function_owners_[target.first]!=d) continue;
            const auto& plugin=source_.function_plugins[target.first];
            for(const auto& binding:plugin.parameter_channels) {
                if(binding.name!=target.second || binding.kind!=kind || binding.channel.keys.empty()) continue;
                const auto& channel=binding.channel;
                start=std::min(start,double(channel.keys.front().time)+function_offset(target.first)+directors_[d].start);
                double last=channel.keys.back().time;
                if(channel.swing) last*=2;
                if(channel.loop) last*=std::bit_cast<std::int32_t>(channel.loop_count);
                if(last>0) end=std::max(end,last+function_offset(target.first)+directors_[d].start);
                break;
            }
        }
        };
        for(const auto& [target,track]:shader_float_tracks_) {
            if(owners_[target.first]!=d) continue;
            const auto& lanes=source_.containers[target.first].shader->parameter_channels;
            const auto lane=std::find_if(lanes.begin(),lanes.end(),[&](const auto& l){return l.kind==3 && l.name==target.second && !l.channel.keys.empty();});
            const auto& channel=lane->channel;
            start=std::min(start,double(channel.keys.front().time)+container_offset(target.first)+directors_[d].start);
            double last=channel.keys.back().time;
            if(channel.swing) last*=2;
            if(channel.loop) last*=std::bit_cast<std::int32_t>(channel.loop_count);
            if(last>0) end=std::max(end,last+container_offset(target.first)+directors_[d].start);
        }
        for(const auto& [target,track]:window_mask_tracks_) {
            if(owners_[target.first]!=d) continue;
            const auto& channel=source_.containers[target.first].window_mask->channels[target.second];
            start=std::min(start,double(channel.keys.front().time)+container_offset(target.first)+directors_[d].start);
            double last=channel.keys.back().time;
            if(channel.swing) last*=2;
            if(channel.loop) last*=std::bit_cast<std::int32_t>(channel.loop_count);
            if(last>0) end=std::max(end,last+container_offset(target.first)+directors_[d].start);
        }
        collect_bounds(function_integer_tracks_,8);
        collect_bounds(function_float_tracks_,3);
        // AN_FUNC_PLUGIN::Get_animation_start / end 441860 / 4418F0 over its channels, the push button's
        // AN_CHANNEL_EVENT included (Get_animation_start / end 41D1A0 / 41D1C0: first / last key time, no swing / loop).
        for(const auto& lane:push_button_lanes_) {
            if(function_owners_[lane.plugin]!=d) continue;
            for(const auto& plugin_lane:source_.function_plugins[lane.plugin].push_button_channels) {
                if(plugin_lane.name!=lane.name || plugin_lane.keys.empty()) continue;
                start=std::min(start,plugin_lane.keys.front().time+function_offset(lane.plugin)+directors_[d].start);
                const double last=plugin_lane.keys.back().time;
                if(last>0) end=std::max(end,last+function_offset(lane.plugin)+directors_[d].start);
                break;
            }
        }
        for(const auto& [owner,local]:extra_bounds_) {
            if(owner.first!=d) continue;
            start=std::min(start,local.first+directors_[d].start);
            if(local.second>0) end=std::max(end,local.second+directors_[d].start);
        }
        bounds.emplace_back(start,end);
    }
    return bounds;
}
void Instance::refresh_director_bounds(std::size_t director) {
    const auto bounds=animation_bounds();
    playback_.at(director).set_bounds(bounds.at(director).first,bounds.at(director).second);
}
void Instance::set_geometry_parameter(std::size_t container,const std::string& name,float value) {
    if(!std::isfinite(value) || !geometry_values_.at(container).contains(name))
        throw std::invalid_argument("invalid geometry parameter write");
    source_.containers.at(container).geometry_parameters.at(name)=value;
    geometry_values_[container][name]=value;
}
std::optional<std::string> Instance::geometry_string(std::size_t container,const std::string& name) const {
    const auto& values=source_.containers.at(container).geometry_strings;
    const auto found=values.find(name);
    if(found==values.end()) return std::nullopt;
    return found->second;
}
void Instance::set_geometry_string(std::size_t container,const std::string& name,std::string value) {
    auto& values=source_.containers.at(container).geometry_strings;
    if(!values.contains(name) || value.find('\0')!=std::string::npos)
        throw std::invalid_argument("invalid geometry string write");
    values[name]=std::move(value);
}
void Instance::set_plugin_position(std::size_t container,scene::Vec3 value) {
    for(auto v:{value.x,value.y,value.z}) if(!std::isfinite(v)) throw std::invalid_argument("invalid plugin position");
    source_.containers.at(container).transform.position=value;
    evaluated_pose_.at(container).position=value;pose_.at(container).position=value;
}
void Instance::set_plugin_rotation(std::size_t container,scene::Vec3 value) {
    for(auto v:{value.x,value.y,value.z}) if(!std::isfinite(v)) throw std::invalid_argument("invalid plugin rotation");
    // SDK __api__set_rotation 5FEC30 writes raw degrees, unlike command SET.
    source_.containers.at(container).transform.rotation=value;
    evaluated_pose_.at(container).rotation=value;pose_.at(container).rotation=value;
}
namespace {
// family 0: container transform channel; 1: geometry parameter lane;
// 2: function-plugin parameter lane (owner is then the plugin index).
struct NamedKeyLocation {int family=0;std::size_t owner=0,lane=0,key=0;int type=0;};
int lane_key_type(std::uint8_t kind) {
    if(kind==3) return 3;
    if(kind==8) return 2;
    throw std::invalid_argument("unsupported named key lane type");
}
}
static std::optional<NamedKeyLocation> locate_named_key(const scene::Scene& source,std::size_t container,const std::string& name,
    const std::map<std::pair<std::size_t,std::string>,scene::Channel>& geometry_overrides) {
    std::optional<NamedKeyLocation> found;
    const auto hit=[&](NamedKeyLocation location) {
        if(found) throw std::invalid_argument("ambiguous named key");
        found=location;
    };
    const auto& c=source.containers.at(container);
    for(std::size_t l=0;l<c.channels.size();++l) for(std::size_t k=0;k<c.channels[l].keys.size();++k)
        if(c.channels[l].keys[k].name==name) {
            const auto& channel=c.channels[l];
            int type=0;
            if(channel.property==5) type=3;
            else if(channel.property>=1 && channel.property<=4 && channel.keys[k].value.size()==3) type=6;
            else throw std::invalid_argument("unsupported named key channel");
            hit({0,container,l,k,type});
        }
    for(std::size_t l=0;l<c.geometry_parameter_channels.size();++l) {
        const auto& lane=c.geometry_parameter_channels[l];
        const auto override=geometry_overrides.find({container,lane.name});
        const auto& keys=override==geometry_overrides.end()?lane.channel.keys:override->second.keys;
        for(std::size_t k=0;k<keys.size();++k) if(keys[k].name==name) hit({1,container,l,k,lane_key_type(lane.kind)});
    }
    for(std::size_t p=0;p<source.function_plugins.size();++p) if(source.function_plugins[p].container==container)
        for(std::size_t l=0;l<source.function_plugins[p].parameter_channels.size();++l) {
            const auto& lane=source.function_plugins[p].parameter_channels[l];
            for(std::size_t k=0;k<lane.channel.keys.size();++k)
                if(lane.channel.keys[k].name==name) hit({2,p,l,k,lane_key_type(lane.kind)});
        }
    return found;
}
std::optional<Instance::MaterialValue> Instance::material(std::size_t container) const {
    const auto& c=source_.containers.at(container);
    if(!c.material_enabled) return std::nullopt;
    if(c.material_reference) throw std::invalid_argument("runtime edit of a pool MATERIAL not reconstructed");
    if(const auto found=material_overrides_.find(container);found!=material_overrides_.end())
        return MaterialValue{*found->second.color,*found->second.material_state,found->second.material_lit};
    if(!c.color || !c.material_state) return std::nullopt;
    return MaterialValue{*c.color,*c.material_state,c.material_lit};
}
void Instance::set_material(std::size_t container,const MaterialValue& value) {
    if(!material(container)) throw std::invalid_argument("container has no local material");
    for(const auto v:value.color) if(!std::isfinite(v)) throw std::invalid_argument("nonfinite material value");
    scene::Container view;
    view.material_enabled=true;view.color=value.color;view.material_state=value.state;view.material_lit=value.lit;
    material_overrides_.insert_or_assign(container,std::move(view));
}
const scene::Container* Instance::material_override(std::size_t container) const {
    const auto found=material_overrides_.find(container);
    return found==material_overrides_.end()?nullptr:&found->second;
}
std::optional<Instance::NamedKey> Instance::named_key(std::size_t container,const std::string& name) const {
    const auto at=locate_named_key(source_,container,name,geometry_channel_overrides_);
    if(!at) return std::nullopt;
    const scene::Keyframe* key=nullptr;
    if(at->family==0) key=&source_.containers[container].channels[at->lane].keys[at->key];
    else if(at->family==1) {
        const auto& lane=source_.containers[container].geometry_parameter_channels[at->lane];
        const auto override=geometry_channel_overrides_.find({container,lane.name});
        key=&(override==geometry_channel_overrides_.end()?lane.channel:override->second).keys[at->key];
    } else key=&source_.function_plugins[at->owner].parameter_channels[at->lane].channel.keys[at->key];
    return NamedKey{at->type,key->value};
}
void Instance::set_named_key_value(std::size_t container,const std::string& name,std::vector<float> value) {
    for(const auto v:value) if(!std::isfinite(v)) throw std::invalid_argument("nonfinite key value");
    const auto at=locate_named_key(source_,container,name,geometry_channel_overrides_);
    if(!at) throw std::invalid_argument("named key not found");
    if(value.size()!=(at->type==6?3u:1u)) throw std::invalid_argument("named key value arity mismatch");
    if(at->family==0) {
        auto& target=source_.containers[container].channels[at->lane];
        auto channel=target;channel.keys[at->key].value=std::move(value);
        // Compile before publishing, as the load-time track constructors do.
        const Target address{container,channel.property};
        if(channel.property==5) float_tracks_.insert_or_assign(address,FloatTrack(channel));
        else if(channel.property==3) scale_tracks_.insert_or_assign(address,ScaleTrack(channel));
        else if(channel.property==2) rotation_tracks_.insert_or_assign(address,RotationTrack(channel));
        else tracks_.insert_or_assign(address,PositionTrack(channel));
        target=std::move(channel);
    } else if(at->family==1) {
        const auto& lane=source_.containers[container].geometry_parameter_channels[at->lane];
        const FunctionTarget address{container,lane.name};
        if(!geometry_float_tracks_.contains(address) && !geometry_integer_tracks_.contains(address))
            throw std::invalid_argument("geometry key lane has no supported runtime track");
        auto channel=geometry_channel_overrides_.contains(address)?geometry_channel_overrides_.at(address):lane.channel;
        channel.keys[at->key].value=std::move(value);
        if(lane.kind==3) geometry_float_tracks_.insert_or_assign(address,FloatTrack(channel));
        else geometry_integer_tracks_.insert_or_assign(address,IntegerTrack(channel));
        geometry_channel_overrides_.insert_or_assign(address,std::move(channel));
    } else {
        auto& lane=source_.function_plugins[at->owner].parameter_channels[at->lane];
        auto channel=lane.channel;channel.keys[at->key].value=std::move(value);
        const FunctionTarget address{at->owner,lane.name};
        if(lane.kind==8) function_integer_tracks_.insert_or_assign(address,IntegerTrack(channel));
        else function_float_tracks_.insert_or_assign(address,FloatTrack(channel));
        lane.channel=std::move(channel);
    }
}
bool Instance::retime_named_key(std::size_t container,const std::string& name,float seconds) {
    if(!std::isfinite(seconds) || seconds<0 || name.empty() || name.find('\0')!=name.npos)
        throw std::invalid_argument("invalid key retiming");
    const auto at=locate_named_key(source_,container,name,geometry_channel_overrides_);
    if(!at) return false;
    const auto ordered=[](const scene::Channel& channel) {
        return std::is_sorted(channel.keys.begin(),channel.keys.end(),[](const auto& a,const auto& b){return a.time<b.time;});
    };
    if(at->family==0) {
        auto& target=source_.containers[container].channels[at->lane];
        auto channel=target;channel.keys[at->key].time=seconds;
        if(!ordered(channel)) throw std::invalid_argument("crossing key times require unordered-curve reconstruction");
        const Target address{container,channel.property};
        if(channel.property==5) float_tracks_.insert_or_assign(address,FloatTrack(channel));
        else if(channel.property==3) scale_tracks_.insert_or_assign(address,ScaleTrack(channel));
        else if(channel.property==2) rotation_tracks_.insert_or_assign(address,RotationTrack(channel));
        else tracks_.insert_or_assign(address,PositionTrack(channel));
        target=std::move(channel);
    } else if(at->family==1) {
        const auto& lane=source_.containers[container].geometry_parameter_channels[at->lane];
        const FunctionTarget address{container,lane.name};
        if(!geometry_float_tracks_.contains(address) && !geometry_integer_tracks_.contains(address))
            throw std::invalid_argument("geometry key lane has no supported runtime track");
        auto channel=geometry_channel_overrides_.contains(address)?geometry_channel_overrides_.at(address):lane.channel;
        channel.keys[at->key].time=seconds;
        if(!ordered(channel)) throw std::invalid_argument("crossing geometry-key times require unordered-curve reconstruction");
        if(lane.kind==3) geometry_float_tracks_.insert_or_assign(address,FloatTrack(channel));
        else geometry_integer_tracks_.insert_or_assign(address,IntegerTrack(channel));
        geometry_channel_overrides_.insert_or_assign(address,std::move(channel));
    } else {
        auto& lane=source_.function_plugins[at->owner].parameter_channels[at->lane];
        auto channel=lane.channel;channel.keys[at->key].time=seconds;
        if(!ordered(channel)) throw std::invalid_argument("crossing key times require unordered-curve reconstruction");
        const FunctionTarget address{at->owner,lane.name};
        if(lane.kind==8) function_integer_tracks_.insert_or_assign(address,IntegerTrack(channel));
        else function_float_tracks_.insert_or_assign(address,FloatTrack(channel));
        lane.channel=std::move(channel);
    }
    return true;
}
bool Instance::follow_document(std::size_t container,const scene::Container& d,const std::string& part,std::string& why) {
    if(container>=source_.containers.size() || removed_[container]) {why="invalid container";return false;}
    auto& r=source_.containers[container];
    const auto refresh_bounds=[&] {
        for(std::size_t director=0;director<playback_.size();++director) refresh_director_bounds(director);
    };
    const auto erase_container_tracks=[&](auto& tracks) {
        for(auto at=tracks.lower_bound(Target{container,0});
            at!=tracks.end() && at->first.first==container;)
            at=tracks.erase(at);
    };
    const auto erase_named_tracks=[&](auto& tracks) {
        for(auto at=tracks.lower_bound(FunctionTarget{container,std::string()});
            at!=tracks.end() && at->first.first==container;)
            at=tracks.erase(at);
    };
    try {
        if(part=="NAME") {
            if(r.name!=d.name) set_container_name(container,d.name);
            return true;
        }
        if(part=="ACTIVE") {
            const bool want=d.visible;
            if(want!=visible(container)) set_visible(container,want);
            return true;
        }
        if(part=="MATERIAL") {
            r.material_enabled=d.material_enabled;
            r.material_reference=d.material_reference;
            r.color=d.color;
            r.material_state=d.material_state;
            r.material_lit=d.material_lit;
            material_overrides_.erase(container);
            return true;
        }
        if(part=="TRANSFORMATION") {
            const std::optional<scene::Vec3> scene::Transform::* fields[4]={&scene::Transform::position,&scene::Transform::rotation,&scene::Transform::scaling,&scene::Transform::center};
            for(std::uint8_t p=0;p<4;++p) {
                const auto& want=d.transform.*fields[p];
                const auto& have=r.transform.*fields[p];
                if(want && (!have || have->x!=want->x || have->y!=want->y || have->z!=want->z))
                    command_transform_vector(container,std::uint8_t(p+1),*want);
            }
            return true;
        }
        if(part=="ALPHA") {
            r.alpha_active=d.alpha_active;
            r.alpha_animated=d.alpha_animated;
            r.transform.alpha=d.transform.alpha;
            std::erase_if(r.channels,[](const scene::Channel& channel){return channel.property==5;});
            for(const auto& channel:d.channels) if(channel.property==5) r.channels.push_back(channel);
            float_tracks_.erase(Target{container,5});
            for(const auto& channel:r.channels)
                if(channel.property==5 && !channel.keys.empty()) {float_tracks_.insert_or_assign(Target{container,5},FloatTrack(channel));break;}
            if(d.transform.alpha) {
                pose_[container].alpha=d.transform.alpha;
                evaluated_pose_[container].alpha=d.transform.alpha;
            } else {
                pose_[container].alpha.reset();
                evaluated_pose_[container].alpha.reset();
            }
            return true;
        }
        if(part=="KEY") {
            r.key_active=d.key_active;
            r.key=d.key;
            return true;
        }
        if(part=="EXPERT") {
            r.expert_active=d.expert_active;
            r.expert=d.expert;
            return true;
        }
        if(part=="WINDOW_MASK") {
            r.window_mask_active=d.window_mask_active;
            r.window_mask=d.window_mask;
            window_masks_[container]=d.window_mask;
            erase_container_tracks(window_mask_tracks_);
            if(d.window_mask) for(std::uint8_t p=0;p<4;++p)
                if(!d.window_mask->channels[p].keys.empty())
                    window_mask_tracks_.insert_or_assign(Target{container,p},FloatTrack(d.window_mask->channels[p]));
            return true;
        }
        if(part=="SHADER") {
            r.shader_active=d.shader_active;
            r.shader=d.shader;
            shader_floats_[container]=d.shader?d.shader->floats:std::map<std::string,float>{};
            erase_named_tracks(shader_float_tracks_);
            if(d.shader) for(const auto& lane:d.shader->parameter_channels)
                if(lane.kind==3 && !lane.channel.keys.empty() && d.shader->floats.contains(lane.name))
                    shader_float_tracks_.insert_or_assign(FunctionTarget{container,lane.name},FloatTrack(lane.channel));
            return true;
        }
        if(part=="EXTRUSION") {
            r.extrusion_active=d.extrusion_active;
            r.has_extrusion=d.has_extrusion;
            r.extrusion=d.extrusion;
            return true;
        }
        if(part=="MASK_SOURCE") {
            r.cache_source_active=d.cache_source_active;
            r.cache_source_layer=d.cache_source_layer;
            return true;
        }
        if(part=="MASK_TARGET") {
            r.cache_target_active=d.cache_target_active;
            r.cache_target_layer=d.cache_target_layer;
            return true;
        }
        if(part=="PRIORITY") {r.priority_active=d.priority_active;return true;}
        if(part=="ROTATION_ORDER") {r.reverse_rotation_order=d.reverse_rotation_order;return true;}
        if(part=="GEOREF") {
            r.georeference=d.georeference;
            r.georeference_active=d.georeference_active;
            return true;
        }
        if(part=="TEXTURE" || part=="IMAGE") {
            r.texture_active=d.texture_active;
            r.texture_state=d.texture_state;
            r.texture_refs=d.texture_refs;
            r.embedded_image=d.embedded_image;
            r.texture_channels=d.texture_channels;
            r.texture_load_order=d.texture_load_order;
            erase_container_tracks(texture_tracks_);
            for(const auto& channel:d.texture_channels)
                if(!channel.keys.empty()) texture_tracks_.insert_or_assign(Target{container,channel.property},FloatTrack(channel));
            for(auto at=texture_values_.lower_bound(Target{container,0});at!=texture_values_.end() && at->first.first==container;)
                at=texture_values_.erase(at);
            const bool present=d.texture_state.has_value() || !d.texture_refs.empty() || d.texture_active || d.embedded_image.has_value();
            if(!present) {
                texture_created_pictures_[container].reset();
                texture_images_[container].clear();
                texture_qualities_[container]=3;
                texture_mappings_.erase(container);
                return true;
            }
            const std::string want_ref=d.texture_refs.empty()?std::string():d.texture_refs.front();
            const bool want_created=!d.texture_refs.empty() && (want_ref.empty() || (want_ref.size()>1 && want_ref[0]=='#'));
            const bool ref_changed=want_ref!=texture_images_[container] || want_created!=bool(texture_created_pictures_[container]);
            if(ref_changed) {
                texture_created_pictures_[container].reset();
                texture_images_[container].clear();
                texture_qualities_[container]=3;
                initialize_texture(container);
            }
            if(d.texture_state) set_texture_mapping(container,*d.texture_state);
            else {
                texture_mappings_.erase(container);
                set_texture_quality(container,3);
            }
            return true;
        }
        if(part=="GEOM") {
            r.geometry_kind=d.geometry_kind;
            r.text_state=d.text_state;
            r.polygon=d.polygon;
            r.geometry_detail_setting=d.geometry_detail_setting;
            r.geometry_lod_scale=d.geometry_lod_scale;
            r.geometry_parameters=d.geometry_parameters;
            r.geometry_parameter_channels=d.geometry_parameter_channels;
            r.geometry_colors=d.geometry_colors;
            r.geometry_data=d.geometry_data;
            r.geometry_strings=d.geometry_strings;
            r.plugin_names=d.plugin_names;
            r.geometry_active=d.geometry_active;
            r.pool_geometry_reference=d.pool_geometry_reference;
            texts_.erase(container);
            geometry_values_[container]=d.geometry_parameters;
            erase_named_tracks(geometry_float_tracks_);
            erase_named_tracks(geometry_integer_tracks_);
            for(auto at=geometry_channel_overrides_.lower_bound(FunctionTarget{container,std::string()});
                at!=geometry_channel_overrides_.end() && at->first.first==container;)
                at=geometry_channel_overrides_.erase(at);
            for(const auto& lane:d.geometry_parameter_channels) {
                if(lane.channel.keys.empty() || !d.geometry_parameters.contains(lane.name)) continue;
                if(lane.kind==3) geometry_float_tracks_.insert_or_assign(FunctionTarget{container,lane.name},FloatTrack(lane.channel));
                else if(lane.kind==8) geometry_integer_tracks_.insert_or_assign(FunctionTarget{container,lane.name},IntegerTrack(lane.channel));
            }
            refresh_bounds();
            return true;
        }
        if(part=="ANIMATION") {
            r.animation_block=d.animation_block;
            r.animation_offset=d.animation_offset;
            r.channels=d.channels;
            std::erase_if(float_tracks_,[&](const auto& item){return item.first.first==container && item.first.second==5;});
            for(auto at=tracks_.lower_bound(Target{container,0});at!=tracks_.end() && at->first.first==container;) at=tracks_.erase(at);
            for(auto at=scale_tracks_.lower_bound(Target{container,0});at!=scale_tracks_.end() && at->first.first==container;) at=scale_tracks_.erase(at);
            for(auto at=rotation_tracks_.lower_bound(Target{container,0});at!=rotation_tracks_.end() && at->first.first==container;) at=rotation_tracks_.erase(at);
            if(d.animation_offset!=0) animation_offsets_[container]=d.animation_offset;
            else animation_offsets_.erase(container);
            for(const auto& channel:r.channels) {
                if(channel.keys.empty()) continue;
                if(channel.property==5) float_tracks_.insert_or_assign(Target{container,5},FloatTrack(channel));
                else if(channel.property==3) scale_tracks_.insert_or_assign(Target{container,3},ScaleTrack(channel));
                else if(channel.property==2) rotation_tracks_.insert_or_assign(Target{container,2},RotationTrack(channel));
                else if(channel.property>=1 && channel.property<=4) tracks_.insert_or_assign(Target{container,channel.property},PositionTrack(channel));
                else {why="unsupported container channel family";return false;}
            }
            r.texture_channels=d.texture_channels;
            erase_container_tracks(texture_tracks_);
            for(const auto& channel:d.texture_channels)
                if(!channel.keys.empty()) texture_tracks_.insert_or_assign(Target{container,channel.property},FloatTrack(channel));
            r.window_mask=d.window_mask;
            window_masks_[container]=d.window_mask;
            erase_container_tracks(window_mask_tracks_);
            if(d.window_mask) for(std::uint8_t p=0;p<4;++p)
                if(!d.window_mask->channels[p].keys.empty())
                    window_mask_tracks_.insert_or_assign(Target{container,p},FloatTrack(d.window_mask->channels[p]));
            r.shader=d.shader;
            shader_floats_[container]=d.shader?d.shader->floats:std::map<std::string,float>{};
            erase_named_tracks(shader_float_tracks_);
            if(d.shader) for(const auto& lane:d.shader->parameter_channels)
                if(lane.kind==3 && !lane.channel.keys.empty() && d.shader->floats.contains(lane.name))
                    shader_float_tracks_.insert_or_assign(FunctionTarget{container,lane.name},FloatTrack(lane.channel));
            r.geometry_parameter_channels=d.geometry_parameter_channels;
            erase_named_tracks(geometry_float_tracks_);
            erase_named_tracks(geometry_integer_tracks_);
            for(auto at=geometry_channel_overrides_.lower_bound(FunctionTarget{container,std::string()});
                at!=geometry_channel_overrides_.end() && at->first.first==container;)
                at=geometry_channel_overrides_.erase(at);
            for(const auto& lane:d.geometry_parameter_channels) {
                if(lane.channel.keys.empty() || !r.geometry_parameters.contains(lane.name)) continue;
                if(lane.kind==3) geometry_float_tracks_.insert_or_assign(FunctionTarget{container,lane.name},FloatTrack(lane.channel));
                else if(lane.kind==8) geometry_integer_tracks_.insert_or_assign(FunctionTarget{container,lane.name},IntegerTrack(lane.channel));
            }
            r.alpha_animated=d.alpha_animated;
            refresh_bounds();
            return true;
        }
    } catch(const std::exception& e) {
        why=e.what();
        return false;
    }
    why="part "+part+" is not followed";
    return false;
}

bool Instance::follow_function_plugin_document(std::size_t plugin,const scene::FunctionPlugin& d,std::string& why) {
    if(plugin>=source_.function_plugins.size() || removed_function_plugins_.contains(plugin)) {why="invalid function plugin";return false;}
    auto& p=source_.function_plugins[plugin];
    try {
        p.stored_flag=d.stored_flag;
        p.has_animation=d.has_animation;
        p.parameter_channels=d.parameter_channels;
        p.push_button_channels=d.push_button_channels;
        for(auto at=function_integer_tracks_.lower_bound(FunctionTarget{plugin,std::string()});
            at!=function_integer_tracks_.end() && at->first.first==plugin;) at=function_integer_tracks_.erase(at);
        for(auto at=function_float_tracks_.lower_bound(FunctionTarget{plugin,std::string()});
            at!=function_float_tracks_.end() && at->first.first==plugin;) at=function_float_tracks_.erase(at);
        for(const auto& binding:p.parameter_channels) {
            if(binding.kind==8 && !binding.channel.keys.empty() && function_integer(plugin,binding.name))
                function_integer_tracks_.insert_or_assign({plugin,binding.name},IntegerTrack(binding.channel));
            if(binding.kind==3 && !binding.channel.keys.empty() && function_float(plugin,binding.name))
                function_float_tracks_.insert_or_assign({plugin,binding.name},FloatTrack(binding.channel));
        }
        std::erase_if(push_button_lanes_,[&](const PushButtonLane& lane){return lane.plugin==plugin;});
        for(const auto& lane:p.push_button_channels)
            push_button_lanes_.push_back({plugin,lane.name,EventState(lane.keys)});
        for(std::size_t director=0;director<playback_.size();++director) refresh_director_bounds(director);
        return true;
    } catch(const std::exception& e) {
        why=e.what();
        return false;
    }
}

bool Instance::remove_function_plugin(std::size_t plugin) {
    if(plugin>=source_.function_plugins.size() || removed_function_plugins_.contains(plugin)) return false;
    removed_function_plugins_.insert(plugin);
    auto& p=source_.function_plugins[plugin];
    p.container.reset();
    p.name.clear();
    p.stored_flag=0;
    p.has_animation=false;
    p.parameters.clear();
    p.parameter_channels.clear();
    p.push_button_channels.clear();
    for(auto at=function_integer_tracks_.lower_bound(FunctionTarget{plugin,std::string()});
        at!=function_integer_tracks_.end() && at->first.first==plugin;) at=function_integer_tracks_.erase(at);
    for(auto at=function_float_tracks_.lower_bound(FunctionTarget{plugin,std::string()});
        at!=function_float_tracks_.end() && at->first.first==plugin;) at=function_float_tracks_.erase(at);
    for(auto at=function_integer_values_.lower_bound(FunctionTarget{plugin,std::string()});
        at!=function_integer_values_.end() && at->first.first==plugin;) at=function_integer_values_.erase(at);
    for(auto at=function_float_values_.lower_bound(FunctionTarget{plugin,std::string()});
        at!=function_float_values_.end() && at->first.first==plugin;) at=function_float_values_.erase(at);
    for(auto at=function_bool_values_.lower_bound(FunctionTarget{plugin,std::string()});
        at!=function_bool_values_.end() && at->first.first==plugin;) at=function_bool_values_.erase(at);
    for(auto at=function_string_values_.lower_bound(FunctionTarget{plugin,std::string()});
        at!=function_string_values_.end() && at->first.first==plugin;) at=function_string_values_.erase(at);
    std::erase_if(push_button_lanes_,[&](const PushButtonLane& lane){return lane.plugin==plugin;});
    if(plugin<function_owners_.size()) function_owners_[plugin].reset();
    for(std::size_t director=0;director<playback_.size();++director) refresh_director_bounds(director);
    return true;
}

void Instance::configure_playback(double period) {
    const auto bounds=animation_bounds();
    std::vector<DirectorPlayback> clocks;
    for(std::size_t d=0;d<bounds.size();++d)
    {
        clocks.emplace_back(period,bounds[d].first,bounds[d].second,directors_[d].start);
        clocks.back().set_events(directors_[d].events);
        clocks.back().set_actions(directors_[d].actions);
    }
    // Validate even an empty stage's rate.
    (void)DirectorPlayback(period,0,0,0);
    playback_ = std::move(clocks);
    playback_configured_ = true;
}

double Instance::stage_animation_end() const {
    double end=0;
    for(const auto& bounds:animation_bounds()) end=std::max(end,bounds.second);
    return end;
}

const DirectorPlayback& Instance::playback(std::size_t director) const {
    if (director >= playback_.size()) throw std::invalid_argument("configure playback rate and select a valid director");
    return playback_[director];
}

void Instance::apply_director_pose(std::size_t director, double seconds) {
    const auto local = std::max(0.0, seconds - directors_[director].start);
    const auto geometry_sample=[&](const auto& tracks) {
        for(const auto& [target,track]:tracks) {
            if(owners_[target.first]!=director) continue;
            if(const auto value=track.sample(local-container_offset(target.first))) geometry_values_[target.first][target.second]=static_cast<float>(*value);
        }
    };
    geometry_sample(geometry_float_tracks_);geometry_sample(geometry_integer_tracks_);
    for(const auto& [target,track]:shader_float_tracks_) {
        if(owners_[target.first]!=director) continue;
        if(const auto value=track.sample(local-container_offset(target.first))) shader_floats_[target.first][target.second]=float(*value);
    }
    for(const auto& [target,track]:window_mask_tracks_) {
        if(owners_[target.first]!=director) continue;
        if(const auto value=track.sample(local-container_offset(target.first))) {
            auto& mask=*window_masks_[target.first];
            const std::array<float*,4> fields{&mask.x,&mask.y,&mask.width,&mask.height};
            *fields[target.second]=*value;
        }
    }
    for(const auto& [target,track]:texture_tracks_) {
        if(owners_[target.first]!=director) continue;
        if(const auto value=track.sample(local-container_offset(target.first))) texture_values_[target]=*value;
    }
    for(const auto& [target,track]:function_float_tracks_) {
        if(function_owners_[target.first]!=director) continue;
        if(const auto value=track.sample(local-function_offset(target.first))) function_float_values_[target]=*value;
    }
    for(const auto& [target,track]:function_integer_tracks_) {
        if(function_owners_[target.first]!=director) continue;
        if(const auto value=track.sample(local-function_offset(target.first))) function_integer_values_[target]=*value;
    }
    animate_push_buttons(director,local,push_button_active_.value_or(director<playback_.size() && playback_[director].active()));
    for (const auto& [target, track] : tracks_) {
        if (owners_[target.first] != director) continue;
        if (const auto value = track.sample(local-container_offset(target.first))) write(evaluated_pose_[target.first], target.second, *value);
    }
    for (const auto& [target, track] : scale_tracks_) {
        if (owners_[target.first] != director) continue;
        if (const auto value = track.sample(local-container_offset(target.first))) write(evaluated_pose_[target.first], target.second, *value);
    }
    for (const auto& [target, track] : rotation_tracks_) {
        if (owners_[target.first] != director) continue;
        if (const auto value = track.sample(local-container_offset(target.first))) write(evaluated_pose_[target.first], target.second, *value);
    }
    for(const auto& [target,track]:float_tracks_) {
        if(owners_[target.first]!=director) continue;
        if(const auto value=track.sample(local-container_offset(target.first))) evaluated_pose_[target.first].alpha=std::clamp(*value/100.0f,0.0f,1.0f);
    }
    for (std::size_t i = 0; i < pose_.size(); ++i) {
        if (owners_[i] == director) pose_[i] = evaluated_pose_[i];
    }
    for (const auto& [target, value] : overrides_) {
        if (owners_[target.first] == director) write(pose_[target.first], target.second, value);
    }
}

void Instance::show_director(std::size_t director, double seconds) {
    (void)playback(director);
    refresh_director_bounds(director);
    apply_director_pose(director, playback_[director].show(seconds));
}
void Instance::start_director(std::size_t director, std::uint32_t retrace, bool reverse) {
    (void)playback(director);
    refresh_director_bounds(director);
    apply_start_pose(director, playback_[director].start(retrace,reverse));
}
int Instance::continue_director(std::size_t director, std::uint32_t retrace, bool reverse) {
    (void)playback(director);
    // CONTINUE REVERSE reads get_end() (the actor bounds) for master_time_reverse.
    if (reverse) refresh_director_bounds(director);
    const auto result = reverse ? playback_[director].resume_reverse(retrace) : playback_[director].resume(retrace);
    if (result != 1) apply_start_pose(director, playback_[director].pose_time());
    return result;
}
// AN_FUNC_PLUGIN::Animate 440F70 case 6, per push button lane of a plugin whose container's director this is:
// while the director runs, AN_CHANNEL_EVENT::check_for_event 41D6B0 (the STOP keys, met from above in reverse,
// direction-gated) and, when it meets one, the plugin's exec_action with the button (here: an event the engine
// runs as INVOKE); while it does not run, AN_CHANNEL_EVENT::Reset 41D530 at the time. The time is the container's
// animation time (AN_CONTAINER::Animate: director time - offset).
// Not reproduced: check_for_event writes the key's time back into Animate's `time`, so the plugin's later
// parameter channels animate at the key time in that field; a NEXT key calls CVPlayList::nextTag (the playlist,
// not the director).
void Instance::animate_push_buttons(std::size_t director,double local,bool active) {
    for(auto& lane:push_button_lanes_) {
        if(function_owners_[lane.plugin]!=director) continue;
        const double time=local-function_offset(lane.plugin);
        const bool reverse=director<playback_.size() && playback_[director].reverse();
        // Start / Continue / GOTO pose the director through set_timeline before is_active is set (43A490,
        // 43A680): the lanes are Reset at that pose, so a key at the start time does not fire.
        if(!active || posing_start_) {lane.events.reset(time,reverse);continue;}
        if(const auto key=lane.events.stop(time,reverse)) push_button_events_.push_back({lane.plugin,lane.name,*key});
    }
}
void Instance::apply_start_pose(std::size_t director,double seconds) {
    posing_start_=true;
    try {apply_director_pose(director,seconds);} catch(...) {posing_start_=false;throw;}
    posing_start_=false;
}
void Instance::start_stage(std::uint32_t retrace, bool reverse) {
    // 45D030: master_time_4 = get_animation_end() only when reverse, then per director
    // master_time_reverse = master_time_4 and AN_DIRECTOR::Start_animation(reverse, use_stops).
    const std::optional<double> master = reverse ? std::optional<double>(stage_animation_end()) : std::nullopt;
    for(std::size_t director=0;director<directors_.size();++director) {
        (void)playback(director);
        refresh_director_bounds(director);
        apply_start_pose(director, playback_[director].start(retrace,reverse,master));
    }
}
int Instance::continue_stage(std::uint32_t retrace, bool reverse) {
    // 45D0C0: as Start; master_time_reverse is written before Continue_animation, which returns 1
    // at once for a running director (the new span is then used by its next Update).
    const double master = reverse ? stage_animation_end() : 0.0;
    int first = -1;
    for(std::size_t director=0;director<directors_.size();++director) {
        (void)playback(director);
        if(reverse) {refresh_director_bounds(director);playback_[director].set_reverse_span(master);}
        const auto result = playback_[director].resume(retrace,reverse);
        if (result != 1) apply_start_pose(director, playback_[director].pose_time());
        if(first==-1) first=result;
    }
    return first;
}
void Instance::stop_director(std::size_t director) {
    (void)playback(director);
    refresh_director_bounds(director);
    apply_director_pose(director, playback_[director].stop());
}
bool Instance::set_event_pause_length(std::size_t director,std::string_view event,float seconds) {
    if(director>=directors_.size()) throw std::invalid_argument("director index out of range");
    if(!std::isfinite(seconds)) throw std::invalid_argument("nonfinite pause length");
    auto& events=directors_[director].events;
    for(std::size_t key=0;key<events.size();++key) {
        if(events[key].name!=event) continue;
        events[key].pause_length=seconds;
        if(director<playback_.size()) playback_[director].set_event_pause_length(key,seconds);
        return true;
    }
    return false;
}
std::size_t Instance::add_director_event(std::size_t director,double time,std::optional<std::string_view> type) {
    if(director>=directors_.size()) throw std::invalid_argument("director index out of range");
    if(!std::isfinite(time)) throw std::invalid_argument("nonfinite event time");
    auto& events=directors_[director].events;
    std::size_t at=0;
    for(;at<events.size();++at) {
        if(std::fabs(float(events[at].time)-float(time))<=0.0099999998) break;
        if(events[at].time>time) {events.insert(events.begin()+std::ptrdiff_t(at),scene::EventKey{time,0,0,0,{}});break;}
    }
    if(at==events.size()) events.push_back(scene::EventKey{time,0,0,0,{}});
    if(type) {
        // AN_KEY_EVENT::set_value 41C8D0.
        auto& value=events[at].value;
        if(*type=="STOP") value=0;
        else if(*type=="TAG") value=1;
        else if(*type=="PAUSE") value=3;
        else value=*type=="NEXT"?4:2;
    }
    if(director<playback_.size()) playback_[director].set_events(events);
    return at;
}
void Instance::set_director_event(std::size_t director,std::size_t key,scene::EventKey value) {
    auto& events=directors_.at(director).events;
    events.at(key)=std::move(value);
    if(director<playback_.size()) playback_[director].set_events(events);
}
std::pair<double,double> Instance::director_bounds(std::size_t director) const {
    return animation_bounds().at(director);
}
void Instance::set_extra_director_bounds(std::size_t director,std::string key,std::optional<std::pair<double,double>> local) {
    if(director>=directors_.size()) throw std::invalid_argument("director index out of range");
    if(local) extra_bounds_[{director,std::move(key)}]=*local;
    else extra_bounds_.erase({director,std::move(key)});
}
void Instance::goto_director_section(std::size_t director,std::string_view from,
                                    std::string_view to,std::uint32_t retrace) {
    (void)playback(director);
    const auto section=named_event_section(directors_[director].events,from,to);
    if(!section) throw std::invalid_argument("GOTO_TRIO named section not found");
    auto next=playback_[director];
    const auto bounds=animation_bounds();
    next.set_bounds(bounds[director].first,bounds[director].second);
    const auto time=next.goto_trio(section->from,section->to,retrace);
    playback_[director]=std::move(next);
    apply_start_pose(director,time);
}
void Instance::tick(std::uint32_t retrace) {
    if (!playback_configured_) throw std::invalid_argument("configure playback rate first");
    ++field_ticks_;
    tick_retrace_ = retrace;
    auto next = playback_; // validate all clocks before committing any changes
    std::vector<std::optional<double>> times;
    // AN_DIRECTOR::Update returns 0 only when the director was inactive on entry (see runtime.hpp).
    bool any_active = false;
    for (const auto& clock : next) any_active = any_active || clock.active();
    std::vector<bool> was_active;
    for (const auto& clock : next) was_active.push_back(clock.active());
    for (auto& clock : next) times.push_back(clock.tick(retrace));
    playback_ = std::move(next);
    for (std::size_t i = 0; i < times.size(); ++i) if (times[i]) {
        // AN_DIRECTOR::Update 439100 animates the last pose of a play (END_FORWARD / END_REVERSE / a stop
        // event) through set_timeline while is_active is still set, and clears it afterwards.
        push_button_active_ = was_active[i];
        try {apply_director_pose(i, *times[i]);} catch(...) {push_button_active_.reset();throw;}
        push_button_active_.reset();
    }
    if (any_active) ++scene_changes_; // AN_STAGE::Update 45CD90: set_changed(stage->parent)
}

void Instance::set_stage_changed() { ++scene_changes_; }

std::vector<Instance::FiredAction> Instance::take_fired_actions() {
    std::vector<FiredAction> out;
    for(std::size_t d=0;d<playback_.size();++d)
        for(auto& fired:playback_[d].take_fired_actions()) out.push_back({d,std::move(fired)});
    return out;
}

void Instance::set_override(std::size_t container, std::uint8_t property, Point value) {
    if (container >= pose_.size() || property < 1 || property > 5 ||
        !std::all_of(value.begin(), value.end(), [](double v) {
            return std::isfinite(v) && std::abs(v) <= std::numeric_limits<float>::max();
        })) {
        throw std::invalid_argument("invalid property override");
    }
    overrides_[{container, property}] = value;
    write(pose_[container], property, value);
}

std::int32_t Instance::scene_change_counter() const {return std::bit_cast<std::int32_t>(scene_changes_);}
std::int32_t Instance::container_change_counter(std::size_t container) const {
    return std::bit_cast<std::int32_t>(container_changes_.at(container));
}
std::int32_t Instance::position_change_counter(std::size_t container) const {
    return transform_vector_change_counter(container,1);
}
std::int32_t Instance::transform_change_counter(std::size_t container) const {
    return std::bit_cast<std::int32_t>(transform_changes_.at(container));
}
std::int32_t Instance::transform_vector_change_counter(std::size_t container,std::uint8_t property) const {
    if(property<1 || property>4) throw std::invalid_argument("invalid transform counter property");
    return std::bit_cast<std::int32_t>(transform_vector_changes_.at(container)[property-1]);
}
void Instance::command_position(std::size_t container,scene::Vec3 value) {
    command_transform_vector(container,1,value);
}
void Instance::command_transform_vector(std::size_t container,std::uint8_t property,scene::Vec3 value) {
    if(container>=pose_.size() || property<1 || property>4 ||
       !std::isfinite(value.x) || !std::isfinite(value.y) || !std::isfinite(value.z))
        throw std::invalid_argument("invalid transform vector command");
    if(overrides_.contains({container,property}))
        throw std::invalid_argument("clear diagnostic property override before issuing a transform command");
    // Validate the ownership path before modifying coordinates or counters.
    // Intermediate list objects are not exposed here; each
    // container ancestor and the scene occur once in the ordinary owner chain.
    std::vector<std::size_t> ancestors;
    for(std::optional<std::size_t> owner=container;owner;owner=source_.containers[*owner].parent) {
        if(*owner>=pose_.size() || ancestors.size()>=pose_.size())
            throw std::invalid_argument("invalid transform command ownership chain");
        ancestors.push_back(*owner);
    }
    const Point xyz{value.x,value.y,value.z};
    write(source_.containers[container].transform,property,xyz);
    write(evaluated_pose_[container],property,xyz);
    write(pose_[container],property,xyz);
    // Full SET paths 617800/63DBC0/63E760/540160 all call 5E1F90,
    // including repeated identical values. No rotation wrapping/scale clamp.
    ++transform_vector_changes_[container][property-1];
    ++transform_changes_[container];
    for(auto owner:ancestors) ++container_changes_[owner];
    ++scene_changes_;
}

void Instance::clear_override(std::size_t container, std::uint8_t property) {
    if (container >= pose_.size() || property < 1 || property > 5) {
        throw std::invalid_argument("invalid property override target");
    }
    overrides_.erase({container, property});
    {
        pose_[container] = evaluated_pose_[container];
        for (const auto& [target, value] : overrides_) {
            if (target.first == container) write(pose_[container], target.second, value);
        }
    }
}

std::vector<PerFieldStep> per_field_order(const Instance& instance) {
    const auto& source=instance.source();
    std::vector<std::vector<std::size_t>> functions(source.containers.size());
    std::vector<PerFieldStep> order;
    for(std::size_t i=0;i<source.function_plugins.size();++i) {
        if(instance.function_plugin_removed(i)) continue;
        const auto& owner=source.function_plugins[i].container;
        if(!owner) order.push_back({std::size_t(-1),i});
        else if(*owner<functions.size()) functions[*owner].push_back(i);
    }
    const auto walk=[&](const auto& self,std::size_t container) -> void {
        if(functions[container].empty() && !instance.visible(container)) return;
        order.push_back({container,std::nullopt});
        for(const auto plugin:functions[container]) order.push_back({container,plugin});
        for(const auto child:source.containers[container].children) self(self,child);
    };
    for(const auto root:source.roots) walk(walk,root);
    return order;
}

} // namespace videlicet::runtime
