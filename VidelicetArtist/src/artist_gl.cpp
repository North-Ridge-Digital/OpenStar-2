#include "videlicet/artist_gl.hpp"
#include "videlicet/render.hpp"
#include "videlicet/runtime.hpp"
#include "render_context.hpp"

#include <GL/glu.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace videlicet::artist_gl {
namespace {
constexpr GLenum kLight0 = 0x4000;

// Camera_base::Load_Matrix 0053FEC0 of a Generalcamera (perspective, view = identity): Generalcamera::recompute_matrices 005C6A50
std::array<float, 16> generalcamera_projection(float fovy, float aspect, float near_clip, float far_clip) {
    const float top_angle = float(double(fovy) * 0.017453292519943295 * 0.5);
    const float tan_top = float(std::tan(double(top_angle)));
    const double v6 = double(float(-0.0 - double(near_clip))) * double(tan_top);
    const float left = float(double(aspect) * v6);
    const double v8 = double(near_clip) * double(tan_top);
    const float v9 = float(v8);
    const float right = float(double(aspect) * v8);
    const double v11 = double(right) - double(left);
    const double v13 = double(v9) - double(float(v6));
    std::array<float, 16> m{};
    m[0] = float(double(near_clip) * 2.0 / v11);
    m[5] = float(double(near_clip) * 2.0 / v13);
    m[8] = float((double(right) + double(left)) / v11);
    m[9] = float((double(v9) + double(float(v6))) / v13);
    const double v14 = double(near_clip) - double(far_clip);
    m[10] = float((double(near_clip) + double(far_clip)) / v14);
    m[11] = -1.0f;
    m[14] = float(double(far_clip) * 2.0 * double(near_clip) / v14);
    return m;
}

// Material::draw 005B0AD0 of the default Material (Material::Material 005B1B00: ambient 0.2, diffuse 0.8, specular 0.2, shininess 25.6, enlighted)
void draw_default_material(float alpha) {
    const GLfloat ambient[4] = {0.2f, 0.2f, 0.2f, 1.0f}, diffuse[4] = {0.8f, 0.8f, 0.8f, 1.0f * alpha}, specular[4] = {0.2f, 0.2f, 0.2f, 1.0f},
                  emission[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    const GLfloat zero = 0.0f, shininess = 25.6f;
    glEnable(GL_LIGHTING);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, &zero);
    glBegin(GL_QUADS);
    glEnd();
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, &shininess);
}

// ICON_EDITOR::init 005CCA10 after the render area exists: the camera of the editor (a Generalcamera with the aspect of the area) loaded into the projection matrix, the viewport,
// the state the icon editors draw with, the clear to `background` (alpha 0) and the default material.
void icon_editor_state(unsigned width, unsigned height, float background) {
    const auto projection = generalcamera_projection(45.0f, float(width) / float(height), 1.0f, 20000.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(projection.data());
    glMatrixMode(GL_MODELVIEW);
    glViewport(0, 0, GLsizei(width), GLsizei(height));
    glEnable(GL_CULL_FACE);   // 0xB44
    glEnable(GL_NORMALIZE);   // 0xBA1
    glEnable(GL_DEPTH_TEST);  // 0xB71
    glDisable(GL_DITHER);     // 0xBD0
    glEnable(GL_LIGHTING);    // 0xB50
    glDisable(GL_BLEND);      // 0xBE2
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_ALPHA_TEST);   // 0xBC0
    glDisable(GL_LINE_STIPPLE); // 0xB24
    glDisable(GL_LINE_SMOOTH);  // 0xB20
    for (GLenum light = 0; light < 8; ++light) glDisable(kLight0 + light);
    glDisable(GL_LOGIC_OP);        // 0xBF1
    glDisable(GL_TEXTURE_GEN_S);   // 0xC60
    glDisable(GL_TEXTURE_GEN_T);   // 0xC61
    glDisable(GL_STENCIL_TEST);    // 0xB90
    glDisable(GL_COLOR_MATERIAL);  // 0xB57
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, 0);
    glClearColor(background, background, background, 0.0f);
    glClearDepth(1.0);
    glShadeModel(GL_SMOOTH);
    glDepthFunc(GL_LESS);
    glDepthFunc(GL_LEQUAL);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    draw_default_material(1.0f);
}

