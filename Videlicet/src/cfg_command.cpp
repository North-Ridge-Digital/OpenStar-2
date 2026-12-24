#include "videlicet/cfg_command.hpp"

#include <cstdio>
#include <cstdlib>

namespace videlicet::cfg {
namespace {

// replaceAllSlashes 005CAED0: backslashes become '/', after the "\\" of a network path
void replace_all_slashes(std::string& path) {
    std::size_t from = (path.size() > 4 && path[0] == '\\' && path[1] == '\\') ? 3 : 0;
    for (auto i = from; i < path.size(); ++i) if (path[i] == '\\') path[i] = '/';
}
std::string fmt(const char* format, double a) {
    char text[128];
    std::snprintf(text, sizeof text, format, a);
    return text;
}
std::string fmt2(const char* format, double a, double b) {
    char text[160];
    std::snprintf(text, sizeof text, format, a, b);
    return text;
}
std::string d_(long long v) { return std::to_string(v); }

struct Ctx {
    Data& d;
    const std::vector<std::string>& loc;
    unsigned my;
    const std::string& cmd;
    const std::vector<std::string>& args;
    const Environment& env;
    Reply& r;

    std::size_t nf() const { return loc.empty() ? 0 : loc.size() - 1; }  // OTC_Record::numFields
    const std::string& at(std::size_t i) const { static const std::string empty; return i < loc.size() ? loc[i] : empty; }
    const std::string& a0() const { static const std::string empty; return args.empty() ? empty : args[0]; }
    std::size_t af() const { return args.empty() ? 0 : args.size() - 1; }  // numFields(arguments)
    const std::string& arg(std::size_t i) const { static const std::string empty; return i < args.size() ? args[i] : empty; }
    bool SET() const { return cmd == "SET"; }
    bool GET() const { return cmd == "GET"; }
    int ai() const { return std::atoi(a0().c_str()); }
    double ad() const { return std::atof(a0().c_str()); }
    void ans(std::string s) { r.answer(std::move(s)); }
    void err(std::string s) { r.error(std::move(s)); }
    bool nofield(std::size_t index) const { return nf() == index; }
};

// ---- the common leaf shapes -------------------------------------------------------------------------------------------------------------------------------
// SET stores, GET answers, anything else is the error `msg` (an empty msg = silent, the decompile's `goto LABEL_1602`)
void leaf_int(Ctx& c, int& field, const char* msg) {
    if (c.SET()) {field = c.ai();return;}
    if (c.GET()) {c.ans(d_(field));return;}
    if (msg) c.err(msg);
}
void leaf_bool(Ctx& c, bool& field, const char* msg) {
    if (c.SET()) {field = c.ai() != 0;return;}
    if (c.GET()) {c.ans(d_(field));return;}
    if (msg) c.err(msg);
}
void leaf_float(Ctx& c, float& field, const char* format, const char* msg) {
    if (c.SET()) {field = static_cast<float>(c.ad());return;}
    if (c.GET()) {c.ans(fmt(format, static_cast<double>(field)));return;}
    if (msg) c.err(msg);
}
void leaf_string(Ctx& c, std::string& field, const char* msg) {
    if (c.SET()) {field = c.a0();return;}
    if (c.GET()) {c.ans(field);return;}
    if (msg) c.err(msg);
}
void leaf_path(Ctx& c, std::string& field, const char* msg) {  // SET stores, GET replaces the slashes (in the stored value, as the engine) and answers
    if (c.SET()) {field = c.a0();return;}
    if (c.GET()) {replace_all_slashes(field);c.ans(field);return;}
    if (msg) c.err(msg);
}

// ---- top level locations ----------------------------------------------------------------------------------------------------------------------------------
// each returns true when it terminated the command (the decompile reached an end label), false when the engine falls on to the next test

bool communication(Ctx& c) {
    if (c.at(c.my) != "COMMUNICATION") return false;
    if (c.nofield(c.my)) {c.err("invalid location");return true;}
    const auto& sub = c.at(c.my + 1);
    if (sub == "SERVICE") leaf_string(c, c.d.servicename, "Location SERVICE needs command SET or GET");
    else if (sub == "MULTICAST_IP") {
        if (c.SET()) c.d.multicast_ip = c.a0();
        else if (c.cmd == "RESET") c.d.multicast_ip = "224.1.1.1";  // defualtMulticastIp
        else if (c.GET()) c.ans(c.d.multicast_ip);
        else c.err("Location MULTICAST_IP needs command SET or GET");
    }
    else if (sub == "ENABLE_UDP_MULTICAST") leaf_int(c, c.d.enable_udp_multicast, "Location ENABLE_UDP_MULTICAST needs command SET or GET");
    else if (sub == "UDP_MULTICAST_PORT") leaf_int(c, c.d.udp_port, "Location ENABLE_UDP_MULTICAST needs command SET or GET");
    else c.err("Location COMMUNICATION needs sub location SERVICE MULTICAST_IP ENABLE_UDP_MULTICAST or UDP_MULTICAST_PORT");
    return true;
}

bool gui_output(Ctx& c) {
    if (c.at(c.my) != "GUI-OUTPUT") return false;
    if (c.nofield(c.my)) {c.err("invalid location");return true;}
    const auto& sub = c.at(c.my + 1);
    if (sub == "CHANNEL") {
        if (c.SET()) c.d.GUI_output_channel = c.a0() == "SCREEN" ? -9999 : c.ai();
        else if (c.GET()) c.ans(c.d.GUI_output_channel == -9999 ? "SCREEN" : d_(c.d.GUI_output_channel));
        else c.err("Location CHANNEL needs command SET or GET");
    } else if (sub == "GEOMETRY") {
        if (c.GET()) c.ans("SCREEN"); else c.err("Location GEOMETRY needs command GET");
    } else c.err("Location GUI-OUTPUT needs sublocation CHANNEL or GEOMETRY");
    return true;
}

bool multicamera(Ctx& c) {
    if (c.at(c.my) != "MULTICAMERA") return false;
    if (c.nofield(c.my)) {c.err("invalid location");return true;}
    const auto& sub = c.at(c.my + 1);
    if (sub == "STATE") {
        if (c.SET()) c.d.MCM_state = c.a0() == "ACTIVE";
        else if (c.GET()) c.ans(c.d.MCM_state == 1 ? "ACTIVE" : "INACTIVE");
        return true;
    }
    if (sub == "TYPE") {
        if (c.SET()) c.d.MCM_type = c.a0() != "PARALLEL";
        else if (c.GET()) c.ans(c.d.MCM_type != 0 ? "SOCKET" : "PARALLEL");
        return true;
    }
    if (sub == "HOST_ID") {
        if (c.SET()) c.d.MCM_host_id = c.ai() - 1;
        else if (c.GET()) c.ans(d_(c.d.MCM_host_id + 1));
        return true;
    }
    if (sub == "MULTICAST_SERVICE") {
        if (c.SET()) c.d.MCM_multicast_service = c.a0(); else if (c.GET()) c.ans(c.d.MCM_multicast_service);
        return true;
    }
    if (sub == "MULTICAST_ADDRESS") {
        if (c.SET()) c.d.MCM_multicast_address = c.a0(); else if (c.GET()) c.ans(c.d.MCM_multicast_address);
        return true;
    }
    return false;
}

bool glx(Ctx& c) {
    if (c.at(c.my) != "GLX-RENDER-WINDOW") return false;
    if (c.SET()) return true;
    if (c.GET()) {c.ans("");return true;}
    return false;
}

bool camera(Ctx& c) {
    if (c.at(c.my) != "CAMERA") return false;
    if (c.nofield(c.my)) {c.err("invalid location");return true;}
    const auto& sub = c.at(c.my + 1);
    if (sub == "VIRTUAL") {
        if (c.SET()) {c.d.VS_active = c.ai();return true;}
        if (c.GET()) {c.ans(d_(c.d.VS_active));return true;}
        c.err("location CAMERA*VIRTUAL needs SET or GET");  // the engine goes on testing the same sublocation against the others
        return false;
    }
    const auto text = [&](std::string& field) {
        if (c.SET()) field = c.a0();
        if (c.GET()) c.ans(field);
        return true;
    };
    if (sub == "COMMAND") return text(c.d.camera_io_command);
    if (sub == "STUDIO") return text(c.d.camera_studio);
    if (sub == "SETUP") return text(c.d.camera_setup);
    if (sub == "DEFAULT") {
        if (c.SET()) {
            const int n = c.ai();
            if (static_cast<unsigned>(n) <= 0x10u) c.d.default_onair_camera = n;
        }
        if (c.GET()) c.ans(d_(c.d.default_onair_camera));
        return true;
    }
    return false;
}

bool spaceball(Ctx& c) {
    if (c.at(c.my) != "SPACEBALL") return false;
    if (c.nofield(c.my)) {c.err("invalid location");return true;}
    const auto& sub = c.at(c.my + 1);
    if (sub == "MODE") {
        if (c.SET()) {
            const auto& a = c.a0();
            if (a == "NONE") c.d.m_iSpaceBallMode = 0;
            else if (a == "PLUGIN") c.d.m_iSpaceBallMode = 1;
            else if (a == "VIZ") c.d.m_iSpaceBallMode = 2;
            else if (a == "BOTH") c.d.m_iSpaceBallMode = 3;
            else c.err("invalid argument");
        } else if (c.GET()) {
            static const char* const names[] = {"NONE", "PLUGIN", "VIZ", "BOTH"};
            if (c.d.m_iSpaceBallMode >= 0 && c.d.m_iSpaceBallMode <= 3) c.ans(names[c.d.m_iSpaceBallMode]);
        } else c.err("location SPACEBALL*MODE needs SET or GET");
        return true;
    }
    if (sub == "OBJECT") {
        if (c.SET()) {
            const auto& a = c.a0();
            if (a == "NONE") c.d.m_iSpaceBallObject = 0;
            else if (a == "BUTTON") c.d.m_iSpaceBallObject = 1;
            else if (a == "SELECTED") c.d.m_iSpaceBallObject = 2;
            else c.err("invalid argument");
        } else if (c.GET()) {
            static const char* const names[] = {"NONE", "BUTTON", "SELECTED"};
            if (c.d.m_iSpaceBallObject >= 0 && c.d.m_iSpaceBallObject <= 2) c.ans(names[c.d.m_iSpaceBallObject]);
        } else c.err("location OBJECT*MODE needs SET or GET");
        return true;
    }
    if (sub == "BUTTON_MODE") {
        if (c.SET()) {
            const auto& a = c.a0();
            if (a == "NONE") c.d.spaceball_button_mode = 0;
            else if (a == "PRESSED") c.d.spaceball_button_mode = 1;
            else if (a == "TOGGLE") c.d.spaceball_button_mode = 2;
            else c.err("invalid argument");
        } else if (c.GET()) {
            static const char* const names[] = {"NONE", "PRESSED", "TOGGLE"};
            if (c.d.spaceball_button_mode >= 0 && c.d.spaceball_button_mode <= 2) c.ans(names[c.d.spaceball_button_mode]);
        } else c.err("location SPACEBALL*BUTTON_MODE needs SET or GET");
        return true;
    }
    if (sub == "BUTTON") {
        if (c.nf() == c.my + 1) {c.err("invalid location. Need sublocation 0 to 7");return true;}
        const auto n = static_cast<unsigned>(std::atoi(c.at(c.my + 2).c_str()) - 1);
        if (n > 0xC) return true;
        if (c.SET()) c.d.spaceball_button[n] = c.ai();
        else if (c.GET()) c.ans(d_(c.d.spaceball_button[n]));
        else c.err("Location SPACEBALL*BUTTON** needs command SET or GET");
        return true;
    }
    c.err("invalid location");
    return false;
}

bool video_output(Ctx& c) {
    if (c.at(c.my) != "VIDEO_OUTPUT") return false;
    if (c.nofield(c.my)) {c.err("invalid location");return true;}
    const auto& sub = c.at(c.my + 1);
    if (sub == "H_PHASE") {
        if (c.SET()) c.d.video_output_h_phase = static_cast<float>(c.ad());  // videoout->SetOutputTiming: no video output hosted
        if (c.GET()) c.ans(fmt("%f", static_cast<double>(c.d.video_output_h_phase)));
        return true;
    }
    if (sub == "V_PHASE") {
        if (c.SET()) c.d.video_output_v_phase = static_cast<float>(c.ad());
        if (c.GET()) c.ans(fmt("%f", static_cast<double>(c.d.video_output_v_phase)));
        return true;
    }
    if (sub == "GENLOCK") {
        if (c.SET()) {  // each name is tested on its own; videoout->SetGenlockSource follows (no video output hosted)
            const auto& a = c.a0();
            if (a == "FREERUN") c.d.video_output_genlock = 0;
            if (a == "BLACKBURST") c.d.video_output_genlock = 1;
            if (a == "DIGITAL_INPUT1") c.d.video_output_genlock = 2;
            if (a == "DIGITAL_INPUT2") c.d.video_output_genlock = 3;
            if (a == "TRILEVEL") c.d.video_output_genlock = 4;
            if (a == "AUTO") c.d.video_output_genlock = 5;
        }
        if (c.GET()) {
            static const char* const names[] = {"FREERUN", "BLACKBURST", "DIGITAL_INPUT1", "DIGITAL_INPUT2", "TRILEVEL", "AUTO"};
            if (c.d.video_output_genlock >= 0 && c.d.video_output_genlock <= 5) c.ans(names[c.d.video_output_genlock]);
        }
        return true;
    }
    if (sub == "QUADRO_FX_4000_SDI_ACTIVE") {
        if (c.SET()) c.d.video_output_qfx4k_sdi_active = c.ai();
        else if (c.GET()) c.ans(c.d.video_output_qfx4k_sdi_active != 0 ? "1" : "0");
        return true;
    }
    return false;
}

const char* input_name(VideoSystem s) {
    switch (s) {
        case VideoSystem::Comp480I5994: case VideoSystem::Comp576I5000: case VideoSystem::Sdi480I5994: case VideoSystem::Sdi576I5000: return "SDi";
        case VideoSystem::Sdi720P5994: case VideoSystem::Sdi720P6000: case VideoSystem::Sdi720P5000: return "HD720p";
        case VideoSystem::Sdi1080I5000: case VideoSystem::Sdi1080I5994: case VideoSystem::Sdi1080I6000: return "HD1080i";
        case VideoSystem::Sdi1080P2997: return "1080P_2997_SMPTE274";
        case VideoSystem::FullScreen: return "FULLSCREEN";
        case VideoSystem::UserDefined: return "USER_DEFINED";
        default: return "INACTIVE";
    }
}

bool video(Ctx& c) {
    if (c.at(c.my) != "VIDEO") return false;
    const std::string sub = c.at(c.my + 1);  // a copy: location[my + 1] of a location that ends at VIDEO is read out of range (empty here)
    const auto input_digit = [&] {
        const auto at = sub.find("INPUT");
        return (at != std::string::npos && at + 5 < sub.size()) ? sub[at + 5] - '0' : -48;
    };
    if (c.SET()) {
        if (sub == "OUTPUT") {c.d.set_output(c.a0(), c.env.desktop_width, c.env.desktop_height);return true;}
        if (sub == "OUTPUT_FORMAT") {c.d.VID_output_format = c.a0() != "RGB";return true;}
        if (sub.find("INPUT") != std::string::npos) {
            const int n = input_digit();
            if (n >= 1 && n <= 4) c.d.set_input(n - 1, c.a0());
            return true;
        }
        if (sub.find("ASPECT") != std::string::npos) {c.d.VID_output_aspect = static_cast<float>(c.ad());return true;}
        return false;
    }
    if (c.GET()) {
        if (sub == "OUTPUT") {c.ans(video_system_name(c.d.VID_output_system));return true;}
        if (sub == "SUPPORTED_FORMATS") {
            c.ans("480I_5994_SMPTE259_NTSC 576I_5000_SMPTE259_PAL 720P_5000_SMPTE296 720P_5994_SMPTE296 720P_6000_SMPTE296 1080I_5000_SMPTE274 1080I_5994_SMPTE274 "
                  "1080I_6000_SMPTE274 1080P_2997_SMPTE274 FULLSCREEN USER_DEFINED");
            return true;
        }
        if (sub == "OUTPUT_FORMAT") {c.ans(c.d.VID_output_format != 0 ? "RGBA" : "RGB");return true;}
        if (sub == "ASPECT") {c.ans(fmt("%f", static_cast<double>(c.d.VID_output_aspect)));return true;}
        if (sub.find("INPUT") != std::string::npos) {
            const int n = input_digit();
            if (n >= 1 && n <= 4) c.ans(input_name(c.d.VID_input_system[static_cast<std::size_t>(n - 1)]));
            return true;
        }
        if (sub == "USER_DEFINED") {
            char text[160];
            std::snprintf(text, sizeof text, "%d %d %f %d %d %d %d", c.d.VID_output_size_x, c.d.VID_output_size_y, 1.0 / static_cast<double>(c.d.VID_refresh_rate),
                          c.d.VID_output_pos_x, c.d.VID_output_pos_y, c.d.VID_output_pos_style, c.d.VID_editor_locked_to_output_size);
            c.ans(text);
            return true;
        }
    }
    return false;
}

bool gui_image_import(Ctx& c) {
    if (c.at(c.my) != "GUI-IMAGE-IMPORT") return false;
    if (c.nofield(c.my)) {c.err("invalid location");return true;}
    const auto n = static_cast<unsigned>(std::atoi(c.at(c.my + 1).c_str()) - 1);
    if (n > 8) return true;
    const auto& sub = c.at(c.my + 2);
    if (c.SET()) {
        if (sub == "RGB") {c.d.combine_rgb[n] = c.a0();return true;}
        if (sub == "ALPHA") {c.d.combine_alpha[n] = c.a0();return true;}
    }
    if (c.GET()) {
        if (sub == "RGB") {c.ans(c.d.combine_rgb[n]);return true;}
        if (sub == "ALPHA") {c.ans(c.d.combine_alpha[n]);return true;}
    }
    return false;
}

bool ftp_default_url(Ctx& c) {
    if (c.at(c.my) != "FTP_DEFAULT_URL") return false;
    if (c.nofield(c.my)) {c.err("invalid location");return true;}
    const auto n = static_cast<unsigned>(std::atoi(c.at(c.my + 1).c_str()) - 1);
    if (n > 4) return true;
    const auto& sub = c.at(c.my + 2);
    std::string* field = sub == "NAME" ? &c.d.ftp_default_name[n] : sub == "USER" ? &c.d.ftp_default_user[n] : sub == "PASS" ? &c.d.ftp_default_pass[n] : sub == "URL" ? &c.d.ftp_default_url[n] : nullptr;
    if (!field) return false;
    if (c.SET()) {*field = c.a0();return true;}
    if (c.GET()) {c.ans(*field);return true;}
    return false;
}

bool image_conv(Ctx& c) {
    if (c.at(c.my) != "IMAGE_CONV") return false;
    if (c.nofield(c.my)) {c.err("invalid location. Need sublocation 0 to 7");return true;}
    const auto n = static_cast<unsigned>(std::atoi(c.at(c.my + 1).c_str()) - 1);
    if (n > 8) return true;
    const auto& sub = c.at(c.my + 2);
    if (c.SET()) {
        if (sub == "REPLACE") c.d.image_conv_replace[n] = c.a0();
        else if (sub == "WITH") c.d.image_conv_with[n] = c.a0();
        else c.err("Location IMAGE_CONV needs sublocation REPLACE or WITH");
    } else if (c.GET()) {
        if (sub == "REPLACE") c.ans(c.d.image_conv_replace[n]);
        else if (sub == "WITH") c.ans(c.d.image_conv_with[n]);
        else c.err("Location IMAGE_CONV needs sublocation REPLACE or WITH");
    } else c.err("Location IMAGE_CONV needs command GET or SET");
    return true;
}

// ARCHIVE*<n> and IMPORT*<n>: the engine accepts n 1 .. 6 for five entries (the sixth is the memory behind the array; it is ignored here)
bool archive_or_import(Ctx& c, bool archive) {
    const char* name = archive ? "ARCHIVE" : "IMPORT";
    auto& alias = archive ? c.d.archive_alias : c.d.import_alias;
    auto& path = archive ? c.d.archive_path : c.d.import_path;
    if (c.at(c.my) != name) return false;
    if (c.nofield(c.my)) {c.err("invalid location");return true;}
    if (!archive && c.at(c.my + 1) == "PATH_DEFAULT") {
        if (!c.GET()) {
            if (c.SET()) c.d.import_default = c.a0();
            return true;
        }
        replace_all_slashes(c.d.import_default);
        c.ans(c.d.import_default);
        return true;
    }
    const auto n = static_cast<unsigned>(std::atoi(c.at(c.my + 1).c_str()) - 1);
    if (n > 5) return true;
    const auto& sub = c.at(c.my + 2);
    if (c.SET()) {
        if (sub == "ALIAS") {if (n < 5) alias[n] = c.a0();return true;}
        if (sub == "PATH") {if (n < 5) path[n] = c.a0();return true;}
    }
    if (c.GET()) {
        if (sub == "ALIAS") {c.ans(n < 5 ? alias[n] : std::string());return true;}
        if (sub == "PATH") {
            if (n < 5) {replace_all_slashes(path[n]);c.ans(path[n]);} else c.ans("");
            return true;
        }
    }
    return false;
}

bool screen_layout(Ctx& c) {
    if (c.at(c.my) != "SCREEN_LAYOUT") return false;
    if (c.nofield(c.my)) {c.err("invalid location");return true;}
    const auto n = static_cast<unsigned>(std::atoi(c.at(c.my + 1).c_str()) - 1);
    if (n > 5) return true;
    if (n > 4) return true;  // the sixth layout is the memory behind the array
    auto& l = c.d.screen_layout[n];
    if (c.SET()) {
        if (c.af() == 26) {
            const auto I = [&](std::size_t i) { return std::atoi(c.arg(i).c_str()); };
            const auto F = [&](std::size_t i) { return static_cast<float>(std::atof(c.arg(i).c_str())); };
            l.total_size_x = I(1); l.total_size_y = I(2); l.renderer_pos_x = I(3); l.renderer_pos_y = I(4); l.camera_pos_x = I(5); l.camera_pos_y = I(6);
            l.camera_size_x = I(7); l.camera_size_y = I(8); l.camera_pan = F(9); l.camera_tilt = F(10); l.name = c.arg(11);
            l.main_screen_x = I(12); l.main_screen_y = I(13); l.main_left = I(14); l.main_right = I(15); l.curr_screen_x = I(16); l.curr_screen_y = I(17);
            l.curr_left = I(18); l.curr_right = I(19); l.eyepoint_h = I(20); l.type = I(21);
            l.fovx = F(22); l.fovy = F(23); l.rot_offset = F(24); l.rot_left = F(25); l.rot_right = F(26);
            return true;
        }
        c.err("Location SCREEN_LAYOUT and command SET needs 26 parameter");
        return true;
    }
    if (c.GET()) {
        char text[512];
        std::snprintf(text, sizeof text, "%d %d %d %d %d %d %d %d %f %f %s %d %d %d %d %d %d %d %d %d %d %f %f %f %f %f", l.total_size_x, l.total_size_y, l.renderer_pos_x,
                      l.renderer_pos_y, l.camera_pos_x, l.camera_pos_y, l.camera_size_x, l.camera_size_y, static_cast<double>(l.camera_pan), static_cast<double>(l.camera_tilt),
                      l.name.c_str(), l.main_screen_x, l.main_screen_y, l.main_left, l.main_right, l.curr_screen_x, l.curr_screen_y, l.curr_left, l.curr_right, l.eyepoint_h, l.type,
                      static_cast<double>(l.fovx), static_cast<double>(l.fovy), static_cast<double>(l.rot_offset), static_cast<double>(l.rot_left), static_cast<double>(l.rot_right));
        c.ans(text);
        return true;
    }
    return false;
}

bool suggestion(Ctx& c) {
    if (c.at(c.my) != "SUGGESTION") return false;
    if (c.nofield(c.my)) {c.err("invalid location");return true;}
    const auto& sub = c.at(c.my + 1);
    std::string* text = sub == "NAME" ? &c.d.SUGG_name : sub == "COMPANY" ? &c.d.SUGG_company : sub == "EMAIL" ? &c.d.SUGG_email : nullptr;
    if (text) {
        if (c.SET()) {*text = c.a0();return true;}
        if (c.GET()) {c.ans(*text);return true;}
        return false;
    }
    if (sub == "ATTACHMENTS") {
        if (c.SET()) {
            const std::size_t fields = c.af();
            for (std::size_t i = 0; i < 14; ++i) c.d.SUGG_attachments[i] = fields <= i ? std::string("0") : c.arg(i + 1);
            return true;
        }
        if (c.GET()) {
            std::string all;
            for (const auto& a : c.d.SUGG_attachments) all += a + " ";
            c.ans(all);
            return true;
        }
    }
    return false;
}

bool import_options(Ctx& c, const char* name, int& unify, int& recalc, float& angle) {
    if (c.at(c.my) != name) return false;
    if (c.nofield(c.my)) {c.err("invalid location");return true;}
    const auto& sub = c.at(c.my + 1);
    if (sub == "UNIFY" && (c.SET() || c.GET())) {leaf_int(c, unify, nullptr);return true;}
    if (sub == "RECALC_FACE" && (c.SET() || c.GET())) {leaf_int(c, recalc, nullptr);return true;}
    if (sub == "SHADING_ANGLE" && (c.SET() || c.GET())) {leaf_float(c, angle, "%f", nullptr);return true;}
    return false;
}
bool import_options_xsi(Ctx& c) {
    if (c.at(c.my) != "3DIMPORT_OPTIONS_XSI") return false;
    if (c.nofield(c.my)) {c.err("invalid location");return true;}
    const auto& sub = c.at(c.my + 1);
    if (sub == "CLASSIC_SCALING" && (c.SET() || c.GET())) {leaf_int(c, c.d.O3D_xsi_classic_scaling, nullptr);return true;}
    if (sub == "ENABLE_ANIMATIONS" && (c.SET() || c.GET())) {leaf_int(c, c.d.O3D_xsi_enable_animations, nullptr);return true;}
    return false;
}

// from here on the engine tests nested else branches; every match is terminal
bool areas(Ctx& c) {
    const auto& at = c.at(c.my);
    const auto only = [&](const char* who) {  // `numFields == my` or "invalid location"
        if (c.nofield(c.my)) return true;
        c.err("invalid location");
        (void)who;
        return false;
    };
    if (at == "SAFE_AREA") {
        if (!only("SAFE_AREA")) return true;
        if (c.SET()) c.d.safe_area_size = static_cast<float>(c.ad());
        else if (c.GET()) c.ans(fmt("%f", static_cast<double>(c.d.safe_area_size)));
        else c.err("location SAFE_AREA needs SET or GET");
        return true;
    }
    if (at == "SAFE_AREA_X_Y") {
        if (!only("")) return true;
        if (c.SET()) {
            if (c.af() == 2) {c.d.safe_area_size_x = static_cast<float>(std::atof(c.arg(1).c_str()));c.d.safe_area_size_y = static_cast<float>(std::atof(c.arg(2).c_str()));}
            else c.err("location SAFE_AREA_X_Y command  SET needs 2 args");
        } else if (c.GET()) c.ans(fmt2("%f %f", static_cast<double>(c.d.safe_area_size_x), static_cast<double>(c.d.safe_area_size_y)));
        else c.err("location SAFE_AREA_X_Y needs SET or GET");
        return true;
    }
    if (at == "TITLE_AREA") {
        if (!only("")) return true;
        if (c.SET()) c.d.title_area_size = static_cast<float>(c.ad());
        else if (c.GET()) c.ans(fmt("%f", static_cast<double>(c.d.title_area_size)));
        else c.err("location TITLE_AREA needs SET or GET");
        return true;
    }
    if (at == "TITLE_AREA_X_Y") {
        if (!only("")) return true;
        if (c.SET()) {
            if (c.af() == 4) {
                c.d.title_area_size_x_1 = static_cast<float>(std::atof(c.arg(1).c_str()));
                c.d.title_area_size_x_2 = static_cast<float>(std::atof(c.arg(2).c_str()));
                c.d.title_area_size_y_1 = static_cast<float>(std::atof(c.arg(3).c_str()));
                c.d.title_area_size_y_2 = static_cast<float>(std::atof(c.arg(4).c_str()));
            } else c.err("location TITLE_AREA_X_Y command  SET needs 4 args");
        } else if (c.GET()) {
            char text[128];
            std::snprintf(text, sizeof text, "%.2f %.2f %.2f %.2f", static_cast<double>(c.d.title_area_size_x_1), static_cast<double>(c.d.title_area_size_x_2),
                          static_cast<double>(c.d.title_area_size_y_1), static_cast<double>(c.d.title_area_size_y_2));
            c.ans(text);
        } else c.err("location TITLE_AREA_X_Y needs SET or GET");
        return true;
    }
    if (at == "AREA_MARKER") {
        if (!only("")) return true;
        if (c.SET()) {
            if (c.af() == 2) {c.d.area_marker_horizontal = static_cast<float>(std::atof(c.arg(1).c_str()));c.d.area_marker_vertical = static_cast<float>(std::atof(c.arg(2).c_str()));}
            else c.err("location AREA_MARKER command  SET needs 2 args");
        } else if (c.GET()) c.ans(fmt2("%.2f %.2f", static_cast<double>(c.d.area_marker_horizontal), static_cast<double>(c.d.area_marker_vertical)));
        else c.err("location AREA_MARKER needs SET or GET");
        return true;
    }
    if (at == "USE_AREA_X_Y") {
        if (!only("")) return true;
        if (c.SET()) c.d.use_area_coordinates = c.ai() != 0;
        else if (c.GET()) c.ans(d_(c.d.use_area_coordinates));
        else c.err("location USE_AREA_X_Y needs SET or GET");
        return true;
    }
    return false;
}

bool fonts(Ctx& c) {
    const auto& at = c.at(c.my);
    auto two_way = [&](const char* name, int& field, const char* v0, const char* v1, const char* bad_arg, const char* bad_cmd) {
        if (at != name) return false;
        if (!c.nofield(c.my)) {c.err("invalid location");return true;}
        if (c.SET()) {
            if (c.a0() == v0) field = 0;
            else if (c.a0() == v1) field = 1;
            else c.err(bad_arg);
        } else if (c.GET()) c.ans(field != 0 ? v1 : v0);
        else c.err(bad_cmd);
        return true;
    };
    if (at == "FONT_CODE") {
        if (!c.nofield(c.my)) {c.err("invalid location");return true;}
        if (c.SET()) {
            static const char* const names[] = {"DEFAULT", "JIS", "SJIS", "EUC", "UNICODE", "UTF_8"};
            for (int i = 0; i < 6; ++i) if (c.a0() == names[i]) {c.d.font_code = c.d.current_font_code = i;return true;}
            c.err("invalid argument in FONT_CODE SET");
        } else if (c.GET()) {
            static const char* const names[] = {"DEFAULT", "JIS", "SJIS", "EUC", "UNICODE", "UTF_8"};
            if (c.d.font_code >= 0 && c.d.font_code <= 5) c.ans(names[c.d.font_code]); else c.ans("");  // the engine answers the stale answer buffer
        } else c.err("location FONT_CODE needs SET or GET");
        return true;
    }
    if (two_way("FONT_DIRECTION", c.d.default_text_alignment, "LEFT_TO_RIGHT", "RIGHT_TO_LEFT", "invalid argument in FONT_DIRECTION SET", "location FONT_DIRECTION needs SET or GET")) return true;
    if (at == "FONT_IME_EDITOR") {  // NEW = 0, OLD = 1
        if (!c.nofield(c.my)) {c.err("invalid location");return true;}
        if (c.SET()) {
            if (c.a0() == "NEW") c.d.use_old_IME = 0;
            else if (c.a0() == "OLD") c.d.use_old_IME = 1;
            else c.err("invalid argument in FONT_IME_EDITOR SET");
        } else if (c.GET()) c.ans(c.d.use_old_IME != 0 ? "OLD" : "NEW");
        else c.err("location FONT_IME_EDITOR needs SET or GET");
        return true;
    }
    if (at == "FONT_USE_THREAD") {
        if (!c.nofield(c.my)) {c.err("invalid location");return true;}
        if (c.SET()) {
            if (c.a0() == "ON") c.d.use_fonts_thread = 1;
            else if (c.a0() == "OFF") c.d.use_fonts_thread = 0;
            else c.err("invalid argument in FONT_IME_EDITOR SET");
        } else if (c.GET()) c.ans(c.d.use_fonts_thread != 0 ? "ON" : "OFF");
        else c.err("location FONT_USE_THREAD needs SET or GET");
        return true;
    }
    if (at == "FONT_2BYTE_TEXTURE_QUALITY") {
        if (c.SET()) {
            if (c.a0() == "QUALITY") c.d.font_texture_quality = 1;
            else if (c.a0() == "SPEED") c.d.font_texture_quality = 0;
            else c.err("invalid argument in FONT_2BYTE_TEXTURE_QUALITY SET");
        } else if (c.GET()) c.ans(c.d.font_texture_quality != 0 ? "QUALITY" : "SPEED");
        else c.err("location FONT_2BYTE_TEXTURE_QUALITY needs SET or GET");
        return true;
    }
    if (at == "FONT_ADVANCE_STYLE") {
        if (!c.nofield(c.my)) {c.err("invalid location");return true;}
        if (c.SET()) {
            if (c.a0() == "COMPLEX_SCRIPT") c.d.use_complex_script_incoding = 1;
            else if (c.a0() == "FONT_FILE") c.d.use_complex_script_incoding = 0;
            else c.err("invalid argument in FONT_IME_EDITOR SET");
        } else if (c.GET()) c.ans(c.d.use_complex_script_incoding != 0 ? "COMPLEX_SCRIPT" : "FONT_FILE");
        else c.err("location FONT_ADVANCE_STYLE needs SET or GET");
        return true;
    }
    if (at == "FONT_IMPORT_USE_OPTIONS") {leaf_bool(c, c.d.font_import_use_options, "location FONT_IMPORT_USE_OPTIONS needs SET or GET");return true;}
    if (at == "FONT_IMPORT_WHITE_LEVEL") {leaf_float(c, c.d.font_white_level, "%f", "location FONT_IMPORT_WHITE_LEVEL needs SET or GET");return true;}
    if (at == "FONT_IMPORT_TEXTURE_SIZE") {
        if (c.SET()) c.d.font_import_texture_size = c.a0() != "TEXTURE_SIZE_1K";
        else if (c.GET()) c.ans(c.d.font_import_texture_size != 0 ? "TEXTURE_SIZE_2K" : "TEXTURE_SIZE_1K");
        else c.err("location FONT_IMPORT_TEXTURE_SIZE needs SET or GET");
        return true;
    }
    if (at == "FONT_IMPORT_BLUR_LEVEL") {
        if (c.nofield(c.my)) {c.err("Need sublocation for FONT_IMPORT_BLUR_LEVEL");return true;}
        const auto n = static_cast<unsigned>(std::atoi(c.at(c.my + 1).c_str()));
        if (n > 3) {c.err("FONT_IMPORT_BLUR_LEVEL index must between 0 and 3");return true;}
        leaf_float(c, c.d.font_import_blur_level[n], "%f", "location FONT_IMPORT_BLUR_LEVEL needs SET or GET");
        return true;
    }
    return false;
}

bool scene_defaults(Ctx& c) {
    if (c.at(c.my) != "SCENE_DEFAULTS") return false;
    if (c.nofield(c.my)) {c.err("Need sublocation for SCENE_DEFAULTS");return true;}
    const std::size_t s = c.my + 1;
    const auto& sub = c.at(s);
    Data& d = c.d;
    const auto choice = [&](int& field, std::initializer_list<const char*> names, const char* bad_arg, const char* bad_cmd, int first = 0) {
        if (c.SET()) {
            int v = first;
            for (const char* n : names) {
                if (c.a0() == n) {field = v;return;}
                ++v;
            }
            c.err(bad_arg);
        } else if (c.GET()) {
            int v = first;
            for (const char* n : names) {
                if (field == v) {c.ans(n);return;}
                ++v;
            }
        } else c.err(bad_cmd);
    };
    if (sub == "ALPHA_CLEAR_MODE") {
        if (c.SET()) {
            const auto& a = c.a0();
            if (a == "VIRTUAL") d.default_alpha_clear_mode = 0;
            else if (a == "FULLSCREEN") d.default_alpha_clear_mode = 1;
            else if (a == "OVERLAY") d.default_alpha_clear_mode = 2;
            else if (a == "AUTO_KEY") d.default_alpha_clear_mode = 4;
            else c.err("invalid argument in ALPHA_CLEAR_MODE SET");
        } else if (c.GET()) {
            switch (d.default_alpha_clear_mode) {
                case 0: c.ans("VIRTUAL"); break;
                case 1: c.ans("FULLSCREEN"); break;
                case 2: c.ans("OVERLAY"); break;
                case 4: c.ans("AUTO_KEY"); break;
                default: break;
            }
        } else c.err("location ALPHA_CLEAR_MODE needs SET or GET");
        return true;
    }
    if (sub == "CAMERA_NEAR") {leaf_float(c, d.default_near, "%f", "location CAMERA_NEAR needs SET or GET");return true;}
    if (sub == "CAMERA_FAR") {leaf_float(c, d.default_far, "%f", "location CAMERA_FAR needs SET or GET");return true;}
    if (sub == "ANIMATION_SPEED") {leaf_bool(c, d.default_path_animation_speed, "location ANIMATION_SPEED needs SET or GET");return true;}
    if (sub == "ANIMATION_PATH") {leaf_bool(c, d.default_path_animation_path, "location ANIMATION_PATH needs SET or GET");return true;}
    if (sub == "HALF_HEIGHT_MODE") {
        choice(d.default_half_height_mode, {"OFF", "ON", "AUTO"}, "Location OUTPUT_HALF_HEIGHT SET needs OFF, ON or AUTO as argument", "location HALF_HEIGHT_MODE needs SET or GET");
        return true;
    }
    if (sub == "FLICKER_FILTER") {
        if (c.SET()) {
            d.default_flicker_filter = c.ai();
            if (d.default_flicker_filter < 0) d.default_flicker_filter = 0;
            if (d.default_flicker_filter > 3) d.default_flicker_filter = 3;
        } else if (c.GET()) c.ans(d_(d.default_flicker_filter));
        else c.err("location FLICKER_FILTER needs SET or GET");
        return true;
    }
    if (sub == "TEXT_BBOX_STYLE") {
        choice(d.default_text_object_bbox, {"OLD_STYLE", "NEW_STYLE", "FORCE_NEW"}, "Location TEXT_BBOX_STYLE SET needs OLD_STYLE, NEW_STYLE or FORCE_NEW as argument",
               "location TEXT_BBOX_STYLE needs SET or GET");
        return true;
    }
    if (sub == "TEXT_ORIENTATION") {
        choice(d.default_text_orientation, {"LEFT", "RIGHT", "CENTER"}, "Location TEXT_ORIENTATION SET needs LEFT, RIGHT or CENTER as argument",
               "location TEXT_ORIENTATION needs SET or GET", 1);
        return true;
    }
    if (sub == "TEXT_DIRECTION") {
        choice(d.default_text_direction, {"LEFT_TO_RIGHT", "RIGHT_TO_LEFT", "TOP_TO_BOTTOM"}, "Location TEXT_ORIENTATION SET needs LEFT_TO_RIGHT, RIGHT_TO_LEFT or TOP_TO_BOTTOM as argument",
               "location TEXT_DIRECTION needs SET or GET");
        return true;
    }
    if (sub == "ANIMATION_STYLE") {
        choice(d.default_animation_style, {"OLD", "NEW", "FORCE_NEW"}, "Location ANIMATION_STYLE SET needs OLD, NEW or FORCE_NEW as argument", "location ANIMATION_STYLE needs SET or GET");
        return true;
    }
    if (sub == "CAMERA_ASPECT") {  // handelCamera_aspectOption 0055CBF0
        if (c.SET()) {
            static const char* const names[] = {"ASPECT_CONFIG", "ASPECT_4X3", "ASPECT_16X9_HORIZONTAL", "ASPECT_16X9_VERTICAL", "ASPECT_USER"};
            for (int i = 0; i < 5; ++i) if (c.a0() == names[i]) {d.default_camera_aspect = i;return true;}
            c.err("location CAMERA_ASPECT SET needs ASPECT_CONFIG, ASPECT_4X3, ASPECT_16X9_HORIZONTAL ASPECT_USER or ASPECT_16X9_VERTICAL as arguments");
        } else if (c.GET()) {
            static const char* const names[] = {"ASPECT_CONFIG", "ASPECT_4X3", "ASPECT_16X9_HORIZONTAL", "ASPECT_16X9_VERTICAL", "ASPECT_USER"};
            if (d.default_camera_aspect >= 0 && d.default_camera_aspect <= 4) c.ans(names[d.default_camera_aspect]);
        } else c.err("location CAMERA_ASPECT needs SET or GET");
        return true;
    }
    if (sub == "USER_ASPECT") {leaf_float(c, d.default_user_aspect, "%f", "location USER_ASPECT needs SET or GET");return true;}
    if (sub == "RINGING_FILTER") {
        if (c.SET()) d.default_ringing_filter = c.ai();
        else if (c.GET()) c.ans(d.default_ringing_filter != 0 ? "1" : "0");
        else c.err("location RINGING_FILTER needs SET or GET");
        return true;
    }
    if (sub == "TARGA3200_INTERNAL_KEYER") {
        if (c.SET()) d.default_targa3200_internal_keyer = c.ai();
        else if (c.GET()) c.ans(d.default_targa3200_internal_keyer != 0 ? "1" : "0");
        else c.err("location TARGA3200_INTERNAL_KEYER needs SET or GET");
        return true;
    }
    if (sub == "TARGA3200_CHANNEL_PRIORITY") {
        if (c.nofield(s)) {c.err("Location TARGA3200_CHANNEL_PRIORITY needs sublocation 1-4");return true;}
        const auto n = static_cast<unsigned>(std::atoi(c.at(s + 1).c_str()) - 1);
        if (n > 3) {c.err("Location TARGA3200_CHANNEL_PRIORITY needs sublocation 1-4");return true;}
        if (c.SET()) d.default_targa3200_channel_priority[n] = static_cast<float>(c.ad());
        else if (c.GET()) c.ans(fmt("%f", static_cast<double>(d.default_targa3200_channel_priority[n])));
        else c.err("location TARGA3200_CHANNEL_PRIORITY needs SET or GET");
        return true;
    }
    if (sub == "TARGA3200_CHANNEL_TARGET") {
        if (c.nofield(s)) {c.err("Location TARGA3200_CHANNEL_TARGET needs sublocation 1-4");return true;}
        const auto n = static_cast<unsigned>(std::atoi(c.at(s + 1).c_str()) - 1);
        if (n > 3) {c.err("Location TARGA3200_CHANNEL_TARGET needs sublocation 1-4");return true;}
        auto& t = d.default_targa3200_channel_target;
        if (c.SET()) {
            if (c.a0() == "INACTIVE") t[n] = 0;
            else if (c.a0() == "TARGA3200") t[n] = 1;
            else if (c.a0() == "LIVE_VIDEO") t[n] = 2;
            else {c.err("Location TARGA3200_CHANNEL_TARGET SET needs INACTIVE, TARGA3200 or LIVE_VIDEO as argument");return true;}
            // all four channels on the same board / all live: the engine switches the next channel off (channel 1 after channel 4)
            int ones = 0, twos = 0;
            for (std::size_t i = 0; i < 4; ++i) {
                if (t[i] == 0) return true;
                if (t[i] == 1) ++ones; else if (t[i] == 2) ++twos;
            }
            if (ones == 4 || twos == 4) {
                if (n == 3) t[0] = 0; else t[n + 1] = 0;
            }
            return true;
        }
        if (c.GET()) {
            if (t[n] == 0) c.ans("INACTIVE");
            else if (t[n] == 1) c.ans("TARGA3200");
            else if (t[n] == 2) c.ans("LIVE_VIDEO");
        } else c.err("location TARGA3200_CHANNEL_TARGET needs SET or GET");
        return true;
    }
    c.err("invalid location");
    return true;
}

bool render_option(Ctx& c, std::size_t& v440) {
    if (c.at(c.my) != "RENDER_OPTION") {v440 = c.my;return false;}
    if (c.nofield(c.my)) {c.err("Location RENDER_OPTION needs sublocation AA, MASK or ALPHA");return true;}
    v440 = c.my + 1;  // the engine leaves v440 here for the tests that follow (a RENDER_OPTION line that matches nothing is tested again one level deeper)
    const auto& sub = c.at(v440);
    Data& d = c.d;
    const bool ends_here = c.nofield(v440);
    if (sub == "AA") {
        if (ends_here) {
            if (c.SET()) {
                if (c.a0() == "SOFTWARE") d.ro_aa = 1;
                else if (c.a0() == "HARDWARE") d.ro_aa = 0;
                else if (c.a0() == "OFF") d.ro_aa = 2;
                else c.err("invalid argument in RENDER_OPTION*AA SET");
            } else if (c.GET()) c.ans(d.ro_aa == 0 ? "HARDWARE" : d.ro_aa == 1 ? "SOFTWARE" : d.ro_aa == 2 ? "OFF" : "");
            else c.err("location RENDER_OPTION*AA needs SET or GET");
            return true;
        }
        const auto& what = c.at(v440 + 1);
        if (what == "HARDWARE") {
            if (c.cmd == "SET_SAMPLES") d.ro_aa_hardware_samples = c.ai();
            else if (c.cmd == "GET_SAMPLES") c.ans(d_(d.ro_aa_hardware_samples));
            else c.err("location RENDER_OPTION*AA*HARDWARE needs SET_SAMPLES or GET_SAMPLES");
        } else if (what == "SOFTWARE") {
            if (c.cmd == "SET_SAMPLES") d.ro_aa_software_samples = c.ai();
            else if (c.cmd == "GET_SAMPLES") c.ans(d_(d.ro_aa_software_samples));
            else if (c.cmd == "SET_EDIT") d.ro_aa_software_edit = c.ai() != 0;
            else if (c.cmd == "GET_EDIT") c.ans(d.ro_aa_software_edit ? "1" : "0");
            else if (c.cmd == "SET_ON_AIR") d.ro_aa_software_on_air = c.ai() != 0;
            else if (c.cmd == "GET_ON_AIR") c.ans(d.ro_aa_software_on_air ? "1" : "0");
            else c.err("location RENDER_OPTION*AA*SOFTWARE needs SET_SAMPLES, GET_SAMPLES, SET_EDIT, GET_EDIT, SET_ON_AIR or GET_ON_AIR");
        } else c.err("Location RENDER_OPTION*AA needs sublocation HARDWARE or SOFTWARE");
        return true;
    }
    const auto boolish = [&](bool& f, const char* msg) {  // GET before SET, the error otherwise
        if (c.GET()) c.ans(f ? "1" : "0");
        else if (c.SET()) f = c.ai() != 0;
        else c.err(msg);
        return true;
    };
    const auto intish = [&](int& f, const char* msg) {leaf_int(c, f, msg);return true;};
    if (sub == "MASK") return boolish(d.ro_mask, "location RENDER_OPTION*MASK needs SET or GET");
    if (sub == "ALPHA") return boolish(d.ro_alpha, "location RENDER_OPTION*ALPHA needs SET or GET");
    if (sub == "RAMPLER_ACTIVE") return boolish(d.ro_rampler_active, "location RENDER_OPTION*RAMPLER_ACTIVE needs SET or GET");
    if (sub == "RAMPLER_MEMORY") {leaf_float(c, d.ro_rampler_memory, "%f", "location RENDER_OPTION*RAMPLER_MEMORY needs SET or GET");return true;}
    if (sub == "ONAIR_RES") {
        if (c.SET()) d.ro_onair_res = c.a0() != "1280x1024";
        else if (c.GET()) c.ans(d.ro_onair_res != 0 ? "800x600" : "1280x1024");
        else c.err("location RENDER_OPTION*ONAIR_RES needs SET or GET");
        return true;
    }
    if (sub == "ONAIR_DEMO_MODE") return intish(d.ro_onair_demo_mode, "location RENDER_OPTION*ONAIR_DEMO_MODE needs SET or GET");
    if (sub == "ONAIR_FULL_SCREEN_MODE") return intish(d.ro_onair_full_screen_mode, "location RENDER_OPTION*ONAIR_FULL_SCREEN_MODE needs SET or GET");
    if (sub == "ONAIR_NO_VIDEOOUT") return intish(d.ro_onair_no_videoout, "location RENDER_OPTION*ONAIR_NO_VIDEOOUT needs SET or GET");
    if (sub == "LINE_AA") return intish(d.ro_line_aa, "location RENDEROPTION*LINE_AA needs SET or GET");
    if (sub == "ECS") return intish(d.ro_ecs, "location RENDEROPTION*ECS needs SET or GET");
    if (sub == "FORCE_SLEEP") return intish(d.ro_force_sleep, "location RENDEROPTION*FORCE_SLEEP needs SET or GET");
    if (sub == "DISPLAYLIST") return intish(d.ro_use_displaylist, "location RENDEROPTION*DISPLAYLIST needs SET or GET");
    if (sub == "SHADERS") return intish(d.ro_use_shaders, "location RENDEROPTION*SHADERS needs SET or GET");
    if (sub == "CHROMAKEY") {
        if (!c.SET()) {
            if (c.GET()) {
                if (d.ro_use_chromakey == 0) c.ans("OFF");
                else if (d.ro_use_chromakey == 1) c.ans("VIDEO1");
                else if (d.ro_use_chromakey == 2) c.ans("VIDEO2");
            } else c.err("location RENDEROPTION*CHROMAKEY needs SET or GET");
            return true;
        }
        if (c.a0() == "OFF") d.ro_use_chromakey = 0;
        else if (c.a0() == "VIDEO1") d.ro_use_chromakey = 1;
        else if (c.a0() == "VIDEO2") d.ro_use_chromakey = 2;
        else {c.err("location RENDEROPTION*CHROMAKEY SET needs NONE VIDEO1 or VIDEO2");return true;}
        return true;  // Global::set_foreground_image_video(use_chromakey): the renderer's foreground video is not hosted
    }
    if (sub == "CHROMAKEY_PARMS") {
        if (c.SET()) {
            if (c.af() == 7) for (std::size_t i = 0; i < 7; ++i) d.chromakey_params[i] = static_cast<float>(std::atof(c.arg(i + 1).c_str()));
            else c.err("location RENDEROPTION*CHROMAKEY_PARMS SET needs 7 args ");
        } else if (c.GET()) {
            std::string text;
            for (std::size_t i = 0; i < 7; ++i) text += fmt("%.2f ", static_cast<double>(d.chromakey_params[i]));
            c.ans(text);
        } else c.err("location RENDEROPTION*CHROMAKEY_PARMS needs SET or GET");
        return true;
    }
    if (sub == "KEEP_EDITING_ASPECT") {
        if (c.SET()) {
            if (c.a0() == "OFF") d.ro_keep_editing_aspect = 0;
            else if (c.a0() == "EDITOR") d.ro_keep_editing_aspect = 1;
            else if (c.a0() == "NO_VIDEO") d.ro_keep_editing_aspect = 2;
            else d.ro_keep_editing_aspect = c.ai();
        } else if (c.GET()) {
            if (d.ro_keep_editing_aspect == 0) c.ans("OFF");
            else if (d.ro_keep_editing_aspect == 1) c.ans("EDITOR");
            else if (d.ro_keep_editing_aspect == 2) c.ans("NO_VIDEO");
        } else c.err("location RENDEROPTION*KEEP_EDITING_ASPECT needs SET or GET");
        return true;
    }
    if (sub == "RENDER_WINDOW_STATE") {
        if (c.SET()) d.ro_renderwindow_state = c.a0() != "SCREEN";
        else if (c.GET()) c.ans(d.ro_renderwindow_state != 0 ? "PBUFFER" : "SCREEN");
        else c.err("location RENDEROPTION*RENDER_WINDOW_STATE needs SET or GET");
        return true;
    }
    if (sub == "RENDER_WINDOW_FSAA") {
        static const char* const names[] = {"NONE", "SAMPLES_4", "SAMPLES_8", "SAMPLES_16"};
        if (c.SET()) {
            d.ro_renderwindow_fsaa = 0;
            for (int i = 1; i < 4; ++i) if (c.a0() == names[i]) d.ro_renderwindow_fsaa = i;
        } else if (c.GET()) c.ans(d.ro_renderwindow_fsaa >= 0 && d.ro_renderwindow_fsaa <= 3 ? names[d.ro_renderwindow_fsaa] : "NONE");
        else c.err("location RENDEROPTION*RENDER_WINDOW_FSAA needs SET or GET");
        return true;
    }
    if (sub == "PRESHAPED_KEY") {
        if (c.SET()) d.ro_preshaped_key = c.ai();
        else if (c.GET()) c.ans(d.ro_preshaped_key != 0 ? "1" : "0");
        else c.err("location RENDEROPTION*PRESHAPED_KEY needs SET or GET");
        return true;
    }
    if (sub == "AUTO_KEY_MODE") {  // KEY::get_int_render_mode 005AF350 / answer_render_mode 005AF3D0
        if (c.SET()) {
            const auto& a = c.a0();
            d.ro_auto_key_mode = a == "ADD" ? 0 : a == "SUBTRACT" ? 3 : a == "BLEND" ? 1 : a == "REV_SUBTRACT" ? 2 : a == "ONE_MINUS_SRC_ALPHA" ? 4 : 1;
        } else if (c.GET()) {
            static const char* const names[] = {"ADD", "BLEND", "REV_SUBTRACT", "SUBTRACT", "ONE_MINUS_SRC_ALPHA"};
            c.ans(d.ro_auto_key_mode >= 0 && d.ro_auto_key_mode <= 4 ? names[d.ro_auto_key_mode] : "BLEND");
        } else c.err("location RENDEROPTION*AUTO_KEY_MODE needs SET or GET");
        return true;
    }
    if (sub == "DYNAMIC_IMAGE") {
        if (c.SET()) {
            const auto& a = c.a0();
            d.ro_dynamic_image_type = a == "NONE" ? 0 : a == "PBUFFER" ? 3 : a == "PBUFFER_LARGE" ? 4 : a == "BACK_BUFFER" ? 2 : a == "HD_PROGRESSIVE" ? 5 : 0;
        } else if (c.GET()) {
            switch (d.ro_dynamic_image_type) {
                case 0: c.ans("NONE"); break;
                case 2: c.ans("BACK_BUFFER"); break;
                case 3: c.ans("PBUFFER"); break;
                case 4: c.ans("PBUFFER_LARGE"); break;
                case 5: c.ans("HD_PROGRESSIVE"); break;
                default: c.ans("NONE"); break;
            }
        } else c.err("location RENDEROPTION*DYNAMIC_IMAGE needs SET or GET");
        return true;
    }
    if (sub == "RGB_TO_YUV") {  // SET changes the value Save writes, GET answers the value the engine started with
        if (c.SET()) {
            if (c.a0() == "SHADER") {d.ro_rgb2yuv_new = 0;d.ro_rgb2yuv_changed = true;}
            else if (c.a0() == "MATROX") {d.ro_rgb2yuv_new = 1;d.ro_rgb2yuv_changed = true;}
        } else if (c.GET()) c.ans(d.ro_rgb2yuv == 1 ? "MATROX" : "SHADER");
        else c.err("location RENDEROPTION*RGB_TO_YUV needs SET or GET");
        return true;
    }
    if (sub == "HQ_ANAMORPHIC") {
        if (c.GET()) c.ans(d.ro_hq_anamorphic || d.VID_output_size_x > 720 ? "1" : "0");
        else if (c.SET()) d.ro_hq_anamorphic = c.ai() != 0;
        else c.err("location RENDER_OPTION*HQ_ANAMORPHIC needs SET or GET");
        return true;
    }
    if (sub == "USE_NV_FRAME_COUNTER") {leaf_bool(c, d.ro_use_nv_frame_counter, "location RENDER_OPTION*USE_NV_FRAME_COUNTER needs SET or GET");return true;}
    return false;
}

bool file_compression(Ctx& c, std::size_t v440) {
    if (c.at(v440) != "FILE_COMPRESSION") return false;
    if (c.nofield(v440)) {c.err("invalid location");return true;}
    const auto& sub = c.at(v440 + 1);
    int* field = sub == "SCENE" ? &c.d.scene_compress : sub == "GEOM" ? &c.d.geom_compress : sub == "FONT" ? &c.d.font_compress : sub == "IMAGE" ? &c.d.image_compress
               : sub == "ARCHIVE" ? &c.d.archive_compress : sub == "MATERIAL" ? &c.d.material_compress : nullptr;
    if (c.SET()) {
        if (field) *field = c.ai(); else c.err("invalid argument in FILE_COMPRESSION SET");
        return true;
    }
    if (c.GET() && field) {c.ans(d_(*field));return true;}
    c.err("location FILE_COMPRESSION needs SET or GET");
    return true;
}

// the stored path of the map server: '/' is kept as '\' and answered as '/'
std::string slashes_to_back(std::string s) {for (auto& ch : s) if (ch == '/') ch = '\\';return s;}
std::string slashes_to_forward(std::string s) {for (auto& ch : s) if (ch == '\\') ch = '/';return s;}

bool targa3200(Ctx& c, std::size_t v440) {
    if (c.at(v440) != "TARGA3200") return false;
    if (c.nofield(v440)) {c.err("invalid location");return true;}
    Data& d = c.d;
    const auto& sub = c.at(v440 + 1);
    const auto silent_int = [&](int& f) {if (c.SET()) f = c.ai(); if (c.GET()) c.ans(d_(f));};
    const auto silent_bool = [&](bool& f) {if (c.SET()) f = c.ai() != 0; if (c.GET()) c.ans(d_(f));};
    const auto silent_float = [&](float& f) {if (c.SET()) f = static_cast<float>(c.ad()); if (c.GET()) c.ans(fmt("%f", static_cast<double>(f)));};
    if (sub == "CLIP_DATA_DIRECTORY") leaf_path(c, d.targa3200_clip_data_directory, "Location CLIP_DATA_DIRECTORY needs command SET or GET");
    else if (sub == "DELAY") silent_int(d.targa3200_delay);
    else if (sub == "AUDIO_DELAY_INPUT1") silent_float(d.targa3200_audio_delay_input1);
    else if (sub == "AUDIO_DELAY_INPUT2") silent_float(d.targa3200_audio_delay_input2);
    else if (sub == "RINGBUFFER_SIZE") silent_int(d.targa3200_ringbuffer_size);
    else if (sub == "RINGBUFFER_ACTIVE") silent_bool(d.targa3200_ringbuffer_enabled);
    else if (sub == "FAVC") silent_bool(d.targa3200_favc);
    else if (sub == "FAVC_FIELD_DOMINANCE") silent_int(d.targa3200_favc_field_dominance);
    else if (sub == "AUDIO_INPUT1") silent_bool(d.targa3200_audio_input1);
    else if (sub == "AUDIO_INPUT2") silent_bool(d.targa3200_audio_input2);
    else if (sub == "CODEC1_FORMAT") {if (c.SET()) d.targa3200_codec1_format = (c.a0() == "MPEG") + 1; if (c.GET()) c.ans(d.targa3200_codec1_format == 2 ? "MPEG" : "DV");}
    else if (sub == "CODEC2_FORMAT") {if (c.SET()) d.targa3200_codec2_format = (c.a0() == "MPEG") + 1; if (c.GET()) c.ans(d.targa3200_codec2_format == 2 ? "MPEG" : "DV");}
    else if (sub == "PRESHAPE") {if (c.SET()) d.targa3200_preshape = c.ai(); if (c.GET()) c.ans(d.targa3200_preshape != 0 ? "1" : "0");}
    else c.err("Location TARGA3200 needs sublocation CLIP_DATA_DIRECTORY, DELAY, AUDIO_DELAY, AUDIO_INPUT1, AUDIO_INPUT2, FAVC, PRESHAPE or RINGBUFFER_SIZE");
    return true;
}

bool tail(Ctx& c, std::size_t v440) {
    Data& d = c.d;
    const auto& at = c.at(v440);
    if (at == "CLOCK_FORMAT") {
        if (c.nofield(v440)) {c.err("invalid location");return true;}
        const auto n = static_cast<unsigned>(std::atoi(c.at(v440 + 1).c_str()) - 1);
        if (n <= 0x13) {
            if (c.SET()) d.clock_format[n] = c.a0();
            else if (c.GET()) c.ans(d.clock_format[n]);
            else c.err("Location CLOCK_FORMAT needs command SET or GET");
            return true;
        }
        // an index out of range goes on with the other tests (DATA_ROOT_DIRECTORY ... ), which do not match: the engine ends in "invalid Location"
    }
    if (at == "DATA_ROOT_DIRECTORY") {
        if (c.SET()) {
            // create_directory(arg) != 2 : the directory exists or was created; then tmp, archive, audio and device below it
            const auto& dir = c.a0();
            const bool ok = !c.env.create_directory || c.env.create_directory(dir);
            if (!ok) {
                c.err("ERROR: Database Root Directory <" + dir + "> was not found and could not be created.");
                return true;
            }
            if (c.env.create_directory) for (const char* sub : {"/tmp", "/archive", "/audio", "/device"}) c.env.create_directory(dir + sub);
            d.data_root_directory = dir;
            return true;
        }
        if (c.GET()) {replace_all_slashes(d.data_root_directory);c.ans(d.data_root_directory);return true;}
        c.err("Location DATA_ROOT_DIRECTORY needs command SET or GET");
        return true;
    }
    if (at == "CGP") {
        if (c.nofield(v440)) {c.err("invalid location");return true;}
        const auto& sub = c.at(v440 + 1);
        if (sub == "CLIP_DATA_DIRECTORY") leaf_path(c, d.cgp_clip_data_directory, "Location CLIP_DATA_DIRECTORY needs command SET or GET");
        else if (sub == "CHROMAKEY_MODE") {  // handelCgpChromakeyOption 00555D70
            if (c.SET()) {
                if (c.a0() == "IGNORE") d.cgp_chromakey_mode = -1;
                else if (c.a0() == "OFF") d.cgp_chromakey_mode = 0;
                else if (c.a0() == "VIDEO1") d.cgp_chromakey_mode = 1;
                else if (c.a0() == "VIDEO2") d.cgp_chromakey_mode = 2;
                else c.err("command CHROMAKEY_MODE SET  needs arguemnt  IGNORE OFF  VIDEO1  or VIDEO2");
            } else if (c.GET()) {
                if (d.cgp_chromakey_mode == -1) c.ans("IGNORE");
                else if (d.cgp_chromakey_mode == 0) c.ans("OFF");
                else if (d.cgp_chromakey_mode == 1) c.ans("VIDEO1");
                else if (d.cgp_chromakey_mode == 2) c.ans("VIDEO2");
            } else c.err("Location CHROMAKEY_MODE needs command SET  GET READ1  or READ2");
        } else c.err("Location CGP needs command SET or GET");
        return true;
    }
    if (targa3200(c, v440)) return true;
    if (at == "AUDIO") {
        if (c.nofield(v440)) {c.err("invalid location");return true;}
        const auto& sub = c.at(v440 + 1);
        if (sub == "ACTIVE") {if (c.SET()) d.audio_active = c.ai(); if (c.GET()) c.ans(d_(d.audio_active));}
        else if (sub == "CLIP_DATA_DIRECTORY") leaf_path(c, d.audio_clip_data_directory, "Location CLIP_DATA_DIRECTORY needs command SET or GET");
        else if (sub == "DEVICE") {
            if (c.SET()) {d.audio_device = c.a0();if (d.audio_device.empty()) d.audio_device = "Default";}
            else if (c.GET()) c.ans(d.audio_device);
            else c.err("Location DEVICE needs command SET or GET");
        }
        else if (sub == "DELAY") {if (c.SET()) d.audio_delay = static_cast<float>(c.ad()); if (c.GET()) c.ans(fmt("%f", static_cast<double>(d.audio_delay)));}
        // ALL_DEVICES / DEFAULT_DEVICE (CONFIGURATION_DATA::command 00566C00): GetDriverStrings 007A02E0 joins the DirectSoundEnumerate descriptions with '#' (each followed
        // by one); ALL_DEVICES answers "{<description>} " for each, then "{Targa Embedded Audio} " / the Matrox and Star entries when such a board is installed;
        // DEFAULT_DEVICE answers the first description, or "" when DirectSound lists none. No device is opened or enumerated here: the list is the one entry
        // DirectSound always reports first, the primary device (INFERRED: the units' own sound cards are not known). VideoOutStar::IsStarInstalled 00725340
        // (tsii::Board::open and its blender) holds on the i2xD with its TSii board, so "{Star Embedded Audio} " follows, as stock answers on the unit's files
        // (integ/runs/cfgimp2-viz: `{Star Embedded Audio} `; there DirectSound lists nothing: the sandbox refuses the audio device enumerator, and DEFAULT_DEVICE is "").
        // No Targa or Matrox board. Other verbs answer nothing, as in the original (it only acts on GET).
        else if (sub == "ALL_DEVICES") {if (c.GET()) c.ans("{Primary Sound Driver} {Star Embedded Audio} ");}
        else if (sub == "DEFAULT_DEVICE") {if (c.GET()) c.ans("Primary Sound Driver");}
        else c.err("Location AUDIO needs sublocation ACTIVE, CLIP_DATA_DIRECTORY, DELAY or DEVICE");
        return true;
    }
    if (at == "SENSOR") {
        if (c.nofield(v440)) {c.err("invalid location");return true;}
        const std::size_t s = v440 + 1;
        const auto& sub = c.at(s);
        if (sub == "ARENANAME") {leaf_string(c, d.sensor_arenaname, "Location ARENANAME needs command SET or GET");return true;}
        if (sub != "ARENAADDRESS") {
            const auto n = static_cast<unsigned>(std::atoi(sub.c_str()) - 1);
            if (n > 9) return true;
            const auto& what = c.at(s + 1);
            if (!c.SET()) {
                if (c.GET()) {
                    if (what == "NAME") c.ans(d.sensor_name[n]);
                    else if (what == "COMMAND") c.ans(d.sensor_command[n]);
                    else c.err("Location SENSOR*" + c.at(s) + " needs sublocation NAME or COMMAND");
                } else c.err("Location " + what + " needs command SET or GET");
                return true;
            }
            if (what == "NAME") d.sensor_name[n] = c.a0();
            else if (what == "COMMAND") d.sensor_command[n] = c.a0();
            else c.err("Location SENSOR*" + c.at(s) + " needs sublocation NAME or COMMAND");
            return true;
        }
        if (c.SET()) d.sensor_arenaaddress = static_cast<std::uint32_t>(std::strtoul(c.a0().c_str(), nullptr, 0));
        else if (c.GET()) {char text[32];std::snprintf(text, sizeof text, "0x%08X", d.sensor_arenaaddress);c.ans(text);}  // "0x%p"
        else c.err("Location ARENAADDRESS needs command SET or GET");
        return true;
    }
    if (at == "BACKGROUND") {
        if (c.nofield(v440)) {c.err("invalid location");return true;}
        const auto& sub = c.at(v440 + 1);
        if (sub == "PRIORITY") {if (c.SET()) d.bg_thread_priority = c.ai(); if (c.GET()) c.ans(d_(d.bg_thread_priority));}
        else if (sub == "LATENCY") {if (c.SET()) d.bg_definition_latency = c.ad(); if (c.GET()) c.ans(fmt("%.3f", d.bg_definition_latency));}
        else if (sub == "SCENE_CLOSE") {if (c.SET()) d.bg_allow_scene_close = c.ai(); if (c.GET()) c.ans(d_(d.bg_allow_scene_close));}
        else c.err("unknown sub-loaction");
        return true;
    }
    if (at == "EDITOR_PREFERENCES") {
        if (c.nofield(v440)) {c.err("Location EDITOR_PREFERENCES needs sublocations");return true;}
        const auto& sub = c.at(v440 + 1);
        const auto b = [&](bool& f) {if (c.SET()) f = c.ai() != 0; if (c.GET()) c.ans(d_(f));};
        const auto i = [&](int& f) {if (c.SET()) f = c.ai(); if (c.GET()) c.ans(d_(f));};
        if (sub == "POPUP_EXTRUSION") b(d.ed_popup_extrusion);
        else if (sub == "POPUP_PROPERTIES") b(d.ed_popup_properties);
        else if (sub == "POPUP_ANIM") b(d.ed_popup_anim);
        else if (sub == "POPUP_CENTER") b(d.ed_popup_center);
        else if (sub == "POPUP_ROTATION") b(d.ed_popup_rotation);
        else if (sub == "POPUP_SCALE") b(d.ed_popup_scale);
        else if (sub == "SCALE_PIVOT_MODE") i(d.ed_scale_pivot_mode);
        else if (sub == "SCALE_DIRECTION_MODE") i(d.ed_scale_direction_mode);
        else if (sub == "INTERACTIVE_MODE") b(d.ed_interactive_mode);
        else if (sub == "KEEP_MOUSE_OVER") b(d.ed_keep_mouse_over);
        else c.err("unknown sub-loaction for location EDITOR_PREFERENCES");
        return true;
    }
    if (at == "OEM_PREFERENCES") {
        if (c.nofield(v440)) {c.err("Location OEM_PREFERENCES needs sublocations");return true;}
        if (c.at(v440 + 1) == "FRONT_GEOM_ICON") {
            if (c.SET()) d.oem_keep_front_geom_icon = c.ai() != 0;
            if (c.GET()) c.ans(d_(d.oem_keep_front_geom_icon));
            return true;
        }
    }
    if (at == "MAP_SERVER") {
        if (c.nofield(v440)) {c.err("Location OEM_PREFERENCES needs sublocations");return true;}
        const auto& sub = c.at(v440 + 1);
        if (sub == "SERVER") leaf_string(c, d.ms_server_ip, "Location MAP_SERVER*SERVER needs command SET or GET");
        else if (sub == "USER") leaf_string(c, d.ms_user_name, "Location MAP_SERVER*USER needs command SET or GET");
        else if (sub == "PASSWORD") leaf_string(c, d.ms_password, "Location MAP_SERVER*PASSWOED needs command SET or GET");
        else if (sub == "PROJECT") {
            if (c.SET()) d.ms_default_project = slashes_to_back(c.a0());
            else if (c.GET()) c.ans(slashes_to_forward(d.ms_default_project));
            else c.err("Location MAP_SERVER*PROJECT needs command SET or GET");
        }
        else if (sub == "IMAGE_WIDTH") leaf_int(c, d.ms_default_image_width, "Location MAP_SERVER*IMAGE_WIDTH needs command SET or GET");
        else if (sub == "IMAGE_HEIGHT") leaf_int(c, d.ms_default_image_height, "Location MAP_SERVER*IMAGE_HEIGHT needs command SET or GET");
        else if (sub == "ACTIVE") leaf_bool(c, d.ms_active, "Location MAP_SERVER*ACTIVE needs command SET or GET");
        else if (sub == "CACHE") leaf_bool(c, d.ms_cache_active, "Location MAP_SERVER*CASH needs command SET or GET");
        else if (sub == "CACHE_SIZE") leaf_int(c, d.ms_cache_size, "Location MAP_SERVER*CASH_SIZE needs command SET or GET");
        else if (sub == "DISK_CACHE_DAYS_TO_KEEP") leaf_int(c, d.ms_disk_cache_days_to_keep, "Location MAP_SERVER*DISK_CACHE_DAYS_TO_KEEP needs command SET or GET");
        else if (sub == "DISK_CACHE_FOLDER") {
            if (c.SET()) d.ms_disk_cache_folder = slashes_to_back(c.a0());
            else if (c.GET()) c.ans(slashes_to_forward(d.ms_disk_cache_folder));
            else c.err("Location MAP_SERVER*DISK_CACHE_FOLDER needs command SET or GET");
        }
        else if (sub == "DLL_FOUND") {if (c.GET()) c.ans(c.env.map_server_dll_found ? "1" : "0"); else c.err("Location MAP_SERVER*DLL_FOUND needs command  GET");}
        else if (sub == "PROJECT_LIST") {if (c.GET()) c.ans(""); else c.err("Location MAP_SERVER*DLL_FOUND needs command  GET");}  // no map server DLL: no projects
        else if (sub == "GLOBAL_BLOCK") {
            if (c.GET()) c.ans(d_(d.ms_global_block));
            else if (c.SET()) {
                if (c.af() == 1) d.ms_global_block = c.ai() != 0; else c.err("Wrong Number of arguments for location MAP_SERVER*GLOBAL_BLOCK SET");
            } else c.err("Location MAP_SERVER*GLOBAL_BLOCK needs command GET / SET");
        }
        else return false;
        return true;
    }
    if (at == "MAP_ATTRIBUTION") {
        if (c.nofield(v440)) {c.err("Location MAP_ATTRIBUTION needs sublocations");return true;}
        const auto& sub = c.at(v440 + 1);
        if (sub == "FONT_NAME") leaf_string(c, d.ma_font, "Location MAP_ATTRIBUTION*FONT needs command SET or GET");  // Editing_Tools::upDateAttributionFont follows (editor state)
        else if (sub == "FONT_BOLD") leaf_bool(c, d.ma_bold, "Location MAP_ATTRIBUTION*FONT_BOLD needs command SET or GET");
        else if (sub == "FONT_ITALIC") leaf_bool(c, d.ma_italic, "Location MAP_ATTRIBUTION*FONT_ITALIC needs command SET or GET");
        else if (sub == "STYLE") leaf_int(c, d.ma_style, "Location MAP_ATTRIBUTION*FONT_ITALIC needs command SET or GET");
        else return false;
        return true;
    }
    return false;
}

}  // namespace

Reply command(Data& d, const std::vector<std::string>& location, unsigned my, const std::string& cmd, const std::vector<std::string>& arguments, const Environment& env) {
    Reply reply;
    Ctx c{d, location, my, cmd, arguments, env, reply};
    // MAIN*CONFIGURATION SAVE: DEVICEMANAGER::Save (the device plugins' parameter files: no device plugin is hosted here) and CONFIGURATION_DATA::Save(config_fname)
    if (c.nf() <= my && cmd == "SAVE") {
        reply.save_requested = true;
        return reply;
    }
    if (c.nf() < my) {c.err("invalid location");return reply;}
    if (communication(c) || gui_output(c) || multicamera(c) || glx(c)) return reply;
    if (camera(c)) return reply;
    if (spaceball(c)) return reply;
    if (video_output(c)) return reply;
    if (video(c)) return reply;
    if (gui_image_import(c) || ftp_default_url(c)) return reply;
    if (image_conv(c)) return reply;
    if (archive_or_import(c, true) || archive_or_import(c, false) || screen_layout(c) || suggestion(c)) return reply;
    if (import_options(c, "3DIMPORT_OPTIONS_OBJ", d.O3D_obj_unify, d.O3D_obj_recalc_face, d.O3D_obj_shading_angle)) return reply;
    if (import_options(c, "3DIMPORT_OPTIONS_DXF", d.O3D_dxf_unify, d.O3D_dxf_recalc_face, d.O3D_dxf_shading_angle)) return reply;
    if (import_options(c, "3DIMPORT_OPTIONS_3DS", d.O3D_3ds_unify, d.O3D_3ds_recalc_face, d.O3D_3ds_shading_angle)) return reply;
    if (import_options_xsi(c)) return reply;
    if (areas(c) || fonts(c) || scene_defaults(c)) return reply;
    // RENDER_OPTION, then (at v440) the rest of the nested tests: FILE_COMPRESSION, CLOCK_FORMAT, DATA_ROOT_DIRECTORY, CGP, TARGA3200, AUDIO, SENSOR, BACKGROUND, ...
    std::size_t v440 = my;
    if (render_option(c, v440)) return reply;
    if (file_compression(c, v440)) return reply;
    if (tail(c, v440)) return reply;
    c.err("invalid Location");  // the engine's last else (the SENSOR test comes first, inside tail)
    return reply;
}

}  // namespace videlicet::cfg
