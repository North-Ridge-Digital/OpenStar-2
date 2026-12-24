// TextFxWrite.evp (PLUGIN_EXEC_PER_FIELD 10002BA0, progression 10001FA0, writer 10001A80): expected strings worked out by hand from the decompile.
#include "videlicet/runtime.hpp"
#include "videlicet/text_effect.hpp"
#include <iostream>
#include <stdexcept>
#include <string>
using namespace videlicet;
namespace {
int failures=0;
void check(bool value,const char* what) {if(!value) {std::cerr<<"FAIL: "<<what<<'\n';++failures;}}
scene::Scene make(const std::string& text,std::vector<scene::PluginParameter> parameters) {
    scene::Scene s;s.containers.resize(1);s.containers[0].text_state.emplace();s.containers[0].text_state->text="original";
    scene::FunctionPlugin p;p.name="TFxWrite";p.container=0;
    p.parameters={{"Text",11,text}};
    for(auto& q:parameters) p.parameters.push_back(std::move(q));
    s.function_plugins.push_back(std::move(p));
    return s;
}
std::string written(const scene::Scene& s) {return render::text_write_output(runtime::Instance(s),0).value_or("<none>");}
}
int main() {try {
    // "AB C", Start / Absolute / range 1: step 33.3333, span 33.3333, edges 55.56, 77.78, 100.
    check(written(make("AB C",{{"progress",1,0.0f}}))=="    ","Pop at 0: fill with space");
    check(written(make("AB C",{{"progress",1,0.0f},{"fill_with_space",3,false}}))==" ","Pop without fill keeps only the ignored space");
    check(written(make("AB C",{{"progress",1,60.0f}}))=="A   ","Pop at 60: only A finished");
    check(written(make("AB C",{{"progress",1,100.0f}}))=="AB C","Pop at 100: the soft edge of the last character is exactly 1");
    // Count: B at 60 is transition(0,33.33,17.78) = 0.4477; (66-32)*0.4477 = 15 -> '/'
    check(written(make("AB C",{{"progress",1,60.0f},{"effect",5,std::uint32_t(1)}}))=="A/  ","Count in the middle of B");
    // A byte >= 0x80 is a negative char: the count starts at 0 (a space), not at 0xC9-32
    check(written(make("\xC9",{{"progress",1,50.0f},{"effect",5,std::uint32_t(1)}}))==" ","Count of a high byte uses a signed char");
    // range 3 over "ABC": every edge is ~100, so at 50 all three characters are in progress.
    const std::vector<scene::PluginParameter> all_moving={{"progress",1,50.0f},{"effect_range",1,3.0f},{"effect",5,std::uint32_t(2)}};
    // rand() from seed 1: 41, 18467, 6334, 26500, 19169, 15724, 11478, 29358; each Random character takes one draw and its hold counter another.
    check(written(make("ABC",all_moving))=="015","Random 0-9: characters from draws 1, 3, 5");
    auto shuffled=all_moving;shuffled.push_back({"direction",5,std::uint32_t(2)});
    check(written(make("ABC",shuffled))=="848","Random direction: srand(1) and three shuffle draws come first");
    auto cursor=all_moving;cursor.back().value=std::uint32_t(3);
    auto with_cursor=cursor;with_cursor.push_back({"cursor",8,std::string("_-")});
    check(written(make("ABC",with_cursor))=="_-_","Cursor cycles through its string");
    check(written(make("ABC",cursor)).empty(),"An empty cursor writes its NUL and ends the text");
    // A finished, B in progress (the NUL), C not started (a fill space that the NUL hides)
    check(written(make("ABC",{{"progress",1,60.0f},{"effect",5,std::uint32_t(3)}}))=="A","Text after an empty cursor's NUL is cut");
    check(written(make("",{{"progress",1,100.0f}})).empty(),"Empty Text writes an empty string");
    {
        auto s=make("AB C",{{"progress",1,60.0f}});
        check(render::effective_text(runtime::Instance(s),0)=="A   ","effective_text is the written text");
        s.function_plugins.clear();
        check(!render::text_write_output(runtime::Instance(s),0) && render::effective_text(runtime::Instance(s),0)=="original","no TFxWrite: own text");
    }
    if(failures) return 1;
    std::cout<<"text_write_tests passed\n";
    return 0;
} catch(const std::exception& e) {std::cerr<<"text_write_tests: "<<e.what()<<'\n';return 2;}}
