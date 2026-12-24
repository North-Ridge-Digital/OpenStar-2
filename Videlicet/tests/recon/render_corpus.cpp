#include <cmath>
#include "videlicet/cfg_data.hpp"
#include "videlicet/render.hpp"
#include "videlicet/cwm_basemap.hpp"
#include "videlicet/cmr_licence.hpp"
#include "videlicet/map_labels.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <set>

// Current-build coverage at a fixed pose, not original-engine visual parity.
// usage: render_corpus <corpus> <pool> <new output directory> [--png] [--video] [--maps <directory>] [--cfg <VIZ.cfg>] [--viz-licences <Viz Licenses> [--vizkey <id>]]
// --png also writes every frame to <output>/png/<scene path with / as __>.png, for
// pixel comparison of two builds (tests/recon/png_dir_diff.py style).
// --video renders as the engine's program output does (`videlicet render ... --video`):
// render::CameraTextureSession runs the dynamic-image capture passes (camera / scene
// textures such as the map scenes' SCENE panel) before the frame, with the SD unit's
// configuration (4:3, default key mode 4, VIZ.cfg preshaped_key = 1, 8 samples). Without
// it render::frame draws the plain scene and an embedded subscene is skipped.
// --maps applies the CWMClient basemaps and then the controller's on-load label passes
// (I2RoadLabelManager Cut/Place, I2DesignAutoLayout Place) as `videlicet render --maps` does.
int main(int argc,char** argv) {
    using namespace videlicet;
    if(argc<4) return 2;
    bool png=false,video=false;
    unsigned width=320,height=240;double aspect=4.0/3.0;  // --cfg <VIZ.cfg>: the unit's output aspect (HD 16:9 -> 320x180)
    std::vector<std::filesystem::path> maps;
    cmr::licence::Options licences;
    for(int i=4;i<argc;++i) {
        const std::string flag=argv[i];
        if(flag=="--png" && !png) png=true;
        else if(flag=="--video" && !video) video=true;
        else if(flag=="--maps" && i+1<argc && std::filesystem::is_directory(argv[i+1])) maps.emplace_back(argv[++i]);
        else if(flag=="--cfg" && i+1<argc) {
            cfg::Data data;
            if(!cfg::load(data,argv[++i])) {std::cerr<<"cannot read "<<argv[i]<<"\n";return 2;}
            aspect=data.VID_output_aspect;height=unsigned(std::lround(width/aspect));
        }
        else if(flag=="--viz-licences" && i+1<argc) licences.licences=argv[++i];
        else if(flag=="--vizkey" && i+1<argc) licences.vizkey=argv[++i];
        else return 2;
    }
    if(!licences.licences.empty()) cmr::licence::configure(licences);
    const std::filesystem::path corpus=argv[1],pool=argv[2],output=argv[3];
    if(!std::filesystem::create_directory(output)) {std::cerr<<"output directory must be new\n";return 2;}
    if(png) std::filesystem::create_directory(output/"png");
    std::ofstream frames(output/"frames.tsv"),warnings(output/"warnings.tsv"),errors(output/"errors.tsv");
    frames<<"scene\tdrawn\tskipped\tdriver\n";
    std::vector<std::filesystem::path> paths;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(corpus))
        if(entry.is_regular_file() && entry.path().extension()==".peak") paths.push_back(entry.path());
    std::sort(paths.begin(),paths.end());
    unsigned scenes=0,failed=0,partial=0,drawn=0,skipped=0;
    std::map<std::string,unsigned> counts;
    std::map<std::string,std::set<std::string>> affected;
    for(const auto& path:paths) {
        const auto name=std::filesystem::relative(path,corpus).generic_string();
        try {
            const auto file=peak::load(path);if(file.header.kind!="Peak_Scene") continue;
            runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));instance.seek_stage(1);
            std::vector<std::string> map_lines;
            if(!maps.empty()) {
                for(auto& line:render::apply_cwm_basemaps(instance,maps)) map_lines.push_back(std::move(line));
                render::MapLabelOptions options;
                options.pool=pool;options.map_directories=maps;options.output_width=int(width);options.output_height=int(height);options.output_aspect=aspect;
                try {
                    for(const auto& report:render::place_map_labels(instance,options))
                        for(const auto& line:report.diagnostics) map_lines.push_back("map labels: "+line);
                } catch(const std::exception& e) {map_lines.push_back(std::string("map labels: ")+e.what());}
            }
            render::Result result;
            if(video) {
                render::VideoConfiguration configuration{width,height,aspect,false,0,4u,true};
                configuration.samples=8;
                result=render::CameraTextureSession(instance,configuration).render(pool,width,height);
            } else result=render::frame(instance,pool,width,height);
            if(png) {
                auto file_name=name;
                for(std::size_t at;(at=file_name.find('/'))!=std::string::npos;) file_name.replace(at,1,"__");
                render::save_png(output/"png"/(file_name.substr(0,file_name.size()-5)+".png"),result.image);
            }
            ++scenes;partial+=result.skipped!=0;drawn+=result.drawn;skipped+=result.skipped;
            frames<<name<<'\t'<<result.drawn<<'\t'<<result.skipped<<'\t'<<result.driver<<'\n';frames.flush();
            for(const auto& line:map_lines) result.warnings.push_back(line);
            for(const auto& warning:result.warnings) {
                warnings<<name<<'\t'<<warning<<'\n';
                const auto separator=warning.find(": ");
                const auto reason=separator==std::string::npos?warning:warning.substr(separator+2);
                ++counts[reason];affected[reason].insert(name);
            }
            warnings.flush();std::cout<<"scene="<<scenes<<" skipped="<<result.skipped<<' '<<name<<std::endl;
        } catch(const std::exception& error) {
            ++failed;errors<<name<<'\t'<<error.what()<<'\n';errors.flush();
            std::cerr<<name<<": "<<error.what()<<std::endl;
        }
    }
    std::ofstream summary(output/"summary.txt");
    summary<<"scenes="<<scenes<<" failures="<<failed<<" scenes_with_skips="<<partial
           <<" drawn="<<drawn<<" skipped="<<skipped<<'\n';
    for(const auto& [reason,count]:counts)
        summary<<"instances="<<count<<" scenes="<<affected[reason].size()<<' '<<reason<<'\n';
    return failed || !frames || !warnings || !errors || !summary?1:0;
}
