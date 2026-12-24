#include "videlicet/render.hpp"
#include "videlicet/picture_data.hpp"
#include <fstream>
#include <stdexcept>
#include <zlib.h>
#include <bit>

namespace videlicet::render {
namespace {
std::uint32_t le(const std::vector<std::uint8_t>& b, std::size_t p) {
    if (p>b.size() || b.size()-p<4) throw std::runtime_error("truncated image metadata");
    return unsigned(b[p]) | unsigned(b[p+1])<<8 | unsigned(b[p+2])<<16 | unsigned(b[p+3])<<24;
}
void be(std::vector<std::uint8_t>& b, std::uint32_t n) {
    for(int i=24;i>=0;i-=8) b.push_back(static_cast<std::uint8_t>(n>>i));
}
void chunk(std::vector<std::uint8_t>& b, const char* type, const std::vector<std::uint8_t>& data) {
    be(b,static_cast<std::uint32_t>(data.size()));
    auto start=b.size();
    for(int i=0;i<4;++i) b.push_back(type[i]);
    b.insert(b.end(),data.begin(),data.end());
    be(b,crc32(0,b.data()+start,static_cast<uInt>(data.size()+4)));
}
void unpack_pixels(Image& out,unsigned format,std::span<const std::uint8_t> pixels) {
    if(!out.width || !out.height || out.width>8192 || out.height>8192)
        throw std::runtime_error("invalid or missing image dimensions/pixels");
    const unsigned channels=format==0x1908?4:format==0x1907?3:format==0x190a?2:
                            (format==0x1909 || format==0x1906)?1:0;
    out.source_format=format;
    const auto count=std::size_t(out.width)*out.height;
    if(!channels || pixels.size()!=count*channels) throw std::runtime_error("unsupported image pixel layout");
    if(format!=0x1908) out.native_pixels.assign(pixels.begin(),pixels.end());
    out.rgba.resize(count*4);
    for(std::size_t i=0;i<count;++i) {
        // Fixed-function sampling, not Convert_to_format's image operation.
        for(unsigned c=0;c<3;++c)
            out.rgba[i*4+c]=format==0x1906?255:pixels[i*channels+(channels<=2?0:c)];
        out.rgba[i*4+3]=format==0x1906?pixels[i]:
                       channels==2?pixels[i*2+1]:channels==4?pixels[i*4+3]:255;
    }
}
}
Image image_from_picture_data(const runtime::PictureData& data) {
    Image out;out.width=data.width();out.height=data.height();
    unpack_pixels(out,data.format(),data.pixels());return out;
}
Image decode_image(const peak::File& file) {
    if(file.header.kind!="Peak_Image") throw std::runtime_error("texture is not Peak_Image");
    const auto tree=peak::parse_tags(file.payload);
    Image out;
    out.picture_load_policy.emplace();
    const std::vector<std::uint8_t>* pixels=nullptr;
    bool subscene=false;
    unsigned format=0;
    for(const auto& n:tree.nodes) {
        if(n.group==0x23 && n.subtype==0 && tree.nodes[n.parent].group==7 && tree.nodes[n.parent].subtype==0)
            out.georeference=scene::read_georeference(tree,std::size_t(&n-tree.nodes.data()));
        if(n.group!=7) continue;
        if(n.subtype==1 && !out.width) {out.width=le(n.raw,0);out.height=le(n.raw,4);}
        if(n.subtype==2 && !format) format=le(n.raw,0);
        if(n.subtype==6 && !pixels) pixels=&n.raw;
        if(n.subtype==0x48) subscene=true; // PICTURE::LoadWithSave -> subSceneImageData::Load
        if(n.subtype==0x6c) out.picture_load_policy->compression_mode=std::bit_cast<std::int32_t>(le(n.raw,0));
        if(n.subtype==0x6e && !n.raw.empty()) out.picture_load_policy->has_saved_compressed_data=true;
        if(n.subtype==0x6f) out.picture_load_policy->saved_compressed.load_id(le(n.raw,0));
        if(n.subtype==0x6d) out.picture_load_policy->saved_compressed.load_size(le(n.raw,0));
        if(n.subtype==0x6e) out.picture_load_policy->saved_compressed.load_bytes(n.raw);
        if(n.subtype==0x58) out.picture_load_policy->attribution.main=std::bit_cast<std::int32_t>(le(n.raw,0));
        if(n.subtype==0x61 || n.subtype==0x60) {
            const auto size=le(n.raw,0);
            if(size>n.raw.size()-4) throw std::runtime_error("truncated picture attribution string");
            std::string value(reinterpret_cast<const char*>(n.raw.data()+4),size);
            if(n.subtype==0x61) out.picture_load_policy->attribution.name=std::move(value);
            else out.picture_load_policy->attribution.entries.push_back(std::move(value));
        }
        if(n.subtype==0x62) {
            if(n.raw.empty()) throw std::runtime_error("truncated picture force-free flag");
            out.picture_load_policy->force_free=n.raw[0]!=0;
        }
    }
    if(subscene && !pixels) throw std::runtime_error("dynamic subscene image requires scene-to-texture rendering");
    if(!out.width || !out.height || out.width>8192 || out.height>8192 || !pixels)
        throw std::runtime_error("invalid or missing image dimensions/pixels");
    unpack_pixels(out,format,*pixels);
    return out;
}
void save_png(const std::filesystem::path& path,const Image& image) {
    if(!image.width || !image.height || image.width>8192 || image.height>8192 ||
        image.rgba.size()!=std::size_t(image.width)*image.height*4) throw std::runtime_error("invalid output image");
    std::vector<std::uint8_t> raw;
    for(unsigned y=0;y<image.height;++y) {
        raw.push_back(0);
        auto begin=image.rgba.begin()+std::size_t(y)*image.width*4;
        raw.insert(raw.end(),begin,begin+image.width*4);
    }
    uLongf size=compressBound(static_cast<uLong>(raw.size()));
    std::vector<std::uint8_t> compressed(size);
    if(compress2(compressed.data(),&size,raw.data(),static_cast<uLong>(raw.size()),6)!=Z_OK)
        throw std::runtime_error("PNG compression failed");
    compressed.resize(size);
    std::vector<std::uint8_t> png{137,80,78,71,13,10,26,10}, header;
    be(header,image.width);be(header,image.height);
    header.insert(header.end(),{8,6,0,0,0});
    chunk(png,"IHDR",header);chunk(png,"IDAT",compressed);chunk(png,"IEND",{});
    std::ofstream stream(path,std::ios::binary);
    stream.write(reinterpret_cast<const char*>(png.data()),static_cast<std::streamsize>(png.size()));
    if(!stream) throw std::runtime_error("cannot write PNG");
}
}
