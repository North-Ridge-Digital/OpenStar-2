#include "videlicet/tfx_plusplus.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace videlicet::runtime::tfx_plusplus {
namespace {

constexpr const char* curves[7] = {"scale_x_curve", "scale_y_curve", "scale_z_curve", "rotation_x_curve", "rotation_y_curve", "rotation_z_curve", "alpha_curve"};
constexpr const char* buttons[7] = {"scale_x_spline", "scale_y_spline", "scale_z_spline", "rotation_x_spline", "rotation_y_spline", "rotation_z_spline", "alpha_spline"};

// The spline object of 10001000: count, x, y, u (work), y2, start and end slopes. Values are floats; the arithmetic between
// stores is double (x87 at the CRT's 53 bit precision).
struct Spline {
    int n = 0;
    std::array<float, 30> x{}, y{}, u{}, y2{};
    float slope0 = 0, slope1 = 0;
};

// 100010A0: natural spline second derivatives, then the slopes used to extrapolate past both ends.
void prepare(Spline& s) {
    const int n = s.n;
    s.u[0] = 0.0f;
    s.y2[0] = 0.0f;
    for (int i = 1; i < n - 1; ++i) {
        const float sig = static_cast<float>((static_cast<double>(s.x[i]) - s.x[i - 1]) / (static_cast<double>(s.x[i + 1]) - s.x[i - 1]));
        const float p = static_cast<float>(static_cast<double>(s.y2[i - 1]) * sig + 2.0);
        s.y2[i] = static_cast<float>((static_cast<double>(sig) - 1.0) / p);
        s.u[i] = static_cast<float>((static_cast<double>(s.y[i + 1]) - s.y[i]) / (static_cast<double>(s.x[i + 1]) - s.x[i]) -
                                    (static_cast<double>(s.y[i]) - s.y[i - 1]) / (static_cast<double>(s.x[i]) - s.x[i - 1]));
        s.u[i] = static_cast<float>((static_cast<double>(s.u[i]) * 6.0 / (static_cast<double>(s.x[i + 1]) - s.x[i - 1]) - static_cast<double>(sig) * s.u[i - 1]) / p);
    }
    s.y2[n - 1] = static_cast<float>((0.0 - static_cast<double>(s.u[n - 2]) * 0.0) / (0.0 * s.y2[n - 2] + 1.0));
    for (int k = n - 2; k >= 0; --k) s.y2[k] = static_cast<float>(static_cast<double>(s.y2[k + 1]) * s.y2[k] + s.u[k]);
    {
        const float h = static_cast<float>(static_cast<double>(s.x[1]) - s.x[0]);
        const float slope = static_cast<float>((static_cast<double>(s.y[1]) - s.y[0]) / h);
        s.slope0 = static_cast<float>(slope + static_cast<double>(h) * (s.y2[0] * -2.0 - s.y2[1]) / 6.0);
    }
    {
        const float h = static_cast<float>(static_cast<double>(s.x[n - 1]) - s.x[n - 2]);
        const float slope = static_cast<float>((static_cast<double>(s.y[n - 1]) - s.y[n - 2]) / h);
        s.slope1 = static_cast<float>(slope + static_cast<double>(h) * (2.0 * s.y2[n - 1] + s.y2[n - 2]) / 6.0);
    }
}

// 100012F0 for sorted sample positions: before the first point and after the last the line through the end with the end
// slope; between points the cubic of the segment that holds the sample.
void evaluate(const Spline& s, const std::array<float, 50>& xs, std::array<float, 50>& ys) {
    constexpr int count = 50;
    int v = 0;
    if (!(xs[0] > s.x[0])) {
        while (v < count) {
            ys[v] = static_cast<float>((static_cast<double>(xs[v]) - s.x[0]) * s.slope0 + s.y[0]);
            ++v;
            if (v >= count || !(xs[v] <= s.x[0])) break;
        }
    }
    int k = 0;
    while (v < count) {
        if (k >= s.n - 1) break;
        if (s.x[k + 1] < xs[v]) {
            ++k;
            continue;
        }
        const float h = static_cast<float>(static_cast<double>(s.x[k + 1]) - s.x[k]);
        const float a = static_cast<float>((static_cast<double>(s.x[k + 1]) - xs[v]) / h);
        const float b = static_cast<float>((static_cast<double>(xs[v]) - s.x[k]) / h);
        const float linear = static_cast<float>(static_cast<double>(s.y[k + 1]) * b + static_cast<double>(s.y[k]) * a);
        const double a3 = static_cast<double>(a) * a * a - a, b3 = static_cast<double>(b) * b * b - b;
        ys[v] = static_cast<float>(linear + static_cast<double>(h) * h * (a3 * s.y2[k] + b3 * s.y2[k + 1]) / 6.0);
        ++v;
    }
    for (; v < count; ++v) ys[v] = static_cast<float>((static_cast<double>(xs[v]) - s.x[s.n - 1]) * s.slope1 + s.y[s.n - 1]);
}

}  // namespace

