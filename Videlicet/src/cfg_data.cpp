#include "videlicet/cfg_data.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace videlicet::cfg {
namespace {

#include "cfg_matrox_table.inc"

// ---- OTC_String helpers (006B97C0 Trim, 006B9A10 SubstringAfter) ------------------------------------------------------------------------------------------
std::string trim(std::string s) {
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    s.erase(0, first);
    s.erase(s.find_last_not_of(" \t\r\n") + 1);
    return s;
}
std::string upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}
bool has(const std::string& line, const char* pattern) { return line.find(pattern) != std::string::npos; }
// the value of `key = value`: trim(line.after(line.index("=") + 1)). `after(i)` is substr(i + 1), so the first character after '=' is dropped (006B9A10).
std::string value_of(const std::string& line) {
    const auto eq = line.find('=');
    const std::size_t index = (eq == std::string::npos ? static_cast<std::size_t>(-1) : eq) + 1;  // unsigned int arithmetic of the engine
    return trim(index < line.size() ? line.substr(index + 1) : std::string());
}
// the untrimmed after() used by sensor-arenaaddress
std::string after_eq(const std::string& line) {
    const auto eq = line.find('=');
    const std::size_t index = (eq == std::string::npos ? static_cast<std::size_t>(-1) : eq) + 1;
    return index < line.size() ? line.substr(index + 1) : std::string();
}
int to_int(const std::string& s) { return std::atoi(s.c_str()); }
double to_double(const std::string& s) { return std::atof(s.c_str()); }
float to_float(const std::string& s) { return static_cast<float>(std::atof(s.c_str())); }
// a digit after a prefix, `*(char*)line[at] - '1'`, as an unsigned index
std::size_t digit_index(const std::string& line, std::size_t at, int base) {
    const int c = at < line.size() ? static_cast<unsigned char>(line[at]) : 0;
    return static_cast<std::size_t>(static_cast<unsigned>(c - base));
}
std::vector<std::string> fields_of(const std::string& line) {  // OTC_Record: [0] whole text, [1..] blank separated fields
    std::vector<std::string> out{line};
    std::istringstream in(line);
    std::string word;
    while (in >> word) out.push_back(word);
    return out;
}

// ---- Set_Output table (005661C0), in the engine's test order --------------------------------------------------------------------------------------------
struct OutputRule { const char* a; const char* b; VideoSystem system; int w, h; float period; bool interlaced; bool field_mode; float aspect; };
const OutputRule kOutputRules[] = {
    {"PAL ANALOG", "COMP_576I_5000", VideoSystem::Comp576I5000, 768, 576, 0.02f, true, false, 1.3333334f},
    {"NTSC ANALOG", "COMP_480I_5994", VideoSystem::Comp480I5994, 640, 486, 0.016683349f, true, false, 1.3333334f},
    {"PAL DIGITAL", "576I_5000_SMPTE259_PAL", VideoSystem::Sdi576I5000, 720, 576, 0.02f, true, false, 1.3333334f},
    {"NTSC DIGITAL", "480I_5994_SMPTE259_NTSC", VideoSystem::Sdi480I5994, 720, 486, 0.016683349f, true, false, 1.3333334f},
    {"HDTV PROGRESSIVE", "720P_5994_SMPTE296", VideoSystem::Sdi720P5994, 1280, 720, 0.016683349f, false, false, 1.7777778f},
    {"720P_6000_SMPTE296", "720P_6000_SMPTE296", VideoSystem::Sdi720P6000, 1280, 720, 0.016666668f, false, false, 1.7777778f},
    {"720P_5000_SMPTE296", "720P_5000_SMPTE296", VideoSystem::Sdi720P5000, 1280, 720, 0.02f, false, false, 1.7777778f},
    {"720P_3000_SMPTE296", "720P_3000_SMPTE296", VideoSystem::Sdi720P3000, 1280, 720, 0.033333335f, false, false, 1.7777778f},
    {"720P_2997_SMPTE296", "720P_2997_SMPTE296", VideoSystem::Sdi720P2997, 1280, 720, 0.033366699f, false, false, 1.7777778f},
    {"720P_2500_SMPTE296", "720P_2500_SMPTE296", VideoSystem::Sdi720P2500, 1280, 720, 0.039999999f, false, false, 1.7777778f},
    {"720P_2400_SMPTE296", "720P_2400_SMPTE296", VideoSystem::Sdi720P2400, 1280, 720, 0.041666668f, false, false, 1.7777778f},
    {"720P_2398_SMPTE296", "720P_2398_SMPTE296", VideoSystem::Sdi720P2398, 1280, 720, 0.041701417f, false, false, 1.7777778f},
    {"1035I_5994_SMPTE260", "1035I_5994_SMPTE260", VideoSystem::Sdi1035I5994, 1920, 1035, 0.016683349f, true, true, 1.7777778f},
    {"1035I_6000_SMPTE260", "1035I_6000_SMPTE260", VideoSystem::Sdi1035I6000, 1920, 1035, 0.016666668f, true, true, 1.7777778f},
    {"1080I_5000_SMPTE295", "1080I_5000_SMPTE295", VideoSystem::Sdi1080I5000Smpte295, 1920, 1080, 0.02f, true, true, 1.7777778f},
    {"1080I_5000_SMPTE274", "1080I_5000_SMPTE274", VideoSystem::Sdi1080I5000, 1920, 1080, 0.02f, true, true, 1.7777778f},
    {"HDTV INTERLACED", "1080I_5994_SMPTE274", VideoSystem::Sdi1080I5994, 1920, 1080, 0.016683349f, true, true, 1.7777778f},
    {"1080I_6000_SMPTE274", "1080I_6000_SMPTE274", VideoSystem::Sdi1080I6000, 1920, 1080, 0.016666668f, true, true, 1.7777778f},
    {"1080PSF_23976_SMPTE274", "1080PSF_23976_SMPTE274", VideoSystem::Sdi1080Psf23976, 1920, 1080, 0.041708376f, false, false, 1.7777778f},
    {"1080PSF_2400_SMPTE274", "1080PSF_2400_SMPTE274", VideoSystem::Sdi1080Psf2400, 1920, 1080, 0.041666668f, false, false, 1.7777778f},
    {"1080PSF_2500_SMPTE274", "1080PSF_2500_SMPTE274", VideoSystem::Sdi1080Psf2500, 1920, 1080, 0.039999999f, false, false, 1.7777778f},
    {"1080P_23976_SMPTE274", "1080P_23976_SMPTE274", VideoSystem::Sdi1080P23976, 1920, 1080, 0.041708376f, false, false, 1.7777778f},
    {"1080P_2400_SMPTE274", "1080P_2400_SMPTE274", VideoSystem::Sdi1080P2400, 1920, 1080, 0.041666668f, false, false, 1.7777778f},
    {"1080P_2500_SMPTE274", "1080P_2500_SMPTE274", VideoSystem::Sdi1080P2500, 1920, 1080, 0.039999999f, false, false, 1.7777778f},
    {"1080P_2997_SMPTE274", "1080P_2997_SMPTE274", VideoSystem::Sdi1080P2997, 1920, 1080, 0.033366699f, false, false, 1.7777778f},
    {"1080P_3000_SMPTE274", "1080P_3000_SMPTE274", VideoSystem::Sdi1080P3000, 1920, 1080, 0.033333335f, false, false, 1.7777778f},
};

}  // namespace

GenlockFamily genlock_family(VideoSystem system) {
    switch (system) {
        case VideoSystem::Comp480I5994: case VideoSystem::Sdi480I5994: case VideoSystem::Sdi720P5994: case VideoSystem::Sdi1080I5994: return GenlockFamily::F30M;
        case VideoSystem::Comp576I5000: case VideoSystem::Sdi576I5000: case VideoSystem::Sdi1080I5000: case VideoSystem::Sdi720P5000: return GenlockFamily::F25;
        case VideoSystem::Sdi720P6000: case VideoSystem::Sdi1080I6000: return GenlockFamily::F30;
        default: return GenlockFamily::Inactive;
    }
}

const char* video_system_name(VideoSystem system) {
    switch (system) {
        case VideoSystem::Sdi480I5994: return "480I_5994_SMPTE259_NTSC";
        case VideoSystem::Sdi576I5000: return "576I_5000_SMPTE259_PAL";
        case VideoSystem::Sdi720P5994: return "720P_5994_SMPTE296";
        case VideoSystem::Sdi720P6000: return "720P_6000_SMPTE296";
        case VideoSystem::Sdi1080I5000: return "1080I_5000_SMPTE274";
        case VideoSystem::Sdi1080I5994: return "1080I_5994_SMPTE274";
        case VideoSystem::Sdi1080I6000: return "1080I_6000_SMPTE274";
        case VideoSystem::Sdi1080P2997: return "1080P_2997_SMPTE274";
        case VideoSystem::Sdi720P5000: return "720P_5000_SMPTE296";
        case VideoSystem::FullScreen: return "FULLSCREEN";
        case VideoSystem::UserDefined: return "USER_DEFINED";
        default: return "INACTIVE";
    }
}

MatroxValue* Data::find_matrox(const std::string& name) {
    for (auto& v : matrox) if (v.name == name) return &v;
    return nullptr;
}
const MatroxValue* Data::find_matrox(const std::string& name) const {
    for (const auto& v : matrox) if (v.name == name) return &v;
    return nullptr;
}

