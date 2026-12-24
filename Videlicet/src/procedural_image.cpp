#include "videlicet/procedural_image.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "videlicet/peak.hpp"

namespace videlicet::procedural {
namespace {

std::string printf_f(double v) {char text[64];std::snprintf(text,sizeof text,"%f",v);return text;}

// S4L: the first four characters as one big-endian long. A word shorter than four characters holds its terminator within them, so it matches none of the four-letter keys.
bool s4l(const std::string& word,const char* key) {return word.size()>=4 && std::memcmp(word.data(),key,4)==0;}

// CP_VALUE_FLOAT 00545270 / CP_VALUE_INT 00545490: whether `word` is `name` (CP_DONE); GET answers "%f" / "%d", SET needs exactly one field and sets the update flag.
struct Cp {
    const std::string& word;const std::string& verb;const viz::Record& arguments;const Replies& replies;bool& update;
    bool real(const char* name,float& value) const {
        if(word!=name) return false;
        if(verb=="GET") replies.answer(printf_f(value));
        else if(verb!="SET") replies.fail(std::string("Location ")+name+" needs command SET or GET");
        else if(arguments.fields()!=1) replies.fail("Command SET needs one float as argument");
        else {value=float(std::atof(arguments[0].c_str()));update=true;}
        return true;
    }
    bool integer(const char* name,std::int32_t& value) const {
        if(word!=name) return false;
        if(verb=="GET") replies.answer(std::to_string(value));
        else if(verb!="SET") replies.fail(std::string("Location ")+name+" needs command SET or GET");
        else if(arguments.fields()!=1) replies.fail("Command SET needs one int as argument");
        else {value=std::atoi(arguments[0].c_str());update=true;}
        return true;
    }
};

// proceduralImage::OtcToInterpolationType 00619840 (the first argument field; anything else is an error and LINEAR) / interpolationTypeToOtc 00619940
bool interpolation(const std::string& word,const std::string& verb,const viz::Record& arguments,const Replies& replies,std::int32_t& value,bool& update) {
    if(word!="INTERPOLATION") return false;
    if(verb=="SET") {
        if(arguments.fields()<1) {replies.stop("INTERPOLATION SET without an argument (OtcToInterpolationType reads the argument record past its end)");return true;}
        const std::string& a=arguments[1];
        if(s4l(a,"CONS")) value=0;
        else if(s4l(a,"LINE")) value=1;
        else if(s4l(a,"SPLI")) value=2;
        else {replies.fail("Location INTERPOLATION command SET  needs arguments CONSTANT LINEAR or SPLINE");value=1;}
        update=true;return true;
    }
    if(verb=="GET") {replies.answer(value==0?"CONSTANT":value==1?"LINEAR":value==2?"SPLINE":"ERROR");return true;}
    replies.fail("Location INTERPOLATION supportes GET or SET");return true;
}

void not_supported(const char* kind,const std::string& word,const Replies& replies) {replies.fail(std::string("Image Procedural ")+kind+" : "+word+" Not supported");}

// proceduralNoiseImage::updateNoiseType 00618960
void update_noise_type(Noise& n,std::uint32_t type,bool& update) {
    update=true;n.noise_type=type;n.random_seed=800;
    switch(type) {
        case 0:n.turbulence1=1;n.turbulence2=1;n.turbulence3=1;n.frequency=10;n.exponent=5;break;
        case 1:n.turbulence1=2;n.turbulence2=2;n.turbulence3=8;n.frequency=2;n.exponent=5;break;
        case 2:n.turbulence1=2;n.turbulence2=2;n.turbulence3=8;n.frequency=4;n.exponent=1.5f;break;
        case 3:n.turbulence1=0.30000001f;n.turbulence2=1.4f;n.turbulence3=15;n.frequency=10;n.exponent=10;break;
        default:break;
    }
}

// proceduralNoiseImage::command 0061A970
void noise_command(Image& image,const std::string& word,const std::string& verb,const viz::Record& arguments,const Replies& replies) {
    Noise& n=image.noise;
    const Cp cp{word,verb,arguments,replies,image.need_update};
    if(cp.real("FACTOR_X",n.factor_x) || cp.real("FACTOR_Y",n.factor_y) || cp.real("TURBULENCE_1",n.turbulence1) || cp.real("TURBULENCE_2",n.turbulence2)
       || cp.integer("TURBULENCE_3",n.turbulence3) || cp.integer("RANDOM_SEED",n.random_seed) || cp.integer("FREQUENCY",n.frequency) || cp.real("EXPONENT",n.exponent)) return;
    if(word!="TYPE") {not_supported("Noise",word,replies);return;}
    if(verb=="SET") {
        const std::string& a=arguments[1];
        if(s4l(a,"WAVE")) update_noise_type(n,0,image.need_update);
        else if(s4l(a,"NOIS")) update_noise_type(n,3,image.need_update);
        else if(s4l(a,"CLOU")) update_noise_type(n,1,image.need_update);
        else if(s4l(a,"MARB")) update_noise_type(n,2,image.need_update);
        else replies.fail("Location TYPE needs argument WAVE CLOUDS MARBEL or NOISE");
        return;
    }
    if(verb=="GET") {
        static const char* const names[]={"WAVE","CLOUDS","MARBLE","NOISE"};
        replies.answer(n.noise_type<4?names[n.noise_type]:"ERROR");return;
    }
    replies.fail("Location NOISE*TYPE needes command SET or GET");
}

// proceduralGridimage::command 00619EC0
void grid_command(Image& image,const std::string& word,const std::string& verb,const viz::Record& arguments,const Replies& replies) {
    Grid& g=image.grid;
    const Cp cp{word,verb,arguments,replies,image.need_update};
    if(cp.real("WIDTH_X",g.width_x) || cp.real("WIDTH_Y",g.width_y) || cp.integer("LINES_X",g.lines_x) || cp.integer("LINES_Y",g.lines_y) || cp.real("POWER",g.power)) return;
    if(interpolation(word,verb,arguments,replies,g.interpolation,image.need_update)) return;
    not_supported("Grid",word,replies);
}

// proceduralGradientImage::command 0061B1C0
void gradient_command(Image& image,const std::string& word,const std::string& verb,const viz::Record& arguments,const Replies& replies) {
    Gradient& g=image.gradient;
    if(word!="DIRECTION") {not_supported("Gradient",word,replies);return;}
    if(verb=="SET") {
        const std::string& a=arguments[1];
        if(s4l(a,"DIAG")) g.direction=2;
        else if(s4l(a,"HORI")) g.direction=0;
        else if(s4l(a,"VERT")) g.direction=1;
        else {replies.fail("Location DIRECTION SET needs argument HORIZONTAL VERTICAL  or DIAGONAL");return;}
        image.need_update=true;return;
    }
    if(verb=="GET") {replies.answer(g.direction==0?"HORIZONTAL":g.direction==1?"VERTICAL":g.direction==2?"DIAGONAL":"ERROR");return;}
    replies.fail("Location DIRECTION  needs commands SET or GET");
}

// proceduralLightBlurImage::command 0061A390
void light_blur_command(Image& image,const std::string& word,const std::string& verb,const viz::Record& arguments,const Replies& replies) {
    LightBlur& l=image.light_blur;
    const Cp cp{word,verb,arguments,replies,image.need_update};
    if(cp.real("POS_X",l.pos_x) || cp.real("POS_Y",l.pos_y) || cp.real("SPREAD",l.spread) || cp.real("POWER",l.power)) return;
    if(interpolation(word,verb,arguments,replies,l.interpolation,image.need_update)) return;
    not_supported("LightBlur",word,replies);
}

// proceduralImageData::colorCommand 00619A80: COLOR_A / COLOR_B at `at` (one word below the type word), whatever the type; SET takes four fields 0..1 ((int)(atof * 255) into
// a byte), GET answers "%f %f %f %f" of byte / 255.
bool color_command(Image& image,const viz::Record& location,std::size_t at,const std::string& verb,const viz::Record& arguments,const Replies& replies) {
    if(location.fields()<at) return false;
    const std::string& word=location[at];
    if(word!="COLOR_A" && word!="COLOR_B") return false;
    auto& color=word=="COLOR_A"?image.color_a:image.color_b;
    if(verb=="SET") {
        if(arguments.fields()<4) {replies.stop(word+" SET with fewer than four values (colorCommand reads the argument record past its end)");return true;}
        for(int i=0;i<4;++i) color[i]=std::uint8_t(int(std::atof(arguments[i+1].c_str())*255.0));
        image.need_update=true;return true;
    }
    if(verb=="GET") {
        char text[160];
        std::snprintf(text,sizeof text,"%f %f %f %f",color[0]/255.0,color[1]/255.0,color[2]/255.0,color[3]/255.0);
        replies.answer(text);return true;
    }
    replies.fail("Location "+word+" needs command SET or GET");return true;
}

// ---- the generators -------------------------------------------------------------------------------------------------------------------------------------

// The process CRT's rand / srand (msvcr80: holdrand * 214013 + 2531011, bits 16..30)
int crt_rand(NoiseState& s) {s.holdrand=s.holdrand*214013u+2531011u;return int((s.holdrand>>16)&0x7fff);}

// perlin (P_init 005E4130, P_noise2 005E43E0, P_Noise2D 005E49E0): Ken Perlin's reference noise with B = 256, N = 4096
struct Perlin {
    int p[514];double g1[514],g2[514][2],g3[514][3];
    void init(NoiseState& s) {
        int i=0;
        for(;i<256;++i) {
            p[i]=i;
            g1[i]=double(crt_rand(s)%512-256)*0.00390625;
            for(int j=0;j<2;++j) g2[i][j]=double(crt_rand(s)%512-256)*0.00390625;
            const double l2=std::sqrt(g2[i][0]*g2[i][0]+g2[i][1]*g2[i][1]);
            g2[i][0]/=l2;g2[i][1]/=l2;
            for(int j=0;j<3;++j) g3[i][j]=double(crt_rand(s)%512-256)*0.00390625;
            const double l3=std::sqrt(g3[i][0]*g3[i][0]+g3[i][1]*g3[i][1]+g3[i][2]*g3[i][2]);
            g3[i][0]/=l3;g3[i][1]/=l3;g3[i][2]/=l3;
        }
        for(int m=i-1;m!=0;--m) {const int k=p[m];const int j=crt_rand(s)%256;p[m]=p[j];p[j]=k;}
        for(int k=0;k<258;++k) {
            p[256+k]=p[k];g1[256+k]=g1[k];
            g2[256+k][0]=g2[k][0];g2[256+k][1]=g2[k][1];
            g3[256+k][0]=g3[k][0];g3[256+k][1]=g3[k][1];g3[256+k][2]=g3[k][2];
        }
    }
    double noise2(NoiseState& s,const double vec[2]) {
        if(s.start) {s.start=false;init(s);}
        const double t=vec[0]+4096.0;const int tx=int(t);const double rx0=t-double(tx);
        const double u=vec[1]+4096.0;const int ty=int(u);const double ry0=u-double(ty);
        const int bx0=tx&255,bx1=(bx0+1)&255,by0=ty&255,by1=(by0+1)&255;
        const double rx1=rx0-1.0,ry1=ry0-1.0;
        const int i=p[bx0],j=p[bx1];
        const int b00=p[i+by0],b10=p[j+by0],b01=p[i+by1],b11=p[j+by1];
        const double sx=(3.0-rx0*2.0)*(rx0*rx0);
        const double u0=g2[b00][1]*ry0+g2[b00][0]*rx0;
        const double v0=g2[b10][1]*ry0+g2[b10][0]*rx1;
        const double a=(v0-u0)*sx+u0;
        const double u1=g2[b01][1]*ry1+g2[b01][0]*rx0;
        const double v1=g2[b11][1]*ry1+g2[b11][0]*rx1;
        const double b=(v1-u1)*sx+u1;
        const double sy=ry0*ry0*(3.0-(ry0+ry0));
        return (b-a)*sy+a;
    }
    double noise2d(NoiseState& s,double x,double y,double alpha,double beta,int n) {
        double sum=0,scale=1,v[2]{x,y};
        if(n<=0) return 0.0;
        for(;n!=0;--n) {sum+=noise2(s,v)/scale;scale*=alpha;v[0]*=beta;v[1]*=beta;}
        return sum;
    }
};
Perlin& perlin() {static Perlin tables{};return tables;}  // the tables are process globals in the original as well

// proceduralImage::Bspline3 006187B0
float bspline3(float x) {
    if(x>=2.0f) return 0.0f;
    if(x>=1.0f) {const float u=2.0f-x;return u*u*u;}
    if(x>=0.0f) {const float v=1.0f-x;return float(v*3.0f+1.0f+v*(v*3.0f)-v*(v*3.0f)*v);}
    if(x>=-1.0f) {const float v=x+1.0f;return float(v*3.0f+1.0f+v*(v*3.0f)-v*(v*3.0f)*v);}
    if(x<-2.0f) return 0.0f;
    const float u=x+2.0f;return u*u*u;
}
// the interpolation of the grid and light blur weight: CONSTANT 1 / 0, LINEAR pow(w, power), SPLINE Bspline3(2 - 2 pow(w, power)) / 4 (0 for w <= 0); another value keeps w
float interpolate(float w,std::int32_t type,float power) {
    if(type==0) return w<=0.0f?0.0f:1.0f;
    if(type==1) return w<=0.0f?0.0f:float(std::pow(w,power));
    if(type==2) {
        if(w<=0.0f) return 0.0f;
        float q=float(std::pow(w,power));
        q=1.0f-q+1.0f-q;
        return float(bspline3(q)*0.25);
    }
    return w;
}
std::uint8_t to_byte(double v) {return std::uint8_t(int(v));}

struct Generator {
    Image& image;NoiseState& state;
    float fg[4],bg[4];
    // gradient (spline2D with two points 0065F230 / 0065F510 / 0065FCD0: TWO_POINTS is the projection onto the segment; the FREE direction adds the same point twice, which
    // replaces it: ONE_POINT, colour B everywhere)
    float x0=0,y0=0,dx=0,dy=0;bool one_point=false;
    // grid
    float dx2=0,dy2=0;
    std::uint8_t out[4];
    void calculate() {
        for(int i=0;i<4;++i) {fg[i]=float(image.color_a[i]);bg[i]=float(image.color_b[i]);}
        switch(image.type) {
            case type_noise: {
                state.holdrand=std::uint32_t(image.noise.random_seed);   // srand
                perlin().init(state);
                break;
            }
            case type_grid: {
                const float wx=image.grid.width_x/100.0f,wy=image.grid.width_y/100.0f;
                dx2=float(double(image.grid.lines_x)*0.5*wx);
                dy2=float(double(image.grid.lines_y)*0.5*wy);
                break;
            }
            case type_gradient: {
                float sx=0,sy=0,ex=0,ey=0;
                switch(image.gradient.direction) {
                    case 0:sx=0;sy=0.5f;ex=1;ey=0.5f;break;
                    case 1:sx=0.5f;sy=0;ex=0.5f;ey=1;break;
                    case 2:sx=0;sy=0;ex=1;ey=1;break;
                    default:break;
                }
                one_point=sx==ex && sy==ey;
                x0=sx;y0=sy;
                const float vx=ex-sx,vy=ey-sy;
                if(!one_point) {const float f=float(1.0/(vx*vx+vy*vy));dx=vx*f;dy=vy*f;}
                break;
            }
            default:break;
        }
    }
    const std::uint8_t* color(float x,float y) {
        switch(image.type) {
            case type_noise: {
                const Noise& n=image.noise;
                const double v=perlin().noise2d(state,n.factor_x/100.0*x,n.factor_y/100.0*y,n.turbulence1,n.turbulence2,n.turbulence3)+1024.0;
                const float res=float(v-double(int(v)));
                const float c=float(std::cos(res*double(2*n.frequency)*3.141592653589793)*0.5+0.5);
                const float w=float(std::pow(double(c),double(float(n.exponent/10.0))));
                for(int i=0;i<4;++i) out[i]=to_byte(fg[i]*(1.0-w)+bg[i]*w);
                break;
            }
            case type_grid: {
                const Grid& g=image.grid;
                const float fx=float(g.lines_x)*x,fy=float(g.lines_y)*y;
                const float v5=fx-float(int(fx)),v8=fy-float(int(fy));
                float wy=0,wx=0;
                if(v5!=0.0f) {
                    if(double(dx2)>=double(v5)) wy=1.0f-v5/dx2;
                    if(v5>=1.0f-dx2) {const float t=1.0f-(1.0f-v5)/dx2;if(t>wy) wy=t;}
                }
                if(v8!=0.0f) {
                    if(double(dy2)>=double(v8)) wx=1.0f-v8/dy2;
                    if(v8>=1.0f-dy2) {const float t=1.0f-(1.0f-v8)/dy2;if(t>wx) wx=t;}
                }
                const float w=interpolate(wx<=wy?wy:wx,g.interpolation,g.power);
                for(int i=0;i<4;++i) out[i]=to_byte(bg[i]*(1.0-w)+w*fg[i]);
                break;
            }
            case type_gradient: {
                if(one_point) {for(int i=0;i<4;++i) out[i]=to_byte(bg[i]);break;}
                const float t=(y-y0)*dy+(x-x0)*dx;
                for(int i=0;i<4;++i) out[i]=to_byte(fg[i]*(1.0f-t)+t*bg[i]);
                break;
            }
            case type_light_blur: {
                const LightBlur& l=image.light_blur;
                const double ddy=y-l.pos_y/100.0,ddx=x-l.pos_x/100.0;
                const float w0=float(1.0-float(std::sqrt(float(ddy*ddy+ddx*ddx)))*100.0/l.spread);
                const float w=interpolate(w0,l.interpolation,l.power);
                for(int i=0;i<4;++i) out[i]=to_byte(fg[i]*w+bg[i]*(1.0-w));
                break;
            }
            default:
                for(int i=0;i<4;++i) out[i]=0;
                break;
        }
        return out;
    }
};

std::uint32_t le32(const std::vector<std::uint8_t>& raw) {
    return raw.size()<4?0u:std::uint32_t(raw[0])|std::uint32_t(raw[1])<<8|std::uint32_t(raw[2])<<16|std::uint32_t(raw[3])<<24;
}
float lef(const std::vector<std::uint8_t>& raw) {const auto v=le32(raw);float f;std::memcpy(&f,&v,4);return f;}

}  // namespace

void Image::set_type(std::uint32_t value) {
    if(type==value) return;
    type=value;
    switch(value) {
        case type_noise:noise=Noise{};break;
        case type_grid:grid=Grid{};break;
        case type_gradient:gradient=Gradient{};break;
        case type_light_blur:light_blur=LightBlur{};break;
        default:return;   // no object: the original's later calls through it would crash (only a damaged file has such a type)
    }
    need_update=true;
}

void command(Image& image,const viz::Record& location,std::size_t at,const std::string& verb,const viz::Record& arguments,const Replies& replies) {
    const std::size_t last=location.fields();
    if(last<at) return;
    const std::string& word=location[at];
    if(last!=at) {
        if(color_command(image,location,at+1,verb,arguments,replies)) return;
        static const char* const names[]={"NOISE","GRID","GRADIENT","LIGHTBLUR"};
        for(std::uint32_t t=0;t<4;++t) {
            if(word!=names[t]) continue;
            if(image.type!=t) {replies.fail(std::string("Image is not of type  ")+names[t]);return;}
            if(location.fields()<at+1) return;   // the type commands answer nothing without a word below them
            const std::string& sub=location[at+1];
            switch(t) {
                case type_noise:noise_command(image,sub,verb,arguments,replies);break;
                case type_grid:grid_command(image,sub,verb,arguments,replies);break;
                case type_gradient:gradient_command(image,sub,verb,arguments,replies);break;
                default:light_blur_command(image,sub,verb,arguments,replies);break;
            }
            return;
        }
        replies.fail("Unknown location "+word);return;
    }
    if(word!="TYPE") return;
    if(verb=="GET") {
        static const char* const names[]={"NOISE","GRID","GRADIENT","LIGHTBLUR"};
        if(image.type<4) replies.answer(names[image.type]);
        return;
    }
    if(verb=="SET") {
        const std::string& a=arguments[0];
        if(a=="NOISE") image.set_type(type_noise);
        else if(a=="GRID") image.set_type(type_grid);
        else if(a=="GRADIENT") image.set_type(type_gradient);
        else if(a=="LIGHTBLUR") image.set_type(type_light_blur);
        else replies.fail("Location TYPE SET needs  argument  NOISE GRID GRADIENT or LIGHTBLUR");
        return;
    }
    replies.fail("Location TYPE needs command SET or GET");
}

void load(Image& image,const peak::TagTree& tags,std::size_t at) {
    for(const auto child:tags.nodes.at(at).children) {
        const auto& n=tags.nodes[child];
        if(n.group!=7) continue;
        switch(n.subtype) {
            case 0x1d:image.set_type(le32(n.raw));break;
            case 0x1f:case 0x20: {
                auto& color=n.subtype==0x1f?image.color_a:image.color_b;
                for(std::size_t i=0;i<4 && i<n.raw.size();++i) color[i]=n.raw[i];
                break;
            }
            case 0x1e: {
                // the current type object's Load reads its own tags until the end of 071E; tags of the other types are skipped
                const auto leaf=[&](std::uint8_t sub)->const std::vector<std::uint8_t>* {
                    for(const auto c:n.children) if(tags.nodes[c].group==7 && tags.nodes[c].subtype==sub) return &tags.nodes[c].raw;
                    return nullptr;
                };
                const auto f=[&](std::uint8_t sub,float& v) {if(const auto r=leaf(sub)) v=lef(*r);};
                const auto i=[&](std::uint8_t sub,std::int32_t& v) {if(const auto r=leaf(sub)) v=std::int32_t(le32(*r));};
                switch(image.type) {
                    case type_noise:f(0x26,image.noise.factor_x);f(0x27,image.noise.factor_y);f(0x28,image.noise.turbulence1);f(0x29,image.noise.turbulence2);
                               i(0x2a,image.noise.turbulence3);i(0x2b,image.noise.frequency);f(0x2c,image.noise.exponent);i(0x2d,image.noise.random_seed);break;
                    case type_gradient:if(const auto r=leaf(0x32)) image.gradient.direction=le32(*r);break;
                    case type_grid:i(0x38,image.grid.lines_x);i(0x39,image.grid.lines_y);f(0x3a,image.grid.width_x);f(0x3b,image.grid.width_y);
                              i(0x3c,image.grid.interpolation);f(0x3d,image.grid.power);break;
                    case type_light_blur:f(0x41,image.light_blur.pos_x);f(0x42,image.light_blur.pos_y);f(0x43,image.light_blur.spread);
                                    i(0x44,image.light_blur.interpolation);f(0x45,image.light_blur.power);break;
                    default:break;
                }
                break;
            }
            default:break;
        }
    }
}

unsigned pixel_size(unsigned format) {
    switch(format) {case 0x1900:case 0x1906:case 0x1909:case 0x80E1:return 1;case 0x190A:return 2;case 0x1907:case 0x80E0:return 3;case 0x1908:return 4;default:return 0;}
}

void update_pixels(Image& image,NoiseState& state,std::span<std::uint8_t> pixels,unsigned width,unsigned height,unsigned format) {
    if(image.type>3) return;
    Generator gen{image,state,{},{},0,0,0,0,false,0,0,{}};
    gen.calculate();
    image.need_update=false;
    const unsigned size=pixel_size(format);
    std::size_t offset=0;
    const float fw=float(width),fh=float(height);
    for(float y=0.5f;fh>y;y+=1.0f) {
        const float v=y/fh;
        for(float x=0.5f;double(fw)>double(x);x+=1.0f) {
            const std::uint8_t* c=gen.color(x/fw,v);
            if(offset+size>pixels.size()) return;
            std::uint8_t* d=pixels.data()+offset;
            switch(format) {
                case 0x1906:d[0]=c[3];break;
                case 0x1907:d[0]=c[0];d[1]=c[1];d[2]=c[2];break;
                case 0x1908:d[0]=c[0];d[1]=c[1];d[2]=c[2];d[3]=c[3];break;
                case 0x1909:d[0]=std::uint8_t((unsigned(c[0])+c[1]+c[2])/3);break;
                case 0x190A:d[0]=std::uint8_t((unsigned(c[0])+c[1]+c[2])/3);d[1]=c[3];break;
                default:break;
            }
            offset+=size;
        }
    }
}

}  // namespace videlicet::procedural
