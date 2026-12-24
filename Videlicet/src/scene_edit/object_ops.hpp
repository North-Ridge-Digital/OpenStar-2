#pragma once
// Command handlers of the small objects a container can hold and the scene objects the A4b editors edit: CShadowCaster 0065D870, CShadowReceiver 0065E660,
// CVProjector 0061CFC0, CVProjectionTarget 0061C520, ClipperTarget 005423B0, EXTRUSION 005079C0 (with C3dSpline 0052F820 and BEZIER_HANDLE 0053E0D0), LIGHT 005D97F0,
// Rendercamera 00624EB0. Each handler reproduces the decompiled branch order, argument checks and error texts; `at` is the index of the first location field below the object.
#include "model.hpp"

namespace videlicet::scene_edit {

// ---- constructors (defaults) and operator= (what `X SET <location>` copies) ---------------------------------------------------------
doc::ShadowCasterDoc native_shadow_caster();            // CShadowCaster::CShadowCaster 0065D600
doc::ShadowReceiverDoc native_shadow_receiver();        // CShadowReceiver::CShadowReceiver 0065E410
doc::ProjectorDoc native_projector();                   // CVProjector::CVProjector 0061CD30
doc::ProjectionTargetDoc native_projection_target();    // CVProjectionTarget::CVProjectionTarget 0061C2E0
doc::CacheLayerDoc native_clipper_target();             // ClipperTarget::ClipperTarget 005421E0 (planes = 1)
doc::ExtrusionDoc native_extrusion();                   // EXTRUSION::EXTRUSION 005076A0 with C3dSpline::init 0052F620
void assign_shadow_caster(doc::ShadowCasterDoc& to, const doc::ShadowCasterDoc& from);        // 0065D5A0: everything
void assign_shadow_receiver(doc::ShadowReceiverDoc& to, const doc::ShadowReceiverDoc& from);  // 0065E3B0: everything
void assign_projector(doc::ProjectorDoc& to, const doc::ProjectorDoc& from);                  // 0061CB90: layer, fovy, show (not the texture scale and bias)
void assign_projection_target(doc::ProjectionTargetDoc& to, const doc::ProjectionTargetDoc& from);  // 0061C230: the layer only
void assign_clipper_target(doc::CacheLayerDoc& to, const doc::CacheLayerDoc& from);           // 005421B0: planes

// ---- command handlers ---------------------------------------------------------------------------------------------------------------
std::string shadow_caster_command(doc::ShadowCasterDoc& o, const Record& location, std::size_t at, const std::string& verb, const Record& args);
std::string shadow_receiver_command(doc::ShadowReceiverDoc& o, const Record& location, std::size_t at, const std::string& verb, const Record& args);
std::string projector_command(doc::ProjectorDoc& o, const Record& location, std::size_t at, const std::string& verb, const Record& args);
std::string projection_target_command(doc::ProjectionTargetDoc& o, const Record& location, std::size_t at, const std::string& verb, const Record& args);
std::string clipper_target_command(doc::CacheLayerDoc& o, const Record& location, std::size_t at, const std::string& verb, const Record& args);
// `editing_mode` is EXTRUSION::m_bEditingMode (run time). Returns the answer; the caller treats a SET as a change of the container (values_changed).
std::string extrusion_command(doc::ExtrusionDoc& o, bool& editing_mode, const Record& location, std::size_t at, const std::string& verb, const Record& args);

// ---- shared helpers -----------------------------------------------------------------------------------------------------------------
std::string printf_string(const char* format, ...) __attribute__((format(printf, 1, 2)));
// the `1 << (atoi - 1)` of the layer commands: the x86 shift masks the count to five bits (no filter on the number)
inline std::uint32_t layer_bit(int number) { return 1u << (static_cast<unsigned>(number - 1) & 31u); }
// Rendercamera::Load / Save: the centre shift as the engine round trips it (cx = size / 2 * percent / 100 as a float, written back as cx * 100 / (size / 2))
float camera_center_percent(float percent, int output_size);
// convert_second_to_timecode 005CAA90 / convert_timecode_to_second 005CAB90 with the field period of the configuration
std::string timecode_string(double second, double period);
double timecode_to_second(const std::string& text, double period);
// POSXYZ::command 00617800 on a position below an object: `at` past the end is the position itself (SET x y z / GET), else X, Y, Z, ANIMATION
std::string posxyz_command(doc::PosXyz& p, const Record& location, std::size_t at, const std::string& verb, const Record& args);
// the tree path (`1/2/1`) of a container: SCENETREE::get_control_channel_location, the form the scene file keeps a tracked container in
std::optional<std::string> container_tree_path(SceneEditor::Impl& m, const EditNode* node);
// the container a tracking command names (`SCENE*<scene>*TREE*#<n>`); the engine's errors for anything else
EditNode& resolve_tracked_container(SceneEditor::Impl& m, const std::string& text);
// `<global location> <name>` of the tracked container the saved path names, "" when it is gone (the OBJECT GET of LIGHT / camera / clipper / window mask)
std::string tracked_container_answer(SceneEditor::Impl& m, const std::optional<std::string>& path);

}  // namespace videlicet::scene_edit
