#include "videlicet/rfx_smoke.hpp"
#include "../src/text_effect_random.hpp"
#include <cmath>
#include <cstdint>
#include <iostream>
#include <stdexcept>
using namespace videlicet;
using namespace videlicet::runtime::rfx_smoke;
void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
bool near(float a,float b,float tolerance=1e-4f) {return std::abs(a-b)<=tolerance;}
template<class F> void rejects(F f) {bool caught=false;try {f();}catch(const std::exception&){caught=true;}check(caught,"expected exception");}
RandomState advanced(RandomState state,int calls) {
    for(int i=0;i<calls;++i) (void)videlicet::render::detail::textfx_random_next(state);
    return state;
}
EmitterParameters still_emitter() {
    EmitterParameters p;
    p.opening_angle_x=p.opening_angle_z=0;p.initial_speed=0;p.life_time=1;p.birth_rate=30;
    p.size_birth_x=p.size_birth_y=10;p.size_death_x=p.size_death_y=20;
    return p;
}
int main() {try {
    {
        const auto p=emitter_parameters({{"number_of_particles",200},{"birth_rate",50},{"spawn_type",1},
                                         {"billboard",0},{"use_array",0}},
            [](const std::string& name)->std::optional<std::string> {
                if(name=="alpha_curve") return std::string("0 0.5 1 0.5");
                return std::nullopt;});
        check(p.number_of_particles==200 && p.birth_rate==50 && p.spawn_type==SpawnType::sphere &&
              p.billboard==Billboard::none,"geometry-parameter RFxSmoke values");
        check(p.alpha_curve=="0 0.5 1 0.5" && p.color=="0.0 1.0 1.0 1.0 1.0 1.0 1.0 1.0","string parameters and defaults");
        check(p.life_time==3 && p.disable_depth && p.initial_speed==50,"registered defaults");
        rejects([]{(void)emitter_parameters({{"spawn_type",4}});});
        rejects([]{(void)emitter_parameters({{"number_of_particles",25001}});});
        rejects([]{(void)emitter_parameters({{"gravity",std::nanf("")}});});
    }
    {
        check(render_mode({})==1,"default Local reference + Particle billboard is mode 1");
        EmitterParameters p;p.billboard=Billboard::none;check(render_mode(p)==0,"Local, no billboard");
        p.reference=ReferenceFrame::world;check(render_mode(p)==2,"World, no billboard");
        p.billboard=Billboard::particle;check(render_mode(p)==3,"World billboard");
    }
    {
        const auto table=bake_color_curve(parse_color_curve("0.0 1.0 0.0 0.0 1.0 0.0 1.0 0.0"));
        check(table[0]==std::array<std::uint8_t,3>{255,0,0} && table[1023][1]>245,"color curve bake");
        // 10002C40 writes (int)((k*slope+start)*255): index 512 of a 0->1 ramp.
        check(table[512][1]==std::uint8_t(std::int32_t((512.0*(1.0/1024.0))*255.0)),"color bake arithmetic");
        check(bake_color_curve(parse_color_curve("0.5 1 1 1 1.0 1 1 1"))[100]==std::array<std::uint8_t,3>{0,0,0},
              "uncovered color entries stay black");
        // Akima with the two-keyframe quirk: y = 1 - 1.5x + 0.5x^2 for the default fade.
        const auto alpha=bake_alpha_curve(parse_alpha_curve("0.0 1.0 1.0 0.0"));
        const auto fade=[](double x){return float(1.0-1.5*x+0.5*x*x);};
        check(near(alpha[0],1) && near(alpha[511],0) && near(alpha[256],fade(256.0/511.0),1e-5f),"default alpha curve");
        // Three or more keyframes interpolate the keyframe values exactly.
        const auto hump=bake_alpha_curve(parse_alpha_curve("0.0 0.0 0.5 1.0 1.0 0.0"));
        check(near(hump[0],0) && hump[255]>0.99f && near(hump[511],0),"Akima passes through keyframes");
        rejects([]{(void)bake_alpha_curve(parse_alpha_curve("0.0 1.0"));});
        rejects([]{(void)bake_alpha_curve(parse_alpha_curve("0.5 1.0 0.5 0.0"));});
    }
    {
        // 10003940 case 0 consumes rand() only for nonzero ranges.
        EmitterParameters p;p.spawn_range_y=10;
        RandomState random=7;
        const auto point=sample_spawn_cube(p,random);
        check(random==advanced(7,1) && point[0]==0 && point[2]==0 && point[1]>=-5 && point[1]<=5,"cube spawn rand use");
    }
    {
        // Case 1: radius = (1 - rand*offset%)*0.5; offset 0 lands on the
        // half-range shell.
        EmitterParameters p;p.spawn_range_x=p.spawn_range_y=p.spawn_range_z=40;p.spawn_offset=0;
        RandomState random=3;
        for(int i=0;i<20;++i) {
            const auto point=sample_spawn_sphere(p,random);
            check(near(std::sqrt(point[0]*point[0]+point[1]*point[1]+point[2]*point[2]),20,1e-3f),"sphere shell radius");
        }
        p.spawn_offset=100;
        for(int i=0;i<20;++i) {
            const auto point=sample_spawn_sphere(p,random);
            check(std::sqrt(point[0]*point[0]+point[1]*point[1]+point[2]*point[2])<=20.001f,"sphere interior radius");
        }
        EmitterParameters flat;flat.spawn_range_x=10;
        RandomState before=11,after=11;(void)sample_spawn_sphere(flat,after);
        check(after==advanced(before,2),"sphere rand only for nonzero axes plus radius");
    }
    {
        // 10002130: zero opening angles emit straight up with no rand().
        RandomState random=5;
        const auto up=sample_cone_direction(0,0,random);
        check(random==5 && near(up[0],0,1e-6f) && near(up[1],1) && near(up[2],0),"zero cone is +Y");
        for(int i=0;i<50;++i) {
            const auto d=sample_cone_direction(90,180,random);
            check(near(d[0]*d[0]+d[1]*d[1]+d[2]*d[2],1,1e-4f),"cone direction is unit length");
            check(std::abs(std::atan2(d[2],d[1]))<=0.7854f+1e-4f,"opening_angle_x spans +-angle/2");
        }
    }
    {
        // Births: 1/birth_rate period vs a per-field accumulator.
        auto p=still_emitter();
        const FieldContext field;
        const auto curves=bake_curves(p);
        EmitterState state;RandomState random=1;
        simulate_field(state,p,curves,field,random);
        check(state.particles.empty(),"no birth before one period");
        simulate_field(state,p,curves,field,random);
        check(state.particles.size()==1,"first birth once the accumulator exceeds 1/birth_rate");
        const auto& particle=state.particles[0];
        check(near(particle.age,float(field.dt)),"a newborn particle is updated in its birth field");
        const auto fields=float(1.0/field.dt+1.0);
        check(near(particle.size_x_delta,10.0f/fields) && near(particle.size_x,10+particle.size_x_delta),
              "size delta spans the life in fields, applied from the first field");
        // Alpha index floor(age/life*512) = 8 on the default fade.
        const auto q=8.0/511.0;
        check(near(particle.alpha,float(float(1.0-1.5*q+0.5*q*q)*255.0),0.01f) &&
              particle.rgb==std::array<std::uint8_t,3>{255,255,255},"alpha/color tables sampled by life fraction");
        for(int i=0;i<200;++i) simulate_field(state,p,curves,field,random);
        check(state.particles.size()>=29 && state.particles.size()<=31,"steady state: birth_rate * life_time");
        for(const auto& live:state.particles) check(live.age<=live.life_time,"no particle outlives life_time");
        check(state.particles.front().age<state.particles.back().age,"list order is newest first");
    }
    {
        // Velocity is a per-field displacement; gravity and air resistance act per field.
        auto p=still_emitter();p.initial_speed=60;p.gravity=100;p.air_resistance=200;p.birth_rate=60;
        const FieldContext field;
        EmitterState state;RandomState random=1;const auto curves=bake_curves(p);
        simulate_field(state,p,curves,field,random);
        check(state.particles.size()==1,"one birth per field at the field rate");
        const auto& particle=state.particles[0];
        const auto start=float(60*field.dt);
        check(near(particle.position[1],start),"position advanced by the initial velocity in the birth field");
        const auto expected=(start+float(-100*field.dt))*(1.0f-200.0f/1000.0f);
        check(near(particle.velocity[1],expected),"gravity then air resistance per field");
    }
    {
        // Newest particles are pushed at the list head.
        auto p=still_emitter();p.birth_rate=600;p.number_of_particles=3;p.spawn_range_x=100;
        const FieldContext field;EmitterState state;RandomState random=1;const auto curves=bake_curves(p);
        simulate_field(state,p,curves,field,random);
        check(state.particles.size()==3,"pool caps births");
        simulate_field(state,p,curves,field,random);
        check(state.particles.size()==3,"pool stays capped");
        p.number_of_particles=1;simulate_field(state,p,curves,field,random);
        check(state.particles.size()==1,"shrinking the pool releases newest first");
    }
    {
        auto p=still_emitter();p.rot_change=90;
        const FieldContext field;EmitterState state;RandomState random=1;const auto curves=bake_curves(p);
        simulate_field(state,p,curves,field,random);simulate_field(state,p,curves,field,random);
        check(near(state.particles[0].rotation_delta,float(90*field.dt)) &&
              near(state.particles[0].rotation,state.particles[0].rotation_delta),"rot_change is degrees per second");
        p.freeze_motion=true;
        const auto age=state.particles[0].age;simulate_field(state,p,curves,field,random);
        check(state.particles[0].age==age,"freeze_motion stops aging and births");
    }
    {
        EmitterParameters p;
        p.spawn_type=SpawnType::container;rejects([&]{require_supported(p);});
        p=EmitterParameters{};p.reference=ReferenceFrame::world;rejects([&]{require_supported(p);});
        p=EmitterParameters{};p.wind_force=1;rejects([&]{require_supported(p);});
        p=EmitterParameters{};p.use_array=true;rejects([&]{require_supported(p);});
        p=EmitterParameters{};p.sort=true;rejects([&]{require_supported(p);});
        require_supported(EmitterParameters{});
    }
    {
        // Unrotated camera: the billboard basis is identity.
        const std::array<float,16> view{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,-500,1};
        const auto b=billboard_matrix(0,0,view);
        const std::array<float,16> id{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
        for(int i=0;i<16;++i) check(near(b[i],id[i]),"unrotated billboard basis");
    }
    {
        // 100031A0 corner order/UVs; mode 0 rotates about local Z.
        EmitterParameters p;p.billboard=Billboard::none;
        EmitterState state;Particle particle;particle.size_x=2;particle.size_y=3;particle.position={10,0,0};
        particle.alpha=127.9f;state.particles={particle};
        const std::array<float,16> id{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
        auto mesh=particle_mesh(state,p,id,id,{1,1,1});
        check(mesh.primitives.size()==1 && mesh.primitives[0].mode==7 && mesh.primitives[0].vertices.size()==4,"one GL_QUADS primitive");
        const auto& q=mesh.primitives[0];
        check(q.vertices[0]==std::array<float,3>{8,3,0} && q.vertices[2]==std::array<float,3>{12,-3,0},"corner order");
        check(q.texcoords[0]==std::array<std::int16_t,2>{0,0x7fff} && q.texcoords[2]==std::array<std::int16_t,2>{0x7fff,0},"quad UVs");
        check(q.colors[0][3]==127,"alpha byte truncates");
        state.particles[0].rotation=90;
        mesh=particle_mesh(state,p,id,id,{1,1,1});
        check(near(mesh.primitives[0].vertices[0][0],7) && near(mesh.primitives[0].vertices[0][1],-2),"mode 0 Z rotation");
        // Mode 1: world-space billboard offsets, scaled by absolute scaling,
        // mapped back through the world 3x3.
        p.billboard=Billboard::particle;state.particles[0].rotation=0;
        const std::array<float,16> doubled{2,0,0,0, 0,2,0,0, 0,0,2,0, 5,0,0,1};
        mesh=particle_mesh(state,p,doubled,id,{2,2,2});
        check(mesh.primitives[0].vertices[0]==std::array<float,3>{8,3,0},"billboard scale cancels world scale");
        mesh=particle_mesh(state,p,doubled,id,{1,1,1});
        check(near(mesh.primitives[0].vertices[0][0],9) && near(mesh.primitives[0].vertices[0][1],1.5f),
              "billboard size ignores container scale without absolute scaling");
    }
    std::cout<<"RFxSmoke tests passed\n";
    return 0;
} catch(const std::exception& error) {
    std::cerr<<"RFxSmoke test failure: "<<error.what()<<"\n";return 1;
}}