// ICON_EDITOR::store 005CC720: glReadPixels GL_RGB with pack alignment 1, rows flipped (the icon holds the top row first)
std::vector<std::uint8_t> read_rgb(unsigned width, unsigned height) {
    glFlush();
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    std::vector<std::uint8_t> rgb(std::size_t(width) * height * 3);
    glReadPixels(0, 0, GLsizei(width), GLsizei(height), GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
    const std::size_t row = std::size_t(width) * 3;
    for (std::size_t y = 0; y < height / 2; ++y) std::swap_ranges(rgb.begin() + std::ptrdiff_t(y * row), rgb.begin() + std::ptrdiff_t(y * row + row), rgb.begin() + std::ptrdiff_t((height - 1 - y) * row));
    return rgb;
}

// Fonts::Draw_Character_Meshed 00482D10 (lane 2) and Draw_Character_Outline 00482C80 (lane 1): EV_SUBGEOM::draw with no lighting, texture or colour: the vertex positions of
// the batches of the stored subgeometry at the resolution (a lower one when it holds no data). A character outside first..last character is drawn by the TrueType path
// (which_font > 0), which a pool font does not use: nothing.
void draw_character(const render::Font& font, int code, unsigned lane, int resolution) {
    if (code < font.first_character || code > font.last_character || code < 0 || code >= 256) return;
    const auto* sub = render::select_font_subgeometry(font.characters[std::size_t(code)].geometry, lane, unsigned(std::clamp(resolution, 0, 5)));
    if (!sub) return;
    for (const auto& batch : sub->batches) {
        glBegin(batch.primitive);
        for (const auto& vertex : batch.vertices) glVertex3fv(vertex.position.data());
        glEnd();
    }
}

std::string character_name(const render::Font& font, int code) {
    if (code >= font.first_character && code <= font.last_character && code >= 0 && code < 256) return font.characters[std::size_t(code)].name;
    return "C" + std::to_string(code);  // Fonts::Get_Character_Name
}
}  // namespace

runtime::Icon scene_icon(const scene::Scene& scene, const std::filesystem::path& pool, unsigned width, unsigned height, double aspect, std::vector<std::string>* warnings) {
    if (!width || !height) {
        width = 153;
        height = 115;
    }
    runtime::Instance instance(scene);
    render::FrameSelection selection;
    selection.camera = 0;                       // object->camera[0]
    selection.clear_color = std::array<float, 4>{0, 0, 0, 0};  // ICON_EDITOR::background 0.0, alpha 0
    selection.run_auto_key_pass = false;        // Editor::draw_scene only, no draw_key
    render::RenderSession session;
    const auto result = session.render(instance, pool, width, height, aspect, selection);
    if (warnings) *warnings = result.warnings;
    std::vector<std::uint8_t> rgb(std::size_t(width) * height * 3);
    for (std::size_t i = 0; i < std::size_t(width) * height; ++i) {
        rgb[i * 3] = result.image.rgba[i * 4];
        rgb[i * 3 + 1] = result.image.rgba[i * 4 + 1];
        rgb[i * 3 + 2] = result.image.rgba[i * 4 + 2];
    }
    return runtime::Icon::from_rgb(width, height, rgb);
}

