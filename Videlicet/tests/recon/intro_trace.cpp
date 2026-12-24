#include "videlicet/render.hpp"
#include "videlicet/presentation_timing.hpp"
#include <iostream>
#include <iomanip>
// Mounted IntroPage/captured 120-frame slot diagnostic. No authored-file writes.
// Matches lot8_record's stage seek + mapped Default + persistent Temo update.
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc!=3) throw std::invalid_argument("intro_trace <IntroPage.peak> <pool>");
        const auto file=peak::load(argv[1]);
        const auto source=scene::read(file,peak::parse_tags(file.payload));
        runtime::Instance instance(source);render::TemoImageSession temo(instance);
        std::cout<<std::setprecision(8)<<"scene-mask-invert="<<source.mask_invert<<'\n';
        for(std::size_t i=0;i<source.containers.size();++i) {
            const auto& c=source.containers[i];
            std::cout<<"NODE "<<i<<" name="<<std::quoted(c.name)<<" parent=";
            if(c.parent) std::cout<<*c.parent;else std::cout<<'-';
            std::cout<<" director=";
            if(instance.owners()[i]) std::cout<<instance.directors()[*instance.owners()[i]].name;else std::cout<<'-';
            std::cout<<" visible="<<c.visible<<" geometry-active="<<c.geometry_active
                     <<" geometry="<<c.geometry_kind.value_or(0)<<" plugins=";
            for(const auto& name:c.plugin_names) std::cout<<name<<',';
            std::cout<<" source="<<c.cache_source_active<<':'<<c.cache_source_layer.value_or(0)
                     <<" target="<<c.cache_target_active<<':'<<c.cache_target_layer.value_or(0)
                     <<" window="<<c.window_mask_active<<" alpha-active="<<c.alpha_active<<'\n';
        }
        const std::array pauses{presentation::Pause{33,45}};
        for(unsigned frame:{0,10,20,30,33,60,109,113,119}) {
            instance.seek_stage(double(frame)/30);instance.configure_playback(1.0/30);
            const double mapped=presentation::pause_timeline_frame(frame,120,44,pauses)/30;
            bool found=false;
            for(std::size_t d=0;d<instance.directors().size();++d) if(instance.directors()[d].name=="Default") {
                instance.show_director(d,mapped);found=true;
            }
            if(!found) throw std::runtime_error("missing Default director");
            for(const auto& warning:temo.update(argv[2])) std::cout<<"WARNING "<<warning<<'\n';
            std::cout<<"FRAME "<<frame<<" Default="<<mapped<<'\n';
            for(std::size_t i=0;i<source.containers.size();++i) {
                const auto& pose=instance.pose()[i];
                const auto position=pose.position.value_or(scene::Vec3{});
                const auto scale=pose.scaling.value_or(scene::Vec3{1,1,1});
                const auto rotation=pose.rotation.value_or(scene::Vec3{});
                const auto center=pose.center.value_or(scene::Vec3{});
                std::cout<<"POSE "<<i<<" position="<<position.x<<','<<position.y<<','<<position.z
                         <<" scale="<<scale.x<<','<<scale.y<<','<<scale.z
                         <<" rotation="<<rotation.x<<','<<rotation.y<<','<<rotation.z
                         <<" center="<<center.x<<','<<center.y<<','<<center.z<<" alpha="<<pose.alpha.value_or(1);
                for(const auto& [name,value]:instance.geometry_parameters(i))
                    if(name=="width" || name=="height") std::cout<<' '<<name<<'='<<value;
                if(const auto size=instance.image_size(i)) std::cout<<" image-size="<<(*size)[0]<<','<<(*size)[1];
                if(const auto mapping=instance.texture_mapping(i))
                    std::cout<<" mapping="<<mapping->x<<','<<mapping->y<<" zoom="<<mapping->scale_x<<','<<mapping->scale_y;
                if(const auto& mask=instance.window_mask(i)) std::cout<<" window="<<mask->x<<','<<mask->y<<','<<mask->width<<','<<mask->height
                    <<" tracking="<<mask->tracking<<':'<<std::quoted(mask->track_container);
                std::cout<<'\n';
            }
            for(std::size_t i=0;i<source.function_plugins.size();++i) if(source.function_plugins[i].name=="Temo")
                std::cout<<"TEMO "<<i<<" owner="<<source.function_plugins[i].container.value_or(0)
                         <<" tile="<<instance.function_integer(i,"show_tile").value_or(-1)<<'\n';
        }
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
