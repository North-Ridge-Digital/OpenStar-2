// SCENE_EDITOR::do_redraw 00653B80 (the order: the edited container's axis and bounding box, then the areas), Editing_Tools::draw_axis 00597BC0, set_parameter 005972B0,
// draw_bounding_box 0059FAA0 (style 4: line loops), draw_areas 005A1BD0. The text labels of the axes (a bitmap font) and the information boxes are not reconstructed.
#define NOMINMAX
#include <windows.h>
#include <GL/gl.h>
#include "videlicet/artist_overlay.hpp"

#include <cmath>

namespace videlicet::render {

std::array<float, 6> overlay_axis_lengths(const std::array<float, 3>& c, const std::array<float, 3>& low, const std::array<float, 3>& high) {
    // set_parameter: per axis, `left` (towards the low side) is low * 1.2 + centre when the centre lies inside the box on that side, else -(high - low) * 0.1; `right` mirrors it.
    // The members are named axis_left / axis_right (x), axis_up / axis_down (y), axis_front / axis_back (z).
    const auto lower = [](float centre, float lo, float hi) -> float {
        return centre < static_cast<double>(static_cast<float>(-0.0 - lo)) ? static_cast<float>(static_cast<double>(lo) * 1.200000047683716 + centre)
                                                                           : static_cast<float>((static_cast<double>(hi) - lo) * -0.1000000014901161);
    };
    const auto upper = [](float centre, float lo, float hi) -> float {
        return static_cast<float>(-0.0 - static_cast<double>(hi)) < centre ? static_cast<float>(static_cast<double>(hi) * 1.200000047683716 + centre)
                                                                          : static_cast<float>((static_cast<double>(hi) - lo) * 0.1000000014901161);
    };
    return {lower(c[0], low[0], high[0]), upper(c[0], low[0], high[0]), lower(c[1], low[1], high[1]), upper(c[1], low[1], high[1]), lower(c[2], low[2], high[2]),
            upper(c[2], low[2], high[2])};
}

std::array<int, 4> overlay_area_rectangle(float size_percent, int width, int height) {
    // case 0 / 1 without area coordinates: the margin is (100 - size) * 0.5 * 0.01 of the width and of the height
    const double margin = static_cast<float>((100.0 - static_cast<double>(size_percent)) * 0.5 * 0.01);
    const double w = static_cast<float>(width), h = static_cast<float>(height);
    return {static_cast<int>(margin * w), static_cast<int>(margin * h), static_cast<int>(w - margin * w), static_cast<int>(h - margin * h)};
}

namespace {
void flat_state() {
    glDisable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE);
    glLineWidth(1.0f);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
}
}  // namespace

void draw_side_underlay(const SideUnderlay& underlay) {
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    flat_state();
    // the colours of Viewingcamera::GRID_MIDDLE_COLOR (0.6 1 0.6), GRID_COLOR (0.2 0.2 0.2) and GRID_LIGHT_COLOR (0.5 0.5 0.5)
    static const float colours[3][3] = {{0.6f, 1.0f, 0.6f}, {0.2f, 0.2f, 0.2f}, {0.5f, 0.5f, 0.5f}};
    if (!underlay.grid.empty()) {
        glLoadMatrixd(underlay.grid_model.data());
        glLineWidth(1.0f);
        glBegin(GL_LINES);
        for (const auto& line : underlay.grid) {
            glColor3fv(colours[line.shade < 0 || line.shade > 2 ? 1 : line.shade]);
            glVertex3f(line.x0, line.y0, 0.0f);
            glVertex3f(line.x1, line.y1, 0.0f);
        }
        glEnd();
    }
    if (underlay.zoom_rectangle) {
        glLoadMatrixd(underlay.zoom_model.data());
        glColor3f(1.0f, 0.2f, 0.2f);
        glBegin(GL_LINE_LOOP);
        for (const auto& v : underlay.zoom_vertices) glVertex3f(v[0], v[1], 0.0f);
        glEnd();
    }
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glPopAttrib();
}

