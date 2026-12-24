// Field level comparison of two scene documents. Used to classify differences between a built scene and the corpus original, and
// to check the native constructor defaults against the corpus. Deterministic order (declaration order of the model).
#include "videlicet/scene_edit.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <type_traits>

namespace videlicet::scene_edit {
namespace {

using namespace doc;

struct Ctx {
    std::vector<std::string>* out;
    std::size_t limit;
    std::string path;
    bool full() const { return out->size() >= limit; }
    void report(const std::string& text) {
        if (!full()) out->push_back(path + ": " + text);
    }
};

struct Scope {  // appends a path component for the lifetime of the scope
    Ctx& c;
    std::size_t saved;
    Scope(Ctx& ctx, const std::string& name) : c(ctx), saved(ctx.path.size()) {
        if (!c.path.empty()) c.path += '.';
        c.path += name;
    }
    ~Scope() { c.path.resize(saved); }
};

template <class T>
std::string fmt(const T& v) {
    if constexpr (std::is_same_v<T, std::string>) return "\"" + v + "\"";
    else if constexpr (std::is_same_v<T, Flag>) return std::to_string(int(v.byte)) + "b";
    else if constexpr (std::is_floating_point_v<T>) {
        char buf[48];
        std::snprintf(buf, sizeof buf, "%.9g", double(v));
        return buf;
    } else if constexpr (std::is_enum_v<T>) return std::to_string(int(v));
    else if constexpr (std::is_arithmetic_v<T>) return std::to_string(v);
    else return "<value>";
}

template <class T> struct is_optional : std::false_type {};
template <class T> struct is_optional<std::optional<T>> : std::true_type {};
template <class T> struct is_vector : std::false_type {};
template <class T> struct is_vector<std::vector<T>> : std::true_type {};
template <class T> struct is_array : std::false_type {};
template <class T, std::size_t N> struct is_array<std::array<T, N>> : std::true_type {};
template <class T> struct is_variant : std::false_type {};
template <class... T> struct is_variant<std::variant<T...>> : std::true_type {};

template <class T> void cmp(Ctx& c, const std::string& name, const T& a, const T& b);

template <class T>
bool bits_equal(const T& a, const T& b) {
    if constexpr (std::is_floating_point_v<T>) return std::memcmp(&a, &b, sizeof(T)) == 0;
    else return a == b;
}

// Struct diffs are declared below; the generic cmp dispatches to them with ADL-free overloads.
#define FIELD(x) cmp(c, #x, a.x, b.x)

void fields(Ctx& c, const Vec3& a, const Vec3& b) { FIELD(x); FIELD(y); FIELD(z); }
void fields(Ctx& c, const BezierHandle& a, const BezierHandle& b) {
    FIELD(left_angle); FIELD(left_weight); FIELD(left_mode); FIELD(right_angle); FIELD(right_weight); FIELD(right_mode); FIELD(lock_mode);
}
void fields(Ctx& c, const Scaling& a, const Scaling& b) { FIELD(x); FIELD(y); FIELD(z); FIELD(locking); }
void fields(Ctx& c, const AnimKey& a, const AnimKey& b) {
    FIELD(time); FIELD(name); FIELD(value); FIELD(handle); FIELD(speed_handle); FIELD(locked); FIELD(use_speed_handle); FIELD(rotation);
    FIELD(extra_spins); FIELD(interpolation); FIELD(scale); FIELD(direction); FIELD(pause_length); FIELD(text); FIELD(mode);
    FIELD(count_down_value); FIELD(use_count_down); FIELD(clipname); FIELD(timecode_start); FIELD(timecode_end);
}
void fields(Ctx& c, const AnimChannel& a, const AnimChannel& b) {
    FIELD(kind); FIELD(swing); FIELD(loop); FIELD(loop_counter); FIELD(closed); FIELD(keys);
}
void fields(Ctx& c, const AnimGroup& a, const AnimGroup& b) { FIELD(kind); FIELD(channels); }
void fields(Ctx& c, const NamedChannel& a, const NamedChannel& b) { FIELD(name); FIELD(channel); }
void fields(Ctx& c, const NamedChannels& a, const NamedChannels& b) { FIELD(channels); }
void fields(Ctx& c, const PosXyz& a, const PosXyz& b) { FIELD(pos); FIELD(animation); }
void fields(Ctx& c, const RotationDoc& a, const RotationDoc& b) { FIELD(rot); FIELD(animation); }
void fields(Ctx& c, const ScalingDoc& a, const ScalingDoc& b) { FIELD(scale); FIELD(locking); FIELD(animation); }
void fields(Ctx& c, const TransformationDoc& a, const TransformationDoc& b) {
    FIELD(position); FIELD(rotation); FIELD(scaling); FIELD(center); FIELD(auto_rotation); FIELD(billboard_axis);
}
void fields(Ctx& c, const MaterialDoc& a, const MaterialDoc& b) {
    FIELD(ambient); FIELD(diffuse); FIELD(emission); FIELD(specular); FIELD(shininess); FIELD(color); FIELD(alpha); FIELD(enlighted); FIELD(animation);
}
void fields(Ctx& c, const KeyDoc& a, const KeyDoc& b) {
    FIELD(use_rgb); FIELD(use_key); FIELD(automatic_alpha); FIELD(alpha); FIELD(aako); FIELD(render_mode); FIELD(animation);
}
void fields(Ctx& c, const AlphaDoc& a, const AlphaDoc& b) { FIELD(alpha); FIELD(animation); }
void fields(Ctx& c, const ExpertDoc& a, const ExpertDoc& b) {
    FIELD(wireframe); FIELD(wireframe_width); FIELD(outline); FIELD(backside); FIELD(twosided_lighting); FIELD(mirror); FIELD(zbuffer_draw);
    FIELD(line_antialias); FIELD(render_mode); FIELD(separate_specular); FIELD(transparency_mode); FIELD(shade_model); FIELD(use_display_list); FIELD(animation);
}
void fields(Ctx& c, const WindowMaskDoc& a, const WindowMaskDoc& b) {
    FIELD(x); FIELD(y); FIELD(width); FIELD(height); FIELD(inherit); FIELD(track_container); FIELD(track_container_active); FIELD(animation);
}
void fields(Ctx& c, const CacheLayerDoc& a, const CacheLayerDoc& b) { FIELD(layer); }
void fields(Ctx& c, const ShadowCasterDoc& a, const ShadowCasterDoc& b) { FIELD(layer); FIELD(lights); FIELD(alpha); FIELD(rgb); FIELD(auto_fading); }
void fields(Ctx& c, const ShadowReceiverDoc& a, const ShadowReceiverDoc& b) {
    FIELD(layer); FIELD(clipping); FIELD(culling); FIELD(alpha); FIELD(show); FIELD(draw_key); FIELD(key_alpha);
}
void fields(Ctx& c, const ProjectorDoc& a, const ProjectorDoc& b) { FIELD(layer); FIELD(fovy); FIELD(show); FIELD(tex_scale); FIELD(tex_bias); }
void fields(Ctx& c, const ProjectionTargetDoc& a, const ProjectionTargetDoc& b) { FIELD(layer); FIELD(culling); FIELD(alpha); }
void fields(Ctx& c, const BezierPoint3& a, const BezierPoint3& b) { FIELD(position); FIELD(control_left); FIELD(control_right); FIELD(handle); }
void fields(Ctx& c, const Spline3d& a, const Spline3d& b) { FIELD(interpolate); FIELD(closed); FIELD(closeness); FIELD(points); }
void fields(Ctx& c, const ExtrusionDoc& a, const ExtrusionDoc& b) {
    FIELD(backface); FIELD(follow_path); FIELD(shading_angle); FIELD(bevel_closeness); FIELD(expert_spline); FIELD(simple_spline); FIELD(mode);
    FIELD(bevel_type); FIELD(bevel_size); FIELD(bevel_back);
}
void fields(Ctx& c, const PluginParameter& a, const PluginParameter& b) {
    FIELD(name); FIELD(type); FIELD(scalar); FIELD(text); FIELD(blob); FIELD(resources); FIELD(resource_count);
}
void fields(Ctx& c, const PluginRecord& a, const PluginRecord& b) { FIELD(name); FIELD(active); FIELD(parameters); }
void fields(Ctx& c, const FunctionPlugin& a, const FunctionPlugin& b) { FIELD(plugin); FIELD(animation); }
void fields(Ctx& c, const FunctionList& a, const FunctionList& b) { FIELD(plugins); }
void fields(Ctx& c, const TextureDoc::Second& a, const TextureDoc::Second& b) { FIELD(name); FIELD(combine); FIELD(blend_factor); }
void fields(Ctx& c, const TextureDoc& a, const TextureDoc& b) {
    FIELD(image); FIELD(image2); FIELD(vector_type); FIELD(environment); FIELD(quality); FIELD(compression); FIELD(optimize); FIELD(color_quality);
    FIELD(map_pos_x); FIELD(map_pos_y); FIELD(map_rot_z); FIELD(map_scale_x); FIELD(map_scale_y); FIELD(map_center_x); FIELD(map_center_y); FIELD(wrap);
    FIELD(map_rot_x); FIELD(map_rot_y); FIELD(map_rot_z2); FIELD(resolution_value); FIELD(sharpen_value); FIELD(resolution_type); FIELD(animation);
}
void fields(Ctx& c, const GeomText& a, const GeomText& b) {
    FIELD(text); FIELD(font); FIELD(kerning); FIELD(line_spacing); FIELD(word_spacing); FIELD(orientation); FIELD(v_orientation); FIELD(drop_shadow);
    FIELD(drop_shadow_direction); FIELD(drop_shadow_distance); FIELD(drop_shadow_z_offset); FIELD(use_soft_shadow); FIELD(soft_shadow_level);
    FIELD(material); FIELD(properties); FIELD(clock); FIELD(clock_format); FIELD(clock_active); FIELD(clock_depend); FIELD(clock_min); FIELD(clock_max);
    FIELD(clock_offset); FIELD(clock_loop); FIELD(clock_dir); FIELD(clock_sync); FIELD(clock_position); FIELD(clock_pos_gui); FIELD(clock_fixed_kern);
    FIELD(clock_fixed_kern_use); FIELD(clock_update_text); FIELD(box_width); FIELD(box_height); FIELD(box_active); FIELD(text_quality); FIELD(font_style);
    FIELD(sharpen); FIELD(char_orient); FIELD(fixed_kern_use); FIELD(text_direction); FIELD(is_ime_editor); FIELD(bbox_method); FIELD(wrap_on_any_char);
    FIELD(wrap_on_height);
}
void fields(Ctx& c, const GeomPlugin& a, const GeomPlugin& b) { FIELD(plugin); }
void fields(Ctx& c, const GeometryDoc::Animation& a, const GeometryDoc::Animation& b) { FIELD(plugin); }
void fields(Ctx& c, const GeometryDoc& a, const GeometryDoc& b) {
    FIELD(name); FIELD(detail_setting); FIELD(lod_scale); FIELD(lod_used); FIELD(texcoord_scale); FIELD(shading); FIELD(shading_angle); FIELD(type);
    FIELD(data); FIELD(geom); FIELD(tree); FIELD(animation);
}
void fields(Ctx& c, const ContainerDoc::GeometrySlot& a, const ContainerDoc::GeometrySlot& b) { FIELD(active); FIELD(object); }
void fields(Ctx& c, const ContainerDoc::AnimationBlock& a, const ContainerDoc::AnimationBlock& b) { FIELD(offset); FIELD(active); }
void fields(Ctx& c, const ContainerDoc& a, const ContainerDoc& b) {
    FIELD(name); FIELD(active); FIELD(open); FIELD(transformation); FIELD(material); FIELD(geometry); FIELD(texture); FIELD(alpha); FIELD(key);
    FIELD(cache_source); FIELD(cache_target); FIELD(shadow_caster); FIELD(shadow_receiver); FIELD(projector); FIELD(projection_target);
    FIELD(clipper_target); FIELD(expert); FIELD(window_mask); FIELD(shader); FIELD(georef); FIELD(priority_active); FIELD(extrusion); FIELD(function);
    FIELD(animation); FIELD(director); FIELD(locked); FIELD(rotation_order);
}
void fields(Ctx& c, const ContainerNode& a, const ContainerNode& b) { FIELD(container); FIELD(children); }
void fields(Ctx& c, const ControlChannel& a, const ControlChannel& b) { FIELD(name); FIELD(location); }
void fields(Ctx& c, const TreeDoc& a, const TreeDoc& b) { FIELD(roots); FIELD(control_channels); }
void fields(Ctx& c, const ActionDoc& a, const ActionDoc& b) { FIELD(name); FIELD(events); }
void fields(Ctx& c, const DirectorDoc& a, const DirectorDoc& b) {
    FIELD(offset); FIELD(scale); FIELD(name); FIELD(open); FIELD(auto_start); FIELD(events); FIELD(actions);
}
void fields(Ctx& c, const DeviceDoc& a, const DeviceDoc& b) { FIELD(id); FIELD(director); FIELD(channels); }
void fields(Ctx& c, const StageDoc& a, const StageDoc& b) { FIELD(duration_active); FIELD(duration); FIELD(directors); FIELD(devices); }
void fields(Ctx& c, const TrackingRef& a, const TrackingRef& b) { FIELD(location); FIELD(active); }
void fields(Ctx& c, const LightDoc& a, const LightDoc& b) {
    FIELD(position); FIELD(rotation); FIELD(color); FIELD(type); FIELD(active); FIELD(cutoff); FIELD(exponent); FIELD(name); FIELD(pos_tracking);
    FIELD(rot_tracking); FIELD(animation); FIELD(director); FIELD(const_attenuation); FIELD(linear_attenuation); FIELD(quad_attenuation);
}
void fields(Ctx& c, const ClipperDoc& a, const ClipperDoc& b) {
    FIELD(position); FIELD(rotation); FIELD(active); FIELD(show); FIELD(reverse_plane); FIELD(container); FIELD(track_container_active);
}
void fields(Ctx& c, const CameraDoc::RotTracking& a, const CameraDoc::RotTracking& b) {
    FIELD(location); FIELD(active); FIELD(track_focus_active);
}
void fields(Ctx& c, const CameraDoc& a, const CameraDoc& b) {
    FIELD(pos); FIELD(pan); FIELD(tilt); FIELD(twist); FIELD(fovy); FIELD(focal_plane_near); FIELD(focus_distance_offset); FIELD(focal_plane_internal);
    FIELD(focal_f_stop); FIELD(focal_range_near); FIELD(focal_value_near); FIELD(focal_plane_far); FIELD(focal_range_far); FIELD(focal_value_far);
    FIELD(focal_plane); FIELD(focal_blank); FIELD(focal_falloff_near); FIELD(focal_falloff_far); FIELD(focal_magnitude); FIELD(cx_percent);
    FIELD(cy_percent); FIELD(direction); FIELD(pos_tracking); FIELD(rot_tracking); FIELD(projection); FIELD(use_external); FIELD(locked);
    FIELD(animation); FIELD(director); FIELD(ortho); FIELD(tracking_remote_focus_active); FIELD(link_fov_to_focus_blur); FIELD(use_front_lens_offset);
}
void fields(Ctx& c, const SoundChannelDoc::D3& a, const SoundChannelDoc::D3& b) { FIELD(container); FIELD(active); }
void fields(Ctx& c, const SoundChannelDoc::Animation& a, const SoundChannelDoc::Animation& b) { FIELD(channel); FIELD(events); FIELD(balance); FIELD(volume); }
void fields(Ctx& c, const SoundChannelDoc& a, const SoundChannelDoc& b) {
    FIELD(channel_id); FIELD(active); FIELD(volume); FIELD(balance); FIELD(clip_name); FIELD(clip_in); FIELD(clip_out); FIELD(clip_autorun);
    FIELD(doppler_active); FIELD(doppler_effect); FIELD(d3_gain); FIELD(d3); FIELD(d3_attenuation); FIELD(animation); FIELD(director);
}
void fields(Ctx& c, const CgpClipChannelDoc::Animation& a, const CgpClipChannelDoc::Animation& b) { FIELD(channel); FIELD(events); }
void fields(Ctx& c, const CgpClipChannelDoc& a, const CgpClipChannelDoc& b) {
    FIELD(channel_id); FIELD(clip_name); FIELD(clip_in); FIELD(clip_out); FIELD(clip_autorun); FIELD(animation); FIELD(director);
}
void fields(Ctx& c, const TargaChannelDoc::Animation& a, const TargaChannelDoc::Animation& b) { FIELD(channel); FIELD(events); FIELD(floats); FIELD(director); }
void fields(Ctx& c, const TargaChannelDoc& a, const TargaChannelDoc& b) {
    FIELD(channel_id); FIELD(target); FIELD(pos_x); FIELD(pos_y); FIELD(size_x); FIELD(size_y); FIELD(crop_left); FIELD(crop_right); FIELD(crop_top);
    FIELD(crop_bottom); FIELD(audio_volume); FIELD(alpha); FIELD(priority); FIELD(clip_name_relative); FIELD(clip_in); FIELD(clip_out); FIELD(clip_autorun);
    FIELD(format); FIELD(alpha_mask_image); FIELD(animation);
}
void fields(Ctx& c, const TargaDoc& a, const TargaDoc& b) {
    FIELD(internal_keyer); FIELD(foreground_priority); FIELD(foreground_target); FIELD(background_target); FIELD(channels);
}
void fields(Ctx& c, const SoundDoc& a, const SoundDoc& b) { FIELD(channels); }
void fields(Ctx& c, const CgpDoc& a, const CgpDoc& b) { FIELD(channels); }
void fields(Ctx& c, const S2VDoc& a, const S2VDoc& b) { FIELD(name); FIELD(x); FIELD(y); FIELD(z); FIELD(rot); }
void fields(Ctx& c, const VideoFormat& a, const VideoFormat& b) { FIELD(format); }
void fields(Ctx& c, const SceneDoc& a, const SceneDoc& b) {
    FIELD(stage); FIELD(tree); FIELD(targa); FIELD(sound); FIELD(cgp); FIELD(lights); FIELD(clippers); FIELD(cameras); FIELD(default_camera);
    FIELD(alpha_clear_value); FIELD(background_color); FIELD(frame_rate); FIELD(culling); FIELD(zsort); FIELD(zsort_order_tolerance);
    FIELD(depth_buffer_state); FIELD(background_image_active); FIELD(background_image); FIELD(layout_type); FIELD(layout_number); FIELD(video_formats);
    FIELD(misc_info); FIELD(function); FIELD(enable_shadows); FIELD(mask_invert); FIELD(use_auto_key); FIELD(auto_key_pos); FIELD(rampler_area_active);
    FIELD(rampler_area_left); FIELD(rampler_area_right); FIELD(rampler_area_top); FIELD(rampler_area_bottom); FIELD(rampler_time_begin);
    FIELD(rampler_time_end); FIELD(draw_output_half_height); FIELD(flicker_filter); FIELD(ringing_filter); FIELD(draw_antialiasing_mode);
    FIELD(draw_defocus_mode); FIELD(s2v_index); FIELD(s2v); FIELD(camera_near); FIELD(camera_far); FIELD(camera_aspect); FIELD(user_aspect);
    FIELD(sort_priority); FIELD(relevant_area); FIELD(use_relevant_area); FIELD(cgp_chromakey_mode); FIELD(animation_style_new);
}

template <class T>
concept HasFields = requires(Ctx& c, const T& a) { fields(c, a, a); };

template <class T>
void cmp(Ctx& c, const std::string& name, const T& a, const T& b) {
    if (c.full()) return;
    Scope s(c, name);
    if constexpr (HasFields<T>) {
        fields(c, a, b);
    } else if constexpr (is_optional<T>::value) {
        if (a.has_value() != b.has_value()) c.report(a ? "present -> absent" : "absent -> present");
        else if (a) cmp(c, "value", *a, *b);
    } else if constexpr (is_vector<T>::value) {
        if (a.size() != b.size()) c.report("count " + std::to_string(a.size()) + " -> " + std::to_string(b.size()));
        for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) cmp(c, "[" + std::to_string(i) + "]", a[i], b[i]);
    } else if constexpr (is_array<T>::value) {
        for (std::size_t i = 0; i < a.size(); ++i) cmp(c, "[" + std::to_string(i) + "]", a[i], b[i]);
    } else if constexpr (is_variant<T>::value) {
        if (a.index() != b.index()) c.report("alternative " + std::to_string(a.index()) + " -> " + std::to_string(b.index()));
        else std::visit([&](const auto& x) {
            using U = std::decay_t<decltype(x)>;
            if constexpr (!std::is_same_v<U, std::monostate>) cmp(c, "value", x, std::get<U>(b));
        }, a);
    } else if constexpr (std::is_same_v<T, std::pair<std::uint32_t, SubGeom>> || std::is_same_v<T, std::pair<Vec3, Vec3>>) {
        if (!(a == b)) c.report("differs");
    } else if constexpr (std::is_arithmetic_v<T> || std::is_same_v<T, std::string> || std::is_same_v<T, Flag> || std::is_enum_v<T>) {
        if constexpr (std::is_floating_point_v<T>) {
            if (!bits_equal(a, b)) c.report(fmt(a) + " -> " + fmt(b));
        } else if (!(a == b)) c.report(fmt(a) + " -> " + fmt(b));
    } else {
        if (!(a == b)) c.report("differs");
    }
}

}  // namespace

std::vector<std::string> diff_documents(const SceneDoc& a, const SceneDoc& b, std::size_t limit) {
    std::vector<std::string> out;
    Ctx c{&out, limit, ""};
    fields(c, a, b);
    return out;
}

std::vector<std::string> diff_geometries(const GeometryDoc& a, const GeometryDoc& b, std::size_t limit) {
    std::vector<std::string> out;
    Ctx c{&out, limit, ""};
    fields(c, a, b);
    return out;
}

std::vector<std::string> diff_containers(const ContainerDoc& a, const ContainerDoc& b, std::size_t limit) {
    std::vector<std::string> out;
    Ctx c{&out, limit, ""};
    fields(c, a, b);
    return out;
}

}  // namespace videlicet::scene_edit
