#include "videlicet/local_data_session.hpp"
#include "videlicet/replay_scene.hpp"
#include <iostream>
#include <source_location>
#include <stdexcept>
#include <clocale>
using namespace videlicet;
void check(bool ok,const std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("ConvertCase assertion at "+std::to_string(at.line()));
}
template<class F> void rejects(F f) {bool failed=false;try {f();}catch(const std::invalid_argument&){failed=true;}check(failed);}
int main() {try {
    unsigned queries=0;std::string code="DEFAULT";
    auto context=std::make_shared<runtime::ConvertCaseContext>([&]{++queries;return code;});
    const std::string locale_before=std::setlocale(LC_ALL,nullptr);
    auto result=context->convert("MiXeD 123\r\n!",0);
    check(result.output=="MIXED 123\r\n!" && result.stored_input==result.output);
    check(queries==1 && std::string(std::setlocale(LC_ALL,nullptr))==locale_before);
    code="UTF_8";result=context->convert("MiXeD",1);
    check(queries==1 && result.output=="mixed" && result.stored_input=="mixed");
    check(context->convert("MiXeD",-1).output=="MiXeD");
    runtime::ConvertCaseContext unicode([]{return "UTF_8";});
    result=unicode.convert("MiXeD",0);check(result.output=="MIXED" && result.stored_input=="MiXeD");
    check(unicode.convert("\xc3\xa9",2).output=="\xc3\xa9");
    check(unicode.convert("\xe2\x98\x83",2).output=="?");
    check(unicode.convert("\xc1\xa1",0).output=="A"); // legacy overlong encoding accepted
    check(unicode.convert("\xc2" "A",2).output=="\xc2\x81"); // continuation bits masked, not validated
    check(unicode.convert("\xc0\x80" "rest",0).output.empty()); // decoded NUL truncates C string
    check(unicode.convert("\xf8\x80\x80\x80\xa1",2).output=="!");
    check(unicode.convert("\xfe\x80\x80\x80\x80\x80\x80",2).output.empty());
    check(unicode.convert("\xff\x80\x80\x80\x80\x80\x80\x80",2).output.empty());
    rejects([&]{unicode.convert("\xe2\x98",0);});
    rejects([&]{unicode.convert("\xff",0);});
    rejects([&]{unicode.convert("\x80" "x",0);});
    rejects([&]{unicode.convert(std::string("a\0b",3),0);});
    unsigned retry=0;runtime::ConvertCaseContext delayed([&]{return ++retry==1?"":"DEFAULT";});
    check(delayed.convert("\xc3\xa9",2).output=="\xe9" && retry==2);
    delayed.convert("a",0);check(retry==2);
    scene::Scene source;source.containers.resize(1);source.roots={0};
    source.containers[0].geometry_kind=2;source.containers[0].text_state.emplace();source.containers[0].text_state->text="saved visible";
    scene::FunctionPlugin target;target.name="ConvertCase";target.container=0;
    target.parameters={{"text",11,std::string("saved input")},{"text_case",5,std::uint32_t(0)}};
    scene::FunctionPlugin driver;driver.name="DataParameter";driver.container=0;
    driver.parameters={{"FieldName",8,std::string("words")},{"paramType",5,std::uint32_t(1)},
        {"functionName",8,std::string("ConvertCase")},{"paramName",8,std::string("text")},
        {"clamp",3,true},{"dataMax",1,1.f},{"valMax",1,999.f}};
    source.function_plugins={target,driver};runtime::Instance instance(source),other(source);
    datapool::LocalDataSession session(instance,{},0.25,false,{},context);
    auto* field=dynamic_cast<datapool::Value*>(session.pool().get_field("words"));check(field!=nullptr);
    field->set("two words");check(instance.text(0)=="TWO WORDS\n" && instance.function_multiline(0,"text")=="TWO WORDS");
    check(other.function_multiline(0,"text")=="saved input" && field->get(0)=="two words");
    instance.set_function_integer(0,"text_case",1);field->set("UPPER\n");check(instance.text(0)=="upper\n");
    instance.set_function_integer(0,"text_case",19);field->set("MiXeD");check(instance.text(0)=="MiXeD\n");
    field->set("");check(instance.text(0)=="\n" && instance.function_multiline(0,"text")=="");
    check(std::get<std::string>(instance.source().function_plugins[0].parameters[0].value)=="saved input");
    rejects([&]{datapool::LocalDataSession missing(other,{});});
    presentation::ControllerReplay plan;plan.targets={{0,"test",0,{"words=Mixed;"}}};
    runtime::Instance replayed(source);
    presentation::ReplayScene replay(replayed,{},plan,0,0.25,false,context);
    check(replayed.text(0)=="MIXED\n");replay.advance(0);check(replayed.text(0)=="MIXED\n");
    auto utf=std::make_shared<runtime::ConvertCaseContext>([]{return "UTF_8";});
    datapool::LocalDataSession utf_session(other,{},0.25,false,{},utf);
    dynamic_cast<datapool::Value*>(utf_session.pool().get_field("words"))->set("mixed");
    check(other.text(0)=="MIXED\n" && other.function_multiline(0,"text")=="mixed");
    scene::FunctionPlugin writer;writer.name="TFxWrite";writer.container=0;source.function_plugins.push_back(writer);
    runtime::Instance with_writer(source);rejects([&]{runtime::validate_convert_case(with_writer,0);});
    std::cout<<"ConvertCase tests passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
