#include "videlicet/local_data_session.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>
// Read-only mounted-scene callback-chain regression, not a visual parity test.
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc!=3) throw std::invalid_argument("intro_selector <schemas> <IntroPage.peak>");
        datapool::Schemas schemas;
        for(const auto& file:std::filesystem::directory_iterator(argv[1])) if(file.path().extension()==".dp") {
            std::ifstream input(file.path());std::ostringstream text;text<<input.rdbuf();schemas.load(text.str());
        }
        const auto file=peak::load(argv[2]);
        runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));
        datapool::LocalDataSession session(instance,schemas,1.0/30);
        std::optional<std::size_t> owner,control;std::vector<std::size_t> children;
        for(const auto& p:instance.source().function_plugins) if(p.name=="DataSelector") {
            if(owner) throw std::runtime_error("ambiguous selector");
            owner=instance.source().containers.at(*p.container).parent;
            children=instance.source().containers.at(*p.container).children;
        }
        for(std::size_t i=0;i<instance.source().function_plugins.size();++i) {
            const auto& p=instance.source().function_plugins[i];
            if(p.name=="ControlDPObject" && p.container==owner) control=i;
        }
        if(!control || children.size()!=2) throw std::runtime_error("unexpected intro topology");
        for(const auto value:{" ","holiday-logo"," "}) {
            const bool holiday=std::string_view(value)!=" ";
            session.control_input(*control,"HolidayRGBLogoToday=\"\""+std::string(value)+"\"\";");
            if(instance.visible(children[0])==holiday || instance.visible(children[1])!=holiday)
                throw std::runtime_error("intro selector callback-chain mismatch");
            std::cout<<"holiday="<<holiday<<" ordinary="<<instance.visible(children[0])
                     <<" hero="<<instance.visible(children[1])<<'\n';
        }
        std::cout<<"selectors="<<session.selector_count()<<" unsupported="<<session.unsupported_plugins().size()<<'\n';
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
