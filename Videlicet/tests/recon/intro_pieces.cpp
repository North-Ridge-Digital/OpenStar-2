#include "videlicet/render.hpp"
#include "videlicet/presentation_timing.hpp"
#include <fstream>
#include <iostream>
// Maps which IntroPage container paints which screen region: renders
// single-piece diagnostic copies at one checkpoint. Not proposed behavior.
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc!=4) throw std::invalid_argument("intro_pieces <IntroPage.peak> <pool> <new-output-directory>");
        const std::filesystem::path output=argv[3];
        if(std::filesystem::exists(output)) throw std::runtime_error("output directory already exists");
        const auto file=peak::load(argv[1]);
        const auto source=scene::read(file,peak::parse_tags(file.payload));
        std::filesystem::create_directories(output);
        // Owners from the boundary trace: 9=BackColor 10=LOT8 Noggi(mask bar)
        // 11=logo image 3/4/5=Masks 17=HELLO 19=forecastLOC 22=WlcMsg.
        for(const std::string variant:{"only-backcolor","only-bar","only-logo","no-sources","all-color"}) {
            auto scene=source;
            for(std::size_t i=0;i<scene.containers.size();++i) {
                auto& c=scene.containers[i];
                if(variant=="only-backcolor") c.visible = i==9 || i==8 || i==7 || i==6 || i==1 || i==0;
                if(variant=="only-bar") {c.visible = i==10 || i==8 || i==7 || i==6 || i==1 || i==0; if(i==10) c.cache_source_active=false;}
                if(variant=="only-logo") {c.visible = i==11 || i==8 || i==7 || i==6 || i==1 || i==0; if(i==11) c.cache_target_active=false;}
                if(variant=="no-sources") for(auto& cc:scene.containers) cc.cache_source_active=false;
                if(variant=="all-color") {if(c.cache_source_active) {c.cache_source_active=false;c.visible=false;}}
            }
            runtime::Instance instance(scene);render::TemoImageSession temo(instance);
            const std::array pauses{presentation::Pause{33,45}};
            for(unsigned frame:{10,20}) {
                instance.seek_stage(double(frame)/30);instance.configure_playback(1.0/30);
                for(std::size_t d=0;d<instance.directors().size();++d) if(instance.directors()[d].name=="Default")
                    instance.show_director(d,presentation::pause_timeline_frame(frame,120,44,pauses)/30);
                if(!temo.update(argv[2]).empty()) throw std::runtime_error("temo update warned");
                render::FrameSelection selection;
                const auto result=render::frame(instance,argv[2],960,720,4.0/3.0,selection);
                render::save_png(output/(variant+"-"+std::to_string(frame)+".png"),result.image);
                std::cout<<variant<<" frame="<<frame<<" drawn="<<result.drawn<<" skipped="<<result.skipped<<'\n';
                for(const auto& warning:result.warnings) std::cerr<<variant<<" frame="<<frame<<" "<<warning<<'\n';
            }
        }
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
