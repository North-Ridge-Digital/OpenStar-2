#include "videlicet/runtime.hpp"
#include <iostream>
#include <cmath>
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc!=2) throw std::runtime_error("intro_scale <IntroPage.peak>");
        const auto file=peak::load(argv[1]);const auto scene=scene::read(file,peak::parse_tags(file.payload));
        runtime::Instance instance(scene);
        std::optional<std::size_t> panel;
        for(std::size_t i=0;i<scene.containers.size();++i) if(scene.containers[i].name=="BackColor") {
            if(panel) throw std::runtime_error("ambiguous BackColor");panel=i;
        }
        if(!panel || !instance.owners()[*panel]) throw std::runtime_error("missing panel/director");
        unsigned keys=0;for(const auto& c:scene.containers[*panel].channels) if(c.property==3) keys+=c.keys.size();
        if(keys!=4) throw std::runtime_error("expected four authored BackColor scale keys");
        for(double t:{0.0,0.333667,0.45,0.7,1.2,1.4}) {
            instance.seek_stage(t);const auto seek=instance.pose()[*panel].scaling.value();
            instance.configure_playback(1.0/30);instance.show_director(*instance.owners()[*panel],t);
            const auto show=instance.pose()[*panel].scaling.value();
            if(std::abs(seek.y-show.y)>1e-6) throw std::runtime_error("SHOW/seek scale mismatch");
            if((t==0 && show.y!=0) || (t==0.45 && !(show.y>0 && show.y<1)) || (t==0.7 && show.y!=1))
                throw std::runtime_error("collapsed/growing/full panel regression");
            std::cout<<"seconds="<<t<<" scale="<<show.x<<','<<show.y<<','<<show.z<<'\n';
        }
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
