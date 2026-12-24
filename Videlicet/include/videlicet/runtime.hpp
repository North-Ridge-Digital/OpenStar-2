#pragma once

#include "videlicet/scene.hpp"
#include "videlicet/playback.hpp"
#include "videlicet/dynamic_image.hpp"
#include "videlicet/picture_reference.hpp"

#include <array>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <utility>

namespace videlicet::runtime {

class StillPicture;
class ObjectRegistry;
class ImagePool;

using Point = std::array<double, 3>;

// Rebuild once; sample cached path and speed polylines for each frame.
class PositionTrack {
public:
    explicit PositionTrack(const scene::Channel& channel);
    std::optional<Point> sample(double seconds) const;
private:
    struct Segment {
        double start = 0, end = 0, length = 0;
        std::vector<Point> points;
        std::vector<double> distance;
        std::vector<std::array<double, 2>> speed;
    };
    scene::Channel channel_;
    std::vector<Segment> segments_;
};

// Scene instance owns authored state, compiled tracks and current pose.
class FloatTrack {
public:
    explicit FloatTrack(const scene::Channel& channel,double closeness=0.01);
    std::optional<float> sample(double seconds) const;
private:
    scene::Channel channel_;
    std::vector<std::array<float,2>> points_;
    mutable std::size_t sample_cursor_=0;
};

// AN_CHANNEL_SCALE::DoAnimateCalculation 42B280 samples three independent
// AN_CHANNEL_DATA scalars (x/y/z) with the float channel's clamped easing;
// channels with fewer than two keys never write the container scale.
class ScaleTrack {
public:
    explicit ScaleTrack(const scene::Channel& channel);
    std::optional<Point> sample(double seconds) const;
private:
    std::vector<FloatTrack> components_;
};

// AN_CHANNEL_ROTATE::DoAnimateCalculation 4296C0: before the first key (after calculate_animation_time) the first key's rotation, after the last key the last one, between
// them three independent AN_CHANNEL_DATA scalars (rebuild_frame_values 42A020, spline closeness 0.01). It is not the position channel's 3-D path with a speed curve.
// A segment whose earlier key interpolates as QUATERNION (0C:35 = 1) is the slerp of the keys' quaternions instead: t = (time - before) / (after - before) as a float,
// QUATERNION::interpolate 00428430 with the earlier key's extra spins (0C:34), QUATERNION::get 00428C40 in degrees (src/quaternion.cpp).
class RotationTrack {
public:
    explicit RotationTrack(const scene::Channel& channel);
    std::optional<Point> sample(double seconds) const;
private:
    scene::Channel channel_;
    std::vector<FloatTrack> components_;
};

// QUATERNION::set(float,float,float) 00428B80 of both rotations (degrees), QUATERNION::interpolate 00428430 at t with `spins` extra half turns, QUATERNION::get 00428C40.
// Matrix::get_rotation 00428880: radians to degrees with the float rounded factor
float matrix_radians_to_degrees(float radians);
std::array<float,3> quaternion_rotation(const std::array<float,3>& before,const std::array<float,3>& after,float t,std::int32_t spins);

// AN_CHANNEL_INT: linear integer interpolation, not Bezier/FloatTrack rounding.
class IntegerTrack {
public:
    explicit IntegerTrack(const scene::Channel& channel);
    std::optional<std::int32_t> sample(double seconds) const;
private:
    scene::Channel channel_;
    std::vector<std::int32_t> values_;
};

// SCENETREE::add_node 657350 placement codes (command words BOTTOM/TOP/RIGHT/RIGHT_BOTTOM).
enum class TreePlace {next_sibling=1,previous_sibling=2,first_child=3,last_child=4};
// SCENETREE::command DELETE: delete_node 657510, ALL delete_node_all 659100, UNDER.
enum class TreeDelete {node,all,under};

// Numeric container IDs avoid collisions between equal names in different branches.
class Instance {
public:
    explicit Instance(scene::Scene source,std::shared_ptr<ObjectRegistry> objects={},std::shared_ptr<ImagePool> image_pool={});
    // Diagnostic direct-channel evaluation; bypasses director ownership.
    void seek(double seconds);
    // AN_STAGE/AN_DIRECTOR::set_timeline position-track subset.
    void seek_stage(double seconds);
    void configure_playback(double period);
    // The refresh period of the output (CONFIGURATION_DATA VID_refresh_rate, set by Set_Output 005661C0; read as
    // __api__everest_get_refreshrate 5E73A0 = 1/System::Get_Vertical_Phase 664AF0). Default 1001/60000 s.
    double field_period() const {return field_period_;}
    void set_field_period(double period) {field_period_=period;}
    // AN_STAGE::get_animation_end: latest director actor-bounds end, in seconds.
    double stage_animation_end() const;
    void show_director(std::size_t director, double seconds);
    // START [REVERSE] / CONTINUE [REVERSE] (AN_DIRECTOR::command 43BEA0).
    void start_director(std::size_t director, std::uint32_t retrace, bool reverse=false);
    int continue_director(std::size_t director, std::uint32_t retrace, bool reverse=false);
    // STAGE START [REVERSE] / CONTINUE [REVERSE] (AN_STAGE::command 45D8F0, Start_animation 45D030,
    // Continue_animation 45D0C0): every director in order; with REVERSE the stage's animation end
    // (taken once, before the loop) is every director's master_time_reverse. CONTINUE answers the
    // first director's code (-1 without directors).
    void start_stage(std::uint32_t retrace, bool reverse=false);
    // Push buttons fired by the playback (AN_FUNC_PLUGIN::Animate 440F70 case 6), oldest first;
    // the engine runs each as the plugin's INVOKE of that parameter (exec_action).
    struct PushButtonEvent {std::size_t plugin;std::string parameter;double time;};
    std::vector<PushButtonEvent> take_push_button_events() {return std::exchange(push_button_events_,{});}
    int continue_stage(std::uint32_t retrace, bool reverse=false);
    // Named selectors without '$'; a section whose target precedes its source plays backwards.
    void goto_director_section(std::size_t director,std::string_view from,
                               std::string_view to,std::uint32_t retrace);
    void stop_director(std::size_t director);
    // First event key with this name (without '$'); false when absent.
    bool set_event_pause_length(std::size_t director,std::string_view event,float seconds);
    // AN_DIRECTOR ADD t [TYPE] (43BEA0) / AN_CHANNEL_BASE::Add_key 417110: a key
    // within 0.01 s of an existing one returns that key. Returns the key index
    // in time order; TYPE follows AN_KEY_EVENT::set_value 41C8D0.
    std::size_t add_director_event(std::size_t director,double time,std::optional<std::string_view> type={});
    // Replaces one event key (name, value, direction, pause length) in place.
    void set_director_event(std::size_t director,std::size_t key,scene::EventKey value);
    // AN_DIRECTOR::get_start/get_end over the director's actors (with offset).
    std::pair<double,double> director_bounds(std::size_t director) const;
    // Actor bounds contributed from outside this instance (stage SOUND tracks,
    // AN_SOUND_CHANNEL::Get_animation_start/end 45B4E0/45B5C0), director-local.
    void set_extra_director_bounds(std::size_t director,std::string key,std::optional<std::pair<double,double>> local);
    // AN_STAGE::Update 45CD90 (one engine field): `OBJECTBASE::set_changed(stage->parent)` -- the scene's change
    // counter, which ON_CHANGE/AUTO/COMMAND/GRAB dynamic images compare in RENDER_TEXTURE::redrawTextuers 63CA60 --
    // is bumped once per field whenever any director's AN_DIRECTOR::Update 439100 returned true. That function
    // returns 0 only for a director that was inactive on entry; a director inside a pause, on a skipped odd
    // retrace or on its stopping tick still returns 1. So the bump is gated on the directors' state BEFORE the
    // tick, not on whether a pose time was produced. seek() is a diagnostic path and never bumps.
    void tick(std::uint32_t retrace);
    // Action keys the directors' playback fired (AN_DIRECTOR::set_timeline_action 437AC0), in director then firing order;
    // the caller runs their commands (AN_KEY_ACTION::execute 448060, split_action_text).
    struct FiredAction {std::size_t director;ActionState::Fired action;};
    std::vector<FiredAction> take_fired_actions();
    // AN_STAGE::Show_animation 45CF40, Show_animation_post 45CFB0, Start_animation 45D030, Continue_animation
    // 45D0C0 and Stop_animation 45D170 each end in set_changed(parent), whether or not any director moved.
    void set_stage_changed();
    const DirectorPlayback& playback(std::size_t director) const;
    const std::vector<scene::Timeline>& directors() const { return directors_; }
    const std::vector<std::optional<std::size_t>>& owners() const { return owners_; }
    void set_override(std::size_t container, std::uint8_t property, Point value);
    void clear_override(std::size_t container, std::uint8_t property);
    // POSXYZ::command 617800 SET, distinct from raw setters/animation writes.
    // Current parent-tree subset; these counters do not yet cover all mutations.
    void command_position(std::size_t container,scene::Vec3 value);
    // Full XYZ SET for position=1, rotation=2, scaling=3, center=4.
    // Axis-relative commands, scaling locks and center modes are separate paths.
    void command_transform_vector(std::size_t container,std::uint8_t property,scene::Vec3 value);
    std::int32_t scene_change_counter() const;
    std::int32_t container_change_counter(std::size_t container) const;
    std::int32_t position_change_counter(std::size_t container) const;
    std::int32_t transform_change_counter(std::size_t container) const;
    std::int32_t transform_vector_change_counter(std::size_t container,std::uint8_t property) const;
    // Plugin indices are serialized function-record indices, not container IDs.
    // Typed parameters; sampling does not execute plugin callbacks.
    std::optional<std::int32_t> function_integer(std::size_t plugin,const std::string& name) const;
    void set_function_integer(std::size_t plugin,const std::string& name,std::int32_t value);
    // The animated parameters of one function plugin at a stage time (the director's local time minus the container offset, as `seek_stage` evaluates them), without touching
    // the pose or any other plugin's values. The offline renderer runs the engine fields one by one and uses it to hand a plugin the value of that field, as the live engine does.
    void sample_function_plugin(std::size_t plugin,double stage_seconds);
    std::optional<bool> function_bool(std::size_t plugin,const std::string& name) const;
    void set_function_bool(std::size_t plugin,const std::string& name,bool value);
    std::optional<float> function_float(std::size_t plugin,const std::string& name) const;
    void set_function_float(std::size_t plugin,const std::string& name,float value);
    std::optional<std::string> function_string(std::size_t plugin,const std::string& name) const;
    // Raw instance storage; plugin-specific callers must dispatch callbacks.
    void set_function_string(std::size_t plugin,const std::string& name,std::string value);
    // Container parameters (type 16, evRegisterParameterContainer 60A130) hold text: the saved
    // level path (FUNC_PLUGIN::execute_load 5C3A80 makes it "#<id>") or whatever a SET stored
    // (Plugin::Set_Parameter 6078F0 case 16: set_par_string, no resolution).
    std::optional<std::string> function_container(std::size_t plugin,const std::string& name) const;
    void set_function_container(std::size_t plugin,const std::string& name,std::string value);
    // Multiline text has serialized type 11, distinct from string types 7/8.
    std::optional<std::string> function_multiline(std::size_t plugin,const std::string& name) const;
    void set_function_multiline(std::size_t plugin,const std::string& name,std::string value);
    const std::map<std::string,float>& geometry_parameters(std::size_t container) const {return geometry_values_.at(container);}
    void set_geometry_parameter(std::size_t container,const std::string& name,float value);
    std::optional<std::string> geometry_string(std::size_t container,const std::string& name) const;
    void set_geometry_string(std::size_t container,const std::string& name,std::string value);
    void set_plugin_position(std::size_t container,scene::Vec3 value);
    void set_plugin_rotation(std::size_t container,scene::Vec3 value);
    // ANIMATION::search_keyframe over one container's animation: transform
    // channels, geometry-parameter lanes and its function-plugin lanes.
    // Types follow KEYFRAME_BASE::get_type (2 int, 3 float, 6 xyz).
    struct NamedKey {int type=0;std::vector<float> value;};
    std::optional<NamedKey> named_key(std::size_t container,const std::string& name) const;
    // Replaces the key's value and rebuilds the affected runtime track.
    void set_named_key_value(std::size_t container,const std::string& name,std::vector<float> value);
    // KEYFRAME_BASE::set_time on the container's named key (container transform channel, geometry lane or
    // function-parameter lane; duplicates across families are rejected). False when no key has the name.
    // List order is kept: a time that would cross a neighbour needs the unordered-curve rebuild (throws).
    bool retime_named_key(std::size_t container,const std::string& name,float seconds);
    // Container-local MATERIAL state (api__container_get_material). color[3]
    // is the material alpha; state.shininess is in GL units (value*128).
    // Pool-referenced materials are shared objects and are not modelled here.
    struct MaterialValue {std::array<float,4> color{};scene::Container::MaterialState state;bool lit=false;};
    std::optional<MaterialValue> material(std::size_t container) const;
    void set_material(std::size_t container,const MaterialValue& value);
    // Renderer view of a runtime-modified material, or null when unmodified.
    const scene::Container* material_override(std::size_t container) const;
    // Explicit geometry-lane retiming. Clock bounds remain cached until a
    // bounds-refreshing playback command; container-wide lookup is separate.
    bool retime_geometry_key(std::size_t container,const std::string& parameter,
                             const std::string& key,float seconds);
    void set_text(std::size_t container,std::string text);
    const std::string& text(std::size_t container) const;
    // GEOM_TEXT::character_position (TEXT+C8): a DynArray (operator[] 4A9190 keeps its storage and grows it with zeroed
    // records) that the plain rebuild 4AE870 writes only up to the last placed glyph. Records past it, such as the
    // trailing line feed's, keep what an earlier, longer text left there. Read by the TextFx plugins (mask 0x80).
    std::vector<std::array<float,2>>& character_position_records(std::size_t container) const {return character_position_records_[container];}
    bool visible(std::size_t container) const;
    void set_visible(std::size_t container,bool value);
    // WPosition PLUGIN_EXEC_PER_FIELD 10002320 re-runs updateMapPosition only when longitude/latitude (plus offsets)
    // differ from the last applied pair. A plugin that moved the container afterwards (I2DataPointDesign
    // MoveToPreset) keeps that position until then; the render layout phase honours this record.
    void settle_wposition(std::size_t container,float longitude,float latitude);
    std::optional<std::array<float,2>> settled_wposition(std::size_t container) const;
    // Runtime render state, separate from authored source and transform animation.
    void set_image_size(std::size_t container,unsigned width,unsigned height);
    std::optional<std::array<unsigned,2>> image_size(std::size_t container) const;
    void set_texture_mapping(std::size_t container,const scene::Container::TextureState& mapping);
    void clear_texture_mapping(std::size_t container);
    std::optional<scene::Container::TextureState> texture_mapping(std::size_t container) const;
    void set_texture_quality(std::size_t container,std::uint32_t quality);
    std::uint32_t texture_quality(std::size_t container) const;
    // Static pooled image references; empty detaches. No file I/O or plugin lifecycle.
    void set_texture_image(std::size_t container,const std::string& reference);
    const std::string& texture_image(std::size_t container) const;
    // TEXTURE::Load 66D820 creates a new non-database image for an empty
    // primary reference or a saved #... name (length > 1), not an ID lookup.
    // Independent loads and containers own distinct pictures. The original
    // spelling stays in texture_image for diagnostics, never as pool identity.
    // Runtime owner, either created during Load or subsequently attached.
    const std::shared_ptr<StillPicture>& texture_created_picture(std::size_t container) const;
    // Attach a live ordinary picture to an existing primary texture slot.
    // No global SDK-ID lookup, texture creation, activation or combined images.
    void set_texture_picture(std::size_t container,std::shared_ptr<StillPicture> picture,bool capability11);
    void set_affect_image_quality(std::size_t container,bool enabled);
    bool texture_affects_image_quality(std::size_t container) const;
    std::uint32_t texture_picture_quality(std::size_t container) const;
    const std::vector<DynamicImageResource>& dynamic_images() const {return dynamic_images_;}
    DynamicImageResource& dynamic_image(std::size_t container);
    // Renderer-owned cursor over this instance's original registration order.
    std::optional<std::size_t> request_next_auto_image(DynamicImageScheduler& scheduler);
    const scene::Scene& source() const { return source_; }
    // Runtime scene-graph mutation. Indices stay stable: new containers and
    // their copied function plugins are appended; removed containers are
    // unlinked from the tree and report removed()/!visible(), never reused.
    // add_node 657350: a default CONTAINER ("noname", active, no geometry).
    // A null base is only valid for an empty tree.
    std::size_t add_container(std::optional<std::size_t> base,TreePlace place);
    // copy_node 6592C0 + CONTAINER::operator= 5786B0: deep copy of the subtree
    // with current runtime state; copy_node_loop skips the new node itself.
    std::size_t copy_container(std::size_t source,std::size_t target,TreePlace place);
    // move_node 65A210; a no-op when target lies inside the source subtree.
    void move_container(std::size_t source,std::size_t target,TreePlace place);
    void delete_container(std::size_t container,TreeDelete mode);
    // FUNCTION::create_func_plugin 5C55E0: append a function plugin instance to
    // a live container; returns its (stable, appended) plugin index.
    std::size_t add_function_plugin(std::size_t container,scene::FunctionPlugin plugin);
    std::set<std::size_t> removed_function_plugins_;  // plugins a document DELETE removed (inert tombstones: indices stay stable)
    // Rule 4b (docs/OBJECT_MODEL.md): take `part` of a container's state from the document's render model (`d`, the same
    // pre-order container as `container`), rebuild the tracks/state that part drives and update the current pose for the
    // static members. False (with `why`) when this instance cannot follow the part.
    bool follow_document(std::size_t container,const scene::Container& d,const std::string& part,std::string& why);
    // Rule 4b for one function plugin: its parameter animation lanes and push-button events come from the document's plugin record.
    bool follow_function_plugin_document(std::size_t plugin,const scene::FunctionPlugin& d,std::string& why);
    // A document DELETE of a function plugin: the plugin stops running (its index is not reused, so every other index stays stable).
    bool remove_function_plugin(std::size_t plugin);
    bool function_plugin_removed(std::size_t plugin) const {return removed_function_plugins_.contains(plugin);}
    // CONTAINER::command 57B9D0 GEOM SET GEOM*<location>: the container's geometry
    // becomes a copy (GEOMETRY::operator= 4B1020) of a pooled group geometry;
    // the previous one is released and geometry_active is set. The tree's
    // containers animate on this container's director (AN_CONTAINER::Animate
    // 4322E0 -> AN_GEOMETRY::Animate 4459B0 -> SCENETREE::Animate 659330).
    void set_group_geometry(std::size_t container,const scene::Scene& geometry,std::string location);
    // GEOM DELETE: geometry released, geometry_active cleared.
    void delete_group_geometry(std::size_t container);
    // CONTAINER +geometry_active (0306) on a live container.
    void set_geometry_active(std::size_t container,bool value);
    bool removed(std::size_t container) const;
    void set_container_name(std::size_t container,std::string name);
    const std::optional<scene::Container::WindowMask>& window_mask(std::size_t container) const {return window_masks_.at(container);}
    // The container's own SHADER_PLUGIN float parameters with AN_SHADER_PLUGIN::Animate
    // 459C80 (case 1) applied; empty without a shader.
    const std::map<std::string,float>& shader_floats(std::size_t container) const {return shader_floats_.at(container);}
    // CONTAINER::calculate_local_data 58E8E0: nearest object, independent of 031B.
    const scene::Container::ExpertState* resolved_expert(std::size_t container) const;
    // 58E8E0: nearest key object with 030D active; inactive locals inherit.
    const scene::Container::KeyState* resolved_key(std::size_t container) const;
    const std::vector<scene::Transform>& pose() const { return pose_; }
    double time() const { return time_; }
    // Engine field ticks (Instance::tick) since load; per-field plugins such as RFxSmoke
    // advance once per field regardless of any director clock. 0 for offline time-seeking.
    std::uint64_t field_ticks() const { return field_ticks_; }
private:
    mutable std::map<std::size_t,std::vector<std::array<float,2>>> character_position_records_;
    using Target = std::pair<std::size_t, std::uint8_t>;
    scene::Scene source_;
    std::shared_ptr<ObjectRegistry> objects_;
    std::shared_ptr<ImagePool> image_pool_;
    std::vector<scene::Transform> pose_;
    std::vector<scene::Transform> evaluated_pose_;
    std::map<Target, PositionTrack> tracks_;
    std::map<Target, ScaleTrack> scale_tracks_;
    std::map<Target, RotationTrack> rotation_tracks_;
    std::map<std::size_t, double> animation_offsets_; // AN_CONTAINER::offset (C29): AN_CONTAINER::Animate 4322E0 animates every group at time - offset;
                                                      // Get_animation_start / end 430310 / 430670 add it to the bounds
    double container_offset(std::size_t container) const {
        const auto found = animation_offsets_.find(container);
        return found == animation_offsets_.end() ? 0.0 : found->second;
    }
    double function_offset(std::size_t plugin) const { // a container's function list is one of its animated groups
        const auto& owner = source_.function_plugins[plugin].container;
        return owner ? container_offset(*owner) : 0.0;
    }
    std::map<Target, FloatTrack> float_tracks_;
    struct PushButtonLane {std::size_t plugin;std::string name;EventState events;};
    std::vector<PushButtonLane> push_button_lanes_;
    std::vector<PushButtonEvent> push_button_events_;
    void animate_push_buttons(std::size_t director,double local,bool active);
    bool posing_start_=false;
    std::optional<bool> push_button_active_;  // set by tick: the director's is_active on entry to Update
    void apply_start_pose(std::size_t director,double seconds);
    std::map<Target, FloatTrack> window_mask_tracks_;
    // AN_TEXTURE lanes (property = 0C3x token byte) and their animated values,
    // folded into texture_mapping() over the authored/overridden state.
    std::map<Target, FloatTrack> texture_tracks_;
    std::map<Target, float> texture_values_;
    std::map<std::size_t,std::shared_ptr<const scene::Scene>> group_geometries_;
    std::vector<std::optional<scene::Container::WindowMask>> window_masks_;
    using FunctionTarget=std::pair<std::size_t,std::string>;
    std::map<FunctionTarget,FloatTrack> geometry_float_tracks_;
    std::map<FunctionTarget,IntegerTrack> geometry_integer_tracks_;
    std::vector<std::map<std::string,float>> geometry_values_;
    std::map<FunctionTarget,FloatTrack> shader_float_tracks_;
    std::vector<std::map<std::string,float>> shader_floats_;
    std::map<FunctionTarget,scene::Channel> geometry_channel_overrides_;
    std::map<std::size_t,scene::Container> material_overrides_;
    std::map<FunctionTarget,IntegerTrack> function_integer_tracks_;
    std::map<FunctionTarget,std::int32_t> function_integer_values_;
    std::map<FunctionTarget,bool> function_bool_values_;
    std::map<FunctionTarget,FloatTrack> function_float_tracks_;
    std::map<FunctionTarget,float> function_float_values_;
    std::map<FunctionTarget,std::string> function_string_values_;
    std::vector<std::optional<std::size_t>> function_owners_;
    std::map<Target, Point> overrides_;
    std::map<std::size_t,std::array<unsigned,2>> image_sizes_;
    std::map<std::size_t,scene::Container::TextureState> texture_mappings_;
    std::vector<std::uint32_t> texture_qualities_;
    std::map<std::string,std::uint32_t> image_qualities_;
    std::vector<std::string> texture_images_;
    std::vector<PictureReference> texture_created_pictures_;
    std::map<std::size_t,std::string> texts_;
    std::map<std::size_t,bool> visibility_;
    std::map<std::size_t,std::array<float,2>> settled_wposition_;
    std::vector<bool> affect_image_quality_;
    std::vector<DynamicImageResource> dynamic_images_;
    // Unsigned storage retains the original 32-bit increment wrap without UB.
    std::uint32_t scene_changes_=0;
    std::vector<std::uint32_t> container_changes_,transform_changes_;
    std::vector<std::array<std::uint32_t,4>> transform_vector_changes_;
    std::vector<scene::Timeline> directors_;
    std::map<std::pair<std::size_t,std::string>,std::pair<double,double>> extra_bounds_;
    std::vector<std::optional<std::size_t>> owners_;
    std::vector<DirectorPlayback> playback_;
    bool playback_configured_ = false;
    std::vector<bool> removed_;
    void initialize_container(std::size_t index);
    void initialize_texture(std::size_t index);
    void remove_group_geometry(std::size_t container);
    void initialize_function_plugin(std::size_t index);
    std::vector<std::size_t>& sibling_list(std::size_t container);
    void link(std::size_t node,std::optional<std::size_t> base,TreePlace place);
    void unlink(std::size_t node);
    void copy_state(std::size_t from,std::size_t to);
    void apply_director_pose(std::size_t director, double seconds);
    // Replays the animation that drives a container whose picture was replaced
    // (the scenes' one-shot sprite flipbooks). See set_texture_image.
    void restart_container_animation(std::size_t container);
    std::vector<std::pair<double,double>> animation_bounds() const;
    void refresh_director_bounds(std::size_t director);
    void evaluate(double seconds, bool stage);
    double time_ = 0;
    std::uint64_t field_ticks_ = 0;
    std::uint32_t tick_retrace_ = 0;  // the retrace counter of the last tick(): a restart continues on the engine's clock, not field_ticks_
    double field_period_ = 1001.0/60000.0;
};

// One field's PLUGIN_EXEC_PER_FIELD order. RENDERER_BASE::calculate_zsort 62FF40 runs, per layer, the
// scene's own function plugins (FUNCTION::execute 5C49E0, list order), then SCENE::update_local_data 641070
// walks the tree with CONTAINER::calculate_local_data 58E8E0: per container, its geometry plugin
// (GEOM_PLUGIN::execute 49CFC0) before its function plugins, then its children, then its next sibling. A
// container with no function plugin that is inactive is skipped with its whole subtree; one with a function
// plugin always runs and is descended. (The original also skips a function-less container whose scaling
// has a component <= 0; the runtime keeps no evaluated scaling, so that rule is not applied here.)
struct PerFieldStep {
    std::size_t container=0;               // npos for a scene-owned function plugin
    std::optional<std::size_t> plugin;     // function plugin index; absent = the container's geometry
};
std::vector<PerFieldStep> per_field_order(const Instance& instance);

} // namespace videlicet::runtime
