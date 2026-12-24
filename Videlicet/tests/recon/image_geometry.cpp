#include "videlicet/scene.hpp"
#include <filesystem>
#include <iostream>
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    unsigned missing=0,embedded_count=0,dynamic_count=0;
    for(const auto& e:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(!e.is_regular_file() || e.path().extension()!=".peak") continue;
        const auto f=videlicet::peak::load(e.path());if(f.header.kind!="Peak_Scene") continue;
        const auto tags=videlicet::peak::parse_tags(f.payload);
        const auto s=videlicet::scene::read(f,tags);
        for(std::size_t i=0;i<s.containers.size();++i) {
            const auto& c=s.containers[i];
            if(c.geometry_kind!=3 || (!c.texture_refs.empty() && !c.texture_refs.front().empty())) continue;
            ++missing;embedded_count+=c.embedded_image.has_value();
            if(c.embedded_image) {
                if(const auto picture=videlicet::scene::read_dynamic_image(*c.embedded_image))
                    std::cout<<"picture type="<<picture->type<<" format="<<picture->format
                             <<" modes="<<picture->width_mode<<','<<picture->height_mode<<' ';
                for(const auto& n:c.embedded_image->nodes) if(n.group==7 && n.subtype==0x48) {++dynamic_count;break;}
                if(const auto dynamic=videlicet::scene::read_subscene_image(*c.embedded_image))
                    std::cout<<"dynamic type="<<dynamic->scene_type<<" viewer="<<dynamic->viewer<<" camera="<<dynamic->camera
                             <<" light="<<dynamic->light<<" update="<<dynamic->update_mode<<" visible="<<dynamic->always_visible<<" self="<<dynamic->draw_me
                             <<" crop="<<dynamic->crop_mode<<" size="<<dynamic->crop_width<<','<<dynamic->crop_height
                             <<" offset="<<dynamic->crop_x<<','<<dynamic->crop_y<<' ';
            }
            std::cout<<e.path()<<" node="<<i<<' '<<c.name<<" geometry_active="<<c.geometry_active<<" texture_active="<<c.texture_active;
            auto p=c.parent;
            while(p) {const auto& parent=s.containers[*p];std::cout<<" parent="<<*p<<':'<<parent.name;
                if(parent.texture_active) {for(const auto& ref:parent.texture_refs) std::cout<<" texture="<<ref;break;}
                p=parent.parent;
            }
            std::cout<<" functions=";for(const auto& plugin:s.function_plugins) if(plugin.container==i) std::cout<<plugin.name<<',';
            if(c.texture_load_order) {
                const auto visit=[&](auto&& self,std::size_t at)->void {
                    const auto& n=tags.nodes[at];
                    if(n.group==7) {
                        std::cout<<" image_tag="<<std::hex<<unsigned(n.subtype)<<std::dec<<":"<<n.raw.size();
                        if(n.subtype==0x4e) {std::cout<<":hex=";for(auto b:n.raw) std::cout<<std::hex<<unsigned(b)<<',';std::cout<<std::dec;}
                    }
                    for(auto child:n.children) self(self,child);
                };
                visit(visit,*c.texture_load_order);
            }
            std::cout<<'\n';
        }
    }
    std::cout<<"SUMMARY missing_references="<<missing<<" embedded_images="<<embedded_count
             <<" embedded_dynamic="<<dynamic_count<<" unbound="<<missing-embedded_count<<'\n';
}
