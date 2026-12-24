#include "videlicet/control_plugins.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace videlicet;
namespace control=runtime::control;

namespace {
void require(bool ok,const std::string& message) {if(!ok) throw std::runtime_error(message);}
using Strings=std::vector<std::string>;

std::size_t add(scene::Scene& s,std::string name,std::optional<std::size_t> parent) {
    scene::Container c;c.name=std::move(name);c.parent=parent;
    const auto index=s.containers.size();
    s.containers.push_back(std::move(c));
    if(parent) s.containers[*parent].children.push_back(index);else s.roots.push_back(index);
    return index;
}

void test_split_and_resolve() {
    // split 10003860.
    require(control::split_actions("a;b")==Strings{"a","b"},"plain split");
    require(control::split_actions(";;a;;b;")==Strings{"a","b"},"separator runs and ends");
    require(control::split_actions("a\\;b;c")==Strings{"a\\;b","c"},"escaped separator keeps its backslash");
    require(control::split_actions("").empty() && control::split_actions(";").empty(),"no empty actions");
    require(control::split_actions("x\\;")==Strings{"x\\;"},"escaped trailing separator");
    // resolve_variables 10001310.
    require(control::resolve_variables("THIS_SCENE*STAGE SHOW THIS_SCENE","#7")=="#7*STAGE SHOW #7","THIS_SCENE replaced");
    require(control::resolve_variables("THIS_SCENE","THIS_SCENE_X")=="THIS_SCENE_X","replacement is not rescanned");
}

void test_control_action() {
    scene::Scene s;
    const auto top=add(s,"Top",std::nullopt);
    runtime::Instance instance(std::move(s));
    const auto plugin=instance.add_function_plugin(top,control::control_action_plugin());
    require(instance.source().function_plugins[plugin].container==top,"runtime plugin owner");
    require(instance.function_string(plugin,"input")=="0","input default");
    require(instance.function_integer(plugin,"action_method")==0,"action_method default");
    instance.set_function_string(plugin,"action","A;B THIS_SCENE;");
    control::ControlActionState state;
    instance.set_function_string(plugin,"input","1");
    auto d=control::control_action_input(state,instance,plugin,"#3");
    require(d && d->method==0 && d->actions==Strings{"A","B #3"},"actions resolved in order");
    // on_value_change off: an unchanged SET still executes.
    d=control::control_action_input(state,instance,plugin,"#3");
    require(d.has_value(),"repeat SET executes without on_value_change");
    instance.set_function_bool(plugin,"on_value_change",true);
    require(!control::control_action_input(state,instance,plugin,"#3"),"unchanged value suppressed");
    instance.set_function_string(plugin,"input","2");
    require(control::control_action_input(state,instance,plugin,"#3").has_value(),"changed value executes");
    instance.set_function_integer(plugin,"action_method",1);
    instance.set_function_string(plugin,"input","3");
    require(control::control_action_input(state,instance,plugin,"#3")->method==1,"ControlObject method reported");
    instance.set_function_string(plugin,"action","");
    instance.set_function_string(plugin,"input","4");
    d=control::control_action_input(state,instance,plugin,"#3");
    require(d && d->actions.empty(),"empty action dispatches nothing");
    instance.delete_container(top,runtime::TreeDelete::node);
    bool threw=false;
    try {instance.add_function_plugin(top,control::control_action_plugin());} catch(const std::invalid_argument&) {threw=true;}
    require(threw,"no plugins on removed containers");
}

struct Crawl {
    std::size_t root,scroller,cache,group,element;
    runtime::Instance instance;
    std::size_t plugin;
};
Crawl crawl(std::uint32_t mode,bool variable,float min_speed,float max_speed,std::string hide) {
    scene::Scene s;
    const auto root=add(s,"Crawl",std::nullopt);
    const auto scroller=add(s,"Scroller",root);
    s.containers[scroller].geometry_kind=4;
    s.containers[scroller].plugin_names={"Scroller"};
    s.containers[scroller].geometry_parameters={{"width",500},{"speed",1}};
    const auto cache=add(s,"cache",scroller);
    const auto group=add(s,"SrcGrp",scroller);
    const auto element=add(s,"element",group);
    s.containers[element].transform.scaling=scene::Vec3{2,1,1};
    scene::FunctionPlugin p;p.name="I2Scroller";p.container=scroller;
    p.parameters={{"Mode",5,mode},{"HideOnEndContainer",13,hide},{"VariableSpeed",3,variable},
                  {"MinSpeed",1,min_speed},{"MaxSpeed",1,max_speed},{"ScrollTime",2,std::uint32_t(1800)}};
    s.function_plugins.push_back(p);
    return Crawl{root,scroller,cache,group,element,runtime::Instance(std::move(s)),0};
}

void test_i2_scroller_repeat() {
    auto c=crawl(0,true,0.001f,20.0f,"");
    Strings executed;bool succeed=false;Strings logs;
    control::I2ScrollerHooks hooks;
    hooks.execute=[&](const std::string& command) {executed.push_back(command);return succeed;};
    hooks.geometry_object=[](std::size_t) {return std::string("GEOM*#9");};
    hooks.log=[&](const std::string& m) {logs.push_back(m);};
    control::I2ScrollerSession session(c.instance,c.plugin,hooks);
    require(control::i2_scroller_plugins(c.instance)==std::vector<std::size_t>{0},"I2Scroller plugin found");
    session.command(2);
    require(!session.ready_to_fire(),"scroll event without source change does nothing");
    session.command(1);session.command(2);
    require(session.ready_to_fire(),"source change then scroll event arms reinitialize");
    session.field();
    require(executed==Strings{"GEOM*#9*reinitialize INVOKE"},"per-field reinitialize command");
    require(session.ready_to_fire() && session.ready_to_reinit(),"failed send keeps the flags");
    succeed=true;session.field();
    require(executed.size()==2 && !session.ready_to_fire() && !session.ready_to_reinit(),"successful send clears the flags");
    session.field();
    require(executed.size()==2,"nothing more to fire");
}

void test_i2_scroller_play_once() {
    auto c=crawl(1,true,0.001f,20.0f,"T0/1");
    control::I2ScrollerHooks hooks;
    std::size_t measured=0;
    hooks.bounds=[&](std::size_t index)->std::optional<std::array<float,6>> {
        measured=index;return std::array<float,6>{-50,0,0,150,20,0};
    };
    control::I2ScrollerSession session(c.instance,c.plugin,hooks);
    session.command(2);
    // level_down, next, level_down: cache -> SrcGrp -> first element; its local
    // 200 wide box scaled x2 gives 400, plus the Scroller's 500, over 1800 fields.
    require(measured==c.element,"measured the first scroll element");
    require(std::abs(c.instance.geometry_parameters(c.scroller).at("speed")-0.5f)<1e-6f,"variable speed");
    require(c.instance.visible(c.root),"first scroll event does not hide");
    session.command(2);
    require(!c.instance.visible(c.root),"second scroll event hides HideOnEndContainer");

    // Max clamp first, then Min, exactly as OnCommand orders them.
    auto clamped=crawl(1,true,0.6f,0.3f,"");
    control::I2ScrollerHooks box;
    box.bounds=[](std::size_t)->std::optional<std::array<float,6>> {return std::array<float,6>{-50,0,0,150,20,0};};
    control::I2ScrollerSession s2(clamped.instance,clamped.plugin,box);
    s2.command(2);
    require(std::abs(clamped.instance.geometry_parameters(clamped.scroller).at("speed")-0.6f)<1e-6f,"min applied after max");
    s2.command(2);
    require(!clamped.instance.visible(clamped.scroller),"unset HideOnEndContainer hides the plugin's container");
}
}

int main() {
    try {
        test_split_and_resolve();
        test_control_action();
        test_i2_scroller_repeat();
        test_i2_scroller_play_once();
    } catch(const std::exception& e) {
        std::cerr<<"FAIL: "<<e.what()<<'\n';
        return 1;
    }
    std::cout<<"control plugin tests passed\n";
    return 0;
}
