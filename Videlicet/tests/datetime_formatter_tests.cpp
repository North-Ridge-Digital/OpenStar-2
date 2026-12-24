#include "videlicet/datetime_formatter.hpp"
#include "videlicet/local_data_session.hpp"
#include <iostream>
#include <stdexcept>
#include <source_location>
using namespace videlicet;
void check(bool value,const std::source_location at=std::source_location::current()) {
    if(!value) throw std::runtime_error("DateTimeFormatter assertion failed at "+std::to_string(at.line()));
}
int main() {try {
    const auto format=[](std::string input,std::string pattern,std::string output) {
        return runtime::format_date_time(input,{pattern,output,false});
    };
    check(format("134500","hhmmss","%i:%Mq")=="1:45p");
    check(format("001500","hhmmss","%ip")=="12am");
    check(format("121500","hhmmss","%iup")=="12PM");
    check(format("12:30:00 am","hh:mm:ss tt","%H:%M")=="00:30");
    check(format("01:30:00 PM","hh:mm:ss tt","%i:%M %p")=="1:30 pm");
    check(format("20260925","YYYYMMDD","%ua")=="FRI");
    check(format("20260925","YYYYMMDD","%b %e")=="Sep 25");
    check(format("09252026130000","MMDDYYYYhhmmss","%A")=="Friday");
    check(format("246000","hhmmss","%ip").empty());
    check(format("20400101","YYYYMMDD","%Y").empty());
    check(format("20260231","YYYYMMDD","%m/%d/%Y")=="03/03/2026");
    check(format("04","hhmmss","%iq")=="4a");
    check(runtime::format_date_time("1790348395",{"","%Y",true})=="2026");
    check(runtime::format_date_time("2147483647",{"","%Y",true}).empty());
    check(runtime::format_date_time("-1",{"","%Y",true}).empty());
    check(format("130000","hhmmss","%Y %m %d %I %H %M %S %p %q %%")=="1900 01 01 01 13 00 00 pm p %");
    // Recursive tokens (VizTwcPlugins DATE_TIME_FORMATTER.md, original-vs-rebuilt traces).
    check(format("20081226130500","YYYYMMDDhhmmss","%c")=="Fri Dec 26 13:05:00 2008");
    check(format("20081226130500","YYYYMMDDhhmmss","%uc")=="FRI DEC 26 13:05:00 2008");
    check(format("20081226130500","YYYYMMDDhhmmss","Date: %x")=="Date: 12/26/08");
    check(format("20081226130500","YYYYMMDDhhmmss","%x foo")=="12/26/08");
    check(format("20081226130500","YYYYMMDDhhmmss","On %x at %X")=="3:05:00");
    check(format("20081226130500","YYYYMMDDhhmmss","%x%X")=="0");
    check(format("20081226130500","YYYYMMDDhhmmss","%I%p")=="01%pm");
    check(format("20081226130500","YYYYMMDDhhmmss","%ua%b")=="FRI%DEC");
    check(format("20081226130500","YYYYMMDDhhmmss","%%d")=="%26");
    check(format("20081226130500","YYYYMMDDhhmmss","%Az")=="Fridayz");
    // Year bounds 1900..2038 (0x10006589).
    check(format("20381231","YYYYMMDD","%A %B %e %Y")=="Friday December 31 2038");
    check(format("20390101","YYYYMMDD","%Y").empty());
    check(format("18991231","YYYYMMDD","%Y").empty());
    check(format("00010101","YYYYMMDD","%Y").empty());
    check(format("20080230","YYYYMMDD","%A %B %e %Y")=="Saturday March 1 2008");
    check(runtime::format_date_time("",{"","",false}).empty());
    // Back-steps beyond the 0x28 dead bytes would reach the saved registers.
    check(format("20081226","YYYYMMDD","%c%c")=="8"); // like %x%X: the literal % and the second expansion end on value[1]
    bool refused=false;try {(void)format("20081226","YYYYMMDD","%c%c%c");}catch(const std::length_error&){refused=true;}check(refused);
    scene::Scene scene;scene.containers.resize(1);scene.containers[0].geometry_kind=2;scene.containers[0].text_state.emplace();
    scene.containers[0].text_state->text="authored";
    scene::FunctionPlugin formatter;formatter.name="DateTimeFormatter";formatter.container=0;
    formatter.parameters={{"InputString",8,std::string("070000")},{"InputStringFormat",8,std::string("hhmmss")},
        {"OutputFormatStr",8,std::string("%iup")},{"InputStringType",5,std::uint32_t(0)}};
    scene::FunctionPlugin driver;driver.name="DataParameter";driver.container=0;
    driver.parameters={{"FieldName",8,std::string("time")},{"paramType",5,std::uint32_t(1)},
        {"functionName",8,std::string("DateTimeFormatter")},{"paramName",8,std::string("InputString")},
        {"dataMin",1,0.f},{"dataMax",1,1.f},{"valMax",1,999.f},{"clamp",3,true}};
    scene.function_plugins={formatter,driver};runtime::Instance instance(scene),independent(scene);
    datapool::LocalDataSession session(instance,{});
    auto* field=dynamic_cast<datapool::Value*>(session.pool().get_field("time"));check(field!=nullptr);
    field->set("130000");check(instance.text(0)=="1PM");
    check(instance.function_string(0,"InputString")=="130000");
    check(independent.function_string(0,"InputString")=="070000");
    check(std::get<std::string>(instance.source().function_plugins[0].parameters[0].value)=="070000");
    field->set("invalid");check(instance.text(0)=="12AM"); // atoi prefixes, not a strict date parser
    field->set("250000");check(instance.text(0).empty());
    field->set("090000");check(instance.text(0)=="9AM");
    std::cout<<"DateTimeFormatter tests passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