// CONFIGURATION_DATA::CONFIGURATION_DATA 00575A90
Data::Data() {
    for (int i = 0; i < 4; ++i) set_input(i, "INACTIVE");
    set_output("PAL DIGITAL");
    EDITOR_output_size_x = 720;
    EDITOR_output_size_y = 576;
    for (std::size_t i = 0; i < spaceball_button.size(); ++i) spaceball_button[i] = static_cast<int>(i) + 1;
    MCM_multicast_address = "224.1.1.1";  // defualtMulticastIp
    multicast_ip = "224.1.1.1";
    for (auto& layout : screen_layout) layout.name = "-";
    for (auto& a : SUGG_attachments) a = "1";
    static const char* const formats[] = {"hh:mm:ss", "h:mm:ss", "hh:mm", "h:mm", "hh:mm:ss.dd", "sss.dd", "ssss", "m:ss.dd", "dddd", "mm:ss"};
    for (std::size_t i = 0; i < 10; ++i) clock_format[i] = formats[i];
    for (const auto& item : kMatroxSave) {
        if (item.op != 'V') continue;
        MatroxValue v;
        v.kind = item.kind;
        v.name = item.member_name;
        v.number = item.def;
        matrox.push_back(v);
    }
}

// Set_Input 0055C4D0
void Data::set_input(int ch, std::string line) {
    line = upper(line);
    const auto family = genlock_family(VID_output_system);
    const auto inactive = [&] { VID_input_system[ch] = VideoSystem::Inactive; VID_input_size_x[ch] = 0; VID_input_size_y[ch] = 0; VID_input_aspect[ch] = 1.0f; };
    if (has(line, "SDI") || has(line, "PAL DIGITAL") || has(line, "576I_5000_SMPTE259_PAL") || has(line, "NTSC DIGITAL") || has(line, "480I_5994_SMPTE259_NTSC") ||
        has(line, "PAL ANALOG") || has(line, "COMP_576I_5000") || has(line, "NTSC ANALOG") || has(line, "COMP_480I_5994")) {
        if (family == GenlockFamily::F25) {VID_input_system[ch] = VideoSystem::Sdi576I5000; VID_input_size_y[ch] = 576;}
        else if (family == GenlockFamily::F30M) {VID_input_system[ch] = VideoSystem::Sdi480I5994; VID_input_size_y[ch] = 486;}
        else {inactive(); return;}
        VID_input_size_x[ch] = 720;
        VID_input_aspect[ch] = 1.3333334f;
        return;
    }
    if (has(line, "HD720P") || has(line, "HDTV PROGRESSIVE") || has(line, "720P_5000_SMPTE296") || has(line, "720P_5994_SMPTE296") || has(line, "720P_6000_SMPTE296")) {
        if (family == GenlockFamily::F25) VID_input_system[ch] = VideoSystem::Sdi720P5000;
        else if (family == GenlockFamily::F30M) VID_input_system[ch] = VideoSystem::Sdi720P5994;
        else if (family == GenlockFamily::F30) VID_input_system[ch] = VideoSystem::Sdi720P6000;
        else {inactive(); return;}
        VID_input_size_x[ch] = 1280;
        VID_input_size_y[ch] = 720;
        VID_input_aspect[ch] = 1.7777778f;
        return;
    }
    if (has(line, "HD1080I") || has(line, "HDTV INTERLACED") || has(line, "1080I_5000_SMPTE274") || has(line, "1080I_5994_SMPTE274") || has(line, "1080I_6000_SMPTE274")) {
        if (family == GenlockFamily::F25) VID_input_system[ch] = VideoSystem::Sdi1080I5000;
        else if (family == GenlockFamily::F30M) VID_input_system[ch] = VideoSystem::Sdi1080I5994;
        else if (family == GenlockFamily::F30) VID_input_system[ch] = VideoSystem::Sdi1080I6000;
        else {inactive(); return;}
        VID_input_size_x[ch] = 1920;
        VID_input_size_y[ch] = 1080;
        VID_input_aspect[ch] = 1.7777778f;
        return;
    }
    inactive();
}

// Set_Output 005661C0
void Data::set_output(std::string line, int desktop_width, int desktop_height) {
    line = upper(line);
    for (const auto& rule : kOutputRules) {
        if (!has(line, rule.a) && !has(line, rule.b)) continue;
        VID_output_system = rule.system;
        VID_refresh_rate = rule.period;
        VID_output_size_x = EDITOR_output_size_x = rule.w;
        VID_output_size_y = EDITOR_output_size_y = rule.h;
        VID_output_interlaced = rule.interlaced;
        VID_output_field_mode = rule.field_mode;
        VID_output_aspect = rule.aspect;
        // the analog systems size the output only (the editor size stays); NTSC / PAL DIGITAL set both; the decompile writes EDITOR_output_size for every system but the
        // two analog ones: PAL ANALOG (LABEL_105/106) and NTSC ANALOG (LABEL_106) reach LABEL_107 which sets VID_output_size_x and EDITOR_output_size, so all of them do
        return;
    }
    if (has(line, "FULLSCREEN")) {
        VID_output_size_x = desktop_width;
        VID_refresh_rate = 0.02f;
        VID_output_system = VideoSystem::FullScreen;
        EDITOR_output_size_x = 720;
        EDITOR_output_size_y = 576;
        VID_output_interlaced = false;
        VID_output_aspect = static_cast<float>(desktop_width / desktop_height);  // integer division, as the decompile
        VID_output_size_y = desktop_height;
        VID_output_field_mode = false;
        return;
    }
    if (has(line, "USER_DEFINED")) {
        VID_output_size_x = 0;
        VID_output_size_y = 0;
        VID_output_interlaced = false;
        VID_output_field_mode = false;
        VID_output_system = VideoSystem::UserDefined;
        const auto record = fields_of(line);
        const std::size_t count = record.size() - 1;
        std::size_t v11 = 1;
        if (count > 1) {
            while (record[v11] != "USER_DEFINED") {
                if (++v11 >= count) return;  // LABEL_64: the keyword was not a field of its own
            }
            if (count >= v11 + 1) VID_output_size_x = static_cast<int>(to_double(record[v11 + 1]));
            if (count >= v11 + 2) VID_output_size_y = static_cast<int>(to_double(record[v11 + 2]));
            if (count >= v11 + 3 && to_double(record[v11 + 3]) != 0.0) VID_refresh_rate = static_cast<float>(1.0 / to_double(record[v11 + 3]));
            if (count >= v11 + 4) VID_output_pos_x = to_int(record[v11 + 4]);
            if (count >= v11 + 5) VID_output_pos_y = to_int(record[v11 + 5]);
            if (count >= v11 + 6) VID_output_pos_style = to_int(record[v11 + 6]);
            if (count >= v11 + 7) VID_editor_locked_to_output_size = to_int(record[v11 + 7]);
            const int style = VID_output_pos_style;
            switch (style) {
                case 1: VID_output_pos_y = VID_output_size_y - desktop_height; VID_output_pos_x = VID_output_size_x - desktop_width + 1; break;
                case 2: VID_output_pos_y = VID_output_size_y - desktop_height; VID_output_pos_x = 0; break;
                case 3: VID_output_pos_x = (VID_output_size_x - desktop_width) / 2; VID_output_pos_y = (VID_output_size_y - desktop_height) / 2; break;
                case 4: VID_output_pos_y = 0; VID_output_pos_x = VID_output_size_x - desktop_width + 1; break;
                case 5: VID_output_pos_y = 0; VID_output_pos_x = 0; break;
                default: break;
            }
            if (style != 0) VID_output_pos_y += 20;
            if (VID_editor_locked_to_output_size != 0) {
                EDITOR_output_size_x = VID_output_size_x;
                EDITOR_output_size_y = VID_output_size_y;
            } else {
                EDITOR_output_size_x = 720;
                EDITOR_output_size_y = 576;
            }
            if (VID_output_size_x != 0 && VID_output_size_y != 0 && VID_output_aspect != 0.0f && VID_refresh_rate > 0.0f && VID_refresh_rate < 1000.0f)
                VID_output_system = VideoSystem::UserDefined;
        }
    }
}

