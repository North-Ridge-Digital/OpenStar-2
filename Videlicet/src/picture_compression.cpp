#include "videlicet/still_picture.hpp"
#include "videlicet/dxt.hpp"
namespace videlicet::runtime {
bool StillPicture::set_compression_level(int value) {
    if(!original_.has_data()) return false;
    if(value==2) value=3;
    if((value==1 || value==3) &&
       ((original_.format()!=0x1907 && original_.format()!=0x1908) || original_.width()%4 || original_.height()%4)) return false;
    compression_level_=value;return true;
}
void StillPicture::create_compression() {
    const auto mode=compression_level_;
    if(mode!=1 && mode!=3) return;
    if(saved_compressed_.id()==unsigned(mode) && saved_compressed_.size(mode)!=0) return;
    if((original_.format()!=0x1907 && original_.format()!=0x1908) || original_.width()%4 || original_.height()%4)
        throw std::runtime_error("picture format/dimensions cannot be compressed");
    // Reject unsafe/unresolved storage before releasing a usable old cache.
    auto pixels=original_.pixels();
    const auto area=std::uint64_t(original_.width())*original_.height();
    if(!area || area>std::uint64_t(std::numeric_limits<std::int32_t>::max())/4)
        throw std::runtime_error("picture compression extent unsupported");
    saved_compressed_.release();
    if(original_.format()==0x1907) {
        // Convert_to_format 5BD7F0: RGB -> RGBA mutates original, alpha=255.
        std::vector<std::uint8_t> rgba(std::size_t(area)*4);
        for(std::size_t i=0;i<area;++i) {
            for(unsigned c=0;c<3;++c) rgba[i*4+c]=pixels[i*3+c];
            rgba[i*4+3]=255;
        }
        original_.set_format(0x1908);original_.write(rgba);pixels=original_.pixels();
    }
    const auto encoded=compress_picture_dxt(pixels,original_.width(),original_.height(),mode);
    saved_compressed_.load_id(mode);saved_compressed_.load_size(static_cast<std::uint32_t>(encoded.size()));
    saved_compressed_.load_bytes(encoded);
}
}
