#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <vector>
#include "videlicet/viz_protocol.hpp"

namespace videlicet::peak {struct TagTree;}

// The procedural dynamic image of a PICTURE (proceduralImageData, viz.exe): the data object PICTURE::setIsDynamic 005B8C40 / LoadWithSave 005BB440 (tag 071C) / DynamicImageCommand
// 005B9730 make, its four image types (proceduralNoiseImage, proceduralGridimage, proceduralGradientImage, proceduralLightBlurImage), their commands and the pixels
// PICTURE::updateDynamicImage 005B8940 writes into the picture's original data (proceduralImageData::updatePixels 00619100). No unit pool or scene holds one: everything here
// is checked against the decompiles and synthetic pictures.
namespace videlicet::procedural {

enum Type : std::uint32_t {type_noise=0,type_grid=1,type_gradient=2,type_light_blur=3};  // proceduralImageData::proceduralType

// proceduralNoiseImage::proceduralNoiseImage 00618A60 (and updateNoiseType 00618960 for NOISE)
struct Noise {
    float factor_x=100,factor_y=100,turbulence1=0.30000001f,turbulence2=1.4f,exponent=10;
    std::int32_t turbulence3=15,frequency=10,random_seed=800;
    std::uint32_t noise_type=3;  // noiseType: WAVE 0, CLOUDS 1, MARBEL 2, NOISE 3
};
// proceduralGridimage::proceduralGridimage 00618920
struct Grid {float width_x=5,width_y=5,power=1;std::int32_t lines_x=5,lines_y=5,interpolation=1;};
// proceduralGradientImage::proceduralGradientImage 00618D50: HORIZONTAL 0, VERTICAL 1, DIAGONAL 2, FREE 3 (no command sets FREE)
struct Gradient {std::uint32_t direction=0;};
// proceduralLightBlurImage::proceduralLightBlurImage 00618770
struct LightBlur {float pos_x=50,pos_y=50,spread=50,power=1;std::int32_t interpolation=1;};

struct Image {
    // proceduralImageData::proceduralImageData 005B41D0: colour A 255 255 255 255, colour B 0 0 0 0, a NOISE image
    std::array<std::uint8_t,4> color_a{255,255,255,255},color_b{0,0,0,0};
    std::uint32_t type=type_noise;
    // Only the object of the current type exists in the original; setProceduralType 00618EC0 deletes it and constructs the new type's with its defaults.
    Noise noise;Grid grid;Gradient gradient;LightBlur light_blur;
    bool need_update=true;  // proceduralImage::m_bNeedUpdate of the current type object (the NOISE constructor sets it)
    void set_type(std::uint32_t value);  // setProceduralType 00618EC0
};

// The CRT rand state and P_noise2's `start` flag (perlin, 005E4130 ..): process wide in the original. The first noise image a process computes initialises the tables twice
// (calculateTexture runs P_init after srand, then the first P_noise2 call sees start set and runs P_init again with the continued sequence).
struct NoiseState {bool start=true;std::uint32_t holdrand=1;};

// `stop` is for what the original does not survive (an argument record read past its end: _invalid_parameter_noinfo, which ends the process)
struct Replies {std::function<void(const std::string&)> answer,fail,stop;};

// proceduralImageData::command 0061B540; `at` is the index of the word after PROCEDURAL (DynamicImageCommand passes my_location + 1). Returns whether the command may have
// changed the pixels' inputs (the type object's m_bNeedUpdate is then set).
void command(Image& image,const viz::Record& location,std::size_t at,const std::string& verb,const viz::Record& arguments,const Replies& replies);

// proceduralImageData::Load 0061BEA0 of the 071C node `at` of `tags` into `image` (an existing object: the colours and the type object are overwritten where the file has them)
void load(Image& image,const peak::TagTree& tags,std::size_t at);

// PICTURE_DATA::get_pixel_size_for_format 005BCB40 (COLOR_INDEX, ALPHA, LUMINANCE and BGRA 1, LUMINANCE_ALPHA 2, RGB and BGR 3, RGBA 4; 0 otherwise)
unsigned pixel_size(unsigned format);
// proceduralImageData::updatePixels 00619100: calculateTexture, then every pixel centre ((x + 0.5) / width, (y + 0.5) / height) of the rows in buffer order through
// getColorValue, written in `format` (ALPHA takes the alpha, LUMINANCE (r + g + b) / 3; another format writes nothing but still advances by its pixel size). Clears need_update.
void update_pixels(Image& image,NoiseState& state,std::span<std::uint8_t> pixels,unsigned width,unsigned height,unsigned format);

}  // namespace videlicet::procedural
