#include "videlicet/render.hpp"
#include "videlicet/presentation_timing.hpp"
#include <fstream>
#include <iostream>
// Controlled diagnostic changes live only in copied scenes. These images are
// NOT proposed fixes: mask sources stay non-color geometry in every variant.
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc!=4) throw std::invalid_argument("intro_controls <IntroPage.peak> <pool> <new-output-directory>");
        const std::filesystem::path output=argv[3];
        if(std::filesystem::exists(output)) throw std::runtime_error("output directory already exists");
        const auto file=peak::load(argv[1]);
        const auto source=scene::read(file,peak::parse_tags(file.payload));
        std::filesystem::create_directories(output);std::ofstream report(output/"report.tsv");
        report<<"frame\tvariant\tchanged_rgb_pixels\tdrawn\tskipped\n";
        std::ofstream submissions(output/"submissions.txt");
        const std::array pauses{presentation::Pause{33,45}};
        std::map<unsigned,render::Image> baseline;
        for(const std::string variant:{"authored","no-stencil-targets","no-window-clipping","ordinary-logo-only","holiday-hero-only"}) {
            auto scene=source;
            if(variant=="ordinary-logo-only" || variant=="holiday-hero-only") {
                unsigned selectors=0;
                for(const auto& plugin:scene.function_plugins) if(plugin.name=="DataSelector" && plugin.container) {
                    const auto& children=scene.containers[*plugin.container].children;
                    if(children.size()!=2) throw std::runtime_error("expected two IntroPage selector branches");
                    for(std::size_t i=0;i<children.size();++i)
                        scene.containers[children[i]].visible=i==(variant=="ordinary-logo-only"?0u:1u);
                    ++selectors;
                }
                if(selectors!=1) throw std::runtime_error("expected one IntroPage selector");
            }
            for(auto& c:scene.containers) {
                if(variant=="no-stencil-targets") c.cache_target_active=false;
                if(variant=="no-window-clipping") c.window_mask_active=false;
            }
            runtime::Instance instance(scene);render::TemoImageSession temo(instance);
            for(unsigned frame:{10,20,30,60,113}) {
                instance.seek_stage(double(frame)/30);instance.configure_playback(1.0/30);
                for(std::size_t d=0;d<instance.directors().size();++d) if(instance.directors()[d].name=="Default")
                    instance.show_director(d,presentation::pause_timeline_frame(frame,120,44,pauses)/30);
                if(!temo.update(argv[2]).empty()) throw std::runtime_error("Temo control update failed");
                render::FrameSelection selection;selection.trace_mask_submissions=variant=="authored";
                const auto result=render::frame(instance,argv[2],960,720,4.0/3.0,selection);
                for(const auto& state:result.mask_submissions) {
                    submissions<<"frame="<<frame<<" owner="<<state.container<<" cache="<<state.cache_pass
                        <<" bits="<<state.source<<':'<<state.target<<" alpha="<<state.inherited_alpha<<':'<<state.material_alpha
                        <<" stencil="<<state.stencil_enabled<<':'<<state.stencil_function<<':'<<state.stencil_reference
                        <<':'<<state.stencil_compare_mask<<':'<<state.stencil_write_mask<<" ops=";
                    for(auto op:state.stencil_operations) submissions<<op<<',';
                    submissions<<" alpha-test="<<state.alpha_test<<" scissor="<<state.scissor_enabled<<':';
                    for(auto value:state.scissor) submissions<<value<<',';
                    submissions<<" modelview=";for(auto value:state.modelview) submissions<<value<<',';
                    submissions<<'\n';
                }
                if(variant=="authored") baseline[frame]=result.image;
                std::size_t difference=0;
                const auto& original=baseline.at(frame).rgba;
                for(std::size_t i=0;i<original.size();i+=4)
                    difference+=original[i]!=result.image.rgba[i] || original[i+1]!=result.image.rgba[i+1] || original[i+2]!=result.image.rgba[i+2];
                render::save_png(output/(variant+"-"+std::to_string(frame)+".png"),result.image);
                report<<frame<<'\t'<<variant<<'\t'<<difference<<'\t'<<result.drawn<<'\t'<<result.skipped<<'\n';
                for(const auto& warning:result.warnings) std::cerr<<variant<<" frame="<<frame<<" "<<warning<<'\n';
            }
        }
        if(!report || !submissions) throw std::runtime_error("control report write failed");
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