namespace {
// Matrix 005DCDC0 / 005DD340 / 005DD710 / 005DD8B0: the engine's Matrix is column major like OpenGL's and these multiply from the right
struct Mat {
    std::array<float, 16> m{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    void translate(float x, float y, float z) {
        for (int k = 0; k < 4; ++k) m[12 + k] = m[k] * x + m[4 + k] * y + m[8 + k] * z + m[12 + k];
    }
    void scale(float x, float y, float z) {
        if (x != 0) for (int k = 0; k < 4; ++k) m[k] *= x;
        if (y != 0) for (int k = 0; k < 4; ++k) m[4 + k] *= y;
        if (z != 0) for (int k = 0; k < 4; ++k) m[8 + k] *= z;
    }
    void rotate_x(float angle) {
        if (angle == 0) return;
        const float a = angle * 0.017453292f;
        const float c = float(std::cos(double(a))), s = float(std::sin(double(a)));
        for (int k = 0; k < 4; ++k) {
            const float y = m[4 + k], z = m[8 + k];
            m[4 + k] = y * c + z * s;
            m[8 + k] = z * c - y * s;
        }
    }
    void rotate_y(float angle) {
        if (angle == 0) return;
        const float a = angle * 0.017453292f;
        const float c = float(std::cos(double(a))), s = float(std::sin(double(a)));
        for (int k = 0; k < 4; ++k) {
            const float x = m[k], z = m[8 + k];
            m[k] = x * c - z * s;
            m[8 + k] = z * c + x * s;
        }
    }
};
}  // namespace

GeometryView geometry_icon_view(const std::array<float, 3>& low, const std::array<float, 3>& high, bool keep_front_icon) {
    // Geompool::create_icon 004C1C90: the face of the box with the largest area looks at the camera
    const float width = high[0] - low[0], height = high[1] - low[1], depth = high[2] - low[2];
    const float area_xy = float(double(height) * width);
    const float area_xz = float(double(depth) * width);
    const float area_yz = float(double(depth) * height);
    float largest = area_xz;
    if (area_xz <= double(area_xy)) largest = area_xy;
    if (area_yz > double(largest)) largest = area_yz;
    bool rotate_x = false, rotate_y = false;
    if (!keep_front_icon && double(largest) > double(area_xy) * 1.1) {
        if (largest == area_xz) rotate_x = true;
        else rotate_y = largest == area_yz;
    }
    const float center_x = width * 0.5f + low[0], center_y = height * 0.5f + low[1];
    float extent = std::max(center_x - low[0], high[0] - center_x);
    extent = std::max({extent, center_y - low[1], high[1] - center_y});
    float scale = 0.0f;
    if (extent > 0.0f) scale = 1.0f / extent;
    Mat matrix;
    matrix.translate((0.0f - center_x) * scale, (0.0f - center_y) * scale, -2.2f - high[2] * scale);
    if (rotate_x) matrix.rotate_x(-90.0f);
    if (rotate_y) matrix.rotate_y(90.0f);
    matrix.scale(scale, scale, scale);
    GeometryView view;
    view.model = matrix.m;
    view.scale = scale;
    view.rotate_x = rotate_x;
    view.rotate_y = rotate_y;
    return view;
}

namespace {
// CONTAINER::calculate_bounding_box_tree 0058AD60 of the first root: low and high in the tree's frame (the renderer's FrameSelection::measure)
std::pair<std::array<float, 3>, std::array<float, 3>> tree_bounds(const scene::Scene& work, const std::filesystem::path& pool) {
    std::array<float, 3> low{0, 0, 0}, high{0, 0, 0};
    runtime::Instance instance(work);
    render::FrameSelection measure;
    measure.camera = 0;
    measure.measure = {work.roots[0]};
    measure.measure_only = true;
    render::RenderSession session;
    const auto result = session.render(instance, pool, 8, 8, 0, measure);
    if (const auto found = result.measured.find(work.roots[0]); found != result.measured.end()) {
        low = {found->second[0], found->second[1], found->second[2]};
        high = {found->second[3], found->second[4], found->second[5]};
    }
    return {low, high};
}

// glFrustum arguments at the near plane of a Generalcamera of 45 degrees (Generalcamera::recompute_matrices 005C6A50)
std::array<double, 4> generalcamera_frustum(double near_clip, double aspect) {
    const double top = near_clip * std::tan(double(float(45.0 * 0.017453292519943295 * 0.5))), bottom = -top;
    return {aspect * bottom, aspect * top, bottom, top};
}

// A point or directional light of an editor (OpenGL light 0 / 1 set in eye space) as a light of the scene: the frame here puts the view matrix into the projection and keeps
// the lights in object space, so the eye space vector is carried back through the inverse of the model matrix' upper 3 x 3 (and its translation for a point).
void set_eye_light(scene::Scene& work, std::size_t slot, const std::array<float, 3>& eye, bool directional, const std::array<float, 16>& model) {
    const auto& m = model;
    // the upper 3 x 3 A has the columns m[0..2], m[4..6], m[8..10]; invert it by cofactors
    const double a = m[0], b = m[4], c = m[8], d = m[1], e = m[5], f = m[9], g = m[2], h = m[6], i = m[10];
    const double det = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
    std::array<double, 3> v{eye[0], eye[1], eye[2]};
    if (!directional) for (int k = 0; k < 3; ++k) v[std::size_t(k)] -= m[12 + k];
    std::array<double, 3> r{v[0], v[1], v[2]};
    if (std::fabs(det) > 1e-30) {
        const double inv[9] = {(e * i - f * h) / det, (c * h - b * i) / det, (b * f - c * e) / det,
                               (f * g - d * i) / det, (a * i - c * g) / det, (c * d - a * f) / det,
                               (d * h - e * g) / det, (b * g - a * h) / det, (a * e - b * d) / det};
        for (int row = 0; row < 3; ++row) r[std::size_t(row)] = inv[row * 3] * v[0] + inv[row * 3 + 1] * v[1] + inv[row * 3 + 2] * v[2];
    }
    auto& light = work.lights[slot];
    light.active = 1;
    light.color = {1.0f, 1.0f, 1.0f};
    light.constant_attenuation = 1;
    light.linear_attenuation = 0;
    light.quadratic_attenuation = 0;
    if (directional) {
        light.type = 3;
        light.direction = {-float(r[0]), -float(r[1]), -float(r[2])};  // the renderer places a directional light at -direction
    } else {
        light.type = 1;
        light.position = {float(r[0]), float(r[1]), float(r[2])};
    }
}

render::Result render_geometry(scene::Scene& work, const std::filesystem::path& pool, unsigned width, unsigned height, const std::array<float, 16>& model, float near_clip,
                               float far_clip, const std::array<float, 4>& clear, const std::function<void(const render::Result&)>& overlay) {
    runtime::Instance instance(work);
    render::FrameSelection selection;
    selection.camera = 0;
    selection.clear_color = clear;
    selection.run_auto_key_pass = false;
    render::FrameSelection::ViewOverride override_view;
    override_view.view = model;
    override_view.frustum = generalcamera_frustum(near_clip, double(width) / double(height));
    override_view.near_clip = near_clip;
    override_view.far_clip = far_clip;
    override_view.perspective = true;
    selection.view_override = override_view;
    selection.overlay = overlay;
    render::RenderSession session;
    return session.render(instance, pool, width, height, 0, selection);
}
}  // namespace

runtime::Icon geometry_icon(const scene::Scene& geometry, const std::filesystem::path& pool, unsigned width, unsigned height, bool keep_front_icon,
                            std::vector<std::string>* warnings) {
    if (!width || !height) width = height = 64;
    if (geometry.roots.empty()) throw std::runtime_error("geometry without a container tree");
    scene::Scene work = geometry;
    work.cameras.assign(1, scene::Camera{});
    work.default_camera = 0;
    const auto [low, high] = tree_bounds(work, pool);
    const auto view = geometry_icon_view(low, high, keep_front_icon);
    if (std::getenv("VIDELICET_ICON_DEBUG"))
        std::fprintf(stderr, "geometry bounds low %g %g %g high %g %g %g scale %g rotate x %d y %d translate %g %g %g\n", low[0], low[1], low[2], high[0], high[1], high[2], view.scale,
                     int(view.rotate_x), int(view.rotate_y), view.model[12], view.model[13], view.model[14]);
    // the two lights of the icon editor are directional and fixed in eye space: position vectors (650, -850, -1200) and (-650, -850, 1200)
    for (auto& light : work.lights) light.active = 0;
    set_eye_light(work, 0, {650.0f, -850.0f, -1200.0f}, true, view.model);
    set_eye_light(work, 1, {-650.0f, -850.0f, 1200.0f}, true, view.model);
    // Geompool::Geompool 004C23A0: icon_editor.background = 0.82; the camera is the icon editor's own (45 degrees, near 1, far 20000)
    const auto result = render_geometry(work, pool, width, height, view.model, 1.0f, 20000.0f, {0.81999999f, 0.81999999f, 0.81999999f, 0}, {});
    if (warnings) *warnings = result.warnings;
    std::vector<std::uint8_t> rgb(std::size_t(width) * height * 3);
    for (std::size_t i = 0; i < std::size_t(width) * height; ++i) {
        rgb[i * 3] = result.image.rgba[i * 4];
        rgb[i * 3 + 1] = result.image.rgba[i * 4 + 1];
        rgb[i * 3 + 2] = result.image.rgba[i * 4 + 2];
    }
    return runtime::Icon::from_rgb(width, height, rgb);
}

std::optional<std::vector<GlyphBitmap>> font_glyph_bitmaps(const render::Font& font, int resolution, float background, int width, int height,
                                                           const std::function<void(int)>& progress) {
    if (width <= 0 || height <= 0 || std::int64_t(width) * height > 0x4000) return std::nullopt;
    int stride = width;  // the rows of the GL_RED readback are padded to 4 bytes
    if (width % 4 != 0) stride = 4 * (width / 4) + 4;
    std::unique_ptr<render::detail::Context> context;
    try {
        context = std::make_unique<render::detail::Context>(unsigned(width), unsigned(height));
    } catch (const std::exception&) {
        return std::nullopt;  // "Fontpool: failed to create off-screen render area!"
    }
    glViewport(0, 0, width, height);
    const float gray = background / 255.0f;
    // the area of the font's bounding box (llx lly urx ury) fitted to the bitmap with 10% to spare
    const float llx = font.bounds[0], lly = font.bounds[1], urx = font.bounds[2], ury = font.bounds[3];
    const float v7 = urx - llx, v8 = ury - lly;
    const float font_aspect = v7 / v8;
    const double bitmap_aspect = double(float(width) / float(height));
    float span_x, span_y;
    if (font_aspect < bitmap_aspect) {
        span_y = float(double(v8) * 1.100000023841858);
        span_x = float(double(v8 / (float(height) / float(width))) * 1.100000023841858);
    } else {
        span_x = float(double(v7) * 1.100000023841858);
        span_y = float(double(v7 / float(bitmap_aspect)) * 1.100000023841858);
    }
    const float left = float(double(llx) + 0.0), right = float(double(llx) + double(span_x)), bottom = float(double(lly) + 0.0), top = float(double(lly) + double(span_y));
    std::vector<GlyphBitmap> result;
    std::vector<std::uint8_t> buffer(std::size_t(stride) * std::size_t(height));
    int counter = 0;
    for (int code = 32; code <= font.last_character; ++code, ++counter) {
        if (progress) {
            int percent = -1;
            if (counter == 0) percent = 0;
            else if (counter == 44) percent = 20;
            else if (counter == 89) percent = 40;
            else if (counter == 133) percent = 60;
            else if (counter == 178) percent = 80;
            if (percent >= 0) progress(percent);
        }
        if (code < 0 || code >= 256 || !font.characters[std::size_t(code)].used) continue;
        glViewport(0, 0, width, height);
        glClearColor(gray, gray, gray, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_LINE_SMOOTH);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
        glColor4f(0.0f, 0.0f, 0.0f, 1.0f);
        glMatrixMode(GL_MODELVIEW);  // the context's default matrix mode: gluOrtho2D multiplies the modelview matrix
        glPushMatrix();
        gluOrtho2D(left, right, bottom, top);
        draw_character(font, code, 2, resolution);  // Draw_Character_Meshed
        draw_character(font, code, 1, resolution);  // Draw_Character_Outline
        glPopMatrix();
        glFlush();
        glPixelStorei(GL_PACK_ALIGNMENT, 4);
        glReadPixels(0, 0, width, height, GL_RED, GL_UNSIGNED_BYTE, buffer.data());
        GlyphBitmap glyph;
        glyph.code = code;
        glyph.name = character_name(font, code);
        glyph.width = width;
        glyph.height = height;
        glyph.pixels.reserve(std::size_t(width) * std::size_t(height));
        for (int row = height - 1; row >= 0; --row)  // the file is written from the last row down to row 0
            glyph.pixels.insert(glyph.pixels.end(), buffer.begin() + std::ptrdiff_t(std::size_t(row) * std::size_t(stride)), buffer.begin() + std::ptrdiff_t(std::size_t(row) * std::size_t(stride) + std::size_t(width)));
        result.push_back(std::move(glyph));
    }
    return result;
}


runtime::Icon font_icon(const render::Font& font, int resolution, unsigned width, unsigned height) {
    if (!width || !height) {
        width = 130;
        height = 30;
    }
    render::detail::Context context(width, height);
    icon_editor_state(width, height, 1.0f);  // ICON_EDITOR::background = 1.0
    const float cy = float(height), cx = float(width);
    const float v8 = font.bounds[2] - font.bounds[0];   // urx - llx
    const float v10 = font.bounds[3] - font.bounds[1];  // ury - lly
    const float v11 = cx / cy, v12 = v8 / v10;
    float span_x, span_y;
    if (double(v12) < double(v11)) {
        span_y = float(double(v10) * 1.100000023841858);
        span_x = float(double(v10 / (cy / cx)) * 1.100000023841858);
    } else {
        span_x = float(double(v8) * 1.100000023841858);
        span_y = float(double(v8 / v11) * 1.100000023841858);
    }
    const float llx = font.bounds[0], lly = font.bounds[1];
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glColor4f(0.0f, 0.0f, 0.0f, 1.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluOrtho2D(llx, float(double(llx) + double(span_x)), lly, float(double(lly) + double(span_y)));
    const std::string text = "ABCabc123!@#$DEFdefGHIghiJKLjklMNOmnoPQRpqrSTUstuVWXYZvwxyz4567890%&*()?/[]{}|<>, .=+-_";
    int drawn = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const int code = static_cast<signed char>(text[i]);
        if (code < 0 || code >= 256 || !font.characters[std::size_t(code)].used) continue;
        draw_character(font, code, 2, resolution);
        draw_character(font, code, 1, resolution);
        if (++drawn == 13) break;
        if (i < text.size() - 1) glTranslatef(render::font_pair_advance(font, code, static_cast<signed char>(text[i + 1])), 0.0f, 0.0f);
    }
    return runtime::Icon::from_rgb(width, height, read_rgb(width, height));
}


// ---- the editor windows ------------------------------------------------------------------------------------------------------------------------------------------------------
namespace {
// the readback of an editor's frame: RGBA, rows top first (the window shows what the swap would have presented), alpha 255
render::Image read_frame(unsigned width, unsigned height) {
    glFlush();
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    render::Image image;
    image.width = width;
    image.height = height;
    image.rgba.resize(std::size_t(width) * height * 4);
    glReadPixels(0, 0, GLsizei(width), GLsizei(height), GL_RGBA, GL_UNSIGNED_BYTE, image.rgba.data());
    const std::size_t row = std::size_t(width) * 4;
    for (std::size_t y = 0; y < height / 2; ++y)
        std::swap_ranges(image.rgba.begin() + std::ptrdiff_t(y * row), image.rgba.begin() + std::ptrdiff_t(y * row + row), image.rgba.begin() + std::ptrdiff_t((height - 1 - y) * row));
    for (std::size_t i = 3; i < image.rgba.size(); i += 4) image.rgba[i] = 255;
    return image;
}

// the state every editor's redraw sets before its own: the OCS render window with the texture units, lights, stencil and so on switched off
void editor_flat_state() {
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_LINE_STIPPLE);
    glDisable(GL_LINE_SMOOTH);
    for (GLenum light = 0; light < 8; ++light) glDisable(kLight0 + light);
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_COLOR_MATERIAL);
}
}  // namespace

