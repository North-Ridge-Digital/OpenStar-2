// The overlay arithmetic of the scene editor (src/editor_overlay.cpp, docs/ARTIST_VIEWPORT.md section 5). Moved from Videlicet tests/viewport_tests.cpp (test_overlay_math) when
// the editor's drawing went to this repository (docs/SPLIT.md); the expected values come from the decompiled functions cited in each check.
#include "videlicet/artist_overlay.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace videlicet;

namespace {
void require(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}
void close_to(double value, double expected, double eps, const std::string& what) {
    if (std::fabs(value - expected) > eps) throw std::runtime_error(what + ": " + std::to_string(value) + " != " + std::to_string(expected));
}

// ---- the overlay geometry ---------------------------------------------------------------------------------------------------------------------
void test_overlay_math() {
    // Editing_Tools::set_parameter 005972B0: a box of +-50 around its centre gives axes of 60 (1.2 times the half size) and none along z for a flat box
    auto length = render::overlay_axis_lengths({0, 0, 0}, {-50, -50, 0}, {50, 50, 0});
    close_to(length[0], -60, 1e-4, "axis left");
    close_to(length[1], 60, 1e-4, "axis right");
    close_to(length[2], -60, 1e-4, "axis up");
    close_to(length[3], 60, 1e-4, "axis down");
    close_to(length[4], 0, 1e-6, "axis front of a flat box");
    close_to(length[5], 0, 1e-6, "axis back of a flat box");
    // a centre outside the box on the low side: the axis keeps 10 percent of the size beyond the box instead
    length = render::overlay_axis_lengths({80, 0, 0}, {-50, -50, -10}, {50, 50, 10});
    close_to(length[0], -(100 * 0.1), 1e-4, "left axis for a centre on the high side outside the box: -(high - low) * 0.1");
    close_to(length[1], 50 * 1.2 + 80, 1e-4, "right axis reaches 1.2 times the high side from the centre");
    // Editing_Tools::draw_areas 005A1BD0: margin (100 - size) * 0.5 * 0.01 of the width and of the height, as a float
    const auto r = render::overlay_area_rectangle(90, 1150, 650);
    require(r[0] == 57 && r[1] == 32 && r[2] == 1092 && r[3] == 617, "safe area rectangle 90 percent");
    const auto t = render::overlay_area_rectangle(80, 1150, 650);
    require(t[0] == 115 && t[1] == 65 && t[2] == 1034 && t[3] == 584, "title area rectangle 80 percent (float margin 0.1f: 1034 and 584, not 1035 and 585)");
}

}  // namespace

int main() {
    try {
        test_overlay_math();
    } catch (const std::exception& e) {
        std::cerr << "artist_overlay test failed: " << e.what() << "\n";
        return 1;
    }
    std::cout << "artist_overlay tests passed\n";
    return 0;
}
