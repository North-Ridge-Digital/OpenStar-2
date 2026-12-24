#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include <algorithm>
#include <bit>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>
// Census of the imageClip function plugins in a scene corpus (docs/IMAGE_CLIP_MODES_EVIDENCE.md).
//   image_clip_census <label>=<scene-root> [...]
// Prints one line per imageClip instance (saved parameters that choose a clip mode) and a table of
// the distinct parameter combinations, so each mode can be tied to the scenes that really reach it.
namespace {
using videlicet::scene::PluginParameter;
std::string text(const PluginParameter* p) {
    if(!p) return "<absent>";
    if(const auto* f=std::get_if<float>(&p->value)) {auto s=std::to_string(*f);return s;}
    if(const auto* u=std::get_if<std::uint32_t>(&p->value)) return std::to_string(*u);
    if(const auto* b=std::get_if<bool>(&p->value)) return *b?"1":"0";
    if(const auto* s=std::get_if<std::string>(&p->value)) return *s;
    return "<unset>";
}
const PluginParameter* find(const videlicet::scene::FunctionPlugin& plugin,const char* name) {
    const PluginParameter* found=nullptr;
    for(const auto& p:plugin.parameters) if(p.name==name) found=&p;
    return found;
}
// Shader record saved on the container that owns each imageClip (tag 2b:0 / 2b:2: name 2:1e, parameters 2:1f with
// 2:20 name, 2:21 type, 2:22 float / 2:23 integer value), in file order.
std::vector<std::string> container_shaders(const videlicet::peak::TagTree& tree) {
    std::vector<std::string> result;
    const auto name_of=[&](std::size_t i) {return std::string(tree.nodes[i].raw.begin(),tree.nodes[i].raw.end());};
    for(std::size_t i=0;i<tree.nodes.size();++i) {
        const auto& node=tree.nodes[i];
        if(node.group!=2 || node.subtype!=0x1e || name_of(i)!="imageClip") continue;
        // 2:1e imageClip < 2:1d < 15:1 < 15:0 < container.
        std::size_t up=i;
        for(int k=0;k<4 && up;++k) up=tree.nodes[up].parent;
        std::string shaders;
        for(auto child:tree.nodes[up].children) {
            if(tree.nodes[child].group!=0x2b || tree.nodes[child].subtype!=0) continue;
            for(auto entry:tree.nodes[child].children) {
                if(tree.nodes[entry].group!=0x2b || tree.nodes[entry].subtype!=2) continue;
                shaders+=" [";
                for(auto part:tree.nodes[entry].children) {
                    const auto& p=tree.nodes[part];
                    if(p.group==2 && p.subtype==0x1e) shaders+=name_of(part);
                    if(p.group==2 && p.subtype==0x1f) {
                        std::string pname;
                        for(auto q:p.children) {
                            const auto& n=tree.nodes[q];
                            if(n.group==2 && n.subtype==0x20) pname=std::string(n.raw.begin(),n.raw.end());
                            if(n.group==2 && (n.subtype==0x22 || n.subtype==0x23) && n.raw.size()==4) {
                                std::uint32_t bits=0;for(unsigned b=0;b<4;++b) bits|=std::uint32_t(n.raw[b])<<(8*b);
                                shaders+=" "+pname+"="+(n.subtype==0x22?std::to_string(std::bit_cast<float>(bits)):std::to_string(bits));
                            }
                        }
                    }
                }
                shaders+="]";
            }
        }
        result.push_back(shaders.empty()?"none":shaders);
    }
    return result;
}
std::string lower(std::string s) {for(auto& c:s) c=char(std::tolower(static_cast<unsigned char>(c)));return s;}
// Which load branch of 10009E70 the saved name selects: inline VLN (bStringInit with text), .vln list,
// otherwise the numbered scan / single image.
std::string load_kind(const videlicet::scene::FunctionPlugin& plugin) {
    const auto name=text(find(plugin,"imageLoadFileName"));
    const bool inline_vln=text(find(plugin,"bStringInit"))=="1" && !text(find(plugin,"sVlnCommand")).empty() &&
                          text(find(plugin,"sVlnCommand"))!="<absent>" && text(find(plugin,"sVlnCommand"))!="<unset>";
    if(inline_vln) return "inline-vln";
    if(name.size()<5) return "name-too-short";
    if(name.find(".vln")!=std::string::npos) return "list-file"; // 10009E70: strstr(path, ".vln"), case sensitive
    return "numbered/single";
}
}
int main(int argc,char** argv) {
    using namespace videlicet;
    std::map<std::string,std::vector<std::string>> combos;
    std::map<std::string,std::size_t> scenes_per_label,instances_per_label;
    for(int a=1;a<argc;++a) {
        std::string arg=argv[a],label="corpus";
        if(const auto eq=arg.find('=');eq!=std::string::npos) {label=arg.substr(0,eq);arg=arg.substr(eq+1);}
        std::error_code ec;
        for(std::filesystem::recursive_directory_iterator it(arg,std::filesystem::directory_options::skip_permission_denied,ec),end;!ec && it!=end;it.increment(ec)) {
            if(!it->is_regular_file() || it->path().extension()!=".peak") continue;
            ++scenes_per_label[label];
            try {
                const auto file=peak::load(it->path());
                const auto tree=peak::parse_tags(file.payload);
                const auto source=scene::read(file,tree);
                const auto shaders=container_shaders(tree);
                std::size_t ordinal=0;
                for(const auto& plugin:source.function_plugins) {
                    if(plugin.name!="imageClip") continue;
                    const auto shader=ordinal<shaders.size()?shaders[ordinal]:std::string("unmatched");
                    ++ordinal;
                    ++instances_per_label[label];
                    std::string animation="no-channels";
                    std::string channels;
                    for(const auto& channel:plugin.parameter_channels) {
                        channels+=" "+channel.name+"[keys="+std::to_string(channel.channel.keys.size())+(channel.channel.loop?" loop":"")+(channel.channel.swing?" swing":"")+"]";
                    }
                    if(!channels.empty()) animation="channels:"+channels;
                    std::string neighbours;
                    for(const auto& other:source.function_plugins)
                        if(&other!=&plugin && other.container==plugin.container) neighbours+=" "+other.name;
                    std::string key;
                    for(const char* name:{"m_iClipType","playMode","bTimeMode","iChangeTiming","m_iBlendImages","m_iBlendImagesMode","standAlone","iMemoryType",
                                          "m_iExternalRemote","m_iGeoRef","playBack","bStringInit","DelayedVln","bParseVln","m_iFirstImage","m_iNofImagesToLoad",
                                          "mipMapImages","m_iKeepUnder","m_iInternalFormat","TextureMap"})
                        key+=std::string(name)+"="+text(find(plugin,name))+" ";
                    key+="kind="+load_kind(plugin)+" active="+std::to_string(int(plugin.stored_flag));
                    const auto vln=text(find(plugin,"imageLoadFileName"));
                    std::cout<<label<<' '<<it->path().string()<<" container="<<(plugin.container?std::to_string(*plugin.container):"scene")<<"\n  "<<key
                             <<"\n  file="<<vln<<" sVln=\""<<text(find(plugin,"sVlnCommand"))<<"\" start="<<text(find(plugin,"sStartTime"))<<" end="<<text(find(plugin,"sEndTime"))
                             <<" startPlay="<<text(find(plugin,"startPlay"))<<" endPlay="<<text(find(plugin,"endPlay"))<<" animPos="<<text(find(plugin,"animPos"))
                             <<" playSpeed="<<text(find(plugin,"playSpeed"))<<" threadFrames="<<text(find(plugin,"iThreadFrames"))
                             <<"\n  "<<animation<<"\n  same-container plugins:"<<neighbours<<'\n';
                    key+=std::string(" neighbours:")+(neighbours.empty()?" none":neighbours)+" container-shader:"+shader;
                    combos[key].push_back(label+":"+it->path().filename().string());
                }
            } catch(const std::exception& e) {std::cout<<"failed "<<it->path().string()<<": "<<e.what()<<'\n';}
        }
    }
    std::cout<<"\n== distinct combinations ==\n";
    for(const auto& [key,list]:combos) {
        std::cout<<list.size()<<"x "<<key<<"\n    ";
        for(const auto& name:list) std::cout<<name<<' ';
        std::cout<<'\n';
    }
    for(const auto& [label,count]:scenes_per_label)
        std::cout<<label<<": scenes="<<count<<" imageClip instances="<<instances_per_label[label]<<'\n';
}
