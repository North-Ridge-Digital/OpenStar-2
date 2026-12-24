#pragma once
#include "icon.hpp"
namespace videlicet::runtime {class StillPicture;}
namespace videlicet::render {
// Ordinary PICTURE::create_icon. Provider images remain unsupported.
// GLU branch uses a temporary diagnostic GL context.
runtime::Icon picture_icon(const runtime::StillPicture& picture,unsigned width=64,unsigned height=64);
runtime::Icon add_globe_icon(const runtime::Icon& icon,int x,int y);
}
