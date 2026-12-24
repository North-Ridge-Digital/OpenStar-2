#include "videlicet/font.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/text_effect.hpp"
#include <cmath>
#include <filesystem>
#include <iostream>
// Ground-truth check for TextFxArrange: viz.exe saved each scene after the plugin ran, so the stored per-character
// position / rotation are the engine's own output. Recompute them from the saved parameters, text and font and compare.
// tfx_arrange_saved_state <scene-directory> <pool-directory (holds FONT)> [default text orientation]
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc<3) throw std::runtime_error("tfx_arrange_saved_state <scene-directory> <pool-directory> [default-orientation]");
        const std::filesystem::path pool=argv[2];
        const unsigned default_orientation=argc>3?unsigned(std::stoul(argv[3])):1;
        std::size_t containers=0,characters=0,mismatches=0,threw=0,explained=0,unexplained=0;
        double worst_position=0,worst_rotation=0;
        for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
            if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
            const auto file=peak::load(entry.path());
            if(file.header.kind!="Peak_Scene") continue;
            auto source=scene::read(file,peak::parse_tags(file.payload));
            for(std::size_t id=0;id<source.function_plugins.size();++id) {
                const auto& plugin=source.function_plugins[id];
                if(plugin.name!="TFxArrange" || !plugin.container) continue;
                const auto owner=*plugin.container;
                auto& state=source.containers[owner].text_state;
                if(!state) continue;
                if(!state->orientation) state->orientation=default_orientation;
                const auto name=entry.path().filename().string()+" "+source.containers[owner].name;
                std::vector<scene::Container::TextState::CharacterProperties> actual;
                try {
                    const auto ref=state->font_reference.substr(0,5)=="FONT*"?state->font_reference.substr(5):state->font_reference;
                    auto path=pool/"FONT"/ref;path+=".peak";
                    const auto font=render::load_font_file(path);
                    actual=render::text_effect_properties(runtime::Instance(source),owner,font.get());
                } catch(const std::exception& error) {++threw;std::cout<<"THROW "<<name<<": "<<error.what()<<'\n';continue;}
                ++containers;
                const auto& saved=state->character_properties;
                std::size_t bad=0;
                double container_position=0,container_rotation=0;
                for(std::size_t i=0;i<actual.size();++i) {
                    ++characters;
                    const auto want=i<saved.size()?saved[i]:scene::Container::TextState::CharacterProperties{};
                    const auto& got=actual[i];
                    const double dp=std::max({std::abs(double(got.position.x)-want.position.x),std::abs(double(got.position.y)-want.position.y),std::abs(double(got.position.z)-want.position.z)});
                    const double dr=std::max({std::abs(double(got.rotation.x)-want.rotation.x),std::abs(double(got.rotation.y)-want.rotation.y),std::abs(double(got.rotation.z)-want.rotation.z)});
                    container_position=std::max(container_position,dp);container_rotation=std::max(container_rotation,dr);
                    const bool flags=got.use_position==want.use_position && got.use_rotation==want.use_rotation && got.use_center==want.use_center &&
                                     got.center_updates_position==want.center_updates_position;
                    if(!flags || dp>1e-3 || dr>1e-3) {
                        ++bad;
                        if(bad<=4) std::cout<<"  "<<name<<" char "<<i<<" got pos "<<got.position.x<<','<<got.position.y<<" rot "<<got.rotation.x<<','<<got.rotation.y<<','<<got.rotation.z
                                            <<" use "<<got.use_position<<got.use_rotation<<got.use_center<<got.center_updates_position
                                            <<" | saved pos "<<want.position.x<<','<<want.position.y<<" rot "<<want.rotation.x<<','<<want.rotation.y<<','<<want.rotation.z
                                            <<" use "<<want.use_position<<want.use_rotation<<want.use_center<<want.center_updates_position<<'\n';
                    }
                }
                bool attributed=false;
                if(bad) {
                    // A scene saved between a text change and the next field keeps the arrangement of the previous text: name the
                    // text (another month or another arranged text of the corpus) whose arrangement the saved state is.
                    const char* candidates[]{"JANUARY","FEBRUARY","MARCH","APRIL","MAY","JUNE","JULY","AUGUST","SEPTEMBER","OCTOBER","NOVEMBER","DECEMBER"};
                    const auto ref=state->font_reference.substr(5);
                    auto path=pool/"FONT"/ref;path+=".peak";
                    const auto font=render::load_font_file(path);
                    for(const char* text:candidates) {
                        auto variant=source;
                        variant.containers[owner].text_state->text=text;
                        const auto other=render::text_effect_properties(runtime::Instance(variant),owner,font.get());
                        std::size_t same=0,compared=0;
                        for(std::size_t i=0;i<other.size() && i<saved.size();++i,++compared)
                            if(std::abs(other[i].position.x-saved[i].position.x)<1e-3f && std::abs(other[i].position.y-saved[i].position.y)<1e-3f &&
                               std::abs(other[i].rotation.z-saved[i].rotation.z)<1e-3f) ++same;
                        if(compared && same==compared) {attributed=true;std::cout<<"  saved state is the arrangement of <"<<text<<"> ("<<same<<" characters)\n";}
                        // or of the current text after <text>: the line feed's record left over from the longer earlier text
                        runtime::Instance after(source);
                        after.set_text(owner,text);
                        render::text_effect_properties(after,owner,font.get());
                        after.set_text(owner,state->text);
                        const auto then=render::text_effect_properties(after,owner,font.get());
                        same=0;compared=0;
                        for(std::size_t i=0;i<then.size() && i<saved.size();++i,++compared)
                            if(std::abs(then[i].position.x-saved[i].position.x)<1e-3f && std::abs(then[i].position.y-saved[i].position.y)<1e-3f &&
                               std::abs(then[i].rotation.z-saved[i].rotation.z)<1e-3f) ++same;
                        if(compared && same==compared) {attributed=true;std::cout<<"  saved state is the arrangement after <"<<text<<"> ("<<same<<" characters)\n";}
                    }
                }
                mismatches+=bad;
                if(!bad) {worst_position=std::max(worst_position,container_position);worst_rotation=std::max(worst_rotation,container_rotation);}
                if(bad) ++(attributed?explained:unexplained);
                std::cout<<(bad?"DIFF ":"OK   ")<<name<<" text <"<<render::effective_text(runtime::Instance(source),owner)<<"> "<<actual.size()<<" characters, "<<bad<<" differ\n";
            }
        }
        std::cout<<"containers "<<containers<<" characters "<<characters<<" mismatches "<<mismatches<<" threw "<<threw
                 <<"; differing containers explained by an earlier text "<<explained<<", unexplained "<<unexplained
                 <<"; largest difference where equal: position "<<worst_position<<" rotation "<<worst_rotation<<'\n';
        return unexplained || threw?1:0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 2;}
}
