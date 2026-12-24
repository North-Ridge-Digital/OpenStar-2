#pragma once
// TRANSFORMATION SCREEN_SIZE (TRANSFORMATION::command 6767B0, get_screen_data 674790, set_screen_size 676210): the size in output pixels of a
// container's screen rectangle and the scaling that makes it a given size. The corners come from render::Result::screen_corners.
#include <array>
#include <cmath>
#include <optional>

namespace videlicet::runtime {

struct ScreenSize {float x=0,y=0;bool ok=false;};

// get_screen_data(bForce false): the projected box must be an axis-aligned rectangle (corners 0/1 within half a pixel in x, 0/3 in y),
// otherwise it fails with zero sizes. Sizes are |c3.x - c0.x| and |c1.y - c0.y|.
inline ScreenSize screen_size(const std::array<std::array<float,3>,4>& c) {
    if(std::fabs(c[0][0]-c[1][0])>0.5f || std::fabs(c[3][1]-c[0][1])>0.5f) return {};
    return {std::fabs(c[3][0]-c[0][0]),std::fabs(c[1][1]-c[0][1]),true};
}

// set_screen_size: scaling.x *= target_x / size_x, scaling.y *= target_y / size_y; a text geometry (GEOM_TEXT, type 68) multiplies x by the
// y factor too; z unchanged. No result when get_screen_data fails. A zero size would make the original's factor infinite: refused here.
inline std::optional<std::array<float,3>> screen_size_scaling(const std::array<float,3>& scaling,ScreenSize current,float target_x,float target_y,
                                                              bool text=false) {
    if(!current.ok || current.x==0 || current.y==0) return std::nullopt;
    const float x=target_x/current.x,y=target_y/current.y;
    return std::array<float,3>{scaling[0]*(text?y:x),scaling[1]*y,scaling[2]};
}

// TRANSFORMATION::get_screen_data 674790 from the four projected corners (render::Result::ScreenCorners: rtf, (r,b,f), lbf, (l,t,f) in window pixels,
// y up), the projected container origin (a text geometry's position) and the output size. `written` false: a text geometry without a font, the
// function returns before writing its outputs. Positions are in output pixels with y down (output_y - window y).
struct ScreenData {float pos_x=0,pos_y=0,pos_z=0,size_x=0,size_y=0;bool ok=false,written=true;};
inline ScreenData screen_data(const std::array<std::array<float,3>,4>& c,const std::array<float,3>& origin,bool text,bool no_font,
                              float output_y,bool force) {
    ScreenData d;
    if(text && no_font) {d.written=false;return d;}
    float min_x=99999.0f,min_y=99999.0f;
    if(force) {
        // the native compares each corner with the running minimum / maximum, which start at 99999 and -1
        float max_x=-1.0f,max_y=-1.0f;
        for(const auto& p:c) {
            if(min_x>p[0]) min_x=p[0];
            if(min_y>p[1]) min_y=p[1];
            if(p[0]>max_x) max_x=p[0];
            if(p[1]>max_y) max_y=p[1];
        }
        d.size_x=max_x-min_x;
        d.size_y=max_y-min_y;
    } else {
        if(std::fabs(c[0][0]-c[1][0])>0.5f || std::fabs(c[3][1]-c[0][1])>0.5f) {d.pos_y=output_y;return d;}  // not an axis-aligned rectangle
        d.size_x=std::fabs(c[3][0]-c[0][0]);
        d.size_y=std::fabs(c[1][1]-c[0][1]);
    }
    if(text) {
        d.pos_x=origin[0];d.pos_y=origin[1];d.pos_z=origin[2];
    } else {
        d.pos_z=c[3][2];
        if(force) {
            d.pos_x=static_cast<float>(double(d.size_x)*0.5+double(min_x));
            d.pos_y=static_cast<float>(double(d.size_y)*0.5+double(min_y));
        } else {
            d.pos_x=c[3][0];d.pos_y=c[3][1];  // the left top corner
        }
    }
    d.pos_y=static_cast<float>(double(output_y)-double(d.pos_y));
    d.ok=true;
    return d;
}

// gluUnProject (Vertex3D::unproject 4C5010, the matrices widened to double): window (x, y, z) through the inverse of proj * view and the viewport
// (0, 0, width, height). No result when the matrix is singular or w is 0: the original then leaves the vertex unchanged.
inline std::optional<std::array<double,3>> unproject(const std::array<double,3>& window,const std::array<float,16>& view,const std::array<float,16>& proj,
                                                     int width,int height) {
    double m[16]{};
    for(int col=0;col<4;++col)
        for(int row=0;row<4;++row) {
            double sum=0;
            for(int k=0;k<4;++k) sum+=double(proj[k*4+row])*double(view[col*4+k]);
            m[col*4+row]=sum;
        }
    // the classic GLU 4x4 inverse (__gluInvertMatrixd: cofactors and the determinant)
    double inv[16];
    inv[0]=m[5]*m[10]*m[15]-m[5]*m[11]*m[14]-m[9]*m[6]*m[15]+m[9]*m[7]*m[14]+m[13]*m[6]*m[11]-m[13]*m[7]*m[10];
    inv[4]=-m[4]*m[10]*m[15]+m[4]*m[11]*m[14]+m[8]*m[6]*m[15]-m[8]*m[7]*m[14]-m[12]*m[6]*m[11]+m[12]*m[7]*m[10];
    inv[8]=m[4]*m[9]*m[15]-m[4]*m[11]*m[13]-m[8]*m[5]*m[15]+m[8]*m[7]*m[13]+m[12]*m[5]*m[11]-m[12]*m[7]*m[9];
    inv[12]=-m[4]*m[9]*m[14]+m[4]*m[10]*m[13]+m[8]*m[5]*m[14]-m[8]*m[6]*m[13]-m[12]*m[5]*m[10]+m[12]*m[6]*m[9];
    inv[1]=-m[1]*m[10]*m[15]+m[1]*m[11]*m[14]+m[9]*m[2]*m[15]-m[9]*m[3]*m[14]-m[13]*m[2]*m[11]+m[13]*m[3]*m[10];
    inv[5]=m[0]*m[10]*m[15]-m[0]*m[11]*m[14]-m[8]*m[2]*m[15]+m[8]*m[3]*m[14]+m[12]*m[2]*m[11]-m[12]*m[3]*m[10];
    inv[9]=-m[0]*m[9]*m[15]+m[0]*m[11]*m[13]+m[8]*m[1]*m[15]-m[8]*m[3]*m[13]-m[12]*m[1]*m[11]+m[12]*m[3]*m[9];
    inv[13]=m[0]*m[9]*m[14]-m[0]*m[10]*m[13]-m[8]*m[1]*m[14]+m[8]*m[2]*m[13]+m[12]*m[1]*m[10]-m[12]*m[2]*m[9];
    inv[2]=m[1]*m[6]*m[15]-m[1]*m[7]*m[14]-m[5]*m[2]*m[15]+m[5]*m[3]*m[14]+m[13]*m[2]*m[7]-m[13]*m[3]*m[6];
    inv[6]=-m[0]*m[6]*m[15]+m[0]*m[7]*m[14]+m[4]*m[2]*m[15]-m[4]*m[3]*m[14]-m[12]*m[2]*m[7]+m[12]*m[3]*m[6];
    inv[10]=m[0]*m[5]*m[15]-m[0]*m[7]*m[13]-m[4]*m[1]*m[15]+m[4]*m[3]*m[13]+m[12]*m[1]*m[7]-m[12]*m[3]*m[5];
    inv[14]=-m[0]*m[5]*m[14]+m[0]*m[6]*m[13]+m[4]*m[1]*m[14]-m[4]*m[2]*m[13]-m[12]*m[1]*m[6]+m[12]*m[2]*m[5];
    inv[3]=-m[1]*m[6]*m[11]+m[1]*m[7]*m[10]+m[5]*m[2]*m[11]-m[5]*m[3]*m[10]-m[9]*m[2]*m[7]+m[9]*m[3]*m[6];
    inv[7]=m[0]*m[6]*m[11]-m[0]*m[7]*m[10]-m[4]*m[2]*m[11]+m[4]*m[3]*m[10]+m[8]*m[2]*m[7]-m[8]*m[3]*m[6];
    inv[11]=-m[0]*m[5]*m[11]+m[0]*m[7]*m[9]+m[4]*m[1]*m[11]-m[4]*m[3]*m[9]-m[8]*m[1]*m[7]+m[8]*m[3]*m[5];
    inv[15]=m[0]*m[5]*m[10]-m[0]*m[6]*m[9]-m[4]*m[1]*m[10]+m[4]*m[2]*m[9]+m[8]*m[1]*m[6]-m[8]*m[2]*m[5];
    const double det=m[0]*inv[0]+m[1]*inv[4]+m[2]*inv[8]+m[3]*inv[12];
    if(det==0) return std::nullopt;
    const double in[4]={window[0]/width*2-1,window[1]/height*2-1,window[2]*2-1,1};
    double out[4]{};
    for(int row=0;row<4;++row) for(int k=0;k<4;++k) out[row]+=inv[k*4+row]/det*in[k];
    if(out[3]==0) return std::nullopt;
    return std::array<double,3>{out[0]/out[3],out[1]/out[3],out[2]/out[3]};
}

// set_screen_position 675F90: get_screen_data (not forced) gives the current position; that point and the target (x, output_y - y) at the same
// window depth are unprojected through the parent matrix and the camera (viewport 0 0 output_x output_y, the ints of the output size), and the
// position moves by their difference. No result when get_screen_data fails.
inline std::optional<std::array<float,3>> screen_position_delta(const ScreenData& current,float target_x,float target_y,
                                                                const std::array<float,16>& parent_world,const std::array<float,16>& projection,
                                                                float output_x,float output_y) {
    if(!current.ok) return std::nullopt;
    const int width=static_cast<int>(output_x),height=static_cast<int>(output_y);
    std::array<float,3> original{current.pos_x,output_y-current.pos_y,current.pos_z};
    std::array<float,3> moved{target_x,output_y-target_y,current.pos_z};
    for(auto* v:{&original,&moved})
        if(const auto u=unproject({double((*v)[0]),double((*v)[1]),double((*v)[2])},parent_world,projection,width,height))
            *v={static_cast<float>((*u)[0]),static_cast<float>((*u)[1]),static_cast<float>((*u)[2])};
    return std::array<float,3>{moved[0]-original[0],static_cast<float>(double(moved[1])-double(original[1])),
                               static_cast<float>(double(moved[2])-double(original[2]))};
}

}  // namespace videlicet::runtime