// ---- the section readers (CONFIGURATION_DATA::_readSect_*) ----------------------------------------------------------------------------------------------
namespace {

using Reader = void (*)(Data&, std::string&);

void read_nothing(Data&, std::string&) {}

void read_camera(Data& d, std::string& line) {  // 00556020
    if (has(line, "io_command =")) {d.camera_io_command = value_of(line);return;}
    if (has(line, "studio =")) {d.camera_studio = value_of(line);return;}
    if (has(line, "setup =")) {d.camera_setup = value_of(line);return;}
    if (has(line, "default_onair_camera =")) {d.default_onair_camera = to_int(value_of(line));return;}
    if (has(line, "VS_active =")) {d.VS_active = to_int(value_of(line));return;}
    if (has(line, "SpaceBallMode =")) {d.m_iSpaceBallMode = to_int(value_of(line));return;}
    if (has(line, "SpaceBallObject =")) {d.m_iSpaceBallObject = to_int(value_of(line));return;}
    if (has(line, "SpaceBallButtonMode =")) {d.spaceball_button_mode = to_int(value_of(line));return;}
    const auto at = line.find("SpaceBallButton");
    if (at != std::string::npos) {
        const auto n = static_cast<unsigned>(std::atoi(line.c_str() + at + 15) - 1);
        if (n <= 12) d.spaceball_button[n] = to_int(value_of(line));
    }
}
void read_sensor(Data& d, std::string& line) {  // 005563A0
    if (has(line, "sensor-arenaname")) {d.sensor_arenaname = value_of(line);return;}
    if (has(line, "sensor-arenaaddress")) {d.sensor_arenaaddress = static_cast<std::uint32_t>(std::strtoul(after_eq(line).c_str(), nullptr, 0));return;}
    const auto at = line.find("sensor");
    if (at == std::string::npos) return;
    const auto n = static_cast<unsigned>(std::atoi(line.c_str() + at + 6) - 1);
    if (n > 9) return;
    if (!has(line, "name")) {
        if (!has(line, "command")) return;
        d.sensor_command[n] = value_of(line);
        return;
    }
    d.sensor_name[n] = value_of(line);
}
void read_multicamera(Data& d, std::string& line) {  // 00556580
    if (has(line, "state")) {d.MCM_state = !has(upper(line), "INACTIVE");return;}
    if (has(line, "type")) {d.MCM_type = !has(upper(line), "PARALLEL");return;}
    if (has(line, "host_id")) {
        d.MCM_host_id = to_int(value_of(line)) - 1;
        if (static_cast<unsigned>(d.MCM_host_id) >= 8u) d.MCM_host_id = 0;
        return;
    }
    if (has(line, "multicast_service")) {d.MCM_multicast_service = value_of(line);return;}
    if (has(line, "multicast_address")) d.MCM_multicast_address = value_of(line);
}
void read_combine(Data& d, std::string& line) {  // 005567A0
    const auto at = line.find("combine");
    if (at == std::string::npos) return;
    const auto n = digit_index(line, at + 7, '1');
    if (n > 8) return;
    if (has(line, "-rgb")) d.combine_rgb[n] = value_of(line);
    else if (has(line, "-alpha")) d.combine_alpha[n] = value_of(line);
}
void read_image_conv(Data& d, std::string& line) {  // 005568D0
    const auto at = line.find("image_conv");
    if (at == std::string::npos) return;
    const auto n = digit_index(line, at + 10, '1');
    if (n > 8) return;
    if (has(line, "-with")) d.image_conv_with[n] = value_of(line);
    else if (has(line, "-replace")) d.image_conv_replace[n] = value_of(line);
}
void read_communication(Data& d, std::string& line) {  // 00556A00: four independent tests
    if (has(line, "service")) d.servicename = value_of(line);
    if (has(line, "MulticastIp")) d.multicast_ip = value_of(line);
    if (has(line, "EnableUdpAndMulticast")) d.enable_udp_multicast = to_int(value_of(line));
    if (has(line, "UdpPort")) d.udp_port = to_int(value_of(line));
}
void read_genlock(Data& d, std::string& line) {  // 00556BE0
    if (has(line, "Genlock")) d.video_output_genlock = to_int(value_of(line));
    if (has(line, "H-Phase")) d.video_output_h_phase = to_float(value_of(line));
    if (has(line, "V-Phase")) d.video_output_v_phase = to_float(value_of(line));
    if (has(line, "Quadro-Fx-4000-SDI-Output-Active")) d.video_output_qfx4k_sdi_active = to_int(value_of(line));
}
void read_ftp_default(Data& d, std::string& line) {  // 00556DD0
    const auto at = line.find("default");
    if (at == std::string::npos) return;
    const auto n = digit_index(line, at + 7, '1');
    if (n > 4) return;
    if (has(line, "-name")) d.ftp_default_name[n] = value_of(line);
    else if (has(line, "-user")) d.ftp_default_user[n] = value_of(line);
    else if (has(line, "-pass")) d.ftp_default_pass[n] = value_of(line);
    else if (has(line, "-url")) d.ftp_default_url[n] = value_of(line);
}
void read_gui_output(Data& d, std::string& line) {  // 00556F90
    if (!has(line, "channel")) return;
    const auto v = value_of(line);
    d.GUI_output_channel = v == "SCREEN" ? -9999 : to_int(v);
}
void read_archive(Data& d, std::string& line) {  // 005570C0
    const auto at = line.find("archive");
    if (at == std::string::npos) return;
    const auto n = digit_index(line, at + 7, '1');
    if (n > 4) return;
    if (has(line, "-alias")) d.archive_alias[n] = value_of(line);
    else if (has(line, "-path")) d.archive_path[n] = value_of(line);
}
void read_import(Data& d, std::string& line) {  // 005571F0
    if (has(line, "import-default")) {d.import_default = value_of(line);return;}
    const auto at = line.find("import");
    if (at == std::string::npos) return;
    const auto n = digit_index(line, at + 6, '1');
    if (n > 4) return;
    if (has(line, "-alias")) d.import_alias[n] = value_of(line);
    else if (has(line, "-path")) d.import_path[n] = value_of(line);
}
void read_device(Data& d, std::string& line) {  // 00557370
    const auto at = line.find("name");
    if (at == std::string::npos) return;
    const auto n = std::atoi(line.substr(at + 4).c_str());
    if (static_cast<unsigned>(n - 1) <= 9u) d.DEVICE_file_name[static_cast<std::size_t>(n - 1)] = value_of(line);
}
void read_screen_layout(Data& d, std::string& line) {  // 00557470
    auto at = line.find("Name");
    if (at != std::string::npos) {
        const auto n = digit_index(line, at + 4, '1');
        if (n > 4) return;
        d.screen_layout[n].name = value_of(line);
        return;
    }
    at = line.find("Screen");
    if (at != std::string::npos) {
        const auto n = digit_index(line, at + 6, '1');
        if (n > 4) return;
        if (has(line, "-width")) d.screen_layout[n].total_size_x = to_int(value_of(line));
        else if (has(line, "-height")) d.screen_layout[n].total_size_y = to_int(value_of(line));
        return;
    }
    at = line.find("Renderer");
    if (at != std::string::npos) {
        const auto n = digit_index(line, at + 8, '1');
        if (n > 4) return;
        if (has(line, "-pos_x")) d.screen_layout[n].renderer_pos_x = to_int(value_of(line));
        else if (has(line, "-pos_y")) d.screen_layout[n].renderer_pos_y = to_int(value_of(line));
        return;
    }
    at = line.find("Camera");
    if (at != std::string::npos) {
        const auto n = digit_index(line, at + 6, '1');
        if (n > 4) return;
        auto& l = d.screen_layout[n];
        if (has(line, "-pos_x")) l.camera_pos_x = to_int(value_of(line));
        else if (has(line, "-pos_y")) l.camera_pos_y = to_int(value_of(line));
        else if (has(line, "-width")) l.camera_size_x = to_int(value_of(line));
        else if (has(line, "-height")) l.camera_size_y = to_int(value_of(line));
        else if (has(line, "-pan")) l.camera_pan = to_float(value_of(line));
        else if (has(line, "-tilt")) l.camera_tilt = to_float(value_of(line));
        return;
    }
    at = line.find("Vision");
    if (at != std::string::npos) {
        const auto n = digit_index(line, at + 6, '1');
        if (n > 4) return;
        auto& l = d.screen_layout[n];
        const auto v = [&] { return value_of(line); };
        if (has(line, "-main-screen_x")) l.main_screen_x = to_int(v());
        else if (has(line, "-main-screen_y")) l.main_screen_y = to_int(v());
        else if (has(line, "-main-left_dist")) l.main_left = to_int(v());
        else if (has(line, "-main-right_dist")) l.main_right = to_int(v());
        else if (has(line, "-curr-screen_x")) l.curr_screen_x = to_int(v());
        else if (has(line, "-curr-screen_y")) l.curr_screen_y = to_int(v());
        else if (has(line, "-curr-left_dist")) l.curr_left = to_int(v());
        else if (has(line, "-curr-right_dist")) l.curr_right = to_int(v());
        else if (has(line, "-eyepoint_h")) l.eyepoint_h = to_int(v());
        else if (has(line, "-type")) l.type = to_int(v());
        else if (has(line, "-fovx")) l.fovx = to_float(v());
        else if (has(line, "-fovy")) l.fovy = to_float(v());
        else if (has(line, "-rot_offset")) l.rot_offset = to_float(v());
        else if (has(line, "-rot_left")) l.rot_left = to_float(v());
        else if (has(line, "-rot_right")) l.rot_right = to_float(v());
    }
}
void read_suggestion(Data& d, std::string& line) {  // 00558060
    if (has(line, "name")) {d.SUGG_name = value_of(line);return;}
    if (has(line, "company")) {d.SUGG_company = value_of(line);return;}
    if (has(line, "recipients")) {d.SUGG_recipients = value_of(line);return;}
    if (has(line, "email")) {d.SUGG_email = value_of(line);return;}
    if (has(line, "attachments")) {
        for (std::size_t i = 0; i < 14; ++i) {
            const auto v = value_of(line);
            const char c = 2 * i < v.size() ? v[2 * i] : '\0';  // std::string::operator[] one past the end is the terminator
            d.SUGG_attachments[i] = std::string(1, c);
            if (d.SUGG_attachments[i] != "1" && d.SUGG_attachments[i] != "0") d.SUGG_attachments[i] = "1";
        }
    }
}
void read_3dimport(Data& d, std::string& line) {  // 00558330
    const auto v = [&] { return value_of(line); };
    if (has(line, "obj_unify")) d.O3D_obj_unify = to_int(v());
    else if (has(line, "obj_recalc_face")) d.O3D_obj_recalc_face = to_int(v());
    else if (has(line, "obj_shading_angle")) d.O3D_obj_shading_angle = to_float(v());
    else if (has(line, "dxf_unify")) d.O3D_dxf_unify = to_int(v());
    else if (has(line, "dxf_recalc_face")) d.O3D_dxf_recalc_face = to_int(v());
    else if (has(line, "dxf_shading_angle")) d.O3D_dxf_shading_angle = to_float(v());
    else if (has(line, "3ds_unify")) d.O3D_3ds_unify = to_int(v());
    else if (has(line, "3ds_recalc_face")) d.O3D_3ds_recalc_face = to_int(v());
    else if (has(line, "3ds_shading_angle")) d.O3D_3ds_shading_angle = to_float(v());
    else if (has(line, "xsi_classic_scaling")) d.O3D_xsi_classic_scaling = static_cast<int>(to_double(v()));
    else if (has(line, "xsi_enable_animations")) d.O3D_xsi_enable_animations = static_cast<int>(to_double(v()));
}
void read_safe_area(Data& d, std::string& line) {if (has(line, "safe_area")) d.safe_area_size = to_float(value_of(line));}    // 005587D0
void read_title_area(Data& d, std::string& line) {if (has(line, "title_area")) d.title_area_size = to_float(value_of(line));}  // 0055A250
void read_data_root(Data& d, std::string& line) {if (has(line, "data_root_directory")) d.data_root_directory = value_of(line);}  // 00558880
void read_targa3200(Data& d, std::string& line) {  // 00558920: independent tests
    if (has(line, "clip_data_directory")) d.targa3200_clip_data_directory = value_of(line);
    if (has(line, "Delay")) d.targa3200_delay = static_cast<int>(to_double(value_of(line)));
    if (has(line, "Ringbuffer-Size")) {
        d.targa3200_ringbuffer_size = static_cast<int>(to_double(value_of(line)));
        if (d.targa3200_ringbuffer_size < 2) d.targa3200_ringbuffer_size = 2;
    }
    if (has(line, "Ringbuffer-Enabled")) d.targa3200_ringbuffer_enabled = to_double(value_of(line)) != 0.0;
    if (has(line, "favc")) d.targa3200_favc = to_double(value_of(line)) != 0.0;
    if (has(line, "fav_field_dominance")) d.targa3200_favc_field_dominance = static_cast<int>(to_double(value_of(line)));
    if (has(line, "audio_input1")) d.targa3200_audio_input1 = to_double(value_of(line)) != 0.0;
    if (has(line, "audio_input2")) d.targa3200_audio_input2 = to_double(value_of(line)) != 0.0;
    if (has(line, "audio_delay")) {
        if (has(line, "audio_delay_input1")) d.targa3200_audio_delay_input1 = to_float(value_of(line));
        else if (has(line, "audio_delay_input2")) d.targa3200_audio_delay_input2 = to_float(value_of(line));
        else {
            d.targa3200_audio_delay_input1 = to_float(value_of(line));
            d.targa3200_audio_delay_input2 = to_float(value_of(line));
        }
    }
    if (has(line, "codec1_format")) d.targa3200_codec1_format = (value_of(line) == "MPEG") + 1;
    if (has(line, "codec2_format")) d.targa3200_codec2_format = (value_of(line) == "MPEG") + 1;
}
void read_cgp(Data& d, std::string& line) {  // 00558F30
    if (has(line, "clip_data_directory")) d.cgp_clip_data_directory = value_of(line);
    if (has(line, "chromakey_mode")) d.cgp_chromakey_mode = to_int(value_of(line));
}
void read_audio(Data& d, std::string& line) {  // 00559040
    if (has(line, "clip_data_directory")) d.audio_clip_data_directory = value_of(line);
    if (has(line, "active")) d.audio_active = to_int(value_of(line));
    if (has(line, "device")) d.audio_device = value_of(line);
    if (has(line, "delay")) d.audio_delay = to_float(value_of(line));
}
void read_background_loader(Data& d, std::string& line) {  // 00559210
    if (has(line, "ThreadPriority")) d.bg_thread_priority = to_int(value_of(line));
    if (has(line, "DefinitionLatency")) d.bg_definition_latency = to_double(value_of(line));
    if (has(line, "AllowSceneCloseDuringB")) d.bg_allow_scene_close = to_int(value_of(line));
    if (has(line, "AutoSaveLogFile_Every_Num_Hours")) d.bg_auto_save_log_file = to_float(value_of(line));
    if (has(line, "AutoLoadObjects")) d.bg_auto_load_objects = to_int(value_of(line));
    if (has(line, "LogLevelNoConsole")) d.bg_log_level_no_console = to_int(value_of(line));
    if (has(line, "FillStarBuffer")) d.bg_fill_star_buffer = to_int(value_of(line));
    if (has(line, "LogPrintTimeInMs")) d.bg_log_print_time_ms = to_int(value_of(line));
    if (has(line, "FrameThresholdInMS")) d.bg_frame_threshold_ms = to_int(value_of(line));
    if (has(line, "UseLowFragmentationHeap")) d.bg_use_low_fragmentation_heap = to_int(value_of(line));
    if (has(line, "SaveCommpressedImageData")) d.bg_save_compressed_image_data = to_int(value_of(line));
    if (has(line, "UsePob")) d.bg_use_pob = to_int(value_of(line));
}
void read_editor_options(Data& d, std::string& line) {  // 00559730
    if (has(line, "EditorScalePivotMode")) d.ed_scale_pivot_mode = to_int(value_of(line));
    if (has(line, "EditorScaleDirectionMode")) d.ed_scale_direction_mode = to_int(value_of(line));
    if (has(line, "EditorMenuPopUpScale")) d.ed_popup_scale = to_int(value_of(line)) != 0;
    if (has(line, "EditorMenuPopUpRotation")) d.ed_popup_rotation = to_double(value_of(line)) != 0.0;
    if (has(line, "EditorMenuPopUpCenter")) d.ed_popup_center = to_int(value_of(line)) != 0;
    if (has(line, "EditorMenuPopUpAnim")) d.ed_popup_anim = to_double(value_of(line)) != 0.0;
    if (has(line, "EditorMenuPopUpExtrusion")) d.ed_popup_extrusion = to_int(value_of(line)) != 0;
    if (has(line, "EditorMenuPopUpProperties")) d.ed_popup_properties = to_int(value_of(line)) != 0;
    if (has(line, "InteractiveMode")) d.ed_interactive_mode = to_int(value_of(line)) != 0;
    if (has(line, "KeepMouseOver")) d.ed_keep_mouse_over = to_int(value_of(line)) != 0;
}
void read_map_server(Data& d, std::string& line) {  // 00559BD0
    if (has(line, "MapServerActive")) d.ms_active = to_int(value_of(line)) != 0;
    if (has(line, "MapServerServerIp")) d.ms_server_ip = value_of(line);
    if (has(line, "MapServerUserName")) d.ms_user_name = value_of(line);
    if (has(line, "MapServerPassword")) d.ms_password = value_of(line);
    if (has(line, "MapServerDefaultProject")) d.ms_default_project = value_of(line);
    if (has(line, "MapServerDefaultImageWidth")) d.ms_default_image_width = to_int(value_of(line));
    if (has(line, "MapServerDefaultImageHeight")) d.ms_default_image_height = static_cast<int>(to_double(value_of(line)));
    if (has(line, "MapServerCacheSize")) d.ms_cache_size = static_cast<int>(to_double(value_of(line)));
    if (has(line, "MapServerCacheActive")) d.ms_cache_active = to_int(value_of(line)) != 0;
    if (has(line, "MapServerDiskCacheFolder")) d.ms_disk_cache_folder = value_of(line);
    if (has(line, "MapServerDiskCacheDaysToKeep")) d.ms_disk_cache_days_to_keep = to_int(value_of(line));
    if (has(line, "MapServerGlobalBlock")) d.ms_global_block = to_int(value_of(line)) != 0;
    if (has(line, "MapAttributionStyle")) d.ma_style = to_int(value_of(line));
    if (has(line, "MapAttributionBold")) d.ma_bold = to_int(value_of(line)) != 0;
    if (has(line, "MapAttributionItalic")) d.ma_italic = to_int(value_of(line)) != 0;
    if (has(line, "MapAttributionFont")) d.ma_font = value_of(line);
}
void read_font_code(Data& d, std::string& line) {  // 0055A300
    const auto v = [&] { return value_of(line); };
    if (has(line, "font_code")) {d.font_code = to_int(v());d.current_font_code = d.font_code;}
    else if (has(line, "default_text_alignment")) d.default_text_alignment = static_cast<int>(to_double(v()));
    else if (has(line, "use_old_IME_editor")) d.use_old_IME = static_cast<int>(to_double(v()));
    else if (has(line, "Use_Fonts_Thread")) d.use_fonts_thread = to_int(v());
    else if (has(line, "Use_ComplexScript_Incoding")) d.use_complex_script_incoding = to_int(v());
    else if (has(line, "Font_Import_Use_Options")) d.font_import_use_options = to_int(v()) != 0;
    else if (has(line, "Font_Import_WhiteLevel")) d.font_white_level = static_cast<float>(to_int(v()));
    else if (has(line, "Font_Import_Texture_Size")) d.font_import_texture_size = to_int(v());
    else if (has(line, "Font_Import_Blur_Level_0")) d.font_import_blur_level[0] = static_cast<float>(to_int(v()));
    else if (has(line, "Font_Import_Blur_Level_1")) d.font_import_blur_level[1] = static_cast<float>(to_int(v()));
    else if (has(line, "Font_Import_Blur_Level_2")) d.font_import_blur_level[2] = static_cast<float>(to_int(v()));
    else if (has(line, "Font_Import_Blur_Level_3")) d.font_import_blur_level[3] = static_cast<float>(to_int(v()));
    else if (has(line, "Font_Texture_Quality")) d.font_texture_quality = to_int(v());
}
void read_scene_defaults(Data& d, std::string& line) {  // 0055A870
    const auto v = [&] { return value_of(line); };
    if (has(line, "alpha_clear_mode")) d.default_alpha_clear_mode = to_int(v());
    else if (has(line, "camera_near")) d.default_near = to_float(v());
    else if (has(line, "camera_far")) d.default_far = to_float(v());
    else if (has(line, "half_height_mode")) d.default_half_height_mode = to_int(v());
    else if (has(line, "flicker_filter")) d.default_flicker_filter = to_int(v());
    else if (has(line, "path_animation_speed")) d.default_path_animation_speed = to_int(v()) != 0;
    else if (has(line, "path_animation_path")) d.default_path_animation_path = to_int(v()) != 0;
    else if (has(line, "targa3200_internal_keyer")) d.default_targa3200_internal_keyer = to_int(v());
    else if (has(line, "targa3200_channel_priority1")) d.default_targa3200_channel_priority[0] = to_float(v());
    else if (has(line, "targa3200_channel_priority2")) d.default_targa3200_channel_priority[1] = to_float(v());
    else if (has(line, "targa3200_channel_priority3")) d.default_targa3200_channel_priority[2] = to_float(v());
    else if (has(line, "targa3200_channel_priority4")) d.default_targa3200_channel_priority[3] = to_float(v());
    else if (has(line, "targa3200_channel_target1")) d.default_targa3200_channel_target[0] = to_int(v());
    else if (has(line, "targa3200_channel_target2")) d.default_targa3200_channel_target[1] = to_int(v());
    else if (has(line, "targa3200_channel_target3")) d.default_targa3200_channel_target[2] = to_int(v());
    else if (has(line, "targa3200_channel_target4")) d.default_targa3200_channel_target[3] = to_int(v());
    else if (has(line, "text_orientation")) d.default_text_orientation = to_int(v());
    else if (has(line, "text_bbox_style")) d.default_text_object_bbox = to_int(v());
    else if (has(line, "default_text_direction")) d.default_text_direction = to_int(v());
    else if (has(line, "default_camera_aspect")) d.default_camera_aspect = to_int(v());
    if (has(line, "default_userAspect")) d.default_user_aspect = to_float(v());
    if (has(line, "Default_animation_style")) d.default_animation_style = to_int(v());
    if (has(line, "default_ringing_filter")) d.default_ringing_filter = to_int(v());
}
void read_render_options(Data& d, std::string& line) {  // 0055B070
    const auto v = [&] { return value_of(line); };
    if (has(line, "renderwindow_fsaa")) d.ro_renderwindow_fsaa = to_int(v());
    else if (has(line, "hardware_samples")) d.ro_aa_hardware_samples = to_int(v());
    else if (has(line, "software_samples")) d.ro_aa_software_samples = to_int(v());
    else if (has(line, "alpha")) d.ro_alpha = to_int(v()) != 0;
    else if (has(line, "mask")) d.ro_mask = to_int(v()) != 0;
    else if (has(line, "rampler_active")) d.ro_rampler_active = to_int(v()) != 0;
    else if (has(line, "rampler_memory")) d.ro_rampler_memory = to_float(v());
    else if (has(line, "onair_resolution")) d.ro_onair_res = v() != "1280x1024";
    else if (has(line, "demo_mode")) d.ro_onair_demo_mode = to_int(v());
    else if (has(line, "full_screen_mode")) d.ro_onair_full_screen_mode = to_int(v());
    else if (has(line, "no_videoout")) d.ro_onair_no_videoout = to_int(v());
    else if (has(line, "line_antialiasing")) d.ro_line_aa = to_int(v());
    else if (has(line, "ecs")) d.ro_ecs = to_int(v());
    else if (has(line, "force_sleep")) d.ro_force_sleep = to_int(v());
    else if (has(line, "keep_editing_aspect")) d.ro_keep_editing_aspect = to_int(v());
    else if (has(line, "use_displaylist")) d.ro_use_displaylist = to_int(v());
    else if (has(line, "use_shaders")) d.ro_use_shaders = to_int(v());
    else if (has(line, "renderoption_use_chromakey")) d.ro_use_chromakey = to_int(v());
    else if (has(line, "chromakey_red_factor")) d.chromakey_params[0] = to_float(v());
    else if (has(line, "chromakey_green_factor")) d.chromakey_params[1] = to_float(v());
    else if (has(line, "chromakey_blue_factor")) d.chromakey_params[2] = to_float(v());
    else if (has(line, "chromakey_scale")) d.chromakey_params[3] = to_float(v());
    else if (has(line, "chromakey_bias")) d.chromakey_params[4] = to_float(v());
    else if (has(line, "chromakey_post_scale")) d.chromakey_params[5] = to_float(v());
    else if (has(line, "chromakey_post_bias")) d.chromakey_params[6] = to_float(v());
    else if (has(line, "renderwindow_state")) d.ro_renderwindow_state = to_int(v());
    else if (has(line, "preshaped_key")) d.ro_preshaped_key = to_int(v());
    else if (has(line, "dynamic_image")) d.ro_dynamic_image_type = to_int(v());
    else if (has(line, "auto_key_mode")) d.ro_auto_key_mode = to_int(v());
    else if (has(line, "rgb_to_yuv")) {
        if (d.ro_rgb2yuv_changed) return;
        d.ro_rgb2yuv_new = to_int(v());
        d.ro_rgb2yuv = d.ro_rgb2yuv_new;
    }
    else if (has(line, "aa")) d.ro_aa = to_int(v());
    else if (has(line, "hq_anamorphic")) d.ro_hq_anamorphic = to_int(v()) != 0;
    else if (has(line, "use_nv_frame_counter")) d.ro_use_nv_frame_counter = to_int(v()) != 0;
    else if (has(line, "force_nv_pb_output")) d.ro_force_nvpb = to_int(v()) != 0;
}
void read_file_compression(Data& d, std::string& line) {  // 0055BE50
    const auto v = [&] { return to_int(value_of(line)); };
    if (has(line, "Scenes")) d.scene_compress = v();
    else if (has(line, "Geometries")) d.geom_compress = v();
    else if (has(line, "Fonts")) d.font_compress = v();
    else if (has(line, "Images")) d.image_compress = v();
    else if (has(line, "Archives")) d.archive_compress = v();
    else if (has(line, "Materials")) d.material_compress = v();
}
void read_clock_formats(Data& d, std::string& line) {  // 0055C0E0
    const auto at = line.find("Clock-format");
    if (at == std::string::npos) return;
    // OTC_String::between(at + 11, at + 14) = SubstringBetween 006B9B00: the characters at + 12 .. at + 13
    const auto start = std::min(at + 12, line.size());
    const auto stop = std::max(std::min(at + 14, line.size()), start);
    const auto n = static_cast<unsigned>(std::atoi(trim(line.substr(start, stop - start)).c_str()) - 1);
    if (n <= 19) d.clock_format[n] = value_of(line);
}
void read_video(Data& d, std::string& line) {  // 005757E0
    if (has(line, "output_system")) {d.set_output(line, d.desktop_width, d.desktop_height);return;}
    const auto at = line.find("input_system");
    if (at != std::string::npos) {
        const int c = at + 12 < line.size() ? line[at + 12] - '0' : -48;
        if (c < 1 || c > 4) {
            for (int i = 0; i < 4; ++i) d.set_input(i, line);
        } else {
            d.set_input(c - 1, line);
        }
        return;
    }
    if (has(line, "output_aspect")) d.VID_output_aspect = to_float(value_of(line));
    else if (has(line, "output_format")) d.VID_output_format = value_of(line) != "RGB";
    else if (has(line, "command_edit")) d.VID_command_edit = value_of(line);
    else if (has(line, "command_onair")) d.VID_command_onair = value_of(line);
}
void read_matrox(Data& d, std::string& line) {  // 0055DBB0: every rule is an independent test, in the engine's order (the table is generated from the decompile)
    for (const auto& rule : kMatroxRead) {
        if (!has(line, rule.tested)) continue;
        auto* value = d.find_matrox(rule.assigned);
        if (!value) continue;
        const auto text = value_of(line);
        switch (rule.conv) {
            case 'B': value->number = to_int(text) != 0; break;
            case 'b': value->number = to_double(text) != 0.0; break;
            case 'I': case 'U': value->number = to_int(text); break;
            case 'F': value->number = to_double(text); break;
            case 'O': {  // DVConfigAliasOverLay(const std::string&) 0055C930: five comma separated integers
                std::vector<int> n;
                std::size_t pos = text.find_first_not_of(',');
                while (pos != std::string::npos && n.size() < 5) {
                    const auto end = text.find(',', pos);
                    n.push_back(std::atoi(text.substr(pos, end == std::string::npos ? std::string::npos : end - pos).c_str()));
                    pos = end == std::string::npos ? end : text.find_first_not_of(',', end);
                }
                n.resize(5, 0);
                value->enable = n[0] != 0; value->left = n[1]; value->top = n[2]; value->right = n[3]; value->bottom = n[4];
                break;
            }
            default: break;
        }
    }
}

struct Section { const char* name; Reader reader; };
// cfgSections at 00AC34D0 (the names) with the readers the constructor installs (00575A90)
const Section kSections[] = {
    {"SECTION GLX-RENDER-WINDOW", read_nothing}, {"SECTION CAMERA", read_camera}, {"SECTION MULTICAMERA", read_multicamera}, {"SECTION VIDEO", read_video},
    {"SECTION GUI-IMAGE-IMPORT", read_combine}, {"SECTION COMMUNICATION", read_communication}, {"SECTION GUI-OUTPUT", read_gui_output}, {"SECTION ARCHIVE", read_archive},
    {"SECTION IMPORT", read_import}, {"SECTION DEVICE", read_device}, {"SECTION SCREEN_LAYOUT", read_screen_layout}, {"SECTION SUGGESTION", read_suggestion},
    {"SECTION 3DIMPORT_OPTIONS", read_3dimport}, {"SECTION SAFE_AREA", read_safe_area}, {"SECTION TITLE_AREA", read_title_area}, {"SECTION FONT_CODE", read_font_code},
    {"SECTION SCENE_DEFAULTS", read_scene_defaults}, {"SECTION RENDER_OPTIONS", read_render_options}, {"SECTION FILE_COMPRESSION", read_file_compression},
    {"SECTION CLOCK_FORMATS", read_clock_formats}, {"SECTION IMAGE_CONV", read_image_conv}, {"SECTION DATA_ROOT_DIRECTORY", read_data_root}, {"SECTION SENSOR", read_sensor},
    {"SECTION GENLOCK", read_genlock}, {"SECTION FTP_DEFAULT", read_ftp_default}, {"SECTION TARGA3200", read_targa3200}, {"SECTION CGP", read_cgp},
    {"SECTION AUDIO", read_audio}, {"SECTION BACKGROUND_LOADER", read_background_loader}, {"SECTION EDITOR_OPTIONS", read_editor_options},
    {"SECTION MAP_SERVER", read_map_server}, {"SECTION MATROX_CONFIG", read_matrox},
};

}  // namespace

