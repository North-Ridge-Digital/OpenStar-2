#include "videlicet/gui_config.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>

namespace videlicet::runtime {
namespace {
struct Entry {
    std::string_view key_a, key_b;  // the two spellings Set_Output searches for (substring of the upper-cased line)
    std::string_view token;         // the spelling of `VIDEO OUTPUT GET` (the engine's enum names)
    int width, height;
    float period;
    bool interlaced;
};
// Order and values of Set_Output 005661C0 (the engine tests with OTC_String::index in this order, so "720P_5994" never reaches
// "HDTV PROGRESSIVE"'s later entries). Periods are the float constants of the decompile.
constexpr Entry table[] = {
    {"PAL ANALOG", "COMP_576I_5000", "COMP_576I_5000", 768, 576, 0.02f, true},
    {"NTSC ANALOG", "COMP_480I_5994", "COMP_480I_5994", 640, 486, 0.016683349f, true},
    {"PAL DIGITAL", "576I_5000_SMPTE259_PAL", "576I_5000_SMPTE259_PAL", 720, 576, 0.02f, true},
    {"NTSC DIGITAL", "480I_5994_SMPTE259_NTSC", "480I_5994_SMPTE259_NTSC", 720, 486, 0.016683349f, true},
    {"HDTV PROGRESSIVE", "720P_5994_SMPTE296", "720P_5994_SMPTE296", 1280, 720, 0.016683349f, false},
    {"720P_6000_SMPTE296", "720P_6000_SMPTE296", "720P_6000_SMPTE296", 1280, 720, 0.016666668f, false},
    {"720P_5000_SMPTE296", "720P_5000_SMPTE296", "720P_5000_SMPTE296", 1280, 720, 0.02f, false},
    {"720P_3000_SMPTE296", "720P_3000_SMPTE296", "720P_3000_SMPTE296", 1280, 720, 0.033333335f, false},
    {"720P_2997_SMPTE296", "720P_2997_SMPTE296", "720P_2997_SMPTE296", 1280, 720, 0.033366699f, false},
    {"720P_2500_SMPTE296", "720P_2500_SMPTE296", "720P_2500_SMPTE296", 1280, 720, 0.039999999f, false},
    {"720P_2400_SMPTE296", "720P_2400_SMPTE296", "720P_2400_SMPTE296", 1280, 720, 0.041666668f, false},
    {"720P_2398_SMPTE296", "720P_2398_SMPTE296", "720P_2398_SMPTE296", 1280, 720, 0.041701417f, false},
    {"1035I_5994_SMPTE260", "1035I_5994_SMPTE260", "1035I_5994_SMPTE260", 1920, 1035, 0.016683349f, true},
    {"1035I_6000_SMPTE260", "1035I_6000_SMPTE260", "1035I_6000_SMPTE260", 1920, 1035, 0.016666668f, true},
    {"1080I_5000_SMPTE295", "1080I_5000_SMPTE295", "1080I_5000_SMPTE295", 1920, 1080, 0.02f, true},
    {"1080I_5000_SMPTE274", "1080I_5000_SMPTE274", "1080I_5000_SMPTE274", 1920, 1080, 0.02f, true},
    {"HDTV INTERLACED", "1080I_5994_SMPTE274", "1080I_5994_SMPTE274", 1920, 1080, 0.016683349f, true},
    {"1080I_6000_SMPTE274", "1080I_6000_SMPTE274", "1080I_6000_SMPTE274", 1920, 1080, 0.016666668f, true},
    {"1080PSF_23976_SMPTE274", "1080PSF_23976_SMPTE274", "1080PSF_23976_SMPTE274", 1920, 1080, 0.041708376f, false},
    {"1080PSF_2400_SMPTE274", "1080PSF_2400_SMPTE274", "1080PSF_2400_SMPTE274", 1920, 1080, 0.041666668f, false},
    {"1080PSF_2500_SMPTE274", "1080PSF_2500_SMPTE274", "1080PSF_2500_SMPTE274", 1920, 1080, 0.039999999f, false},
    {"1080P_23976_SMPTE274", "1080P_23976_SMPTE274", "1080P_23976_SMPTE274", 1920, 1080, 0.041708376f, false},
    {"1080P_2400_SMPTE274", "1080P_2400_SMPTE274", "1080P_2400_SMPTE274", 1920, 1080, 0.041666668f, false},
    {"1080P_2500_SMPTE274", "1080P_2500_SMPTE274", "1080P_2500_SMPTE274", 1920, 1080, 0.039999999f, false},
    {"1080P_2997_SMPTE274", "1080P_2997_SMPTE274", "1080P_2997_SMPTE274", 1920, 1080, 0.033366699f, false},
    {"1080P_3000_SMPTE274", "1080P_3000_SMPTE274", "1080P_3000_SMPTE274", 1920, 1080, 0.033333335f, false},
};
std::string upper(std::string_view text) {
    std::string out(text);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return out;
}
}  // namespace

std::optional<VideoOutput> video_output_for(std::string_view output_system) {
    const auto line = upper(output_system);
    for (const auto& e : table) {
        if (e.key_a.empty()) continue;
        if (line.find(e.key_a) == std::string::npos && line.find(e.key_b) == std::string::npos) continue;
        VideoOutput out;
        out.system = std::string(e.token);
        out.width = e.width;
        out.height = e.height;
        out.refresh_period = e.period;
        out.interlaced = e.interlaced;
        return out;
    }
    return std::nullopt;
}

std::string user_defined_answer(const VideoOutput& output, int pos_x, int pos_y, int pos_style, int editor_locked) {
    char text[128];
    // 1.0 / VID_refresh_rate: the member is a float, the division is done in double and printed with %f.
    std::snprintf(text, sizeof text, "%d %d %f %d %d %d %d", output.width, output.height, 1.0 / static_cast<double>(output.refresh_period), pos_x, pos_y,
                  pos_style, editor_locked);
    return text;
}

std::string key_hardware_type(std::string_view hardware, std::string_view graphics, std::string_view video) {
    std::string out(hardware);
    out += " (";
    out += graphics;
    out += ", with ";
    out += video;
    out += "))";
    return out;
}

}  // namespace videlicet::runtime
