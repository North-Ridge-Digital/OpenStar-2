#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include "videlicet/geometry.hpp"
namespace videlicet::runtime::rfx_smoke {
// RealFxSmoke.evp: a CPU billboard particle emitter. See
// docs/RFXSMOKE_EVIDENCE.md for the reverse-engineering evidence this is
// built from (simulate_step 10006450, spawn 10003940, immediate-mode draw
// 100031A0). The particle layout is idiomatic, not the original 92-byte node.

enum class SpawnType {cube=0,sphere=1,container=2,image=3};
enum class ReferenceFrame {local=0,world=1};
enum class Billboard {none=0,particle=1};
enum class SpawnRefPlane {xy=0,xz=1};

// Confirmed parameter surface and defaults, from PLUGIN_INIT_0.
struct EmitterParameters {
    std::int32_t number_of_particles=100;
    std::int32_t preroll_fields=0;
    float birth_rate=30;
    float size_birth_x=5,size_death_x=15,size_birth_y=5,size_death_y=15;
    bool size_lock=true;
    float size_birth_spread_x=0,size_birth_spread_y=0,size_death_spread_x=0,size_death_spread_y=0;
    float rot_start=0,rot_start_spread=0,rot_change=0,rot_change_spread=0;
    bool rot_follow_path=false;
    std::string alpha_curve="0.0 1.0 1.0 0.0";
    std::string color="0.0 1.0 1.0 1.0 1.0 1.0 1.0 1.0";
    float life_time=3,life_time_spread=0,life_time_scale=100;
    SpawnType spawn_type=SpawnType::cube;
    float spawn_range_x=0,spawn_range_y=0,spawn_range_z=0;
    float spawn_offset=100;
    std::string spawn_cont_name;
    SpawnRefPlane spawn_cont_ref_plane=SpawnRefPlane::xy;
    ReferenceFrame spawn_cont_coord=ReferenceFrame::world;
    std::string spawn_image;
    bool spawn_image_bool=true;
    float opening_angle_x=45,opening_angle_z=45,opening_angle_twist=0;
    bool opening_angle_lock=true;
    float initial_speed=50,initial_speed_spread=0;
    float initial_rot_x=0,initial_rot_z=0;
    bool initial_align_to_spawn_center=false;
    float gravity=0;
    float turbulence_x=0,turbulence_y=0,turbulence_z=0;
    float wind_force=0,wind_rot_x=0,wind_rot_z=0;
    float air_resistance=0;
    std::string wind_image;
    float wind_image_range_x=0,wind_image_range_y=0;
    bool use_wind_image=false;
    ReferenceFrame reference=ReferenceFrame::local;
    Billboard billboard=Billboard::particle;
    bool sort=false;
    bool disable_depth=true;
    bool use_array=false;
    bool freeze_motion=false;
};
// RFxSmoke is a geometry plugin: its values are the container's geometry
// parameters (ints/bools stored as floats) plus its string parameters.
using StringLookup=std::function<std::optional<std::string>(const std::string&)>;
EmitterParameters emitter_parameters(const std::map<std::string,float>& values,const StringLookup& strings={});

// 10002C40: "color" is groups of four floats (time r g b); piecewise-linear
// between consecutive keyframes, baked into a 1024-entry RGB byte table.
// Entries outside the keyframes' span stay zero (black).
struct ColorKeyframe {float time=0,r=0,g=0,b=0;};
std::vector<ColorKeyframe> parse_color_curve(std::string_view text);
std::array<std::array<std::uint8_t,3>,1024> bake_color_curve(const std::vector<ColorKeyframe>& keyframes);

// 10002EA0: "alpha_curve" is pairs of (time value) through an Akima spline
// (10001360/10001730), sampled at i/511 and clamped to [0,1]. Quirks kept:
// a zero Akima denominator gives a zero tangent, and a two-keyframe curve is
// not linear (end tangents 1.5m and 0.5m; the default fade is 0.375 midway).
// Throws for fewer than two keyframes or non-increasing times, where the
// original evaluates null or uninitialized arrays.
struct AlphaKeyframe {float time=0,value=0;};
std::vector<AlphaKeyframe> parse_alpha_curve(std::string_view text);
std::array<float,512> bake_alpha_curve(const std::vector<AlphaKeyframe>& keyframes);

struct CurveTables {
    std::array<std::array<std::uint8_t,3>,1024> color{};
    std::array<float,512> alpha{};
};
CurveTables bake_curves(const EmitterParameters& parameters);

struct Particle {
    std::array<float,3> position{};
    std::array<float,3> velocity{}; // Displacement per field (initial speed * dt).
    float size_x=0,size_x_delta=0,size_y=0,size_y_delta=0; // Half extents; deltas per field.
    float rotation=0,rotation_delta=0; // Degrees; delta per field.
    float path_angle=0; // rot_follow_path facing, degrees.
    float age=0,life_time=1; // Seconds.
    std::array<std::uint8_t,3> rgb{255,255,255};
    float alpha=0; // 0..255, from the alpha table.
};

// MSVC CRT rand() state (videlicet::render::detail::textfx_random_next). The
// engine shares one thread-global stream across every plugin; callers model
// it with explicit state, interleaved across emitters in field order.
using RandomState=std::uint32_t;

// 10003940 case 0: [-range/2, range/2] per axis; rand is consumed only for
// nonzero axes.
std::array<float,3> sample_spawn_cube(const EmitterParameters& parameters,RandomState& random);
// case 1: a random direction (rand only for nonzero axes), normalized and
// scaled by (1 - rand*spawn_offset%)*0.5 and then by spawn_range. A
// zero-length direction spawns at the center.
std::array<float,3> sample_spawn_sphere(const EmitterParameters& parameters,RandomState& random);
// case 3: rejection-samples x in [-range_x/2, 1.5*range_x) (the original's
// doubled span from its +-range/2 box), likewise y, against alpha_test > 0.
// The original loop is unbounded; this gives up after max_attempts.
using ImageAlphaTest=std::function<float(float x,float y)>;
std::optional<std::array<float,3>> sample_spawn_image(const EmitterParameters& parameters,RandomState& random,
    const ImageAlphaTest& alpha_test,unsigned max_attempts=1000);
// 10002130: the unit emission direction before initial_rot/twist.
std::array<float,3> sample_cone_direction(float opening_angle_x_degrees,float opening_angle_z_degrees,RandomState& random);

// Engine field period, from api get_refreshrate (1/Vertical_Phase). The SD
// reference output is 720x480 29.97 interlaced, i.e. 59.94 fields/second.
inline constexpr double ntsc_field_rate=60000.0/1001.0;

// 10006450: this+368, dispatching the immediate-mode draw.
int render_mode(const EmitterParameters& parameters);

struct EmitterState {
    std::vector<Particle> particles; // Draw/list order: newest first.
    float birth_accumulator=0;
};
struct FieldContext {
    double dt=1.0/ntsc_field_rate; // Seconds per field (a double in the original).
    std::array<float,3> absolute_scaling{1,1,1}; // api container_get_absolute_scaling
    // Column-major 3x3 applied to the follow-path direction in render mode 1
    // (this+456: absolute rotation, then absolute scaling).
    std::array<float,9> follow_path_basis{1,0,0,0,1,0,0,0,1};
};
// Throws for recognized-but-unreconstructed features (Container spawn, World
// reference, wind, use_array's array builders, depth sort), so a caller never
// draws a silently wrong emitter.
void require_supported(const EmitterParameters& parameters);
// One simulate_step: births (before the update, so a new particle is updated
// in its first field), then per particle: age, death, color/alpha lookup,
// position += velocity, turbulence random walk, gravity, air resistance,
// rotation, follow-path facing, size.
void simulate_field(EmitterState& state,const EmitterParameters& parameters,const CurveTables& curves,
    const FieldContext& field,RandomState& random,const ImageAlphaTest& spawn_image_alpha_test={});

// PLUGIN_RENDER_OPENGL 10005C50 billboard basis (this+384) from the render
// camera's pan/tilt and view matrix. Identity for an unrotated camera.
std::array<float,16> billboard_matrix(float pan_degrees,float tilt_degrees,const std::array<float,16>& view);

// 100031A0 immediate-mode draw as one GL_QUADS primitive in the container's
// local space. Mode 1 draws world-space billboards under an identity
// modelview; those corners are mapped back through the inverse of the world
// matrix's 3x3 so the caller can keep the container's modelview. Vertex alpha
// is the particle alpha byte; the caller multiplies by inherited alpha.
geometry::PolygonMesh particle_mesh(const EmitterState& state,const EmitterParameters& parameters,
    const std::array<float,16>& world,const std::array<float,16>& billboard,const std::array<float,3>& absolute_scaling);
}
