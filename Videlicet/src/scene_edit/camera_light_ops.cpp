// The scene objects LIGHT1..8 (LIGHT::command 005D97F0) and CAMERA1..16 (Rendercamera::command 00624EB0, whose value commands go through the CP_* helpers 00544F70 ...)
// plus the tracking commands shared with the clipper (Clipper::command 00541060) and the window mask. Everything follows the decompiled branch order and error texts.
// Run time members (LIGHT::draw_handles, Rendercamera::editing_state, the 2D tracking data) are kept in SceneEditor::Impl, never in the document.
#include "videlicet/scene_edit.hpp"

#include "native_math.hpp"
#include "object_ops.hpp"
#include "anim_ops.hpp"
#include "anim_update.hpp"
#include "ops.hpp"

#include <cmath>
#include <cstdlib>

namespace videlicet::scene_edit {

using namespace doc;

const Table<MaterialDoc>& material_table();

namespace {
// Director object number as `#n` shows it: the position in the stage (1-based) stands in for the engine's global numbering (same rule as the container's DIRECTOR GET)
std::uint32_t director_number_of(const SceneEditor::Impl& m, const std::string& name) {
    const auto& d = m.state.scene.stage.directors;
    for (std::size_t i = 0; i < d.size(); ++i)
        if (d[i].name == name) return static_cast<std::uint32_t>(i + 1);
    return 0;
}
}  // namespace

// ---- tracked containers --------------------------------------------------------------------------------------------------------------

std::optional<std::string> container_tree_path(SceneEditor::Impl& m, const EditNode* node) {
    std::string path;
    std::function<bool(const std::vector<EditNode>&, const std::string&)> search = [&](const std::vector<EditNode>& list, const std::string& base) {
        for (std::size_t i = 0; i < list.size(); ++i) {
            const std::string here = base + (base.empty() ? "" : "/") + std::to_string(i + 1);
            if (&list[i] == node) {
                path = here;
                return true;
            }
            if (search(list[i].children, here)) return true;
        }
        return false;
    };
    search(m.state.roots, "");
    if (path.empty()) return std::nullopt;
    return path;
}

EditNode& resolve_tracked_container(SceneEditor::Impl& m, const std::string& text) {
    // root_get_object_for_location + `get_object_type == 2` (CONTAINER): the location of a container of this scene, `SCENE*<scene>*TREE*<path|#n>`
    std::string rest = text;
    const std::string prefix = "SCENE*" + m.location + "*TREE*";
    if (rest.rfind(prefix, 0) == 0) rest.erase(0, prefix.size());
    else if (rest.rfind("SCENE*", 0) == 0) throw CommandError("invalid location as parameter");
    const Record parts = Record::split(rest, '*');
    EditNode* node = parts.fields.empty() || parts.fields[0].empty() ? nullptr : m.find_by_path(parts.fields[0]);
    if (!node) throw CommandError("invalid location as parameter");
    if (parts.fields.size() != 1) throw CommandError("need CONTAINER location as parameter");
    return *node;
}

std::string tracked_container_answer(SceneEditor::Impl& m, const std::optional<std::string>& path) {
    if (!path) return {};
    EditNode* node = m.find_by_path(*path);
    if (!node) return {};
    return "SCENE*" + m.location + "*TREE*#" + std::to_string(node->id) + " " + view(*node).name;
}

namespace {

int atoi_of(const std::string& s) { return std::atoi(s.c_str()); }
double atof_of(const std::string& s) { return std::atof(s.c_str()); }
float f32(double v) { return static_cast<float>(v); }

// ---- the CP_* helpers (00544F80 CP_STATE_BOOL, 00545270 CP_VALUE_FLOAT, 005456A0 CP_VALUE_TRIPLEFLOAT, 00545930 CP_VALUE_STRING) ----------------------------------------
// Each returns whether it matched the location name (CP_DONE); `changed` says a SET took a value that the caller must apply.
struct Cp {
    const std::string& location;
    const std::string& verb;
    const Record& args;
    std::string answer;
    bool done = false;
    Cp(const std::string& l, const std::string& v, const Record& a) : location(l), verb(v), args(a) {}

