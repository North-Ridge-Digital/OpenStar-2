// TRANSFORMATION::command 006767B0 and the commands of its parts: POSXYZ 00617800, ROTATION 0063DBC0, SCALING 0063E760, CENTER 00540160.
#include "videlicet/scene_edit.hpp"

#include <cstdio>
#include "native_math.hpp"
#include "ops.hpp"
#include "videlicet/screen_size.hpp"

namespace videlicet::scene_edit {

using namespace doc;

namespace {

Table<TransformationDoc> build() {
    Table<TransformationDoc> t("TRANSFORMATION", 0x006767B0);
    using T = TransformationDoc;
    // POSITION (POSXYZ::command 00617800): SET needs exactly x y z; X / Y / Z take the whole argument text through atof
    add_triple<T>(t, "POSITION", 0x00617800, "the position", "Command SET need position X, Y and Z as argument", [](const T& o) { return o.position.pos; },
                  [](T& o, double x, double y, double z) {
                      o.position.pos = {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)};
                  });
    add_real<T>(t, "POSITION*X", 0x00617800, "position x", [](const T& o) { return o.position.pos.x; }, [](T& o, double v) { o.position.pos.x = static_cast<float>(v); });
    add_real<T>(t, "POSITION*Y", 0x00617800, "position y", [](const T& o) { return o.position.pos.y; }, [](T& o, double v) { o.position.pos.y = static_cast<float>(v); });
    add_real<T>(t, "POSITION*Z", 0x00617800, "position z", [](const T& o) { return o.position.pos.z; }, [](T& o, double v) { o.position.pos.z = static_cast<float>(v); });
    // ROTATION (ROTATION::command 0063DBC0)
    add_triple<T>(t, "ROTATION", 0x0063DBC0, "the rotation", "Command SET need rotation X, Y and Z as argument", [](const T& o) { return o.rotation.rot; },
                  [](T& o, double x, double y, double z) { o.rotation.rot = {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)}; });
    add_real<T>(t, "ROTATION*X", 0x0063DBC0, "rotation x", [](const T& o) { return o.rotation.rot.x; }, [](T& o, double v) { o.rotation.rot.x = static_cast<float>(v); });
    add_real<T>(t, "ROTATION*Y", 0x0063DBC0, "rotation y", [](const T& o) { return o.rotation.rot.y; }, [](T& o, double v) { o.rotation.rot.y = static_cast<float>(v); });
    add_real<T>(t, "ROTATION*Z", 0x0063DBC0, "rotation z", [](const T& o) { return o.rotation.rot.z; }, [](T& o, double v) { o.rotation.rot.z = static_cast<float>(v); });
    // SET_RELATIVE: ROTATION::set_relative_x / _y / _z (atof of the first argument as a float), native_math::rotation_set_relative
    for (int axis = 0; axis < 3; ++axis)
        t.add(std::string("ROTATION*") + "XYZ"[axis], "SET_RELATIVE", 0x0063D8C0 + 0x100 * axis, "<degrees>", "turns the rotation about the axis on top of it",
              [axis](SceneEditor::Impl&, T& o, const Record& a) {
                  native_math::rotation_set_relative(o.rotation.rot, axis, static_cast<float>(c_atof(a[0])));
                  return std::string();
              });
    // SCALING (SCALING::command 0063E760)
    add_triple<T>(t, "SCALING", 0x0063E760, "the scaling", "Command SET need scaling X, Y and Z as argument", [](const T& o) { return o.scaling.scale; },
                  [](T& o, double x, double y, double z) { o.scaling.scale = {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)}; });
    add_real<T>(t, "SCALING*X", 0x0063E760, "scaling x", [](const T& o) { return o.scaling.scale.x; }, [](T& o, double v) { o.scaling.scale.x = static_cast<float>(v); });
    add_real<T>(t, "SCALING*Y", 0x0063E760, "scaling y", [](const T& o) { return o.scaling.scale.y; }, [](T& o, double v) { o.scaling.scale.y = static_cast<float>(v); });
    add_real<T>(t, "SCALING*Z", 0x0063E760, "scaling z", [](const T& o) { return o.scaling.scale.z; }, [](T& o, double v) { o.scaling.scale.z = static_cast<float>(v); });
    add_int<T>(t, "SCALING*LOCK", 0x0063E760, "the scaling lock", [](const T& o) { return std::int64_t(o.scaling.locking); }, [](T& o, int v) { o.scaling.locking = static_cast<std::uint32_t>(v); });
    // CENTER: TRANSFORMATION::command negates the three arguments and calls TRANSFORMATION::set_center 006755F0, which also moves the position so that
    // the object stays where it is (the centre offset is rotated and scaled like the object); CENTER*X/Y/Z (CENTER::command 00540160) set the member only
    {
        t.add("CENTER", "GET", 0x006767B0, "", "answers the centre as \"%f %f %f\"", [](SceneEditor::Impl&, T& o, const Record&) {
            return f6(o.center.x) + " " + f6(o.center.y) + " " + f6(o.center.z);
        });
        auto& op = t.add("CENTER", "SET", 0x006755F0, "<x> <y> <z>",
                         "centre = -(x y z) (the centre is stored negated); position -= (new centre - old centre) rotated by the rotation and scaled by the scaling "
                         "(auto rotation FOLLOW_PATH also rotates by the tracked angles, which are runtime state and zero in a file)",
                         [](SceneEditor::Impl&, T& o, const Record& a) {
                             if (a.num_fields() != 3) throw CommandError("Command SET need position X, Y and Z as argument");
                             const Vec3 c{static_cast<float>(-c_atof(a[1])), static_cast<float>(-c_atof(a[2])), static_cast<float>(-c_atof(a[3]))};
                             native_math::set_center(o, c);
                             return std::string();
                         });
        op.emit = [](const T& o) -> std::optional<std::string> {
            return exact_float(-o.center.x) + " " + exact_float(-o.center.y) + " " + exact_float(-o.center.z);
        };
        op.composite = true;
    }
    add_real<T>(t, "CENTER*X", 0x00540160, "centre x", [](const T& o) { return o.center.x; }, [](T& o, double v) { o.center.x = static_cast<float>(v); });
    add_real<T>(t, "CENTER*Y", 0x00540160, "centre y", [](const T& o) { return o.center.y; }, [](T& o, double v) { o.center.y = static_cast<float>(v); });
    add_real<T>(t, "CENTER*Z", 0x00540160, "centre z", [](const T& o) { return o.center.z; }, [](T& o, double v) { o.center.z = static_cast<float>(v); });
    // AUTO_ROTATION / BILLBOARD_AXIS (TRANSFORMATION::command): NONE also clears the tracked rotation, which is runtime state
    // DATA GET (TRANSFORMATION::command 006767B0): what the transformation editor fills its fields from: position, minus the centre, rotation, three literal 0.0, the
    // scaling and its lock (%d), the auto rotation and billboard axis words, the screen position / size (TRANSFORMATION::get_screen_data projects the container through
    // the scene camera: not reconstructed, the engine's own INVALID answer is given, which disables the screen fields of the editor) and the object kind word
    t.add("DATA", "GET", 0x006767B0, "", "position, -center, rotation, 0.0 0.0 0.0, scaling, lock, auto rotation, billboard axis, screen data, INVALID", [](SceneEditor::Impl&, T& o, const Record&) {
        char buffer[512];
        std::snprintf(buffer, sizeof buffer, "%f %f %f %f %f %f %f %f %f 0.0 0.0 0.0 %f %f %f %d ", static_cast<double>(o.position.pos.x), static_cast<double>(o.position.pos.y),
                      static_cast<double>(o.position.pos.z), static_cast<double>(-0.0f - o.center.x), static_cast<double>(-0.0f - o.center.y),
                      static_cast<double>(-0.0f - o.center.z), static_cast<double>(o.rotation.rot.x), static_cast<double>(o.rotation.rot.y),
                      static_cast<double>(o.rotation.rot.z), static_cast<double>(o.scaling.scale.x), static_cast<double>(o.scaling.scale.y),
                      static_cast<double>(o.scaling.scale.z), static_cast<int>(o.scaling.locking));
        std::string text = buffer;
        text += o.auto_rotation == 0 ? "NONE" : o.auto_rotation == 1 ? "BILLBOARD" : o.auto_rotation == 2 ? "FOLLOW_PATH" : "";
        text += " ";
        text += o.billboard_axis == 0 ? "X" : o.billboard_axis == 1 ? "Y" : o.billboard_axis == 2 ? "XY" : "";
        text += " 0.000000 0.000000 0.000000 0.000000 INVALID";
        return text;
    });
    t.add("AUTO_ROTATION", "GET", 0x006767B0, "", "NONE, BILLBOARD or FOLLOW_PATH", [](SceneEditor::Impl&, T& o, const Record&) {
        return o.auto_rotation == 0 ? std::string("NONE") : o.auto_rotation == 1 ? std::string("BILLBOARD") : std::string("FOLLOW_PATH");
    });
    {
        auto& op = t.add("AUTO_ROTATION", "SET", 0x006767B0, "NONE|BILLBOARD|FOLLOW_PATH", "auto_rotation = 0 / 1 / 2", [](SceneEditor::Impl&, T& o, const Record& a) {
            if (a[0] == "NONE") o.auto_rotation = 0;
            else if (a[0] == "BILLBOARD") o.auto_rotation = 1;
            else if (a[0] == "FOLLOW_PATH") o.auto_rotation = 2;
            else throw CommandError("AUTO_ROTATION SET needs NONE, BILLBOARD or FOLLOW_PATH as argument");
            return std::string();
        });
        op.emit = [](const T& o) -> std::optional<std::string> {
            return o.auto_rotation == 0 ? "NONE" : o.auto_rotation == 1 ? "BILLBOARD" : o.auto_rotation == 2 ? "FOLLOW_PATH" : std::string();
        };
    }
    t.add("BILLBOARD_AXIS", "GET", 0x006767B0, "", "X, Y or XY", [](SceneEditor::Impl&, T& o, const Record&) {
        return o.billboard_axis == 0 ? std::string("X") : o.billboard_axis == 1 ? std::string("Y") : std::string("XY");
    });
    {
        auto& op = t.add("BILLBOARD_AXIS", "SET", 0x006767B0, "X|Y|XY", "billboard_axis = 0 / 1 / 2", [](SceneEditor::Impl&, T& o, const Record& a) {
            if (a[0] == "X") o.billboard_axis = 0;
            else if (a[0] == "Y") o.billboard_axis = 1;
            else if (a[0] == "XY") o.billboard_axis = 2;
            else throw CommandError("BILLBOARD_AXIS SET needs X, Y or XY as argument");
            return std::string();
        });
        op.emit = [](const T& o) -> std::optional<std::string> { return o.billboard_axis == 0 ? "X" : o.billboard_axis == 1 ? "Y" : o.billboard_axis == 2 ? "XY" : std::string(); };
    }
    return t;
}

}  // namespace

