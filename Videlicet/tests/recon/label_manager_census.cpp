#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include <filesystem>
#include <iostream>
#include <set>
#include <string>
// Census of the scenes that carry a LabelManager function: its saved parameters and which label
// producers share the scene (docs/LABELMANAGER_MODES_EVIDENCE.md).
//   label_manager_census <scene-root> [...]
namespace {
std::string value_text(const videlicet::scene::PluginParameter& parameter) {
    if(const auto* f=std::get_if<float>(&parameter.value)) return std::to_string(*f);
    if(const auto* u=std::get_if<std::uint32_t>(&parameter.value)) return std::to_string(*u);
    if(const auto* b=std::get_if<bool>(&parameter.value)) return *b?"true":"false";
    if(const auto* s=std::get_if<std::string>(&parameter.value)) return '"'+*s+'"';
    return "<unset>";
}
}
int main(int argc,char** argv) {
    using namespace videlicet;
    std::size_t scenes=0,with=0;
    for(int a=1;a<argc;++a) {
        std::error_code ec;
        for(std::filesystem::recursive_directory_iterator it(argv[a],std::filesystem::directory_options::skip_permission_denied,ec),end;!ec && it!=end;it.increment(ec)) {
            if(!it->is_regular_file() || it->path().extension()!=".peak") continue;
            ++scenes;
            try {
                const auto file=peak::load(it->path());
                const auto source=scene::read(file,peak::parse_tags(file.payload));
                std::set<std::string> names;
                bool has=false;
                for(const auto& plugin:source.function_plugins) {names.insert(plugin.name);has=has||plugin.name=="LabelManager";}
                if(!has) continue;
                ++with;
                std::cout<<it->path().string()<<'\n';
                {
                    std::size_t layouts=0,managers=0;
                    std::string focus;
                    for(const auto& plugin:source.function_plugins) {
                        if(plugin.name=="I2DesignAutoLayout") ++layouts;
                        if(plugin.name=="I2RoadLabelManager") ++managers;
                        if(plugin.name=="FocusOnMap") focus+=" FocusOnMap(flag="+std::to_string(int(plugin.stored_flag))+")";
                    }
                    std::cout<<"  layouts="<<layouts<<" roadManagers="<<managers<<focus<<'\n';
                }
                std::cout<<"  producers:";
                for(const char* name:{"FocusOnMap","Navigator","I2DesignAutoLayout","I2RoadLabelManager","I2DataPointDesign","2DLabel","LabelIt","3DMapSetting"})
                    if(names.count(name)) std::cout<<' '<<name;
                std::cout<<'\n';
                for(const auto& plugin:source.function_plugins) {
                    if(plugin.name!="LabelManager") continue;
                    std::cout<<"  LabelManager owner="<<(plugin.container?std::to_string(*plugin.container):"scene")<<" active="<<int(plugin.stored_flag);
                    for(const auto& parameter:plugin.parameters)
                        if(parameter.name=="EnableOverlay" || parameter.name=="algorithm" || parameter.name=="ScreenCullingMode" || parameter.name=="MapCullingMode" ||
                           parameter.name=="AlphaTime" || parameter.name=="EnableAutoLabels" || parameter.name=="CmrSizeUnits")
                            std::cout<<' '<<parameter.name<<'='<<value_text(parameter);
                    std::cout<<" parameters="<<plugin.parameters.size()<<'\n';
                }
            } catch(const std::exception& e) {std::cout<<"  failed "<<it->path().string()<<": "<<e.what()<<'\n';}
        }
    }
    std::cout<<"scenes="<<scenes<<" with LabelManager="<<with<<'\n';
}
