#pragma once
// Animation commands shared by the stage (director events) and the container animation (AN_CONTAINER groups): the key list commands of
// AN_CHANNEL_BASE::_command 004178F0 / AN_KEY_BASE::_command 00448E40 and the per-kind key commands, plus CONTAINER::Create_animation 00578550.
#include "ops.hpp"

namespace videlicet::scene_edit {

// Time argument of the key and director commands: convert_frame_to_second(OTC_String, 0) 005CBBF0. A text longer than one character that starts with F, f, T or t
// is a frame / timecode notation that needs the system refresh rate (not reconstructed); everything else is atof of the text.
double convert_time(const std::string& text);

// `[KEY*<n> | KEY*$name ...]` and the channel's own properties below a channel (SWING, LOOP, LOOP_COUNTER, ADD). `at` points at the first field below the channel.
std::string channel_command(SceneEditor::Impl& m, doc::AnimChannel& channel, const Record& location, std::size_t at, const std::string& verb, const Record& args,
                            const std::string& what);

// Key creation of AN_CHANNEL_BASE::Add_key(double) 00417110: the key within 0.01 s of `time`, else a new key inserted in time order (create_keyframe of the kind).
doc::AnimKey& add_key(doc::AnimChannel& channel, double time);

// CONTAINER::Create_animation 00578550: the AN_CONTAINER block, the director (the first one of the stage when the container has none) and the animation group of
// every object the container holds. Objects whose animation needs the plugin registration (geometry / function / shader plugins) throw Unreconstructed.
void create_container_animation(SceneEditor::Impl& m, doc::ContainerDoc& container);

// The animation channel of a function plugin parameter of a container (see anim_ops.cpp); created on first use because the document keeps only keyed channels
doc::AnimChannel& function_plugin_channel(doc::ContainerDoc& container, const std::string& plugin, const std::string& parameter);
// the same for the parameters of a plugin geometry (AN_GEOMETRY::command 00446350 -> AN_GEOM_PLUGIN::command 00443E10)
doc::AnimChannel& geometry_plugin_channel(doc::ContainerDoc& container, const std::string& parameter);
// AN_SHADER::command 004590D0 below the container's shader (CONTAINER*SHADER*ANIMATION... and CONTAINER*ANIMATION*SHADER...); `at` is the first field below the AN_SHADER.
std::string shader_animation_command(SceneEditor::Impl& m, doc::ContainerDoc& container, const Record& location, std::size_t at, const std::string& verb, const Record& args,
                                     const std::string& label);

// BEZIER_HANDLE::command 0053E0D0 below HANDLE / SPEED_HANDLE (`at` = the first location field after it); `changed` is the engine's return value
std::string bezier_handle_command(doc::BezierHandle& handle, const Record& location, std::size_t at, const std::string& verb, const Record& args, bool& changed);
// __basedata.lfData[2] / [3]: the factors of the BIAS commands (the angle is stored in radians, typed in degrees)
double degrees_to_radians_factor();
double radians_to_degrees_factor();
// list_iter<AN_KEY_BASE*>::sort with sort_channel_sort_function 00416CA0 (equal times end up in reverse order)
void sort_keys_like_engine(doc::AnimChannel& channel);
// ON[get_object_type] (0x00AF5110) names of a channel / key of that kind: "AN_CHANNEL_FLOAT", "AN_KEY_FLOAT" ...
std::string channel_object_type(doc::ChannelKind kind);
std::string key_object_type(doc::ChannelKind kind);
// The key operations the group commands (`ANIMATION*KEY MOVE|SCALE|CLEANUP`, AN_BASE::_command 004111C0) apply to every channel: AN_CHANNEL_BASE::Move_key 004186D0 (AN_CHANNEL_FLOAT 00420570),
// Scale_key 00418900 (FLOAT 004206B0), Cleanup of each kind; each ends in the channel's rebuild_frame_values.
void channel_move_keys(doc::AnimChannel& channel, double start, double end, double offset);
void channel_scale_keys(doc::AnimChannel& channel, double start, double end, double origin, double factor);
void channel_cleanup(doc::AnimChannel& channel);

// Below `ANIMATION` of a LIGHT or camera (LIGHT::command 005D97F0, Rendercamera::command 00624EB0); `at` = the first location field after ANIMATION
std::string object_animation_command(SceneEditor::Impl& m, std::optional<doc::AnimGroup>& animation, std::optional<std::string>& director, doc::GroupKind kind, const Record& location, std::size_t at,
                                     const std::string& verb, const Record& args, const std::string& label);
// CONTAINER::Delete_animation 00577050
void delete_container_animation(doc::ContainerDoc& container);

// An empty AN_* group with the channels its constructor creates (doc::group_layout)
doc::AnimGroup empty_group(doc::GroupKind kind);
doc::AnimChannel empty_channel(doc::ChannelKind kind);

// A5b: shared with anim_update.cpp (KEY UPDATE): BEZIER_HANDLE::set_left_mode 0041F750 / set_right_mode 0041F770, the value equality of a kind's Cleanup, the 0.01 s time
// equality of Add_key / Delete_key, the time ordered insertion of a new key (the constructor's values), AN_CHANNEL_POS::add_and_setup_keyframe 00423D50, rebuild_frame_values
void handle_set_left_mode(doc::BezierHandle& h, std::uint32_t v);
void handle_set_right_mode(doc::BezierHandle& h, std::uint32_t v);
bool key_values_equal(doc::ChannelKind kind, const doc::AnimKey& a, const doc::AnimKey& b);
bool key_time_equal(double key_time, double time);
doc::AnimKey& insert_key_at(doc::AnimChannel& ch, double time);
doc::AnimKey& pos_add_and_setup_keyframe(const SceneConfig& cfg, doc::AnimChannel& ch, double time, const std::array<float, 4>& value);
void rebuild_channel(doc::AnimChannel& ch);

}  // namespace videlicet::scene_edit
