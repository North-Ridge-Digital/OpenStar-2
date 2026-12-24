#include "videlicet/render.hpp"
#include <iostream>
int main(int argc,char** argv) {
    if(argc!=8 && argc!=9) {std::cerr<<"scene pool output.png video-width video-height video-aspect seconds [default-key-mode]\n";return 2;}
    try {
        const auto file=videlicet::peak::load(argv[1]);
        videlicet::runtime::Instance instance(videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload)));
        instance.seek_stage(std::stod(argv[7]));
        const auto& scene=instance.source();
        std::cout<<"key_mode="<<(scene.key_mode?std::to_string(*scene.key_mode):"configuration")
                 <<" background_animated="<<scene.background_animated<<" background=";
        for(auto c:scene.background) std::cout<<c<<',';
        std::cout<<'\n';
        videlicet::render::VideoConfiguration config{
            unsigned(std::stoul(argv[4])),unsigned(std::stoul(argv[5])),std::stod(argv[6]),false,0};
        if(argc==9) config.default_key_mode=unsigned(std::stoul(argv[8]));
        videlicet::render::CameraTextureSession session(instance,config);
        const auto result=session.render(argv[2],960,720);
        videlicet::render::save_png(argv[3],result.image);
        for(const auto& [owner,image]:session.resources().embedded_images) {
            auto path=std::filesystem::path(argv[3]);path.replace_extension("camera-"+std::to_string(owner)+".png");
            videlicet::render::save_png(path,image);
            std::cout<<"captured owner="<<owner<<" size="<<image.width<<'x'<<image.height<<'\n';
        }
        std::cout<<"drawn="<<result.drawn<<" skipped="<<result.skipped<<" driver="<<result.driver<<'\n';
        for(const auto& warning:result.warnings) std::cerr<<warning<<'\n';
    } catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
