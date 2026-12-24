#include "videlicet/runtime.hpp"
#include "videlicet/director_trigger.hpp"
#include <iostream>
#include <source_location>
#include <stdexcept>
using namespace videlicet;
void check(bool ok,const std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("plugin text assertion at "+std::to_string(at.line()));
}
template<class F> void rejects(F f) {bool failed=false;try {f();}catch(const std::invalid_argument&){failed=true;}check(failed);}
int main() {try {
    scene::Scene source;source.containers.resize(1);source.containers[0].text_state.emplace();
    source.containers[0].text_state->text="visible";
    scene::FunctionPlugin p;p.name="ConvertCase";p.container=0;
    p.parameters={{"text",11,std::string("saved\ntext")},{"ordinary",8,std::string("string")},
        {"other",7,std::string("other")},{"bad",11,std::uint32_t(9)}};
    source.function_plugins={p,p};runtime::Instance instance(source),independent(source);
    check(instance.function_multiline(0,"text")=="saved\ntext");
    check(!instance.function_string(0,"text"));
    instance.set_function_multiline(0,"text","changed\r\n\t");
    check(instance.function_multiline(0,"text")=="changed\r\n\t");
    check(!instance.function_string(0,"text")); // shared storage must not bypass type validation
    check(instance.function_multiline(1,"text")=="saved\ntext");
    check(independent.function_multiline(0,"text")=="saved\ntext");
    check(std::get<std::string>(instance.source().function_plugins[0].parameters[0].value)=="saved\ntext");
    check(instance.text(0)=="visible"); // raw storage must not guess a plugin callback
    rejects([&]{instance.set_function_string(0,"text","wrong");});
    rejects([&]{instance.set_function_multiline(0,"ordinary","wrong");});
    rejects([&]{instance.set_function_multiline(0,"missing","wrong");});
    rejects([&]{instance.set_function_multiline(0,"bad","wrong");});
    rejects([&]{instance.set_function_multiline(0,"text",std::string("a\0b",3));});
    check(instance.function_multiline(0,"text")=="changed\r\n\t");
    instance.set_function_string(0,"ordinary","updated");
    check(!instance.function_multiline(0,"ordinary") && instance.function_string(0,"ordinary")=="updated");
    instance.set_function_multiline(0,"text","");check(instance.function_multiline(0,"text")=="");
    instance.seek(3);check(instance.function_multiline(0,"text")=="");
    scene::FunctionPlugin trigger;trigger.name="DirectorTrigger";trigger.container=0;
    trigger.parameters={{"InputValue",8,std::string("")},{"DirectorName",8,std::string("Audio")},
        {"DirectorPoints",11,std::string("1 OldStart OldEnd\n")}};
    source.function_plugins={trigger};runtime::Instance changed(source);
    changed.set_function_multiline(0,"DirectorPoints","1 NewStart NewEnd\n");
    unsigned sent=0;
    runtime::DirectorTrigger callback(changed,0,[&](const auto& request) {
        check(request.from=="NewStart" && request.to=="NewEnd");++sent;
    });
    check(callback.input("1") && sent==1); // constructor consumes live, not authored table
    std::cout<<"Plugin multiline text tests passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
