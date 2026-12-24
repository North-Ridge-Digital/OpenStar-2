#include "videlicet/label_manager.hpp"
#include <cmath>

namespace videlicet::label_manager {

Matrix identity_matrix() {
    Matrix m{};
    m[0]=m[5]=m[10]=m[15]=1.0;
    return m;
}

Matrix multiply(const Matrix& a,const Matrix& b) {
    Matrix out{};
    for(int col=0;col<4;++col)
        for(int row=0;row<4;++row) {
            double sum=0;
            for(int k=0;k<4;++k) sum+=a[std::size_t(k*4+row)]*b[std::size_t(col*4+k)];
            out[std::size_t(col*4+row)]=sum;
        }
    return out;
}

// The classic 4x4 cofactor inverse (the one Mesa's gluUnProject uses).
bool invert(const Matrix& m,Matrix& out) {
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
    if(det==0.0) return false;
    const double scale=1.0/det;
    for(int i=0;i<16;++i) out[std::size_t(i)]=inv[i]*scale;
    return true;
}

namespace {
// gluProject with an identity model matrix and the viewport (0, 0, w, h): Vertex3D::project 004C4D40.
// On failure (w == 0) the vertex is left alone, as the engine ignores the return value.
bool project(const Matrix& matrix,int width,int height,Vec3& v) {
    const double in[4]={v[0],v[1],v[2],1.0};
    double clip[4];
    for(int row=0;row<4;++row)
        clip[row]=matrix[std::size_t(row)]*in[0]+matrix[std::size_t(4+row)]*in[1]+matrix[std::size_t(8+row)]*in[2]+matrix[std::size_t(12+row)]*in[3];
    if(clip[3]==0.0) return false;
    for(int i=0;i<3;++i) clip[i]/=clip[3];
    v[0]=double(float((clip[0]*0.5+0.5)*width));
    v[1]=double(float((clip[1]*0.5+0.5)*height));
    v[2]=double(float(clip[2]*0.5+0.5));
    return true;
}
// gluUnProject with an identity model matrix: Vertex3D::unproject 004C5010.
bool unproject(const Matrix& matrix,int width,int height,Vec3& v) {
    Matrix inverse{};
    if(!invert(matrix,inverse)) return false;
    const double in[4]={v[0]/width*2.0-1.0,v[1]/height*2.0-1.0,v[2]*2.0-1.0,1.0};
    double out[4];
    for(int row=0;row<4;++row)
        out[row]=inverse[std::size_t(row)]*in[0]+inverse[std::size_t(4+row)]*in[1]+inverse[std::size_t(8+row)]*in[2]+inverse[std::size_t(12+row)]*in[3];
    if(out[3]==0.0) return false;
    v[0]=double(float(out[0]/out[3]));v[1]=double(float(out[1]/out[3]));v[2]=double(float(out[2]/out[3]));
    return true;
}
}

Vec3 ScreenTransformer::transform(const Vec3& point) const {
    Vec3 v{double(float(point[0])),double(float(point[1])),double(float(point[2]))};
    project(source,window_width,window_height,v);
    unproject(target,window_width,window_height,v);
    const double factor=double(float(-target_position[2]/v[2]));
    return {double(float(v[0]*factor+target_position[0])),double(float(factor*v[1]+target_position[1])),0.0};
}

std::array<double,2> overlay_offset(const ScreenTransformer& transformer,const Vec3& original_tip) {
    const Vec3 moved=transformer.transform(original_tip);
    return {double(float(moved[0]-original_tip[0])),double(float(moved[1]-original_tip[1]))};
}

road_labels::Preset translated(const road_labels::Preset& preset,double dx,double dy) {
    road_labels::Preset out=preset;
    const auto x=[&](float v) {return float(double(v)+dx);};
    const auto y=[&](float v) {return float(double(v)+dy);};
    out.left=x(out.left);out.right=x(out.right);out.bottom=y(out.bottom);out.top=y(out.top);
    out.caption_left=x(out.caption_left);out.caption_right=x(out.caption_right);
    out.caption_bottom=y(out.caption_bottom);out.caption_top=y(out.caption_top);
    out.tip_x=x(out.tip_x);out.tip_y=y(out.tip_y);
    out.joint_x=x(out.joint_x);out.joint_y=y(out.joint_y);
    return out;
}
}
