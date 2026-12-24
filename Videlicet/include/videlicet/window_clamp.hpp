#pragma once
// Window placement of the Artist host (include/videlicet/window_clamp.hpp), as pure functions (no windows involved, unit tested in tests/artist_window_tests.cpp).
// The original scripts size the main window to `winfo screenwidth` x `winfo screenheight` and the render area to the output size (1920x1080 for the 1080P systems): on a
// smaller monitor, or with several monitors, that window runs off the screen. The host keeps every window of the UI inside the work area (the monitor without the task bar) of one monitor.
#include <algorithm>
#include <cstdint>
#include <vector>

namespace videlicet::artist {

struct Rect {
    int x = 0, y = 0, w = 0, h = 0;
    bool operator==(const Rect&) const = default;
};

inline long long intersection_area(const Rect& a, const Rect& b) {
    const long long left = std::max(a.x, b.x), right = std::min(a.x + a.w, b.x + b.w);
    const long long top = std::max(a.y, b.y), bottom = std::min(a.y + a.h, b.y + b.h);
    if (right <= left || bottom <= top) return 0;
    return (right - left) * (bottom - top);
}

// The work area that a window belongs to: the one it overlaps most; a window that overlaps none (or nothing is known about it) belongs to the nearest one by the distance
// of the centres. The first entry (the primary monitor) wins ties. `works` must not be empty.
inline std::size_t pick_work_area(const Rect& window, const std::vector<Rect>& works) {
    std::size_t best = 0;
    long long best_area = -1;
    for (std::size_t i = 0; i < works.size(); ++i) {
        const long long area = intersection_area(window, works[i]);
        if (area > best_area) {
            best_area = area;
            best = i;
        }
    }
    if (best_area > 0) return best;
    long long best_distance = -1;
    const long long cx = window.x + window.w / 2, cy = window.y + window.h / 2;
    for (std::size_t i = 0; i < works.size(); ++i) {
        const long long dx = works[i].x + works[i].w / 2 - cx, dy = works[i].y + works[i].h / 2 - cy;
        const long long distance = dx * dx + dy * dy;
        if (best_distance < 0 || distance < best_distance) {
            best_distance = distance;
            best = i;
        }
    }
    return best;
}

// `window` moved and shrunk until it lies inside `work` (a window larger than the work area gets the work area's size in that direction).
inline Rect clamp_to_work_area(Rect window, const Rect& work) {
    window.w = std::max(1, std::min(window.w, work.w));
    window.h = std::max(1, std::min(window.h, work.h));
    window.x = std::max(work.x, std::min(window.x, work.x + work.w - window.w));
    window.y = std::max(work.y, std::min(window.y, work.y + work.h - window.h));
    return window;
}

// The window clamped to the work area of the monitor it mostly lies on (never spans monitors).
inline Rect clamp_to_monitors(const Rect& window, const std::vector<Rect>& works) {
    if (works.empty()) return window;
    return clamp_to_work_area(window, works[pick_work_area(window, works)]);
}

// The size of a preview of a `width` x `height` image that fits into `max_width` x `max_height`: the same aspect, never larger than the image, at least 1 x 1.
inline Rect fit_preview(int width, int height, int max_width, int max_height) {
    Rect out{0, 0, width, height};
    if (width <= 0 || height <= 0 || max_width <= 0 || max_height <= 0) return out;
    if (width <= max_width && height <= max_height) return out;
    const double scale = std::min(static_cast<double>(max_width) / width, static_cast<double>(max_height) / height);
    out.w = std::min(max_width, std::max(1, static_cast<int>(width * scale + 0.5)));
    out.h = std::min(max_height, std::max(1, static_cast<int>(height * scale + 0.5)));
    return out;
}

}  // namespace videlicet::artist
