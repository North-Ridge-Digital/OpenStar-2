#include "videlicet/render.hpp"
#include "videlicet/surface.hpp"
#include <iostream>
#include <stdexcept>
int main(int argc,char** argv) {
    try {
        if(argc!=3) return 2;
        using namespace videlicet;
        const auto sheet=render::decode_image(peak::load(std::filesystem::path(argv[1])/"IMAGE/domesticSD/icons/temo/SctTs.peak"));
        const auto tile=surface::tile_sheet(sheet.width,sheet.height,32,1,1);
        scene::Scene scene;scene.containers.resize(1);scene.roots={0};
        auto& c=scene.containers[0];c.geometry_kind=3;c.geometry_active=true;c.texture_active=true;
        c.texture_refs={"IMAGE*domesticSD/icons/temo/SctTs"};
        runtime::Instance instance(scene);
        const auto whole=render::frame(instance,argv[1],640,480);
        scene::Container::TextureState mapping;
        mapping.scale_x=tile.map_scale_x;mapping.scale_y=tile.map_scale_y;
        mapping.x=tile.map_x;mapping.y=tile.map_y;
        instance.set_image_size(0,unsigned(tile.width),unsigned(tile.height));
        instance.set_texture_mapping(0,mapping);
        const auto selected=render::frame(instance,argv[1],640,480);
        if(whole.drawn!=1 || selected.drawn!=1 || whole.skipped || selected.skipped)
            throw std::runtime_error("tile diagnostic needs a backend supporting the sheet texture");
        const auto visible_rows=[](const render::Image& image) {
            unsigned rows=0;
            for(unsigned y=0;y<image.height;++y) {
                bool visible=false;
                for(unsigned x=0;x<image.width;++x) {
                    const auto i=(std::size_t(y)*image.width+x)*4;
                    if(image.rgba[i]>30 || image.rgba[i+1]>30 || image.rgba[i+2]>30) visible=true;
                }
                rows+=visible;
            }
            return rows;
        };
        const auto before=visible_rows(whole.image),after=visible_rows(selected.image);
        if(after<40 || after<=before*4) throw std::runtime_error("tile geometry override did not restore icon height");
        render::save_png(argv[2],selected.image);
        std::cout<<"visible_rows="<<before<<" -> "<<after<<" driver="<<selected.driver<<"\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<"\n";return 1;}
}
