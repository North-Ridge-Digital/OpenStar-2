// LOT8 Back / BackAMHQ blurred panel (docs/MAGNIFY.md "The Back panel"): the panel the saved
// ScenePreview shows is the pose of the scene's timed "Pause" stop (PLAYBACK_EVIDENCE.md), where
// both window masks still hold their stored rectangles; the masks collapse the panel only after
// the pause. At that pose ImageLink + Magnify + the window/stencil masks must reproduce the preview.
// Arguments: <SD scene tree> <SD pool>; exits 77 when either is not mounted.
#include "videlicet/cmr.hpp"
#include "videlicet/image_link.hpp"
#include "videlicet/magnify.hpp"
#include "videlicet/render.hpp"
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

using namespace videlicet;

namespace {
void require(bool ok,const std::string& message) {if(!ok) throw std::runtime_error(message);}

struct Case {
    const char* scene;
    // Stored WindowMask rectangles (x,y,width,height) and, for animated masks, the
    // last key of each 2621..2624 lane (the state after the pause has run out).
    struct Mask {const char* container;std::array<float,4> stored,after;};
    std::vector<Mask> masks;
};

struct Stats {double all=0,panel=0;};
// Mean absolute RGB difference against the preview; panel = the DARK-MODULE / blur-mask
// window (x 7..93.2 %, y 20.6..75.3 % of 720x480), inset by four pixels.
Stats compare(const render::Image& image,const std::vector<std::uint8_t>& bgra) {
    require(image.width==720 && image.height==480 && image.rgba.size()==720u*480*4,"unexpected frame size");
    Stats s;double panel_n=0;
    for(unsigned y=0;y<480;++y) for(unsigned x=0;x<720;++x) {
        const auto* a=&image.rgba[(std::size_t(y)*720+x)*4];
        const auto* b=&bgra[(std::size_t(y)*720+x)*4];
        const double d=(std::abs(a[0]-b[2])+std::abs(a[1]-b[1])+std::abs(a[2]-b[0]))/3.0;
        s.all+=d;
        if(x>=54 && x<665 && y>=104 && y<358) {s.panel+=d;++panel_n;}
    }
    s.all/=720.0*480;s.panel/=panel_n;
    return s;
}

enum class Variant {held,held_sharp,after_pause};
Stats render_variant(const std::filesystem::path& path,const std::filesystem::path& pool,const std::vector<std::uint8_t>& preview,Variant variant) {
    const auto file=peak::load(path);
    runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));
    const auto& events=instance.source().timelines.at(0).events;
    require(events.size()==1 && events[0].name=="Pause","expected one Pause event");
    // The pose after the pause: the end of the director (Back's masks have collapsed by then).
    instance.seek_stage(variant==Variant::after_pause?1.2:events[0].time);
    // One engine field of the function plugins in plugin order (ImageLink before Magnify here).
    for(const auto plugin:runtime::image_link::plugins(instance)) runtime::image_link::Session(instance,plugin).field();
    const auto magnifiers=runtime::magnify::plugins(instance);
    require(magnifiers.size()==1,"expected one Magnify");
    runtime::magnify::Session(instance,magnifiers[0]).field();
    if(variant==Variant::held_sharp) {
        // Mutation: the texture resolution ("Blur 40") left at full resolution.
        const auto child=*instance.source().function_plugins[magnifiers[0]].container;
        auto mapping=*instance.texture_mapping(child);
        require(std::abs(mapping.resolution-0.4f)<1e-6f,"Magnify did not set resolution 0.4");
        mapping.resolution=1.0f;
        instance.set_texture_mapping(child,mapping);
    }
    return compare(render::frame(instance,pool,720,480,4.0/3.0).image,preview);
}

