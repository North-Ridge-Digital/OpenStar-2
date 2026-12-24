#pragma once
#include <optional>
#include <string>
#include <string_view>

// Facts the Viz Artist UI reads from the engine while it starts (startup.itk / startup_gui.itk). Platform free.
// Evidence: viz.exe 2.8 (viz-fresh-20260927.i64); the functions are cited per item. See docs/ARTIST_TCL_HOST.md.
namespace videlicet::runtime {

// CONFIGURATION_DATA::Set_Output 005661C0 for a named output system: the output (= editor) size and the field period.
struct VideoOutput {
    std::string system;     // the VIZ.cfg `output_system` token the answer of `MAIN*CONFIGURATION*VIDEO*OUTPUT GET` spells
    int width = 0, height = 0;
    float refresh_period = 0.0f; // VID_refresh_rate: seconds per field (frame for progressive systems)
    bool interlaced = false;
};

// The named systems of Set_Output (substring match in the engine's order). nullopt: FULLSCREEN and USER_DEFINED (they depend on
// the display / further cfg values) and unknown names.
std::optional<VideoOutput> video_output_for(std::string_view output_system);

// `MAIN*CONFIGURATION*VIDEO*USER_DEFINED GET` (CONFIGURATION_DATA::command 00566C00): "%d %d %f %d %d %d %d" =
// size_x size_y (1 / VID_refresh_rate) pos_x pos_y pos_style editor_locked_to_output_size.
std::string user_defined_answer(const VideoOutput& output, int pos_x = 0, int pos_y = 0, int pos_style = 0, int editor_locked = 1);

// `@KEY GET HARDWARE_TYPE` (CLicense::command 006B0620): "<hardware> (<graphics>, with <video>))" - the closing bracket is doubled in the engine.
std::string key_hardware_type(std::string_view hardware, std::string_view graphics, std::string_view video);

}  // namespace videlicet::runtime
