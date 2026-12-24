// TFXPlusPlus push buttons (TextFXPlusPlus.evp 10002D30, spline 10001000 / 100010A0 / 100012F0 / 10001DD0).
// Reference values: an independent double precision natural spline with the same end slope extrapolation.
#include "videlicet/tfx_plusplus.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace videlicet::runtime::tfx_plusplus;

namespace {
void require(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}
std::vector<double> numbers(const std::string& text) {
    std::istringstream in(text);
    std::vector<double> out;
    double v;
    while (in >> v) out.push_back(v);
    return out;
}
void expect_samples(const std::string& curve, const std::vector<std::pair<int, double>>& at, const std::string& what) {
    const auto text = spline_samples(curve);
    require(text.has_value(), what + ": samples");
    const auto v = numbers(*text);
    require(v.size() == 100, what + ": 50 pairs");
    for (int i = 0; i < 50; ++i) require(std::fabs(v[2 * i] - i / 49.0) < 1e-6, what + ": x = i / 49");
    for (const auto& [i, y] : at)
        if (std::fabs(v[2 * i + 1] - y) > 2e-6) throw std::runtime_error(what + ": sample " + std::to_string(i) + " = " + std::to_string(v[2 * i + 1]) + ", want " + std::to_string(y));
}
}  // namespace

int main() {
    try {
        // the defaults: two points at .5, a constant
        const auto flat = spline_samples("0.0 .5  1.0 .5");
        require(flat && flat->rfind("0.000000 0.500000 0.020408 0.500000 ", 0) == 0 && flat->size() == 50 * 18, "default curve text");
        expect_samples("0 0 0.5 1 1 0", {{0, 0.0}, {5, 0.301873}, {10, 0.578245}, {24, 0.999380}, {25, 0.999380}, {37, 0.675943}, {49, 0.0}}, "three point natural spline");
        expect_samples("0.2 0 0.8 1", {{0, -0.333333}, {5, -0.163265}, {10, 0.006803}, {24, 0.482993}, {25, 0.517007}, {37, 0.925170}, {49, 1.333333}}, "linear extrapolation past both ends");
        expect_samples("0.1 0.2 0.3 0.9 0.6 0.4 0.9 1.0", {{0, -0.281532}, {5, 0.209827}, {10, 0.664110}, {24, 0.611272}, {25, 0.560086}, {37, 0.553569}, {49, 1.340991}}, "four points");
        expect_samples("0.2 0 0.8 1 0.9", {{0, -0.333333}, {49, 1.333333}}, "an x without its y ends the list");
        require(!spline_samples("0.5 1"), "one point: explicit stop");
        require(!spline_samples(""), "no point: explicit stop");
        require(spline_button_curve("alpha_spline") == std::optional<std::string>("alpha_curve"), "alpha_spline samples alpha_curve");
        require(spline_button_curve("rotation_y_spline") == std::optional<std::string>("rotation_y_curve"), "rotation_y_spline");
        require(!spline_button_curve("reset_alpha"), "reset is not a spline button");
        const auto r = reset_button("reset_rotation_z");
        require(r && r->curve == "rotation_z_curve" && r->text == "0.0 .5  1.0 .5" && r->max_parameter == "rotation_max_z" && r->max == 90.0f, "reset_rotation_z");
        const auto s = reset_button("reset_scale_y");
        require(s && s->curve == "scale_y_curve" && s->max_parameter == "scale_max_y" && s->max == 2.0f, "reset_scale_y");
        const auto a = reset_button("reset_alpha");
        require(a && a->curve == "alpha_curve" && a->text == "0.0 1 1.0 1" && a->max_parameter.empty(), "reset_alpha");
    } catch (const std::exception& e) {
        std::cerr << "tfx_plusplus test failed: " << e.what() << '\n';
        return 1;
    }
    std::cout << "tfx_plusplus tests passed\n";
    return 0;
}