// Load 0055C200
void load_text(Data& data, const std::string& raw) {
    // fopen "r": CRLF becomes LF and a Ctrl-Z ends the text
    std::string text;
    text.reserve(raw.size());
    for (std::size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\x1a') break;
        if (raw[i] == '\r' && i + 1 < raw.size() && raw[i + 1] == '\n') continue;
        text.push_back(raw[i]);
    }
    int current = -1;
    std::size_t pos = 0;
    while (pos < text.size()) {
        // fgets(buffer, 255): at most 254 characters, through the newline
        std::size_t end = pos;
        while (end < text.size() && end - pos < 254) {
            if (text[end++] == '\n') break;
        }
        std::string line = text.substr(pos, end - pos);
        pos = end;
        std::size_t i = 0;
        while (i < line.size() && line[i] == ' ') ++i;
        if (i >= line.size() || line[i] == '#') continue;  // empty or a comment
        const auto hash = line.find('#', i);
        if (hash != std::string::npos) {
            line[hash] = ' ';
            line.resize(hash + 1);
        }
        bool matched = false;
        if (has(line, "SECTION ")) {
            for (std::size_t s = 0; s < std::size(kSections); ++s) {
                if (has(line, kSections[s].name)) {
                    kSections[s].reader(data, line);
                    current = static_cast<int>(s);
                    matched = true;
                    break;
                }
            }
        }
        if (!matched && current >= 0) kSections[current].reader(data, line);
    }
    if (data.ro_dynamic_image_type == 1) data.ro_dynamic_image_type = 2;
    if (data.O3D_obj_shading_angle == 0.0f && data.O3D_dxf_shading_angle == 0.0f && data.O3D_3ds_shading_angle == 0.0f) {
        data.O3D_obj_unify = 1; data.O3D_obj_recalc_face = 0; data.O3D_obj_shading_angle = 60;
        data.O3D_dxf_unify = 1; data.O3D_dxf_recalc_face = 1; data.O3D_dxf_shading_angle = 60;
        data.O3D_3ds_unify = 1; data.O3D_3ds_recalc_face = 1; data.O3D_3ds_shading_angle = 60;
        data.O3D_xsi_classic_scaling = 0; data.O3D_xsi_enable_animations = 1;
    }
}

