#pragma once
#include "videlicet/scene.hpp"
#include <array>

namespace videlicet::render {
// 63C740: dynamic CAMERA viewer uses 1..16; zero selects the scene default.
unsigned subscene_camera_slot(const scene::SubsceneImage& image,unsigned default_slot);
// Column-major ordinary camera view; no tracking/external matrix branches.
std::array<float,16> camera_view(const scene::Camera& camera);
// Ordinary progressive perspective/orthographic bounds: left,right,bottom,top.
// Perspective uses near_clip; ortho uses vertical bounds and display aspect.
double camera_aspect(const scene::Scene& scene,double output_aspect);
std::array<double,4> camera_frustum(const scene::Camera& camera,double display_aspect,bool vertical_aspect=false);
}
