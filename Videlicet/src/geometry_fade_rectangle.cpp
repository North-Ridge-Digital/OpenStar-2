#include "videlicet/geometry.hpp"
#include <cmath>
#include <stdexcept>

namespace videlicet::geometry {
namespace {
enum MaxValue {edge_none=0,edge_left=1,edge_right=2,edge_top=3,edge_bottom=4};
std::array<std::uint8_t,4> rgba_of(std::uint32_t packed,int alpha) {
    std::array<std::uint8_t,4> c{};
    for(unsigned k=0;k<4;++k) c[k]=static_cast<std::uint8_t>(packed>>(8*k));
    c[3]=static_cast<std::uint8_t>(alpha);
    return c;
}
// Fade_Rectangle.cc generate_square: a tessellated EV_TRIANGLE_STRIP grid
// with per-vertex alpha interpolated from the four corner alphas via the
// precomputed nonlinear fade_factor curve. max_value_width/height select
// which edge (if any) that dimension fades toward; NONE leaves factor_height
// (or factor_left/right) at its last-set value, which is 0 for the whole
// loop when no case matches -- preserved exactly, not "fixed."
void generate_square(PolygonMesh& mesh,std::uint32_t color,const std::vector<float>& fade_factor,
    int tesselation,MaxValue max_value_width,MaxValue max_value_height,
    float left,float right,float top,float bottom,
    int alpha_lt,int alpha_lb,int alpha_rb,int alpha_rt) {
    const auto diff_width=right-left,diff_height=top-bottom;
    const auto alpha_diff_bottom=alpha_rb-alpha_lb,alpha_diff_top=alpha_rt-alpha_lt;
    const auto tesselation_x=max_value_width==edge_none?std::max(1,tesselation/3):tesselation;
    const auto tesselation_y=max_value_height==edge_none?std::max(1,tesselation/3):tesselation;
    // Fade_Rectangle.evp generate_square 100016F9: positions are (double)i * diff / tess + edge;
    // the four edge alphas are truncated to int (the SDK source's `int` locals) before the
    // height interpolation, whose result is truncated again and stored as the alpha byte.
    for(int x=0;x<tesselation_x;++x) {
        const auto left_width=float(double(x)*diff_width/tesselation_x+left);
        const auto right_width=float(double(x+1)*diff_width/tesselation_x+left);
        float factor_left=0,factor_right=0;
        if(max_value_width==edge_left) {factor_left=fade_factor[x];factor_right=fade_factor[x+1];}
        else if(max_value_width==edge_right) {
            factor_left=1.0f-fade_factor[tesselation_x-x];
            factor_right=1.0f-fade_factor[tesselation_x-x-1];
        }
        const int left_alpha_bottom=int(double(alpha_lb)+double(alpha_diff_bottom)*factor_left);
        const int left_alpha_top=int(double(alpha_lt)+double(alpha_diff_top)*factor_left);
        const int right_alpha_bottom=int(double(alpha_lb)+double(alpha_diff_bottom)*factor_right);
        const int right_alpha_top=int(double(alpha_lt)+double(alpha_diff_top)*factor_right);
        const auto left_alpha_diff=left_alpha_top-left_alpha_bottom;
        const auto right_alpha_diff=right_alpha_top-right_alpha_bottom;
        float factor_height=0;
        PolygonPrimitive batch;batch.mode=5; // EV_TRIANGLE_STRIP.
        for(int y=0;y<=tesselation_y;++y) {
            if(max_value_height==edge_top) factor_height=1.0f-fade_factor[tesselation_y-y];
            else if(max_value_height==edge_bottom) factor_height=fade_factor[y];
            const auto current_height=float(double(y)*diff_height/tesselation_y+bottom);
            batch.vertices.push_back({left_width,current_height,0});
            batch.colors.push_back(rgba_of(color,int(double(left_alpha_bottom)+double(left_alpha_diff)*factor_height)));
            batch.vertices.push_back({right_width,current_height,0});
            batch.colors.push_back(rgba_of(color,int(double(right_alpha_bottom)+double(right_alpha_diff)*factor_height)));
        }
        mesh.primitives.push_back(std::move(batch));
    }
}
}
PolygonMesh fade_rectangle(const std::map<std::string,float>& parameters,std::uint32_t color) {
    const auto get=[&](const char* name,float fallback) {
        auto it=parameters.find(name);const float v=it==parameters.end()?fallback:it->second;
        if(!std::isfinite(v)) throw std::invalid_argument("nonfinite Fade_Rectangle parameter");
        return v;
    };
    const auto tesselation_f=get("tesselation",10);
    // Registration ranges are GUI hints (Plugin::Load_Parameter 606290 does not clamp), but
    // PLUGIN_NEW_GEOM 100011ED fills a 26-float stack array (MAX_TESSELATION 25) and divides by
    // the tesselation: values outside 1..25 have no defined original result and stay refused.
    if(tesselation_f<1 || tesselation_f>25 || tesselation_f!=std::floor(tesselation_f))
        throw std::invalid_argument("invalid Fade_Rectangle tesselation");
    const int tesselation=int(tesselation_f);
    const auto width=get("width",100),height=get("height",100);
    const auto blend_select=get("blend_select",0);
    const auto factor=get("factor",5);
    // A zero factor divides 0 by 0 (exp(0) - 1) in the fade curve; any other value, inside
    // the 1..100 GUI range or not, is used as stored.
    if(factor==0) throw std::invalid_argument("Fade_Rectangle factor 0 has no defined fade curve");
    std::vector<float> fade_factor(tesselation+1);
    // 100011ED: tmp = factor^2 / 5000.0 and the curve are evaluated in double, stored as float.
    const double tmp_factor=double(factor)*factor/5000.0;
    const double divide=std::exp(tmp_factor)-1.0;
    for(int x=0;x<=tesselation;++x) {
        const double t=double(x)/double(tesselation);
        fade_factor[x]=float((std::exp(double(float(t))*t*tmp_factor)-1.0)/divide);
    }
    const auto half_width=width/2.0f,half_height=height/2.0f;
    auto range_x=blend_select==0?get("blend",5):get("blend_x",5);
    auto range_y=blend_select==0?get("blend",5):get("blend_y",5);
    range_x=std::min(range_x,half_width);
    range_y=std::min(range_y,half_height);
    PolygonMesh mesh;
    mesh.normal={0,0,32767};
    const auto square=[&](MaxValue mw,MaxValue mh,float left,float right,float top,float bottom,
                          int lt,int lb,int rb,int rt) {
        generate_square(mesh,color,fade_factor,tesselation,mw,mh,left,right,top,bottom,lt,lb,rb,rt);
    };
    if(range_x==0.0f && range_y==0.0f) {
        // Still routes through generate_square (coarser tesselation/3 grid in
        // both directions since both max_value flags are NONE), not a plain
        // 4-vertex quad -- the original's redundant outer evNewMesh call has
        // no effect since generate_square starts its own mesh per x-strip.
        square(edge_none,edge_none,-half_width,half_width,half_height,-half_height,255,255,255,255);
        return mesh;
    }
    const auto inner_alpha=255;
    const auto outer_alpha=int(std::uint8_t(color>>24));
    // top row
    square(edge_right,edge_bottom,-half_width,-half_width+range_x,half_height,half_height-range_y,
        outer_alpha,outer_alpha,inner_alpha,outer_alpha);
    square(edge_none,edge_bottom,-half_width+range_x,half_width-range_x,half_height,half_height-range_y,
        outer_alpha,inner_alpha,inner_alpha,outer_alpha);
    square(edge_left,edge_bottom,half_width-range_x,half_width,half_height,half_height-range_y,
        outer_alpha,inner_alpha,outer_alpha,outer_alpha);
    // middle row
    square(edge_right,edge_none,-half_width,-half_width+range_x,half_height-range_y,-half_height+range_y,
        outer_alpha,outer_alpha,inner_alpha,inner_alpha);
    square(edge_none,edge_none,-half_width+range_x,half_width-range_x,half_height-range_y,-half_height+range_y,
        inner_alpha,inner_alpha,inner_alpha,inner_alpha);
    square(edge_left,edge_none,half_width-range_x,half_width,half_height-range_y,-half_height+range_y,
        inner_alpha,inner_alpha,outer_alpha,outer_alpha);
    // bottom row
    square(edge_right,edge_top,-half_width,-half_width+range_x,-half_height+range_y,-half_height,
        outer_alpha,outer_alpha,outer_alpha,inner_alpha);
    square(edge_none,edge_top,-half_width+range_x,half_width-range_x,-half_height+range_y,-half_height,
        inner_alpha,outer_alpha,outer_alpha,inner_alpha);
    square(edge_left,edge_top,half_width-range_x,half_width,-half_height+range_y,-half_height,
        inner_alpha,outer_alpha,outer_alpha,outer_alpha);
    return mesh;
}
}
