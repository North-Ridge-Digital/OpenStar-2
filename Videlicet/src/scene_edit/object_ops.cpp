// The small container objects of A4b (shadow caster / receiver, projector, projection target, clipper target, extrusion) from the viz.exe 2.8 decompile: every handler
// follows the branch order, the field-count checks and the error texts of the engine function named above it. Not reconstructed (explicit Unreconstructed) are the
// effects that need the engine's meshes: EXTRUSION::MakeExtrusion, CONTAINER::is_3d of a container with a geometry.
#include "videlicet/scene_edit.hpp"

#include "object_ops.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>

namespace videlicet::scene_edit {

using namespace doc;

std::string printf_string(const char* format, ...) {
    char buffer[1200];
    va_list list;
    va_start(list, format);
    std::vsnprintf(buffer, sizeof buffer, format, list);
    va_end(list);
    return buffer;
}

// ---- defaults and assignments -------------------------------------------------------------------------------------------------------

ShadowCasterDoc native_shadow_caster() {
    ShadowCasterDoc o;  // 0065D600: alpha 0.3, layer 255, lights 1, colour black, auto_fading true
    o.alpha = 0.30000001f;
    o.layer = 255;
    o.lights = 1;
    o.rgb = {0, 0, 0};
    o.auto_fading = 1;
    return o;
}
ShadowReceiverDoc native_shadow_receiver() {
    ShadowReceiverDoc o;  // 0065E410
    o.layer = 1;
    o.alpha = 1.0f;
    o.clipping = 1;
    o.culling = 1;
    o.show = 1;
    o.draw_key = 0;
    o.key_alpha = 1.0f;
    return o;
}
ProjectorDoc native_projector() {
    ProjectorDoc o;  // 0061CD30
    o.fovy = 45.0f;
    o.tex_scale = {1, 1, 1, 1};
    o.layer = 255;
    o.show = 1;
    o.tex_bias = {0, 0, 0, 0};
    return o;
}
ProjectionTargetDoc native_projection_target() {
    ProjectionTargetDoc o;  // 0061C2E0
    o.layer = 1;
    o.alpha = 1.0f;
    o.culling = 1;
    return o;
}
CacheLayerDoc native_clipper_target() { return CacheLayerDoc{1}; }  // 005421E0

namespace {
BezierHandle default_handle() {  // BEZIER_HANDLE::BEZIER_HANDLE 004012B0 (left_weight = right_weight = 0.3f)
    BezierHandle h;
    h.left_angle = 0;
    h.left_weight = 0.30000001f;
    h.left_mode = 0;
    h.right_angle = 0;
    h.right_weight = 0.30000001f;
    h.right_mode = 0;
    h.lock_mode = 0;
    return h;
}
Spline3d default_spline() {  // C3dSpline::init 0052F620 and the EXTRUSION constructor (which switches interpolation off): two points, the second at z = -10
    Spline3d s;
    s.interpolate = Flag(false);
    s.closed = Flag(false);
    s.closeness = 0.5f;
    BezierPoint3 a, b;
    a.position = {0, 0, 0};
    b.position = {0, 0, -10.0f};
    a.handle = b.handle = default_handle();
    s.points = {a, b};
    return s;
}
}  // namespace

ExtrusionDoc native_extrusion() {
    ExtrusionDoc e;  // 005076A0
    e.expert_spline = default_spline();
    e.simple_spline = default_spline();
    e.shading_angle = 30.0f;
    e.backface = Flag(true);
    e.follow_path = Flag(false);
    e.mode = Flag(false);
    e.bevel_size = 0.0f;
    e.bevel_type = 0;
    e.bevel_back = Flag(true);
    e.bevel_closeness = 2.0f;
    return e;
}

void assign_shadow_caster(ShadowCasterDoc& to, const ShadowCasterDoc& from) { to = from; }
void assign_shadow_receiver(ShadowReceiverDoc& to, const ShadowReceiverDoc& from) { to = from; }
void assign_projector(ProjectorDoc& to, const ProjectorDoc& from) {
    to.layer = from.layer;
    to.fovy = from.fovy;
    to.show = from.show;
}
void assign_projection_target(ProjectionTargetDoc& to, const ProjectionTargetDoc& from) { to.layer = from.layer; }
void assign_clipper_target(CacheLayerDoc& to, const CacheLayerDoc& from) { to.layer = from.layer; }

// ---- common pieces of the decompiled handlers ---------------------------------------------------------------------------------------

namespace {

int atoi_of(const std::string& s) { return std::atoi(s.c_str()); }
double atof_of(const std::string& s) { return std::atof(s.c_str()); }

// OBJECT_TYPE GET answers ON[get_object_type()]: the type names of ?ON@@3PAPBDA (tests/recon/ida_read_table.py)
bool object_type(const Record& location, std::size_t at, const std::string& verb, const char* name, std::string& answer) {
    if (location.fields[at] == "OBJECT_TYPE" && verb == "GET") {
        answer = name;
        return true;
    }
    return false;
}

// `LAYER` / `LIGHTS` / `PLANES`: GET answers " " for 0 else "<n> " for every set bit among the first `bits`; SET rebuilds the member from the numbers
std::string bits_get(std::uint32_t value, int bits) {
    if (value == 0) return " ";
    std::string text;
    for (int i = 0; i < bits; ++i)
        if ((1u << i) & value) text += std::to_string(i + 1) + " ";
    return text;
}
std::uint32_t bits_set(const Record& args, int limit = 0) {
    std::uint32_t v = 0;
    for (std::size_t i = 1; i <= args.num_fields(); ++i) {
        const int n = atoi_of(args[i]);
        if (limit != 0 && n > limit) continue;  // ClipperTarget: `if (atoi <= 6)`
        v |= layer_bit(n);
    }
    return v;
}
std::string layer_command(std::uint32_t& member, const char* name, int bits, const std::string& verb, const Record& args, int limit = 0) {
    if (verb == "SET") {
        member = bits_set(args, limit);
        return {};
    }
    if (verb == "GET") return bits_get(member, bits);
    throw CommandError(std::string("Location ") + name + " needs command SET or GET");
}

// `<NAME> GET|SET` of an int flag: SET needs at least one field (`set_error`), GET answers "%d"
std::string flag_command(std::uint32_t& member, const std::string& verb, const Record& args, const char* set_error) {
    if (verb == "SET") {
        if (args.num_fields() == 0) throw CommandError(set_error);
        member = atoi_of(args[1]) != 0 ? 1u : 0u;
        return {};
    }
    if (verb == "GET") return printf_string("%d", static_cast<int>(member));
    throw CommandError("invalid command");
}
// a float percentage: SET stores atof / 100.0, GET answers "%f" of value * 100.0
std::string percent_command(float& member, const std::string& verb, const Record& args, const char* set_error) {
    if (verb == "SET") {
        if (args.num_fields() == 0) throw CommandError(set_error);
        member = static_cast<float>(atof_of(args[1]) / 100.0);
        return {};
    }
    if (verb == "GET") return printf_string("%f", static_cast<double>(member) * 100.0);
    throw CommandError("invalid command");
}

}  // namespace

// ---- CShadowCaster::command 0065D870 ------------------------------------------------------------------------------------------------

std::string shadow_caster_command(ShadowCasterDoc& o, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    std::string answer;
    if (object_type(location, at, verb, "SHADOW_CASTER", answer)) return answer;
    const std::string& part = location.fields[at];
    if (part == "LAYER") return layer_command(o.layer, "LAYER", 8, verb, args);
    if (part == "LIGHTS") return layer_command(o.lights, "LIGHTS", 8, verb, args);
    if (part == "ALPHA") return percent_command(o.alpha, verb, args, "ALPHA SET requires alpha value as a parameter");
    if (part == "COLOR") {
        if (verb == "SET") {
            if (args.num_fields() < 3) throw CommandError("ALPHA SET requires RGB values value as parameters");  // the engine's text
            o.rgb = {static_cast<float>(atof_of(args[1])), static_cast<float>(atof_of(args[2])), static_cast<float>(atof_of(args[3]))};
            return {};
        }
        if (verb == "GET") return printf_string("%f %f %f", static_cast<double>(o.rgb.x), static_cast<double>(o.rgb.y), static_cast<double>(o.rgb.z));
        throw CommandError("invalid command");
    }
    if (part == "AUTO_FADING") {
        if (verb == "SET") {
            if (args.num_fields() == 0) throw CommandError("AUTO_FADING SET requires 0 or 1 as a parameter");
            o.auto_fading = atoi_of(args[1]) != 0 ? 1u : 0u;
            return {};
        }
        if (verb == "GET") return printf_string("%d", static_cast<int>(o.auto_fading));
    }
    throw CommandError("invalid command");
}

// ---- CShadowReceiver::command 0065E660 ----------------------------------------------------------------------------------------------

std::string shadow_receiver_command(ShadowReceiverDoc& o, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    std::string answer;
    if (object_type(location, at, verb, "SHADOW_RECEIVER", answer)) return answer;
    const std::string& part = location.fields[at];
    if (part == "LAYER") return layer_command(o.layer, "LAYER", 8, verb, args);
    if (part == "CLIPPING") return flag_command(o.clipping, verb, args, "CLIPPING SET requires 0 or 1 as a parameter");
    if (part == "CULLING") return flag_command(o.culling, verb, args, "CULLING SET requires 0 or 1 as a parameter");
    if (part == "SHOW" || part == "SHOW_RECEIVER") return flag_command(o.show, verb, args, "SHOW_RECEIVER SET requires 0 or 1 as a parameter");
    if (part == "ALPHA") return percent_command(o.alpha, verb, args, "ALPHA SET requires alpha value as a parameter");
    if (part == "DRAW_KEY") return flag_command(o.draw_key, verb, args, "DRAW_KEY SET requires 0 or 1 as a parameter");
    if (part == "KEY_VALUE") return percent_command(o.key_alpha, verb, args, "KEY_VALUE SET requires alpha value as a parameter");
    if (part == "DATA" && verb == "GET") {
        std::string layers;  // GetLayerString 0065E1D0: "<n> " for the first eight bits (no " " placeholder)
        for (int i = 0; i < 8; ++i)
            if ((1u << i) & o.layer) layers += std::to_string(i + 1) + " ";
        return printf_string("{%s} %d %d %d %f %d %f", layers.c_str(), static_cast<int>(o.clipping), static_cast<int>(o.culling), static_cast<int>(o.show),
                             static_cast<double>(o.alpha) * 100.0, static_cast<int>(o.draw_key), static_cast<double>(o.key_alpha) * 100.0);
    }
    throw CommandError("invalid command");
}

// ---- CVProjector::command 0061CFC0 --------------------------------------------------------------------------------------------------

std::string projector_command(ProjectorDoc& o, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    std::string answer;
    if (object_type(location, at, verb, "PROJECTOR", answer)) return answer;
    const std::string& part = location.fields[at];
    if (part == "LAYER") return layer_command(o.layer, "LAYER", 8, verb, args);
    if (part == "FOVY") {
        if (verb == "SET") {
            if (args.num_fields() == 0) throw CommandError("FOVY SET requires float value as a parameter");
            o.fovy = static_cast<float>(atof_of(args[1]));
            return {};
        }
        if (verb == "GET") return printf_string("%f", static_cast<double>(o.fovy));
    } else if (part == "SHOW") {
        if (verb == "SET") {
            if (args.num_fields() == 0) throw CommandError("SHOW requires 0 or 1 as a parameter");
            o.show = atoi_of(args[1]) != 0 ? 1u : 0u;
            return {};
        }
        if (verb == "GET") return printf_string("%d", static_cast<int>(o.show));
    } else if (part == "TEX_SCALE" || part == "TEX_BIAS") {
        auto& v = part == "TEX_SCALE" ? o.tex_scale : o.tex_bias;
        if (verb == "SET") {
            if (args.num_fields() < 4) throw CommandError(part + " SET requires four float value as parameters");
            for (std::size_t i = 0; i < 4; ++i) v[i] = static_cast<float>(atof_of(args[i + 1]));
            return {};
        }
        if (verb == "GET") return printf_string("%f %f %f %f", static_cast<double>(v[0]), static_cast<double>(v[1]), static_cast<double>(v[2]), static_cast<double>(v[3]));
    }
    throw CommandError("invalid command");
}

// ---- CVProjectionTarget::command 0061C520 -------------------------------------------------------------------------------------------

std::string projection_target_command(ProjectionTargetDoc& o, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    std::string answer;
    if (object_type(location, at, verb, "PROJECTION_TARGET", answer)) return answer;
    const std::string& part = location.fields[at];
    if (part == "LAYER") return layer_command(o.layer, "LAYER", 8, verb, args);
    if (part == "CULLING") {
        if (verb == "SET") {
            if (args.num_fields() == 0) throw CommandError("CULLING SET requires 0 or 1 as a parameter");
            o.culling = atoi_of(args[1]) != 0 ? 1u : 0u;
            return {};
        }
        if (verb == "GET") return printf_string("%d", static_cast<int>(o.culling));
    } else if (part == "ALPHA") {
        return percent_command(o.alpha, verb, args, "ALPHA SET requires alpha value as a parameter");
    }
    throw CommandError("invalid command");
}

// ---- ClipperTarget::command 005423B0 ------------------------------------------------------------------------------------------------

std::string clipper_target_command(CacheLayerDoc& o, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    std::string answer;
    if (object_type(location, at, verb, "CLIPPER_TARGET", answer)) return answer;
    if (location.fields[at] != "PLANES") throw CommandError("invalid command");
    if (verb == "SET") {
        o.layer = bits_set(args, 6);
        return {};
    }
    if (verb != "GET") throw CommandError("Location PLANES needs command SET or GET");
    if (o.layer == 0) return " ";
    std::string text;  // six planes only; a member with only other bits answers the empty text
    for (int i = 0; i < 6; ++i)
        if ((1u << i) & o.layer) text += std::to_string(i + 1) + " ";
    return text;
}

// ---- EXTRUSION::command 005079C0, C3dSpline::command 0052F820, BEZIER_HANDLE::command 0053E0D0 --------------------------------------

namespace {

// S4L 00401620: the first four characters packed big endian (a name shorter than three characters leaves uninitialised bytes in the engine's buffer: never a match here)
std::uint32_t s4l(const std::string& s) {
    if (s.size() + 1 < 4) return 0;
    return (std::uint32_t(static_cast<unsigned char>(s[0])) << 24) | (std::uint32_t(static_cast<unsigned char>(s[1])) << 16) |
           (std::uint32_t(static_cast<unsigned char>(s[2])) << 8) | std::uint32_t(static_cast<unsigned char>(s[3]));
}
constexpr std::uint32_t four(char a, char b, char c, char d) {
    return (std::uint32_t(static_cast<unsigned char>(a)) << 24) | (std::uint32_t(static_cast<unsigned char>(b)) << 16) | (std::uint32_t(static_cast<unsigned char>(c)) << 8) |
           std::uint32_t(static_cast<unsigned char>(d));
}

constexpr double kRadians = 3.14159265358979323846 / 180.0;  // __basedata.lfData[2]
constexpr double kDegrees = 180.0 / 3.14159265358979323846;  // __basedata.lfData[3]

std::string bezier_data_string(const BezierHandle& h) {  // BEZIER_HANDLE::convert_data_to_string 0053DF60
    std::string s;
    if (h.left_mode == 0) s += "SMOOTH";
    else if (h.left_mode == 1) s += "LINEAR";
    s += printf_string(" %f %f ", static_cast<double>(static_cast<float>(h.left_angle * kDegrees)), static_cast<double>(h.left_weight) * 100.0);
    if (h.right_mode == 0) s += "SMOOTH";
    else {
        if (h.right_mode == 1) s += "LINEAR";
        if (h.right_mode == 2) s += "JUMP";
    }
    s += printf_string(" %f %f ", static_cast<double>(static_cast<float>(h.right_angle * kDegrees)), static_cast<double>(h.right_weight) * 100.0);
    if (h.lock_mode == 0) s += "LOCKED";
    else if (h.lock_mode == 2) s += "MIRROR";
    else if (h.lock_mode == 1) s += "SINGLE";
    s += " ";
    return s;
}

float limited_weight(float v) { return v > 10.0f ? 10.0f : v; }  // set_left_weight 0044D130 / set_right_weight 0044D160

// BEZIER_HANDLE::command: returns whether the handle changed (the caller then calls C3dSpline::set_changed, a run time flag)
std::string bezier_handle_command(BezierHandle& h, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    const std::string& part = location.fields[at];
    const bool both = h.lock_mode == 0 || h.lock_mode == 2;
    if (part == "DATA" && verb == "GET") return bezier_data_string(h);
    if (part == "LEFT_BIAS") {
        if (verb == "SET") {  // arguments[0] (the whole text) through atof; the angle is stored in radians
            const double v = atof_of(args[0]) * kRadians;
            h.left_angle = static_cast<float>(v);
            if (h.lock_mode != 0) {
                if (h.lock_mode == 2) h.right_angle = static_cast<float>(v);
            } else {
                h.right_angle = static_cast<float>(-0.0 - v);
            }
            return {};
        }
        if (verb != "GET") throw CommandError("Location LEFT_BIAS need command SET or GET");
        return printf_string("%f", static_cast<double>(static_cast<float>(h.left_angle * kDegrees)));
    }
    if (part == "LEFT_WEIGHT") {
        if (verb == "SET") {
            const double v = atof_of(args[0]);
            if (v < 0.0) throw CommandError("LEFT_WEIGHT must be higher than 0.0");
            h.left_weight = limited_weight(static_cast<float>(v / 100.0));
            if (both) h.right_weight = h.left_weight;
            return {};
        }
        if (verb != "GET") throw CommandError("Location LEFT_WEIGHT need command SET or GET");
        return printf_string("%f", static_cast<double>(h.left_weight) * 100.0);
    }
    if (part == "LEFT_MODE") {
        if (verb == "SET") {
            int mode;
            if (args[0] == "SMOOTH") mode = 0;
            else if (args[0] == "LINEAR") mode = 1;
            else throw CommandError("LEFT_MODE must be SMOOTH or LINEAR");
            h.left_mode = static_cast<std::uint32_t>(mode);  // set_left_mode 0041F750
            if (both) h.right_mode = static_cast<std::uint32_t>(mode);
            return {};
        }
        if (verb != "GET") throw CommandError("Location LEFT_MODE need command SET or GET");
        return h.left_mode == 0 ? "SMOOTH" : h.left_mode == 1 ? "LINEAR" : "";
    }
    if (part == "RIGHT_BIAS") {
        if (verb == "SET") {
            const float v = static_cast<float>(atof_of(args[0]) * kRadians);  // set_right_angle 004E5DD0 takes the float
            h.right_angle = v;
            if (h.lock_mode != 0) {
                if (h.lock_mode == 2) h.left_angle = v;
            } else {
                h.left_angle = static_cast<float>(-0.0 - static_cast<double>(v));
            }
            return {};
        }
        if (verb != "GET") throw CommandError("Location RIGHT_BAIS need command SET or GET");  // the engine's spelling
        return printf_string("%f", static_cast<double>(static_cast<float>(h.right_angle * kDegrees)));
    }
    if (part == "RIGHT_WEIGHT") {
        if (verb == "SET") {
            const double v = atof_of(args[0]);
            if (v < 0.0) throw CommandError("RIGHT_WEIGHT must be higher than 0.0");
            h.right_weight = limited_weight(static_cast<float>(v / 100.0));
            if (both) h.left_weight = h.right_weight;
            return {};
        }
        if (verb != "GET") throw CommandError("Location RIGHT_WEIGHT need command SET or GET");
        return printf_string("%f", static_cast<double>(h.right_weight) * 100.0);
    }
    if (part == "RIGHT_MODE") {
        if (verb == "SET") {
            if (args[0] == "SMOOTH") {
                h.right_mode = 0;
                if (both) h.left_mode = 0;
            } else if (args[0] == "LINEAR") {
                h.right_mode = 1;
                if (both) h.left_mode = 1;
            } else if (args[0] == "JUMP") {
                h.right_mode = 2;
                if (both) h.lock_mode = 1;  // a jump unlocks the handle (the fall through of the decompile to `lock_mode = 1`)
            } else {
                throw CommandError("RIGHT_MODE must be SMOOTH or LINEAR");
            }
            return {};
        }
        if (verb != "GET") throw CommandError("Location RIGHT_MODE need command SET or GET");
        return h.right_mode == 0 ? "SMOOTH" : h.right_mode == 1 ? "LINEAR" : h.right_mode == 2 ? "JUMP" : "";
    }
    if (part == "LOCK_MODE") {
        if (verb == "SET") {
            if (args[0] == "LOCKED") {
                h.right_weight = h.left_weight;
                h.lock_mode = 0;
                h.right_angle = static_cast<float>(-0.0 - static_cast<double>(h.left_angle));
                h.right_mode = h.left_mode;
            } else if (args[0] == "MIRROR") {
                h.right_angle = h.left_angle;
                h.right_mode = h.left_mode;
                h.lock_mode = 2;
                h.right_weight = h.left_weight;
            } else if (args[0] == "SINGLE") {
                h.lock_mode = 1;
            } else {
                throw CommandError("LOCK_MODE must be SMOOTH, LINEAR or SINGLE");
            }
            return {};
        }
        if (verb != "GET") throw CommandError("Location LOCK_MODE need command SET or GET");
        // the engine's GET switches on right_mode, not on lock_mode (0 LOCKED, 2 MIRROR, 1 SINGLE); kept as decompiled
        return h.right_mode == 0 ? "LOCKED" : h.right_mode == 2 ? "MIRROR" : h.right_mode == 1 ? "SINGLE" : "";
    }
    return {};  // an unknown location: the engine answers nothing and reports no error
}

BezierPoint3& point_at(Spline3d& s, int index, const char* what) {
    if (index < 0 || static_cast<std::size_t>(index) >= s.points.size())
        throw Unreconstructed(std::string(what) + ": point " + std::to_string(index + 1) + " does not exist; the engine dereferences the missing list element (not reproduced)");
    return s.points[static_cast<std::size_t>(index)];
}

// C3dSpline::command
std::string spline_command(Spline3d& s, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    const std::string& part = location.fields[at];
    const std::uint32_t code = s4l(part);
    if (code == four('I', 'N', 'T', 'E')) {
        if (verb == "GET") return s.interpolate ? "1" : "0";
        if (verb == "SET") {
            s.interpolate = Flag(atoi_of(args[0]) != 0);  // SetInterpolation 00507660
            return {};
        }
        throw CommandError("Location INTERPOLATE needs command SET or     GET");
    }
    if (code == four('C', 'L', 'O', 'S')) {
        if (part == "CLOSENESS") {
            if (verb == "GET") return printf_string("%f", static_cast<double>(s.closeness));
            if (verb == "SET") {
                s.closeness = static_cast<float>(atof_of(args[0]));  // SetCloseness 0052DF70
                return {};
            }
            throw CommandError("Location CLOSENESS needs command SET or GET");  // the engine then also reports the "Only locations ..." error below
        }
        if (part == "CLOSE_PATH") {
            if (verb == "GET") return s.closed ? "1" : "0";
            if (verb == "SET") {
                s.closed = Flag(atoi_of(args[0]) != 0);  // SetClosed 0052DFC0
                return {};
            }
            throw CommandError("Location CLOSE_PATH needs command SET or GET");
        }
        throw CommandError("Only locations CLOSENESS or CLOSE_PATH are correct");
    }
    if (code == four('D', 'A', 'T', 'A')) {
        if (verb != "GET") throw CommandError("Location DATA needs command GET");
        std::string text;  // convert_data_to_string 0052E200
        for (const auto& p : s.points)
            text += " { " + printf_string("%f %f %f ", static_cast<double>(p.position.x), static_cast<double>(p.position.y), static_cast<double>(p.position.z)) +
                    bezier_data_string(p.handle) + " }";
        return text;
    }
    if (code == four('D', 'E', 'P', 'T')) {
        if (verb == "GET") {
            const auto& p = point_at(s, 1, "PATH*DEPTH GET");
            return printf_string("%f", static_cast<double>(static_cast<float>(-0.0 - static_cast<double>(p.position.z))));
        }
        if (verb == "SET") {
            auto& p = point_at(s, 1, "PATH*DEPTH SET");
            p.position = {0.0f, 0.0f, static_cast<float>(-atof_of(args[1]))};  // set_point_values(1, 0, 0, -value)
            return {};
        }
        throw CommandError("Location DEPTH needs command SET or GET");
    }
    if (code == four('O', 'B', 'J', 'E')) {
        if (verb == "GET") return "3DSPLINE";
        throw CommandError("Location OBJECT needs command GET");
    }
    if (code == four('S', 'H', 'A', 'P')) {
        if (verb == "ADD") {
            const BezierHandle handle = default_handle();
            const int index = atoi_of(args[0]) - 1;
            BezierPoint3 point;
            const int count = static_cast<int>(s.points.size());
            if (index < 0 || index >= count - 1 || count == 1) {
                if (!s.points.empty()) {  // after the last point, ten units further along z
                    const auto& last = s.points.back().position;
                    point.position = {last.x, last.y, static_cast<float>(static_cast<double>(last.z) - 10.0)};
                }
            } else {
                const auto& p1 = s.points[static_cast<std::size_t>(index)].position;
                const auto& p2 = s.points[static_cast<std::size_t>(index) + 1].position;
                // the engine's midpoint: x halves, y and z divide by 2.001 and 1.999 (the decompiled constants), the sums are float
                point.position = {static_cast<float>(static_cast<double>(p2.x + p1.x) * 0.5), static_cast<float>(static_cast<double>(p2.y + p1.y) / 2.000999927520752),
                                  static_cast<float>(static_cast<double>(p2.z + p1.z) / 1.998999953269958)};
            }
            point.handle = handle;
            // C3dSpline::Add 0052EA20: after the point `index` when it exists, else at the end
            if (index >= 0 && index < count) s.points.insert(s.points.begin() + index + 1, point);
            else s.points.push_back(point);
            return {};
        }
        if (at + 1 >= location.fields.size()) throw CommandError("Location needs command ADD or the number of the point as sublocation");
        const int index = atoi_of(location.fields[at + 1]) - 1;
        if (index < 0) throw CommandError("Location needs command ADD or the number of the point as sublocation");
        if (verb == "DELETE") {
            if (index < static_cast<int>(s.points.size())) s.points.erase(s.points.begin() + index);  // C3dSpline::Delete 0052EAF0 ignores an index out of range
            return {};
        }
        if (at + 2 >= location.fields.size()) throw CommandError("No valid sublocation; Correct is VALUE or     HANDLE");
        const std::string& sub = location.fields[at + 2];
        if (sub == "VALUE") {
            if (verb == "SET") {
                auto& p = point_at(s, index, "PATH*SHAPE*n*VALUE SET");
                if (args.num_fields() < 3) throw Unreconstructed("PATH*SHAPE*n*VALUE SET with fewer than three fields (the engine reads past the arguments)");
                p.position = {static_cast<float>(atof_of(args[1])), static_cast<float>(atof_of(args[2])), static_cast<float>(atof_of(args[3]))};
                return {};
            }
            if (verb == "GET") {
                const auto& p = point_at(s, index, "PATH*SHAPE*n*VALUE GET");
                return printf_string("%f %f %f", static_cast<double>(p.position.x), static_cast<double>(p.position.y), static_cast<double>(p.position.z));
            }
            throw CommandError("Location needs command SET or GET");
        }
        if (sub != "HANDLE") throw CommandError("No valid sublocation; Correct is VALUE or     HANDLE");
        auto& p = point_at(s, index, "PATH*SHAPE*n*HANDLE");
        if (at + 3 >= location.fields.size()) throw Unreconstructed("PATH*SHAPE*n*HANDLE without a handle location (the engine reads past the location)");
        return bezier_handle_command(p.handle, location, at + 3, verb, args);
    }
    throw CommandError("invalid location");
}

}  // namespace

std::string extrusion_command(ExtrusionDoc& o, bool& editing_mode, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    const std::string& part = location.fields.at(at);
    const std::uint32_t code = s4l(part);
    const auto word_flag = [&](Flag& member, const char* name) -> std::string {
        if (verb == "GET") return member ? "1" : "0";
        if (verb != "SET") throw CommandError(std::string("Location ") + name + " needs command GET or SET");
        member = Flag(atoi_of(args[0]) != 0);
        return {};
    };
    if (code == four('P', 'A', 'T', 'H')) {
        if (at + 1 >= location.fields.size()) throw Unreconstructed("EXTRUSION*PATH without a sub location (the engine reads past the location)");
        Spline3d& spline = location.fields[at + 1] == "DEPTH" ? o.simple_spline : o.expert_spline;
        return spline_command(spline, location, at + 1, verb, args);  // values_changed follows a SET: a run time flag
    }
    if (code == four('S', 'H', 'A', 'D')) {
        if (verb == "GET") return printf_string("%f", static_cast<double>(o.shading_angle));
        if (verb != "SET") throw CommandError("Location SHADING_ANGLE needs command GET or SET");
        o.shading_angle = static_cast<float>(atof_of(args[0]));
        return {};
    }
    if (code == four('O', 'B', 'J', 'E')) {
        if (verb == "GET") return "EXTRUSION";
        throw CommandError("Location OBJECT needs command GET");
    }
    if (code == four('F', 'O', 'L', 'L')) return word_flag(o.follow_path, "FOLLOW_PATH");
    if (code == four('M', 'O', 'D', 'E')) return word_flag(o.mode, "MODE");
    if (code == four('E', 'D', 'I', 'T')) {
        if (verb == "GET") return editing_mode ? "1" : "0";
        if (verb != "SET") throw CommandError("Location EDIT_MODE needs command GET or SET");
        editing_mode = atoi_of(args[0]) != 0;
        return {};
    }
    if (code == four('B', 'S', 'I', 'Z')) {
        if (verb == "GET") return printf_string("%f", static_cast<double>(o.bevel_size));
        if (verb != "SET") throw CommandError("Location BSIZE needs command GET or SET");
        o.bevel_size = static_cast<float>(atof_of(args[0]));
        return {};
    }
    if (code == four('B', 'T', 'Y', 'P')) {
        if (verb == "GET") return o.bevel_type >= 1 && o.bevel_type <= 8 ? "TYPE" + std::to_string(o.bevel_type + 1) : std::string("TYPE1");
        if (verb != "SET") throw CommandError("Location BTYPE needs command GET or SET");
        for (std::uint32_t i = 0; i < 9; ++i)
            if (args[0] == "TYPE" + std::to_string(i + 1)) {
                o.bevel_type = i;
                return {};
            }
        throw CommandError("Command BTYPE SET needs TYPE1 to TYPE9 as argument");
    }
    if (code == four('B', 'C', 'L', 'O')) {
        if (verb == "GET") return printf_string("%f", static_cast<double>(o.bevel_closeness));
        if (verb != "SET") throw CommandError("Location BCLOSENESS needs command GET or SET");
        o.bevel_closeness = static_cast<float>(atof_of(args[0]));
        return {};
    }
    if (code == four('B', 'A', 'C', 'K')) return word_flag(o.backface, "BACKFACE");
    if (code == four('B', 'B', 'A', 'C')) return word_flag(o.bevel_back, "BBAC");
    throw CommandError("invalid location");
}

}  // namespace videlicet::scene_edit
