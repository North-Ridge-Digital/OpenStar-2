#include "videlicet/data_point_design.hpp"
#include <cmath>
#include <stdexcept>

namespace videlicet::data_point {
namespace {
inline float f32(double value) {return float(value);}
// moves[16][2] at I2DataPointDesign.evp 10008030: the unit vectors at 22.5 degree steps from +x, counter-clockwise.
constexpr float moves[16][2]={
    {1.0f,0.0f},{0.9238795042037964f,0.3826834261417389f},{0.7071067690849304f,0.7071067690849304f},{0.3826834261417389f,0.9238795042037964f},
    {0.0f,1.0f},{-0.3826834261417389f,0.9238795042037964f},{-0.7071067690849304f,0.7071067690849304f},{-0.9238795042037964f,0.3826834261417389f},
    {-1.0f,0.0f},{-0.9238795042037964f,-0.3826834261417389f},{-0.7071067690849304f,-0.7071067690849304f},{-0.3826834261417389f,-0.9238795042037964f},
    {0.0f,-1.0f},{0.3826834261417389f,-0.9238795042037964f},{0.7071067690849304f,-0.7071067690849304f},{0.9238795042037964f,-0.3826834261417389f}};
// Preset 0 gives move = -1, which reads the eight bytes before the table (10008028 / 1000802C): two tiny finite
// floats, always multiplied by a step amount of exactly 0.
constexpr float moves_before_table[2]={2.5318792642587157e-29f,2.531880467964931e-29f};

// evMatrix::get_submatrix3x3 10002FF0: row `row` and column `col` removed from the row-major view m[4*r+c],
// packed row-major into the first nine floats.
std::array<float,9> submatrix(const std::array<float,16>& m,int row,int col) {
    std::array<float,9> out{};
    int packed_row=0;
    for(int r=0;r<4;++r) {
        if(r==row) continue;
        int packed_col=0;
        for(int c=0;c<4;++c) {
            if(c==col) continue;
            out[std::size_t(packed_row*3+packed_col)]=m[std::size_t(4*r+c)];
            ++packed_col;
        }
        ++packed_row;
    }
    return out;
}
// evMatrix::get_determinante3x3 10002F60 on the packed 3x3.
double det3(const std::array<float,9>& s) {
    const double m0=s[0],m1=s[1],m2=s[2],m3=s[3],m4=s[4],m5=s[5],m6=s[6],m7=s[7],m8=s[8];
    return double(float((m7*m3-m4*m6)*m2+(m4*m8-m5*m7)*m0-(m8*m3-m5*m6)*m1));
}
// evMatrix::get_determinante 10003140: expansion along the first four floats.
float determinant(const std::array<float,16>& m) {
    float sign_state=1.0f,sum=0.0f,sign=1.0f;
    for(int j=0;j<4;++j) {
        const double term=det3(submatrix(m,0,j))*double(m[std::size_t(j)]);
        const double signed_term=term*double(sign);
        const float next=f32(double(sign_state)*-1.0);
        sign_state=next;sign=next;
        sum=f32(signed_term+double(sum));
    }
    return sum;
}
}

Matrix::Matrix(): m{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1} {}

void Matrix::translate(float x,float y,float z) {
    if(x==0.0f && y==0.0f && z==0.0f) return;
    for(std::size_t r=0;r<4;++r)
        m[12+r]=f32(double(m[4+r])*double(y)+double(m[r])*double(x)+double(m[8+r])*double(z)+double(m[12+r]));
}
void Matrix::scale(float x,float y,float z) {
    const float factors[3]={x,y,z};
    for(std::size_t axis=0;axis<3;++axis) {
        if(factors[axis]==0.0f) continue;
        for(std::size_t r=0;r<4;++r) m[4*axis+r]=f32(double(m[4*axis+r])*double(factors[axis]));
    }
}
Matrix& Matrix::operator*=(const Matrix& other) {
    std::array<float,16> out{};
    for(std::size_t c=0;c<4;++c)
        for(std::size_t r=0;r<4;++r)
            out[4*c+r]=f32(double(m[4+r])*double(other.m[4*c+1])+double(m[r])*double(other.m[4*c])+
                           double(m[8+r])*double(other.m[4*c+2])+double(m[12+r])*double(other.m[4*c+3]));
    m=out;
    return *this;
}
bool Matrix::inverse() {
    const std::array<float,16> source=m;
    const float determinante=determinant(source);
    if(std::fabs(double(determinante))<0.00000011920929) return false;
    for(int row=0;row<4;++row)
        for(int col=0;col<4;++col) {
            const double cofactor=det3(submatrix(source,row,col));
            const int sign=1-2*((col+row)%2);
            m[std::size_t(row+4*col)]=f32(cofactor*double(sign)/double(determinante));
        }
    return true;
}
std::array<float,3> Matrix::apply(const std::array<float,3>& v) const {
    const double x=v[0],y=v[1],z=v[2];
    return {f32(double(m[4])*y+double(m[0])*x+double(m[8])*z+double(m[12])),
            f32(double(m[1])*x+double(m[5])*y+double(m[9])*z+double(m[13])),
            f32(double(m[2])*x+double(m[6])*y+double(m[10])*z+double(m[14]))};
}

namespace {
void apply_transform(Matrix& mat,const Transform& t) {
    if(t.rotation[0]!=0.0f || t.rotation[1]!=0.0f || t.rotation[2]!=0.0f)
        throw std::runtime_error("I2DataPointDesign: evMatrix::rotate on a container chain with rotation is not ported");
    mat.translate(t.position[0],t.position[1],t.position[2]);
    mat.scale(t.scaling[0],t.scaling[1],t.scaling[2]);
    mat.translate(t.center[0],t.center[1],t.center[2]);
}
}
Matrix transform_matrix(const Transform& t) {
    Matrix mat;
    apply_transform(mat,t);
    return mat;
}
// AbsoluteTransform recurses to the root first and applies Transform on the way back down, in place.
Matrix absolute_matrix(const std::vector<Transform>& chain) {
    Matrix mat;
    for(const auto& t:chain) apply_transform(mat,t);
    return mat;
}

Frame container_frame(const Box& box,const Matrix& mat) {
    const std::array<float,3> low{box[0],box[1],box[2]},high{box[3],box[4],box[5]};
    const std::array<std::array<float,3>,8> corners{{
        {low[0],low[1],low[2]},{high[0],low[1],low[2]},{high[0],high[1],low[2]},{low[0],high[1],low[2]},
        {low[0],low[1],high[2]},{high[0],low[1],high[2]},{high[0],high[1],high[2]},{low[0],high[1],high[2]}}};
    Frame frame;
    for(const auto& corner:corners) {
        const auto v=mat.apply(corner);
        if(v[0]<double(frame.left)) frame.left=v[0];
        if(v[0]>double(frame.right)) frame.right=v[0];
        if(v[1]<double(frame.bottom)) frame.bottom=v[1];
        if(v[1]>double(frame.top)) frame.top=v[1];
    }
    return frame;
}

Clip clip_box(const Frame& map_frame,const MapClip& percent) {
    Clip clip;
    const float width=f32(double(map_frame.right)-double(map_frame.left));
    const float height=f32(double(map_frame.top)-double(map_frame.bottom));
    clip.left=f32(double(width)*double(percent.left)/100.0+double(map_frame.left));
    clip.right=f32(double(map_frame.right)-double(width)*double(percent.right)/100.0);
    clip.top=f32(double(map_frame.top)-double(height)*double(percent.top)/100.0);
    clip.bottom=f32(double(height)*double(percent.bottom)/100.0+double(map_frame.bottom));
    return clip;
}

std::optional<Preset> calc_single(const SingleInput& input,int preset) {
    int move=preset-1;
    int step=(preset-1)/16+1; // C division truncates toward zero; preset 0 gives (-1)/16+1 = 1 and is overwritten below
    if(preset==0) step=0;
    move=move%16; // C remainder keeps the sign: preset 0 gives -1
    // The frame of the label at its own scale, before any move.
    Matrix scale_only;
    scale_only.scale(input.own.scaling[0],input.own.scaling[1],input.own.scaling[2]);
    Frame frame=container_frame(input.box,scale_only);
    const float max_x=f32((double(frame.right)-double(frame.left))*double(input.layout.move_amount)/100.0);
    const float max_y=f32((double(frame.top)-double(frame.bottom))*double(input.layout.move_amount)/100.0);
    const float step_amount=f32(double(step)/double(input.layout.move_steps));
    const float dir_x=move<0?moves_before_table[0]:moves[move][0];
    const float dir_y=move<0?moves_before_table[1]:moves[move][1];
    const float move_x=f32(double(max_x)*double(step_amount)*double(dir_x));
    const float move_y=f32(double(max_y)*double(step_amount)*double(dir_y));
    // The container moves to initial + move, then the absolute frame is taken.
    Transform moved=input.own;
    moved.position={f32(double(input.initial[0])+double(move_x)),f32(double(input.initial[1])+double(move_y)),input.initial[2]};
    std::vector<Transform> chain=input.ancestors;
    chain.push_back(moved);
    Matrix mat=absolute_matrix(chain);
    frame=container_frame(input.box,mat);
    const float label_width=f32(double(frame.right)-double(frame.left));
    const float label_height=f32(double(frame.top)-double(frame.bottom));
    const float clipped_width=f32(double(input.clip.right)-double(input.clip.left));
    const float clipped_height=f32(double(input.clip.top)-double(input.clip.bottom));
    const Clip& clip=input.clip;
    if(!(clipped_width>=label_width && clipped_height>=label_height && clip.left<=frame.right && clip.right>=frame.left &&
         clip.bottom<=frame.top && clip.top>=frame.bottom)) return std::nullopt;
    float translate_x=0,translate_y=0;
    if(clip.left<=frame.left) {if(clip.right<frame.right) translate_x=f32(double(clip.right)-double(frame.right));}
    else translate_x=f32(double(clip.left)-double(frame.left));
    if(clip.top>=frame.top) {if(clip.bottom>frame.bottom) translate_y=f32(double(clip.bottom)-double(frame.bottom));}
    else translate_y=f32(double(clip.top)-double(frame.top));
    Preset result;
    result.left=f32(double(frame.left)+double(translate_x));
    result.right=f32(double(frame.right)+double(translate_x));
    result.top=f32(double(frame.top)+double(translate_y));
    result.bottom=f32(double(frame.bottom)+double(translate_y));
    result.tip_x=f32(double(label_width)*0.5+double(result.left));
    result.tip_y=f32(double(label_height)*0.5+double(result.top));
    std::array<float,3> final_position{f32(double(input.initial[0])+double(move_x)),f32(double(input.initial[1])+double(move_y)),input.initial[2]};
    final_position=mat.apply(final_position);
    Matrix clip_matrix;
    clip_matrix.translate(-translate_x,-translate_y,-0.0f);
    mat*=clip_matrix;
    Matrix inverse=mat;
    inverse.inverse();
    final_position=inverse.apply(final_position);
    const float dx=f32(double(final_position[0])-double(input.initial[0]));
    const float dy=f32(double(final_position[1])-double(input.initial[1]));
    if(!(max_x>=std::fabs(dx) && max_y>=std::fabs(dy))) return std::nullopt;
    result.x=final_position[0];result.y=final_position[1];result.z=final_position[2];
    return result;
}

std::optional<Preset> calc_multi(const MultiInput& input,int preset) {
    if(preset<0 || std::size_t(preset)>=input.children.size()) return std::nullopt;
    const auto& child=input.children[std::size_t(preset)];
    std::vector<Transform> chain=input.chain;
    chain.push_back(child.own);
    const Matrix mat=absolute_matrix(chain);
    const Frame frame=container_frame(child.box,mat);
    const Clip& clip=input.clip;
    if(!(clip.left<=frame.left && clip.right>=frame.right && clip.top>=frame.top && clip.bottom<=frame.bottom)) return std::nullopt;
    Preset result;
    result.left=frame.left;result.right=frame.right;result.top=frame.top;result.bottom=frame.bottom;
    const float label_width=f32(double(frame.right)-double(frame.left));
    const float label_height=f32(double(frame.top)-double(frame.bottom));
    result.tip_x=f32(double(label_width)*0.5+double(frame.left));
    result.tip_y=f32(double(label_height)*0.5+double(frame.top));
    result.child=preset;
    return result;
}

void Design::pass(unsigned value) {
    if(type<2) locked_=value>1;
}
void Design::init(const AutoLayoutData& layout,std::size_t children,const std::function<std::optional<Preset>(int)>& calc) {
    std::size_t max_presets;
    if(locked_) max_presets=1;
    else if(type==0) max_presets=std::size_t(16*layout.move_steps+1);
    else if(type==1) max_presets=children;
    else max_presets=0;
    presets_.clear();
    if(locked_) {presets_.push_back(locked_preset_);return;}
    for(std::size_t i=0;i<max_presets;++i)
        if(const auto preset=calc(int(i))) presets_.push_back(*preset);
}
const Preset& Design::move_to_preset(std::size_t index) {
    if(index>=presets_.size()) throw std::out_of_range("I2DataPointDesign SETP: preset index out of range");
    locked_preset_=presets_[index];
    return locked_preset_;
}

void do_layout(const LayoutSteps& steps) {
    steps.pass(0);
    steps.recalculate();
    if(steps.delete_inactive()) {
        steps.pass(1);
        steps.recalculate();
    }
    steps.pass(2);
    steps.recalculate();
    steps.hide_inactive_road_labels();
}
}
