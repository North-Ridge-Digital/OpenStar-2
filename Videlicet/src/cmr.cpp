#include "videlicet/cmr.hpp"
#include "videlicet/cmr_licence.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <memory>
#include <stdexcept>

namespace videlicet::cmr {
namespace {
std::int32_t le32(const std::uint8_t* p) {
    return std::int32_t(std::uint32_t(p[0])|std::uint32_t(p[1])<<8|std::uint32_t(p[2])<<16|std::uint32_t(p[3])<<24);
}
constexpr std::string_view plain_magic="Curious MultiRes Image";
constexpr std::string_view licensed_magic="Licensed Curious MultiRes Image";
// sub_10002890 addresses tile rows with a literal 2048-byte stride and clears
// with literal 512 sizes; only 512x512 tiles are well-defined there.
constexpr int tile_edge=512;
}

Header read_header(std::span<const std::uint8_t,0xCC> bytes) {
    Header h;
    const auto* text=reinterpret_cast<const char*>(bytes.data());
    h.magic.assign(text,strnlen(text,32));
    // sub_10001220 compares the first 32 bytes against two decoded strings;
    // their plaintext is not stored in the DLL, only these two variants occur.
    if(h.magic==licensed_magic) h.licensed=true;
    else if(h.magic!=plain_magic) throw std::runtime_error("CMR invalid header");
    std::array<std::int32_t,26> v{};
    for(unsigned k=0;k<v.size();++k) v[k]=le32(bytes.data()+0x20+4*k);
    h.table_offset=v[0];h.width=v[1];h.height=v[2];h.bits=v[3];
    h.tile_width=v[4];h.tile_height=v[5];h.codec=v[6];
    for(unsigned k=0;k<4;++k) {
        h.latitude[k]=double(v[14+k])*0.00000001+double(v[10+k]);
        h.longitude[k]=double(v[22+k])*0.00000001+double(v[18+k]);
    }
    if(h.width<1 || h.height<1) throw std::runtime_error("CMR invalid header");
    return h;
}

bool decode_scanline(std::span<const std::uint8_t> packed,std::uint8_t* out,unsigned stride,unsigned count) {
    const std::uint8_t* p=packed.data();
    const std::uint8_t* const end_in=p+packed.size();
    std::uint8_t* const end_out=out+std::size_t(stride)*count;
    const auto room=[&](unsigned n) {return std::size_t(end_out-out)>=std::size_t(stride)*n;};
    const auto next=[&]() -> std::uint8_t {
        if(p>=end_in) throw std::runtime_error("CMR scanline truncated");
        return *p++;
    };
    try {
        do {
            const std::uint8_t b=next();
            if((b&0xC0)==0xC0) {
                const unsigned n=b&0x3F;
                if(!room(n)) return false;
                std::uint8_t cur=next(),nibble=0;
                bool high=false;
                for(unsigned k=0;k<n;++k) {
                    if(k) {
                        high=!high;
                        if(high) {
                            nibble=next();
                            const unsigned d=nibble>>4;
                            if(d!=15) cur=std::uint8_t(cur+d-7);
                            else {
                                const std::uint8_t low=nibble;
                                nibble=next();
                                cur=std::uint8_t((nibble&0xF0)|(low&0x0F));
                            }
                        } else {
                            const unsigned d=nibble&0xF;
                            if(d!=15) cur=std::uint8_t(cur+d-7);
                            else cur=next();
                        }
                    }
                    *out=cur;out+=stride;
                }
            } else if(!(b&0x80)) {
                const std::uint8_t value=next();
                if(!room(b)) return false;
                for(unsigned k=0;k<b;++k) {*out=value;out+=stride;}
            } else {
                const unsigned n=b&0x3F;
                if(!room(n)) return false;
                for(unsigned k=0;k<n;++k) {*out=next();out+=stride;}
            }
            if(out>=end_out) return out==end_out && p==end_in;
        } while(p<end_in);
    } catch(const std::runtime_error&) {
        return false;
    }
    return out==end_out && p==end_in;
}

File::File(const std::filesystem::path& path):input_(path,std::ios::binary) {
    if(!input_) throw std::runtime_error("CMR file cannot be opened: "+path.string());
    std::array<std::uint8_t,0xCC> raw{};
    if(!input_.read(reinterpret_cast<char*>(raw.data()),raw.size())) throw std::runtime_error("CMR invalid header");
    header_=read_header(raw);
    // A licensed file (docs/CMR_FORMAT.md): the header names the licence feature, the index is CMRCypher-encrypted with that name.
    std::unique_ptr<licence::Cypher> cypher;
    if(header_.licensed) {
        const auto* context=licence::configured();
        if(!context) throw std::runtime_error("licensed CMR: no licence directory configured (--viz-licences)");
        feature_=licence::header_feature(raw,context->header_key);
        if(feature_.empty()) throw std::runtime_error("licensed CMR: the header names no licence feature");
        if(!licence::find_licence(*context,feature_,licence::today()))
            throw std::runtime_error("licensed CMR: no valid licence for feature "+feature_+" (VIZKEY "+context->vizkey+")");
        cypher=std::make_unique<licence::Cypher>(feature_);
    }
    if(header_.tile_width!=tile_edge || header_.tile_height!=tile_edge)
        throw std::runtime_error("CMR tile size other than 512x512 not reconstructed");
    input_.seekg(0,std::ios::end);
    const auto size=std::uint64_t(input_.tellg());
    input_.seekg(header_.table_offset);
    std::uint64_t highest=0,checksum=0;bool negative=false;
    for(int level=0;;++level) {
        const auto span_w=std::int64_t(header_.tile_width)<<level,span_h=std::int64_t(header_.tile_height)<<level;
        if(level && (span_h>header_.height || span_w>header_.width)) break;
        Level l;
        l.rows=int(std::ceil(double(header_.height)/double(span_h)));
        l.columns=int(std::ceil(double(header_.width)/double(span_w)));
        const auto count=std::size_t(l.rows)*std::size_t(l.columns);
        std::vector<std::uint8_t> table(count*8);
        if(!input_.read(reinterpret_cast<char*>(table.data()),std::streamsize(table.size())))
            throw std::runtime_error("CMR tile directory incomplete");
        l.offsets.resize(count);
        for(std::size_t k=0;k<count;++k) {
            std::uint64_t v=0;
            for(unsigned b=0;b<8;++b) v=v<<8|(cypher?cypher->decrypt(table[8*k+b]):table[8*k+b]);
            checksum=v+checksum*11;
            if(v>>63) negative=true;
            else highest=std::max(highest,v);
            l.offsets[k]=v;
        }
        levels_.push_back(std::move(l));
    }
    // sub_10001220: a licensed index ends with the plain 64-bit sum (entry + 11 * sum); a wrong key or licence state fails here
    if(cypher) {
        std::uint8_t stored_bytes[8];
        if(!input_.read(reinterpret_cast<char*>(stored_bytes),8)) throw std::runtime_error("CMR tile directory incomplete");
        std::uint64_t stored=0;
        for(unsigned b=0;b<8;++b) stored=stored<<8|stored_bytes[b];
        if(stored!=checksum) throw std::runtime_error("licensed CMR: index check failed for feature "+feature_);
    }
    if(highest>size) throw std::runtime_error("CMR file appears incomplete");
    if(negative) throw std::runtime_error("CMR bad directory (interrupted creation)");
}

bool File::read_tile(std::span<std::uint8_t> rgba,int col,int row,int level,int& error) {
    if(rgba.size()<std::size_t(tile_edge)*tile_edge*4) throw std::invalid_argument("CMR tile buffer too small");
    const int tw=header_.tile_width,th=header_.tile_height;
    const float scale=float(1.0/double(1<<std::clamp(level,0,30)));
    const int rows=int(std::ceil(double(header_.height)/double(th<<std::clamp(level,0,30))));
    const int columns=int(std::ceil(double(header_.width)/double(tw<<std::clamp(level,0,30))));
    const int level_w=int(float(std::ceil(float(double(header_.width)*scale))));
    const int level_h=int(float(std::ceil(float(double(header_.height)*scale))));
    const int bpp=header_.bits/8;
    if(level<0 || level>max_level()) {error=6;return false;}
    if(col<0 || row<0 || col>=columns || row>=rows) {error=5;return false;}
    int w=tw;if(col*tw+tw>level_w) w=level_w-col*tw;
    int h=th;if(row*th+th>level_h) h=level_h-row*th;
    if(h<tile_edge) std::memset(rgba.data()+std::size_t(2048)*std::max(h,0),0,std::size_t(tile_edge-std::max(h,0))*2048);
    if(w<tile_edge) for(int y=0;y<h;++y) std::memset(rgba.data()+std::size_t(y)*2048+4*std::size_t(std::max(w,0)),0,4*std::size_t(tile_edge-std::max(w,0)));
    input_.clear();
    input_.seekg(std::streamoff(levels_[level].offsets[std::size_t(col)+std::size_t(row)*std::size_t(levels_[level].columns)]));
    int codec=header_.codec;
    if(unsigned(codec-3)<=0x1E) codec=(level<=codec-3)+1;
    if(codec==2) {
        // sub_10002070: a little-endian length and a JPEG for the colour, decoded
        // top-down (sub_1001AD10); then one packed alpha scanline per row
        // (sub_10002300 -> sub_100023D0, stride 4), written from the bottom row
        // up; sub_10002830 hands rows out bottom-up (row 0 = south) as RGBA.
        if(w<=0 || h<=0) return true;
        std::array<std::uint8_t,4> length{};
        input_.read(reinterpret_cast<char*>(length.data()),4);
        std::vector<std::uint8_t> jpeg(std::uint32_t(le32(length.data())));
        input_.read(reinterpret_cast<char*>(jpeg.data()),std::streamsize(jpeg.size()));
        std::vector<std::uint8_t> bgra;
        if(!input_ || !detail::decode_jpeg_bgra(jpeg,w,h,bgra)) {error=2;return false;}
        bool ok=true;
        std::vector<std::uint8_t> packed;
        for(int k=0;k<h;++k) {
            input_.read(reinterpret_cast<char*>(length.data()),4);
            packed.resize(std::uint32_t(le32(length.data())));
            input_.read(reinterpret_cast<char*>(packed.data()),std::streamsize(packed.size()));
            auto* alpha=bgra.data()+std::size_t(h-1-k)*std::size_t(w)*4+3;
            if(!input_ || !decode_scanline(packed,alpha,4,unsigned(w))) {ok=false;error=2;}
        }
        for(int y=0;y<h;++y) {
            const auto* source=bgra.data()+std::size_t(h-1-y)*std::size_t(w)*4;
            auto* dest=rgba.data()+std::size_t(y)*2048;
            for(int x=0;x<w;++x) {
                dest[4*x]=source[4*x+2];dest[4*x+1]=source[4*x+1];dest[4*x+2]=source[4*x];dest[4*x+3]=source[4*x+3];
            }
        }
        return ok;
    }
    bool ok=true;
    std::vector<std::uint8_t> line(std::size_t(std::max(w,0))*std::max(bpp,1));
    std::vector<std::uint8_t> packed;
    for(int y=0;y<h;++y) {
        if(codec==1) {
            // sub_100021B0: per channel a little-endian length, then the packed scanline.
            bool row_ok=true;
            for(int c=0;c<bpp;++c) {
                std::array<std::uint8_t,4> length{};
                input_.read(reinterpret_cast<char*>(length.data()),4);
                packed.resize(std::uint32_t(le32(length.data())));
                input_.read(reinterpret_cast<char*>(packed.data()),std::streamsize(packed.size()));
                if(!input_) {row_ok=false;break;}
                if(!decode_scanline(packed,line.data()+c,unsigned(bpp),unsigned(w))) row_ok=false;
            }
            if(!row_ok) {ok=false;error=2;}
        } else {
            input_.read(reinterpret_cast<char*>(line.data()),std::streamsize(line.size()));
        }
        auto* dest=rgba.data()+std::size_t(y)*2048;
        if(bpp==4) std::memcpy(dest,line.data(),4*std::size_t(w));
        else if(bpp==3) for(int x=0;x<w;++x) {
            dest[4*x]=line[3*x];dest[4*x+1]=line[3*x+1];dest[4*x+2]=line[3*x+2];dest[4*x+3]=0xFF;
        }
    }
    return ok;
}

Bbox update_box(const Header& header) {
    Bbox box; // AddCMRRFileWrapper 100453C0 zero-initializes the floats.
    const auto clamp_into=[](float& low,float& high,const std::array<double,4>& values) {
        double hi=-999999.0,lo=999999.0;
        for(const auto v:values) {if(v>=hi) hi=v;if(v<=lo) lo=v;}
        low=float(low<=lo?lo:low);
        if(low>hi) low=float(lo);
        high=float(high>=hi?hi:high);
        if(high<lo) high=float(hi);
    };
    clamp_into(box.south,box.north,header.latitude);
    clamp_into(box.west,box.east,header.longitude);
    return box;
}

float global_units_to_degrees(std::int32_t units,float latitude,float value) {
    const float radians=float(latitude*0.01745329238474369);
    const double factor=std::cos(double(radians));
    switch(units) {
        case 1: return float(value/(factor*111.3190002441406));
        case 2: return float(value/(factor*69.17040252685547));
        case 3: return float(value/(factor*60.07500076293945));
        default: return value;
    }
}

std::optional<Request> make_request(const Bbox& box,float longitude,float latitude,float width_degrees,
                                    std::int32_t texture_width,std::int32_t texture_height) {
    if(double(box.west)>double(longitude) || double(box.east)<double(longitude) ||
       double(box.south)>double(latitude) || double(box.north)<double(latitude))
        return std::nullopt;
    const float half=float(width_degrees*0.5);
    const float from=float(longitude-half),to=float(half+longitude);
    const float west=from>=box.west?from:box.west;
    const float east=to<=box.east?to:box.east;
    const float span=float(east-west);
    const float middle=float((west+east)*0.5);
    const float height=float(span/(double(texture_width)/double(texture_height)));
    const float half_span=float(span*0.5);
    const float half_height=float(0.5*height);
    Request r{float(middle-half_span),float(latitude-half_height),float(half_span+middle),float(half_height+latitude),
              texture_width,texture_height};
    if(r.width<=0 || r.width>4096 || r.height<=0 || r.height>4096 || !std::isfinite(r.west) ||
       !std::isfinite(r.south) || !std::isfinite(r.east) || !std::isfinite(r.north))
        return std::nullopt;
    return r;
}

void resample_rgba(unsigned source_width,unsigned source_height,const std::uint8_t* source,
                   unsigned width,unsigned height,std::uint8_t* output) {
    const float step_x=float(double(source_width)/double(width));
    const std::size_t row_bytes=std::size_t(source_width)*4;
    std::uint8_t* out=output;
    for(unsigned y=0;y<height;++y) {
        const float step_y=float(double(source_height)/double(height));
        const float sy=float((double(y)+0.5)*step_y-0.5);
        const int iy=int(sy);
        const float fy=float(sy-double(iy));
        const std::size_t next_row=iy>=int(source_height)-1?0:row_bytes;
        const double gy=1.0-fy;
        for(unsigned x=0;x<width;++x) {
            const float sx=float(double(step_x)*(double(x)+0.5)-0.5);
            const int ix=int(sx);
            const float fx=float(sx-double(ix));
            const double gx=1.0-fx;
            const std::size_t next_col=ix>=int(source_width)-1?0:4;
            const std::uint8_t* p=source+row_bytes*std::ptrdiff_t(iy)+4*std::ptrdiff_t(ix);
            for(unsigned c=0;c<4;++c) {
                const float top=float(double(p[next_col+c])*fx+double(p[c])*gx);
                const float bottom=float(double(p[next_row+next_col+c])*fx+double(p[next_row+c])*gx);
                *out++=std::uint8_t(int(double(bottom)*fy+double(top)*gy));
            }
        }
    }
}

std::vector<std::uint8_t> image_from_cmr(File& file,const Request& request) {
    const auto& h=file.header();
    const double width=h.width,height=h.height;
    const double west=h.longitude[0],east=h.longitude[1];
    const double north=h.latitude[0],south=h.latitude[2];
    const float x0=float((double(request.west)-west)*width/(east-west));
    const float x1=float(width*(double(request.east)-west)/(east-west));
    float y0,y1;
    if(south<=north) {
        y0=float((double(request.south)-south)*height/(north-south));
        y1=float(height*(double(request.north)-south)/(north-south));
    } else {
        y0=float((double(request.south)-north)*height/(south-north));
        y1=float(height*(double(request.north)-north)/(south-north));
    }
    const int span=int(double(x1)+1.0-double(x0));
    int level=0;
    while(level<31 && ((span>>level)>2*request.width || (span>>level)>2*request.height)) ++level;
    if(level>file.max_level()) level=file.max_level();
    const float scale=float(1.0/double(1<<level));
    const int left=int(scale*x0),bottom=int(scale*y0);
    const int right=int(float(std::ceil(float(scale*x1)))+1.0);
    const int top=int(float(std::ceil(float(scale*y1)))+1.0);
    const int region_w=right-left+1,region_h=top-bottom+1;
    if(region_w<=0 || region_h<=0) throw std::runtime_error("CMR request produced an empty pixel region");
    std::vector<std::uint8_t> region(std::size_t(region_w)*region_h*4,0);
    const int tw=h.tile_width,th=h.tile_height;
    // m_pCMRTileData is cleared once per request; a failed tile fetch leaves
    // the previous tile's pixels in it and they are still copied.
    std::vector<std::uint8_t> tile(std::size_t(tw)*th*4,0);
    for(int row=bottom/th;row<=top/th;++row)
        for(int col=left/tw;col<=right/tw;++col) {
            int error=0;
            file.read_tile(tile,col,row,level,error);
            const int dest_row=th*row-bottom,dest_col=tw*col-left;
            for(int r=0;r<th;++r) {
                if(dest_row+r<0 || dest_row+r>=region_h) continue;
                for(int c=0;c<tw;++c) {
                    if(dest_col+c<0 || dest_col+c>=region_w) continue;
                    std::memcpy(&region[(std::size_t(dest_row+r)*region_w+std::size_t(dest_col+c))*4],&tile[(std::size_t(r)*tw+c)*4],4);
                }
            }
        }
    std::vector<std::uint8_t> out(std::size_t(request.width)*request.height*4,0);
    resample_rgba(unsigned(region_w),unsigned(region_h),region.data(),unsigned(request.width),unsigned(request.height),out.data());
    return out;
}

}