    bool boolean(const char* name, bool current, bool& value) {
        done = false;
        if (location != name) return false;
        done = true;
        if (verb == "GET") {
            answer = current ? "1" : "0";
            return false;
        }
        if (verb == "SET") {
            if (args.num_fields() == 1) {
                const std::string& v = args[0];
                if (v == "1" || v == "TRUE" || v == "YES" || v == "ON") return value = true, true;
                if (v == "0" || v == "FALSE" || v == "NO" || v == "OFF") return value = false, true;
            }
            throw CommandError("Command SET needs 1/TRUE/YES/ON or 0/FALSE/NO/OFF as argument");
        }
        throw CommandError(std::string("Location ") + name + " needs command SET or GET");
    }
    bool real(const char* name, float current, float& value) {
        done = false;
        if (location != name) return false;
        done = true;
        if (verb == "GET") {
            answer = printf_string("%f", static_cast<double>(current));
            return false;
        }
        if (verb != "SET") throw CommandError(std::string("Location ") + name + " needs command SET or GET");
        if (args.num_fields() != 1) throw CommandError("Command SET needs one float as argument");
        value = f32(atof_of(args[0]));
        return true;
    }
    bool triple(const char* name, Vec3 current, Vec3& value) {
        done = false;
        if (location != name) return false;
        done = true;
        if (verb == "GET") {
            answer = printf_string("%f %f %f", static_cast<double>(current.x), static_cast<double>(current.y), static_cast<double>(current.z));
            return false;
        }
        if (verb != "SET") throw CommandError(std::string("Location ") + name + " needs command SET or GET");
        if (args.num_fields() != 3) throw CommandError("Command SET needs three floats as arguments");
        value = {f32(atof_of(args[1])), f32(atof_of(args[2])), f32(atof_of(args[3]))};
        return true;
    }
};

// ---- POSXYZ::command 00617800 / ROTATION::command 0063DBC0 below a LIGHT or camera -----------------------------------------------------------
std::string posxyz_sub_command(PosXyz& p, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    const std::string& part = location.fields[at];
    if (part == "OBJECT_TYPE" && verb == "GET") return "POSITION";
    if (part == "ANIMATION") {
        if (!p.animation) return " ";
        throw Unreconstructed("POSITION*ANIMATION of an animated position (AN_POSITION::command) is not reconstructed");
    }
    float* member = part == "X" ? &p.pos.x : part == "Y" ? &p.pos.y : part == "Z" ? &p.pos.z : nullptr;
    if (!member) throw CommandError("invalid command");
    if (verb == "SET") {
        *member = f32(atof_of(args[0]));
        return {};
    }
    if (verb != "GET") throw CommandError("Location " + part + " needs command SET or GET");
    return printf_string("%f", static_cast<double>(*member));
}
std::string rotation_sub_command(RotationDoc& r, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    const std::string& part = location.fields[at];
    if (part == "OBJECT_TYPE" && verb == "GET") return "ROTATION";
    if (part == "ANIMATION") {
        if (!r.animation) return " ";
        throw Unreconstructed("ROTATION*ANIMATION of an animated rotation (AN_ROTATION::command) is not reconstructed");
    }
    float* member = part == "X" ? &r.rot.x : part == "Y" ? &r.rot.y : part == "Z" ? &r.rot.z : nullptr;
    if (!member) throw CommandError("invalid command");
    if (verb == "SET") {
        *member = f32(atof_of(args[0]));
        return {};
    }
    if (verb == "SET_RELATIVE") {  // ROTATION::set_relative_x / _y / _z 0063D8C0 / 0063D9C0 / 0063DAC0
        native_math::rotation_set_relative(r.rot, part == "X" ? 0 : part == "Y" ? 1 : 2, f32(atof_of(args[0])));
        return {};
    }
    if (verb != "GET") throw CommandError("Location " + part + " need command SET or GET");  // the engine's wording
    return printf_string("%f", static_cast<double>(*member));
}

// `<kind>*TRACK*OBJECT SET|GET` of a LIGHT or camera (the same text three times in the engine). `ref` is the saved record (written only while the container exists); `orphan` is the
// tracking-active flag a SET keeps when no container is tracked.
template <class R>
std::string track_object(SceneEditor::Impl& m, std::optional<R>& ref, bool& orphan_active, const std::string& verb, const Record& args) {
    if (verb == "SET") {
        if (args[0] == "NONE") {
            ref.reset();
            orphan_active = false;
            return {};
        }
        EditNode& node = resolve_tracked_container(m, args[0]);
        const auto path = container_tree_path(m, &node);
        if (!path) throw CommandError("invalid location as parameter");
        if (!ref) ref = R{};
        ref->location = *path;
        ref->active = Flag(true);
        return {};
    }
    if (verb != "GET") throw CommandError("Location OBJECT needs commands SET or GET");
    if (ref && m.find_by_path(ref->location)) return tracked_container_answer(m, ref->location);
    if (ref) orphan_active = static_cast<bool>(ref->active);  // the engine clears the stale pointer, the flag stays
    ref.reset();
    return {};
}

}  // namespace

std::string posxyz_command(PosXyz& p, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    if (at < location.fields.size()) return posxyz_sub_command(p, location, at, verb, args);
    if (verb == "SET") {
        if (args.num_fields() != 3) throw CommandError("Command SET need position X, Y and Z as argument");
        p.pos = {f32(atof_of(args[1])), f32(atof_of(args[2])), f32(atof_of(args[3]))};
        return {};
    }
    if (verb != "GET") throw CommandError("Location POSITION need command SET or GET");
    return printf_string("%f %f %f", static_cast<double>(p.pos.x), static_cast<double>(p.pos.y), static_cast<double>(p.pos.z));
}

// ---- LIGHT::command 005D97F0 ----------------------------------------------------------------------------------------------------------------

std::string SceneEditor::Impl::light_command(std::size_t index, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    LightDoc& light = state.scene.lights[index];
    if (at >= location.fields.size()) throw CommandError("invalid command");
    const std::string& part = location.fields[at];
    const std::string who = "LIGHT" + std::to_string(index + 1);
    if (part == "OBJECT_TYPE" && verb == "GET") return "LIGHT";
    if (part == "DATA" && verb == "GET")
        return printf_string("%f %f %f %f %f %f %f", static_cast<double>(light.position.pos.x), static_cast<double>(light.position.pos.y), static_cast<double>(light.position.pos.z),
                             static_cast<double>(light.rotation.rot.x), static_cast<double>(light.rotation.rot.y), static_cast<double>(light.rotation.rot.z),
                             static_cast<double>(light.exponent));
    const auto track = [&](bool rotation) -> std::string {
        // `TRACK` with a field after it: OBJECT or ACTIVE
        const std::string& sub = location.fields[at + 2];
        std::optional<TrackingRef>& ref = rotation ? light.rot_tracking : light.pos_tracking;
        bool& orphan = orphan_flags[who + (rotation ? "*ROTATION" : "*POSITION") + "*ACTIVE"];
        if (sub == "OBJECT") return track_object(*this, ref, orphan, verb, args);
        if (sub != "ACTIVE") throw CommandError("Location TRACK needs sublocation OBJECT or ACTIVE");
        if (verb == "SET") {
            const bool v = atoi_of(args[0]) != 0;
            if (ref) ref->active = Flag(v);
            else orphan = v;
            return {};
        }
        if (verb != "GET") throw CommandError("Location ACTIVE needs commands SET or GET");
        return (ref ? static_cast<bool>(ref->active) : orphan) ? "1" : "0";
    };
    if (part == "POSITION") {
        if (at + 1 >= location.fields.size()) {
            if (verb == "SET") {
                if (args.num_fields() != 3) throw CommandError("Command SET need position X, Y and Z as argument");
                light.position.pos = {f32(atof_of(args[1])), f32(atof_of(args[2])), f32(atof_of(args[3]))};
                return {};
            }
            if (verb != "GET") throw CommandError("Location POSITION need command SET or GET");
            const Vec3 p = light.position.pos;
            return printf_string("%f %f %f", static_cast<double>(p.x), static_cast<double>(p.y), static_cast<double>(p.z));
        }
        if (location.fields[at + 1] == "TRACK" && at + 2 < location.fields.size()) return track(false);
        return posxyz_sub_command(light.position, location, at + 1, verb, args);
    }
    if (part == "ROTATION") {
        if (at + 1 >= location.fields.size()) {
            if (verb == "SET") {
                if (args.num_fields() != 3) throw CommandError("Command SET need position X, Y and Z as argument");  // the engine's text says "position"
                light.rotation.rot = {f32(atof_of(args[1])), f32(atof_of(args[2])), f32(atof_of(args[3]))};
                return {};
            }
            if (verb != "GET") throw CommandError("Location ROTATION need command SET or GET");
            const Vec3 r = light.rotation.rot;
            return printf_string("%f %f %f", static_cast<double>(r.x), static_cast<double>(r.y), static_cast<double>(r.z));
        }
        if (location.fields[at + 1] == "TRACK" && at + 2 < location.fields.size()) return track(true);
        return rotation_sub_command(light.rotation, location, at + 1, verb, args);
    }
    if (part == "COLOR") return material_table().run(*this, light.color, location, at, verb, args);
    if (part == "TYPE") {
        if (verb == "GET") {  // each matching type appends its own answer; type 0 and other numbers answer nothing
            if (light.type == 1) return "LOCAL";
            if (light.type == 2) return "SPOT";
            if (light.type == 3) return "INFINITE";
            return {};
        }
        if (verb != "SET") throw CommandError("Location TYPE need command SET or GET");
        if (args[0] == "LOCAL") light.type = 1;
        else if (args[0] == "SPOT") light.type = 2;
        else if (args[0] == "INFINITE") light.type = 3;
        else throw CommandError("Command SET needs LOCAL, SPOT or INFINITE as argument");
        return {};
    }
    const auto one_float = [&](const char* name, float& member, bool limited, float low, float high) -> std::string {
        if (verb == "GET") return printf_string("%f", static_cast<double>(member));
        if (verb != "SET") throw CommandError(std::string("Location ") + name + " need command SET or GET");
        if (args.num_fields() != 1) throw CommandError(std::string("Command ") + name + " needs float as argument");
        float v = f32(atof_of(args[0]));
        if (limited) {  // LIGHT::set_exponent 00451EF0 (0 .. 128)
            if (v < low) v = low;
            if (v > high) v = high;
        }
        member = v;
        return {};
    };
    if (part == "EXPONENT") return one_float("EXPONENT", light.exponent, true, 0.0f, 128.0f);
    if (part == "CONST_ATTENUATION") return one_float("CONST_ATTENUATION", light.const_attenuation, false, 0, 0);
    if (part == "LINEAR_ATTENUATION") return one_float("LINEAR_ATTENUATION", light.linear_attenuation, false, 0, 0);
    if (part == "QUAD_ATTENUATION") return one_float("QUAD_ATTENUATION", light.quad_attenuation, false, 0, 0);
    if (part == "VISIBLE") {
        if (verb == "SET") {
            if (args.num_fields() != 1) throw CommandError("Command SET need value 0 or 1 as argument");
            light_draw_handles[index] = atoi_of(args[1]) != 0;
            return {};
        }
        if (verb != "GET") throw CommandError("Location VISIBLE need command SET or GET");
        return light_draw_handles[index] ? "1" : "0";
    }
    if (part == "NAME") {
        if (verb == "GET") return light.name;
        if (verb != "SET") throw CommandError("Location NAME needs command SET or GET");
        light.name = args[0];
        return {};
    }
    if (part == "ACTIVE") {
        if (verb == "GET") return light.active == 0 ? "0" : "1";
        if (verb != "SET") throw CommandError("Location ACTIVE needs command SET or GET");
        const int v = atoi_of(args[0]);
        if (v >= 2) throw CommandError("ACTIVE SET needs 0 or 1 as argument");  // signed compare: a negative number is stored
        light.active = static_cast<std::uint32_t>(v);
        return {};
    }
    if (part == "ANIMATION" && verb == "UPDATE" && at + 2 == location.fields.size() && location.fields[at + 1] == "KEY" && light.animation) {  // A5b: AN_LIGHT::Update_keyframe 00452630
        update_light_keyframes(*this, light, convert_time(args[0]));
        return {};
    }
    if (part == "ANIMATION") return object_animation_command(*this, light.animation, light.director, GroupKind::Light, location, at + 1, verb, args, "LIGHT");
    if (part == "DIRECTOR") {
        if (verb != "GET") throw CommandError("Location DIRECTOR needs command SET");
        return light.director ? "#" + std::to_string(director_number_of(*this, *light.director)) : std::string();
    }
    throw CommandError("invalid command");  // CUTOFF is not a command of LIGHT::command: the light editor's `CUTOFF SET` is answered by this error in the engine too
}

// ---- Rendercamera::command 00624EB0 ---------------------------------------------------------------------------------------------------------

namespace {

// Rendercamera::Update_Direction 0061E9B0: the direction vector keeps its length and is turned by the pan (rot.y) and tilt (rot.x)
void update_direction(CameraDoc& c) {
    const Vec3 d = c.direction.pos;
    const float squared = d.x * d.x + d.y * d.y + d.z * d.z;
    const double length = std::sqrt(static_cast<double>(squared));
    native_math::Matrix m;
    m.rotate_y(c.pan);
    m.rotate_x(c.tilt);
    c.direction.pos = m.apply(Vec3{0.0f, 0.0f, static_cast<float>(-0.0 - length)});
}

double half_size(int size) { return static_cast<double>(size) * 0.5; }

}  // namespace

float camera_center_percent(float percent, int output_size) {
    // Rendercamera::Load D0F / D10 stores cx = size * 0.5 * percent / 100 (a float member), Save writes cx * 100 / (size * 0.5): the engine's own round trip
    const float cx = f32(half_size(output_size) * static_cast<double>(percent) / 100.0);
    return f32(static_cast<double>(cx) * 100.0 / half_size(output_size));
}

std::string SceneEditor::Impl::camera_command(std::size_t index, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    CameraDoc& cam = state.scene.cameras[index];
    CameraRuntime& rt = camera_runtime[index];
    if (at >= location.fields.size()) throw CommandError("unknown location");
    const std::string& part = location.fields[at];
    const std::string who = "CAMERA" + std::to_string(index + 1);
    if (part == "MATRIX" && verb == "GET") throw Unreconstructed("CAMERA*MATRIX GET (the camera's result matrix is computed by the renderer)");
    if (part == "OBJECT_TYPE" && verb == "GET") return "RENDERCAMERA";
    const int size_x = config.output_size_x, size_y = config.output_size_y;
    if (part == "DATA" && verb == "GET") {
        if (size_x == 0 || size_y == 0) throw Unreconstructed("CAMERA*DATA GET needs the output size (VID_output_size_x / _y) of the configuration");
        return printf_string("%f %f %f %f %f %f %f %f %f %f %f %f %d %f %f %f %f %f %f %d %f %f %f %f %f", static_cast<double>(cam.pos.pos.x), static_cast<double>(cam.pos.pos.y),
                             static_cast<double>(cam.pos.pos.z), static_cast<double>(cam.pan), static_cast<double>(cam.tilt), static_cast<double>(cam.fovy),
                             static_cast<double>(cam.focal_plane_near), static_cast<double>(cam.focal_range_near), static_cast<double>(cam.focal_value_near),
                             static_cast<double>(cam.focal_plane_far), static_cast<double>(cam.focal_range_far), static_cast<double>(cam.focal_value_far),
                             (rt.editing_state & 4) != 0 ? 1 : 0, static_cast<double>(cam.twist), static_cast<double>(camera_center_percent(cam.cx_percent, size_x)),
                             static_cast<double>(camera_center_percent(cam.cy_percent, size_y)), static_cast<double>(cam.focus_distance_offset),
                             static_cast<double>(cam.focal_plane_internal), static_cast<double>(cam.focal_f_stop), state.scene.draw_defocus_mode != 0 ? 1 : 0,
                             static_cast<double>(cam.focal_plane), static_cast<double>(cam.focal_blank), static_cast<double>(cam.focal_falloff_near),
                             static_cast<double>(cam.focal_falloff_far), static_cast<double>(cam.focal_magnitude));
    }
    Cp cp{part, verb, args};
    const auto tracking = [&](bool rotation) -> std::string {
        // `TRACK` followed by a field: OBJECT, ACTIVE (and for the rotation TRACK_FOCUS_ACTIVE) through CP_STATE_BOOL
        const std::string& sub = location.fields[at + 2];
        Cp state_cp{sub, verb, args};
        bool v = false;
        if (sub == "OBJECT") {
            if (!rotation) {
                bool& orphan = orphan_flags[who + "*POSITION*ACTIVE"];
                return track_object(*this, cam.pos_tracking, orphan, verb, args);
            }
            bool& orphan = orphan_flags[who + "*ROTATION*ACTIVE"];
            // the rotation record carries the track-focus flag too: a new record starts with it cleared
            return track_object(*this, cam.rot_tracking, orphan, verb, args);
        }
        const bool current_active = rotation ? (cam.rot_tracking ? static_cast<bool>(cam.rot_tracking->active) : orphan_flags[who + "*ROTATION*ACTIVE"])
                                             : (cam.pos_tracking ? static_cast<bool>(cam.pos_tracking->active) : orphan_flags[who + "*POSITION*ACTIVE"]);
        if (state_cp.boolean("ACTIVE", current_active, v)) {
            if (rotation) {
                if (cam.rot_tracking) cam.rot_tracking->active = Flag(v);
                else orphan_flags[who + "*ROTATION*ACTIVE"] = v;
            } else {
                if (cam.pos_tracking) cam.pos_tracking->active = Flag(v);
                else orphan_flags[who + "*POSITION*ACTIVE"] = v;
            }
        }
        if (state_cp.done) return state_cp.answer;
        if (rotation) {
            const bool focus = cam.rot_tracking ? static_cast<bool>(cam.rot_tracking->track_focus_active) : orphan_flags[who + "*ROTATION*TRACK_FOCUS_ACTIVE"];
            if (state_cp.boolean("TRACK_FOCUS_ACTIVE", focus, v)) {
                if (cam.rot_tracking) cam.rot_tracking->track_focus_active = Flag(v);
                else orphan_flags[who + "*ROTATION*TRACK_FOCUS_ACTIVE"] = v;
            }
            if (state_cp.done) return state_cp.answer;
            throw CommandError("Location TRACK_FOCUS_ACTIVE needs sublocation OBJECT or ACTIVE");
        }
        throw CommandError("Location TRACK needs sublocation OBJECT or ACTIVE");
    };
    if (part == "POSITION") {
        if (at + 1 < location.fields.size()) {
            if (location.fields[at + 1] == "TRACK" && at + 2 < location.fields.size()) return tracking(false);
            if (verb == "SET_RELATIVE") {
                const std::string& axis = location.fields[at + 1];
                if (axis == "X" || axis == "Y" || axis == "Z") {
                    // Rendercamera::set_position_relative 00620290: the offset is turned by the camera's twist, pan and tilt and added to the position
                    const float v = f32(atof_of(args[1]));
                    native_math::Matrix m;
                    m.rotate_z(cam.twist);
                    m.rotate_y(cam.pan);
                    m.rotate_x(cam.tilt);
                    const Vec3 moved = m.apply(Vec3{axis == "X" ? v : 0.0f, axis == "Y" ? v : 0.0f, axis == "Z" ? v : 0.0f});
                    cam.pos.pos = {cam.pos.pos.x + moved.x, cam.pos.pos.y + moved.y, cam.pos.pos.z + moved.z};
                    return {};
                }
            }
            return posxyz_sub_command(cam.pos, location, at + 1, verb, args);
        }
        Vec3 v;
        if (cp.triple("POSITION", cam.pos.pos, v)) cam.pos.pos = v;
        return cp.answer;
    }
    if (part == "ROTATION") {
        if (at + 1 < location.fields.size()) {
            if (location.fields[at + 1] == "TRACK" && at + 2 < location.fields.size()) return tracking(true);
            RotationDoc rotation;  // the camera's `rot` is {tilt, pan, twist} = {x, y, z}
            rotation.rot = {cam.tilt, cam.pan, cam.twist};
            const std::string out = rotation_sub_command(rotation, location, at + 1, verb, args);
            cam.tilt = rotation.rot.x;
            cam.pan = rotation.rot.y;
            cam.twist = rotation.rot.z;
            return out;
        }
        Vec3 v;
        if (cp.triple("ROTATION", Vec3{cam.tilt, cam.pan, cam.twist}, v)) {
            cam.tilt = v.x;
            cam.pan = v.y;
            cam.twist = v.z;
        }
        return cp.answer;
    }
    if (part == "VIEW") {
        if (verb == "SET") {
            if (args[0] == "PERSPECTIVE") {
                cam.projection = 0;
                return {};
            }
            if (args[0] != "ORTHOGONAL") throw CommandError("Command SET need PERSPECTIVE or ORTHOGONAL as argument");
            // VIEW SET ORTHOGONAL derives the frustum (saved as D19) from tan(fovy / 2), the camera distance, Get_Aspect and the centre shift with a mix of float and double
            // arithmetic whose rounding the decompile does not settle (no corpus camera is orthogonal to check it against): explicit, not guessed
            throw Unreconstructed("CAMERA*VIEW SET ORTHOGONAL (the frustum computation of Rendercamera::command 00624EB0) is not reconstructed");
        }
        if (verb != "GET") throw CommandError("Location VIEW need command SET or GET");
        return cam.projection != 0 ? "ORTHOGONAL" : "PERSPECTIVE";
    }
    if (part == "FRUSTUM") {
        if (verb == "SET") {
            if (args.num_fields() < 4) throw CommandError("Command FRUSTUM SET needs arguments left right bottom top");
            for (std::size_t i = 0; i < 4; ++i) cam.ortho[i] = f32(atof_of(args[i + 1]));
            return {};
        }
        if (verb == "GET") return printf_string("%.4f %.4f %.4f %.4f", static_cast<double>(cam.ortho[0]), static_cast<double>(cam.ortho[1]), static_cast<double>(cam.ortho[2]), static_cast<double>(cam.ortho[3]));
        if (verb == "SCROLL") {
            if (args.num_fields() != 2) throw CommandError("Command FRUSTUM SCROLL needs arguments dx dy.");
            const float dx = f32(atof_of(args[1])), dy = f32(atof_of(args[2]));
            cam.ortho = {dx + cam.ortho[0], dx + cam.ortho[1], dy + cam.ortho[2], dy + cam.ortho[3]};
            return {};
        }
    }
    float v = 0;
    bool b = false;
    // the value commands in the engine's order (each CP_* call is followed by `if (CP_DONE()) return`)
    if (cp.real("PAN", cam.pan, v)) {
        cam.pan = v;
        update_direction(cam);  // Rendercamera::Update_Direction 0061E9B0 rewrites the saved direction (D08)
    }
    if (cp.done) return cp.answer;
    if (cp.real("TILT", cam.tilt, v)) {
        cam.tilt = v;
        update_direction(cam);
    }
    if (cp.done) return cp.answer;
    if (cp.real("TWIST", cam.twist, v)) {
        cam.twist = v;
        update_direction(cam);
    }
    if (cp.done) return cp.answer;
    if (cp.real("ZOOM", cam.fovy, v)) cam.fovy = v > 100.0f ? 100.0f : (v < 0.0001f ? 0.000099999997f : v);  // Rendercamera::Set_Fovy 00412080
    if (cp.done) return cp.answer;
    struct FloatMember {
        const char* name;
        float CameraDoc::*member;
    };
    static const FloatMember members[] = {{"FOCAL_PLANE_NEAR", &CameraDoc::focal_plane_near}, {"FOCUS_DISTANCE_OFFSET", &CameraDoc::focus_distance_offset},
                                          {"FOCAL_RANGE_NEAR", &CameraDoc::focal_range_near}, {"FOCAL_VALUE_NEAR", &CameraDoc::focal_value_near},
                                          {"FOCAL_PLANE_FAR", &CameraDoc::focal_plane_far}, {"FOCAL_RANGE_FAR", &CameraDoc::focal_range_far},
                                          {"FOCAL_VALUE_FAR", &CameraDoc::focal_value_far}, {"FOCAL_F_STOP", &CameraDoc::focal_f_stop},
                                          {"FOCAL_PLANE_INTERNAL", &CameraDoc::focal_plane_internal}, {"FOCUS_PLANE", &CameraDoc::focal_plane},
                                          {"FOCUS_BLANK", &CameraDoc::focal_blank}, {"FOCUS_FALLOFF_NEAR", &CameraDoc::focal_falloff_near},
                                          {"FOCUS_FALLOFF_FAR", &CameraDoc::focal_falloff_far}, {"FOCUS_MAGNITUDE", &CameraDoc::focal_magnitude}};
    for (const auto& fm : members) {
        if (cp.real(fm.name, cam.*fm.member, v)) cam.*fm.member = v;
        if (cp.done) return cp.answer;
    }
    if (part == "CENTER_SHIFT_X" || part == "CENTER_SHIFT_Y") {
        const bool x = part == "CENTER_SHIFT_X";
        const int size = x ? size_x : size_y;
        if (size == 0) throw Unreconstructed("CAMERA*" + part + " needs the output size (VID_output_size) of the configuration");
        float& percent = x ? cam.cx_percent : cam.cy_percent;
        if (cp.real(part.c_str(), camera_center_percent(percent, size), v)) percent = camera_center_percent(v, size);  // cx = size / 2 * v / 100 (a float), saved back as cx * 100 / (size / 2)
        return cp.answer;
    }
    if (cp.boolean("EXTERNAL", static_cast<bool>(cam.use_external), b)) cam.use_external = Flag(b);  // the Virtual Set licence check: the engine answers every feature as licensed (docs/ARTIST_TCL_HOST.md)
    if (cp.done) return cp.answer;
    if (cp.boolean("VERBOSE", (rt.editing_state & 4) != 0, b)) rt.editing_state = b ? rt.editing_state | 4u : rt.editing_state & ~4u;
    if (cp.done) return cp.answer;
    if (cp.boolean("REMOTE_PLANE", static_cast<bool>(cam.tracking_remote_focus_active), b)) cam.tracking_remote_focus_active = Flag(b);
    if (cp.done) return cp.answer;
    if (cp.boolean("LINK_FOV_BLUR", static_cast<bool>(cam.link_fov_to_focus_blur), b)) cam.link_fov_to_focus_blur = Flag(b);
    if (cp.done) return cp.answer;
    if (cp.boolean("LINK_FRONT_LENS_OFFSET", static_cast<bool>(cam.use_front_lens_offset), b)) cam.use_front_lens_offset = Flag(b);
    if (cp.done) return cp.answer;
    if (cp.boolean("2D_TRACKING", rt.tracking_2d, b)) rt.tracking_2d = b;
    if (cp.done) return cp.answer;
    if (cp.boolean("2D_TRACKING_0", true, b)) {  // 2D_TRACKING_0: the remembered offsets become the current ones
        rt.pan_offset = rt.remember_pan;
        rt.tilt_offset = rt.remember_tilt;
        rt.x_offset = rt.remember_x;
        rt.y_offset = rt.remember_y;
    }
    if (cp.done) return cp.answer;
    if (cp.real("2D_PAN_FACTOR", rt.pan_factor, v)) rt.pan_factor = v;
    if (cp.done) return cp.answer;
    if (cp.real("2D_TILT_FACTOR", rt.tilt_factor, v)) rt.tilt_factor = v;
    if (cp.done) return cp.answer;
    if (cp.real("2D_PAN_OFFSET", rt.x_offset, v)) rt.pan_offset = rt.x_offset = v;
    if (cp.done) return cp.answer;
    if (cp.real("2D_TILT_OFFSET", rt.y_offset, v)) rt.tilt_offset = rt.y_offset = v;
    if (cp.done) return cp.answer;
    if (cp.real("WALL_DISTANCE", rt.wall_distance, v)) rt.wall_distance = v;
    if (cp.done) return cp.answer;
    if (cp.boolean("INFINITE_HANDLE", (rt.editing_state & 2) != 0, b)) rt.editing_state = b ? rt.editing_state | 2u : rt.editing_state & ~2u;
    if (cp.done) return cp.answer;
    if (cp.boolean("VISIBLE", (rt.editing_state & 1) != 0, b)) rt.editing_state = b ? rt.editing_state | 1u : rt.editing_state & ~1u;
    if (cp.done) return cp.answer;
    if (part == "TYPE") {  // CP_VALUE_STRING with the empty text: GET answers it, SET takes one field and does nothing
        if (verb == "GET") return {};
        if (verb == "SET") {
            if (args.num_fields() != 1) throw CommandError("Command SET needs one string as argument");
            return {};
        }
        throw CommandError("Location TYPE needs command SET or GET");
    }
    if (cp.boolean("LOCK", static_cast<bool>(cam.locked), b)) cam.locked = Flag(b);
    if (cp.done) return cp.answer;
    if (part == "ANIMATION" && verb == "UPDATE" && at + 2 == location.fields.size() && location.fields[at + 1] == "KEY" && cam.animation) {  // A5b: AN_CAMERA::Update_keyframe 00414C90
        update_camera_keyframes(*this, cam, convert_time(args[0]));
        return {};
    }
    if (part == "ANIMATION") return object_animation_command(*this, cam.animation, cam.director, GroupKind::Camera, location, at + 1, verb, args, "CAMERA");
    if (part == "DIRECTOR") {
        if (verb != "GET") throw CommandError("Location DIRECTOR needs command SET");
        return cam.director ? "#" + std::to_string(director_number_of(*this, *cam.director)) : std::string();
    }
    throw CommandError("unknown location");
}

}  // namespace videlicet::scene_edit
