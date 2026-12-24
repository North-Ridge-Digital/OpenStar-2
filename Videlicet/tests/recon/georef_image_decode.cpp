#include "videlicet/render.hpp"
#include <iostream>
int main(int argc,char** argv) {try {
    using namespace videlicet;
    for(int i=1;i<argc;++i) {
        const auto file=peak::load(argv[i]);const auto image=render::decode_image(file);
        if(!image.georeference) throw std::runtime_error("expected image georeference");
        std::cout<<argv[i]<<" size="<<image.width<<'x'<<image.height
            <<" type="<<image.georeference->type<<" nodes="<<image.georeference->serialized.nodes.size()<<'\n';
    }
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
