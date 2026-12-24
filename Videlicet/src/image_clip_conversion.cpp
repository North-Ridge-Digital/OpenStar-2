#include "videlicet/image_clip_conversion.hpp"
#include <stdexcept>
#include <vector>
namespace videlicet::runtime::image_clip {
PictureData key_on_black(const PictureData& source) {
    const auto format=source.format();
    const auto target=format==0x1907?0x1908:format==0x1909?0x190a:format;
    auto result=convert_pixels(source,target);
    if(format==0x1906)return result; // Original leaves alpha-only input untouched.
    auto input=source.pixels();std::vector<std::uint8_t> bytes(result.pixels().begin(),result.pixels().end());
    const auto step=PictureData::pixel_size(format),output_step=PictureData::pixel_size(target);
    for(std::size_t i=0,j=0;i<input.size();i+=step,j+=output_step) {
        if(format==0x1907)bytes[j+3]=(input[i] || input[i+1] || input[i+2])?255:0;
        else if(format==0x1908) {if(!input[i] && !input[i+1] && !input[i+2])bytes[j+3]=0;}
        else if(format==0x1909)bytes[j+1]=input[i]?255:0;
        else if(format==0x190a) {if(input[i])bytes[j+1]=0;}
    }
    result.write(bytes);return result;
}
PictureData convert_pixels(const PictureData& source,unsigned target) {
    const auto valid=[](unsigned f){return f>=0x1906 && f<=0x190a;};
    const auto format=source.format();
    if(!valid(format) || !valid(target))throw std::invalid_argument("unreconstructed imageClip pixel conversion");
    const auto input=source.pixels();
    PictureData result;result.set_format(target);result.set_size(source.width(),source.height());
    if(format==target){result.write(input);return result;}
    const auto source_channels=PictureData::pixel_size(format),target_channels=PictureData::pixel_size(target);
    std::vector<std::uint8_t> output(result.recorded_size());
    for(std::size_t i=0,j=0;i<input.size();i+=source_channels,j+=target_channels) {
        const auto first=input[i];
        const bool rgb=format==0x1907 || format==0x1908;
        const std::uint8_t r=first,g=rgb?input[i+1]:first,b=rgb?input[i+2]:first;
        const std::uint8_t alpha=format==0x1906?first:format==0x1908?input[i+3]:format==0x190a?input[i+1]:255;
        switch(target) {
            case 0x1906: output[j]=format==0x1907 || format==0x1909?first:alpha;break;
            case 0x1909: output[j]=format==0x1908?alpha:first;break;
            case 0x190a: output[j]=first;output[j+1]=alpha;break;
            case 0x1907: output[j]=r;output[j+1]=g;output[j+2]=b;break;
            case 0x1908: output[j]=r;output[j+1]=g;output[j+2]=b;output[j+3]=alpha;break;
        }
    }
    result.write(output);return result;
}
}