const Table<TransformationDoc>& transformation_table() {
    static const Table<TransformationDoc> table = build();
    return table;
}

// ---- the screen projection of a container (TRANSFORMATION::command 006767B0 SCREEN_POSITION / SCREEN_SIZE / FULL_2D_SCREEN_DATA, DATA GET's screen part) -----
// get_screen_data 00674790, get_screen_position 006761E0, set_screen_position 00675F90, set_screen_size 00676210. The projection itself comes from the engine's
// renderer through SceneConfig::screen_probe, at the output size (VID_output_size); the arithmetic is runtime/screen_size.hpp.
namespace {

std::optional<SceneConfig::ScreenProbe> screen_probe(SceneEditor::Impl& impl, std::uint32_t number) {
    if (!impl.config.screen_probe) return std::nullopt;
    return impl.config.screen_probe(number, impl.config.output_size_x, impl.config.output_size_y);
}

runtime::ScreenData probe_data(const SceneConfig::ScreenProbe& p, float output_y, bool force) {
    return runtime::screen_data(p.corner, p.origin, p.text, p.no_font, output_y, force);
}

std::string fixed(const char* format, double a, double b) {
    char text[96];
    std::snprintf(text, sizeof text, format, a, b);
    return text;
}

}  // namespace

// The command after container_command's verb and argument checks (the original's error texts are given there).
std::string transformation_screen_command(SceneEditor::Impl& impl, std::uint32_t number, ContainerDoc& c, const std::string& sub, const std::string& verb,
                                          const Record& args) {
    const auto probe = screen_probe(impl, number);
    if (!probe) throw Unreconstructed("TRANSFORMATION*" + sub + " " + verb + ": no screen data for the container (the renderer did not project it)");
    const float output_x = static_cast<float>(impl.config.output_size_x), output_y = static_cast<float>(impl.config.output_size_y);
    TransformationDoc& o = c.transformation;
    if (sub == "FULL_2D_SCREEN_DATA") {
        // get_screen_data(bForce true): the centre and size of the projected box's extent, "%.1f %.1f %.1f %.1f"; failing: "0.0 0.0 0"
        const auto d = probe_data(*probe, output_y, true);
        if (!d.ok) return "0.0 0.0 0";
        char text[160];
        std::snprintf(text, sizeof text, "%.1f %.1f %.1f %.1f", double(d.pos_x), double(d.pos_y), double(d.size_x), double(d.size_y));
        return text;
    }
    const auto d = probe_data(*probe, output_y, false);
    if (sub == "SCREEN_POSITION") {
        if (verb == "GET") return d.ok ? fixed("%f %f 1", d.pos_x, d.pos_y) : std::string("0.0 0.0 0");  // get_screen_position 006761E0
        // SET <x> <y>: set_screen_position 00675F90
        const auto delta = runtime::screen_position_delta(d, static_cast<float>(c_atof(args[1])), static_cast<float>(c_atof(args[2])), probe->parent_world,
                                                          probe->projection, output_x, output_y);
        if (delta) o.position.pos = {o.position.pos.x + (*delta)[0], o.position.pos.y + (*delta)[1], o.position.pos.z + (*delta)[2]};
        return {};
    }
    // SCREEN_SIZE
    if (verb == "GET") {
        // a text geometry without a font: get_screen_data returns before writing, the answer keeps the output size the command started with
        if (!d.written) return fixed("%f %f", output_x, output_y) + " 0";
        return fixed("%f %f", d.size_x, d.size_y) + (d.ok ? " 1" : " 0");
    }
    float target_x = output_x, target_y = output_y;
    if (verb == "RESET") {
        if (probe->texture_size) {
            target_x = static_cast<float>((*probe->texture_size)[0]);
            target_y = static_cast<float>((*probe->texture_size)[1]);
        }
    } else {
        target_x = static_cast<float>(c_atof(args[1]));
        target_y = static_cast<float>(c_atof(args[2]));
    }
    // set_screen_size 00676210: nothing changes when get_screen_data fails
    const auto next = runtime::screen_size_scaling({o.scaling.scale.x, o.scaling.scale.y, o.scaling.scale.z}, {d.size_x, d.size_y, d.ok}, target_x, target_y,
                                                   probe->text);
    if (next) o.scaling.scale = {(*next)[0], (*next)[1], (*next)[2]};
    return {};
}

// DATA GET's screen part (TRANSFORMATION::command 006767B0): " %f %f %f %f " of get_screen_data(bForce false)'s position and size, then INVALID (it failed or the
// container is not active), TEXT (a text geometry with a font), IMAGE (the container's texture has an image) or OK. Absent without screen data.
std::optional<std::string> transformation_screen_data(SceneEditor::Impl& impl, std::uint32_t number, const ContainerDoc& c) {
    const auto probe = screen_probe(impl, number);
    if (!probe) return std::nullopt;
    const auto d = probe_data(*probe, static_cast<float>(impl.config.output_size_y), false);
    // a text geometry without a font: the original prints its own uninitialised locals; zeros here
    char text[160];
    std::snprintf(text, sizeof text, " %f %f %f %f ", double(d.pos_x), double(d.pos_y), double(d.size_x), double(d.size_y));
    std::string out = text;
    if (!d.ok || c.active == 0) return out + "INVALID";
    if (probe->text) return out + "TEXT";
    return out + (probe->texture_size ? "IMAGE" : "OK");
}

}  // namespace videlicet::scene_edit
