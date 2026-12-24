#include "videlicet/render.hpp"
#include <iostream>
int main(int argc,char** argv) {
    try {
        if(argc!=3) return 2;
        const auto font=videlicet::render::decode_font(videlicet::peak::load(argv[1]));
        videlicet::render::PlainTextOptions options;
        const auto image=videlicet::render::font_preview(font,"Viz Engine 0123456789",options,3);
        videlicet::render::save_png(argv[2],image);
    } catch(const std::exception& e) {std::cerr<<e.what()<<"\n";return 1;}
}