bool load(Data& data, const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) return false;
    std::ostringstream all;
    all << in.rdbuf();
    load_text(data, all.str());
    return true;
}

std::optional<double> output_field_rate(const std::filesystem::path& viz_cfg) {
    Data data;
    if (!load(data, viz_cfg)) return std::nullopt;
    // A file without output_system keeps the constructor's Set_Output("PAL DIGITAL"): 0.02 s.
    if (!(data.VID_refresh_rate > 0.0f && data.VID_refresh_rate < 1.0f)) return std::nullopt;
    return 1.0 / static_cast<double>(data.VID_refresh_rate);
}

// ---- Save 00563F90 ------------------------------------------------------------------------------------------------------------------------------------
namespace {
struct Writer {
    std::string out;
    void headline(const char* s) { out += "############################\n"; out += s; out += "\n############################\n"; }
    void blank() { out += "\n"; }
    void comment(const char* s) { out += s; out += "\n"; }
    template <class T> void line(const std::string& key, const T& value) {  // WriteLine<T>: "key = value" through an ostringstream, then endl
        std::ostringstream oss;
        oss << key << " = " << value << std::endl;
        out += oss.str();
    }
    void line_bool(const std::string& key, bool value) { line(key, static_cast<int>(value)); }
    void line_idx(const std::string& a, int idx, const std::string& b, const std::string& value) {  // WriteLine(fmt1, idx, fmt2, value)
        std::ostringstream oss;
        oss << a << idx << b << " = " << value << std::endl;
        out += oss.str();
    }
    template <class T> void line_idx_num(const std::string& a, int idx, const std::string& b, const T& value) {
        std::ostringstream oss;
        oss << a << idx << b << " = " << value << std::endl;
        out += oss.str();
    }
};
}  // namespace