// Trackball::set_mouse_movement and glyph_pgm are engine arithmetic: Videlicet src/editor_graphics.cpp.

render::Image geometry_editor_frame(const scene::Scene& geometry, const std::filesystem::path& pool, unsigned width, unsigned height, const GeometryEditorView& view,
                                    std::vector<std::string>* warnings) {
    if (!width || !height) throw std::invalid_argument("empty geometry editor window");
    if (geometry.roots.empty()) throw std::runtime_error("Geometryeditor.cc: Empty Geometry");
    scene::Scene work = geometry;
    work.cameras.assign(1, scene::Camera{});
    work.default_camera = 0;
    const auto [low, high] = tree_bounds(work, pool);
    // GEOM_EDITOR::redraw: the box's centre in x / y, the largest half extent in x / y, a model matrix of translation (the editor's own plus the centring) times the trackball's
    // rotation times the uniform scale; the front of the box (its high z) 2.45 in front of the camera
    const float cx = (high[0] - low[0]) * 0.5f + low[0], cy = (high[1] - low[1]) * 0.5f + low[1];
    double half = std::max(double(cx) - low[0], double(high[0]) - cx);
    half = std::max({half, double(cy) - low[1], double(high[1]) - cy});
    float scale = 0.0f;
    if (half > 0.0) scale = float(1.0 / half);
    Mat translated;
    const float z = float(-2.45 - double(high[2]) * double(scale));
    translated.translate(view.trans_x - scale * cx, view.trans_y - scale * cy, z + view.trans_z);
    // the product with the trackball matrix r: new[4 i + c] = sum_j r[4 i + j] * m[4 j + c]
    Mat model;
    for (int i = 0; i < 4; ++i)
        for (int c = 0; c < 4; ++c) {
            float sum = 0;
            for (int j = 0; j < 4; ++j) sum += view.rotation[std::size_t(4 * i + j)] * translated.m[std::size_t(4 * j + c)];
            model.m[std::size_t(4 * i + c)] = sum;
        }
    model.scale(scale, scale, scale);
    // light 0 is a point light at (-600, 600, 70) in eye space (glLightfv under that translation), white, ambient 0
    for (auto& light : work.lights) light.active = 0;
    set_eye_light(work, 0, {-600.0f, 600.0f, 70.0f}, false, model.m);
    // the bounding box of the tree is drawn with Editing_Tools::draw_bounding_box (style 4: BB_COLOR_GROUP for the tree)
    const auto box = [low = low, high = high](const render::Result&) {
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_BLEND);
        glDisable(GL_DEPTH_TEST);
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();
        glColor4f(1.0f, 1.0f, 0.5f, 1.0f);
        glBegin(GL_LINE_LOOP);
        glVertex3f(low[0], low[1], high[2]); glVertex3f(high[0], low[1], high[2]); glVertex3f(high[0], high[1], high[2]); glVertex3f(low[0], high[1], high[2]);
        glEnd();
        glBegin(GL_LINE_LOOP);
        glVertex3f(low[0], low[1], low[2]); glVertex3f(high[0], low[1], low[2]); glVertex3f(high[0], high[1], low[2]); glVertex3f(low[0], high[1], low[2]);
        glEnd();
        glBegin(GL_LINES);
        glVertex3f(low[0], low[1], high[2]); glVertex3f(low[0], low[1], low[2]);
        glVertex3f(high[0], low[1], high[2]); glVertex3f(high[0], low[1], low[2]);
        glVertex3f(high[0], high[1], high[2]); glVertex3f(high[0], high[1], low[2]);
        glVertex3f(low[0], high[1], high[2]); glVertex3f(low[0], high[1], low[2]);
        glEnd();
        glPopMatrix();
        glPopAttrib();
    };
    auto result = render_geometry(work, pool, width, height, model.m, 0.01f, 200.0f, {0, 0, 0, 0}, box);
    if (warnings) *warnings = result.warnings;
    for (std::size_t i = 3; i < result.image.rgba.size(); i += 4) result.image.rgba[i] = 255;
    return std::move(result.image);
}

