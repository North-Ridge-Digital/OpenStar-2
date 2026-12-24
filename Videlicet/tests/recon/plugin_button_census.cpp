#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <cstdlib>
#include <string>
#include <vector>
// Census of plugin push buttons in a scene corpus (docs/PLUGIN_BUTTONS_EVIDENCE.md).
//   plugin_button_census <label>=<scene-root> [...]
// Tab separated records on stdout:
//   PLUGIN  label scene plugin                 one per saved function-plugin instance
//   BUTTON  label scene plugin parameter       one per saved push-button parameter (type 6)
//   ANIM    label scene plugin channel kind    one per saved animation lane on a function plugin
//   PARAM   label scene plugin name type value  (only with CENSUS_PLUGIN=<plugin>)
//   STR     label scene snippet                text in the scene payload naming INVOKE or FUNCTION
// Saved parameter type 6 is the push button (docs/CONTROL_ACTION.md, FUNC_PLUGIN::command: INVOKE on type 6 runs
// exec_action). Strings are found by scanning the decoded payload bytes for the substrings.
namespace {
std::string printable_run(const std::vector<std::uint8_t>& bytes,std::size_t at) {
    auto begin=at,end=at;
    const auto ok=[&](std::uint8_t c) {return c>=0x20 && c<0x7f;};
    while(begin>0 && at-begin<200 && ok(bytes[begin-1])) --begin;
    while(end<bytes.size() && end-at<300 && ok(bytes[end])) ++end;
    return std::string(bytes.begin()+begin,bytes.begin()+end);
}
}
int main(int argc,char** argv) {
    if(argc<2) return 2;
    for(int a=1;a<argc;++a) {
        const std::string arg=argv[a];
        const auto eq=arg.find('=');
        if(eq==std::string::npos) return 2;
        const auto label=arg.substr(0,eq);
        const std::filesystem::path root=arg.substr(eq+1);
        std::vector<std::filesystem::path> files;
        for(const auto& entry:std::filesystem::recursive_directory_iterator(root))
            if(entry.is_regular_file() && entry.path().extension()==".peak") files.push_back(entry.path());
        std::sort(files.begin(),files.end());
        for(const auto& path:files) {
            const auto rel=path.lexically_relative(root).generic_string();
            try {
                const auto file=videlicet::peak::load(path);
                if(file.header.kind!="Peak_Scene") continue;
                const auto source=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
                for(const auto& plugin:source.function_plugins) {
                    std::cout<<"PLUGIN\t"<<label<<'\t'<<rel<<'\t'<<plugin.name<<'\n';
                    const char* dump=std::getenv("CENSUS_PLUGIN"); // PARAM lines: every saved parameter of that plugin
                    for(const auto& p:plugin.parameters) if(dump && plugin.name==dump) {
                        std::cout<<"PARAM\t"<<label<<'\t'<<rel<<'\t'<<plugin.name<<'\t'<<p.name<<'\t'<<p.type<<'\t';
                        std::visit([](const auto& x){
                            if constexpr(std::is_same_v<std::decay_t<decltype(x)>,std::string>) {
                                for(const char c:x) {if(c=='\n') std::cout<<"\\n"; else if(c=='\r') std::cout<<"\\r"; else if(c=='\t') std::cout<<"\\t"; else std::cout<<c;}
                            } else if constexpr(requires {std::cout<<x;}) std::cout<<x;else std::cout<<"<opaque>";},p.value);
                        std::cout<<'\n';
                    }
                    for(const auto& p:plugin.parameters)
                        if(p.type==6) std::cout<<"BUTTON\t"<<label<<'\t'<<rel<<'\t'<<plugin.name<<'\t'<<p.name<<'\n';
                    for(const auto& lane:plugin.parameter_channels)
                        std::cout<<"ANIM\t"<<label<<'\t'<<rel<<'\t'<<plugin.name<<'\t'<<lane.name<<'\t'<<int(lane.kind)<<'\n';
                }
                std::vector<std::string> needles={"INVOKE","FUNCTION*","FUNCTION SET"};
                // Self-check: a needle that must be found in any scene that saved the plugin (COUNT lines).
                if(const char* extra=std::getenv("CENSUS_NEEDLE")) needles.push_back(extra);
                const auto& bytes=file.payload;
                for(const auto& needle:needles) {
                    auto it=bytes.begin();
                    while((it=std::search(it,bytes.end(),needle.begin(),needle.end()))!=bytes.end()) {
                        std::cout<<"STR\t"<<label<<'\t'<<rel<<'\t'<<printable_run(bytes,std::size_t(it-bytes.begin()))<<'\n';
                        it+=needle.size();
                    }
                }
            } catch(const std::exception& error) {
                std::cout<<"FAIL\t"<<label<<'\t'<<rel<<'\t'<<error.what()<<'\n';
            }
        }
    }
}
