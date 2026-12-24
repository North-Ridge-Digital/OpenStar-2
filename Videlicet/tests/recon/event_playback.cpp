#include "videlicet/runtime.hpp"
#include "videlicet/event_section.hpp"
#include <iostream>
#include <cmath>
int main(int argc,char** argv) {
    try {
        if(argc!=2) return 2;
        const auto file=videlicet::peak::load(argv[1]);
        const auto source=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
        for(std::size_t d=0;d<source.timelines.size();++d) {
            const auto& director=source.timelines[d];
            const auto section=videlicet::runtime::named_event_section(director.events,"Start","End");
            if(!section || section->from>=section->to) continue;
            videlicet::runtime::Instance instance(source);instance.configure_playback(1.0/30);
            instance.show_director(d,0);instance.continue_director(d,0);
            for(unsigned frame=0;frame<300 && instance.playback(d).active();++frame) instance.tick(frame);
            if(instance.playback(d).active() || std::abs(instance.playback(d).pose_time()-section->from)>1e-6)
                throw std::runtime_error("initial playback missed the Start stop");
            std::cout<<director.name<<" initial-stop="<<instance.playback(d).pose_time();
            instance.continue_director(d,400);
            for(unsigned frame=400;frame<700 && instance.playback(d).active();++frame) instance.tick(frame);
            if(instance.playback(d).active() || std::abs(instance.playback(d).pose_time()-section->to)>1e-6)
                throw std::runtime_error("continue missed the End stop");
            std::cout<<" continued-stop="<<instance.playback(d).pose_time()<<'\n';
            instance.goto_director_section(d,"Start","End",800);
            for(unsigned frame=800;frame<1100 && instance.playback(d).active();++frame) instance.tick(frame);
            if(instance.playback(d).active() || std::abs(instance.playback(d).pose_time()-section->to)>1e-6)
                throw std::runtime_error("GOTO_TRIO missed the End stop");
            std::cout<<director.name<<" goto-stop="<<instance.playback(d).pose_time()<<'\n';
        }
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
