#include "videlicet/geometry.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace videlicet;
void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
bool close(float a,float b,float eps=0.01f) {return std::fabs(a-b)<eps;}
int main() {try {
    using geometry::graph;
    {
        // No control points registered at all: every X/Y defaults to 0, which
        // is exactly the NOT_SET sentinel, so InitDraw's scan breaks
        // immediately at i=0 (a double-(0,0) pair) -> index_last=-1 ->
        // index_last-index_first<=0 -> empty mesh, not a crash.
        const auto mesh=graph({});
        check(mesh.primitives.empty(),"no control points yields an empty mesh");
    }
    {
        // startX>=endX: InitDraw's early-out (mirrors the non-SHOW_SIZE_0 path).
        const auto mesh=graph({{"startX",50},{"endX",50},{"X0",0},{"Y0",0},{"X1",100},{"Y1",0}});
        check(mesh.primitives.empty(),"startX>=endX yields an empty mesh");
    }
    {
        // A simple horizontal 2-point line, default startX=0/endX=100 exactly
        // matching the two points. Because index_first==0 here, aux0 can
        // never be set (InitDraw only ever sets it when index_first>0), so
        // BuildLine's "if (i==index_first && aux0) continue" never fires and
        // the i==index_first iteration draws too, using the synthetic
        // prevFirst=(vtx[0]-vtx[1]) point. Its miter direction is
        // normalize(cur-prev) = normalize(vtx[0]-(vtx[0]-vtx[1])) =
        // normalize(vtx[1]): with vtx[0] chosen as the origin below, that
        // coincidentally equals the real seed direction normalize(vtx[1]-
        // vtx[0]), collapsing this lead-in quad to zero area at x=0. This is
        // a faithful (if odd) preserved quirk of the original, data-
        // dependent on vtx[0] being the origin -- not a general property of
        // every Graph line, just of this specific test input.
        const auto mesh=graph({{"X0",0},{"Y0",0},{"X1",100},{"Y1",0}});
        check(mesh.primitives.size()==2,"two points draw a degenerate lead-in quad plus one real segment");
        const auto& degenerate=mesh.primitives[0];
        check(close(degenerate.vertices[0][0],0)&&close(degenerate.vertices[1][0],0)&&
              close(degenerate.vertices[2][0],0)&&close(degenerate.vertices[3][0],0),
              "the lead-in quad's corners all collapse to x=0 (zero area)");
        const auto& strip=mesh.primitives[1];
        check(strip.mode==5,"Graph strips are EV_TRIANGLE_STRIP");
        check(strip.vertices.size()==4 && strip.texcoords.size()==4,"one quad per real segment");
        check(strip.colors.empty(),"use_vertexcolor defaults to false: no vertex colors");
        // Direction (1,0), rotR90 -> perpendicular (0,1) or (0,-1), scaled by
        // lineWidth/2=1.5. Regardless of rotation sign, top/bottom must be
        // offset by exactly 1.5 in Y from the line (y=0) and 0 in X, since
        // the line itself runs along X.
        for(const auto& v:strip.vertices) {
            check(close(std::fabs(v[1]),1.5f),"perpendicular offset magnitude is lineWidth/2");
        }
        // Emission order is [right-top,left-top,right-bottom,left-bottom];
        // for a straight single segment right/left correspond to end/start.
        check(close(strip.vertices[1][0],0) && close(strip.vertices[3][0],0),
              "left corners sit at the segment start (x=0)");
        check(close(strip.vertices[0][0],100) && close(strip.vertices[2][0],100),
              "right corners sit at the segment end (x=100)");
        // Texcoords: (1,0),(0,0),(1,1),(0,1) packed to int16 via *32767.
        check(strip.texcoords[0][0]>30000 && strip.texcoords[0][1]==0,"first texcoord ~(1,0)");
        check(strip.texcoords[1][0]==0 && strip.texcoords[1][1]==0,"second texcoord (0,0)");
    }
    {
        // Three collinear points on one straight line: CalcSegment's
        // Intersect() on two collinear top/bottom edges is degenerate
        // (denom==0), so both segments fall back to ptPrevTop/ptPrevBot --
        // the miter join must still produce two clean, non-degenerate quads.
        const auto mesh=graph({{"X0",0},{"Y0",0},{"X1",50},{"Y1",0},{"X2",100},{"Y2",0}});
        check(mesh.primitives.size()==3,"three collinear points draw the lead-in quad plus two segments");
        for(const auto& strip:mesh.primitives)
            for(const auto& v:strip.vertices) check(close(std::fabs(v[1]),1.5f),"collinear miter keeps constant width");
    }
    {
        // use_vertexcolor=true bakes a uniform per-segment RGBA from "color"
        // (this codebase's packed byte order: byte0=R,1=G,2=B,3=A), applied
        // identically to all 4 vertices of every strip -- not a fade.
        const std::uint32_t packed=0x804020ffu; // A=0x80,B=0x40,G=0x20,R=0xff.
        const auto mesh=graph({{"X0",0},{"Y0",0},{"X1",100},{"Y1",0},{"use_vertexcolor",1}},packed);
        check(!mesh.primitives.empty(),"use_vertexcolor case still draws");
        for(const auto& strip:mesh.primitives) {
            check(strip.colors.size()==strip.vertices.size(),"vertex-color mode fills every vertex");
            for(const auto& c:strip.colors)
                check(c[0]==0xff && c[1]==0x20 && c[2]==0x40 && c[3]==0x80,"uniform packed color, not a fade");
        }
    }
    {
        // startX/endX trims the drawn range: CorrectSegment interpolates the
        // segment at index_first+1's start corner toward exactly startX
        // (first_factor<1.0) rather than the raw control-point position.
        // Note: BuildLine's own "if (i==index_first && aux0) continue" only
        // ever skips the very first loop iteration when aux0 is set, which
        // InitDraw only does when the interpolated index_first lands above
        // array slot 0 -- here it lands back at slot 0, so aux0 stays unset
        // and that first iteration still draws (from the raw, untrimmed
        // vtx[0]); only the *second* iteration's start corner is actually
        // pulled in to startX. This test checks that specific, confirmed
        // effect rather than a global bounding box.
        const auto trimmed=graph({{"X0",0},{"Y0",0},{"X1",50},{"Y1",10},{"X2",100},{"Y2",0},
                                   {"startX",25},{"endX",75}});
        check(trimmed.primitives.size()>=2,"trimmed range still draws multiple segments");
        // primitives[1] is the segment at index_first+1=1, corrected toward
        // startX=25; its start corners (indices 1 and 3 in emission order)
        // must sit near x=25, not at the raw control point x=0 or x=50.
        const auto& corrected=trimmed.primitives[1];
        check(close(corrected.vertices[1][0],25,1.0f)&&close(corrected.vertices[3][0],25,1.0f),
              "CorrectSegment pulls the trimmed segment's start in to startX");
    }
    {
        // "3d" (DrawSegment 10001D9E): per segment front, [right if last], [left if
        // first real segment], bottom, top, [back]; caps/sides carry their own normal
        // and the sticky texcoord (0,1) of the front strip's last vertex.
        const auto m=graph({{"X0",0},{"Y0",0},{"X1",100},{"Y1",0},{"3d",1},{"depth",5}});
        check(m.primitives.size()==10,"3d: degenerate start segment (3) + last real segment (6) + 1 front");
        using N=std::array<std::int16_t,3>;
        const auto normal=[&](std::size_t i){return m.primitives[i].normal.value_or(N{9,9,9});};
        check(normal(0)==N{0,0,32767} && normal(4)==N{0,0,32767},"front strips: evNormal(0,0,1)");
        check(normal(5)==N{32767,0,0},"right cap faces +x");
        check(normal(6)==N{-32767,0,0},"left cap faces -x");
        check(normal(7)==N{0,-32767,0} && normal(8)==N{0,32767,0},"bottom/top sides");
        check(normal(9)==N{0,0,-32767},"backside (0,0,-1)");
        const auto& right=m.primitives[5].vertices;
        check(right.size()==4 && right[0]==std::array<float,3>{100,1.5f,0} && right[1]==std::array<float,3>{100,-1.5f,0} &&
              right[2]==std::array<float,3>{100,1.5f,-5} && right[3]==std::array<float,3>{100,-1.5f,-5},"right cap vertices");
        const auto& back=m.primitives[9].vertices;
        check(back[0]==std::array<float,3>{0,1.5f,-5} && back[3]==std::array<float,3>{100,-1.5f,-5},"backside at -depth, s0..s3 order");
        for(std::size_t i:{1u,2u,3u,5u,6u,7u,8u,9u})
            check(m.primitives[i].texcoords==std::vector<std::array<std::int16_t,2>>(4,{0,32767}) && m.primitives[i].colors.empty(),
                  "side strips repeat the sticky texcoord, no colours without use_vertexcolor");
        // Three points: the left cap belongs to the first real segment, the right cap to the last.
        const auto bent=graph({{"X0",0},{"Y0",0},{"X1",50},{"Y1",10},{"X2",100},{"Y2",0},{"3d",1}});
        check(bent.primitives.size()==14,"3d: 1 + 3 + 5 + 5 strips");
        check(bent.primitives[5].normal && (*bent.primitives[5].normal)[0]<0 && bent.primitives[5].vertices[0][0]<1,"left cap after the first real front strip");
        check(bent.primitives[10].normal && (*bent.primitives[10].normal)[0]>0 && bent.primitives[10].vertices[0][0]>99,"right cap after the last front strip");
        // The degenerate start segment's sides have a zero-length normal: normalize 10007736
        // leaves a zero vector unchanged.
        check(bent.primitives[1].normal==N{0,0,0},"zero-length side normal stays zero");
        const auto no_back=graph({{"X0",0},{"Y0",0},{"X1",100},{"Y1",0},{"3d",1},{"backside",0}});
        check(no_back.primitives.size()==8,"backside 0 drops the back strips");
        const auto coloured=graph({{"X0",0},{"Y0",0},{"X1",100},{"Y1",0},{"3d",1},{"use_vertexcolor",1}},0x80402010u);
        check(coloured.primitives[5].colors.size()==4 && coloured.primitives[5].colors[0]==std::array<std::uint8_t,4>{0x10,0x20,0x40,0x80},
              "side strips repeat the sticky colour");
        const auto flat=graph({{"X0",0},{"Y0",0},{"X1",100},{"Y1",0}});
        check(flat.primitives.size()==2 && !flat.primitives[0].normal,"2D: no per-strip normal, mesh normal only");
    }
    {
        // width/height are registered but never read by PLUGIN_NEW_GEOM --
        // must have zero effect on the generated geometry.
        const auto without=graph({{"X0",0},{"Y0",0},{"X1",100},{"Y1",0}});
        const auto with=graph({{"X0",0},{"Y0",0},{"X1",100},{"Y1",0},{"width",9999},{"height",9999}});
        check(without.primitives.size()==with.primitives.size(),"width/height are dead parameters");
        check(without.primitives[0].vertices==with.primitives[0].vertices,"width/height do not affect vertex positions");
    }
    {
        // Nonfinite parameters are rejected, matching this codebase's
        // established convention for every other geometry plugin.
        bool caught=false;
        try {graph({{"lineWidth",std::numeric_limits<float>::quiet_NaN()}});}
        catch(const std::invalid_argument&) {caught=true;}
        check(caught,"nonfinite Graph parameter rejected");
    }
    std::cout<<"Graph tests passed\n";
    return 0;
} catch(const std::exception& error) {
    std::cerr<<"Graph test failure: "<<error.what()<<"\n";return 1;
}}
