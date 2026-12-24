// ---- Project Azariel add-on (removable) -------------------------------------------------------------------------
// videlicet render-geom: one pooled group geometry (GEOM*<location>) rendered on its own, with alpha, as it sits in a
// host scene. The host scene supplies camera, placement and director time, and runs its offline DataPool session as
// `render-sequence` does (the session shows the data-bound panels; its Data3DObject issues GEOM SET). That GEOM SET
// on the host container is given <location> instead of the scene's sample value. Every container that is not on the
// path to the host is deactivated (re-asserted each frame, after the data session's field work).
// Project Azariel bakes Azul's Data3DObject weather animations into QuickTime movies for the IntelliStar 1 with it.
//
//   videlicet render-geom <host-scene.peak> <pool> <host-container-path> <GEOM*location> <new-output-dir>
//                         <frames> <fps> <width>x<height> [start-seconds]
//   AZARIEL_DATAPOOL_CONFIG=<dir>: DataPool *.dp schemas (as --datapool-config); default beside the pool
//   <GEOM*location> "-": no swap - the host container rendered alone as authored (RFxSmoke backdrops, map borders and
//                       roads, ribbons: effects renderd cannot draw, baked as stills or loops)
//   AZARIEL_RENDER_GEOM_NOHIDE=1: keep the whole host scene (debugging)
//   AZARIEL_RENDER_GEOM_BG=r,g,b: opaque frames over that background (for black/white difference matting)
//
// To remove: delete this file, the `src/azariel_render_geom.cpp` line in CMakeLists.txt and the two lines marked
// "Project Azariel" in src/main.cpp.
#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/render.hpp"
#include "videlicet/geometry_pool.hpp"
#include "videlicet/system_time.hpp"
#include "videlicet/viz_config.hpp"
#include "videlicet/scroller.hpp"
#include "videlicet/local_data_session.hpp"
#include "videlicet/datapool_registry.hpp"
#include "videlicet/director_trigger.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {

// "1/2/1": 1-based sibling positions from the scene roots (the XML export's x-path).
std::vector<std::size_t> resolve_path(const videlicet::scene::Scene& scene,const std::string& text) {
    std::vector<std::size_t> chain;
    const std::vector<std::size_t>* level=&scene.roots;
    std::stringstream parts(text);
    std::string part;
    while(std::getline(parts,part,'/')) {
        std::size_t used=0;
        const unsigned long position=std::stoul(part,&used);
        if(used!=part.size() || position<1 || position>level->size())
            throw std::invalid_argument("render-geom: container path "+text+" does not exist");
        chain.push_back((*level)[position-1]);
        level=&scene.containers.at(chain.back()).children;
    }
    if(chain.empty()) throw std::invalid_argument("render-geom: empty container path");
    return chain;
}

double number(const char* text,const char* what) {
    std::size_t used=0;
    const std::string input=text;
    const double value=std::stod(input,&used);
    if(used!=input.size() || !std::isfinite(value)) throw std::invalid_argument(std::string("render-geom: invalid ")+what);
    return value;
}

}  // namespace

