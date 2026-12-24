// Scene level objects the Artist UI reads when it opens a scene: CLIPPER1..6 (Clipper::command 00541060) and TARGA3200 (Targa3200::command 00733AE0,
// CVTarga3200Channel::command 00735550, DATA GET). Everything else of these objects stays Unreconstructed (docs/ARTIST_SCENE_OPEN.md lists it).
#include "videlicet/scene_edit.hpp"

#include "model.hpp"
#include "object_ops.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>

namespace videlicet::scene_edit {

using namespace doc;

namespace {

int c_atoi(const std::string& text) { return std::atoi(text.c_str()); }
double c_atof(const std::string& text) { return std::atof(text.c_str()); }

std::string printf_text(const char* format, ...) __attribute__((format(printf, 1, 2)));
std::string printf_text(const char* format, ...) {
    char buffer[1200];
    va_list list;
    va_start(list, format);
    std::vsnprintf(buffer, sizeof buffer, format, list);
    va_end(list);
    return buffer;
}

// Clipper::command 00541060
std::string clipper_command(SceneEditor::Impl& m, ClipperDoc& clipper, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    if (at >= location.fields.size()) throw CommandError("need location");
    const std::string& part = location.fields[at];
    if (part == "OBJECT_TYPE" && verb == "GET") return "CLIPPER";  // ON[95]
    if (part == "DATA") {
        if (verb != "GET") throw CommandError("Location DATA needs command GET");
        // sprintf("%f %f %f %f %f %f %d", position x y z, rotation.x, rotation.x, rotation.x, reverse_plane): the engine reads the same rotation member three times
        // (movss [esi+84h] once, pushed three times: disassembly 005411F9), the other two rotation components never reach the answer
        return printf_text("%f %f %f %f %f %f %d", static_cast<double>(clipper.position.pos.x), static_cast<double>(clipper.position.pos.y),
                           static_cast<double>(clipper.position.pos.z), static_cast<double>(clipper.rotation.rot.x), static_cast<double>(clipper.rotation.rot.x),
                           static_cast<double>(clipper.rotation.rot.x), static_cast<int>(clipper.reverse_plane.byte));
    }
    const auto flag = [&](Flag& member, const char* name) -> std::string {
        if (verb == "SET") {
            member = Flag(c_atoi(args[1]) != 0);
            return {};
        }
        if (verb == "GET") return printf_text("%d ", static_cast<int>(member.byte));  // sprintf("%d ") keeps its trailing blank
        throw CommandError(std::string("Location ") + name + " needs command SET or GET");
    };
    if (part == "ACTIVE") return flag(clipper.active, "ACTIVE");
    if (part == "SHOW") return flag(clipper.show, "SHOW");
    if (part == "REVERSE") return flag(clipper.reverse_plane, "REVERSE");
    if (part == "TRACK") {
        if (at + 1 < location.fields.size()) {
            const std::string& sub = location.fields[at + 1];
            if (sub == "OBJECT") {
                // Clipper::command 00541060 TRACK*OBJECT: SET NONE clears the container and the flag, SET <container> tracks it (flag on); GET answers "<global location> <name>"
                // while the container exists, else the stale pointer is cleared and the answer is empty. The file keeps the container as its tree path (2204).
                if (verb == "SET") {
                    if (args[0] == "NONE") {
                        clipper.container.reset();
                        clipper.track_container_active = false;
                        return {};
                    }
                    EditNode& node = resolve_tracked_container(m, args[0]);
                    const auto path = container_tree_path(m, &node);
                    if (!path) throw CommandError("invalid location as parameter");
                    clipper.container = *path;
                    clipper.track_container_active = true;
                    return {};
                }
                if (verb != "GET") throw CommandError("Location OBJECT needs commands SET or GET");
                if (clipper.container && m.find_by_path(*clipper.container)) return tracked_container_answer(m, clipper.container);
                clipper.container.reset();
                return {};
            }
            if (sub == "ACTIVE") {
                if (verb == "SET") {
                    clipper.track_container_active = Flag(c_atoi(args[0]) != 0);
                    return {};
                }
                if (verb != "GET") throw CommandError("Location ACTIVE needs commands SET or GET");
                return clipper.track_container_active ? "1" : "0";
            }
        }
        throw CommandError("Location TRACK needs sublocation OBJECT or ACTIVE");
    }
    if (part == "POSITION" || part == "ROTATION") {
        Vec3& v = part == "POSITION" ? clipper.position.pos : clipper.rotation.rot;
        if (verb == "SET") {
            if (args.num_fields() != 3) throw CommandError(std::string("Command SET need ") + (part == "POSITION" ? "position" : "rotation") + " X, Y and Z as argument");
            v.x = static_cast<float>(c_atof(args[1]));
            v.y = static_cast<float>(c_atof(args[2]));
            v.z = static_cast<float>(c_atof(args[3]));
            return {};
        }
        if (verb != "GET") throw CommandError("Location " + part + " need command SET or GET");
        return printf_text("%f %f %f", static_cast<double>(v.x), static_cast<double>(v.y), static_cast<double>(v.z));
    }
    throw CommandError("invalid command");
}

}  // namespace

std::string SceneEditor::Impl::scene_object_command(const std::string& part, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    if (part.rfind("CLIPPER", 0) == 0) {
        const int n = c_atoi(part.substr(7));
        if (n < 1 || n > 6) throw CommandError("CLIPPER needs number 1 to 6");
        return clipper_command(*this, state.scene.clippers[static_cast<std::size_t>(n - 1)], location, at, verb, args);
    }
    throw Unreconstructed("SCENE*" + part + (at < location.fields.size() ? "*" + location.fields[at] : std::string()) + " " + verb + " is not reconstructed");
}

// `LIGHTn|CLIPPERn|CAMERAn SET SCENE*<scene>*<KIND><k>` (SCENE::command 006411B0 -> LIGHT::operator= 005D96F0, Clipper::operator= 00540D60, Rendercamera::operator= 00628330):
// the object is copied from another object of the same scene. An unknown location is the engine's "Invalid <KIND> location". What each operator= does not copy stays:
// LIGHT keeps its name, attenuations and director; the camera keeps its director; an animation of the source (the engine copies it too) is not reconstructed.
std::string SceneEditor::Impl::copy_scene_object(const char* kind, std::size_t index, const std::string& source) {
    const std::string k = kind;
    const std::string prefix = "SCENE*" + this->location + "*" + k;
    const std::string bad = "Invalid " + k + " location";
    if (source.rfind("SCENE*", 0) != 0) throw CommandError(bad);
    if (source.rfind(prefix, 0) != 0) throw Unreconstructed(k + " SET from an object of another scene or of a pool is not reconstructed");
    const std::string digits = source.substr(prefix.size());
    if (digits.empty() || digits.find_first_not_of("0123456789") != std::string::npos) throw CommandError(bad);
    const std::size_t n = static_cast<std::size_t>(c_atoi(digits));
    if (k == "LIGHT") {
        if (n < 1 || n > state.scene.lights.size()) throw CommandError(bad);
        const LightDoc from = state.scene.lights[n - 1];
        if (from.animation || from.position.animation || from.rotation.animation || from.color.animation) throw Unreconstructed("LIGHT SET from an animated light (AN_LIGHT::operator=) is not reconstructed");
        LightDoc& to = state.scene.lights[index];
        to.position.pos = from.position.pos;
        to.rotation.rot = from.rotation.rot;
        to.color = from.color;
        to.type = from.type;
        to.active = from.active;
        to.cutoff = from.cutoff;
        to.exponent = from.exponent;
        to.pos_tracking = from.pos_tracking;
        to.rot_tracking = from.rot_tracking;
        light_draw_handles[index] = light_draw_handles[n - 1];
        return {};
    }
    if (k == "CLIPPER") {
        if (n < 1 || n > state.scene.clippers.size()) throw CommandError(bad);
        const ClipperDoc from = state.scene.clippers[n - 1];
        if (from.position.animation || from.rotation.animation) throw Unreconstructed("CLIPPER SET from an animated clipper is not reconstructed");
        ClipperDoc& to = state.scene.clippers[index];
        to.active = from.active;
        to.show = from.show;
        to.reverse_plane = from.reverse_plane;
        to.container = from.container;
        to.track_container_active = from.track_container_active;
        to.position.pos = from.position.pos;
        to.rotation.rot = from.rotation.rot;
        return {};
    }
    if (n < 1 || n > state.scene.cameras.size()) throw CommandError(bad);
    const CameraDoc from = state.scene.cameras[n - 1];
    if (from.animation || from.pos.animation || from.direction.animation) throw Unreconstructed("CAMERA SET from an animated camera (AN_CAMERA::operator=) is not reconstructed");
    if (config.output_size_x == 0 || config.output_size_y == 0) throw Unreconstructed("CAMERA SET needs the output size (VID_output_size) of the configuration: the centre shift is copied as a pixel value");
    CameraDoc& to = state.scene.cameras[index];
    const auto director = to.director;
    const auto animation = to.animation;
    const auto pos_animation = to.pos.animation;
    to = from;
    to.pos.animation = pos_animation;
    to.director = director;
    to.animation = animation;
    to.cx_percent = camera_center_percent(from.cx_percent, config.output_size_x);
    to.cy_percent = camera_center_percent(from.cy_percent, config.output_size_y);
    camera_runtime[index] = camera_runtime[n - 1];
    return {};
}

// Targa3200::command 00733AE0
std::string SceneEditor::Impl::targa_command(const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    TargaDoc& targa = *state.scene.targa;
    if (at >= location.fields.size()) throw CommandError("need location");
    const std::string& part = location.fields[at];
    if (part == "OBJECT_TYPE" && verb == "GET") return "TARGA3200";  // ON[98]
    if (part == "CHANNEL") {
        const int n = at + 1 < location.fields.size() ? c_atoi(location.fields[at + 1]) : 0;
        if (n < 1 || n > 4) throw CommandError("Location CHANNEL needs number 1 to 4 as sublocation");
        return targa_channel_command(static_cast<std::size_t>(n - 1), location, at + 2, verb, args);
    }
    if (part == "NUMBER_TARGA_TARGETS") {  // Targa3200::get_num_targa_targets 00732E90: the targets set to TARGA3200 (1), the four channels and both graphics targets
        if (verb != "GET") throw CommandError("Location NUMBER_TARGA_TARGETS needs command GET");
        int count = 0;
        for (const auto& ch : targa.channels) count += ch.target == 1;
        count += targa.foreground_target == 1;
        count += targa.background_target == 1;
        return std::to_string(count);
    }
    if (part == "BACKGROUND_GRAPHICS_TARGET" || part == "FOREGROUND_GRAPHICS_TARGET") {
        std::uint32_t& member = part == "BACKGROUND_GRAPHICS_TARGET" ? targa.background_target : targa.foreground_target;
        if (verb == "SET") {
            if (args[0] == "INACTIVE") member = 0;
            else if (args[0] == "TARGA3200") member = 1;
            else throw CommandError("Location " + std::string(part == "BACKGROUND_GRAPHICS_TARGET" ? "BACKGROUND" : "FOREROUND") + "_GRAPHICS_TARGET SET needs INACTIVE or TARGA3200 as argument");
            return {};
        }
        if (verb != "GET") throw CommandError("Location " + std::string(part == "BACKGROUND_GRAPHICS_TARGET" ? "BACKGROUND" : "FOREROUND") + "_GRAPHICS_TARGET needs command SET or GET");
        if (member == 0) return "INACTIVE";
        if (member == 1) return "TARGA3200";
        return {};  // any other value answers nothing
    }
    if (part == "FOREGROUND_GRAPHICS_PRIORITY") {
        if (verb == "SET") {
            int v = c_atoi(args[0]);
            if (v < 0) v = 0;
            if (v > 100) v = 100;
            targa.foreground_priority = static_cast<std::uint32_t>(v);
            return {};
        }
        if (verb != "GET") throw CommandError("Location FOREGROUND_GRAPHICS_PRIORITY needs command SET or GET");
        return std::to_string(static_cast<int>(targa.foreground_priority));
    }
    if (part == "GLOBAL") {
        if (at + 1 < location.fields.size()) {
            const std::string& sub = location.fields[at + 1];
            if (sub == "SHOW_TARGA_CHANNELS") {  // `show`: a member the constructor sets to 1, not saved
                if (verb == "SET") {
                    targa_show = c_atoi(args[0]);
                    return {};
                }
                if (verb != "GET") throw CommandError("Location SHOW_TARGA_CHANNELS needs command SET or GET");
                return targa_show != 0 ? "1" : "0";
            }
            if (sub == "INTERNAL_KEYER") {
                if (verb == "SET") {
                    targa.internal_keyer = static_cast<std::uint32_t>(c_atoi(args[0]));
                    return {};
                }
                if (verb != "GET") throw CommandError("Location INTERNAL_KEYER needs command SET or GET");
                return targa.internal_keyer == 0 ? "0" : "1";
            }
        }
        throw CommandError("Location GLOBAL needs INTERNAL_KEYER as sublocation");
    }
    throw CommandError("Location TARGA3200 needs CHANNEL*[1-4] or GLOBAL as sublocation");
}

// Sound::command 0052AB10; the channels are SoundChannel::command 0052BB20 (scene_setup_ops.cpp).
std::string SceneEditor::Impl::audio_command(const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    SoundDoc& sound = state.scene.sound;
    if (at >= location.fields.size()) throw CommandError("need location");
    const std::string& part = location.fields[at];
    if (part == "OBJECT_TYPE" && verb == "GET") return "SOUND";  // ON[107]
    if (part == "DATA") {
        if (verb != "GET") throw CommandError("Location DATA needs command GET");
        std::string text;  // "{ <index> <active> <3D active> } " for the 16 channels
        for (std::size_t i = 0; i < sound.channels.size(); ++i) {
            const auto& ch = sound.channels[i];
            const auto orphan = orphan_flags.find("SOUND" + std::to_string(i + 1) + "*3D_SOUND*ACTIVE");  // the 3D flag of a channel without a container is run time state
            text += printf_text("{ %d %d %d } ", static_cast<int>(i), static_cast<int>(ch.active.byte),
                                ch.d3 ? static_cast<int>(ch.d3->active.byte) : (orphan != orphan_flags.end() && orphan->second ? 1 : 0));
        }
        return text;
    }
    if (part == "GLOBAL") {
        if (at + 1 >= location.fields.size() || location.fields[at + 1] != "SHOW_AUDIO_CHANNELS") throw CommandError("Location GLOBAL needs SHOW_AUDIO_CHANNELS as sublocation");
        if (verb == "SET") {
            audio_show = c_atoi(args[0]);
            return {};
        }
        if (verb != "GET") throw CommandError("Location SHOW_AUDIO_CHANNELS needs command SET or GET");
        return audio_show != 0 ? "1" : "0";
    }
    if (part != "CHANNEL") throw CommandError("Location SOUND needs CHANNEL*[1-16] or GLOBAL as sublocation");
    const int n = at + 1 < location.fields.size() ? c_atoi(location.fields[at + 1]) : 0;
    if (n < 1 || n > 16) throw CommandError("Location CHANNEL needs number 1 to 16 as sublocation");
    return sound_channel_command(static_cast<std::size_t>(n - 1), location, at + 2, verb, args);
}

}  // namespace videlicet::scene_edit