std::string save_text(const Data& d) {
    Writer w;
    w.out += "#########################################################\n";
    w.out += "#             VIZ 2.8 CONFIGURATION FILE\n";
    w.out += "#########################################################\n#\n";
    w.out += "# Note: this file is auto-generated and not intended\n";
    w.out += "#       to be modified directly by the user. \n";
    w.out += "#       Configuration settings should always be\n";
    w.out += "#       made via the graphical user interface\n\n\n";
    w.headline("SECTION CAMERA");
    w.line("VS_active", d.VS_active);
    w.line("io_command", d.camera_io_command);
    w.line("studio", d.camera_studio);
    w.line("setup", d.camera_setup);
    w.line("default_onair_camera", d.default_onair_camera);
    w.line("SpaceBallMode", d.m_iSpaceBallMode);
    w.line("SpaceBallObject", d.m_iSpaceBallObject);
    w.line("SpaceBallButtonMode", d.spaceball_button_mode);
    for (int i = 0; i < 13; ++i) w.line_idx_num("SpaceBallButton", i + 1, "", d.spaceball_button[static_cast<std::size_t>(i)]);
    w.blank();
    w.headline("SECTION SENSOR");
    w.line("sensor-arenaname", d.sensor_arenaname);
    {
        // WriteLine<void *> 00562C40: " = 0x", std::hex, the integer. The unit's own files spell the digits in capitals (0x3C960000): the CRT of the engine's
        // build prints %X for std::hex, libstdc++ prints %x, hence std::uppercase here
        std::ostringstream oss;
        oss << "sensor-arenaaddress = 0x" << std::hex << std::uppercase << static_cast<unsigned>(d.sensor_arenaaddress) << std::endl;
        w.out += oss.str();
    }
    for (int i = 0; i < 10; ++i) {
        w.line_idx("sensor", i + 1, "-name", d.sensor_name[static_cast<std::size_t>(i)]);
        w.line_idx("sensor", i + 1, "-command", d.sensor_command[static_cast<std::size_t>(i)]);
        w.blank();
    }
    w.headline("SECTION MULTICAMERA");
    w.line("state", d.MCM_state == 1 ? "ACTIVE" : "INACTIVE");
    w.line("type", d.MCM_type == 0 ? "PARALLEL" : "SOCKET");
    w.line("host_id", d.MCM_host_id + 1);
    w.line("multicast_address", d.MCM_multicast_address);
    w.line("multicast_service", d.MCM_multicast_service);
    w.blank();
    w.headline("SECTION COMMUNICATION");
    w.line("service", d.servicename);
    w.line("MulticastIp", d.multicast_ip);
    w.line("EnableUdpAndMulticast", d.enable_udp_multicast);
    w.line("UdpPort", d.udp_port);
    w.blank();
    w.headline("SECTION GUI-OUTPUT");
    if (d.GUI_output_channel == -9999) w.line("channel", "SCREEN"); else w.line("channel", d.GUI_output_channel);
    w.blank();
    w.headline("SECTION GUI-IMAGE-IMPORT");
    for (int i = 0; i < 9; ++i) {
        w.line_idx("combine", i + 1, "-rgb", d.combine_rgb[static_cast<std::size_t>(i)]);
        w.line_idx("combine", i + 1, "-alpha", d.combine_alpha[static_cast<std::size_t>(i)]);
        w.blank();
    }
    w.headline("SECTION IMAGE_CONV");
    for (int i = 0; i < 9; ++i) w.line_idx("image_conv", i + 1, "-replace", d.image_conv_replace[static_cast<std::size_t>(i)]);
    w.blank();
    for (int i = 0; i < 9; ++i) w.line_idx("image_conv", i + 1, "-with", d.image_conv_with[static_cast<std::size_t>(i)]);
    w.headline("SECTION GLX-RENDER-WINDOW");
    w.blank();
    w.headline("SECTION VIDEO");
    if (d.VID_output_system == VideoSystem::UserDefined) {
        char buffer[160];
        std::snprintf(buffer, sizeof buffer, "USER_DEFINED %d %d %f %d %d %d %d", d.VID_output_size_x, d.VID_output_size_y, 1.0 / static_cast<double>(d.VID_refresh_rate),
                      d.VID_output_pos_x, d.VID_output_pos_y, d.VID_output_pos_style, d.VID_editor_locked_to_output_size);
        w.line("output_system", std::string(buffer));
    } else {
        w.line("output_system", video_system_name(d.VID_output_system));
    }
    {
        char buffer[64];
        std::snprintf(buffer, sizeof buffer, "output_aspect = %f\n", static_cast<double>(d.VID_output_aspect));
        w.out += buffer;
    }
    w.line("output_format", d.VID_output_format != 0 ? "RGBA" : "RGB");
    for (int i = 0; i < 4; ++i) {
        const char* name = "INACTIVE";
        switch (d.VID_input_system[static_cast<std::size_t>(i)]) {
            case VideoSystem::Comp480I5994: case VideoSystem::Comp576I5000: case VideoSystem::Sdi480I5994: case VideoSystem::Sdi576I5000: name = "SDi"; break;
            case VideoSystem::Sdi720P5994: case VideoSystem::Sdi720P6000: case VideoSystem::Sdi720P5000: name = "HD720p"; break;
            case VideoSystem::Sdi1080I5000: case VideoSystem::Sdi1080I5994: case VideoSystem::Sdi1080I6000: name = "HD1080i"; break;
            case VideoSystem::Sdi1080P2997: name = "1080P_2997_SMPTE274"; break;
            default: break;
        }
        w.line_idx("input_system", i + 1, "", std::string(name));
    }
    w.blank();
    w.line("command_edit", d.VID_command_edit);
    w.line("command_onair", d.VID_command_onair);
    w.blank();
    w.headline("SECTION DEVICE");
    for (int i = 0; i < 10; ++i) w.line_idx("name", i + 1, "", d.DEVICE_file_name[static_cast<std::size_t>(i)]);
    w.blank();
    w.headline("SECTION ARCHIVE");
    for (int i = 0; i < 5; ++i) {
        w.line_idx("archive", i + 1, "-alias", d.archive_alias[static_cast<std::size_t>(i)]);
        w.line_idx("archive", i + 1, "-path", d.archive_path[static_cast<std::size_t>(i)]);
        w.blank();
    }
    w.headline("SECTION DATA_ROOT_DIRECTORY");
    w.line("data_root_directory", d.data_root_directory);
    w.blank();
    w.headline("SECTION TARGA3200");
    w.line("clip_data_directory", d.targa3200_clip_data_directory);
    w.line("Delay", d.targa3200_delay);
    w.line("Ringbuffer-Size", d.targa3200_ringbuffer_size);
    w.line_bool("Ringbuffer-Enabled", d.targa3200_ringbuffer_enabled);
    w.line_bool("favc", d.targa3200_favc);
    w.line("fav_field_dominance", d.targa3200_favc_field_dominance);
    w.line_bool("audio_input1", d.targa3200_audio_input1);
    w.line_bool("audio_input2", d.targa3200_audio_input2);
    w.line("audio_delay_input1", d.targa3200_audio_delay_input1);
    w.line("audio_delay_input2", d.targa3200_audio_delay_input2);
    w.line("codec1_format", d.targa3200_codec1_format == 2 ? "MPEG" : "DV");
    w.line("codec2_format", d.targa3200_codec2_format == 2 ? "MPEG" : "DV");
    w.blank();
    w.headline("SECTION CGP");
    w.line("clip_data_directory", d.cgp_clip_data_directory);
    w.line("chromakey_mode", d.cgp_chromakey_mode);
    w.blank();
    w.headline("SECTION AUDIO");
    w.line("active", d.audio_active);
    w.line("clip_data_directory", d.audio_clip_data_directory);
    w.line("device", d.audio_device);
    w.line("delay", d.audio_delay);
    w.blank();
    w.headline("SECTION EDITOR_OPTIONS");
    w.line("EditorScalePivotMode", d.ed_scale_pivot_mode);
    w.line("EditorScaleDirectionMode", d.ed_scale_direction_mode);
    w.line_bool("EditorMenuPopUpScale", d.ed_popup_scale);
    w.line_bool("EditorMenuPopUpRotation", d.ed_popup_rotation);
    w.line_bool("EditorMenuPopUpCenter", d.ed_popup_center);
    w.line_bool("EditorMenuPopUpAnim", d.ed_popup_anim);
    w.line_bool("EditorMenuPopUpExtrusion", d.ed_popup_extrusion);
    w.line_bool("EditorMenuPopUpProperties", d.ed_popup_properties);
    w.line_bool("InteractiveMode", d.ed_interactive_mode);
    w.line_bool("KeepMouseOver", d.ed_keep_mouse_over);
    w.blank();
    w.headline("SECTION MAP_SERVER");
    w.line_bool("MapServerActive", d.ms_active);
    w.line("MapServerServerIp", d.ms_server_ip);
    w.line("MapServerUserName", d.ms_user_name);
    w.line("MapServerPassword", d.ms_password);
    w.line("MapServerDefaultProject", d.ms_default_project);
    w.line("MapServerDefaultImageWidth", d.ms_default_image_width);
    w.line("MapServerDefaultImageHeight", d.ms_default_image_height);
    w.line_bool("MapServerCacheActive", d.ms_cache_active);
    w.line("MapServerCacheSize", d.ms_cache_size);
    w.line("MapServerDiskCacheFolder", d.ms_disk_cache_folder);
    w.line("MapServerDiskCacheDaysToKeep", d.ms_disk_cache_days_to_keep);
    w.line_bool("MapServerGlobalBlock", d.ms_global_block);
    w.line("MapAttributionStyle", d.ma_style);
    w.line_bool("MapAttributionBold", d.ma_bold);
    w.line_bool("MapAttributionItalic", d.ma_italic);
    w.line("MapAttributionFont", d.ma_font);
    w.blank();
    w.headline("SECTION BACKGROUND_LOADER");
    w.line("ThreadPriority", d.bg_thread_priority);
    w.line("DefinitionLatency", static_cast<float>(d.bg_definition_latency));
    w.line("AllowSceneCloseDuringBL", d.bg_allow_scene_close);
    w.line("AutoSaveLogFile_Every_Num_Hours", d.bg_auto_save_log_file);
    w.line("AutoLoadObjects", d.bg_auto_load_objects);
    w.line("LogLevelNoConsole", d.bg_log_level_no_console);
    w.line("FillStarBuffer", d.bg_fill_star_buffer);
    w.line("LogPrintTimeInMs", d.bg_log_print_time_ms);
    w.line("FrameThresholdInMS", d.bg_frame_threshold_ms);
    w.line("UseLowFragmentationHeap", d.bg_use_low_fragmentation_heap);
    w.line("UsePob", d.bg_use_pob);
    w.blank();
    w.headline("SECTION IMPORT");
    for (int i = 0; i < 5; ++i) {
        w.line_idx("import", i + 1, "-alias", d.import_alias[static_cast<std::size_t>(i)]);
        w.line_idx("import", i + 1, "-path", d.import_path[static_cast<std::size_t>(i)]);
        w.blank();
    }
    w.line("import-default", d.import_default);
    w.blank();
    w.headline("SECTION SCREEN_LAYOUT");
    for (int i = 0; i < 5; ++i) {
        const auto& l = d.screen_layout[static_cast<std::size_t>(i)];
        const int n = i + 1;
        w.line_idx("Name", n, "", l.name);
        w.line_idx_num("Screen", n, "-width", l.total_size_x);
        w.line_idx_num("Screen", n, "-height", l.total_size_y);
        w.line_idx_num("Renderer", n, "-pos_x", l.renderer_pos_x);
        w.line_idx_num("Renderer", n, "-pos_y", l.renderer_pos_y);
        w.line_idx_num("Camera", n, "-pos_x", l.camera_pos_x);
        w.line_idx_num("Camera", n, "-pos_y", l.camera_pos_y);
        w.line_idx_num("Camera", n, "-width", l.camera_size_x);
        w.line_idx_num("Camera", n, "-height", l.camera_size_y);
        w.line_idx_num("Camera", n, "-pan", l.camera_pan);
        w.line_idx_num("Camera", n, "-tilt", l.camera_tilt);
        w.line_idx_num("Vision", n, "-main-screen_x", l.main_screen_x);
        w.line_idx_num("Vision", n, "-main-screen_y", l.main_screen_y);
        w.line_idx_num("Vision", n, "-main-left_dist", l.main_left);
        w.line_idx_num("Vision", n, "-main-right_dist", l.main_right);
        w.line_idx_num("Vision", n, "-curr-screen_x", l.curr_screen_x);
        w.line_idx_num("Vision", n, "-curr-screen_y", l.curr_screen_y);
        w.line_idx_num("Vision", n, "-curr-left_dist", l.curr_left);
        w.line_idx_num("Vision", n, "-curr-right_dist", l.curr_right);
        w.line_idx_num("Vision", n, "-eyepoint_h", l.eyepoint_h);
        w.line_idx_num("Vision", n, "-type", l.type);
        w.line_idx_num("Vision", n, "-fovx", l.fovx);
        w.line_idx_num("Vision", n, "-fovy", l.fovy);
        w.line_idx_num("Vision", n, "-rot_offset", l.rot_offset);
        w.line_idx_num("Vision", n, "-rot_left", l.rot_left);
        w.line_idx_num("Vision", n, "-rot_right", l.rot_right);
        w.blank();
    }
    w.headline("SECTION SUGGESTION");
    w.line("name", d.SUGG_name);
    w.line("company", d.SUGG_company);
    w.line("email", d.SUGG_email);
    {
        std::string all;
        for (const auto& a : d.SUGG_attachments) all += a + " ";
        w.line("attachments", all);
    }
    w.line("recipients", d.SUGG_recipients);
    w.blank();
    w.headline("SECTION 3DIMPORT_OPTIONS");
    w.line("obj_unify", d.O3D_obj_unify);
    w.line("obj_recalc_face", d.O3D_obj_recalc_face);
    w.line("obj_shading_angle", d.O3D_obj_shading_angle);
    w.blank();
    w.line("dxf_unify", d.O3D_dxf_unify);
    w.line("dxf_recalc_face", d.O3D_dxf_recalc_face);
    w.line("dxf_shading_angle", d.O3D_dxf_shading_angle);
    w.blank();
    w.line("3ds_unify", d.O3D_3ds_unify);
    w.line("3ds_recalc_face", d.O3D_3ds_recalc_face);
    w.line("3ds_shading_angle", d.O3D_3ds_shading_angle);
    w.blank();
    w.line("xsi_classic_scaling", d.O3D_xsi_classic_scaling);
    w.line("xsi_enable_animations", d.O3D_xsi_enable_animations);
    w.blank();
    w.headline("SECTION SAFE_AREA");
    w.line("safe_area", d.safe_area_size);
    w.blank();
    w.headline("SECTION TITLE_AREA");
    w.line("title_area", d.title_area_size);
    w.blank();
    w.headline("SECTION FONT_CODE");
    w.line("font_code", d.font_code);
    w.line("default_text_alignment", d.default_text_alignment);
    w.line("use_old_IME_editor", d.use_old_IME);
    w.line("Use_Fonts_Thread", d.use_fonts_thread);
    w.line("Use_ComplexScript_Incoding", d.use_complex_script_incoding);
    w.line_bool("Font_Import_Use_Options", d.font_import_use_options);
    w.line("Font_Import_Texture_Size", d.font_import_texture_size);
    w.line("Font_Import_WhiteLevel", d.font_white_level);
    w.line("Font_Texture_Quality", d.font_texture_quality);
    for (int i = 0; i < 4; ++i) w.line_idx_num("Font_Import_Blur_Level_", i, "", d.font_import_blur_level[static_cast<std::size_t>(i)]);
    w.blank();
    w.headline("SECTION SCENE_DEFAULTS");
    w.line("alpha_clear_mode", d.default_alpha_clear_mode);
    w.line("camera_near", d.default_near);
    w.line("camera_far", d.default_far);
    w.line("half_height_mode", d.default_half_height_mode);
    w.line("flicker_filter", d.default_flicker_filter);
    w.line_bool("path_animation_speed", d.default_path_animation_speed);
    w.line_bool("path_animation_path", d.default_path_animation_path);
    w.line("targa3200_internal_keyer", d.default_targa3200_internal_keyer);
    for (int i = 0; i < 4; ++i) w.line("targa3200_channel_priority" + std::to_string(i + 1), d.default_targa3200_channel_priority[static_cast<std::size_t>(i)]);
    for (int i = 0; i < 4; ++i) w.line("targa3200_channel_target" + std::to_string(i + 1), d.default_targa3200_channel_target[static_cast<std::size_t>(i)]);
    w.line("text_orientation", d.default_text_orientation);
    w.line("text_bbox_style", d.default_text_object_bbox);
    w.line("default_text_direction", d.default_text_direction);
    w.line("default_camera_aspect", d.default_camera_aspect);
    w.line("default_userAspect", d.default_user_aspect);
    w.line("Default_animation_style", d.default_animation_style);
    w.line("default_ringing_filter", d.default_ringing_filter);
    w.blank();
    w.headline("SECTION RENDER_OPTIONS");
    w.line("aa", d.ro_aa);
    w.line("hardware_samples", d.ro_aa_hardware_samples);
    w.line("software_samples", d.ro_aa_software_samples);
    w.line_bool("alpha", d.ro_alpha);
    w.line_bool("mask", d.ro_mask);
    w.line_bool("rampler_active", d.ro_rampler_active);
    w.line("rampler_memory", d.ro_rampler_memory);
    w.line("onair_resolution", d.ro_onair_res != 0 ? "800x600" : "1280x1024");
    w.line("onair_demo_mode", d.ro_onair_demo_mode);
    w.line("full_screen_mode", d.ro_onair_full_screen_mode);
    w.line("onair_no_videoout", d.ro_onair_no_videoout);
    w.line("line_antialiasing", d.ro_line_aa);
    w.line("ecs", d.ro_ecs);
    w.line("force_sleep", d.ro_force_sleep);
    w.line("keep_editing_aspect", d.ro_keep_editing_aspect);
    w.line("use_displaylist", d.ro_use_displaylist);
    w.line("use_shaders", d.ro_use_shaders);
    w.line("renderoption_use_chromakey", d.ro_use_chromakey);
    static const char* const chroma[] = {"chromakey_red_factor", "chromakey_green_factor", "chromakey_blue_factor", "chromakey_scale", "chromakey_bias", "chromakey_post_scale",
                                         "chromakey_post_bias"};
    for (std::size_t i = 0; i < 7; ++i) w.line(chroma[i], d.chromakey_params[i]);
    w.line("renderwindow_state", d.ro_renderwindow_state);
    w.line("preshaped_key", d.ro_preshaped_key);
    w.line("dynamic_image", d.ro_dynamic_image_type);
    w.line("auto_key_mode", d.ro_auto_key_mode);
    w.comment("# rgb_to_yuv: 0=Shader, 1=Matrox");
    w.line("rgb_to_yuv", d.ro_rgb2yuv_new);
    w.comment("# full screen antialiasing 0..none, 1..4x, 2..8x, 3..16x");
    w.line("renderwindow_fsaa", d.ro_renderwindow_fsaa);
    w.line_bool("hq_anamorphic", d.ro_hq_anamorphic);
    w.line("use_nv_frame_counter", static_cast<int>(d.ro_use_nv_frame_counter));
    w.line("force_nv_pb_output", static_cast<int>(d.ro_force_nvpb));
    w.blank();
    w.headline("SECTION FILE_COMPRESSION");
    w.line("Scenes", d.scene_compress);
    w.line("Geometries", d.geom_compress);
    w.line("Fonts", d.font_compress);
    w.line("Images", d.image_compress);
    w.line("Archives", d.archive_compress);
    w.line("Materials", d.material_compress);
    w.blank();
    w.headline("SECTION CLOCK_FORMATS");
    for (int i = 0; i < 20; ++i) w.line_idx("Clock-format", i + 1, "", d.clock_format[static_cast<std::size_t>(i)]);
    w.blank();
    w.headline("SECTION GENLOCK");
    w.line("Genlock", d.video_output_genlock);
    w.line("H-Phase", d.video_output_h_phase);
    w.line("V-Phase", d.video_output_v_phase);
    w.line("Quadro-Fx-4000-SDI-Output-Active", d.video_output_qfx4k_sdi_active);
    w.blank();
    w.headline("SECTION FTP_DEFAULT");
    for (int i = 0; i < 5; ++i) {
        w.line_idx("default", i + 1, "-name", d.ftp_default_name[static_cast<std::size_t>(i)]);
        w.line_idx("default", i + 1, "-user", d.ftp_default_user[static_cast<std::size_t>(i)]);
        w.line_idx("default", i + 1, "-pass", d.ftp_default_pass[static_cast<std::size_t>(i)]);
        w.line_idx("default", i + 1, "-url", d.ftp_default_url[static_cast<std::size_t>(i)]);
        w.blank();
    }
    // SaveMatroxConfig 00563490
    std::size_t next_value = 0;
    for (const auto& item : kMatroxSave) {
        switch (item.op) {
            case 'H': w.headline(item.text); break;
            case 'N': w.blank(); break;
            case 'C': w.comment(item.text); break;
            case 'V': {
                const auto& v = d.matrox[next_value++];
                switch (v.kind) {
                    case MatroxValue::Kind::Bool: w.line(v.name, static_cast<int>(v.number != 0)); break;
                    case MatroxValue::Kind::Int: w.line(v.name, static_cast<int>(v.number)); break;
                    case MatroxValue::Kind::Long: w.line(v.name, static_cast<long>(v.number)); break;
                    case MatroxValue::Kind::UInt: w.line(v.name, static_cast<unsigned>(v.number)); break;
                    case MatroxValue::Kind::ULong: w.line(v.name, static_cast<unsigned long>(v.number)); break;
                    case MatroxValue::Kind::Double: w.line(v.name, v.number); break;
                    case MatroxValue::Kind::Overlay: {  // DVConfigAliasOverLay::print 0055D3E0: Enable,Top,Left,Right,Bottom
                        std::ostringstream oss;
                        oss << v.name << " = " << static_cast<int>(v.enable) << "," << v.top << "," << v.left << "," << v.right << "," << v.bottom << std::endl;
                        w.out += oss.str();
                        break;
                    }
                }
                break;
            }
            default: break;
        }
    }
    return w.out;
}

bool save(const Data& data, const std::filesystem::path& file) {
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    // fopen "w" on Windows: every '\n' becomes "\r\n" (the units' VIZ.cfg files are CRLF)
    std::string text;
    for (const char c : save_text(data)) {
        if (c == '\n') text.push_back('\r');
        text.push_back(c);
    }
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    return static_cast<bool>(out);
}

}  // namespace videlicet::cfg