int azariel_render_geom(int argc,char** argv) {
    namespace dp=videlicet::datapool;
    if(argc!=10 && argc!=11)
        throw std::invalid_argument("render-geom <host-scene.peak> <pool-directory> <host-container-path> <GEOM*location> "
                                    "<new-output-directory> <frames> <fps> <width>x<height> [start-seconds]");
    const std::filesystem::path pool=argv[3];
    const std::string path=argv[4],location=argv[5];
    const std::filesystem::path output=argv[6];
    const double count=number(argv[7],"frame count"),fps=number(argv[8],"frame rate");
    const double start=argc==11?number(argv[10],"start time"):0;
    const std::string size=argv[9];
    const auto x=size.find('x');
    if(x==std::string::npos) throw std::invalid_argument("render-geom: size must be <width>x<height>");
    const double width=number(size.substr(0,x).c_str(),"width"),height=number(size.substr(x+1).c_str(),"height");
    if(count<1 || count>100000 || count!=std::floor(count) || fps<=0 || fps>240 || start<0 ||
       width<1 || width>4096 || height<1 || height>4096 || width!=std::floor(width) || height!=std::floor(height))
        throw std::invalid_argument("render-geom: invalid frame count, rate, start time or size");

    const auto file=videlicet::peak::load(std::filesystem::path(argv[2]));
    auto scene=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
    // AZARIEL_RENDER_GEOM_BG=r,g,b (0..1): an opaque frame over that background instead of the kept framebuffer alpha.
    // The framebuffer alpha of GL blending is not the picture's coverage (colour arrives multiplied by it, alpha is
    // blended too), so Azariel renders twice, over black and over white, and recovers coverage and colour from the
    // difference (classic difference matting).
    std::optional<std::array<float,4>> matte_background;
    if(const char* bg=std::getenv("AZARIEL_RENDER_GEOM_BG")) {
        std::array<float,4> c{0,0,0,1};
        std::stringstream parts(bg);
        std::string part;
        for(int i=0;i<3 && std::getline(parts,part,',');++i) c[i]=float(number(part.c_str(),"background"));
        matte_background=c;
        scene.background=c;
        scene.background_image_active=false;
        scene.key_mode=0u;                  // the frame clears to the scene background (render_dynamic composite)
    }
    videlicet::runtime::Instance instance(std::move(scene));
    const auto chain=resolve_path(instance.source(),path);
    const auto host=chain.back();
    std::cout<<"host container: "<<instance.source().containers.at(host).name<<'\n';
    // Kept subtrees stay whole; their ancestors stay on; every other container is switched off.
    // AZARIEL_RENDER_GEOM_KEEP=<path>[;<path>...]: the subtrees to keep (the icon's frame and the masks it is drawn
    // through, e.g. 36Hr wx1_stuff: wxMask, wxMask, put_WX_here/wx1; 36hrAnimated SkyIconGroup plus BackNoggi);
    // default: the host itself.
    std::set<std::size_t> kept_roots,on_path;
    {
        std::vector<std::vector<std::size_t>> keeps;
        if(const char* keep=std::getenv("AZARIEL_RENDER_GEOM_KEEP")) {
            std::stringstream list(keep);
            std::string item;
            while(std::getline(list,item,';')) if(!item.empty()) keeps.push_back(resolve_path(instance.source(),item));
        }
        if(keeps.empty()) keeps.push_back(chain);
        keeps.push_back(chain);            // the host's own branch is always on
        for(const auto& k:keeps) {
            for(std::size_t i=0;i+1<k.size();++i) on_path.insert(k[i]);
        }
        for(const auto& k:keeps) if(!on_path.count(k.back())) kept_roots.insert(k.back());
        // a keep that is an ancestor of another keep keeps its whole subtree
        for(const auto& k:keeps) if(on_path.count(k.back()) && k.back()!=host) kept_roots.insert(k.back());
    }
    std::vector<std::size_t> hidden;
    if(std::getenv("AZARIEL_RENDER_GEOM_NOHIDE")==nullptr) {
        const auto walk=[&](const auto& self,const std::vector<std::size_t>& level)->void {
            for(const auto c:level) {
                if(kept_roots.count(c)) continue;
                if(on_path.count(c)) self(self,instance.source().containers.at(c).children);
                else hidden.push_back(c);
            }
        };
        walk(walk,instance.source().roots);
    }
    const auto apply_hiding=[&]{for(const auto c:hidden) instance.set_visible(c,false);};
    apply_hiding();

    // The scene's offline DataPool session (as main.cpp OfflineScene): schemas beside the pool unless overridden.
    std::set<std::string> warned;
    const auto warn=[&](const std::string& message) {if(warned.insert(message).second) std::cerr<<message<<'\n';};
    const double field_rate=60000.0/1001.0;
    videlicet::runtime::GeometryPool geometries(pool);
    for(const auto& line:videlicet::runtime::apply_pool_geometry_references(instance,geometries)) warn("WARNING GEOM "+line);
    videlicet::runtime::DirectorCommandContext directors(instance);
    dp::Schemas schemas;
    {
        const char* configured=std::getenv("AZARIEL_DATAPOOL_CONFIG");
        const std::filesystem::path directory=configured?std::filesystem::path(configured):pool.parent_path();
        std::error_code error;
        for(const auto& entry:std::filesystem::directory_iterator(directory,error)) {
            if(!dp::is_type_file(entry.path())) continue;
            std::ifstream in(entry.path(),std::ios::binary);std::ostringstream text;text<<in.rdbuf();  // readTypesTable 1000AB60: _open(_O_BINARY), CR kept
            schemas.load(text.str());
        }
    }
    auto registry=std::make_shared<dp::PoolRegistry>(false,schemas);
    bool swapped=false;
    std::unique_ptr<dp::LocalDataSession> data;
    try {
        data=std::make_unique<dp::LocalDataSession>(instance,dp::Schemas{},1.0/field_rate,true,
            [&](const videlicet::runtime::DirectorTriggerRequest& r) {directors.dispatch(r);},
            nullptr,dp::PoolSelection{registry,-1});
        data->set_container_command([&](std::size_t container,const std::string& command) {
            if(!command.starts_with("GEOM SET ")) return;
            // The host's Data3DObject gets the requested location; any other GEOM SET runs as the scene asks.
            const std::string target=container==host && location!="-"?location:command.substr(9);
            const auto error=videlicet::runtime::set_container_geometry(instance,geometries,container,target);
            if(!error.empty()) warn("GEOM SET "+target+": "+error);
            else if(container==host) swapped=true;
        });
        data->register_new_plugins();
    } catch(const std::exception& e) {
        warn(std::string("WARNING DataPool session: ")+e.what());
    }
    std::uint64_t fields=0;

    // Broadcast geometry, program alpha kept (the framebuffer's accumulated alpha, as --key-output framebuffer);
    // 4:3 display aspect (SD broadcast); preshaped_key from VIZ.cfg beside the pool, as render / render-sequence.
    std::optional<bool> preshaped;
    if(const auto value=videlicet::runtime::viz_cfg_value(pool.parent_path(),"preshaped_key"); value && (*value=="0" || *value=="1"))
        preshaped=*value=="1";
    videlicet::render::VideoConfiguration video{unsigned(width),unsigned(height),4.0/3.0,false,0,0u,preshaped};
    video.samples=8;
    video.main_keep_alpha=!matte_background;
    videlicet::render::CameraTextureSession session(instance,video);
    if(std::filesystem::exists(output) || !std::filesystem::create_directories(output))
        throw std::runtime_error("render-geom: output must be a new directory");
    const unsigned frames=static_cast<unsigned>(count);
    for(unsigned frame=0;frame<frames;++frame) {
        const double time=start+double(frame)/fps;
        instance.seek_stage(time);
        // One engine field each up to this time (render-sequence: OfflineScene::run_until).
        const auto target=videlicet::runtime::scroller::fields_at(time,field_rate);
        for(;fields<target;++fields) if(data) {
            directors.set_retrace(static_cast<std::uint32_t>(fields+1));
            try {data->per_frame();} catch(const std::exception& e) {warn(std::string("DataPool: ")+e.what());}
        }
        if(!swapped && location!="-") {
            // No data-driven GEOM SET reached the host (no binding for it in these schemas): set it directly.
            if(const auto error=videlicet::runtime::set_container_geometry(instance,geometries,host,location);!error.empty())
                throw std::runtime_error("render-geom: "+location+": "+error);
            swapped=true;
            warn("render-geom: the host's Data3DObject issued no GEOM SET; set directly");
            instance.seek_stage(time);
        }
        apply_hiding();
        videlicet::runtime::update_system_time(instance);
        const auto result=session.render(pool,video.width,video.height);
        std::ostringstream name;name<<"frame_"<<std::setw(6)<<std::setfill('0')<<frame<<".png";
        videlicet::render::save_png(output/name.str(),result.image);
        for(const auto& warning:result.warnings) warn(warning);
        if(frame==0) std::cout<<"frame 0: drawn="<<result.drawn<<" skipped="<<result.skipped<<'\n';
    }
    std::cout<<"render-geom complete: "<<location<<" on "<<path<<", "<<frames<<" frames at "<<fps<<" fps\n";
    return 0;
}
// ---- end Project Azariel add-on ------------------------------------------------------------------------------------
