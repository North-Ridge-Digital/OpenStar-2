// The window placement of the Artist host (src/artist/window_clamp.hpp): a window is moved and shrunk until it lies inside the work area of one monitor, a window on the border
// of two monitors belongs to the one it overlaps most and never spans both, a render preview keeps the aspect of the output. Expected rectangles are computed by hand from the
// numbers in each case (monitors of this development machine: primary 1366x768 with a 48 pixel task bar, a second 1152x864 to the right).
#include "videlicet/window_clamp.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

using namespace videlicet::artist;

namespace {

void require(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}
std::string text(const Rect& r) { return std::to_string(r.x) + "," + std::to_string(r.y) + " " + std::to_string(r.w) + "x" + std::to_string(r.h); }
void require_rect(const Rect& got, const Rect& want, const std::string& what) { require(got == want, what + ": got " + text(got) + " wanted " + text(want)); }

const Rect primary{0, 0, 1366, 720};
const Rect second{1366, 0, 1152, 816};

void test_one_monitor() {
    require_rect(clamp_to_work_area({100, 50, 400, 300}, primary), {100, 50, 400, 300}, "a window inside stays");
    // the original scripts ask for the screen size at (-3, -3): the position is moved onto the work area
    require_rect(clamp_to_work_area({-3, -3, 1366, 720}, primary), {0, 0, 1366, 720}, "x -3 / y -3 moves to 0 / 0");
    // larger than the work area in both directions (the 1920x1080 virtual screen): the size of the work area, at its origin
    require_rect(clamp_to_work_area({0, 0, 1920, 1080}, primary), {0, 0, 1366, 720}, "1920x1080 is cut to the work area");
    // only the height is too large: the width stays, the window starts at the top
    require_rect(clamp_to_work_area({300, 40, 500, 900}, primary), {300, 0, 500, 720}, "too high");
    // the bottom edge runs off: the window moves up (the bottom edge is on screen: y + h = work bottom)
    require_rect(clamp_to_work_area({100, 600, 400, 300}, primary), {100, 420, 400, 300}, "bottom edge back on the screen");
    // the right edge runs off
    require_rect(clamp_to_work_area({1300, 10, 200, 100}, primary), {1166, 10, 200, 100}, "right edge back on the screen");
    // a work area that does not start at 0 (a monitor on the left or a task bar at the top)
    require_rect(clamp_to_work_area({0, 0, 300, 200}, {-1280, 24, 1280, 976}), {-300, 24, 300, 200}, "work area with an origin: x 0 is right of it, the window ends at its right edge");
    // degenerate sizes get one pixel
    require_rect(clamp_to_work_area({5, 5, 0, -4}, primary), {5, 5, 1, 1}, "an empty window");
}

void test_two_monitors() {
    const std::vector<Rect> works{primary, second};
    // 700x500 at x 1000: 366 pixels on the primary monitor, 334 on the second: the primary wins and the window lies fully on it (x <= 1366 - 700)
    require(pick_work_area({1000, 100, 700, 500}, works) == 0, "overlap 366 / 334 belongs to the primary monitor");
    require_rect(clamp_to_monitors({1000, 100, 700, 500}, works), {666, 100, 700, 500}, "straddling window moved onto the primary monitor");
    // 700x500 at x 1300: 66 pixels on the primary monitor, 634 on the second: the second one wins and the window starts at its left edge
    require(pick_work_area({1300, 10, 700, 500}, works) == 1, "overlap 66 / 634 belongs to the second monitor");
    require_rect(clamp_to_monitors({1300, 10, 700, 500}, works), {1366, 10, 700, 500}, "straddling window moved onto the second monitor");
    // 1920x1080 at the origin spans both and is taller than either: the primary overlaps 1366*1080 -> cut to 720 at most, 1366 x 720 on the primary
    // (primary overlap 1366 * 720 = 983,520 pixels against 554 * 816 = 452,064 on the second)
    require_rect(clamp_to_monitors({0, 0, 1920, 1080}, works), {0, 0, 1366, 720}, "the virtual screen is cut to the primary work area");
    // a window right of everything belongs to the nearest monitor
    require(pick_work_area({5000, 100, 300, 300}, works) == 1, "outside, nearest is the second monitor");
    require(pick_work_area({-4000, 100, 300, 300}, works) == 0, "outside on the left, nearest is the primary monitor");
    // a tie goes to the first entry (the primary monitor): 100 pixels on each
    require(pick_work_area({1316, 0, 100, 100}, {primary, second}) == 0, "a tie goes to the primary monitor");
    // the result never spans two monitors
    for (int x = -200; x < 2600; x += 97)
        for (int w : {200, 700, 1500, 2400}) {
            const Rect r = clamp_to_monitors({x, 30, w, 400}, works);
            const bool on_primary = r.x >= primary.x && r.x + r.w <= primary.x + primary.w && r.y >= primary.y && r.y + r.h <= primary.y + primary.h;
            const bool on_second = r.x >= second.x && r.x + r.w <= second.x + second.w && r.y >= second.y && r.y + r.h <= second.y + second.h;
            require(on_primary || on_second, "x " + std::to_string(x) + " w " + std::to_string(w) + " -> " + text(r) + " is on one monitor");
        }
}

void test_preview() {
    // 1920x1080 into a box of 683x360: height limits (360 / 1080 = 1/3): 640x360
    require_rect(fit_preview(1920, 1080, 683, 360), {0, 0, 640, 360}, "16:9 output into half of the work area");
    // width limits: 4:3 720x576-ish output 720x480 into 300x400: scale 300/720
    require_rect(fit_preview(720, 480, 300, 400), {0, 0, 300, 200}, "width limits");
    // never larger than the image
    require_rect(fit_preview(400, 300, 800, 600), {0, 0, 400, 300}, "a small output is not scaled up");
    // no box: unchanged
    require_rect(fit_preview(1920, 1080, 0, 0), {0, 0, 1920, 1080}, "no limit");
    require_rect(fit_preview(1, 1000, 500, 10), {0, 0, 1, 10}, "at least one pixel");
}

}  // namespace

int main() {
    int failed = 0;
    const struct {
        const char* name;
        void (*run)();
    } groups[] = {{"one monitor", test_one_monitor}, {"two monitors", test_two_monitors}, {"preview size", test_preview}};
    for (const auto& g : groups) {
        try {
            g.run();
            std::cout << "PASS " << g.name << "\n";
        } catch (const std::exception& e) {
            std::cout << "FAIL " << g.name << ": " << e.what() << "\n";
            ++failed;
        }
    }
    std::cout << (3 - failed) << "/3 test groups passed\n";
    return failed;
}
