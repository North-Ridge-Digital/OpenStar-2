#include "videlicet/artist_gl.hpp"
#include "videlicet/artist_overlay.hpp"

// The editor's drawing as the engine's EditorGraphics (Videlicet include/videlicet/editor_graphics.hpp): what viz.exe's create_icon / bitmap_all_characters / the object
// editors' redraw / SCENE_EDITOR::do_redraw draw, with the default sizes the engine's callers use.
namespace videlicet::artist_gl {

viz::EditorGraphics editor_graphics() {
    viz::EditorGraphics g;
    g.scene_icon = [](const scene::Scene& scene, const std::filesystem::path& pool, double aspect) {return scene_icon(scene, pool, 0, 0, aspect);};
    g.geometry_icon = [](const scene::Scene& geometry, const std::filesystem::path& pool) {return geometry_icon(geometry, pool);};
    g.font_glyph_bitmaps = [](const render::Font& font, int resolution, float background, int width, int height) {
        return font_glyph_bitmaps(font, resolution, background, width, height);
    };
    g.font_editor_frame = [](const render::Font& font, int resolution, const std::string& text, char draw_mode, unsigned width, unsigned height) {
        return font_editor_frame(font, resolution, text, draw_mode, width, height);
    };
    g.geometry_editor_frame = [](const scene::Scene& geometry, const std::filesystem::path& pool, unsigned width, unsigned height, const GeometryEditorView& view,
                                 std::vector<std::string>* warnings) {return geometry_editor_frame(geometry, pool, width, height, view, warnings);};
    g.image_editor_frame = [](const ImagePixels& picture, ImageEditorView& view, unsigned width, unsigned height) {return image_editor_frame(picture, view, width, height);};
    g.material_editor_frame = [](const MaterialSpec& material, unsigned width, unsigned height) {return material_editor_frame(material, width, height);};
    g.draw_side_underlay = [](const render::SideUnderlay& underlay) {render::draw_side_underlay(underlay);};
    g.draw_editor_overlay = [](const render::EditorOverlay& overlay) {render::draw_editor_overlay(overlay);};
    return g;
}

}  // namespace videlicet::artist_gl
