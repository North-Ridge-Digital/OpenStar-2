#include "videlicet/still_picture.hpp"
#include "videlicet/peak_writer.hpp"
#include "videlicet/georeference_writer.hpp"
#include "peak_fields.hpp"
namespace videlicet::runtime {
std::vector<std::uint8_t> StillPicture::save_tags() {
    if(closed_)throw std::logic_error("cannot save closed pool image");
    using peak::detail::field;using peak::detail::bytes;
    // Native save selects original data and can convert RGB while compressing.
    policy_.use_original=true;create_compression();
    peak::TagWriter writer;writer.begin(0x0700);
    field(writer,0x076c,std::int32_t(compression_level_));
    writer.begin(0x0704);original_.save_tags(writer);writer.end(0x0704);
    field(writer,0x0707,std::int32_t(1));
    if(georeference_) georef::save_georeference(writer,*georeference_);
    if(attribution_.main) {
        field(writer,0x0758,attribution_.main);
        const auto string=[&](unsigned token,const std::string& value) {
            if(value.size()>std::size_t(std::numeric_limits<std::int32_t>::max()))
                throw std::length_error("picture attribution string too long");
            writer.begin(token);writer.data(bytes(std::uint32_t(value.size())));
            writer.data({reinterpret_cast<const std::uint8_t*>(value.data()),value.size()});writer.end(token);
        };
        string(0x0761,attribution_.name);
        if(!attribution_.entries.empty()) {
            if(attribution_.entries.size()>std::size_t(std::numeric_limits<std::int32_t>::max()))
                throw std::length_error("picture attribution list too long");
            field(writer,0x0759,std::uint32_t(attribution_.entries.size()));
            for(const auto& entry:attribution_.entries)string(0x0760,entry);
        }
    }
    const auto mode=saved_compressed_.id(),size=saved_compressed_.size(mode);
    if(mode && size) {
        if(!saved_compressed_.has_valid_extent(mode)) throw std::runtime_error("unresolved saved picture compression data");
        field(writer,0x076f,mode);field(writer,0x076d,size);
        writer.begin(0x076e);writer.data({saved_compressed_.data(mode),size});writer.end(0x076e);
    }
    field(writer,0x0762,std::uint8_t(free_forced_));writer.end(0x0700);
    return std::move(writer).finish();
}
std::vector<std::uint8_t> StillPicture::save_file_bytes(unsigned container_compression) {
    if(container_compression>9) throw std::invalid_argument("invalid PEAK image compression");
    const auto payload=save_tags();
    return peak::encode_file({5,"Peak_Image","0",102400,1u|(container_compression<<8)},payload);
}
}
