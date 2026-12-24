// The scene setup menus' objects (A4b): the Targa3200 channels (CVTarga3200Channel::command 00735550), the sound channels (SoundChannel::command 0052BB20), the CGP clip
// channels (CgpClip::command 0071B390, CgpClipChannel::command 0071BF00), the AUTO_KEY_POS / S2V / CAMERA_ASPECT / VIDEO*n*MODE commands of SCENE::command 006411B0 and the
// timecode helpers they use (005CAA00 ... 005CBBF0). Calls the engine makes into the video output (`videoout`) or the sound system (VIZSound*, `playback_track`) are devices this
// reconstruction does not have: the document effect of a command is reproduced; the device answers a command's effect depends on (a Targa clip's length, a sound clip's play time
// on the channel's track) come from the SceneConfig callbacks, and without them the no-device answers apply (0 frames / no initialised track).
#include "videlicet/scene_edit.hpp"

#include "object_ops.hpp"
#include "ops.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>

namespace videlicet::scene_edit {

using namespace doc;

// ---- timecodes ---------------------------------------------------------------------------------------------------------------------

std::string timecode_string(double second, double period) {  // convert_second_to_timecode 005CAA90
    const double v4 = (second - static_cast<double>(static_cast<int>(second))) / period + 0.5;
    const int frames = static_cast<int>(v4 * 0.5);
    const int s = static_cast<int>(second) % 60;
    const int m = static_cast<int>(second / 60.0) % 60;
    const int h = static_cast<int>(second / 3600.0);
    return printf_string(static_cast<int>(v4) % 2 != 0 ? "%02d:%02d:%02d.%02d" : "%02d:%02d:%02d:%02d", h, m, s, frames);
}

double timecode_to_second(const std::string& text, double period) {  // convert_timecode_to_second 005CAB90
    char tmp[64] = {};
    std::strncpy(tmp, text.c_str(), sizeof tmp - 1);
    const double extra = tmp[8] == '.' ? period : 0.0;
    tmp[2] = 0;
    tmp[5] = 0;
    tmp[8] = 0;
    if (!std::isdigit(static_cast<unsigned char>(tmp[0]))) return 0.0;
    const double minutes = std::atof(&tmp[3]) * 60.0;
    const double hours = std::atof(&tmp[0]) * 3600.0 + minutes;
    const double seconds = std::atof(&tmp[6]) + hours;
    const double frames = std::atof(&tmp[9]);
    return (frames + frames) * period + seconds + extra;
}

namespace {

int atoi_of(const std::string& s) { return std::atoi(s.c_str()); }
double atof_of(const std::string& s) { return std::atof(s.c_str()); }
float f32(double v) { return static_cast<float>(v); }

int second_to_frame(double second, double period) { return static_cast<int>((second + 0.000001) / period * 0.5); }  // 005CAA00
double frame_to_second(int frames, double period) { return static_cast<double>(frames) * period + static_cast<double>(frames) * period; }  // 005CAA50

// the clip range setters shared by the Targa, sound and CGP channels (set_clip_in 00732DB0, set_clip_out 00732E00, set_clip_cue 00732D60 and their twins)
struct Clip {
    float& in;
    float& out;
    float& cue;
    void set_in(float value) {
        const float v = value > out ? out : value;
        in = v;
        if (v > cue) cue = v;
    }
    void set_out(float value) {
        const float v = in > value ? in : value;
        out = v;
        if (cue > v) cue = v;
    }
    void set_cue(float value) {
        const float v = in > value ? in : value;
        cue = v <= out ? v : out;
    }
};

// `<NAME> SET <float>/100` style members of the Targa channel: SET stores atof / 100 as a float, GET answers "%f" of value * 100
std::string percent_member(float& member, const char* name, const std::string& verb, const Record& args) {
    if (verb == "SET") {
        member = f32(atof_of(args[0]) / 100.0);
        return {};
    }
    if (verb == "GET") return printf_string("%f", static_cast<double>(member) * 100.0);
    throw CommandError(std::string("Location ") + name + " needs command SET or GET");
}

// the 0 / 1 flag of `CLIP_AUTORUN`
std::string autorun_member(Flag& member, const std::string& verb, const Record& args) {
    if (verb == "SET") {
        member = Flag(atoi_of(args[0]) != 0);  // the Targa channel then tells the video output to auto play: a device call, not reconstructed
        return {};
    }
    if (verb == "GET") return member ? "1" : "0";
    throw CommandError("Location CLIP_AUTORUN needs command SET or GET");
}

// replaceAllSlashes 005CAED0: backslashes become '/', after the "\\" of a network path
std::string replace_all_slashes(std::string path) {
    const std::size_t from = (path.size() > 4 && path[0] == '\\' && path[1] == '\\') ? 3 : 0;
    for (auto i = from; i < path.size(); ++i)
        if (path[i] == '\\') path[i] = '/';
    return path;
}
std::string trim_blanks(std::string s) {  // OTC_String::trim
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return {};
    const auto e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}
// CVTarga3200Channel::VerifyRelativePath 007335C0: the part after a leading "<clip_root>" (slashes replaced, trimmed), else empty
std::string verify_relative_path(const std::string& text) {
    static const std::string root = "<clip_root>";
    const std::string path = trim_blanks(text);
    if (path.rfind(root, 0) != 0) return {};
    return trim_blanks(replace_all_slashes(path.substr(root.size())));
}
// The clip's full name (CLIP_NAME SET and GET of 00735550): a <clip_root> name is the clip data directory plus the rest, joined by one '/'; any other name as given
// (slashes replaced)
std::string targa_clip_name(const std::string& relative, const std::string& directory) {
    const std::string rest = verify_relative_path(relative);
    if (rest.empty()) return replace_all_slashes(relative);
    std::string path = replace_all_slashes(directory);
    if (rest.front() == '/') {
        if (!path.empty() && path.back() == '/') path.pop_back();
    } else if (path.empty() || path.back() != '/') {
        path += '/';
    }
    return path + rest;
}

// CLIP_IN / CLIP_OUT / CLIP_CUE GET answer timecodes
std::string timecode_member(float value, double period) { return timecode_string(static_cast<double>(value), period); }

}  // namespace

// ---- CVTarga3200Channel::command 00735550 ---------------------------------------------------------------------------------------------

std::string targa_channel_data(const TargaChannelDoc& ch, std::size_t index, float cue, double period) {
    const char* target = ch.target == 0 ? "INACTIVE" : ch.target == 1 ? "TARGA3200" : ch.target == 2 ? "LIVE_VIDEO" : "invalid";
    const std::string mask = ch.alpha_mask_image ? *ch.alpha_mask_image + " " + *ch.alpha_mask_image : std::string("{} {}");
    const int has_clip = index >= 2 ? 1 : 0;  // the constructor sets has_clip for channels 3 and 4 only; it is not saved
    return printf_string("%d %s %f %f %f %f %f %f %f %f %f %d %d %d {%s} %s %s %s %s %f %s {%s}", static_cast<int>(ch.channel_id), target, ch.pos_x * 100.0, ch.pos_y * 100.0,
                         ch.size_x * 100.0, ch.size_y * 100.0, ch.crop_left * 100.0, ch.crop_right * 100.0, ch.crop_top * 100.0, ch.crop_bottom * 100.0, ch.alpha * 100.0,
                         static_cast<int>(ch.priority), has_clip, static_cast<int>(ch.clip_autorun.byte), ch.clip_name_relative.c_str(),
                         timecode_string(ch.clip_in, period).c_str(), timecode_string(ch.clip_out, period).c_str(), timecode_string(cue, period).c_str(),
                         ch.format == 0 ? "RGB" : "RGBA", ch.audio_volume * 100.0, mask.c_str(), ch.clip_name_relative.c_str());
}

std::string SceneEditor::Impl::targa_channel_command(std::size_t index, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    TargaChannelDoc& ch = state.scene.targa->channels[index];
    const double period = config.field_period;
    float& cue = targa_cue[index];
    if (at >= location.fields.size()) {
        if (verb == "TRIM") throw Unreconstructed("SCENE*TARGA3200*CHANNEL*n TRIM stops the channel on the video output and trims the clip to its length (VideoOutput::Trim, GetClipLength): a device call");
        throw CommandError("Location CHANNEL*[1-4] command TRIM");
    }
    const std::string& part = location.fields[at];
    if (part == "DATA") {
        if (verb != "GET") throw CommandError("Location DATA needs command GET");
        return targa_channel_data(ch, index, cue, period);
    }
    if (part == "ANIMATION") {
        if (verb == "UPDATE" || verb == "COPY" || verb == "MOVE") throw Unreconstructed("TARGA3200*CHANNEL*n*ANIMATION " + verb + " (CVTarga3200Channel::Create_animation) is not reconstructed");
        if (!ch.animation) return " ";
        throw Unreconstructed("TARGA3200*CHANNEL*n*ANIMATION commands of an animated channel (AN_TARGA3200_CHANNEL::command) are not reconstructed");
    }
    if (part == "TARGET") {
        if (verb == "SET") {
            if (args[0] == "INACTIVE") ch.target = 0;
            else if (args[0] == "TARGA3200") ch.target = 1;
            else if (args[0] == "LIVE_VIDEO") ch.target = 2;
            else throw CommandError("Location TARGET SET needs INACTIVE, TARGA3200 or LIVE_VIDEO as argument");
            return {};
        }
        if (verb != "GET") throw CommandError("Location TARGET needs command SET or GET");
        return ch.target == 0 ? "INACTIVE" : ch.target == 1 ? "TARGA3200" : ch.target == 2 ? "LIVE_VIDEO" : "";
    }
    if (part == "FORMAT") {
        if (verb == "SET") {
            if (args[0] == "RGB") ch.format = 0;
            else if (args[0] == "RGBA") ch.format = 1;
            else throw CommandError("Location FORMAT SET needs RGB or RGBA as argument");
            return {};
        }
        if (verb != "GET") throw CommandError("Location FORMAT needs command SET or GET");
        return ch.format == 0 ? "RGB" : ch.format == 1 ? "RGBA" : "";
    }
    if (part == "POS_X") return percent_member(ch.pos_x, "POS_X", verb, args);
    if (part == "POS_Y") return percent_member(ch.pos_y, "POS_Y", verb, args);
    if (part == "SIZE_X") return percent_member(ch.size_x, "SIZE_X", verb, args);
    if (part == "SIZE_Y") return percent_member(ch.size_y, "SIZE_Y", verb, args);
    if (part == "CROP_LEFT") return percent_member(ch.crop_left, "CROP_LEFT", verb, args);
    if (part == "CROP_RIGHT") return percent_member(ch.crop_right, "CROP_RIGHT", verb, args);
    if (part == "CROP_TOP") return percent_member(ch.crop_top, "CROP_TOP", verb, args);
    if (part == "CROP_BOTTOM") return percent_member(ch.crop_bottom, "CROP_BOTTOM", verb, args);
    if (part == "AUDIO_VOLUME") {
        if (verb == "SET") {  // 0 .. 1.33
            const double v = atof_of(args[0]) / 100.0;
            ch.audio_volume = f32(v);
            if (v > 1.33) ch.audio_volume = f32(1.33);
            if (ch.audio_volume < 0.0f) ch.audio_volume = 0.0f;
            return {};
        }
        if (verb != "GET") throw CommandError("Location AUDIO_VOLUME needs command SET or GET");
        return printf_string("%f", static_cast<double>(ch.audio_volume) * 100.0);
    }
    if (part == "ALPHA") {
        if (verb == "SET") {  // 0 .. 1
            const double v = atof_of(args[0]) / 100.0;
            ch.alpha = f32(v);
            if (v > 1.0) ch.alpha = 1.0f;
            if (ch.alpha < 0.0f) ch.alpha = 0.0f;
            return {};
        }
        if (verb != "GET") throw CommandError("Location ALPHA needs command SET or GET");
        return printf_string("%f", static_cast<double>(ch.alpha) * 100.0);
    }
    if (part == "PRIORITY") {
        if (verb == "SET") {  // 0 .. 100
            const int v = atoi_of(args[0]);
            ch.priority = static_cast<std::uint32_t>(v < 0 ? 0 : v > 100 ? 100 : v);
            return {};
        }
        if (verb != "GET") throw CommandError("Location PRIORITY needs command SET or GET");
        return std::to_string(static_cast<int>(ch.priority));
    }
    if (part == "HAS_CLIP") {
        if (verb != "GET") throw CommandError("Location HAS_CLIP needs command GET");
        return index >= 2 ? "1" : "0";
    }
    if (part == "CLIP_NAME") {
        if (verb == "SET") {
            // the name is stored as given (clip_name_relative, saved); the full name is the clip data directory's for a <clip_root> name. clip_in = 0, clip_out = the
            // video output's GetClipLength - 1 frames (0 without a length), then the output is cued: a device call
            if (args[0] == ch.clip_name_relative) return {};
            ch.clip_name_relative = args[0];
            Clip clip{ch.clip_in, ch.clip_out, cue};
            clip.set_in(0.0f);
            const int frames = config.targa_clip_frames ? config.targa_clip_frames(targa_clip_name(ch.clip_name_relative, config.targa_clip_directory)) : 0;
            clip.set_out(frames > 0 ? f32(frame_to_second(frames - 1, period)) : 0.0f);
            return {};
        }
        if (verb != "GET") throw CommandError("Location CLIP_NAME needs command SET or GET");
        return targa_clip_name(ch.clip_name_relative, config.targa_clip_directory);
    }
    if (part == "CLIP_NAME_RELATIVE") {
        if (verb != "GET") throw CommandError("Location CLIP_NAME_RELATIVE needs command GET");
        return ch.clip_name_relative;
    }
    Clip clip{ch.clip_in, ch.clip_out, cue};
    if (part == "CLIP_IN") {
        if (verb == "SET") {
            const float v = f32(timecode_to_second(args[0], period));
            if (v == ch.clip_in) return {};
            clip.set_in(v);  // then the video output is cued (a device call)
            return {};
        }
        if (verb != "GET") throw CommandError("Location CLIP_IN needs command SET or GET");
        return timecode_member(ch.clip_in, period);
    }
    if (part == "CLIP_OUT") {
        if (verb == "SET") {
            const float v = f32(timecode_to_second(args[0], period));
            if (v != ch.clip_out) clip.set_out(v);
            return {};
        }
        if (verb != "GET") throw CommandError("Location CLIP_OUT needs command SET or GET");
        return timecode_member(ch.clip_out, period);
    }
    if (part == "CLIP_CUE") {
        if (verb == "SET") {
            clip.set_cue(f32(timecode_to_second(args[0], period)));
            return {};
        }
        if (verb != "GET") throw CommandError("Location CLIP_CUE needs command SET or GET");
        return timecode_member(cue, period);
    }
    if (part == "CLIP_AUTORUN") return autorun_member(ch.clip_autorun, verb, args);
    if (part == "MASK_IMAGE") {
        if (verb == "SET") {
            if (!args[0].empty()) throw Unreconstructed("SCENE*TARGA3200*CHANNEL*n*MASK_IMAGE SET <image>: the image object of the pool and CVTarga3200Channel::rebuild_alpha_mask_image_for_targa are not reconstructed");
            ch.alpha_mask_image.reset();  // an empty argument takes the RESET path
            return {};
        }
        if (verb == "GET") return ch.alpha_mask_image ? *ch.alpha_mask_image : std::string();
        if (verb == "RESET") {
            ch.alpha_mask_image.reset();
            return {};
        }
        throw CommandError("Location MASK_IMAGE needs command SET, GET or RESET");
    }
    if (part == "CLIP_CONTROL") {
        // DEC_FRAME / INC_FRAME / CUE move the cue (set_clip_cue) and cue the video output; STOP, PLAY and PAUSE only drive the video output (device calls, not reconstructed)
        if (verb == "DEC_FRAME") {
            clip.set_cue(f32(frame_to_second(second_to_frame(static_cast<double>(cue), period) - 1, period)));
            return {};
        }
        if (verb == "INC_FRAME") {
            clip.set_cue(f32(frame_to_second(second_to_frame(static_cast<double>(cue), period) + 1, period)));
            return {};
        }
        if (verb == "CUE") {
            clip.set_cue(f32(timecode_to_second(args[0], period)));
            return {};
        }
        if (verb == "STOP" || verb == "PLAY" || verb == "PAUSE") return {};
        throw CommandError("Location CLIP_CONTROL needs command DEC_FRAME, STOP, PLAY, INC_FRAME, PAUSE or CUE");
    }
    throw CommandError("Location invalid in TARGA3200*CHANNEL*[1-4]");
}

// ---- SoundChannel::command 0052BB20 ----------------------------------------------------------------------------------------------------

std::string SceneEditor::Impl::sound_channel_command(std::size_t index, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    SoundChannelDoc& ch = state.scene.sound.channels[index];
    float& cue = sound_cue[index];
    const std::string who = "SOUND" + std::to_string(index + 1);
    const std::string bad = "Location invalid in SOUND*CHANNEL*[1-16]";
    if (at >= location.fields.size()) throw CommandError(bad);
    const std::string& part = location.fields[at];
    if (part == "DATA") {
        if (verb != "GET") throw CommandError("Location DATA needs command GET");
        // "%d %d %d {%s} %f %f %f %f %f %f %f %d %f\n": the answer keeps the engine's trailing line feed
        return printf_string("%d %d %d {%s} %f %f %f %f %f %f %f %d %f\n", static_cast<int>(ch.channel_id), static_cast<int>(ch.active.byte), static_cast<int>(ch.clip_autorun.byte),
                             ch.clip_name.c_str(), static_cast<double>(ch.clip_in), static_cast<double>(ch.clip_out), static_cast<double>(cue), ch.volume * 100.0, ch.balance * 100.0,
                             static_cast<double>(ch.d3_attenuation), static_cast<double>(ch.d3_gain), static_cast<int>(ch.doppler_active.byte), static_cast<double>(ch.doppler_effect));
    }
    if (part == "ANIMATION") {
        if (verb == "UPDATE" || verb == "COPY" || verb == "MOVE") throw Unreconstructed("AUDIO*CHANNEL*n*ANIMATION " + verb + " (SoundChannel::Create_animation) is not reconstructed");
        if (!ch.animation) return " ";
        throw Unreconstructed("AUDIO*CHANNEL*n*ANIMATION commands of an animated channel (AN_SOUND_CHANNEL::command) are not reconstructed");
    }
    const auto flag = [&](Flag& member, const char* name) -> std::string {  // ACTIVE and DOPPLER*ACTIVE: the sound system (VIZSound*, initialize_track) is a device that is not reconstructed
        if (verb == "SET") {
            member = Flag(atoi_of(args[0]) != 0);
            return {};
        }
        if (verb == "GET") return member ? "1" : "0";
        throw CommandError(std::string("Location ") + name + " needs command SET or GET");
    };
    if (part == "ACTIVE") return flag(ch.active, "ACTIVE");
    const auto limited = [&](float& member, const char* name, double low, double high) -> std::string {
        if (verb == "SET") {
            const double v = atof_of(args[0]) / 100.0;
            member = f32(v);
            if (v > high) member = f32(high);
            if (member < low) member = f32(low);
            return {};
        }
        if (verb == "GET") return printf_string("%f", static_cast<double>(member) * 100.0);
        throw CommandError(std::string("Location ") + name + " needs command SET or GET");
    };
    if (part == "AUDIO_BALANCE") return limited(ch.balance, "AUDIO_BALANCE", -1.0, 1.0);
    if (part == "AUDIO_VOLUME") return limited(ch.volume, "AUDIO_VOLUME", 0.0, 1.0);
    if (part == "CLIP_NAME") {
        if (verb == "GET") return ch.clip_name;
        if (verb != "SET") throw CommandError("Location CLIP_NAME needs command SET or GET");
        if (ch.clip_name == args[0]) return {};
        // clip_in = min(clip_out, 0), the cue at least clip_in; with an initialised track (playback_track >= 0) the file is opened and clip_out = max(clip_in, play time),
        // the cue at most clip_out
        ch.clip_name = args[0];
        ch.clip_in = ch.clip_out < 0.0f ? ch.clip_out : 0.0f;
        if (ch.clip_in > cue) cue = ch.clip_in;
        if (config.sound_clip_seconds)
            if (const auto seconds = config.sound_clip_seconds(static_cast<int>(index), ch.clip_name)) {
                float out = f32(*seconds);
                if (ch.clip_in > out) out = ch.clip_in;
                ch.clip_out = out;
                if (cue > out) cue = out;
            }
        return {};
    }
    Clip clip{ch.clip_in, ch.clip_out, cue};
    if (part == "CLIP_IN") {
        if (verb == "SET") {
            const float v = f32(atof_of(args[0]));
            if (static_cast<double>(v) == static_cast<double>(ch.clip_in) && atof_of(args[0]) == static_cast<double>(ch.clip_in)) return {};
            clip.set_in(v);
            return {};
        }
        if (verb != "GET") throw CommandError("Location CLIP_IN needs command SET or GET");
        return printf_string("%f", static_cast<double>(ch.clip_in));
    }
    if (part == "CLIP_OUT") {
        if (verb == "SET") {
            if (atof_of(args[0]) == static_cast<double>(ch.clip_out)) return {};
            clip.set_out(f32(atof_of(args[0])));
            return {};
        }
        if (verb != "GET") throw CommandError("Location CLIP_OUT needs command SET or GET");
        return printf_string("%f", static_cast<double>(ch.clip_out));
    }
    if (part == "CLIP_CUE") {
        if (verb == "SET") {
            clip.set_cue(f32(atof_of(args[0])));
            return {};
        }
        if (verb != "GET") throw CommandError("Location CLIP_CUE needs command SET or GET");
        return printf_string("%f", static_cast<double>(cue));
    }
    if (part == "CLIP_AUTORUN") {
        if (verb == "SET") {
            ch.clip_autorun = Flag(atoi_of(args[0]) != 0);
            return {};
        }
        if (verb == "GET") return ch.clip_autorun ? "1" : "0";
        throw CommandError("Location CLIP_AUTORUN needs command SET or GET");
    }
    if (part == "CLIP_CONTROL") {
        // DEC_FRAME / INC_FRAME / CUE: the cue moves by one second / to the argument, clamped to [clip_in, clip_out]; STOP, PLAY and PAUSE drive the sound track (not reconstructed)
        double v;
        if (verb == "STOP" || verb == "PLAY" || verb == "PAUSE") return {};
        if (verb == "DEC_FRAME") v = static_cast<double>(cue) - 1.0;
        else if (verb == "INC_FRAME") v = static_cast<double>(cue) + 1.0;
        else if (verb == "CUE") v = atof_of(args[0]);
        else throw CommandError("Location CLIP_CONTROL needs command DEC_FRAME, STOP, PLAY, INC_FRAME, PAUSE or CUE");
        double c = v;
        if (static_cast<double>(ch.clip_in) > c) c = ch.clip_in;
        if (c > static_cast<double>(ch.clip_out)) c = ch.clip_out;
        cue = f32(c);
        return {};
    }
    const auto plain = [&](float& member, const char* name) -> std::string {
        if (verb == "SET") {
            member = f32(atof_of(args[0]));
            return {};
        }
        if (verb == "GET") return printf_string("%f", static_cast<double>(member));
        throw CommandError(std::string("Location ") + name + " needs command SET or GET");
    };
    if (part == "3D_ATTENUATION") return plain(ch.d3_attenuation, "3D_ATTENUATION");
    if (part == "3D_GAIN") return plain(ch.d3_gain, "3D_GAIN");
    if (part == "3D_SOUND" && at + 1 < location.fields.size()) {
        const std::string& sub = location.fields[at + 1];
        bool& orphan = orphan_flags[who + "*3D_SOUND*ACTIVE"];
        if (sub == "ACTIVE") {
            if (verb == "SET") {
                const bool v = atoi_of(args[0]) != 0;
                if (ch.d3) ch.d3->active = Flag(v);
                else orphan = v;
                return {};
            }
            if (verb != "GET") throw CommandError("Location ACTIVE needs commands SET or GET");
            return (ch.d3 ? static_cast<bool>(ch.d3->active) : orphan) ? "1" : "0";
        }
        if (sub != "OBJECT") throw CommandError("Location 3D_SOUND needs sublocation OBJECT or ACTIVE");
        if (verb == "SET") {
            if (args[0] == "NONE") {
                ch.d3.reset();
                orphan = false;
                return {};
            }
            EditNode& node = resolve_tracked_container(*this, args[0]);
            const auto path = container_tree_path(*this, &node);
            if (!path) throw CommandError("invalid location as parameter");
            ch.d3 = SoundChannelDoc::D3{*path, Flag(true)};
            return {};
        }
        if (verb != "GET") throw CommandError("Location OBJECT needs commands SET or GET");
        if (ch.d3 && find_by_path(ch.d3->container)) return tracked_container_answer(*this, ch.d3->container);
        if (ch.d3) orphan = static_cast<bool>(ch.d3->active);
        ch.d3.reset();
        return {};
    }
    if (part != "DOPPLER") throw CommandError(bad);
    if (at + 1 >= location.fields.size()) throw CommandError("Location DOPPLER needs ACTIVE or EFFECT as sublocation");
    const std::string& sub = location.fields[at + 1];
    if (sub == "ACTIVE") return flag(ch.doppler_active, "DOPPLER*ACTIVE");
    if (sub != "EFFECT") throw CommandError("Location DOPPLER needs ACTIVE or EFFECT as sublocation");
    return plain(ch.doppler_effect, "DOPPLER*EFFECT");
}

// ---- CgpClip::command 0071B390 / CgpClipChannel::command 0071BF00 --------------------------------------------------------------------

std::string SceneEditor::Impl::cgp_command(const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    if (!state.scene.cgp) throw Unreconstructed("CGP_CLIP of a scene without the CgpClip block");
    if (at >= location.fields.size()) throw CommandError("Location CGP_CLIP needs CHANNEL*[1-7] as sublocation");
    if (location.fields[at] == "OBJECT_TYPE" && verb == "GET") throw Unreconstructed("SCENE*CGP_CLIP*OBJECT_TYPE GET (the ON[] name of CgpClip is not read)");
    if (location.fields[at] != "CHANNEL") throw CommandError("Location CGP_CLIP needs CHANNEL*[1-7] as sublocation");
    const int n = at + 1 < location.fields.size() ? atoi_of(location.fields[at + 1]) : 0;
    if (n < 1 || n > 7) throw CommandError("Location CHANNEL needs number 1 to 7 as sublocation");
    CgpClipChannelDoc& ch = state.scene.cgp->channels[static_cast<std::size_t>(n - 1)];
    float& cue = cgp_cue[static_cast<std::size_t>(n - 1)];
    const double period = config.field_period;
    if (at + 2 >= location.fields.size()) throw CommandError("Location invalid in CGP_CLIP*CHANNEL*[1-7]");
    const std::string& part = location.fields[at + 2];
    if (part == "DATA") {
        if (verb != "GET") throw CommandError("Location DATA needs command GET");
        return printf_string("%d %d {%s} %s %s %s\n", static_cast<int>(ch.channel_id), static_cast<int>(ch.clip_autorun.byte), ch.clip_name.c_str(), timecode_string(ch.clip_in, period).c_str(),
                             timecode_string(ch.clip_out, period).c_str(), timecode_string(cue, period).c_str());
    }
    if (part == "ANIMATION") {
        if (verb == "UPDATE" || verb == "COPY" || verb == "MOVE") throw Unreconstructed("CGP_CLIP*CHANNEL*n*ANIMATION " + verb + " is not reconstructed");
        if (!ch.animation) return " ";
        throw Unreconstructed("CGP_CLIP*CHANNEL*n*ANIMATION commands of an animated channel are not reconstructed");
    }
    Clip clip{ch.clip_in, ch.clip_out, cue};
    if (part == "CLIP_NAME") {
        if (verb == "GET") return ch.clip_name;
        if (verb != "SET") throw CommandError("Location CLIP_NAME needs command SET or GET");
        if (args[0].size() < 5) throw CommandError("Invalid clip name");
        if (args[0] == ch.clip_name) return {};
        ch.clip_name = args[0];
        const float v = ch.clip_out < 0.0f ? ch.clip_out : 0.0f;  // clip_in = min(0, clip_out), cue follows, clip_out = max(3, clip_in)
        ch.clip_in = v;
        if (v > cue) cue = v;
        const float o = v > 3.0f ? v : 3.0f;
        ch.clip_out = o;
        if (cue > o) cue = o;
        return {};
    }
    const auto trimmed = [](std::string s) {
        const auto b = s.find_first_not_of(" \t\r\n");
        if (b == std::string::npos) return std::string();
        return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
    };
    if (part == "CLIP_IN") {
        if (verb == "SET") {
            if (timecode_string(ch.clip_in, period) != trimmed(args[0])) clip.set_in(f32(timecode_to_second(args[0], period)));
            return {};
        }
        if (verb != "GET") throw CommandError("Location CLIP_IN needs command SET or GET");
        return timecode_string(ch.clip_in, period);
    }
    if (part == "CLIP_OUT") {
        if (verb == "SET") {
            if (timecode_string(ch.clip_out, period) != trimmed(args[0])) clip.set_out(f32(timecode_to_second(args[0], period)));
            return {};
        }
        if (verb != "GET") throw CommandError("Location CLIP_OUT needs command SET or GET");
        return timecode_string(ch.clip_out, period);
    }
    if (part == "CLIP_CUE") {
        if (verb == "SET") {
            clip.set_cue(f32(timecode_to_second(args[0], period)));
            return {};
        }
        if (verb != "GET") throw CommandError("Location CLIP_CUE needs command SET or GET");
        return timecode_string(cue, period);
    }
    if (part == "CLIP_AUTORUN") {
        if (verb == "SET") {
            ch.clip_autorun = Flag(atoi_of(args[0]) != 0);
            return {};
        }
        if (verb == "GET") return ch.clip_autorun ? "1" : "0";
        throw CommandError("Location CLIP_AUTORUN needs command SET or GET");
    }
    if (part == "CLIP_CONTROL") {
        if (verb == "STOP" || verb == "PLAY" || verb == "PAUSE") return {};
        double v;
        if (verb == "DEC_FRAME") v = frame_to_second(second_to_frame(static_cast<double>(cue), period) - 1, period);
        else if (verb == "INC_FRAME") v = frame_to_second(second_to_frame(static_cast<double>(cue), period) + 1, period);
        else if (verb == "CUE") v = timecode_to_second(args[0], period);
        else throw CommandError("Location CLIP_CONTROL needs command DEC_FRAME, STOP, PLAY, INC_FRAME, PAUSE or CUE");
        double c = f32(v) == f32(v) ? static_cast<double>(f32(v)) : v;  // the decompile keeps the converted value in a float local
        if (static_cast<double>(ch.clip_in) > c) c = ch.clip_in;
        if (c > static_cast<double>(ch.clip_out)) c = ch.clip_out;
        cue = f32(c);
        return {};
    }
    throw CommandError("Location invalid in CGP_CLIP*CHANNEL*[1-7]");
}

// ---- scene level commands of SCENE::command 006411B0 that reach beyond the plain table -----------------------------------------------

std::string posxyz_command(PosXyz& p, const Record& location, std::size_t at, const std::string& verb, const Record& args);  // camera_light_ops.cpp

std::string SceneEditor::Impl::s2v_command(const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    // `S2V*INDEX GET|SET <0..10>` and `S2V*<n> GET|SET <name> <x> <y> <z> <rotation>` (the position and rotation of a virtual set camera preset)
    SceneDoc& scene = state.scene;
    if (at >= location.fields.size()) throw Unreconstructed("SCENE*S2V without a sublocation (the engine reads past the location)");
    if (location.fields[at] == "INDEX") {
        if (verb == "SET") {
            const int v = atoi_of(args[0]);
            if (static_cast<unsigned>(v) > 10u) throw CommandError("S2V*INDEX out of range");  // the engine stores the value before the check; a value above 10 is not stored here
            scene.s2v_index = static_cast<std::uint32_t>(v);
            return {};
        }
        if (verb != "GET") throw CommandError("Location S2V*INDEX needs command GET or SET");
        return std::to_string(scene.s2v_index);
    }
    const int n = atoi_of(location.fields[at]);
    if (static_cast<unsigned>(n) > 10u) throw CommandError("Location S2V*number is not correct!");
    if (verb != "SET" && verb != "GET") throw CommandError("Location S2V needs sublocation DEFAULT or number of set");
    if (n >= static_cast<int>(scene.s2v.size())) throw Unreconstructed("SCENE*S2V*10 (one past the ten stored presets: the engine reads and writes the members that follow the array)");
    S2VDoc& entry = scene.s2v[static_cast<std::size_t>(n)];
    if (verb == "GET") return printf_string("%s %f %f %f %f", entry.name.c_str(), static_cast<double>(entry.x), static_cast<double>(entry.y), static_cast<double>(entry.z), static_cast<double>(entry.rot));
    if (args.num_fields() != 5) throw CommandError("Location S2V and command SET needs 5 parameter");
    entry.name = args[1];
    entry.x = f32(atof_of(args[2]));
    entry.y = f32(atof_of(args[3]));
    entry.z = f32(atof_of(args[4]));
    entry.rot = f32(atof_of(args[5]));
    return {};
}

}  // namespace videlicet::scene_edit
