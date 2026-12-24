#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include <filesystem>
#include <iostream>
// Structure dump for the map label-placement work: containers with saved
// transform/alpha/visibility and the label-placement plugins' parameters.
//   label_scene_dump <scene.peak> [plugin-name-filter ...]
namespace {
void print_parameters(const videlicet::scene::FunctionPlugin& plugin,const std::string& indent) {
    for(const auto& channel:plugin.parameter_channels) {std::cout<<indent<<"  [animated] "<<channel.name<<" keys="<<channel.channel.keys.size();for(const auto& k:channel.channel.keys) std::cout<<" ("<<k.time<<":"<<(k.value.empty()?0:k.value[0])<<")";std::cout<<char(10);}
    for(const auto& parameter:plugin.parameters) {
        std::cout<<indent<<"  "<<parameter.name<<"=";
        if(const auto* f=std::get_if<float>(&parameter.value)) std::cout<<*f;
        else if(const auto* u=std::get_if<std::uint32_t>(&parameter.value)) std::cout<<*u;
        else if(const auto* b=std::get_if<bool>(&parameter.value)) std::cout<<(*b?"true":"false");
        else if(const auto* s=std::get_if<std::string>(&parameter.value)) std::cout<<'"'<<*s<<'"';
        else std::cout<<"<unset>";
        std::cout<<'\n';
    }
}
}
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc<2) throw std::runtime_error("label_scene_dump <scene.peak>");
        const auto file=peak::load(std::filesystem::path(argv[1]));
        const auto source=scene::read(file,peak::parse_tags(file.payload));
        const auto dump=[&](auto&& self,std::size_t index,const std::string& path,int depth)->void {
            const auto& c=source.containers[index];
            const std::string indent(std::size_t(depth)*2,' ');
            std::cout<<indent<<'['<<index<<"] "<<path<<' '<<c.name<<" vis="<<c.visible<<" geom="<<c.geometry_active;
            if(c.transform.position) std::cout<<" pos=("<<c.transform.position->x<<','<<c.transform.position->y<<','<<c.transform.position->z<<')';
            if(c.transform.scaling) std::cout<<" scl=("<<c.transform.scaling->x<<','<<c.transform.scaling->y<<','<<c.transform.scaling->z<<')';
            if(c.transform.rotation) std::cout<<" rot=("<<c.transform.rotation->x<<','<<c.transform.rotation->y<<','<<c.transform.rotation->z<<')';
            if(c.transform.alpha) std::cout<<" alpha="<<*c.transform.alpha;
            if(c.alpha_active) std::cout<<" alphaActive";
            if(c.text_state) std::cout<<" text=\""<<c.text_state->text<<'"';
            if(getenv("LABEL_DUMP_GEOMETRY") && c.geometry_kind) {std::cout<<" kind="<<*c.geometry_kind;for(const auto& [k,v]:c.geometry_parameters) std::cout<<" "<<k<<"="<<v;for(const auto& [k,v]:c.geometry_strings) std::cout<<" "<<k<<"=\""<<v<<"\"";}
            std::cout<<'\n';
            for(std::size_t p=0;p<source.function_plugins.size();++p) {
                const auto& plugin=source.function_plugins[p];
                if(plugin.container!=index) continue;
                std::cout<<indent<<"  * plugin["<<p<<"] "<<plugin.name<<" active="<<int(plugin.stored_flag)<<'\n';
                for(int a=2;a<argc;++a) if(plugin.name==argv[a]) print_parameters(plugin,indent);
            }
            int n=0;
            for(const auto child:c.children) self(self,child,path+"/"+std::to_string(++n),depth+1);
        };
        int n=0;
        for(const auto root:source.roots) dump(dump,root,std::to_string(++n),0);
        std::cout<<"cameras="<<source.cameras.size()<<" default="<<source.default_camera<<'\n';
        for(std::size_t i=0;i<source.cameras.size();++i) {
            const auto& cam=source.cameras[i];
            std::cout<<"camera "<<i<<" pos=("<<cam.position.x<<','<<cam.position.y<<','<<cam.position.z<<") fovy="<<cam.fovy<<" pan="<<cam.pan<<" tilt="<<cam.tilt<<" proj="<<cam.projection<<'\n';
        }
        for(std::size_t p=0;p<source.function_plugins.size();++p) {
            const auto& plugin=source.function_plugins[p];
            if(plugin.container) continue;
            std::cout<<"scene plugin["<<p<<"] "<<plugin.name<<" active="<<int(plugin.stored_flag)<<" parameters="<<plugin.parameters.size()<<'\n';
            for(int a=2;a<argc;++a) if(plugin.name==argv[a]) print_parameters(plugin,"");
        }
        return 0;
    } catch(const std::exception& e) {std::cerr<<"label_scene_dump: "<<e.what()<<'\n';return 2;}
}
