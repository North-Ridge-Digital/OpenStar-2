#pragma once
// A5b: the recording commands of the animation (docs/ARTIST_ANIMATION.md, "KEY UPDATE follows the engine").
//   `<object>*ANIMATION*KEY UPDATE <t>`   AN_BASE::_command 004111C0 -> Update_keyframe of the AN_* object (AN_CONTAINER 0042EFF0, AN_POSITION 00456410, AN_ALPHA 00410160,
//                                         AN_ROTATION 00456B50, AN_SCALING 00457780, AN_MATERIAL 00455FF0, AN_TEXTURE 00463440, AN_EXPERT 0043F140, AN_KEY 00446A90,
//                                         AN_WindowMask 00467110, AN_TRANSFORMATION 00465940, AN_LIGHT 00452630, AN_CAMERA 00414C90, AN_FUNC_PLUGIN 00441340,
//                                         AN_GEOM_PLUGIN 004445C0) -> Update_key of each channel with the live value of the owning object
//   `KEY UPDATE <t> <v>` of Int / Flag   AN_CHANNEL_INT::Update_key 004220C0 / AN_CHANNEL_FLAG::Update_key 0041EF70
//   Update_key of each kind              Float 00420B70, Pos 00424330, Rotate 00429C10, Scale 0042B6B0, Color 0041ACD0: a key within 0.01 s takes the value, else the neighbour
//                                         tests decide between moving a key, dropping the update and adding a key (the channel evaluated at `t`, AN_CHANNEL_BASE::Animate 0040FD70)
//   `<container>*ANIMATION*KEY DELETE | CLEANUP | MOVE | SCALE`   AN_CONTAINER::Delete_keyframe 0042F240 / Cleanup 00430140 / Move_keyframe 0042FA30 / Scale_keyframe 0042FD80
//   `<container>*ANIMATION_KEYFRAME MOVE | SCALE`                  CONTAINER::command 0057B9D0 -> SCENETREE::Move_keyframe 00659830 / Scale_keyframe 006598B0 (the subtree)
//   Color SET_HSV / GET_HSV              Color::set_hsv 005B0710 / get_hsv 005B0F90
//   frame / timecode time arguments      convert_frame_to_second 005CBBF0 / convert_timecode_to_second 005CAB90
#include "ops.hpp"

#include <memory>
#include <optional>

namespace videlicet::scene_edit {

// The value a channel records: Float f[0]; Pos / Rotate f[0..2]; Scale f[0..2] + locking; Color f[0..3]; Int / Flag i.
struct KeyValue {
    std::array<float, 4> f{};
    std::int32_t i = 0;
    std::uint32_t locking = 0;
};
KeyValue key_value_of(const doc::AnimKey& key, doc::ChannelKind kind);

// AN_CHANNEL_BASE::Animate: DoAnimateCalculation of the kind (Float 0041FC50 = AN_CHANNEL_DATA::Calculate, the runtime's FloatTrack; Pos 004246E0 the PositionTrack; Scale 0042B280
// the ScaleTrack; Int 00421D10 the IntegerTrack; Flag 0041EB90 a step function; Color 0041A810 linear per component; Rotate 004296C0 per component splines with closeness 0.01,
// the QUATERNION interpolation of a key is an explicit error). Nullopt below two keys (the calculation returns 0 and the channel keeps its current value).
std::optional<KeyValue> channel_value_at(const doc::AnimChannel& channel, double time);
// The rotation of a QUATERNION segment (AN_CHANNEL_ROTATE::DoAnimateCalculation 004296C0): QUATERNION::set of both keys' rotations, QUATERNION::interpolate 00428430 at
// (time - before) / (after - before) with the extra spins of the key before, QUATERNION::get 00428C40 (degrees).
doc::Vec3 quaternion_rotation_between(const doc::AnimKey& before, const doc::AnimKey& after, double time);

// The same with the tracks built once (the census samples a channel hundreds of times)
class ChannelSampler {
public:
    explicit ChannelSampler(const doc::AnimChannel& channel);
    std::optional<KeyValue> at(double time) const;
private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};

// AN_CHANNEL_<kind>::Update_key(time, value). Returns the key written or created, nullptr when the update was dropped.
doc::AnimKey* update_key(SceneEditor::Impl& m, doc::AnimChannel& channel, double time, const KeyValue& value);

// Update_keyframe of the AN_* objects of a container (AN_CONTAINER::Update_keyframe 0042EFF0 with the objects' live members), a light, a camera.
void update_container_keyframes(SceneEditor::Impl& m, doc::ContainerDoc& c, double time);
void update_light_keyframes(SceneEditor::Impl& m, doc::LightDoc& light, double time);
void update_camera_keyframes(SceneEditor::Impl& m, doc::CameraDoc& camera, double time);

// `<container>*ANIMATION*KEY <verb> ...` (AN_BASE::_command on the AN_CONTAINER): UPDATE <t>, DELETE <t>, CLEANUP, MOVE s e d, SCALE s e o f. MOVE and SCALE take global times
// (0042FA30 / 0042FD80 subtract the container's animation offset and its director's offset before the channels see them); UPDATE and DELETE pass the time as it is.
std::string container_group_key_command(SceneEditor::Impl& m, doc::ContainerDoc& c, const std::string& verb, const Record& args);
// `<container>*ANIMATION_KEYFRAME MOVE s e d | SCALE s e o f` (the stage editor's "Channel Move / Scale" of a container row): the container and every container below it.
std::string animation_keyframe_command(SceneEditor::Impl& m, EditNode& node, const std::string& verb, const Record& args);

// AN_KEY_ACTION::execute 00448060 on the key (the counter is looked up under `id`): nothing for an empty text; with a countdown the command runs while the running counter stays >= 0 after the decrement
// (value N: N times); the text is split at ';' (OTC_Record separator 59), a field that ends in a backslash takes the next one (the backslash becomes ';'), every command is trimmed.
// COMMAND mode: THIS_SCENE -> the global location of the scene, THIS_EDITOR -> EDITOR*1; TASK mode: the raw text.
void execute_action_key(SceneEditor::Impl& m, const std::string& id, const doc::AnimKey& key);

// Color::set_hsv 005B0710 / get_hsv 005B0F90 on a key's colour (r g b in value[0..2]; the alpha is untouched)
void color_set_hsv(std::array<float, 4>& rgba, float h, float s, float v);
std::array<float, 3> color_get_hsv(const std::array<float, 4>& rgba);

// convert_timecode_to_second 005CAB90 is declared in videlicet/scene_edit.hpp (the engine uses it for its own time arguments)
// The refresh rate the time conversions use (gp_CONFIGURATION->VID_refresh_rate): set by the editor before it runs a command (SceneConfig::field_period)
void set_time_refresh_rate(double seconds);
double time_refresh_rate();

}  // namespace videlicet::scene_edit
