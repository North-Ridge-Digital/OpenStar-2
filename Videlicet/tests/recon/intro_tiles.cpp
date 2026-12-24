#include "videlicet/render.hpp"
#include <fstream>
#include <iostream>
// Decode authored artwork and render each tile without scene masks/transforms.
// This is an isolation probe, not an original-engine reference capture.
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc!=4) throw std::invalid_argument("intro_tiles <IntroPage.peak> <pool> <new-output-directory>");
        const std::filesystem::path output=argv[3];
        if(std::filesystem::exists(output)) throw std::runtime_error("output already exists");
        const auto file=peak::load(argv[1]);
        const auto source=scene::read(file,peak::parse_tags(file.payload));
        const auto plugin=std::find_if(source.function_plugins.begin(),source.function_plugins.end(),
            [&](const auto& p){return p.name=="Temo" && p.container && source.containers[*p.container].name=="LOT8s-Logo-Intro";});
        if(plugin==source.function_plugins.end()) throw std::runtime_error("ordinary logo Temo not found");
        runtime::Instance original(source);
        const auto reference=original.texture_image(*plugin->container);
        if(!reference.starts_with("IMAGE*")) throw std::runtime_error("expected pool image");
        const auto sheet=render::decode_image(peak::load(std::filesystem::path(argv[2])/"IMAGE"/(reference.substr(6)+".peak")));
        std::filesystem::create_directories(output);
        render::save_png(output/"authored-sheet.png",sheet);
        // ALPHA artwork is white RGB with holes; a white viewer background
        // conceals it. Export coverage as grayscale without changing the source.
        auto coverage=sheet;
        for(std::size_t i=0;i<coverage.rgba.size();i+=4) {
            const auto alpha=coverage.rgba[i+3];
            coverage.rgba[i]=coverage.rgba[i+1]=coverage.rgba[i+2]=alpha;coverage.rgba[i+3]=255;
        }
        // Decoded pool texels use OpenGL bottom-up rows; PNG diagnostics do not.
        const auto row_bytes=std::size_t(coverage.width)*4;
        for(unsigned y=0;y<coverage.height/2;++y)
            std::swap_ranges(coverage.rgba.begin()+y*row_bytes,coverage.rgba.begin()+(y+1)*row_bytes,
                coverage.rgba.begin()+(coverage.height-1-y)*row_bytes);
        render::save_png(output/"authored-alpha.png",coverage);
        std::ofstream report(output/"tiles.tsv");
        report<<"reference="<<reference<<" width="<<sheet.width<<" height="<<sheet.height<<" format="<<sheet.source_format<<'\n';
        report<<"tile\twidth\theight\tmap_x\tmap_y\tdrawn\tskipped\n";
        render::Image contact;contact.width=960;contact.height=900;contact.rgba.resize(960*900*4);
        for(unsigned tile=1;tile<=20;++tile) {
            scene::Scene isolated;isolated.containers.resize(1);isolated.roots={0};
            auto& node=isolated.containers[0];node.geometry_kind=3;node.geometry_active=true;
            node.texture_active=true;node.texture_refs={reference};
            node.texture_state=source.containers[*plugin->container].texture_state;
            node.transform.scaling=scene::Vec3{4,4,4};
            auto p=*plugin;p.container=0;p.parameter_channels.clear();
            for(auto& param:p.parameters) if(param.name=="show_tile") param.value=tile;
            isolated.function_plugins={p};
            runtime::Instance instance(isolated);render::TemoImageSession temo(instance);
            if(!temo.update(argv[2]).empty()) throw std::runtime_error("Temo update failed");
            const auto image=render::frame(instance,argv[2],240,180,4.0/3.0);
            if(image.skipped || image.drawn!=1) throw std::runtime_error("tile draw failed");
            const auto size=instance.image_size(0).value();const auto mapping=instance.texture_mapping(0).value();
            report<<tile<<'\t'<<size[0]<<'\t'<<size[1]<<'\t'<<mapping.x<<'\t'<<mapping.y<<'\t'<<image.drawn<<'\t'<<image.skipped<<'\n';
            for(unsigned y=0;y<180;++y) {
                const auto dest=((tile-1)/4*180+y)*960+(tile-1)%4*240;
                std::copy_n(image.image.rgba.begin()+y*240*4,240*4,contact.rgba.begin()+dest*4);
            }
        }
        render::save_png(output/"rendered-tiles.png",contact);
        if(!report) throw std::runtime_error("report write failed");
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
