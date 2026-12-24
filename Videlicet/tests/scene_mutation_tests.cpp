#include "videlicet/runtime.hpp"
#include "videlicet/scroller.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

using namespace videlicet;
using runtime::TreePlace;
using runtime::TreeDelete;

namespace {
void require(bool ok,const std::string& message) {if(!ok) throw std::runtime_error(message);}

std::size_t add(scene::Scene& s,std::string name,std::optional<std::size_t> parent) {
    scene::Container c;c.name=std::move(name);c.parent=parent;
    const auto index=s.containers.size();
    s.containers.push_back(std::move(c));
    if(parent) s.containers[*parent].children.push_back(index);else s.roots.push_back(index);
    return index;
}
std::vector<std::string> names(const runtime::Instance& instance,const std::vector<std::size_t>& list) {
    std::vector<std::string> result;
    for(const auto i:list) result.push_back(instance.source().containers[i].name);
    return result;
}

void test_tree_mutation() {
    scene::Scene s;
    const auto top=add(s,"Top",std::nullopt);
    const auto a=add(s,"A",top);
    add(s,"A1",a);add(s,"A2",a);
    const auto b=add(s,"B",top);
    scene::FunctionPlugin plugin;plugin.name="DataObject";plugin.container=a;
    plugin.parameters.push_back({"FieldName",7,std::string("old")});
    s.function_plugins.push_back(plugin);
    runtime::Instance instance(std::move(s));
    instance.set_function_string(0,"FieldName","runtime");

    // add_node 657350 placements.
    const auto first=instance.add_container(top,TreePlace::first_child);
    const auto last=instance.add_container(top,TreePlace::last_child);
    const auto before=instance.add_container(b,TreePlace::previous_sibling);
    const auto after=instance.add_container(b,TreePlace::next_sibling);
    require(instance.source().containers[first].name=="noname","default CONTAINER name");
    require(instance.source().containers[top].children==std::vector<std::size_t>{first,a,before,b,after,last},"placement order");
    bool threw=false;try {instance.add_container(std::nullopt,TreePlace::next_sibling);} catch(const std::invalid_argument&) {threw=true;}
    require(threw,"NULL base with an existing root");

    // copy_node 6592C0: deep copy with children and current plugin values.
    const auto copy=instance.copy_container(a,b,TreePlace::last_child);
    const auto& c=instance.source().containers[copy];
    require(c.name=="A" && c.parent==b && names(instance,c.children)==std::vector<std::string>{"A1","A2"},"deep copy");
    require(instance.source().function_plugins.size()==2 && instance.source().function_plugins[1].container==copy,"plugin copied");
    require(instance.function_string(1,"FieldName")=="runtime","current plugin value copied");
    // Copy into the source's own subtree skips the new node (copy_node_loop work_node).
    const auto self=instance.copy_container(a,a,TreePlace::first_child);
    require(names(instance,instance.source().containers[self].children)==std::vector<std::string>{"A1","A2"},"self copy");
    require(instance.source().containers[a].children.front()==self,"self copy placed as first child");

    // move_node 65A210 ignores targets inside the source subtree.
    const auto a1=instance.source().containers[a].children[1];
    instance.move_container(a,a1,TreePlace::next_sibling);
    require(instance.source().containers[a].parent==top,"move into own subtree is a no-op");
    instance.move_container(last,a,TreePlace::first_child);
    require(instance.source().containers[last].parent==a && instance.source().containers[a].children.front()==last,"move");

    // delete_node 657510 splices children into the node's place.
    const auto children=instance.source().containers[copy].children;
    instance.delete_container(copy,TreeDelete::node);
    require(instance.removed(copy) && !instance.visible(copy),"deleted node removed");
    const auto& bchildren=instance.source().containers[b].children;
    require(bchildren==children,"children spliced into the parent");
    instance.delete_container(a,TreeDelete::under);
    require(instance.source().containers[a].children.empty() && !instance.removed(a) && instance.removed(self),"UNDER");
    instance.delete_container(b,TreeDelete::all);
    require(instance.removed(b) && instance.removed(children.front()),"ALL");
    threw=false;try {instance.copy_container(b,top,TreePlace::first_child);} catch(const std::invalid_argument&) {threw=true;}
    require(threw,"removed containers cannot be copied");
}

void test_static_source() {
    runtime::scroller::StaticSource source("(d1 (d1,DPVariable,T[1]) (x,active,0)) (d2 (d2,text,hello world))");
    std::string design,part,attribute,value;
    require(source.next_design(design) && design=="d1","first design");
    require(source.property(part,attribute,value) && part=="d1" && attribute=="DPVariable" && value=="T[1]","first property");
    require(source.property(part,attribute,value) && part=="x" && attribute=="active" && value=="0","second property");
    require(!source.property(part,attribute,value),"group closed");
    require(source.next_design(design) && design=="d2","second design");
    require(source.property(part,attribute,value) && value=="hello world","value keeps blanks");
    // getNextDesign 10001A70 rewinds as soon as it reaches the end.
    require(!source.property(part,attribute,value) && source.next_design(design) && design=="d1","wraps to the beginning");
    // A missing close parenthesis (corpus AdCrawl) is consumed to the end, then rewinds.
    runtime::scroller::StaticSource open("(design1 (design1,DPVariable,T[1]) ");
    require(open.next_design(design) && open.property(part,attribute,value) && !open.property(part,attribute,value),"open group");
    require(open.next_design(design) && design=="design1","restart");
    runtime::scroller::StaticSource empty("");
    require(!empty.next_design(design),"empty source");
}

void test_scroller() {
    scene::Scene s;
    const auto top=add(s,"Top",std::nullopt);
    const auto designs=add(s,"ScrollingDesigns",top);
    add(s,"design1",designs);
    const auto scroller=add(s,"Scroller",top);
    auto& c=s.containers[scroller];
    c.geometry_kind=4;c.plugin_names={"Scroller"};c.geometry_active=true;
    c.geometry_parameters={{"active",1},{"direction",0},{"width",500},{"height",50},{"speed",2},{"minSpacing",0},
        {"padding",10},{"flipInterval",500},{"shouldRetireInterval",-1500},{"mode",0},{"preload_cache",1},{"showBounds",0}};
    c.geometry_strings={{"source","(design1 (design1,active,1))"},{"trigger_director",""},{"shouldRetireError",""},{"layer",""}};
    add(s,"SrcGrp",scroller); // Saved copies are deleted by Scroller::init.
    runtime::Instance instance(std::move(s));
    runtime::scroller::Hooks hooks;
    int measured=0;
    hooks.bounds=[&](std::size_t)->std::optional<std::array<float,6>> {++measured;return std::array<float,6>{0,-5,0,100,5,0};};
    runtime::scroller::Session session(instance,scroller,hooks);

    const auto& tree=instance.source();
    require(names(instance,tree.containers[scroller].children)==std::vector<std::string>{"cache","SrcGrp","SrcGrp"},"init tree");
    require(instance.geometry_parameters(scroller).at("shouldRetireInterval")==-900000,"init writes shouldRetireInterval");
    require(!instance.visible(tree.containers[scroller].children[0]),"cache group inactive");
    const auto group=*session.current().group;
    require(session.current().insert_point[0]==260,"resetInsertPoint: (speed*5+width/2)*LEFT");

    session.field(); // x=-2; insert point 258 <= 260: copy design1.
    require(session.current().state==0 && tree.containers[group].children.size()==1,"inserted on the first field");
    const auto element=tree.containers[group].children[0];
    require(tree.containers[element].name=="design1" && instance.pose()[element].position->x==260,"element at insert point");
    for(int i=0;i<5;++i) session.field();
    require(session.current().state==5 && session.current().onscreen.size()==1,"queued at state 4");
    session.field();
    require(measured==1 && session.current().insert_point[0]==370 && session.current().onscreen.back()->back==370,"insert point after width+padding");
    require(instance.pose()[group].position->x==-14,"group slid 7 fields at speed 2");
    for(int i=0;i<47;++i) session.field();
    require(tree.containers[group].children.size()==1,"no second element before the insert threshold");
    session.field(); // field 55: x=-110, insert point 370-110 = 260.
    require(tree.containers[group].children.size()==2,"second element when the insert point reaches the threshold");
    // First element (back 370) is evicted once 370+x <= -250 and later reused, not copied again.
    for(int i=0;i<400;++i) session.field();
    const auto count=tree.containers[group].children.size();
    for(int i=0;i<400;++i) session.field();
    require(tree.containers[group].children.size()==count,"evicted elements are reused (copy count stops growing)");
    std::size_t visible_children=0;
    for(const auto child:tree.containers[group].children) if(instance.visible(child)) ++visible_children;
    require(visible_children<=session.current().onscreen.size()+1,"evicted elements are deactivated");
}
}

int main() {
    try {
        test_tree_mutation();
        test_static_source();
        test_scroller();
    } catch(const std::exception& error) {
        std::cerr<<"scene mutation test failed: "<<error.what()<<'\n';
        return 1;
    }
    std::cout<<"scene mutation tests passed\n";
    return 0;
}
