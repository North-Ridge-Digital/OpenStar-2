#include "videlicet/replay_scene.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
int main(int argc,char** argv) {
    try {
        if(argc!=3) throw std::invalid_argument("replay_scene <schemas> <scenes-root> < replay-plan");
        videlicet::datapool::Schemas schemas;
        for(const auto& file:std::filesystem::directory_iterator(argv[1])) if(file.path().extension()==".dp") {
            std::ifstream input(file.path());if(!input) throw std::runtime_error("cannot open schema");
            std::ostringstream text;text<<input.rdbuf();schemas.load(text.str());
        }
        if(!schemas.diagnostics().empty()) throw std::runtime_error("schema diagnostics present");
        const auto replay=videlicet::presentation::read_controller_replay(std::cin);
        for(std::size_t t=0;t<replay.targets.size();++t) {
            const auto file=videlicet::peak::load(std::filesystem::path(argv[2])/replay.targets[t].scene);
            videlicet::runtime::Instance instance(videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload)));
            videlicet::presentation::ReplayScene session(instance,schemas,replay,t,1.0/30);
            for(unsigned frame:{0,112,113,120,174,384,410,624,630,660,924,930,960,1224,1230,1260,1524,1560,1880,1944,1949}) {
                session.advance(frame);
                std::cout<<"frame="<<frame<<" commands="<<session.commands_applied()<<" started="<<session.started()<<'\n';
                for(std::size_t d=0;d<instance.directors().size();++d)
                    std::cout<<"  director="<<instance.directors()[d].name<<" time="<<instance.playback(d).pose_time()
                             <<" active="<<instance.playback(d).active()<<'\n';
                for(const auto& p:instance.source().function_plugins) if(p.container) {
                    if(p.name=="DataText") std::cout<<"  text="<<instance.text(*p.container)<<'\n';
                    if(p.name=="DataImage") std::cout<<"  image="<<instance.texture_image(*p.container)<<'\n';
                }
            }
            std::cout<<"scalar-writes="<<session.scalar_writes()<<" unsupported="<<session.data_session().unsupported_plugins().size()<<'\n';
        }
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
