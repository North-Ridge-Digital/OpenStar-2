#include "videlicet/unprojected.hpp"
#include <bit>
#include <cmath>
#include <cstdlib>
#include <sstream>
#include <stdexcept>

namespace videlicet::georef {
bool Unprojected::to_normalized(GeographicPoint p,NormalizedPoint& out,bool wrap) const {
    double lon=p.longitude;
    if(wrap) {
        if(lon>east && lon-360>west) lon-=360;
        if(lon<west && lon+360<east) lon+=360;
    }
    out={float(east==west?west:(lon-west)/(east-west)),
         float(north==south?north:(p.latitude-south)/(north-south)),float(p.height)};
    return west<=lon && lon<=east && south<=p.latitude && p.latitude<=north;
}
bool Unprojected::from_normalized(NormalizedPoint p,GeographicPoint& out) const {
    out={(east-west)*p.x+west,(north-south)*p.y+south,p.z};
    return p.x>=0 && p.x<=1 && p.y>=0 && p.y<=1;
}
Unprojected decode_unprojected(const scene::Georeference& record) {
    if(record.type!=7) throw std::invalid_argument("not an unprojected georeference");
    Unprojected out;
    for(auto root:record.serialized.nodes.at(0).children) {
        const auto& r=record.serialized.nodes.at(root);
        if(r.group!=0x23 || r.subtype!=0) continue;
        for(auto block:r.children) {
            const auto& b=record.serialized.nodes.at(block);
            if(b.group!=0x2a || b.subtype!=0x10) continue;
            for(auto index:b.children) {
                const auto& n=record.serialized.nodes.at(index);
                if(n.group!=0x2a || n.subtype<8 || n.subtype>11) continue;
                if(n.raw.size()!=8) throw std::invalid_argument("invalid unprojected bound size");
                std::uint64_t bits=0;for(unsigned i=0;i<8;++i) bits|=std::uint64_t(n.raw[i])<<(8*i);
                const auto value=std::bit_cast<double>(bits);
                switch(n.subtype) {case 8:out.west=value;break;case 9:out.east=value;break;
                    case 10:out.south=value;break;case 11:out.north=value;break;}
            }
        }
    }
    return out;
}
scene::Georeference unprojected_record(const Unprojected& value) {
    scene::Georeference record;record.type=7;auto& nodes=record.serialized.nodes;
    nodes.resize(3);nodes[0].children={1};nodes[1]={0x23,0,0,{2},{}};nodes[2]={0x2a,0x10,1,{},{}};
    unsigned subtype=8;
    for(double v:{value.west,value.east,value.south,value.north}) {
        std::vector<std::uint8_t> raw;const auto bits=std::bit_cast<std::uint64_t>(v);
        for(unsigned i=0;i<8;++i) raw.push_back(std::uint8_t(bits>>(8*i)));
        nodes[2].children.push_back(nodes.size());nodes.push_back({0x2a,std::uint8_t(subtype++),2,{},std::move(raw)});
    }
    return record;
}
VgrUpdate read_clip_vgr(std::string_view text,std::optional<Unprojected> existing) {
    if(text.find('\0')!=std::string_view::npos) throw std::invalid_argument("NUL in VGR input");
    std::istringstream input{std::string(text)};std::string line,name,number;
    const auto tokens=[&] {
        if(line.size()>1023) throw std::invalid_argument("VGR line exceeds native buffer");
        std::istringstream fields(line);name.clear();number.clear();fields>>name>>number;
        if(name.size()>255 || number.size()>255) throw std::invalid_argument("VGR token exceeds native buffer");
        return !name.empty() && !number.empty();
    };
    if(!std::getline(input,line) || !tokens()) return {};
    // atoi accepts prefixes; unsupported headers return success without edits.
    if(name!="GEOREF_TYPE" || std::strtol(number.c_str(),nullptr,10)!=7) return {true,{}};
    auto value=existing.value_or(Unprojected{});
    while(std::getline(input,line)) {
        if(!tokens()) continue;
        if(name!="WEST" && name!="EAST" && name!="SOUTH" && name!="NORTH") continue;
        const float parsed=static_cast<float>(std::strtod(number.c_str(),nullptr));
        if(!std::isfinite(parsed)) throw std::invalid_argument("nonfinite VGR bound");
        if(name=="WEST") value.west=parsed;else if(name=="EAST") value.east=parsed;
        else if(name=="SOUTH") value.south=parsed;else value.north=parsed;
    }
    return {true,value};
}
}
