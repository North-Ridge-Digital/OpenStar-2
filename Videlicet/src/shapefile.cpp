#include "videlicet/shapefile.hpp"
#include <bit>
#include <cstring>
#include <fstream>
#include <stdexcept>

namespace videlicet::shapefile {
namespace {
std::vector<std::uint8_t> read_all(const std::filesystem::path& path) {
    std::ifstream in(path,std::ios::binary);
    if(!in) throw std::runtime_error("cannot open "+path.string());
    return {std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
}
struct Reader {
    const std::vector<std::uint8_t>& b;
    void need(std::size_t at,std::size_t n) const {if(at>b.size() || n>b.size()-at) throw std::runtime_error("truncated shapefile data");}
    std::uint32_t u32le(std::size_t at) const {need(at,4);return b[at]|b[at+1]<<8|b[at+2]<<16|std::uint32_t(b[at+3])<<24;}
    std::uint32_t u32be(std::size_t at) const {need(at,4);return std::uint32_t(b[at])<<24|b[at+1]<<16|b[at+2]<<8|b[at+3];}
    std::int32_t i32le(std::size_t at) const {return std::bit_cast<std::int32_t>(u32le(at));}
    double f64le(std::size_t at) const {
        need(at,8);std::uint64_t v=0;
        for(int k=7;k>=0;--k) v=v<<8|b[at+k];
        return std::bit_cast<double>(v);
    }
};
bool is_multipart_line(int type) {
    // PolyLine/Polygon and their Z/M variants share the same X/Y prefix.
    return type==3 || type==5 || type==13 || type==15 || type==23 || type==25;
}
}
File parse_shp(const std::vector<std::uint8_t>& bytes,const std::vector<std::uint8_t>* shx) {
    const Reader r{bytes};
    if(r.u32be(0)!=9994 || r.u32le(28)!=1000) throw std::runtime_error("not an ESRI shapefile");
    File file;
    file.shape_type=r.i32le(32);
    for(int k=0;k<4;++k) file.bounds[k]=r.f64le(36+8*k);
    std::vector<std::size_t> offsets;
    if(shx) {
        const Reader x{*shx};
        if(x.u32be(0)!=9994) throw std::runtime_error("not an ESRI shape index");
        for(std::size_t at=100;at+8<=shx->size();at+=8) offsets.push_back(std::size_t(x.u32be(at))*2);
    } else {
        const std::size_t end=std::min<std::size_t>(bytes.size(),std::size_t(r.u32be(24))*2);
        for(std::size_t at=100;at+8<=end;at+=8+std::size_t(r.u32be(at+4))*2) offsets.push_back(at);
    }
    for(const std::size_t at:offsets) {
        const std::size_t length=std::size_t(r.u32be(at+4))*2,content=at+8;
        r.need(content,length);
        Record record;
        record.shape_type=length>=4?r.i32le(content):0;
        if(record.shape_type!=0) {
            if(!is_multipart_line(record.shape_type)) throw std::runtime_error("unsupported shape type "+std::to_string(record.shape_type));
            for(int k=0;k<4;++k) record.bounds[k]=r.f64le(content+4+8*k);
            const auto parts=r.i32le(content+36),points=r.i32le(content+40);
            if(parts<0 || points<0) throw std::runtime_error("invalid shapefile part/point count");
            const std::size_t part_at=content+44,point_at=part_at+4*std::size_t(parts);
            r.need(point_at,16*std::size_t(points));
            if(point_at+16*std::size_t(points)>content+length) throw std::runtime_error("shapefile record overruns its length");
            for(int p=0;p<parts;++p) {
                const auto first=r.i32le(part_at+4*p),last=p+1<parts?r.i32le(part_at+4*(p+1)):points;
                if(first<0 || last<first || last>points) throw std::runtime_error("invalid shapefile part index");
                auto& part=record.parts.emplace_back();
                part.reserve(std::size_t(last-first));
                for(int i=first;i<last;++i) part.push_back({r.f64le(point_at+16*i),r.f64le(point_at+16*i+8)});
            }
        }
        file.records.push_back(std::move(record));
    }
    return file;
}
File read_shp(const std::filesystem::path& path) {
    auto index=path;index.replace_extension(".shx");
    if(std::filesystem::exists(index)) {
        const auto shx=read_all(index);
        return parse_shp(read_all(path),&shx);
    }
    return parse_shp(read_all(path));
}

Table parse_dbf(const std::vector<std::uint8_t>& bytes) {
    const Reader r{bytes};
    r.need(0,32);
    const std::uint32_t count=r.u32le(4);
    const std::size_t header=bytes[8]|bytes[9]<<8,record=bytes[10]|bytes[11]<<8;
    Table table;
    std::vector<std::size_t> widths;
    for(std::size_t at=32;at+32<=header && bytes[at]!=0x0D;at+=32) {
        std::string name(reinterpret_cast<const char*>(&bytes[at]),11);
        name.resize(std::strlen(name.c_str()));
        table.fields.push_back(name);
        widths.push_back(bytes[at+16]);
    }
    std::size_t sum=1;for(auto w:widths) sum+=w;
    if(sum!=record) throw std::runtime_error("dBASE field widths do not match record size");
    for(std::uint32_t i=0;i<count;++i) {
        const std::size_t at=header+std::size_t(i)*record;
        r.need(at,record);
        std::vector<std::string> row;
        std::size_t field=at+1; // deletion flag byte
        for(auto w:widths) {
            std::string value(reinterpret_cast<const char*>(&bytes[field]),w);
            const auto first=value.find_first_not_of(' '),last=value.find_last_not_of(' ');
            row.push_back(first==std::string::npos?std::string{}:value.substr(first,last-first+1));
            field+=w;
        }
        table.rows.push_back(std::move(row));
    }
    return table;
}
Table read_dbf(const std::filesystem::path& path) {return parse_dbf(read_all(path));}
}