namespace {
EditorPalette g_editor_palette;
}  // namespace
void set_editor_palette(const EditorPalette& palette) { g_editor_palette = palette; }
const EditorPalette& editor_palette() { return g_editor_palette; }

render::Image font_editor_frame(const render::Font& font, int resolution, const std::string& text, char draw_mode, unsigned width, unsigned height) {
    if (!width || !height) throw std::invalid_argument("empty font editor window");
    render::detail::Context context(width, height);
    const int res = std::clamp(resolution, 0, 5);  // Fonts::Set_Resolution
    // the width of the string: the pair advances of every character with its successor (the last with the terminating NUL)
    float ret = 0.0f;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const int code = static_cast<unsigned char>(text[i]);
        const int next = i + 1 < text.size() ? static_cast<unsigned char>(text[i + 1]) : 0;
        ret = float(double(render::font_pair_advance(font, code, next)) + double(ret));
    }
    const float cx = float(width), cy = float(height);
    const float v10 = ret - font.bounds[0];
    const float v11 = font.bounds[3] - font.bounds[1];
    const double v12 = double(cx) / double(cy);
    const float v13 = v10 / v11;
    float urx, ury;
    if (double(v13) < v12) {
        ury = v11 * 1.1f;
        urx = float(double(v11 / (cy / cx)) * 1.1);
    } else {
        urx = float(double(v10) * 1.1);
        ury = float(double(v10) / v12 * 1.1);
    }
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glViewport(0, 0, GLsizei(width), GLsizei(height));
    gluOrtho2D(0.0, urx, 0.0, ury);  // llx / lly of the editor start at 0
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_LINE_SMOOTH);
    glDisable(GL_LINE_STIPPLE);
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LOGIC_OP);
    for (GLenum light = 0; light < 8; ++light) glDisable(kLight0 + light);
    glDisable(GL_NORMALIZE);
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    const auto& ui = g_editor_palette;
    glClearColor(ui.font_background[0], ui.font_background[1], ui.font_background[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glPushMatrix();
    glPolygonMode(GL_FRONT_AND_BACK, draw_mode == 'w' ? GL_LINE : GL_FILL);
    glColor4f(ui.font_ink[0], ui.font_ink[1], ui.font_ink[2], 1.0f);
    glTranslatef(-0.0f - font.bounds[0], float(double(-0.0f - font.bounds[1]) * 1.1), 0.0f);
    glTranslatef(0.0f, (ury - v11) * 0.5f, 0.0f);
    for (std::size_t i = 0; i < text.size(); ++i) {
        const int code = static_cast<unsigned char>(text[i]);
        glColor4f(ui.font_ink[0], ui.font_ink[1], ui.font_ink[2], 1.0f);
        if (draw_mode == 'f' || draw_mode == 'w') draw_character(font, code, 2, res);  // Draw_Character_Meshed returns 0
        if (draw_mode == 'f' || draw_mode == 'o') draw_character(font, code, 1, res);  // the third clause (`v36 != 0`, the meshed draw's result) is always false
        if (i + 1 < text.size()) glTranslatef(render::font_pair_advance(font, code, static_cast<unsigned char>(text[i + 1])), 0.0f, 0.0f);
    }
    glPopMatrix();
    return read_frame(width, height);
}

render::Image image_editor_frame(const ImagePixels& picture, ImageEditorView& view, unsigned width, unsigned height) {
    if (!width || !height) throw std::invalid_argument("empty image editor window");
    render::detail::Context context(width, height);
    const int object_width = int(picture.width), object_height = int(picture.height);
    glViewport(0, 0, GLsizei(width), GLsizei(height));
    glDisable(GL_CULL_FACE);
    glDisable(GL_NORMALIZE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_BLEND);
    editor_flat_state();
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glClearColor(g_editor_palette.image_background[0], g_editor_palette.image_background[1], g_editor_palette.image_background[2], 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    const float zoom_factor = float(view.zoom);
    glPixelZoom(zoom_factor, zoom_factor);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, double(width), 0.0, double(height));
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    const long long span_x = (long long)width - (long long)view.zoom * object_width;
    int lower_left_x = int((int(span_x) - int(span_x >> 63)) >> 1);
    int lower_left_y = int((int(height) - view.zoom * object_height) / 2);
    if (lower_left_x < 0) lower_left_x = 0;
    if (lower_left_y < 0) lower_left_y = 0;
    const int x = lower_left_x;
    int y = lower_left_y;
    int draw_height = object_height, draw_width = object_width;
    int origin_y = lower_left_y;
    const auto format = picture.format;
    if (picture.data) {
        if (view.view == 1) {
            if (origin_y >= 0) glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
            else {glPixelStorei(GL_UNPACK_SKIP_ROWS, -origin_y);draw_height += origin_y;origin_y = 0;}
            int origin_x = x;
            if (x >= 0) glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
            else {glPixelStorei(GL_UNPACK_SKIP_PIXELS, -x);glPixelStorei(GL_UNPACK_ROW_LENGTH, object_width);draw_width += x;origin_x = 0;}
            glRasterPos2i(origin_x, origin_y);
            glDrawPixels(draw_width, draw_height, format, GL_UNSIGNED_BYTE, picture.data);
        } else if (view.view == 2) {
            if (lower_left_y >= 0) glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
            else {glPixelStorei(GL_UNPACK_SKIP_ROWS, -lower_left_y);draw_height += lower_left_y;y = 0;}
            int column = x >= 0 ? 0 : -x;
            std::vector<std::uint8_t> pixels(std::size_t(std::max(object_height, 1)));
            const std::size_t ps = format == 0x1906 || format == 0x1909 ? 1 : format == 0x190A ? 2 : format == 0x1907 ? 3 : format == 0x1908 ? 4 : 0;
            const auto packed = [&](int cx, int cy) -> unsigned {  // PICTURE_DATA::get_pixel 005B3EE0: the bytes of the pixel, the first the most significant
                const std::uint8_t* p = picture.data + ps * (std::size_t(cx) + std::size_t(cy) * std::size_t(object_width));
                unsigned v = 0;
                for (std::size_t k = 0; k < ps; ++k) v = (v << 8) | p[k];
                return v;
            };
            bool alpha_view = format == 0x1906 || format == 0x1908 || format == 0x190A;
            if (alpha_view) {
                for (; column < object_width; ++column) {
                    for (int row = 0; row < object_height; ++row) {
                        const unsigned v = packed(column, row);
                        pixels[std::size_t(row)] = format == 0x190A ? std::uint8_t((v & 0xFFFFu) >> 8) : std::uint8_t(v & 0xFF);  // LA shows its first byte (the engine's shift)
                    }
                    glRasterPos2i(x + column, y);
                    glDrawPixels(1, draw_height, GL_LUMINANCE, GL_UNSIGNED_BYTE, pixels.data());
                }
            }
            glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
            glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
            glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        }
    }
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    // redraw_editing 005CDED0: the marching ants of the mode's rectangle
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, double(width), 0.0, double(height));
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    int x1 = -1, y1 = -1, x2 = -1, y2 = -1;
    switch (view.mode) {
        case 1:
        case 2: {
            const int sx = view.mode == 1 ? view.scale_x : view.stretch_x, sy = view.mode == 1 ? view.scale_y : view.stretch_y;
            x1 = lower_left_x + (object_width / 2 - sx / 2);
            x2 = lower_left_x + object_width / 2 + sx / 2;
            const int half_height = (object_height - (object_height >> 31)) >> 1;
            y1 = lower_left_y + half_height - sy / 2;
            y2 = lower_left_y + half_height + sy / 2;
            break;
        }
        case 3:
            x1 = lower_left_x + view.crop_left;
            y1 = lower_left_y + view.crop_bottom;
            x2 = lower_left_x + object_width - view.crop_right;
            y2 = lower_left_y + (object_height - view.crop_top);
            break;
        default: break;
    }
    view.lower_left_x = lower_left_x;
    view.lower_left_y = lower_left_y;
    view.x1 = x1;
    view.y1 = y1;
    view.x2 = x2;
    view.y2 = y2;
    glEnable(GL_BLEND);
    glColor3f(0.0f, 0.0f, 0.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2i(x1, y1); glVertex2i(x2, y1); glVertex2i(x2, y2); glVertex2i(x1, y2);
    glEnd();
    glEnable(GL_LINE_STIPPLE);
    view.stipple = ((view.stipple & 1) != 0 ? (view.stipple >> 1) | 0x8000u : view.stipple >> 1) & 0xFFFFu;
    glColor3f(1.0f, 1.0f, 1.0f);
    glLineStipple(1, GLushort(view.stipple));
    glBegin(GL_LINE_LOOP);
    glVertex2i(x1, y1); glVertex2i(x2, y1); glVertex2i(x2, y2); glVertex2i(x1, y2);
    glEnd();
    glDisable(GL_LINE_STIPPLE);
    glDisable(GL_BLEND);
    return read_frame(width, height);
}

render::Image material_editor_frame(const MaterialSpec& material, unsigned width, unsigned height) {
    if (!width || !height) throw std::invalid_argument("empty material editor window");
    render::detail::Context context(width, height);
    glViewport(0, 0, GLsizei(width), GLsizei(height));
    glDisable(GL_CULL_FACE);
    glEnable(GL_NORMALIZE);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_DITHER);
    glDisable(GL_LIGHTING);
    glDisable(GL_BLEND);
    editor_flat_state();
    glDisable(GL_LOGIC_OP);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, 0);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // Material::draw_icon 005B3AF0
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, 1.0, 1.0, 200.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -6.0f);
    const GLfloat light_position[4] = {0, 0, 0, 1}, light_ambient[4] = {0, 0, 0, 1}, light_color[4] = {1, 1, 1, 1};
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    const float xs[2] = {-100.0f, 100.0f};
    for (int i = 0; i < 2; ++i) {
        glPushMatrix();
        glTranslatef(xs[i], 100.0f, 100.0f);
        glLightfv(kLight0 + GLenum(i), GL_POSITION, light_position);
        glLightfv(kLight0 + GLenum(i), GL_AMBIENT, light_ambient);
        glLightfv(kLight0 + GLenum(i), GL_DIFFUSE, light_color);
        glLightfv(kLight0 + GLenum(i), GL_SPECULAR, light_color);
        glEnable(kLight0 + GLenum(i));
        glPopMatrix();
    }
    // Material::draw(1.0) with m_enlighted forced on
    const GLfloat ambient[4] = {material.ambient[0], material.ambient[1], material.ambient[2], 1.0f};
    const GLfloat diffuse[4] = {material.diffuse[0], material.diffuse[1], material.diffuse[2], material.alpha * 1.0f};
    const GLfloat specular[4] = {material.specular[0], material.specular[1], material.specular[2], 1.0f};
    const GLfloat emission[4] = {material.emission[0], material.emission[1], material.emission[2], 1.0f};
    const GLfloat zero = 0.0f;
    glEnable(GL_LIGHTING);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, &zero);
    glBegin(GL_QUADS);
    glEnd();
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, &material.shininess);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_LIGHTING);
    GLUquadric* quadric = gluNewQuadric();
    gluQuadricDrawStyle(quadric, GLU_FILL);
    gluSphere(quadric, 1.27, 20, 20);
    gluDeleteQuadric(quadric);
    glDisable(GL_LIGHTING);
    return read_frame(width, height);
}

}  // namespace videlicet::artist_gl
