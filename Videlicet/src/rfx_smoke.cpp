#include "videlicet/rfx_smoke.hpp"
#include "text_effect_random.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <sstream>
#include <stdexcept>

namespace videlicet::runtime::rfx_smoke {
namespace {
using Vec3=std::array<float,3>;
using Mat4=std::array<float,16>; // Column-major, as the plugin's matrix helpers.
constexpr double degrees_to_radians=0.0174532925199433;

double next_rand(RandomState& random) {return double(videlicet::render::detail::textfx_random_next(random));}

Mat4 identity() {return {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};}
// 10008B90/10008C90/10008D90: post-multiply by a rotation about X/Y/Z
// (degrees); a zero angle leaves the matrix untouched.
void rotate_x(Mat4& m,float degrees) {
    if(degrees==0) return;
    const auto c=float(std::cos(degrees*degrees_to_radians)),s=float(std::sin(degrees*degrees_to_radians));
    for(int k=0;k<4;++k) {const auto a=m[4+k],b=m[8+k];m[4+k]=b*s+a*c;m[8+k]=b*c-a*s;}
}
void rotate_y(Mat4& m,float degrees) {
    if(degrees==0) return;
    const auto c=float(std::cos(degrees*degrees_to_radians)),s=float(std::sin(degrees*degrees_to_radians));
    for(int k=0;k<4;++k) {const auto a=m[k],b=m[8+k];m[k]=a*c-b*s;m[8+k]=b*c+a*s;}
}
void rotate_z(Mat4& m,float degrees) {
    if(degrees==0) return;
    const auto c=float(std::cos(degrees*degrees_to_radians)),s=float(std::sin(degrees*degrees_to_radians));
    for(int k=0;k<4;++k) {const auto a=m[k],b=m[4+k];m[k]=b*s+a*c;m[4+k]=b*c-a*s;}
}
// 10009C20: post-multiply by a rotation about an arbitrary axis. A
// zero-length axis is used unnormalized, as in the original.
void rotate_axis(Mat4& m,float degrees,Vec3 axis) {
    const auto angle=degrees*degrees_to_radians;
    const auto length=float(std::sqrt(axis[0]*axis[0]+axis[1]*axis[1]+axis[2]*axis[2]));
    if(length>0) for(auto& v:axis) v=(1.0f/length)*v;
    const auto x=axis[0],y=axis[1],z=axis[2];
    const auto c=float(std::cos(angle)),s=float(std::sin(angle)),t=1.0f-c;
    const std::array<float,9> r{x*x*t+c, x*y*t+z*s, x*z*t-y*s,
                                x*y*t-z*s, y*y*t+c, y*z*t+x*s,
                                x*z*t+y*s, y*z*t-x*s, z*z*t+c};
    Mat4 out=m;
    for(int col=0;col<3;++col) for(int k=0;k<4;++k)
        out[col*4+k]=m[k]*r[col*3]+m[4+k]*r[col*3+1]+m[8+k]*r[col*3+2];
    m=out;
}
// 10008A90: post-multiply by a scale, skipping zero factors.
void scale(Mat4& m,const Vec3& s) {
    for(int axis=0;axis<3;++axis) if(s[axis]!=0) for(int k=0;k<4;++k) m[axis*4+k]*=s[axis];
}
// 100091C0: point transform (includes translation).
Vec3 transform(const Mat4& m,const Vec3& v) {
    return {m[8]*v[2]+m[4]*v[1]+m[0]*v[0]+m[12],
            m[9]*v[2]+m[1]*v[0]+m[5]*v[1]+m[13],
            m[10]*v[2]+m[2]*v[0]+m[6]*v[1]+m[14]};
}
// 10009BB0: normalizes in place when the length is positive; returns length.
float normalize(Vec3& v) {
    const auto length=float(std::sqrt(v[0]*v[0]+v[2]*v[2]+v[1]*v[1]));
    if(length>0) {const auto inverse=1.0f/length;v[0]*=inverse;v[1]*=inverse;v[2]*=inverse;}
    return length;
}
// 10001270: facing angle (radians) of a unit (x,y) direction.
float facing(float x,float y) {
    if(x>1.0f) x=1.0f;
    else if(x<-1.0f) x=-1.0f;
    else if(x>-0.00000011920929f && x<0.00000011920929f) return y<0?3.1415927f:0.0f;
    return y<0?float(std::numbers::pi-float(std::asin(x))):float(std::asin(x));
}

float number(const std::map<std::string,float>& values,const char* name,float fallback) {
    const auto it=values.find(name);
    if(it==values.end()) return fallback;
    if(!std::isfinite(it->second)) throw std::invalid_argument(std::string("nonfinite RFxSmoke ")+name);
    return it->second;
}
std::int32_t integer(const std::map<std::string,float>& values,const char* name,std::int32_t fallback) {
    return std::int32_t(number(values,name,float(fallback)));
}
bool flag(const std::map<std::string,float>& values,const char* name,bool fallback) {
    return number(values,name,fallback?1.0f:0.0f)!=0;
}
}

EmitterParameters emitter_parameters(const std::map<std::string,float>& values,const StringLookup& strings) {
    EmitterParameters p;
    const auto text=[&](const char* name,std::string fallback) {
        if(strings) if(auto value=strings(name)) return *value;
        return fallback;
    };
    p.number_of_particles=integer(values,"number_of_particles",p.number_of_particles);
    if(p.number_of_particles<0 || p.number_of_particles>25000) throw std::invalid_argument("invalid RFxSmoke number_of_particles");
    p.preroll_fields=integer(values,"preroll_fields",p.preroll_fields);
    if(p.preroll_fields<0 || p.preroll_fields>10000) throw std::invalid_argument("invalid RFxSmoke preroll_fields");
    p.birth_rate=number(values,"birth_rate",p.birth_rate);
    p.size_birth_x=number(values,"size_birth_x",p.size_birth_x);
    p.size_death_x=number(values,"size_death_x",p.size_death_x);
    p.size_birth_y=number(values,"size_birth_y",p.size_birth_y);
    p.size_death_y=number(values,"size_death_y",p.size_death_y);
    p.size_lock=flag(values,"size_lock",p.size_lock);
    p.size_birth_spread_x=number(values,"size_birth_spread_x",p.size_birth_spread_x);
    p.size_birth_spread_y=number(values,"size_birth_spread_y",p.size_birth_spread_y);
    p.size_death_spread_x=number(values,"size_death_spread_x",p.size_death_spread_x);
    p.size_death_spread_y=number(values,"size_death_spread_y",p.size_death_spread_y);
    p.rot_start=number(values,"rot_start",p.rot_start);
    p.rot_start_spread=number(values,"rot_start_spread",p.rot_start_spread);
    p.rot_change=number(values,"rot_change",p.rot_change);
    p.rot_change_spread=number(values,"rot_change_spread",p.rot_change_spread);
    p.rot_follow_path=flag(values,"rot_follow_path",p.rot_follow_path);
    p.alpha_curve=text("alpha_curve",p.alpha_curve);
    p.color=text("color",p.color);
    p.life_time=number(values,"life_time",p.life_time);
    p.life_time_spread=number(values,"life_time_spread",p.life_time_spread);
    p.life_time_scale=number(values,"life_time_scale",p.life_time_scale);
    const auto spawn=integer(values,"spawn_type",int(p.spawn_type));
    if(spawn<0 || spawn>3) throw std::invalid_argument("invalid RFxSmoke spawn_type");
    p.spawn_type=SpawnType(spawn);
    p.spawn_range_x=number(values,"spawn_range_x",p.spawn_range_x);
    p.spawn_range_y=number(values,"spawn_range_y",p.spawn_range_y);
    p.spawn_range_z=number(values,"spawn_range_z",p.spawn_range_z);
    p.spawn_offset=number(values,"spawn_offset",p.spawn_offset);
    p.spawn_cont_name=text("spawn_cont_name",p.spawn_cont_name);
    p.spawn_cont_ref_plane=SpawnRefPlane(integer(values,"spawn_cont_ref_plane",int(p.spawn_cont_ref_plane))!=0);
    p.spawn_cont_coord=ReferenceFrame(integer(values,"spawn_cont_coord",int(p.spawn_cont_coord))!=0);
    p.spawn_image=text("spawn_image",p.spawn_image);
    p.spawn_image_bool=flag(values,"spawn_image_bool",p.spawn_image_bool);
    p.opening_angle_x=number(values,"opening_angle_x",p.opening_angle_x);
    p.opening_angle_z=number(values,"opening_angle_z",p.opening_angle_z);
    p.opening_angle_twist=number(values,"opening_angle_twist",p.opening_angle_twist);
    p.opening_angle_lock=flag(values,"opening_angle_lock",p.opening_angle_lock);
    p.initial_speed=number(values,"initial_speed",p.initial_speed);
    p.initial_speed_spread=number(values,"initial_speed_spread",p.initial_speed_spread);
    p.initial_rot_x=number(values,"initial_rot_x",p.initial_rot_x);
    p.initial_rot_z=number(values,"initial_rot_z",p.initial_rot_z);
    p.initial_align_to_spawn_center=flag(values,"initial_align_to_spawn_center",p.initial_align_to_spawn_center);
    p.gravity=number(values,"gravity",p.gravity);
    p.turbulence_x=number(values,"turbulence_x",p.turbulence_x);
    p.turbulence_y=number(values,"turbulence_y",p.turbulence_y);
    p.turbulence_z=number(values,"turbulence_z",p.turbulence_z);
    p.wind_force=number(values,"wind_force",p.wind_force);
    p.wind_rot_x=number(values,"wind_rot_x",p.wind_rot_x);
    p.wind_rot_z=number(values,"wind_rot_z",p.wind_rot_z);
    p.air_resistance=number(values,"air_resistance",p.air_resistance);
    p.wind_image=text("wind_image",p.wind_image);
    p.wind_image_range_x=number(values,"wind_image_range_x",p.wind_image_range_x);
    p.wind_image_range_y=number(values,"wind_image_range_y",p.wind_image_range_y);
    p.use_wind_image=flag(values,"use_wind_image",p.use_wind_image);
    p.reference=ReferenceFrame(integer(values,"reference",int(p.reference))!=0);
    p.billboard=Billboard(integer(values,"billboard",int(p.billboard))!=0);
    p.sort=flag(values,"sort",p.sort);
    p.disable_depth=flag(values,"disable_depth",p.disable_depth);
    p.use_array=flag(values,"use_array",p.use_array);
    p.freeze_motion=flag(values,"freeze_motion",p.freeze_motion);
    return p;
}

std::vector<ColorKeyframe> parse_color_curve(std::string_view text) {
    std::istringstream stream{std::string(text)};
    std::vector<ColorKeyframe> keyframes;
    ColorKeyframe k;
    while(stream>>k.time>>k.r>>k.g>>k.b) keyframes.push_back(k);
    return keyframes;
}
std::array<std::array<std::uint8_t,3>,1024> bake_color_curve(const std::vector<ColorKeyframe>& keyframes) {
    // 10002C40: entries a keyframe pair does not cover stay zero (memset).
    std::array<std::array<std::uint8_t,3>,1024> table{};
    const auto byte=[](double value) {return std::uint8_t(std::int32_t(value*255.0));};
    for(std::size_t i=1;i<keyframes.size();++i) {
        const auto& a=keyframes[i-1];const auto& b=keyframes[i];
        const auto start=std::int32_t(a.time*1024.0),end=std::int32_t(1024.0*b.time);
        if(start>=end) continue;
        const auto span=float(end-start);
        const double dr=(double(b.r)-a.r)/span,dg=(double(b.g)-a.g)/span,db=(double(b.b)-a.b)/span;
        for(std::int32_t k=0;k<end-start;++k) {
            // The original writes out of range for times outside [0,1].
            const auto index=start+k;
            if(index<0 || index>=1024) continue;
            table[std::size_t(index)]={byte(k*dr+a.r),byte(k*dg+a.g),byte(k*db+a.b)};
        }
    }
    return table;
}
std::vector<AlphaKeyframe> parse_alpha_curve(std::string_view text) {
    std::istringstream stream{std::string(text)};
    std::vector<AlphaKeyframe> keyframes;
    AlphaKeyframe k;
    while(stream>>k.time>>k.value) keyframes.push_back(k);
    return keyframes;
}
std::array<float,512> bake_alpha_curve(const std::vector<AlphaKeyframe>& keyframes) {
    // 10001360 builds an Akima spline; 10001730 evaluates it. Fewer than two
    // keyframes, or non-increasing times, leave the original evaluating null
    // or uninitialized coefficient arrays.
    const auto n=std::int32_t(keyframes.size());
    if(n<2) throw std::invalid_argument("RFxSmoke alpha_curve needs at least two keyframes");
    const auto count=std::size_t(n);
    std::vector<double> xs(count+4),ys(count+4),ms(count+4),ts(count),cs(count),ds(count);
    const auto X=[&](std::int32_t i)->double& {return xs[std::size_t(i+2)];};
    const auto Y=[&](std::int32_t i)->double& {return ys[std::size_t(i+2)];};
    const auto M=[&](std::int32_t i)->double& {return ms[std::size_t(i+2)];};
    for(std::int32_t i=0;i<n;++i) {X(i)=keyframes[std::size_t(i)].time;Y(i)=keyframes[std::size_t(i)].value;}
    for(std::int32_t i=1;i<n;++i)
        if(X(i-1)>=X(i)) throw std::invalid_argument("RFxSmoke alpha_curve times must increase");
    // With two keyframes the original reads x[2] before writing it; every
    // result below is independent of that value except x[2]==x[1].
    if(n==2) X(2)=X(1)+(X(1)-X(0));
    X(-1)=X(1)+X(0)-X(2);
    X(-2)=X(-1)+X(0)-X(1);
    X(n)=X(n-2)+X(n-1)-X(n-3);
    X(n+1)=X(n-1)+X(n)-X(n-2);
    for(std::int32_t j=0;j<n-1;++j) M(j)=(Y(j+1)-Y(j))/(X(j+1)-X(j));
    // M(1) is still zero here when n==2 (the original zeroes m[-2..3]), which
    // bends a two-keyframe curve: end tangents 1.5*m and 0.5*m.
    Y(-1)=(M(1)-M(0)*2.0)*(X(0)-X(-1))+Y(0);
    M(-1)=(Y(0)-Y(-1))/(X(0)-X(-1));
    Y(-2)=(X(-1)-X(-2))*(M(0)-M(-1)*2.0)+Y(-1);
    M(-2)=(Y(-1)-Y(-2))/(X(-1)-X(-2));
    Y(n)=(M(n-2)*2.0-M(n-3))*(X(n)-X(n-1))+Y(n-1);
    M(n-1)=(Y(n)-Y(n-1))/(X(n)-X(n-1));
    Y(n+1)=(M(n-1)*2.0-M(n-2))*(X(n+1)-X(n))+Y(n);
    M(n)=(Y(n+1)-Y(n))/(X(n+1)-X(n));
    for(std::int32_t i=0;i<n;++i) {
        const auto a=std::fabs(M(i+1)-M(i)),b=std::fabs(M(i-1)-M(i-2));
        ts[std::size_t(i)]=b+a<=0.0?0.0:(a*M(i-1)+b*M(i))/(b+a); // Zero, not the usual average.
    }
    for(std::int32_t m=0;m<n-1;++m) {
        const auto h=X(m+1)-X(m);
        cs[std::size_t(m)]=(M(m)*3.0-ts[std::size_t(m)]*2.0-ts[std::size_t(m+1)])/h;
        ds[std::size_t(m)]=(ts[std::size_t(m+1)]+ts[std::size_t(m)]-M(m)*2.0)/(h*h);
    }
    std::array<float,512> table{};
    std::int32_t cached=0; // 10001730 caches the last segment in a global.
    for(std::int32_t index=0;index<512;++index) {
        const auto query=double(index)/511.0;
        auto segment=cached,high=n-1;
        if(segment>=high || segment<0) segment=0;
        if(query<X(segment) || query>X(segment+1)) {
            segment=0;
            do {
                const auto middle=(high+segment)/2;
                if(query>=X(middle)) segment=middle;else high=middle;
            } while(high>segment+1);
        }
        cached=segment;
        const auto dx=query-X(segment);
        const auto s=std::size_t(segment);
        auto value=float(dx*((ds[s]*dx+cs[s])*dx+ts[s])+Y(segment));
        if(!(value<=1.0f)) value=1.0f; // NaN also lands here.
        else if(value<0.0f) value=0.0f;
        table[std::size_t(index)]=value;
    }
    return table;
}
CurveTables bake_curves(const EmitterParameters& parameters) {
    CurveTables curves;
    curves.color=bake_color_curve(parse_color_curve(parameters.color));
    curves.alpha=bake_alpha_curve(parse_alpha_curve(parameters.alpha_curve));
    return curves;
}

std::array<float,3> sample_spawn_cube(const EmitterParameters& p,RandomState& random) {
    const auto axis=[&](float range) {
        if(range==0) return 0.0f;
        const auto sample=float(next_rand(random)*range/32767.0);
        return sample-range*0.5f;
    };
    const auto x=axis(p.spawn_range_x);const auto y=axis(p.spawn_range_y);const auto z=axis(p.spawn_range_z);
    return {x,y,z};
}
std::array<float,3> sample_spawn_sphere(const EmitterParameters& p,RandomState& random) {
    Vec3 direction{};
    if(p.spawn_range_x!=0) direction[0]=float(next_rand(random)/32767.0)-0.5f;
    if(p.spawn_range_y!=0) direction[1]=float(next_rand(random)/32767.0)-0.5f;
    if(p.spawn_range_z!=0) direction[2]=float(next_rand(random)/32767.0)-0.5f;
    if(normalize(direction)==0) return {0,0,0};
    const auto offset=p.spawn_offset/100.0f;
    const auto radius=(1.0f-float(next_rand(random)*offset/32767.0))*0.5f;
    for(auto& v:direction) v*=radius;
    return {p.spawn_range_x*direction[0],direction[1]*p.spawn_range_y,p.spawn_range_z*direction[2]};
}
std::optional<std::array<float,3>> sample_spawn_image(const EmitterParameters& p,RandomState& random,
    const ImageAlphaTest& alpha_test,unsigned max_attempts) {
    if(!alpha_test) throw std::invalid_argument("RFxSmoke image spawn requires an alpha test callback");
    // PLUGIN_NEW_GEOM 100077E0 sets the box to +-range/2; 10003940 then
    // samples twice its width/height from the minimum corner.
    const auto min_x=p.spawn_range_x*-0.5f,min_y=p.spawn_range_y*-0.5f;
    const auto width=p.spawn_range_x*0.5f-min_x,height=p.spawn_range_y*0.5f-min_y;
    for(unsigned attempt=0;attempt<max_attempts;++attempt) {
        const auto x=float(next_rand(random)*(width+width)/32767.0)+min_x;
        const auto y=float(next_rand(random)*(height+height)/32767.0)+min_y;
        if(alpha_test(x,y)>0.0f) {
            float z=0;
            if(p.spawn_range_z>0) z=float(next_rand(random)*(p.spawn_range_z+p.spawn_range_z)/32767.0);
            return std::array<float,3>{x,y,z};
        }
    }
    return std::nullopt;
}
std::array<float,3> sample_cone_direction(float opening_angle_x_degrees,float opening_angle_z_degrees,RandomState& random) {
    // Caller 10003940 passes (angle_z, angle_x) in radians.
    const auto a2=float(3.141592653589793*(opening_angle_z_degrees/180.0));
    const auto a3=float(opening_angle_x_degrees/180.0*3.141592653589793);
    float theta=1.5707963705062866f,phi=0;
    if(a2!=0) {
        const auto t=float(a2/3.141592653589793);
        const auto span=t+t;
        const auto sample=float(next_rand(random)*span/32767.0);
        theta=float(std::acos(sample-t));
    }
    if(a3!=0) phi=float(next_rand(random)*a3/32767.0)-float(a3*0.5);
    const auto sin_theta=float(std::sin(theta)),cos_theta=float(std::cos(theta));
    const auto negative=-sin_theta;
    // 10009320 negates the assembled (cos, -sin cos, -sin sin) vector.
    return {-cos_theta,-(float(std::cos(phi))*negative),-(float(std::sin(phi))*negative)};
}

int render_mode(const EmitterParameters& p) {
    if(p.reference==ReferenceFrame::world) return p.billboard==Billboard::particle?3:2;
    return p.billboard==Billboard::particle?1:0;
}

void require_supported(const EmitterParameters& p) {
    if(p.spawn_type==SpawnType::container) throw std::runtime_error("RFxSmoke container spawn not reconstructed");
    if(p.spawn_type==SpawnType::image) throw std::runtime_error("RFxSmoke image spawn resolution not reconstructed");
    if(p.reference==ReferenceFrame::world) throw std::runtime_error("RFxSmoke World reference not reconstructed");
    if(p.wind_force!=0 || p.use_wind_image) throw std::runtime_error("RFxSmoke wind not reconstructed");
    if(p.use_array) throw std::runtime_error("RFxSmoke use_array builders not reconstructed");
    if(p.sort) throw std::runtime_error("RFxSmoke depth sort not reconstructed");
}

namespace {
Particle spawn_particle(const EmitterParameters& p,const CurveTables& curves,double dt,RandomState& random,
                        const ImageAlphaTest& spawn_image_alpha_test,bool& spawned) {
    Particle particle;
    spawned=true;
    switch(p.spawn_type) {
        case SpawnType::cube: particle.position=sample_spawn_cube(p,random); break;
        case SpawnType::sphere: particle.position=sample_spawn_sphere(p,random); break;
        case SpawnType::image: {
            const auto point=sample_spawn_image(p,random,spawn_image_alpha_test);
            if(!point) {spawned=false;return particle;}
            particle.position=*point;break;
        }
        case SpawnType::container: throw std::runtime_error("RFxSmoke container spawn not reconstructed");
    }
    particle.age=0;
    auto life_span=p.life_time_spread*p.life_time/100.0f;
    const auto life_low=p.life_time-life_span;life_span=life_span*2.0f;
    particle.life_time=life_span==0?life_low:float(float(next_rand(random)*life_span/32767.0)+life_low);
    const auto fields=float(particle.life_time/dt+1.0);
    Vec3 direction{};
    if(p.initial_align_to_spawn_center) {
        direction=particle.position;normalize(direction);
    } else {
        direction=sample_cone_direction(p.opening_angle_x,p.opening_angle_z,random);
        if(p.opening_angle_twist!=0) {
            auto twist=identity();rotate_axis(twist,p.opening_angle_twist,{0,1,0});
            direction=transform(twist,direction);
        }
        auto emitter=identity();rotate_x(emitter,p.initial_rot_x);rotate_z(emitter,p.initial_rot_z);
        direction=transform(emitter,direction);
    }
    auto speed_span=p.initial_speed_spread*p.initial_speed/100.0f;
    const auto speed_low=p.initial_speed-speed_span;speed_span=speed_span*2.0f;
    const auto step=speed_span==0?float(speed_low*dt):float((float(next_rand(random)*speed_span/32767.0)+speed_low)*dt);
    particle.velocity={direction[0]*step,direction[1]*step,direction[2]*step};
    particle.alpha=float(curves.alpha[0]*255.0);
    auto birth_x=p.size_birth_spread_x*p.size_birth_x/100.0f;
    const auto birth_x_low=p.size_birth_x-birth_x;birth_x=birth_x*2.0f;
    auto birth_y=p.size_birth_spread_y*p.size_birth_y/100.0f;
    const auto birth_y_low=p.size_birth_y-birth_y;birth_y=2.0f*birth_y;
    const auto death_x=p.size_death_x-p.size_death_spread_x*p.size_death_x/100.0f;
    const auto death_y=p.size_death_y-p.size_death_spread_y*p.size_death_y/100.0f;
    const auto shared=float(next_rand(random)/32767.0); // One sample drives both axes.
    particle.size_x=shared*birth_x+birth_x_low;
    particle.size_y=shared*birth_y+birth_y_low;
    // The death deltas run from the unrandomized birth minimum.
    particle.size_x_delta=(death_x-birth_x_low)/fields;
    particle.size_y_delta=(death_y-birth_y_low)/fields;
    particle.rotation=p.rot_start_spread==0?p.rot_start:
        float(p.rot_start+float(next_rand(random)*p.rot_start_spread/32767.0)-p.rot_start_spread*0.5);
    const auto change=p.rot_change_spread==0?p.rot_change:
        float(p.rot_change+float(next_rand(random)*p.rot_change_spread/32767.0)-p.rot_change_spread*0.5);
    const auto fields_per_second=float(1.0/dt);
    particle.rotation_delta=change/fields_per_second;
    return particle;
}
}

void simulate_field(EmitterState& state,const EmitterParameters& p,const CurveTables& curves,
    const FieldContext& field,RandomState& random,const ImageAlphaTest& spawn_image_alpha_test) {
    const double dt=field.dt;
    if(!(dt>0)) return; // 10001930 returns 0 when the retrace counter has not advanced.
    // Pool resize: shrinking releases the newest active particles first.
    if(std::int32_t(state.particles.size())>p.number_of_particles)
        state.particles.erase(state.particles.begin(),state.particles.begin()+
            (std::int32_t(state.particles.size())-std::max(p.number_of_particles,0)));
    if(p.freeze_motion) return;
    const auto mode=render_mode(p);
    // Births happen before the update loop; each new node is pushed at the
    // list head, so later spawns precede earlier ones.
    state.birth_accumulator=float(dt+state.birth_accumulator);
    const auto period=float(1.0/p.birth_rate);
    if(period<state.birth_accumulator) {
        const auto count=std::int32_t(double(state.birth_accumulator)/double(period));
        std::vector<Particle> born;
        for(std::int32_t i=0;i<count;++i) {
            if(std::int32_t(state.particles.size()+born.size())>=p.number_of_particles) break;
            bool spawned=false;
            auto particle=spawn_particle(p,curves,dt,random,spawn_image_alpha_test,spawned);
            if(spawned) born.push_back(particle);
        }
        state.birth_accumulator=float(state.birth_accumulator-double(count)*period);
        if(!born.empty()) {
            std::reverse(born.begin(),born.end());
            born.insert(born.end(),state.particles.begin(),state.particles.end());
            state.particles=std::move(born);
        }
    }
    const auto turbulence_x=float(dt*p.turbulence_x*10.0*field.absolute_scaling[0]);
    const auto turbulence_y=float(dt*p.turbulence_y*10.0*field.absolute_scaling[1]);
    const auto turbulence_z=float(dt*p.turbulence_z*10.0*field.absolute_scaling[2]);
    const auto half_x=turbulence_x*0.5f,half_y=turbulence_y*0.5f,half_z=float(0.5*turbulence_z);
    const auto gravity=float(-p.gravity*dt);
    const auto damping=float(1.0-p.air_resistance/1000.0);
    std::erase_if(state.particles,[&](Particle& particle) {
        particle.age=float(dt+particle.age);
        if(!(particle.life_time>=particle.age)) return true;
        // Table lookups truncate a negative product: floor(fraction*size).
        // At age==life both read the entry past the table, which the bakes'
        // memsets (0xC03 and 0x804 bytes) leave zero.
        const auto color_index=-std::int32_t(particle.age*-1024.0/particle.life_time);
        const auto alpha_index=-std::int32_t(particle.age*-512.0/particle.life_time);
        particle.rgb=color_index<1024?curves.color[std::size_t(color_index)]:std::array<std::uint8_t,3>{};
        particle.alpha=alpha_index<512?float(curves.alpha[std::size_t(alpha_index)]*255.0):0.0f;
        for(int axis=0;axis<3;++axis) particle.position[axis]+=particle.velocity[axis];
        if(p.turbulence_x!=0) particle.position[0]+=float(next_rand(random)*turbulence_x/32767.0)-half_x;
        if(p.turbulence_y!=0) particle.position[1]+=float(next_rand(random)*turbulence_y/32767.0)-half_y;
        if(p.turbulence_z!=0) particle.position[2]+=float(next_rand(random)*turbulence_z/32767.0)-half_z;
        if(p.gravity!=0) particle.velocity[1]+=gravity;
        if(damping!=1.0f) for(auto& v:particle.velocity) v*=damping;
        particle.rotation+=particle.rotation_delta;
        if(p.rot_follow_path) {
            auto direction=particle.velocity;
            if(mode==1) {
                const auto& b=field.follow_path_basis;
                direction={b[0]*direction[0]+b[3]*direction[1]+b[6]*direction[2],
                           b[1]*direction[0]+b[4]*direction[1]+b[7]*direction[2],
                           b[2]*direction[0]+b[5]*direction[1]+b[8]*direction[2]};
            }
            direction[2]=0;normalize(direction);
            particle.path_angle=float(-facing(direction[0],direction[1])*180.0/3.141592653589793);
        } else particle.path_angle=0;
        particle.size_x+=particle.size_x_delta;
        particle.size_y+=particle.size_y_delta;
        return false;
    });
}

std::array<float,16> billboard_matrix(float pan,float tilt,const std::array<float,16>& view) {
    auto camera=identity();rotate_y(camera,pan);rotate_x(camera,tilt);
    const auto dx=camera[12]-camera[8],dy=camera[13]-camera[9],dz=camera[14]-camera[10];
    const Vec3 axis{-dy,dx,0};
    const auto length=float(std::sqrt(axis[2]*axis[2]+axis[1]*axis[1]+axis[0]*axis[0]));
    const auto yaw=-(float(std::atan2(length,-dz))*57.29577951308232);
    auto facing_matrix=identity();rotate_axis(facing_matrix,float(yaw),axis);
    const auto up_x=facing_matrix[5]*view[4]+facing_matrix[4]*view[0]+facing_matrix[6]*view[8]+facing_matrix[7]*view[12];
    const auto up_y=facing_matrix[6]*view[9]+facing_matrix[4]*view[1]+facing_matrix[5]*view[5]+facing_matrix[7]*view[13];
    const auto squared=up_y*up_y+up_x*up_x;
    // The original divides by zero here (camera up projects to a point) and
    // builds a NaN basis; use no roll instead.
    const auto inverse=squared>0?1.0f/squared:0.0f;
    const auto roll_radians=squared>0?float(std::atan2(std::fabs(up_x*inverse),up_y*inverse)):0.0f;
    const auto roll=up_x<=0?-(roll_radians*57.29577951308232):roll_radians*57.29577951308232;
    auto billboard=identity();rotate_axis(billboard,float(yaw),axis);rotate_z(billboard,float(roll));
    return billboard;
}

geometry::PolygonMesh particle_mesh(const EmitterState& state,const EmitterParameters& p,
    const std::array<float,16>& world,const std::array<float,16>& billboard,const std::array<float,3>& absolute_scaling) {
    const auto mode=render_mode(p);
    if(mode>1) throw std::runtime_error("RFxSmoke World reference not reconstructed");
    std::array<double,9> inverse{};
    if(mode==1) {
        // Inverse of the world matrix's 3x3 (column-major), for mapping the
        // world-space billboard offsets back into the container's space.
        const double a=world[0],b=world[4],c=world[8],d=world[1],e=world[5],f=world[9],g=world[2],h=world[6],i=world[10];
        const auto det=a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g);
        if(!std::isfinite(det) || std::abs(det)<1e-12) throw std::runtime_error("singular RFxSmoke container transform");
        const std::array<double,9> row{(e*i-f*h)/det,(c*h-b*i)/det,(b*f-c*e)/det,
                                       (f*g-d*i)/det,(a*i-c*g)/det,(c*d-a*f)/det,
                                       (d*h-e*g)/det,(b*g-a*h)/det,(a*e-b*d)/det};
        for(int r=0;r<3;++r) for(int col=0;col<3;++col) inverse[col*3+r]=row[r*3+col];
    }
    geometry::PolygonMesh mesh;
    geometry::PolygonPrimitive quads;quads.mode=7; // GL_QUADS
    static constexpr std::array<std::array<std::int16_t,2>,4> uv{{{0,0x7fff},{0,0},{0x7fff,0},{0x7fff,0x7fff}}};
    for(const auto& particle:state.particles) {
        const auto sx=particle.size_x,sy=particle.size_y;
        const std::array<Vec3,4> corners{{{-sx,sy,0},{-sx,-sy,0},{sx,-sy,0},{sx,sy,0}}};
        const bool rotated=!(0.0f==particle.rotation && 0.0f==particle.path_angle);
        const auto angle=particle.path_angle+particle.rotation;
        Mat4 offset=mode==1?billboard:identity();
        if(rotated) rotate_z(offset,angle);
        if(mode==1) scale(offset,absolute_scaling);
        const std::array<std::uint8_t,4> color{particle.rgb[0],particle.rgb[1],particle.rgb[2],
            std::uint8_t(std::clamp(std::int32_t(particle.alpha),0,255))};
        for(std::size_t k=0;k<4;++k) {
            const auto v=transform(offset,corners[k]);
            Vec3 local=v;
            if(mode==1) for(int r=0;r<3;++r)
                local[r]=float(inverse[r]*v[0]+inverse[3+r]*v[1]+inverse[6+r]*v[2]);
            quads.vertices.push_back({local[0]+particle.position[0],local[1]+particle.position[1],
                                      local[2]+particle.position[2]});
            quads.texcoords.push_back(uv[k]);
            quads.colors.push_back(color);
        }
    }
    if(!quads.vertices.empty()) mesh.primitives.push_back(std::move(quads));
    mesh.normal={0,0,32767};
    return mesh;
}
}
