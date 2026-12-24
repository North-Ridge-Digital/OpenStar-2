#pragma once
#include "videlicet/text_effect.hpp"
#include "videlicet/font.hpp"
#include <cmath>
#include <stdexcept>
#include <string>

// TextFxArrange.evp 100014D0 on a synthetic font: A and B advance 10 and are 8 wide (bbox urx - llx), left-aligned,
// so the layout records are A 0, B 10 and the trailing line feed's.
inline void test_text_effect_arrange() {
    using namespace videlicet;
    render::Font font;font.outline_done=true;font.first_character=0;font.last_character=255;
    font.characters[65].advance[0]=10;font.characters[66].advance[0]=10;
    font.characters[65].bounds={1,0,9,10};font.characters[66].bounds={0,0,8,10};
    font.pair_advances.resize(65536,10);
    const auto make=[&](std::string text,int shape,int positioning,bool justify,float wave_height=0) {
        scene::Scene source;source.containers.resize(1);source.containers[0].text_state.emplace();
        auto& state=*source.containers[0].text_state;state.text=std::move(text);state.orientation=1;state.vertical_orientation=6;
        scene::FunctionPlugin p;p.name="TFxArrange";p.container=0;p.stored_flag=1;
        p.parameters={{"offset",1,0.f},{"scale",1,100.f},{"shape",5,std::uint32_t(shape)},{"diameter",1,500.f},{"wave_length",1,300.f},
                      {"wave_width",1,100.f},{"wave_height",1,wave_height},{"shift",1,0.f},{"damping",1,0.f},
                      {"positioning",5,std::uint32_t(positioning)},{"direction",5,std::uint32_t(0)},{"rotation",1,0.f},
                      {"align",3,true},{"justify",3,justify}};
        source.function_plugins.push_back(p);
        return source;
    };
    const auto near=[](double actual,double expected,const std::string& what) {
        if(!std::isfinite(actual) || std::abs(actual-expected)>2e-4) throw std::runtime_error(what+": "+std::to_string(actual)+" != "+std::to_string(expected));
    };
    {   // Circle, relative: radians per unit 2*pi / (pi * diameter) = 0.004; position (sin a, cos a) * radius 250; the character
        // faces a + width/2 per unit (8 * 0.004 / 2 = 0.016), rotation z = -that in degrees; anchor 7 with center_updates_position.
        const auto out=render::text_effect_properties(runtime::Instance(make("AB",0,0,false)),0,&font);
        if(out.size()!=3) throw std::runtime_error("TFxArrange: one record per character and the trailing line feed");
        constexpr double degrees=180.0/3.141592653589793;
        near(out[0].position.x,0,"A x");near(out[0].position.y,250,"A y");near(out[0].rotation.z,-0.016*degrees,"A facing");
        near(out[1].position.x,250*std::sin(0.04),"B x");near(out[1].position.y,250*std::cos(0.04),"B y");near(out[1].rotation.z,-0.056*degrees,"B facing");
        for(const auto& p:out)
            if(p.use_position!=1 || p.use_rotation!=1 || p.use_center!=7 || !p.center_updates_position)
                throw std::runtime_error("TFxArrange: position, rotation and anchor 7 with center_updates_position (mask 1|2|8)");
    }
    {   // Absolute positioning spans the x range (low 0, high = last x + width of the last nonzero-width byte = 10 + 8).
        // The trailing line feed's record is never rewritten by the rebuild: after the longer "ABAB" it still holds the third
        // character's x (20), so the range becomes 28.
        auto source=make("AB",0,1,false);
        const auto fresh=render::text_effect_properties(runtime::Instance(source),0,&font);
        const double fresh_angle=10*(6.283185307179586/18);
        near(fresh[1].position.x,250*std::sin(fresh_angle),"absolute B x");near(fresh[1].position.y,250*std::cos(fresh_angle),"absolute B y");
        runtime::Instance live(source);
        live.set_text(0,"ABAB");
        (void)render::text_effect_properties(live,0,&font);
        live.set_text(0,"AB");
        const auto after=render::text_effect_properties(live,0,&font);
        const double after_angle=10*(6.283185307179586/28);
        near(after[1].position.x,250*std::sin(after_angle),"stale line-feed record B x");
        near(after[2].position.x,250*std::sin(20*(6.283185307179586/28)),"stale line-feed record itself");
        // Justify (relative) on left-aligned text leaves the start at offset: only centre (3) and right (2) shift it.
        const auto justified=render::text_effect_properties(runtime::Instance(make("AB",0,0,true)),0,&font);
        near(justified[1].position.x,250*std::sin(0.04),"justify on left alignment");
    }
    {   // Flat wave (height 0): each character advances by its x step along y = 0 and faces straight up.
        const auto out=render::text_effect_properties(runtime::Instance(make("AB",1,0,false)),0,&font);
        near(out[0].position.x,0,"wave A x");near(out[0].position.y,0,"wave A y");
        near(out[1].position.x,10,"wave B x");near(out[1].position.y,0,"wave B y");
        near(out[1].rotation.z,0,"flat wave facing");
        // A wave of height 100 % lifts B off the line; the arc to B stays 10 long within the plugin's 1 % tolerance.
        const auto high=render::text_effect_properties(runtime::Instance(make("AB",1,0,false,100)),0,&font);
        const double dx=high[1].position.x-high[0].position.x,dy=high[1].position.y-high[0].position.y;
        if(std::abs(high[1].position.y)<1e-3) throw std::runtime_error("wave height did not move B");
        if(std::abs(std::sqrt(dx*dx+dy*dy)-10)>0.1+1e-4) throw std::runtime_error("wave arc length not within the plugin's tolerance");
    }
}
