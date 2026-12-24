#pragma once
#include <cstdint>
#include <span>
#include <vector>
#include <array>
#include <optional>
namespace videlicet::render {
// 5B8B00 size modes; nullopt means retain the image's existing dimensions.
std::optional<std::array<unsigned,2>> dynamic_image_size(unsigned width_mode,unsigned height_mode,
    unsigned video_width,unsigned video_height,bool interlaced,unsigned render_method);
// OpenGL enum values, kept independent of platform GL headers.
struct TextureSampling {
    std::uint32_t min_filter=0,mag_filter=0;
    bool mipmaps=false;
    float min_lod=-1000,max_lod=1000;
    unsigned max_level=1000;
};
// Bind_Texture 670FF0 plus the 2D LOD branch of TEXTURE::draw 668B20.
TextureSampling texture_sampling(unsigned width,unsigned height,int quality,int mipmap_type,
    bool capability3,float resolution,float texture_sharpen,float font_load_bias=0);
float font_texture_load_bias(float sharpen);
// 5B6DC0 scalar and MMX branches; tightly packed, power-of-two source.
// Width-one legacy reads require separate reconstruction, not invented padding.
std::vector<std::uint8_t> texture_half(unsigned width,unsigned height,unsigned format,
    std::span<const std::uint8_t> pixels);
// PICTURE::scale_image 5B62A0, not the PICTURE_DATA::Scale dispatch wrapper.
std::vector<std::uint8_t> texture_scale_native(unsigned width,unsigned height,unsigned format,
    std::span<const std::uint8_t> pixels,unsigned output_width,unsigned output_height);
}
