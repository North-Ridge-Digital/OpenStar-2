#include "videlicet/data_expression.hpp"
#include "videlicet/datapool_data.hpp"
#include "videlicet/datapool_schema.hpp"
#include "videlicet/local_data_session.hpp"
#include <iostream>
#include <stdexcept>
using namespace videlicet::datapool;
namespace {
int line_failed=0;
void check(bool ok,int line) {if(!ok) {line_failed=line;throw std::runtime_error("assertion failed");}}
#define CHECK(x) check((x),__LINE__)
template<class F> bool throws(F f) {try {f();} catch(const std::invalid_argument&) {return true;} return false;}
std::string value(Structure& pool,std::string_view path) {
    auto* v=dynamic_cast<Value*>(pool.get_field(path));
    return v?v->get():std::string("<missing>");
}
using Plugin=videlicet::scene::FunctionPlugin;
Plugin plugin(std::string name,std::size_t container,std::vector<videlicet::scene::PluginParameter> parameters) {
    Plugin p;p.name=std::move(name);p.container=container;p.parameters=std::move(parameters);return p;
}
Plugin object() {
    return plugin("DataObject",0,{{"FieldName",8,std::string("day")},{"TypeStr",8,std::string("Day")}});
}
videlicet::scene::Scene scene(std::vector<Plugin> plugins) {
    videlicet::scene::Scene s;s.containers.resize(2);s.containers[1].parent=0;
    s.function_plugins=std::move(plugins);return s;
}
}
int main() {try {
    Schemas schemas;
    schemas.load("Day={string dayOfWeek;string precipType;string severe;string #misc_4;string #misc_6;};");
    {   // Parse/evaluate: $(PARENT) is the host's parent path, variables search
        // the captured scope then ancestors, unknown names evaluate empty.
        Structure pool("DataPool");schemas.bind(pool);
        execute_data(pool,"Day:day={dayOfWeek=Monday;};");
        static_cast<Value&>(pool.add(std::make_unique<Value>("top"))).set("T");
        auto* host=pool.get_field("day/precipType");CHECK(host!=nullptr);
        DataExpression e;
        e.parse("$(PARENT)/#misc_4=Rain $(dayOfWeek) $(top) [$(nothing)] $(INDEX);",host,pool);
        CHECK(e.evaluate(3)=="day/#misc_4=Rain Monday T [] 3;");
        e.parse("$(FIELD_NAME) $(PARENT_NAME) $(FIELD_FULL_NAME) $(broken",host,pool);
        CHECK(e.evaluate(0)=="precipType day day/precipType $(broken");
        e.parse("$(FIELD_DATA)",host,pool);
        execute_data(pool,"day/precipType=snow;");
        CHECK(e.evaluate(0)=="snow");
        // With no host the scope is the pool itself.
        e.parse("x=$(top);",nullptr,pool);CHECK(e.evaluate(0)=="x=T;");
        // Engine macros resolve against container/scene state not modeled here.
        e.parse("$(SCENE_NAME)",host,pool);CHECK(throws([&]{(void)e.evaluate(0);}));
        CHECK(throws([&]{e.parse("$(REFRESH) x",host,pool);}));
    }
    {   // execute: ';' split; the first empty statement ends; engine lanes throw.
        Structure pool("DataPool");schemas.bind(pool);
        execute_data(pool,"Day:day={dayOfWeek=Monday;};");
        DataExpression e;
        e.parse("day/#misc_4=A;day/#misc_6=B",nullptr,pool);
        CHECK(e.execute(pool,0)==2 && value(pool,"day/#misc_4")=="A" && value(pool,"day/#misc_6")=="B");
        e.parse("day/#misc_4=C;;day/#misc_6=D;",nullptr,pool);
        CHECK(e.execute(pool,0)==1 && value(pool,"day/#misc_6")=="B");
        for(auto text:{"0 RENDERER SET x","C a=b","L a=b","x==0 y"}) {
            e.parse(text,nullptr,pool);CHECK(throws([&]{(void)e.execute(pool,0);}));
        }
    }
    {   // DataActionTable (36hrAnimatedForecast2 container 86 shape).
        auto s=scene({object(),plugin("DataActionTable",1,{{"FieldName",8,std::string("precipType")},
            {"isNumeric",3,false},{"Value1",8,std::string("rain")},{"Action1",8,std::string("$(PARENT)/#misc_4=CHANCE OF RAIN;")},
            {"Value2",8,std::string("snow")},{"Action2",8,std::string("$(PARENT)/#misc_4=CHANCE OF SNOW;")},
            {"Value3",8,std::string("hail")},{"Action3",8,std::string("")},
            {"DefaultAction",8,std::string("$(PARENT)/#misc_4=PRECIP CHANCE;")}})});
        videlicet::runtime::Instance instance(s);LocalDataSession session(instance,schemas);
        CHECK(session.action_table_count()==1 && session.unsupported_plugins().empty());
        execute_data(session.pool(),"day/precipType=snow;");CHECK(value(session.pool(),"day/#misc_4")=="CHANCE OF SNOW");
        execute_data(session.pool(),"day/precipType=rain;");CHECK(value(session.pool(),"day/#misc_4")=="CHANCE OF RAIN");
        // A value with an empty action is skipped, so the default applies.
        execute_data(session.pool(),"day/precipType=hail;");CHECK(value(session.pool(),"day/#misc_4")=="PRECIP CHANCE");
        execute_data(session.pool(),R"(day/precipType="""";)");CHECK(value(session.pool(),"day/#misc_4")=="PRECIP CHANCE");
    }
    {   // Numeric matching compares atof values; action text substitutes variables.
        auto s=scene({object(),plugin("DataActionTable",1,{{"FieldName",8,std::string("severe")},
            {"isNumeric",3,true},{"Value1",8,std::string("2")},
            {"Action1",8,std::string("$(PARENT)/#misc_4=Watch $(dayOfWeek). $(#misc_6)")}})});
        videlicet::runtime::Instance instance(s);LocalDataSession session(instance,schemas);
        execute_data(session.pool(),"day/dayOfWeek=Tuesday;day/#misc_6=More.;day/severe=2.0;");
        CHECK(value(session.pool(),"day/#misc_4")=="Watch Tuesday. More.");
    }
    {   // DataAction runs on every change; "ignore" mutes it.
        const std::string action=R"($(PARENT)/#misc_6=""Details on weather.com."";)";
        for(bool ignore:{false,true}) {
            auto s=scene({object(),plugin("DataAction",1,{{"FieldName",8,std::string("severe")},
                {"Action",8,action},{"ignore",3,ignore}})});
            videlicet::runtime::Instance instance(s);LocalDataSession session(instance,schemas);
            CHECK(session.action_count()==1);
            execute_data(session.pool(),"day/severe=0;");
            CHECK(value(session.pool(),"day/#misc_6")==(ignore?" ":"Details on weather.com."));
        }
    }
    {   // DataCondition: dynamic argument, between (5) and truthy (8) predicates.
        const auto condition=[&](unsigned mode,std::string argument,std::string data) {
            auto s=scene({object(),plugin("DataCondition",1,{{"FieldName",8,std::string("severe")},
                {"Format",5,std::uint32_t(0)},{"Condition",5,mode},{"Arguments",8,argument},
                {"Precision",1,0.001f},{"Action",8,std::string("$(PARENT)/#misc_4=yes")},
                {"ElseEnable",3,true},{"ElseAction",8,std::string("$(PARENT)/#misc_4=no")}})});
            videlicet::runtime::Instance instance(s);LocalDataSession session(instance,schemas);
            execute_data(session.pool(),"day/dayOfWeek=5;day/severe="+data+";");
            return value(session.pool(),"day/#misc_4");
        };
        CHECK(condition(5,"2 6","4")=="yes" && condition(5,"2 6","6")=="no" && condition(5,"2 6","2")=="yes");
        CHECK(condition(0,"$(dayOfWeek)","4")=="yes" && condition(0,"$(dayOfWeek)","7")=="no");
        CHECK(condition(8,"$(dayOfWeek)","x")=="yes" && condition(8,"0","x")=="no" && condition(8,"","x")=="yes");
    }
    {   // DataPool plugin: UpdateOnLoad parses Data. An 8-byte "___X___?" prefix
        // makes X an alternate ';' and parsing starts at byte 8.
        auto s=scene({plugin("DataPool",0,{{"Data",8,std::string("___|___|Day:a={dayOfWeek=1;}|Day:b={dayOfWeek=2;}")},{"UpdateOnLoad",3,true}}),
                      plugin("DataPool",0,{{"Data",8,std::string("Day:c={dayOfWeek=3;};")},{"UpdateOnLoad",3,false}})});
        s.function_plugins[0].container.reset();s.function_plugins[1].container.reset();
        videlicet::runtime::Instance instance(s);LocalDataSession session(instance,schemas);
        CHECK(session.unsupported_plugins().empty());
        CHECK(value(session.pool(),"a/dayOfWeek")=="1" && value(session.pool(),"b/dayOfWeek")=="2" &&
              value(session.pool(),"c/dayOfWeek")=="<missing>");
        auto udp=s;udp.function_plugins[0].parameters.push_back({"EnableUDP",3,true});
        videlicet::runtime::Instance udp_instance(udp);
        CHECK(throws([&]{LocalDataSession(udp_instance,schemas);}));
    }
    std::cout<<"data action tests passed\n";return 0;
} catch(const std::exception& e) {std::cerr<<"FAIL line "<<line_failed<<": "<<e.what()<<'\n';return 1;}}
