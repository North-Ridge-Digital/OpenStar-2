#include "videlicet/text.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <numbers>
namespace videlicet::render {
scene::Transform text_shadow_transform(const scene::Transform& front,const scene::Container::TextState& text) {
    if(!std::isfinite(text.shadow_direction) || !std::isfinite(text.shadow_distance) || !std::isfinite(text.shadow_z))
        throw std::runtime_error("nonfinite text shadow offset");
    // 4AA5C0 creates the offset before properties. 4ABFF0 reinstates the
    // offset after absolute-position mode, yielding the same delta in either case.
    auto result=front;
    auto position=result.position.value_or(scene::Vec3{});
    const float angle=text.shadow_direction*std::numbers::pi/180.0;
    const float cosine=std::cos(angle),sine=std::sin(angle);
    position.x+=text.shadow_distance*cosine;
    position.y+=text.shadow_distance*sine;
    position.z+=text.shadow_z;
    result.position=position;
    return result;
}
scene::Transform character_transform(const PlacedCharacter& character,const Font& font,
    const scene::Container::TextState::CharacterProperties* p) {
    scene::Transform result;
    scene::Vec3 position{character.x,character.y,0},rotation{},scale{1,1,1},center{};
    if(p) {
        if(p->has_animation) throw std::runtime_error("animated character properties pending");
        if(p->use_position==1) position=p->position;
        if(p->use_position==2) {position.x+=p->position.x;position.y+=p->position.y;position.z+=p->position.z;}
        if(p->use_rotation==1 || p->use_rotation==2) rotation=p->rotation;
        if(p->use_scaling==1 || p->use_scaling==2) scale=p->scaling;
        if(p->use_center) {
            if(p->use_center<=2) center=p->center;
            else {
                if(character.code>=font.characters.size()) throw std::runtime_error("non-byte character pivot pending");
                std::array<float,4> b{};
                if(font.outline_done) {
                    if(character.code>=unsigned(font.first_character) && character.code<=unsigned(font.last_character)) b=font.characters[character.code].bounds;
                    else if(font.which_font>0) {
                        if(const auto* glyph=find_font_character(font,character.code);glyph && glyph->code!=0) b=glyph->bounds;
                    }
                }
                for(auto& value:b) if(value < -99999.9 || value > 99999.9) value=0;
                const float midx=(b[0]+b[2])*0.5f,midy=(b[1]+b[3])*0.5f;
                switch(p->use_center) {
                    case 3:center={b[0],b[3],0};break;
                    case 4:center={midx,b[3],0};break;
                    case 5:center={b[2],b[3],0};break;
                    case 6:center={b[0],0,0};break;
                    case 7:center={midx,0,0};break;
                    case 8:center={b[2],0,0};break;
                    case 9:center={b[0],midy,0};break;
                    case 10:center={midx,midy,0};break;
                    case 11:center={b[2],midy,0};break;
                    case 12:center={b[0],b[1],0};break;
                    case 13:center={midx,b[1],0};break;
                    case 14:center={b[2],b[1],0};break;
                }
            }
            auto compensation=center;
            if(p->center_updates_position) {
                // Matrix Rx*Ry*Rz*S applies scale then Z/Y/X to a vector.
                if(p->use_scaling) {compensation.x*=p->scaling.x;compensation.y*=p->scaling.y;compensation.z*=p->scaling.z;}
                if(p->use_rotation) {
                    const auto angle=[](float degrees){return degrees*std::numbers::pi/180.0;};
                    const auto z=angle(p->rotation.z),y=angle(p->rotation.y),x=angle(p->rotation.x);
                    auto v=compensation;
                    compensation={float(std::cos(z)*v.x-std::sin(z)*v.y),float(std::sin(z)*v.x+std::cos(z)*v.y),v.z};
                    v=compensation;
                    compensation={float(std::cos(y)*v.x+std::sin(y)*v.z),v.y,float(-std::sin(y)*v.x+std::cos(y)*v.z)};
                    v=compensation;
                    compensation={v.x,float(std::cos(x)*v.y-std::sin(x)*v.z),float(std::sin(x)*v.y+std::cos(x)*v.z)};
                }
            }
            position.x+=compensation.x;position.y+=compensation.y;position.z+=compensation.z;
            center={-center.x,-center.y,-center.z};
        }
    }
    for(auto v:{position,rotation,scale,center})
        if(!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z)) throw std::runtime_error("nonfinite character transform");
    result.position=position;result.rotation=rotation;result.scaling=scale;result.center=center;
    return result;
}
std::array<int,3> text_tree_statistics(const Font& font,const std::vector<PlacedCharacter>& placed,unsigned front_lod,std::optional<unsigned> shadow_lod) {
    std::array<int,3> total{0,0,0};
    const auto chain=[&](unsigned lod) {
        if(lod>6) throw std::runtime_error("invalid text statistics detail level");
        // init_rebuild_vars 4AA290 makes the first character container (and the first shadow container) before any character;
        // every container counts in _get_statistics, the inactive ones too.
        total[0]+=int(std::max<std::size_t>(placed.size(),1));
        for(const auto& character:placed) {
            const auto code=int(character.code);
            const CachedFontGeometry* geometry=nullptr;
            if(code>=font.first_character && code<=font.last_character) {
                if(code<0 || std::size_t(code)>=font.characters.size()) throw std::runtime_error("text statistics: character outside the font's table");
                if(font.characters[std::size_t(code)].geometry.present) geometry=&font.characters[std::size_t(code)].geometry;
            } else if(font.which_font>0) {
                // Fonts::Get_Geometry 482B60 -> Truetype::Get_Geometry: tessellated at run time, its EV_SUBGEOM levels are not stored
                throw std::runtime_error("text statistics of a character outside the font's stored range (Truetype::Get_Geometry) not reconstructed");
            }
            if(!geometry) continue;  // null EV_GEOM: the container counts, no vertices, the level is not lowered
            const auto level=[&](unsigned l)->const CachedFontSubgeometry* {
                const auto it=geometry->subgeometry.find({2,l});
                return it==geometry->subgeometry.end()?nullptr:&it->second;
            };
            // _get_statistics 00589560: while lod > 0 and standard[lod].cur_no_floats == 0, --lod; the lowered level goes on to the next sibling
            while(lod>0) {
                const auto* sub=level(lod);
                if(sub && sub->word_count) break;
                --lod;
            }
            // EV_SUBGEOM::get_statistics 004B55A0: one primitive per command, its vertex count
            if(const auto* sub=level(lod)) for(const auto& batch:sub->batches) {
                if(batch.primitive>9) throw std::runtime_error("text statistics: unknown EV_SUBGEOM command");
                ++total[2];total[1]+=int(batch.vertices.size());
            }
        }
    };
    chain(front_lod);
    if(shadow_lod) chain(*shadow_lod);
    return total;
}
std::vector<unsigned> plain_text_codes(std::string_view text) {
    const auto terminated_size=text.size()+(text.empty() || text.back()!=10);
    if(terminated_size>18 && text.starts_with("\xff\xff\xff"))
        throw std::runtime_error("formatted text requires format reconstruction");
    std::vector<unsigned> codes;
    // GEOM_TEXT_REBUILD::buildFontCodeList 4A9F40, font code 0.
    for(unsigned char c:text) if(c>=32 || c==10) codes.push_back(c);
    if(codes.empty() || codes.back()!=10) codes.push_back(10);
    return codes;
}
std::vector<PlacedCharacter> layout_plain_text(const Font& font,std::string_view text,const PlainTextOptions& o) {
    if(o.horizontal!=1 && o.horizontal!=2 && o.horizontal!=3 && o.horizontal!=7)
        throw std::runtime_error("unsupported plain-text horizontal alignment");
    if(o.vertical<3 || o.vertical>6) throw std::runtime_error("unsupported plain-text vertical alignment");
    if(!std::isfinite(o.kerning) || !std::isfinite(o.line_spacing) || !std::isfinite(o.word_spacing))
        throw std::runtime_error("nonfinite text spacing");
    for(auto value:font.bounds) if(!std::isfinite(value)) throw std::runtime_error("nonfinite font bounds");
    if(o.box_active && (!std::isfinite(o.box_width) || !std::isfinite(o.box_height)))
        throw std::runtime_error("nonfinite text box");
    auto codes=plain_text_codes(text);
    std::vector<PlacedCharacter> result;
    float last_baseline=0;
    // Rebuild 4AE870 performs a second pass after word-break substitutions.
    for(unsigned pass=0;pass<2;++pass) {
    result.clear();last_baseline=0;
    std::size_t line_begin=0;
    std::size_t remembered_word=0,remembered_result=0;
    float remembered_x=0;
    bool redo=false;
    float x=0,y=0,align_x=0;
    bool align_found=false;
    const float line_advance=o.line_spacing+(font.bounds[3]-font.bounds[1]);
    const auto newline=[&] {
            float shift=0;
            if(o.horizontal==2) shift=x;
            if(o.horizontal==3) shift=x*0.5f;
            if(o.horizontal==7) shift=align_found?align_x:x;
            for(auto j=line_begin;j<result.size();++j) result[j].x-=shift;
            line_begin=result.size();x=0;y-=line_advance;
            if(o.horizontal==7 && align_found) align_found=false;
            remembered_word=0;remembered_x=0;
    };
    for(std::size_t i=0;i<codes.size();++i) {
        const auto code=codes[i];
        if(code==10) {
            newline();
            continue;
        }
        if(code==o.alignment_character) {align_found=true;align_x=x;}
        if(o.box_active) {
            const float bottom=font.bounds[1]+y-font.bounds[3];
            if(-o.box_height>bottom) break;
            float right=0;
            if(font.outline_done) {
                if(code>=unsigned(font.first_character) && code<=unsigned(font.last_character)) right=font.characters[code].bounds[2];
                else if(font.which_font>0) {
                    if(const auto* glyph=find_font_character(font,code);glyph && glyph->code!=0) right=glyph->bounds[2];
                }
            }
            if(!std::isfinite(right)) throw std::runtime_error("nonfinite glyph bound");
            const float edge=right+x;
            if(o.wrap_any_character) {
                if(edge>o.box_width && code!=32) {
                    if(-o.box_height>bottom-line_advance) break;
                    newline(); // same character, no change to its property index
                }
            } else if(remembered_word && edge>o.box_width && !(code==32 && i+1<codes.size() && codes[i+1]==10)) {
                redo=true;
                const auto wrap=code==32?i:remembered_word;
                codes[wrap]=10;
                if(code!=32) {result.resize(remembered_result);x=remembered_x;}
                remembered_word=0;
                i=wrap-1; // next iteration processes the substituted newline
                continue;
            }
        }
        if(code==32) {remembered_word=i;remembered_result=result.size();remembered_x=x;}
        result.push_back({code,x,y,i});last_baseline=y;
        if(code==32) x+=o.word_spacing;
        if(i+1<codes.size()) {
            float advance;
            if(o.fixed_kerning) {
                const auto& bounds=font.characters[110].bounds;
                advance=bounds[0]+bounds[2];
                if(advance==0) advance=40;
            } else {
                const bool has_property=i<o.character_kerning.size();
                const auto next=!has_property && code==32 && codes[i+1]==10?code:codes[i+1];
                advance=font_pair_advance(font,code,next);
                if(has_property) advance+=o.character_kerning[i];
            }
            if(!std::isfinite(advance)) throw std::runtime_error("nonfinite text advance");
            x+=advance+o.kerning;
        }
    }
    float shift_y=0;
    if(o.vertical==3) shift_y=(font.bounds[1]+last_baseline+font.bounds[3])*-0.5f;
    if(o.vertical==4) shift_y=-font.bounds[3];
    if(o.vertical==5) shift_y=-(font.bounds[1]+last_baseline);
    for(auto& character:result) character.y+=shift_y;
    if(!redo) break;
    }
    return result;
}
}
