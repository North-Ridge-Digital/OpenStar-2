#pragma once
#include "videlicet/font.hpp"
#include "videlicet/scene.hpp"
#include <array>
#include <optional>
#include <string_view>
#include <vector>
namespace videlicet::render {
struct PlainTextOptions {
    unsigned horizontal=1,vertical=6;
    float kerning=0,line_spacing=0,word_spacing=0;
    bool fixed_kerning=false;
    unsigned alignment_character=46;
    bool box_active=false,wrap_any_character=false;
    float box_width=500,box_height=500;
    std::vector<float> character_kerning; // indexed by decoded code, including newlines
};
struct PlacedCharacter {unsigned code=0;float x=0,y=0;std::size_t index=0;};
// Shared font-code-0 preparation for layout and character effects. Preserves
// unsigned high bytes, filters controls, appends LF, rejects formatted records.
std::vector<unsigned> plain_text_codes(std::string_view text);
// Unformatted font-code-0 bytes, left-to-right, with recovered text-box wrapping.
// No UTF-8, legacy multibyte conversion, or formatted-text interpretation.
// Caller must supply resolved authored/configuration alignment.
std::vector<PlacedCharacter> layout_plain_text(const Font& font,std::string_view text,const PlainTextOptions& options);
// CONTAINER::get_statistics_local 0058A0E0 of a text geometry (GEOMETRY type 2, no EV_GEOM of its own): the containers, vertices and
// primitives of the tree GEOM_TEXT_REBUILD::rebuild 4AE870 builds for `placed` (one character container per placed character, at least
// the one init_rebuild_vars 4AA290 makes; with a drop shadow as many again below the "Shadow" node). Each character counts the
// standard EV_SUBGEOM of its font geometry at the level CONTAINER::_get_statistics 00589560 carries along the sibling chain (lowered
// past empty levels, never raised again); null character geometries count no vertices. `shadow_lod` empty: no shadow node.
std::array<int,3> text_tree_statistics(const Font& font,const std::vector<PlacedCharacter>& placed,unsigned front_lod,std::optional<unsigned> shadow_lod);
scene::Transform character_transform(const PlacedCharacter& character,const Font& font,
    const scene::Container::TextState::CharacterProperties* property);
scene::Transform text_shadow_transform(const scene::Transform& front,
    const scene::Container::TextState& text);
}
