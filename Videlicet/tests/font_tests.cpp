#include "videlicet/font.hpp"
#include "videlicet/peak_writer.hpp"
#include "videlicet/text.hpp"
#include "videlicet/text_effect.hpp"
#include "text_effect_fixture.hpp"
#include "text_effect_scale_rotate_fixture.hpp"
#include "text_effect_arrange_fixture.hpp"
#include <bit>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace videlicet;
void check(bool value) {if(!value) throw std::runtime_error("font assertion failed");}
double area(const std::vector<render::FontPrimitive>& mesh) {
    double sum=0;
    for(const auto& batch:mesh) {
        const auto triangle=[&](std::size_t a,std::size_t b,std::size_t c) {
            const auto& p=batch.vertices[a];const auto& q=batch.vertices[b];const auto& r=batch.vertices[c];
            sum+=std::abs((q[0]-p[0])*(r[1]-p[1])-(q[1]-p[1])*(r[0]-p[0]))*0.5;
        };
        if(batch.mode==4) {for(std::size_t i=0;i+2<batch.vertices.size();i+=3) triangle(i,i+1,i+2);}
        else if(batch.mode==5) {for(std::size_t i=2;i<batch.vertices.size();++i) triangle(i-2,i-1,i);}
        else if(batch.mode==6) {for(std::size_t i=2;i<batch.vertices.size();++i) triangle(0,i-1,i);}
        else check(false);
    }
    return sum;
}
int main(int argc,char** argv) {
    try {
        test_text_effect_branches();
        test_text_effect_scale_rotate();
        test_text_effect_arrange();
        {
            scene::Scene scene;scene.containers.resize(1);scene.containers[0].text_state.emplace();
            auto& text=*scene.containers[0].text_state;text.text="A B";
            text.character_properties.resize(3);text.character_properties[0].kerning=7;
            scene::FunctionPlugin p;p.name="TFxAlpha";p.container=0;
            p.parameters={{"progress",1,50.0f},{"interpolate",5,std::uint32_t(0)}};
            scene.function_plugins.push_back(p);
            auto out=render::text_effect_properties(runtime::Instance(scene),0);
            check(out.size()==4 && out[0].alpha>0.49f && out[0].alpha<0.51f && std::abs(out[2].alpha)<1e-5);
            check(out[1].alpha==1 && out[0].use_alpha==2 && out[0].kerning==7);
            check(text.character_properties[0].use_alpha==0);
            scene.function_plugins[0].parameters.push_back({"direction",5,std::uint32_t(1)});
            out=render::text_effect_properties(runtime::Instance(scene),0);
            check(std::abs(out[0].alpha)<1e-5 && out[2].alpha>0.49f && out[2].alpha<0.51f);
            scene.function_plugins[0].parameters.back().value=std::uint32_t(3);
            scene.function_plugins[0].parameters.push_back({"alpha_begin",1,20.0f});
            scene.function_plugins[0].parameters.push_back({"alpha_end",1,80.0f});
            out=render::text_effect_properties(runtime::Instance(scene),0);
            check(std::abs(out[0].alpha-0.5f)<1e-6 && std::abs(out[1].alpha-0.8f)<1e-6);
            scene.function_plugins[0].parameters.push_back({"iTextOrder",5,std::uint32_t(1)});
            bool rejected=false;
            try {(void)render::text_effect_properties(runtime::Instance(scene),0);}catch(const std::runtime_error&) {rejected=true;}
            check(rejected);
        }
        peak::File file;file.header.kind="Peak_Font";
        const auto field=[&](unsigned tag,std::vector<std::uint8_t> bytes) {
            file.payload.insert(file.payload.end(),{254,11,static_cast<std::uint8_t>(tag)});
            for(auto b:bytes) {file.payload.push_back(b);if(b==254) file.payload.push_back(254);}
            file.payload.insert(file.payload.end(),{254,244,static_cast<std::uint8_t>(~tag)});
        };
        field(0x1a,{1,0,0,0});field(0x23,{1,0,0,0});field(0x1c,{1,0,0,0});
        field(0x24,{0,0,0,0});field(0x1f,{2,0});
        field(0x20,{255,255,10,0});field(0x21,{20,0,30,0});field(0x22,{1,0,0,0});
        field(0x27,{1,0,65,0,1,0});field(0x1d,{0,0,32,65});
        field(3,{1,0,0,0});field(7,{32,0});field(8,{255,0});
        field(0xc,{65,0,0,0});field(0xf,{0,0,64,65,0,0,0,0});
        const auto font=render::decode_font(file);
        check(font.glyphs.size()==2 && font.glyph_index_map.at(65)==1 && font.glyphs[1].advance==10);
        check(font.first_character==32 && font.last_character==255 && render::font_character_advance(font,65)==12);
        check(font.glyphs[1].contours[0].x[0]==-1 && font.glyphs[1].contours[0].flags[1]==0);
        {
            // load_font_file: decoded once per file and shared, exactly decode_font(peak::load(path)).
            const auto dir=std::filesystem::temp_directory_path()/"videlicet_font_cache_test";
            std::filesystem::create_directories(dir);
            const auto write_font=[&](const std::filesystem::path& path,const peak::File& source) {
                const auto bytes=peak::encode_file(peak::Header{7,"Peak_Font","2.8",102400,1},source.payload);
                std::ofstream out(path,std::ios::binary);
                out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
            };
            write_font(dir/"a.peak",file);
            const auto first=render::load_font_file(dir/"a.peak");
            check(first->glyphs.size()==font.glyphs.size() && first->glyph_index_map==font.glyph_index_map &&
                  first->glyphs[1].advance==font.glyphs[1].advance && first->first_character==32);
            check(render::load_font_file(dir/"a.peak")==first); // the second request is the same decode
            // A replaced file (new size) is decoded again, never served stale.
            auto longer=file;
            longer.payload.insert(longer.payload.end(),{254,11,0x2a,5,0,0,0,254,244,static_cast<std::uint8_t>(~0x2a)});
            write_font(dir/"a.peak",longer);
            const auto replaced=render::load_font_file(dir/"a.peak");
            check(replaced!=first && replaced->texture_flags==5);
            bool missing=false;try {(void)render::load_font_file(dir/"absent.peak");}catch(const std::exception&) {missing=true;}
            check(missing);
            std::filesystem::remove_all(dir);
        }
        field(0x23,{5,0,0,0});bool rejected=false;
        try {(void)render::decode_font(file);}catch(const std::exception&){rejected=true;}
        check(rejected);
        render::Font lookup;lookup.glyphs.resize(3);
        lookup.glyphs[0].code=65;lookup.glyphs[1].code=66;lookup.glyphs[2].code=67;
        lookup.glyph_index_map.emplace(99,0);
        check(render::find_font_character(lookup,65)==&lookup.glyphs[0]);
        check(render::find_font_character(lookup,99)==nullptr);
        check(render::find_font_character(lookup,67)==nullptr);
        lookup.outline_done=true;lookup.first_character=32;lookup.last_character=255;
        lookup.characters[65].advance[0]=12;
        lookup.pair_advances.resize(65536);lookup.pair_advances[65*256+66]=9;
        check(render::font_character_advance(lookup,65)==12);
        check(render::font_pair_advance(lookup,65,66)==9);
        check(render::font_pair_advance(lookup,65,300)==12);
        lookup.glyphs[0].code=300;lookup.glyphs[0].advance=20;lookup.glyphs[1].code=301;
        lookup.which_font=1;
        check(render::font_pair_advance(lookup,300,65)==20);
        lookup.outline_done=false;
        check(render::font_pair_advance(lookup,65,66)==0);
        const auto outline=render::flatten_font_contour({{0,100,0},{0,0,0},{1,1,1}},1);
        check(outline.size()==3 && outline[1][0]==10 && outline[2][0]==0);
        const auto curve=render::flatten_font_contour({{0,50,100},{0,100,0},{1,0,1}},10);
        check(curve.size()==5 && curve.front()[0]==10 && curve.back()[0]==0);
        check(curve[2][0]==5 && curve[2][1]==5);
        const auto implied=render::flatten_font_contour({{0,20,80,100},{0,80,80,0},{1,0,0,1}},10);
        check(implied.front()[0]==10 && implied.back()[0]==0);
        const auto cubic=render::flatten_font_contour({{0,0,100,100},{0,100,100,0},{1,2,2,1}},10);
        check(cubic.front()[0]==10 && cubic.back()[0]==0 && cubic[cubic.size()/2][1]==7.5f);
        // Preserve the original midpoint-only flatness test, including inflections.
        const auto inflection=render::flatten_font_contour({{0,0,100,100},{0,-100,100,0},{1,2,2,1}},1);
        check(inflection.size()==2);
        const render::FontOutline outer{{0,0},{10,0},{10,10},{0,10},{0,0}};
        const render::FontOutline hole{{2,2},{8,2},{8,8},{2,8},{2,2}};
        check(area(render::tessellate_font_outlines({outer,hole}))==64);
        check(area(render::tessellate_font_outlines({{{0,0},{10,10},{0,10},{10,0}}}))==50);
        check(render::tessellate_font_outlines({}).empty());
        {
            peak::File atlas_file;atlas_file.header.kind="Peak_Font";
            const auto leaf=[&](unsigned group,unsigned tag,std::initializer_list<std::uint8_t> bytes) {
                atlas_file.payload.insert(atlas_file.payload.end(),{254,std::uint8_t(group),std::uint8_t(tag)});
                for(auto b:bytes) {atlas_file.payload.push_back(b);if(b==254) atlas_file.payload.push_back(254);}
                atlas_file.payload.insert(atlas_file.payload.end(),{254,std::uint8_t(255-group),std::uint8_t(255-tag)});
            };
            for(unsigned slot=0;slot<5;++slot) {
                atlas_file.payload.insert(atlas_file.payload.end(),{254,11,std::uint8_t(0x12+slot),254,7,0});
                leaf(7,1,{2,0,0,0,1,0,0,0});leaf(7,2,{6,25,0,0});
                leaf(7,6,{std::uint8_t(slot),254});
                atlas_file.payload.insert(atlas_file.payload.end(),{254,248,255,254,244,std::uint8_t(255-0x12-slot)});
            }
            const auto decoded=render::decode_font(atlas_file);
            check(decoded.texture_flags==5 && decoded.has_texture(0) && decoded.has_texture(4));
            check(!decoded.has_texture(5) && !decoded.has_texture(0xffffffffu));
            leaf(11,0x2a,{0,0,0,0});
            const auto disabled=render::decode_font(atlas_file);
            check(!disabled.has_texture(0) && !disabled.atlases[0].alpha.empty());
            leaf(11,0x2a,{4,0,0,0});
            check(render::decode_font(atlas_file).has_texture(1)); // any nonzero flags enable textures
            check(!render::Font{}.has_texture(1));
            for(unsigned slot=0;slot<5;++slot)
                check(decoded.atlases[slot].width==2 && decoded.atlases[slot].alpha==std::vector<std::uint8_t>{std::uint8_t(slot),254});
            // Actual fonts leave successive B12..B16 records nested in the
            // parsed tree. Do not let the last shadow replace earlier images.
            atlas_file.payload.clear();
            for(unsigned slot=0;slot<5;++slot) {
                atlas_file.payload.insert(atlas_file.payload.end(),{254,11,std::uint8_t(0x12+slot),
                    254,11,std::uint8_t(0x12+slot),254,7,0});
                leaf(7,1,{2,0,0,0,1,0,0,0});leaf(7,2,{6,25,0,0});
                leaf(7,6,{std::uint8_t(slot),254});
                atlas_file.payload.insert(atlas_file.payload.end(),{254,248,255});
            }
            for(int slot=4;slot>=0;--slot) for(unsigned wrapper=0;wrapper<2;++wrapper)
                atlas_file.payload.insert(atlas_file.payload.end(),{254,244,std::uint8_t(255-0x12-slot)});
            const auto nested_atlases=render::decode_font(atlas_file);
            for(unsigned slot=0;slot<5;++slot)
                check(nested_atlases.atlases[slot].alpha==decoded.atlases[slot].alpha);
            render::CachedFontSubgeometry quad;quad.draw_mode=3;
            quad.batches.push_back({9,std::vector<render::CachedFontVertex>(4)});
            quad.batches[0].vertices[0].texture={-1,32767};
            check(render::font_atlas_quad(quad)->texture_coordinates[0]==std::array<float,2>{-1,32767});
            quad.batches[0].primitive=7;check(!render::font_atlas_quad(quad));
        }
        const auto cached_file=[](unsigned mode,bool truncated,bool nested=false) {
            peak::File f;f.header.kind="Peak_Font";
            const auto open=[&](unsigned g,unsigned t) {f.payload.insert(f.payload.end(),{254,static_cast<std::uint8_t>(g),static_cast<std::uint8_t>(t)});};
            const auto close=[&](unsigned g,unsigned t) {open(255-g,255-t);};
            const auto raw=[&](std::uint32_t v,unsigned bytes=4) {
                for(unsigned i=0;i<bytes;++i) {auto b=static_cast<std::uint8_t>(v>>(8*i));f.payload.push_back(b);if(b==254) f.payload.push_back(b);}
            };
            open(11,0xc);raw(65);close(11,0xc);
            open(2,0x30);open(2,2);
            open(2,0x10);raw(3);if(!nested) close(2,0x10);
            open(2,0x31);open(2,0x32);raw(mode,1);if(!nested) close(2,0x32);
            const bool tx=mode==2 || mode==3 || mode>=6;
            const unsigned words=5+(tx?1:0)+(mode>=4?1:0)+(mode&1?2:0);
            open(2,0x33);raw(words);if(!nested) close(2,0x33);
            open(2,0x34);raw(4);raw(truncated?2:1);
            if(tx) {raw(0xffff,2);raw(123,2);}
            if(mode>=4) raw(0x12345678);
            if(mode&1) {raw(0,2);raw(0,2);raw(32767,2);raw(0,2);}
            raw(std::bit_cast<std::uint32_t>(1.0f));raw(std::bit_cast<std::uint32_t>(2.0f));raw(0);
            close(2,0x34);
            if(nested) {close(2,0x33);close(2,0x32);}
            close(2,0x31);if(nested) close(2,0x10);
            close(2,2);close(2,0x30);
            return f;
        };
        for(unsigned mode=0;mode<8;++mode) {
            const auto cache=render::decode_font(cached_file(mode,false));
            const auto& sub=cache.characters[65].geometry.subgeometry.at({2,3});
            check(sub.draw_mode==mode && sub.batches.size()==1 && sub.batches[0].primitive==4);
            const auto& v=sub.batches[0].vertices.at(0);
            check(v.position==std::array<float,3>{1,2,0});
            if(mode==2 || mode==3 || mode>=6) check(v.texture[0]==-1 && v.texture[1]==123);
            if(mode>=4) check(v.color==0x12345678);
            if(mode&1) check(v.normal[2]==32767);
        }
        rejected=false;
        try {(void)render::decode_font(cached_file(7,true));}catch(const std::exception&){rejected=true;}
        check(rejected);
        {
            auto f=cached_file(0,false);
            const auto append=[&](unsigned tag,std::vector<std::uint8_t> data) {
                std::vector<std::uint8_t> field{254,2,std::uint8_t(tag)};
                for(auto b:data) {field.push_back(b);if(b==254) field.push_back(b);}
                field.insert(field.end(),{254,253,std::uint8_t(255-tag)});
                f.payload.insert(f.payload.end()-3,field.begin(),field.end());
            };
            const auto vector=[](float x,float y,float z) {
                std::vector<std::uint8_t> out;
                for(float v:{x,y,z}) {const auto n=std::bit_cast<std::uint32_t>(v);for(unsigned k=0;k<4;++k) out.push_back(std::uint8_t(n>>(8*k)));}
                return out;
            };
            append(0x35,vector(-10,-20,-30));append(0x36,vector(10,20,30));
            auto geom=render::decode_font(f).characters[65].geometry;
            check(geom.bounds_override==std::array<bool,3>{false,true,false});
            auto bounds=render::font_geometry_bounds(geom,3);
            check(bounds.first==std::array<float,3>{1,-20,0} && bounds.second==std::array<float,3>{1,20,0});
            append(0x73,{1});append(0x74,{0});append(0x75,{1});
            geom=render::decode_font(f).characters[65].geometry;
            bounds=render::font_geometry_bounds(geom,4); // downward LOD search
            check(bounds.first==std::array<float,3>{-10,2,-30} && bounds.second==std::array<float,3>{10,2,30});
            append(0x35,vector(-11,-22,-33));
            geom=render::decode_font(f).characters[65].geometry;
            check(!geom.bounds_override[1]); // already enabled X/Z prevent legacy Y fallback
            bounds=render::font_geometry_bounds(geom,0); // empty lane still applies enabled axes
            check(bounds.first==std::array<float,3>{-11,0,-33});
            append(0x73,{});bool bad=false;
            try {(void)render::decode_font(f);}catch(const std::runtime_error&) {bad=true;}
            check(bad);
        }
        check(render::decode_font(cached_file(7,false,true)).characters[65].geometry.subgeometry.at({2,3}).batches.at(0).vertices.at(0).color==0x12345678);
        render::CachedFontGeometry levels;
        levels.subgeometry[{2,1}].word_count=2;
        levels.subgeometry[{2,3}].word_count=0;
        levels.subgeometry[{2,5}].word_count=2;
        check(render::select_font_subgeometry(levels,2,4)==&levels.subgeometry.at({2,1}));
        check(render::select_font_subgeometry(levels,2,5)==&levels.subgeometry.at({2,5}));
        check(render::select_font_subgeometry(levels,2,0)==nullptr);
        check(render::select_font_subgeometry(levels,1,5)==nullptr);
        levels.subgeometry[{0x12,0}].word_count=2;
        check(render::select_font_subgeometry(levels,0x12,5)==&levels.subgeometry.at({0x12,0}));
        render::Font metrics;metrics.outline_done=true;metrics.first_character=32;metrics.last_character=127;
        metrics.bounds={0,-2,10,8};metrics.pair_advances.resize(65536,9);
        metrics.characters[65].advance[0]=12;metrics.characters[66].advance[0]=10;
        render::PlainTextOptions options;options.horizontal=3;options.line_spacing=2;
        {
            auto byte_metrics=metrics;byte_metrics.last_character=255;
            render::PlainTextOptions bytes;
            const auto symbols=render::layout_plain_text(byte_metrics,"\xb0\xba",bytes);
            check(symbols.size()==2 && symbols[0].code==176 && symbols[1].code==186 &&
                  symbols[0].index==0 && symbols[1].index==1 && symbols[1].x==9);
            const auto literal=render::layout_plain_text(byte_metrics,"\xc2\xb0",bytes);
            check(literal.size()==2 && literal[0].code==194 && literal[1].code==176);
            const auto filtered=render::layout_plain_text(byte_metrics,"\r\xb0\t\n\xba",bytes);
            check(filtered.size()==2 && filtered[0].index==0 && filtered[1].index==2 && filtered[1].y==-10);
            const auto all_bytes=render::layout_plain_text(byte_metrics,"\x80\xff",bytes);
            check(all_bytes.size()==2 && all_bytes[0].code==128 && all_bytes[1].code==255);
            bool formatted=false;
            try {(void)render::layout_plain_text(byte_metrics,std::string(18,char(255)),bytes);}
            catch(const std::runtime_error&) {formatted=true;}
            check(formatted);
            check(render::layout_plain_text(byte_metrics,std::string(17,char(255)),bytes).size()==17);
        }
        const auto placed=render::layout_plain_text(metrics,"AB\nA",options);
        check(placed.size()==3 && placed[0].x==-9.5f && placed[1].x==-0.5f && placed[2].x==-6);
        check(placed[0].y==0 && placed[2].y==-12);
        check(render::layout_plain_text(metrics,"AB\nA\n",options)[2].x==placed[2].x);
        options.vertical=5;
        check(render::layout_plain_text(metrics,"AB\nA",options)[2].y==2);
        options.horizontal=1;options.vertical=6;options.word_spacing=3;
        check(render::layout_plain_text(metrics," A",options)[1].x==12);
        options.fixed_kerning=true;options.kerning=1;
        check(render::layout_plain_text(metrics,"AB",options)[1].x==41);
        options.fixed_kerning=false;options.kerning=0;options.character_kerning={2,0,0,4};
        const auto kerned=render::layout_plain_text(metrics,"AB\nAB",options);
        check(kerned[1].x==11 && kerned[3].x==13 && kerned[2].index==3);
        options.fixed_kerning=true;
        check(render::layout_plain_text(metrics,"AB",options)[1].x==40);
        {
            auto boxed=metrics;boxed.characters[65].bounds={0,-2,8,8};boxed.characters[66].bounds={0,-2,8,8};
            render::PlainTextOptions box;box.box_active=true;box.box_width=20;box.box_height=30;
            const auto words=render::layout_plain_text(boxed,"AB AB",box);
            check(words.size()==4 && words[2].index==3 && words[2].x==0 && words[2].y==-10);
            check(words[3].index==4 && words[3].x==9);
            box.box_height=10;
            check(render::layout_plain_text(boxed,"AB AB",box).size()==2);
            box.box_height=9;
            check(render::layout_plain_text(boxed,"A",box).empty());
            box.box_height=30;box.box_width=1;
            check(render::layout_plain_text(boxed,"AB",box).size()==2); // no word break inside a long word
            box.box_width=17;box.wrap_any_character=true;
            const auto characters=render::layout_plain_text(boxed,"ABA",box);
            check(characters.size()==3 && characters[1].y==0 && characters[2].x==0 && characters[2].y==-10);
            check(characters[2].index==2);
            box.box_height=10;
            check(render::layout_plain_text(boxed,"ABA",box).size()==2);
            box.box_height=30;box.box_width=20;box.wrap_any_character=false;box.horizontal=3;
            const auto centered=render::layout_plain_text(boxed,"AB AB",box);
            check(centered[0].x==centered[2].x && centered[1].x==centered[3].x);
        }
        {
            scene::Container::TextState::CharacterProperties p;
            render::PlacedCharacter character{65,10,20,0};
            p.use_position=2;p.position={3,4,5};p.use_rotation=1;p.rotation={0,0,90};
            p.use_scaling=2;p.scaling={2,3,1};
            auto transform=render::character_transform(character,metrics,&p);
            check(transform.position->x==13 && transform.position->y==24 && transform.position->z==5 && transform.scaling->x==2);
            p.use_position=1;
            check(render::character_transform(character,metrics,&p).position->x==3);
            p.use_position=0;p.use_center=1;p.center={2,1,0};
            transform=render::character_transform(character,metrics,&p);
            check(transform.position->x==12 && transform.position->y==21 && transform.center->x==-2);
            p.center_updates_position=true;
            transform=render::character_transform(character,metrics,&p);
            check(std::abs(transform.position->x-7)<1e-5 && std::abs(transform.position->y-24)<1e-5);
            metrics.characters[65].bounds={2,-4,10,12};
            p={};p.use_center=10;
            transform=render::character_transform(character,metrics,&p);
            check(transform.center->x==-6 && transform.center->y==-4 && transform.position->x==16);
            p.use_center=7;
            check(render::character_transform(character,metrics,&p).center->y==0);
            scene::Container::TextState shadow;shadow.shadow_direction=90;shadow.shadow_distance=4;shadow.shadow_z=-2;
            const auto shifted=render::text_shadow_transform(transform,shadow);
            check(std::abs(shifted.position->x-transform.position->x)<1e-5 &&
                  shifted.position->y==transform.position->y+4 && shifted.position->z==transform.position->z-2);
            check(shifted.center->x==transform.center->x && shifted.rotation->z==transform.rotation->z);
        }
        {
            // STATISTICS GET of a text: CONTAINER::get_statistics_local 0058A0E0 / _get_statistics 00589560 over the GEOM_TEXT tree
            render::Font font;font.first_character=32;font.last_character=126;font.which_font=0;
            const auto level=[](unsigned batches,unsigned vertices) {
                render::CachedFontSubgeometry sub;sub.word_count=batches?1:0;
                for(unsigned b=0;b<batches;++b) {render::CachedFontBatch batch;batch.primitive=5;batch.vertices.resize(vertices);sub.batches.push_back(batch);}
                return sub;
            };
            // 'A': levels 0..3 (3: 2 strips of 10), 'B': levels 0..1 only (1: 1 strip of 6, 0: 1 strip of 4), ' ': stored but empty, '~': no 0230 block
            auto& a=font.characters['A'].geometry;a.present=true;
            a.subgeometry[{2,0}]=level(1,4);a.subgeometry[{2,1}]=level(1,5);a.subgeometry[{2,3}]=level(2,10);a.subgeometry[{1,3}]=level(7,7);
            auto& b=font.characters['B'].geometry;b.present=true;b.subgeometry[{2,0}]=level(1,4);b.subgeometry[{2,1}]=level(1,6);
            font.characters[' '].geometry.present=true;
            const auto placed=[](std::string_view text) {
                std::vector<render::PlacedCharacter> out;
                for(std::size_t i=0;i<text.size();++i) out.push_back({unsigned(static_cast<unsigned char>(text[i])),0,0,i});
                return out;
            };
            // one container per character, level 3 found for A; B lowers the level to 1 and the next A is counted at 1 (the lowered level goes on)
            check(render::text_tree_statistics(font,placed("ABA"),3,std::nullopt)==std::array<int,3>{3,2*10+6+5,2+1+1});
            // the empty space lowers the level to 0 for everything after it; '~' (null geometry) counts only its container and lowers nothing
            check(render::text_tree_statistics(font,placed("A A"),3,std::nullopt)==std::array<int,3>{3,20+4,2+1});
            check(render::text_tree_statistics(font,placed("A~A"),3,std::nullopt)==std::array<int,3>{3,40,4});
            // an empty text keeps the container of init_rebuild_vars; a drop shadow doubles the tree, counted from its own level
            check(render::text_tree_statistics(font,placed(""),3,std::nullopt)==std::array<int,3>{1,0,0});
            check(render::text_tree_statistics(font,placed("A"),3,std::optional<unsigned>(0))==std::array<int,3>{2,10+10+4,2+1});
            // the outline lane (1) is never counted; a character outside the stored range of a TrueType font is an explicit stop
            font.which_font=1;bool stopped=false;
            try {(void)render::text_tree_statistics(font,placed("\x7f"),0,std::nullopt);} catch(const std::runtime_error&) {stopped=true;}
            check(stopped);
        }
        if(argc==2) {
            std::size_t count=0,glyphs=0,contours=0,vertices=0,mesh_vertices=0,cached_vertices=0,cached_characters=0,atlases=0,atlas_bytes=0,bound_overrides=0;
            for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
                if(entry.path().extension()!=".peak") continue;
                render::Font loaded;
                try {loaded=render::decode_font(peak::load(entry.path()));}
                catch(const std::exception& e) {throw std::runtime_error(entry.path().string()+": "+e.what());}
                ++count;glyphs+=loaded.glyphs.size();
                for(const auto& atlas:loaded.atlases) if(!atlas.alpha.empty()) {++atlases;atlas_bytes+=atlas.alpha.size();}
                for(const auto& character:loaded.characters) {
                    for(bool enabled:character.geometry.bounds_override) bound_overrides+=enabled;
                    if(!character.geometry.subgeometry.empty()) ++cached_characters;
                    for(const auto& [key,sub]:character.geometry.subgeometry)
                        for(const auto& batch:sub.batches) cached_vertices+=batch.vertices.size();
                }
                for(const auto& glyph:loaded.glyphs) {
                    contours+=glyph.contours.size();
                    for(const auto& contour:glyph.contours) vertices+=render::flatten_font_contour(contour,1).size();
                    for(const auto& batch:render::font_glyph_mesh(glyph,1)) mesh_vertices+=batch.vertices.size();
                }
            }
            std::cout<<"fonts="<<count<<" glyph_slots="<<glyphs<<" contours="<<contours<<" outline_vertices="<<vertices<<" mesh_vertices="<<mesh_vertices<<" cached_characters="<<cached_characters<<" cached_vertices="<<cached_vertices<<"\n";
            std::cout<<"atlases="<<atlases<<" alpha_bytes="<<atlas_bytes<<"\n";
            std::cout<<"enabled_glyph_bound_axes="<<bound_overrides<<"\n";
        }
    }catch(const std::exception& e) {std::cerr<<e.what()<<"\n";return 1;}
}
