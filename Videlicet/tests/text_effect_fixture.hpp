#pragma once
#include "videlicet/text_effect.hpp"
#include "../src/text_effect_random.hpp"
#include "../src/text_effect_order.hpp"
#include "videlicet/font.hpp"
#include "videlicet/text.hpp"
#include <cmath>
#include <stdexcept>

inline void test_text_effect_branches() {
    using namespace videlicet;
    {
        const std::vector<std::array<float,2>> points{{10,0},{0,0},{0,20},{10,20}};
        const std::vector<std::vector<std::size_t>> expected{{2,3,1,0},{3,2,0,1},{3,0,2,1},{0,3,1,2}};
        for(unsigned mode=0;mode<4;++mode)
            if(render::detail::textfx_position_order(points,4,4,mode)!=expected[mode])
                throw std::runtime_error("TFxAlpha position selection axis order differs");
        const std::vector<std::array<float,2>> ties{{0,0},{0,0},{1,4}};
        if(render::detail::textfx_position_order(ties,4,4,0)!=std::vector<std::size_t>{0,1,2})
            throw std::runtime_error("TFxAlpha inclusive tolerance or tie ordering differs");
        scene::Scene source;source.containers.resize(1);source.containers[0].text_state.emplace();
        auto& text=*source.containers[0].text_state;text.text="AB";text.orientation=1;text.vertical_orientation=6;
        render::Font font;font.outline_done=true;font.first_character=0;font.last_character=255;
        font.characters[77].bounds={0,0,8,10};
        font.characters[65].advance[0]=10;font.characters[66].advance[0]=10;
        font.pair_advances.resize(65536,10);
        scene::FunctionPlugin p;p.name="TFxAlpha";p.container=0;
        p.parameters={{"iTextOrder",5,std::uint32_t(1)},{"text_dir_ltr",5,std::uint32_t(1)},
            {"progress",1,50.f},{"interpolate",5,std::uint32_t(0)}};
        source.function_plugins.push_back(p);
        const auto out=render::text_effect_properties(runtime::Instance(source),0,&font);
        if(out.size()!=3 || std::abs(out[0].alpha)>1e-5 || std::abs(out[1].alpha-0.5f)>1e-5)
            throw std::runtime_error("TFxAlpha sorted layout did not map ranks back to glyphs");
        runtime::Instance changed(source);changed.set_text(0,"ABAB");
        source.containers[0].text_state->text="ABAB";
        const auto actual=render::text_effect_properties(changed,0,&font);
        const auto reference=render::text_effect_properties(runtime::Instance(source),0,&font);
        if(actual.size()!=reference.size()) throw std::runtime_error("sorted TFxAlpha retained saved text length");
        for(unsigned i=0;i<actual.size();++i) if(actual[i].alpha!=reference[i].alpha)
            throw std::runtime_error("sorted TFxAlpha retained saved glyph positions");
    }
    {
        std::uint32_t state=1;
        for(auto expected:{41u,18467u,6334u,26500u,19169u})
            if(render::detail::textfx_random_next(state)!=expected) throw std::runtime_error("MSVCR71 random sequence differs");
        state=1;
        if(render::detail::textfx_random_order(5,state)!=std::vector<std::size_t>{1,2,4,3,0} || state!=3403800452u)
            throw std::runtime_error("TFxAlpha full-range swaps or state consumption differs");
        const auto saved=state;
        if(!render::detail::textfx_random_order(0,state).empty() || state!=saved)
            throw std::runtime_error("TFxAlpha empty order consumed random state");
        state=1;
        if(render::detail::textfx_random_order(1,state)!=std::vector<std::size_t>{0} || state!=2745024u)
            throw std::runtime_error("TFxAlpha single character did not consume one random value");
    }
    const auto sample=[](std::string text,int direction,float progress,float range=1,
                         int smooth=0,int mode=0,bool ignore_newline=true) {
        scene::Scene source;source.containers.resize(1);source.containers[0].text_state.emplace();
        source.containers[0].text_state->text=std::move(text);
        scene::FunctionPlugin plugin;plugin.name="TFxAlpha";plugin.container=0;
        plugin.parameters={{"direction",5,std::uint32_t(direction)},{"progress",1,progress},
            {"effect_range",1,range},{"interpolate",5,std::uint32_t(smooth)},
            {"progress_type",5,std::uint32_t(mode)},{"ignore_newline",3,ignore_newline}};
        source.function_plugins.push_back(plugin);
        return render::text_effect_properties(runtime::Instance(source),0);
    };
    const auto near=[](float actual,double expected,const char* message) {
        if(!std::isfinite(actual) || std::abs(actual-expected)>2e-5) throw std::runtime_error(message);
    };
    // Seed 1 gives ranks 1,2,4,3,0 for five eligible characters.
    const auto random=sample("ABCDE",2,40),random_spaces=sample("A B C D E",2,40);
    const double random_expected[]{0.4,0,0,0,1};
    for(unsigned i=0;i<5;++i) {
        near(random[i].alpha,random_expected[i],"TFxAlpha random rank did not reach glyph alpha");
        near(random_spaces[2*i].alpha,random_expected[i],"TFxAlpha ignored spaces changed random ranks");
    }
    // 10001FCF / 10001FEB: zero-based rank, not symmetric end-distance.
    const auto center=sample("ABCD",5,50),two_center=sample("ABCD",6,50);
    const double expected_center[]{0,0.5,1,0.5},expected_two[]{1,0.5,0,0.5};
    for(unsigned i=0;i<4;++i) {
        near(center[i].alpha,expected_center[i],"TFxAlpha center rank differs");
        near(two_center[i].alpha,expected_two[i],"TFxAlpha two-center rank differs");
    }
    // Wave: count 2, range 2 -> pitch 25, outer half-width 25,
    // plateau half-width 6.25. At 37.5 both glyphs are 12.5 from center.
    const auto linear=sample("AB",4,37.5f,2),smooth=sample("AB",4,37.5f,2,1);
    for(unsigned i=0;i<2;++i) {
        near(linear[i].alpha,2.0/3,"TFxAlpha wave linear ramp differs");
        near(smooth[i].alpha,0.75,"TFxAlpha wave sine ramp differs");
    }
    const auto plateau=sample("AB",4,25,2);
    near(plateau[0].alpha,1,"TFxAlpha wave plateau missing");
    near(plateau[1].alpha,0,"TFxAlpha outer boundary differs");
    // Relative mode retains its original span normalization: it is not just
    // absolute progress divided by character count.
    near(sample("AB",0,0,1,0,1)[0].alpha,0.3,"TFxAlpha relative span normalization differs");
    near(sample("A",3,-50)[0].alpha,-0.5,"TFxAlpha invented lower progress clamp");
    near(sample("A",3,150)[0].alpha,1,"TFxAlpha absolute upper progress clamp lost");
    near(sample("A",3,150,1,0,1)[0].alpha,1,"TFxAlpha relative static upper branch lost");
    near(sample("A",0,99.9999f,0,0)[0].alpha,0,"TFxAlpha zero-width linear branch differs");
    near(sample("A",0,99.9999f,0,1)[0].alpha,1,"TFxAlpha zero-width smooth branch differs");
    const auto controls=sample("A\r\tB",0,50);
    if(controls.size()!=3) throw std::runtime_error("TFxAlpha indexed raw controls rather than font codes");
    near(controls[0].alpha,0.5,"TFxAlpha control filtering changed ranks");
    const auto newline=sample("A",0,50,1,0,0,false);
    near(newline[0].alpha,0.5,"TFxAlpha omitted trailing newline from eligible count");
    near(newline[1].alpha,0,"TFxAlpha trailing newline rank differs");
    const auto empty=sample("",0,50);
    if(empty.size()!=1) throw std::runtime_error("TFxAlpha empty text terminator lost");
    near(empty[0].alpha,1,"TFxAlpha excluded-only text was hidden");
    // Code 0 is unsigned bytes, not UTF-8: even C2 B0 is two glyph indices.
    const std::string bytes{char(0x80),char(0xb0),char(0xff),'\r','\t','A'};
    if(render::plain_text_codes(bytes)!=std::vector<unsigned>{128,176,255,65,10})
        throw std::runtime_error("font-code-0 high bytes or control filtering differs");
    const auto byte_effect=sample(bytes,0,50),ascii_effect=sample("ABCD",0,50);
    if(byte_effect.size()!=ascii_effect.size()) throw std::runtime_error("high bytes changed character count");
    for(unsigned i=0;i<byte_effect.size();++i) near(byte_effect[i].alpha,ascii_effect[i].alpha,"high-byte alpha rank differs");
    if(render::plain_text_codes(std::string{char(0xc2),char(0xb0)}).size()!=3)
        throw std::runtime_error("font-code-0 accidentally decoded UTF-8");
    bool rejected=false;
    try {(void)sample(std::string(3,char(0xff))+std::string(20,'A'),0,50);}
    catch(const std::runtime_error&){rejected=true;}
    if(!rejected) throw std::runtime_error("formatted text accepted as plain effect bytes");
    scene::Scene live;live.containers.resize(1);live.containers[0].text_state.emplace();
    live.containers[0].text_state->text="SAVED";
    scene::FunctionPlugin effect;effect.name="TFxAlpha";effect.container=0;
    effect.parameters={{"progress",1,50.f},{"interpolate",5,std::uint32_t(0)},{"ignore_space",3,true}};
    live.function_plugins={effect};runtime::Instance instance(live);
    for(const auto& replacement:{std::string("AB"),bytes,std::string{},std::string("ABCDE")}) {
        instance.set_text(0,replacement);
        const auto actual=render::text_effect_properties(instance,0),expected=sample(replacement,0,50);
        if(actual.size()!=expected.size()) throw std::runtime_error("TFxAlpha used saved rather than live text length");
        for(unsigned i=0;i<actual.size();++i) near(actual[i].alpha,expected[i].alpha,"live text alpha rank differs");
    }
    instance.set_text(0,"A B");instance.set_function_bool(0,"ignore_space",false);
    const auto spaces=render::text_effect_properties(instance,0);
    if(spaces[1].alpha==1) throw std::runtime_error("TFxAlpha ignored live Boolean option");
    if(instance.source().containers[0].text_state->text!="SAVED") throw std::runtime_error("effect changed saved text");
}
