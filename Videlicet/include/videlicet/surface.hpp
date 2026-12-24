#pragma once
#include "videlicet/scene.hpp"
#include "videlicet/picture_geometry.hpp"
namespace videlicet::surface {
struct TileSheetState {
    float width=100,height=100;
    float map_x=0,map_y=0,map_scale_x=1,map_scale_y=1;
    unsigned tile=0;
};
// Temo.cc calculation only; does not execute plugin lifecycle.
TileSheetState tile_sheet(unsigned image_width,unsigned image_height,int horizontal,int vertical,int show_tile);
std::array<double,2> coordinates(const scene::Container::TextureState& state,
    double u,double v,double x,double y,double aspect,double z=0,
    const runtime::PictureGeometry& picture={},double draw_scale=1);
}
