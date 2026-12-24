#pragma once
// Builds a minimal Peak_Scene file in memory: one container ("Top") that owns the function plugins given.
// Each plugin parameter is written as name (2:20), type (2:21) and, for the types the reader decodes, a value.
// Used by the engine-level plugin tests so they do not depend on a mounted unit.
#include "videlicet/peak.hpp"
#include "videlicet/peak_writer.hpp"
#include <bit>
#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace synthetic {
using Bytes=std::vector<std::uint8_t>;
struct Param {
    std::string name;
    std::uint32_t type;
    std::variant<std::monostate,float,std::int32_t,bool,std::string> value;
};
// A float animation lane on a parameter: (time, value) keys.
struct Lane {std::string parameter;std::vector<std::pair<float,float>> keys;};
struct Plugin {std::string name;std::vector<Param> parameters;std::vector<Lane> lanes={};};

inline void le32(Bytes& out,std::uint32_t v) {for(unsigned s=0;s<32;s+=8) out.push_back(std::uint8_t(v>>s));}
inline Bytes pstr(const std::string& text) {Bytes out;le32(out,std::uint32_t(text.size()));out.insert(out.end(),text.begin(),text.end());return out;}

inline std::size_t add(videlicet::peak::TagTree& tags,std::size_t parent,std::uint8_t group,std::uint8_t subtype,Bytes raw={}) {
    const auto index=tags.nodes.size();
    tags.nodes.push_back({group,subtype,parent,{},std::move(raw)});
    tags.nodes[parent].children.push_back(index);
    return index;
}

inline void write_node(videlicet::peak::TagWriter& writer,const videlicet::peak::TagTree& tags,std::size_t index) {
    const auto& node=tags.nodes[index];
    const auto token=std::uint16_t((node.group<<8)|node.subtype);
    writer.begin(token);
    // These leaves are length-prefixed strings in the file; the reader keeps only the text.
    const bool prefixed=token==0x021e || token==0x0220 || token==0x023e || token==0x0c1f || token==0x0a05;
    if(prefixed) {Bytes length;le32(length,std::uint32_t(node.raw.size()));writer.data(length);}
    writer.data(node.raw);
    for(auto child:node.children) write_node(writer,tags,child);
    writer.end(token);
}

// The scene file bytes (plain, uncompressed PEAK header).
inline Bytes scene_with_plugins(const std::string& container_name,const std::vector<Plugin>& plugins) {
    videlicet::peak::TagTree tags;
    tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0);
    const auto list=add(tags,root,3,2);
    const auto top=add(tags,list,3,1);
    add(tags,top,3,4,pstr(container_name));
    add(tags,top,3,0x10,Bytes{1,0,0,0});
    const auto functions=add(tags,top,0x15,0);
    for(const auto& plugin:plugins) {
        const auto record=add(tags,functions,0x15,1);
        const auto data=add(tags,record,2,0x1d);
        add(tags,data,2,0x1e,Bytes(plugin.name.begin(),plugin.name.end()));
        add(tags,data,0x15,2,Bytes{1});
        const auto parameters=add(tags,data,2,0x1f);
        for(const auto& p:plugin.parameters) {
            add(tags,parameters,2,0x20,Bytes(p.name.begin(),p.name.end()));
            Bytes type;le32(type,p.type);
            add(tags,parameters,2,0x21,type);
            if(const auto* f=std::get_if<float>(&p.value)) {Bytes v;le32(v,std::bit_cast<std::uint32_t>(*f));add(tags,parameters,2,0x22,v);}
            else if(const auto* i=std::get_if<std::int32_t>(&p.value)) {Bytes v;le32(v,std::uint32_t(*i));add(tags,parameters,2,0x23,v);}
            else if(const auto* b=std::get_if<bool>(&p.value)) add(tags,parameters,2,0x24,Bytes{std::uint8_t(*b)});
            else if(const auto* s=std::get_if<std::string>(&p.value)) {
                if(p.type==7) add(tags,parameters,2,0x3f,pstr(*s)); // read back through pstr()
                else if(p.type==11) add(tags,parameters,2,0x57,pstr(*s));
                else if(p.type==16) add(tags,parameters,2,0x5c,pstr(*s)); // container (Plugin::Save_Parameter 605CF0)
                else add(tags,parameters,2,0x3e,Bytes(s->begin(),s->end()));
            }
        }
        if(!plugin.lanes.empty()) {
            const auto animation=add(tags,data,0x15,3);
            for(const auto& lane:plugin.lanes) {
                const auto binding=add(tags,animation,2,0x1f,pstr(lane.parameter));
                const auto channel=add(tags,binding,0x0c,3);
                for(const auto& [time,value]:lane.keys) {
                    const auto key=add(tags,channel,0x0c,0);
                    Bytes v,t;le32(v,std::bit_cast<std::uint32_t>(value));le32(t,std::bit_cast<std::uint32_t>(time));
                    const auto leaf=add(tags,key,0x0c,1,v);
                    add(tags,leaf,0x0c,2,t);
                }
            }
        }
    }
    videlicet::peak::TagWriter writer;
    for(auto child:tags.nodes[0].children) write_node(writer,tags,child);
    const auto payload=std::move(writer).finish();
    videlicet::peak::Header header;
    header.type_id=1;header.kind="Peak_Scene";header.version="1.00";header.block_size=102400;header.flags=1;
    return videlicet::peak::encode_file(header,payload);
}
}