void check(const Case& c,const std::filesystem::path& scenes,const std::filesystem::path& pool) {
    const auto dir=scenes/"domesticSD/Enhanced/LOT8"/c.scene;
    const auto path=dir/(std::string(c.scene)+".peak");
    const auto file=peak::load(path);
    const auto source=scene::read(file,peak::parse_tags(file.payload));
    const auto& event=source.timelines.at(0).events.at(0);
    require(event.name=="Pause" && event.value==3 && event.pause_length==5.0f,std::string(c.scene)+": expected a 5 s timed Pause");
    auto container=[&](const char* name) {
        for(std::size_t i=0;i<source.containers.size();++i) if(source.containers[i].name==name) return i;
        throw std::runtime_error(std::string("no container ")+name);
    };
    auto mask_is=[&](const runtime::Instance& in,const Case::Mask& m,const std::array<float,4>& r,const char* when) {
        const auto& mask=in.window_mask(container(m.container));
        require(mask.has_value(),std::string(c.scene)+": no mask on "+m.container);
        const std::array<float,4> got{mask->x,mask->y,mask->width,mask->height};
        for(int k=0;k<4;++k) require(std::abs(got[k]-r[k])<1e-4f,std::string(c.scene)+" "+m.container+" "+when+": mask "+std::to_string(got[k])+" != "+std::to_string(r[k]));
    };

    // Playback at the field rate: the director runs into the Pause, holds it for its
    // length, then plays the collapse of the masks.
    runtime::Instance in(source);
    in.configure_playback(1001.0/60000.0);
    in.show_director(0,0);in.continue_director(0,0);
    std::uint32_t held_fields=0,first_hold=0;
    std::uint32_t f=1;
    for(;f<2000 && in.playback(0).active();++f) {
        in.tick(f);
        if(std::abs(in.playback(0).pose_time()-event.time)<1e-6) {
            if(!held_fields) first_hold=f;
            ++held_fields;
            for(const auto& m:c.masks) mask_is(in,m,m.stored,"during the pause");
        }
    }
    require(!in.playback(0).active(),std::string(c.scene)+": playback did not end");
    // 5 s at 59.94 fields/s, give or take the fields that straddle the stop.
    require(held_fields>=298 && held_fields<=302,std::string(c.scene)+": held "+std::to_string(held_fields)+" fields at the Pause");
    require(std::abs(double(first_hold)-std::ceil(event.time*60000.0/1001.0))<=1.0,std::string(c.scene)+": reached the Pause at field "+std::to_string(first_hold));
    for(const auto& m:c.masks) mask_is(in,m,m.after,"after the pause");

    // The held pose against the saved preview (I2SceneExport grabs at PLUGIN_SAVE).
    std::ifstream jpeg(dir/(std::string(c.scene)+"_ScenePreview.jpg"),std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(jpeg),{}};
    std::vector<std::uint8_t> preview;
    require(cmr::detail::decode_jpeg_bgra(bytes,720,480,preview),std::string(c.scene)+": cannot decode the preview");
    const auto held=render_variant(path,pool,preview,Variant::held);
    const auto sharp=render_variant(path,pool,preview,Variant::held_sharp);
    const auto after=render_variant(path,pool,preview,Variant::after_pause);
    std::cout<<c.scene<<": pause "<<event.time<<" s held "<<held_fields<<" fields; preview MAD all "<<held.all<<" panel "<<held.panel
             <<"; unblurred panel "<<sharp.panel<<"; 1.2 s pose all "<<after.all<<" panel "<<after.panel<<"\n";
    require(held.all<1.0 && held.panel<1.0,std::string(c.scene)+": held pose differs from the preview");
    require(sharp.panel>held.panel+1.0,std::string(c.scene)+": the panel check does not see the blur");
    // Back's masks collapse the panel after the pause (the frame the corpus sweep samples at 1 s).
    if(std::string(c.scene)=="Back") require(after.all>5.0,"Back: the post-pause pose matches the preview");
}
}

int main(int argc,char** argv) {
    try {
        if(argc!=3) {std::cerr<<"usage: back_panel_tests <SD scene tree> <SD pool>\n";return 2;}
        const std::filesystem::path scenes=argv[1],pool=argv[2];
        if(!std::filesystem::exists(scenes/"domesticSD/Enhanced/LOT8/Back/Back.peak") || !std::filesystem::exists(pool)) {
            std::cout<<"SD scenes or pool not mounted; skipped\n";return 77;
        }
        check({"Back",{{"blur-mask",{6.9f,20.6f,100,54.7f},{47.1f,45.6f,0,0}},
                       {"DARK-MODULE",{7,20.6f,86.2f,54.7f},{0,0,100,100}}}},scenes,pool);
        check({"BackAMHQ",{{"blur-mask",{6.9f,20.6f,100,100},{6.9f,20.6f,100,100}},
                           {"DARK-Module",{6.9f,20.6f,100,81.7f},{6.9f,20.6f,100,81.7f}}}},scenes,pool);
        std::cout<<"back_panel: ok\n";
    } catch(const std::exception& e) {std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