void draw_editor_overlay(const EditorOverlay& overlay) {
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    flat_state();
    if (overlay.selection_overlay && overlay.selection) {
        const auto& s = *overlay.selection;
        std::array<float, 3> low{-60, -60, -60}, high{60, 60, 60};  // the box of a container without geometry (do_redraw: luh = -60, rov = 60, centre 0)
        std::array<float, 3> centre = s.center;
        if (s.bounds) {
            low = {(*s.bounds)[0], (*s.bounds)[1], (*s.bounds)[2]};
            high = {(*s.bounds)[3], (*s.bounds)[4], (*s.bounds)[5]};
        } else {
            centre = {0, 0, 0};
        }
        const auto length = overlay_axis_lengths(centre, low, high);
        // the axes: from the container's origin (its matrix without the centre translation), x red, y green, z blue (AXIS_COLOR_X / Y / Z)
        std::array<double, 16> axis_matrix = s.matrix;
        for (int row = 0; row < 4; ++row)
            axis_matrix[12 + row] += axis_matrix[row] * -s.center[0] + axis_matrix[4 + row] * -s.center[1] + axis_matrix[8 + row] * -s.center[2];
        glLoadMatrixd(axis_matrix.data());
        glBegin(GL_LINES);
        glColor4f(1, 0, 0, 1); glVertex3f(0, 0, 0); glVertex3f(length[1], 0, 0);  // axis_right
        glColor4f(0, 1, 0, 1); glVertex3f(0, 0, 0); glVertex3f(0, length[3], 0);  // axis_down
        glColor4f(0.2f, 0.2f, 1, 1); glVertex3f(0, 0, 0); glVertex3f(0, 0, length[5]);  // axis_back
        glColor4f(1, 0, 0, 1); glVertex3f(0, 0, 0); glVertex3f(length[0], 0, 0);  // axis_left
        glColor4f(0, 1, 0, 1); glVertex3f(0, 0, 0); glVertex3f(0, length[2], 0);  // axis_up
        glColor4f(0.2f, 0.2f, 1, 1); glVertex3f(0, 0, 0); glVertex3f(0, 0, length[4]);  // axis_front
        glEnd();
        if (s.bounds) {
            // the bounding box (style 4): the front and the back rectangle as line loops and the four edges between them, in BB_COLOR_GROUP (1 1 0.5) for a container with
            // children, BB_COLOR_OBJECT (0 1 0) otherwise
            glLoadMatrixd(s.matrix.data());
            if (s.group) glColor4f(1, 1, 0.5f, 1); else glColor4f(0, 1, 0, 1);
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
        }
    }
    // the areas: pixel orthographic projection (Editing_Tools::init: x 0..width, y 0..height, z 0..1), no depth test
    if ((overlay.safe_area || overlay.title_area) && overlay.width > 0 && overlay.height > 0) {
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0, overlay.width, 0, overlay.height, 0, 1);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glDisable(GL_DEPTH_TEST);
        const auto loop = [&](float size) {
            const auto r = overlay_area_rectangle(size, overlay.width, overlay.height);
            glBegin(GL_LINE_LOOP);
            glVertex2f(static_cast<float>(r[2]), static_cast<float>(r[3]));
            glVertex2f(static_cast<float>(r[0]), static_cast<float>(r[3]));
            glVertex2f(static_cast<float>(r[0]), static_cast<float>(r[1]));
            glVertex2f(static_cast<float>(r[2]), static_cast<float>(r[1]));
            glEnd();
        };
        if (overlay.safe_area) {
            glColor4f(0.5f, 1, 0.5f, 1);  // EV_SAFE_AREA_COLOR
            loop(*overlay.safe_area);
        }
        if (overlay.title_area) {
            glColor4f(0.5f, 0.5f, 0.7f, 1);  // EV_TITLE_AREA_COLOR
            loop(*overlay.title_area);
        }
    }
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glPopAttrib();
}

}  // namespace videlicet::render