std::optional<std::string> spline_button_curve(std::string_view button) {
    for (int k = 0; k < 7; ++k)
        if (button == buttons[k]) return std::string(curves[k]);
    return std::nullopt;
}

std::optional<Reset> reset_button(std::string_view button) {
    // 10002D30 cases 8..14: rotation_* from off_1000B084, scale_* from off_1000B080 (both "0.0 .5  1.0 .5"), alpha from off_1000B088
    if (button == "reset_rotation_x") return Reset{"rotation_x_curve", "0.0 .5  1.0 .5", "rotation_max_x", 90.0f};
    if (button == "reset_rotation_y") return Reset{"rotation_y_curve", "0.0 .5  1.0 .5", "rotation_max_y", 90.0f};
    if (button == "reset_rotation_z") return Reset{"rotation_z_curve", "0.0 .5  1.0 .5", "rotation_max_z", 90.0f};
    if (button == "reset_scale_x") return Reset{"scale_x_curve", "0.0 .5  1.0 .5", "scale_max_x", 2.0f};
    if (button == "reset_scale_y") return Reset{"scale_y_curve", "0.0 .5  1.0 .5", "scale_max_y", 2.0f};
    if (button == "reset_scale_z") return Reset{"scale_z_curve", "0.0 .5  1.0 .5", "scale_max_z", 2.0f};
    if (button == "reset_alpha") return Reset{"alpha_curve", "0.0 1 1.0 1", "", 0.0f};
    return std::nullopt;
}

std::optional<std::string> spline_samples(std::string_view curve) {
    // 10001DD0: strtok(" ") over a copy, atof pairs, at most 30 points; an x without its y ends the list
    Spline s;
    std::string text(curve);
    std::size_t at = 0;
    auto token = [&]() -> std::optional<std::string> {
        while (at < text.size() && text[at] == ' ') ++at;
        if (at >= text.size()) return std::nullopt;
        const auto end = text.find(' ', at);
        std::string word = text.substr(at, end == std::string::npos ? std::string::npos : end - at);
        at = end == std::string::npos ? text.size() : end + 1;
        return word;
    };
    while (auto x = token()) {
        const auto y = token();
        if (!y) break;
        s.x[static_cast<std::size_t>(s.n)] = static_cast<float>(std::atof(x->c_str()));
        s.y[static_cast<std::size_t>(s.n)] = static_cast<float>(std::atof(y->c_str()));
        if (++s.n >= 30) break;
    }
    if (s.n < 2) return std::nullopt;
    prepare(s);
    // PLUGIN_INIT 10004026..1000404E: the sample positions i / 49.0 stored as floats
    std::array<float, 50> xs{}, ys{};
    for (int i = 0; i < 50; ++i) xs[static_cast<std::size_t>(i)] = static_cast<float>(i / 49.0);
    evaluate(s, xs, ys);
    std::string out;
    char pair[96];
    for (int i = 0; i < 50; ++i) {
        std::snprintf(pair, sizeof pair, "%f %f ", static_cast<double>(xs[static_cast<std::size_t>(i)]), static_cast<double>(ys[static_cast<std::size_t>(i)]));
        out += pair;
    }
    return out;
}

}  // namespace videlicet::runtime::tfx_plusplus
