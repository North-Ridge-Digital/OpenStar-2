#pragma once
#include "videlicet/peak.hpp"
#include <array>
#include <filesystem>
#include <memory>
#include <map>
#include <optional>
namespace videlicet::render {
struct CachedFontVertex {
    std::array<float,3> position{};
    std::array<std::int16_t,2> texture{};
    std::array<std::int16_t,4> normal{};
    std::uint32_t color=0;
};
struct CachedFontBatch {
    std::uint32_t primitive=0;
    std::vector<CachedFontVertex> vertices;
};
struct CachedFontSubgeometry {
    std::uint8_t draw_mode=0;
    std::uint32_t word_count=0;
    std::array<std::int16_t,3> normal{};
    std::vector<CachedFontBatch> batches;
};
struct CachedFontGeometry {
    // Lane: 1 outline, 2 standard, 0x12 imported; LOD is stored identity.
    std::map<std::pair<unsigned,unsigned>,CachedFontSubgeometry> subgeometry;
    std::array<bool,3> bounds_override{}; // 0273/74/75
    std::array<float,3> bounds_low{},bounds_high{}; // 0235/36
    // Fonts::Load 4858F0 makes the character's EV_GEOM only for a stored 0230 block; Fonts::Get_Geometry 482B60
    // answers null for the other characters of [first_character, last_character].
    bool present=false;
};
std::pair<std::array<float,3>,std::array<float,3>> font_geometry_bounds(const CachedFontGeometry& geometry,unsigned lod);
// EV_GEOM::draw searches downward only, using stored data length as presence.
const CachedFontSubgeometry* select_font_subgeometry(const CachedFontGeometry& geometry,unsigned lane,unsigned lod);
struct FontAtlasQuad {
    std::array<std::array<float,3>,4> positions;
    std::array<std::array<float,2>,4> texture_coordinates; // raw signed-short units
};
std::optional<FontAtlasQuad> font_atlas_quad(const CachedFontSubgeometry& geometry);
struct FontContour {
    std::vector<std::int16_t> x,y;
    std::vector<std::uint16_t> flags;
};
struct FontGlyph {
    std::int32_t code=-1;
    float advance=0;
    std::array<float,4> bounds{};
    std::vector<FontContour> contours;
};
struct Font {
    std::string family,name;
    std::uint32_t units_per_em=0;
    float scale=0;
    std::vector<FontGlyph> glyphs;
    std::map<std::uint16_t,std::uint16_t> glyph_index_map;
    bool outline_done=false;
    std::int32_t first_character=0,last_character=-1,which_font=0;
    std::array<float,4> bounds{};
    struct CharacterMetrics {
        bool used=false;
        std::string name; // character_description[].name (0B0E)
        std::array<float,2> advance{};
        std::array<float,4> bounds{};
        CachedFontGeometry geometry;
    };
    std::array<CharacterMetrics,256> characters{};
    std::vector<float> pair_advances;
    struct Atlas {unsigned width=0,height=0;std::vector<std::uint8_t> alpha;};
    std::array<Atlas,5> atlases;
    std::uint32_t texture_flags=5; // Fonts::init_variables; serialized 0B2A
    bool has_texture(unsigned slot) const {
        return texture_flags!=0 && slot<atlases.size() && !atlases[slot].alpha.empty();
    }
};
// Stored TrueType outline lane, not a system-font substitution or tessellator.
Font decode_font(const peak::File& file);
// decode_font of a font file, shared by the whole process: the file is read and
// decoded once (~85 ms) however many scenes, sessions and worker threads ask for
// it (the scenes of one playlist mostly share a few fonts). Returns what
// decode_font(peak::load(path)) returns; a failure is thrown and not remembered.
// The cache keys on the path with the file's size and modification time.
std::shared_ptr<const Font> load_font_file(const std::filesystem::path& path);
// Unicode/default encoding lane; legacy JIS/SJIS/EUC conversion is not applied.
const FontGlyph* find_font_character(const Font& font,std::int32_t code);
float font_character_advance(const Font& font,std::int32_t code);
// Fonts::Get_Character_Bbox_llx/lly/urx/ury 4827B0/482830/4828B0/482930 (Truetype 4879B0..): {llx,lly,urx,ury} of a character,
// zeros when the font has no outlines or the character is missing; same lookup order as font_character_advance.
std::array<float,4> font_character_bbox(const Font& font,std::int32_t code);
// Stored table entries are complete advances, not additive kerning deltas.
float font_pair_advance(const Font& font,std::int32_t first,std::int32_t second);
using FontOutline = std::vector<std::array<float,2>>;
// Tolerance is in stored font units. Output follows tt_draw_line's /10 scale.
FontOutline flatten_font_contour(const FontContour& contour,float tolerance);
struct FontPrimitive {
    unsigned mode=0; // GL_TRIANGLES, GL_TRIANGLE_STRIP or GL_TRIANGLE_FAN
    std::vector<std::array<float,3>> vertices;
};
std::vector<FontPrimitive> tessellate_font_outlines(const std::vector<FontOutline>& outlines);
std::vector<FontPrimitive> font_glyph_mesh(const FontGlyph& glyph,float tolerance);
}
