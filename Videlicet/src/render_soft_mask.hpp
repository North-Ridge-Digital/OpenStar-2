#pragma once
// SoftMask shader plugin (SoftMask.evp, plugin type 8) as a per-pixel alpha
// factor. Evidence: docs/SOFTMASK_SHADER.md.
#include <algorithm>
#include <cmath>
#include <map>
#include <string>

namespace videlicet::render::detail {

// sub_100011D0 (from PLUGIN_EXEC_PER_FIELD 10001190 with the output window
// size): the uniforms derived from the eight registered parameters.
struct SoftMaskUniforms {
    float center_x=0,center_y=0,direction_x=0,direction_y=1,gradient_width=0,blank=0;
    bool invert=false,mirror=false;
};

inline SoftMaskUniforms soft_mask_uniforms(const std::map<std::string,float>& floats,bool invert,bool mirror,
                                           int width,int height) {
    // PLUGIN_INIT_0 10001000 defaults: Progress 0, Rotation 0, CenterX/Y 50,
    // GradientWidth 5, Blank 0.
    const auto get=[&](const char* name,float fallback) {
        const auto found=floats.find(name);return found==floats.end()?fallback:found->second;
    };
    const float progress=get("Progress",0),rotation=get("Rotation",0),center_x=get("CenterX",50),
                center_y=get("CenterY",50),gradient=get("GradientWidth",5),blank=get("Blank",0);
    const double angle=(double(rotation)+90.0)*0.0174532925199433;
    const double s=std::sin(angle);
    const float c=float(std::cos(angle));
    const float p=progress*0.0099999998f;
    const double w=width;const float wf=float(w);
    SoftMaskUniforms u;
    u.direction_x=c;u.direction_y=float(s);
    u.center_x=float(w*center_x*0.0099999998+double(wf)*p*s);
    u.center_y=float(double(height)*center_y*0.0099999998+double(height)*p*c);
    u.gradient_width=float(double(wf)*gradient*0.0099999998);
    u.blank=float(double(wf)*blank*0.0099999998);
    u.invert=invert;u.mirror=mirror;
    return u;
}

// SoftMask.frag final_alpha at window coordinate (x,y) (gl_FragCoord, pixel
// centres at +0.5, origin bottom-left).
inline float soft_mask_alpha(const SoftMaskUniforms& u,float x,float y) {
    const float dx=x-u.center_x,dy=y-u.center_y;
    const float direction=dx*u.direction_y+dy*u.direction_x;
    // dir is a unit rotation of (1,0) (cos(angle),sin(angle)), so the
    // perpendicular distance is |direction|: sqrt(dx^2+dy^2-proj^2) with
    // proj=dx*cos-dy*sin simplifies to |direction| mathematically.
    const float dist=std::abs(direction);
    float alpha;
    if((direction>0.0f && !u.mirror) || dist<u.blank) alpha=1.0f;
    else {
        // GLSL smoothstep(edge0=uGradientWidth, edge1=-0.000001, dist-uBlank).
        const float e0=u.gradient_width,e1=-0.000001f;
        const float t=std::clamp((dist-u.blank-e0)/(e1-e0),0.0f,1.0f);
        alpha=t*t*(3.0f-2.0f*t);
    }
    return u.invert?1.0f-alpha:alpha;
}

}
