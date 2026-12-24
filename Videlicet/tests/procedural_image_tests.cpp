// Procedural dynamic images (src/procedural_image.cpp): proceduralImageData and its four image types of viz.exe. No unit pool or scene holds one, so the expectations are
// the decompiles' (addresses in include/videlicet/procedural_image.hpp) worked by hand: constructor defaults, the command words and error texts, the loader, and pixels.
#include "videlicet/peak.hpp"
#include "videlicet/peak_writer.hpp"
#include "videlicet/procedural_image.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace pr = videlicet::procedural;
namespace viz = videlicet::viz;

namespace {
int failures = 0;
void expect(const std::string& got, const std::string& want, const std::string& what) {
    if (got != want) {
        std::fprintf(stderr, "FAIL %s: got '%s' want '%s'\n", what.c_str(), got.c_str(), want.c_str());
        ++failures;
    }
}
void expect_n(long got, long want, const std::string& what) { expect(std::to_string(got), std::to_string(want), what); }

// one command: the answer, "ERROR: <text>" or "STOP: <text>"
std::string run(pr::Image& image, const std::string& location, const std::string& verb, const std::string& arguments = {}) {
    std::string out;
    pr::command(image, viz::Record::split(location, '*'), 5, verb, viz::Record::words(arguments),
                {[&](const std::string& t) { out = t; }, [&](const std::string& t) { out = "ERROR: " + t; }, [&](const std::string& t) { out = "STOP: " + t; }});
    return out;
}
const std::string P = "IMAGE*x*DYNAMIC*PROCEDURAL*";

std::vector<std::uint8_t> pixels(pr::Image& image, pr::NoiseState& state, unsigned w, unsigned h, unsigned format) {
    std::vector<std::uint8_t> out(std::size_t(w) * h * pr::pixel_size(format), 0xEE);
    pr::update_pixels(image, state, out, w, h, format);
    return out;
}

void test_defaults_and_commands() {
    pr::Image image;
    expect(run(image, P + "TYPE", "GET"), "NOISE", "the constructor makes a NOISE image (005B41D0)");
    expect(run(image, P + "NOISE*COLOR_A", "GET"), "1.000000 1.000000 1.000000 1.000000", "colour A 255 255 255 255");
    expect(run(image, P + "GRID*COLOR_B", "GET"), "0.000000 0.000000 0.000000 0.000000", "colour B is answered below any type word (colorCommand comes first)");
    expect(run(image, P + "NOISE*FACTOR_X", "GET"), "100.000000", "FACTOR_X");
    expect(run(image, P + "NOISE*TURBULENCE_1", "GET"), "0.300000", "TURBULENCE_1 0.3");
    expect(run(image, P + "NOISE*TURBULENCE_2", "GET"), "1.400000", "TURBULENCE_2 1.4");
    expect(run(image, P + "NOISE*TURBULENCE_3", "GET"), "15", "TURBULENCE_3");
    expect(run(image, P + "NOISE*RANDOM_SEED", "GET"), "800", "RANDOM_SEED");
    expect(run(image, P + "NOISE*FREQUENCY", "GET"), "10", "FREQUENCY");
    expect(run(image, P + "NOISE*EXPONENT", "GET"), "10.000000", "EXPONENT");
    expect(run(image, P + "NOISE*TYPE", "GET"), "NOISE", "noise type NOISE");
    expect(run(image, P + "NOISE*TYPE", "SET", "MARBEL"), "", "TYPE SET MARBEL");
    expect(run(image, P + "NOISE*TYPE", "GET"), "MARBLE", "GET spells MARBLE");
    expect(run(image, P + "NOISE*FREQUENCY", "GET"), "4", "updateNoiseType sets the marble frequency");
    expect(run(image, P + "NOISE*EXPONENT", "GET"), "1.500000", "and its exponent");
    expect(run(image, P + "NOISE*TYPE", "SET", "CLOUDY"), "", "S4L compares four letters: CLOU");
    expect(run(image, P + "NOISE*TURBULENCE_3", "GET"), "8", "clouds");
    expect(run(image, P + "NOISE*TYPE", "SET", "FOG"), "ERROR: Location TYPE needs argument WAVE CLOUDS MARBEL or NOISE", "a bad noise type");
    expect(run(image, P + "NOISE*TYPE", "DO"), "ERROR: Location NOISE*TYPE needes command SET or GET", "noise TYPE verb");
    expect(run(image, P + "NOISE*FACTOR_X", "SET", "1 2"), "ERROR: Command SET needs one float as argument", "CP_VALUE_FLOAT one argument");
    expect(run(image, P + "NOISE*TURBULENCE_3", "SET"), "ERROR: Command SET needs one int as argument", "CP_VALUE_INT one argument");
    expect(run(image, P + "NOISE*FACTOR_X", "DO"), "ERROR: Location FACTOR_X needs command SET or GET", "CP verb");
    expect(run(image, P + "NOISE*NOPE", "GET"), "ERROR: Image Procedural Noise : NOPE Not supported", "an unknown noise word");
    expect(run(image, P + "GRID*LINES_X", "GET"), "ERROR: Image is not of type  GRID", "a word of another type");
    expect(run(image, P + "BOGUS*X", "GET"), "ERROR: Unknown location BOGUS", "an unknown type word");
    expect(run(image, P + "NOISE", "GET"), "", "a type word alone answers nothing");
    expect(run(image, "IMAGE*x*DYNAMIC*PROCEDURAL", "GET"), "", "PROCEDURAL alone answers nothing");
    expect(run(image, P + "TYPE", "SET", "SPIRAL"), "ERROR: Location TYPE SET needs  argument  NOISE GRID GRADIENT or LIGHTBLUR", "a bad type");
    expect(run(image, P + "TYPE", "DO"), "ERROR: Location TYPE needs command SET or GET", "TYPE verb");

    expect(run(image, P + "TYPE", "SET", "GRID"), "", "TYPE SET GRID");
    expect(run(image, P + "TYPE", "GET"), "GRID", "TYPE GET");
    expect(run(image, P + "GRID*WIDTH_X", "GET"), "5.000000", "grid constructor 00618920");
    expect(run(image, P + "GRID*LINES_Y", "GET"), "5", "LINES_Y");
    expect(run(image, P + "GRID*POWER", "GET"), "1.000000", "POWER");
    expect(run(image, P + "GRID*INTERPOLATION", "GET"), "LINEAR", "INTERPOLATION 1");
    expect(run(image, P + "GRID*INTERPOLATION", "SET", "SPLINE"), "", "INTERPOLATION SET");
    expect(run(image, P + "GRID*INTERPOLATION", "GET"), "SPLINE", "SPLINE");
    expect(run(image, P + "GRID*INTERPOLATION", "SET", "CUBIC"),
           "ERROR: Location INTERPOLATION command SET  needs arguments CONSTANT LINEAR or SPLINE", "a bad interpolation");
    expect(run(image, P + "GRID*INTERPOLATION", "GET"), "LINEAR", "a bad interpolation sets LINEAR");
    expect(run(image, P + "GRID*INTERPOLATION", "DO"), "ERROR: Location INTERPOLATION supportes GET or SET", "INTERPOLATION verb");
    expect(run(image, P + "GRID*NOPE", "GET"), "ERROR: Image Procedural Grid : NOPE Not supported", "an unknown grid word");
    expect(run(image, P + "TYPE", "SET", "GRID"), "", "the same type again");
    expect(run(image, P + "GRID*INTERPOLATION", "GET"), "LINEAR", "keeps the object (setProceduralType does nothing for the same type)");
    expect(run(image, P + "GRID*LINES_X", "SET", "8"), "", "LINES_X SET");
    expect(run(image, P + "TYPE", "SET", "NOISE"), "", "back to NOISE");
    expect(run(image, P + "TYPE", "SET", "GRID"), "", "and to GRID");
    expect(run(image, P + "GRID*LINES_X", "GET"), "5", "a new type object has its constructor's values");

    expect(run(image, P + "TYPE", "SET", "GRADIENT"), "", "GRADIENT");
    expect(run(image, P + "GRADIENT*DIRECTION", "GET"), "HORIZONTAL", "gradient constructor");
    expect(run(image, P + "GRADIENT*DIRECTION", "SET", "VERTICAL"), "", "DIRECTION SET");
    expect(run(image, P + "GRADIENT*DIRECTION", "GET"), "VERTICAL", "VERTICAL");
    expect(run(image, P + "GRADIENT*DIRECTION", "SET", "UP"), "ERROR: Location DIRECTION SET needs argument HORIZONTAL VERTICAL  or DIAGONAL", "a bad direction");
    expect(run(image, P + "GRADIENT*DIRECTION", "DO"), "ERROR: Location DIRECTION  needs commands SET or GET", "DIRECTION verb");
    expect(run(image, P + "GRADIENT*NOPE", "GET"), "ERROR: Image Procedural Gradient : NOPE Not supported", "an unknown gradient word");

    expect(run(image, P + "TYPE", "SET", "LIGHTBLUR"), "", "LIGHTBLUR");
    expect(run(image, P + "LIGHTBLUR*POS_X", "GET"), "50.000000", "light blur constructor 00618770");
    expect(run(image, P + "LIGHTBLUR*SPREAD", "GET"), "50.000000", "SPREAD");
    expect(run(image, P + "LIGHTBLUR*INTERPOLATION", "GET"), "LINEAR", "INTERPOLATION");
    expect(run(image, P + "LIGHTBLUR*NOPE", "GET"), "ERROR: Image Procedural LightBlur : NOPE Not supported", "an unknown light blur word");

    expect(run(image, P + "LIGHTBLUR*COLOR_A", "SET", "0.5 0.25 1 0"), "", "COLOR_A SET");
    expect(run(image, P + "LIGHTBLUR*COLOR_A", "GET"), "0.498039 0.247059 1.000000 0.000000", "(int)(v * 255) bytes");
    expect(run(image, P + "LIGHTBLUR*COLOR_A", "SET", "1 1"), "STOP: COLOR_A SET with fewer than four values (colorCommand reads the argument record past its end)",
           "fewer than four values is a stop");
    expect(run(image, P + "LIGHTBLUR*COLOR_B", "DO"), "ERROR: Location COLOR_B needs command SET or GET", "colour verb");
}

void test_pixels() {
    pr::NoiseState state;
    pr::Image image;
    image.set_type(pr::type_gradient);
    auto px = pixels(image, state, 4, 1, 0x1907);
    expect_n(px[0], 223, "horizontal gradient at x .125: 255 * .875");
    expect_n(px[3], 159, "x .375");
    expect_n(px[6], 95, "x .625");
    expect_n(px[9], 31, "x .875");
    expect_n(image.need_update ? 1 : 0, 0, "updatePixels clears the update flag");
    image.gradient.direction = 1;
    px = pixels(image, state, 1, 4, 0x1907);
    expect_n(px[0], 223, "vertical gradient row 0 (the first row of the buffer)");
    expect_n(px[9], 31, "row 3");
    image.gradient.direction = 2;
    px = pixels(image, state, 2, 2, 0x1907);
    expect_n(px[0], 191, "diagonal (.25, .25): t .25");
    expect_n(px[3], 127, "(.75, .25): t .5");
    expect_n(px[9], 63, "(.75, .75): t .75");
    image.gradient.direction = 3;
    px = pixels(image, state, 2, 1, 0x1907);
    expect_n(px[0], 0, "FREE adds one point twice: colour B everywhere");

    image.gradient.direction = 0;
    image.color_a = {255, 0, 0, 128};
    px = pixels(image, state, 2, 1, 0x1909);
    expect_n(px[0], 63, "LUMINANCE (r + g + b) / 3 of 191 0 0");
    px = pixels(image, state, 2, 1, 0x1906);
    expect_n(px[0], 96, "ALPHA takes the alpha: 128 * .75");
    px = pixels(image, state, 2, 1, 0x190A);
    expect_n(px[0], 63, "LUMINANCE_ALPHA");
    expect_n(px[1], 96, "LUMINANCE_ALPHA alpha");
    px = pixels(image, state, 2, 1, 0x1908);
    expect_n(px[3], 96, "RGBA");
    expect_n(px[7], 32, "RGBA x .75: 128 * .25");

    pr::Image blur;
    blur.set_type(pr::type_light_blur);
    px = pixels(blur, state, 2, 2, 0x1907);
    for (int i = 0; i < 12; ++i) expect_n(px[i], 74, "light blur: 1 - .353553 * 100 / 50 = .2929 of white");
    blur.light_blur.interpolation = 0;
    px = pixels(blur, state, 2, 2, 0x1907);
    expect_n(px[0], 255, "CONSTANT: any positive weight is colour A");
    blur.light_blur.spread = 30;
    px = pixels(blur, state, 2, 2, 0x1907);
    expect_n(px[0], 0, "outside the spread: colour B");

    pr::Image grid;
    grid.set_type(pr::type_grid);
    px = pixels(grid, state, 40, 40, 0x1907);
    expect_n(px[0], 127, "grid (0, 0): line weight .5 (1 - .0625 / .125)");
    expect_n(px[3 * 3], 127, "grid (3, 0): x weight 0, y weight .5: the larger");
    expect_n(px[(3 * 40 + 3) * 3], 0, "grid (3, 3): off the lines");
}

void test_noise() {
    pr::Image image;   // NOISE by construction
    pr::NoiseState fresh;
    const auto first = pixels(image, fresh, 16, 16, 0x1907);
    const auto second = pixels(image, fresh, 16, 16, 0x1907);
    const auto third = pixels(image, fresh, 16, 16, 0x1907);
    expect_n(first != second ? 1 : 0, 1, "the first noise image of a process initialises the tables twice (P_noise2's start flag)");
    expect_n(second == third ? 1 : 0, 1, "later noise images are the same for the same values");
    pr::NoiseState other;
    other.start = false;
    expect_n(pixels(image, other, 16, 16, 0x1907) == second ? 1 : 0, 1, "srand(seed) makes the image independent of earlier rand use");
    image.noise.random_seed = 801;
    expect_n(pixels(image, other, 16, 16, 0x1907) != second ? 1 : 0, 1, "another seed, another image");
    // grey levels only (colour A white, B black): every pixel has r == g == b
    bool grey = true;
    for (std::size_t i = 0; i < second.size(); i += 3) grey = grey && second[i] == second[i + 1] && second[i] == second[i + 2];
    expect_n(grey ? 1 : 0, 1, "noise mixes A and B with one weight");
}

void test_load() {
    namespace pk = videlicet::peak;
    pk::TagWriter w;
    const auto u32 = [](std::uint32_t v) { return std::vector<std::uint8_t>{std::uint8_t(v), std::uint8_t(v >> 8), std::uint8_t(v >> 16), std::uint8_t(v >> 24)}; };
    const auto f32 = [&](float f) { std::uint32_t v; std::memcpy(&v, &f, 4); return u32(v); };
    // proceduralImageData::Save 0061BB90 order: 071F, 0720, 071D (no complement), 071E { the type's fields without complements }
    w.begin(0x071C);
    w.begin(0x071F); w.data(std::vector<std::uint8_t>{10, 20, 30, 40}); w.end(0x071F);
    w.begin(0x0720); w.data(std::vector<std::uint8_t>{1, 2, 3, 4}); w.end(0x0720);
    w.leaf(0x071D, u32(3));
    w.begin(0x071E);
    w.leaf(0x0741, f32(25));
    w.leaf(0x0742, f32(75));
    w.leaf(0x0743, f32(10));
    w.leaf(0x0744, u32(2));
    w.leaf(0x0745, f32(2));
    w.leaf(0x0738, u32(9));   // a grid field in a light blur image: the light blur Load skips it
    w.end(0x071E);
    w.end(0x071C);
    const auto payload = std::move(w).finish();
    const auto tags = pk::parse_tags(payload);
    std::size_t at = 0;
    for (std::size_t i = 0; i < tags.nodes.size(); ++i) if (tags.nodes[i].group == 7 && tags.nodes[i].subtype == 0x1c) at = i;
    expect_n(at != 0 ? 1 : 0, 1, "071C parses (the uncomplemented fields are fixed-grammar leaves)");
    pr::Image image;
    pr::load(image, tags, at);
    expect(run(image, P + "TYPE", "GET"), "LIGHTBLUR", "071D type 3");
    expect(run(image, P + "LIGHTBLUR*POS_X", "GET"), "25.000000", "0741");
    expect(run(image, P + "LIGHTBLUR*POS_Y", "GET"), "75.000000", "0742");
    expect(run(image, P + "LIGHTBLUR*SPREAD", "GET"), "10.000000", "0743");
    expect(run(image, P + "LIGHTBLUR*INTERPOLATION", "GET"), "SPLINE", "0744");
    expect(run(image, P + "LIGHTBLUR*POWER", "GET"), "2.000000", "0745");
    expect_n(image.color_a[0], 10, "071F colour A");
    expect_n(image.color_b[3], 4, "0720 colour B");
}
}  // namespace

int main() {
    test_defaults_and_commands();
    test_pixels();
    test_noise();
    test_load();
    if (failures) {
        std::fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    std::puts("procedural image tests passed");
    return 0;
}
