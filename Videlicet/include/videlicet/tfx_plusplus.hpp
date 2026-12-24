#pragma once
// TFXPlusPlus (TextFXPlusPlus.evp, Vizrt's TextFx folder): the push buttons of PLUGIN_EXEC_ACTION 10002FA0 -> 10002D30.
// Buttons 0..6 (scale_x/y/z_spline, rotation_x/y/z_spline, alpha_spline) write 50 samples of the matching curve's spline
// into return_value (10001D60); buttons 8..14 (reset_rotation_x/y/z, reset_scale_x/y/z, reset_alpha) put a curve back to
// its default text and set the matching maximum (10002D30), then rebuild the spline (10001DD0).
// The spline is the plugin's natural cubic spline class: construction 10001000 (30 points), point parsing 10001DD0,
// preparation 100010A0 and evaluation with linear extrapolation 100012F0.
#include <optional>
#include <string>
#include <string_view>

namespace videlicet::runtime::tfx_plusplus {

// The curve parameter a spline button samples ("scale_x_spline" -> "scale_x_curve"), or nullopt.
std::optional<std::string> spline_button_curve(std::string_view button);

struct Reset {
    std::string curve;         // the curve parameter that is reset
    std::string text;          // its default text (off_1000B080 / B084 / B088)
    std::string max_parameter; // the float parameter set with it; empty for reset_alpha
    float max = 0;
};
std::optional<Reset> reset_button(std::string_view button);

// 10001DD0 + 100012F0 + 10001D60: the curve text parsed into at most 30 points (strtok on blanks, atof pairs), sampled at
// x = i / 49 for i = 0..49 and printed as "%f %f " pairs. nullopt when the text has fewer than two points (the original then
// reads index n - 1 = -1 of its point arrays in 100012F0 / 100010A0, memory before them; not reproducible).
std::optional<std::string> spline_samples(std::string_view curve);

}  // namespace videlicet::runtime::tfx_plusplus
