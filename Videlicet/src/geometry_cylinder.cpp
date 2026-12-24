#include "videlicet/geometry.hpp"
#include <cmath>
#include <stdexcept>
#include <numbers>

namespace videlicet::geometry {
namespace {
std::array<std::int16_t,3> pack_normal(float x,float y,float z) {
    return {static_cast<std::int16_t>(x*32767.0f),static_cast<std::int16_t>(y*32767.0f),static_cast<std::int16_t>(z*32767.0f)};
}
}
// G:\viz\plugin\Src\Cylinder.cc PLUGIN_NEW_GEOM: a tessellated cylinder with
// optional outer/inner bevels, a concentric hole, a partial-angle sweep with
// flat side planes, and independent top/bottom cap visibility. All evNormal
// values in the original are already unit vectors (cos/sin pairs, or the
// 1/sqrt(2) diagonal constant on the bevel faces), so no separate
// normalization pass is needed. Registration order (PLUGIN_INIT) maps 1:1 to
// the struct fields: height/diameter/rotation/angle/corners/hole/center/
// bevel/inner_bevel/show_top/show_bottom/show_with_size_0 <->
// size/diameter/start/end/step/hole/center/bevel/inner_bevel/top/bottom/
// show_with_size_0 -- "step" literally holds the registered corner count
// before LOD division, not an increment.
std::vector<ShadedPolygonPrimitive> cylinder(const std::map<std::string,float>& parameters,unsigned lod) {
    const auto get=[&](const char* name,float fallback) {
        auto it=parameters.find(name);const float v=it==parameters.end()?fallback:it->second;
        if(!std::isfinite(v)) throw std::invalid_argument("nonfinite Cylinder parameter");
        return v;
    };
    const float size_param=get("height",100.0f);
    const float diameter_param=get("diameter",100.0f);
    const float start_param=get("rotation",0.0f);
    const float end_param=get("angle",360.0f);
    const int corners=int(get("corners",80.0f));
    const float hole_param=get("hole",0.0f);
    const int center_param=int(get("center",0.0f));
    const float bevel_param=get("bevel",0.0f);
    const bool inner_bevel_flag=get("inner_bevel",1.0f)!=0.0f;
    const bool show_top=get("show_top",1.0f)!=0.0f;
    const bool show_bottom=get("show_bottom",1.0f)!=0.0f;
    const bool show_with_size_0=get("show_with_size_0",1.0f)!=0.0f;

    std::vector<ShadedPolygonPrimitive> result;
    if(!show_with_size_0 && (size_param==0.0f || diameter_param==0.0f || end_param==0.0f)) return result;

    static constexpr std::array<float,6> div{1.0f,1.6f,2.0f,2.6f,4.0f,5.3f};
    int step;
    if(end_param==360.0f) step=corners;
    else if(end_param>0.0f) step=int(double(corners)/(360.0/double(end_param)));
    else step=0;
    step=int(double(step)/double(div[lod<6?lod:5])); // Cylinder.evp PLUGIN_NEW_GEOM 1000121B divides in double
    if(step<3) step=3;

    const int number_of_bevels=inner_bevel_flag?2:1;
    float bevel=bevel_param;
    float hole=hole_param;
    if(hole>diameter_param-bevel*2.0f*number_of_bevels) hole=diameter_param-bevel*2.0f*number_of_bevels;
    bool only_corners=false;
    if(hole<0.0f) {bevel=diameter_param/(2.0f*number_of_bevels);hole=0.0f;}

    float size=size_param,diameter=diameter_param,center=float(center_param);
    float offset=0.0f;
    if(size<0.0f) {
        size*=-1.0f;
        if(center==1.0f) center=2.0f; else if(center==2.0f) center=1.0f;
    }
    if(bevel>size/2.0f) {only_corners=true;bevel=size/2.0f;}
    if(hole==0.0f) {
        if(bevel>diameter/2.0f) {only_corners=true;bevel=diameter/2.0f;}
    } else {
        if(bevel>(diameter-hole)/(2.0f*number_of_bevels)) {only_corners=true;bevel=(diameter-hole)/(2.0f*number_of_bevels);}
    }
    if(only_corners && size!=diameter) only_corners=false;

    if(center==1.0f) offset=size/2.0f;
    if(center==2.0f) offset=-size/2.0f;

    const float beveli=inner_bevel_flag?bevel:0.0f;

    constexpr float pi=std::numbers::pi_v<float>;
    const float endangle=(2.0f*pi)/(360.0f/end_param);
    const float startangle=(2.0f*pi)/(360.0f/start_param);

    struct Angle{float c,s;};
    std::vector<std::array<float,3>> vertices;
    vertices.reserve(2+(step+1)*8);
    std::vector<Angle> angles(step+1);

    vertices.push_back({0.0f,size/2.0f+offset,0.0f});
    vertices.push_back({0.0f,-size/2.0f+offset,0.0f});
    for(int i=0;i<=step;++i) {
        const float theta=endangle*float(i)/float(step)+(pi/2.0f)+startangle;
        angles[i].c=std::cos(theta);angles[i].s=std::sin(theta);
        vertices.push_back({angles[i].c*diameter/2.0f,size/2.0f-bevel+offset,angles[i].s*diameter/2.0f});
        const auto top=vertices.back();
        vertices.push_back({top[0],-size/2.0f+bevel+offset,top[2]});
    }

    int offsetbevel=0,offsetbeveli=0,offseti=0;
    if(bevel>0.0f) {
        for(int i=0;i<=step;++i) {
            vertices.push_back({angles[i].c*(diameter-bevel*2.0f)/2.0f,size/2.0f+offset,angles[i].s*(diameter-bevel*2.0f)/2.0f});
            const auto top=vertices.back();
            vertices.push_back({top[0],-size/2.0f+offset,top[2]});
        }
        offsetbevel=(step+1)*2+2;
    }
    if(hole_param>0.0f || bevel>0.0f) {
        for(int i=0;i<=step;++i) {
            vertices.push_back({angles[i].c*hole/2.0f,size/2.0f-beveli+offset,angles[i].s*hole/2.0f});
            const auto top=vertices.back();
            vertices.push_back({top[0],-size/2.0f+beveli+offset,top[2]});
        }
        offseti=bevel>0.0f?offsetbevel+((step+1)<<1):(step+2)<<1;
        if(bevel>0.0f) {
            for(int i=0;i<=step;++i) {
                vertices.push_back({angles[i].c*(hole+beveli*2.0f)/2.0f,size/2.0f+offset,angles[i].s*(hole+beveli*2.0f)/2.0f});
                const auto top=vertices.back();
                vertices.push_back({top[0],-size/2.0f+offset,top[2]});
            }
            offsetbeveli=offseti+(step+1)*2;
        }
    }

    const auto begin_mesh=[&](unsigned mode)->ShadedPolygonPrimitive& {
        result.push_back({});
        result.back().primitive.mode=mode;
        return result.back();
    };
    const auto vertex=[&](ShadedPolygonPrimitive& mesh,std::size_t index,float nx,float ny,float nz) {
        mesh.primitive.vertices.push_back(vertices.at(index));
        mesh.normals.push_back(pack_normal(nx,ny,nz));
    };

    // outside wall
    {
        auto& mesh=begin_mesh(5);
        for(int i=step<<1;i>=0;i-=2) {
            const auto& a=angles[i>>1];
            vertex(mesh,std::size_t(i+2),a.c,0.0f,a.s);
            vertex(mesh,std::size_t(i+3),a.c,0.0f,a.s);
        }
    }
    // inside wall (hole bore)
    if(hole>0.0f) {
        auto& mesh=begin_mesh(5);
        const int step2=step<<1;
        for(int i=0;i<=step2;i+=2) {
            const auto& a=angles[i>>1];
            vertex(mesh,std::size_t(i+offseti),-a.c,0.0f,-a.s);
            vertex(mesh,std::size_t(i+1+offseti),-a.c,0.0f,-a.s);
        }
    }
    // top circle
    if(show_top) {
        if(hole==0.0f) {
            if(bevel>0.0f) {
                auto& mesh=begin_mesh(5);
                for(int i=step<<1;i>=0;i-=2) {
                    vertex(mesh,std::size_t(i+offsetbeveli),0,1,0);
                    vertex(mesh,std::size_t(i+offsetbevel),0,1,0);
                }
            } else {
                auto& mesh=begin_mesh(6);
                vertex(mesh,0,0,1,0);
                for(int i=step<<1;i>=0;i-=2) vertex(mesh,std::size_t(i+2),0,1,0);
            }
        } else if(!only_corners) {
            auto& mesh=begin_mesh(5);
            if(bevel>0.0f) {
                for(int i=step<<1;i>=0;i-=2) {
                    vertex(mesh,std::size_t(i+offsetbeveli),0,1,0);
                    vertex(mesh,std::size_t(i+offsetbevel),0,1,0);
                }
            } else {
                for(int i=step<<1;i>=0;i-=2) {
                    vertex(mesh,std::size_t(i+offseti),0,1,0);
                    vertex(mesh,std::size_t(i+2),0,1,0);
                }
            }
        }
    }
    // bottom circle
    if(show_bottom) {
        if(hole==0.0f) {
            if(bevel>0.0f) {
                auto& mesh=begin_mesh(5);
                const int step2=(step<<1)+1;
                for(int i=1;i<=step2;i+=2) {
                    vertex(mesh,std::size_t(i+offsetbeveli),0,-1,0);
                    vertex(mesh,std::size_t(i+offsetbevel),0,-1,0);
                }
            } else {
                auto& mesh=begin_mesh(6);
                vertex(mesh,1,0,-1,0);
                const int step2=(step<<1)+3;
                for(int i=3;i<=step2;i+=2) vertex(mesh,std::size_t(i),0,-1,0);
            }
        } else if(!only_corners) {
            auto& mesh=begin_mesh(5);
            const int step2=(step<<1)+1;
            if(bevel>0.0f) {
                for(int i=1;i<=step2;i+=2) {
                    vertex(mesh,std::size_t(i+offsetbeveli),0,-1,0);
                    vertex(mesh,std::size_t(i+offsetbevel),0,-1,0);
                }
            } else {
                for(int i=1;i<=step2;i+=2) {
                    vertex(mesh,std::size_t(i+offseti),0,-1,0);
                    vertex(mesh,std::size_t(i+2),0,-1,0);
                }
            }
        }
    }
    // bevel faces
    if(bevel>0.0f) {
        constexpr float diag=0.70710678f;
        if(show_top) {
            {
                auto& mesh=begin_mesh(5);
                for(int i=step<<1;i>=0;i-=2) {
                    const auto& a=angles[i>>1];
                    vertex(mesh,std::size_t(i+offsetbevel),a.c*diag,diag,a.s*diag);
                    vertex(mesh,std::size_t(i+2),a.c*diag,diag,a.s*diag);
                }
            }
            {
                auto& mesh=begin_mesh(5);
                const int step2=step<<1;
                for(int i=0;i<=step2;i+=2) {
                    const auto& a=angles[i>>1];
                    vertex(mesh,std::size_t(i+offsetbeveli),-a.c*diag,diag,-a.s*diag);
                    vertex(mesh,std::size_t(i+offseti),-a.c*diag,diag,-a.s*diag);
                }
            }
        }
        if(show_bottom) {
            {
                auto& mesh=begin_mesh(5);
                for(int i=step<<1;i>=0;i-=2) {
                    const auto& a=angles[i>>1];
                    vertex(mesh,std::size_t(i+3),a.c*diag,-diag,a.s*diag);
                    vertex(mesh,std::size_t(i+1+offsetbevel),a.c*diag,-diag,a.s*diag);
                }
            }
            {
                auto& mesh=begin_mesh(5);
                const int step2=step<<1;
                for(int i=0;i<=step2;i+=2) {
                    const auto& a=angles[i>>1];
                    vertex(mesh,std::size_t(i+1+offseti),-a.c*diag,-diag,-a.s*diag);
                    vertex(mesh,std::size_t(i+1+offsetbeveli),-a.c*diag,-diag,-a.s*diag);
                }
            }
        }
    }
    // partial-sweep side planes (drawn regardless of show_top/show_bottom,
    // matching the original -- they are the flat radial end-caps, not the
    // circular top/bottom caps)
    if(end_param<360.0f) {
        {
            auto& mesh=begin_mesh(5);
            const float theta=endangle+pi+startangle;
            const float nx=std::cos(theta),nz=std::sin(theta);
            vertex(mesh,std::size_t(2*step+3),nx,0,nz);
            vertex(mesh,std::size_t(2*step+2),nx,0,nz);
            if(bevel>0.0f) {
                vertex(mesh,std::size_t(2*step+1+offsetbevel),nx,0,nz);
                vertex(mesh,std::size_t(2*step+offsetbevel),nx,0,nz);
                vertex(mesh,std::size_t(2*step+1+offsetbeveli),nx,0,nz);
                vertex(mesh,std::size_t(2*step+offsetbeveli),nx,0,nz);
                vertex(mesh,std::size_t(2*step+1+offseti),nx,0,nz);
                vertex(mesh,std::size_t(2*step+offseti),nx,0,nz);
            } else if(hole==0.0f) {
                vertex(mesh,1,nx,0,nz);
                vertex(mesh,0,nx,0,nz);
            } else {
                vertex(mesh,std::size_t(2*step+1+offseti),nx,0,nz);
                vertex(mesh,std::size_t(2*step+offseti),nx,0,nz);
            }
        }
        {
            auto& mesh=begin_mesh(5);
            const float theta=startangle;
            const float nx=std::cos(theta),nz=std::sin(theta);
            if(bevel==0.0f && hole==0.0f) {
                vertex(mesh,1,nx,0,nz);
                vertex(mesh,0,nx,0,nz);
            }
            if(bevel==0.0f && hole>0.0f) {
                vertex(mesh,std::size_t(1+offseti),nx,0,nz);
                vertex(mesh,std::size_t(offseti),nx,0,nz);
            }
            if(bevel>0.0f) {
                vertex(mesh,std::size_t(1+offseti),nx,0,nz);
                vertex(mesh,std::size_t(offseti),nx,0,nz);
                vertex(mesh,std::size_t(1+offsetbeveli),nx,0,nz);
                vertex(mesh,std::size_t(offsetbeveli),nx,0,nz);
                vertex(mesh,std::size_t(1+offsetbevel),nx,0,nz);
                vertex(mesh,std::size_t(offsetbevel),nx,0,nz);
            }
            vertex(mesh,3,nx,0,nz);
            vertex(mesh,2,nx,0,nz);
        }
    }
    return result;
}
}
