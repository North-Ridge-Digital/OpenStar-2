#include "videlicet/geometry.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace videlicet;
void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
int main() {try {
    using geometry::fade_rectangle;
    {
        // Default parameters (blend=5, well under width/height=100/2=50) take
        // the 9-square blended path.
        const auto mesh=fade_rectangle({});
        check(mesh.normal==std::array<std::int16_t,3>{0,0,32767},"fade_rectangle normal");
        // 6 edge/corner squares at full tesselation (10 strips) + 3 middle-column
        // squares (width edge NONE) at tesselation/3 (3 strips) = 69 total.
        check(mesh.primitives.size()==6*10+3*3,"fade_rectangle strip count by column tesselation");
        for(const auto& batch:mesh.primitives)
            check(batch.mode==5 && batch.colors.size()==batch.vertices.size() && batch.texcoords.empty(),
                  "fade_rectangle native attributes");
    }
    {
        // blend/blend_x/blend_y clamped to zero collapses to the single
        // coarse-tesselation opaque square, still via generate_square.
        const auto mesh=fade_rectangle({{"blend",0}});
        check(mesh.primitives.size()==std::max(1,10/3),"unblended fade_rectangle uses tesselation/3 strips");
        for(const auto& batch:mesh.primitives) for(const auto& c:batch.colors) check(c[3]==255,"unblended alpha is opaque");
    }
    {
        // Locked vs Single blend selects blend vs blend_x/blend_y.
        const auto locked=fade_rectangle({{"blend_select",0},{"blend",20},{"blend_x",1},{"blend_y",1}});
        const auto single=fade_rectangle({{"blend_select",1},{"blend",20},{"blend_x",1},{"blend_y",1}});
        check(locked.primitives.size()==single.primitives.size(),"same topology regardless of blend mode");
    }
    {
        // Corner square (top-left: RIGHT width edge, BOTTOM height edge) fades
        // from outer alpha at the outer corner to inner alpha (255) toward
        // the rectangle's interior.
        const std::uint32_t translucent=0x80ffffffu; // A=0x80 in this codebase's packed byte order.
        const auto mesh=fade_rectangle({{"tesselation",4},{"blend",10},{"factor",5}},translucent);
        check(mesh.primitives.size()==6*4+3*std::max(1,4/3),"corner-fade topology");
        const auto& first_strip=mesh.primitives.front(); // top-left corner square, outermost x-strip.
        check(first_strip.colors.front()[3]==0x80,"outer corner starts at the color's own alpha");
        bool saw_partial_blend=false;
        for(const auto& batch:mesh.primitives) for(const auto& c:batch.colors)
            if(c[3]!=0x80 && c[3]!=255) saw_partial_blend=true;
        check(saw_partial_blend,"some vertex alpha lies strictly between outer and inner");
        // The center square (all four corners inner=255) is constant opaque.
        // Squares are emitted top row (4,1,4 strips), middle row (4,1,4), ...;
        // the center (middle-middle) square's single strip is at index 4+1+4+4=13.
        const auto& center=mesh.primitives[13];
        for(const auto& c:center.colors) check(c[3]==255,"center square stays fully opaque");
        // generate_square 100016F9 truncates the four edge alphas to int before the height
        // interpolation: 128 + 127 * (1 - fade[3]) is 179.x, so the strip's second right
        // vertex has alpha 128 + int((179 - 128) * fade_h[1]) = 179, not the 180 a float chain gives.
        check(first_strip.colors[1][3]==183 && first_strip.colors[3][3]==179,"edge alphas truncated before interpolation");
    }
    {
        // Invalid parameters reject cleanly, matching Rectangle's precedent.
        bool caught=false;try {fade_rectangle({{"tesselation",26}});} catch(const std::exception&){caught=true;}
        check(caught,"tesselation above 25 rejected");
        caught=false;try {fade_rectangle({{"factor",0}});} catch(const std::exception&){caught=true;}
        check(caught,"factor 0 (0/0 fade curve) rejected");
        // Other values outside the 1..100 GUI range are used as stored (no host clamp).
        check(fade_rectangle({{"factor",150}}).primitives.size()==69,"factor beyond the GUI range accepted");
        caught=false;try {fade_rectangle({{"width",std::numeric_limits<float>::quiet_NaN()}});} catch(const std::exception&){caught=true;}
        check(caught,"nonfinite parameter rejected");
    }
    std::cout<<"Fade_Rectangle tests passed\n";
    return 0;
} catch(const std::exception& error) {
    std::cerr<<"Fade_Rectangle test failure: "<<error.what()<<"\n";return 1;
}}
