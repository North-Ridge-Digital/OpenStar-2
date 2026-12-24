#include "videlicet/scroller.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <stdexcept>

namespace videlicet::runtime::scroller {
namespace {
constexpr int scrolling=0,flipping=1;
constexpr int LEFT=1,RIGHT=-1,UP=-2,DOWN=2;
// setDPVariable 1000A750: srand(time) once per process, then one rand().
int today_random() {
    static const int value=[] {
        std::uint32_t state=static_cast<std::uint32_t>(std::time(nullptr));
        state=state*0x343FDu+0x269EC3u;
        return int((state>>16)&0x7FFF);
    }();
    return value;
}
int object_counter=0; // ScrollGroup::objectCounter, process-global.
int atoi_prefix(const std::string& text) {return int(std::strtol(text.c_str(),nullptr,10));}
bool starts_with(const std::string& text,std::string_view prefix) {return text.compare(0,prefix.size(),prefix)==0;}
}

// ---- StaticSource ------------------------------------------------------------------
bool StaticSource::next_design(std::string& design) {
    const auto end=data_.size();
    if(pos_==end) {pos_=0;in_parameters_=false;}
    if(in_parameters_) {
        // Skip through the ')' that closes the current design group.
        for(;;) {
            if(pos_==end) return false;
            const char c=data_[pos_++];
            if(c==')') {in_parameters_=false;break;}
        }
    }
    if(pos_==end) {pos_=0;if(pos_==end) return false;}
    while(data_[pos_]!='(') {if(++pos_==end) return false;}
    in_parameters_=false;
    ++pos_;
    const auto start=pos_;
    if(pos_==end) return false;
    while(pos_!=end && data_[pos_]!=' ' && data_[pos_]!=')') ++pos_;
    design=data_.substr(start,pos_-start);
    in_parameters_=true;
    return true;
}
bool StaticSource::property(std::string& part,std::string& attribute,std::string& value) {
    if(!in_parameters_) return false;
    const auto end=data_.size();
    if(pos_==end || data_[pos_]==')') return false;
    while(data_[pos_]!='(') {if(++pos_==end) return false;}
    const auto start=++pos_;
    if(pos_==end) return false;
    while(pos_!=end && data_[pos_]!=')') ++pos_;
    auto body=data_.substr(start,pos_-start);
    if(pos_!=end) ++pos_;
    auto comma=body.find(',');
    if(comma==std::string::npos) {part=body;body.clear();}
    else {part=body.substr(0,comma);body=body.substr(comma+1);}
    comma=body.find(',');
    if(comma==std::string::npos) {attribute=body;body.clear();}
    else {attribute=body.substr(0,comma);body=body.substr(comma+1);}
    value=body;
    return true;
}

// ---- helpers -------------------------------------------------------------------------
std::vector<std::size_t> containers(const Instance& instance) {
    std::vector<std::size_t> result;
    const auto& source=instance.source();
    for(std::size_t i=0;i<source.containers.size();++i)
        if(!instance.removed(i) && source.containers[i].geometry_kind==4 &&
           source.containers[i].plugin_names==std::vector<std::string>{"Scroller"}) result.push_back(i);
    return result;
}
std::uint64_t fields_at(double seconds,double field_rate) {
    return std::uint64_t(std::floor(std::max(0.0,seconds)*field_rate))+1;
}

Session::Session(Instance& instance,std::size_t container,Hooks hooks)
    :instance_(instance),container_(container),hooks_(std::move(hooks)),
     current_(std::make_unique<Group>()),other_(std::make_unique<Group>()) {
    init();
}
float Session::number(const char* name,float fallback) const {
    const auto& values=instance_.geometry_parameters(container_);
    const auto it=values.find(name);
    return it==values.end()?fallback:it->second;
}
std::string Session::text(const char* name) const {return instance_.geometry_string(container_,name).value_or("");}
void Session::log(const std::string& message) {
    if(std::find(logged_.begin(),logged_.end(),message)!=logged_.end()) return;
    logged_.push_back(message);
    if(hooks_.log) hooks_.log(message);
}
void Session::execute(const std::string& command) {
    if(hooks_.execute) hooks_.execute(command);
    else log("scroller: command execution unavailable: "+command);
}
void Session::set_position(std::size_t container,float x,float y,float z) {
    instance_.set_plugin_position(container,{x,y,z});
}
void Session::set_active(std::size_t container,bool active) {instance_.set_visible(container,active);}

// connectToSource 10004AE0.
void Session::connect_to_source() {
    source_.reset();
    const auto data=text("source");
    if(data.empty()) return;
    if(data.front()=='(') source_=std::make_unique<StaticSource>(data);
    else log("scroller: SharedMemorySource element sources are not reconstructed");
}

// Scroller::init 10007150.
void Session::init() {
    connect_to_source();
    if(instance_.geometry_parameters(container_).contains("shouldRetireInterval"))
        instance_.set_geometry_parameter(container_,"shouldRetireInterval",-900000);
    instance_.delete_container(container_,TreeDelete::under);
    group_init(*current_);
    group_init(*other_);
    reuse_pool_.clear();
    const auto cache=instance_.add_container(container_,TreePlace::first_child);
    set_active(cache,false);
    instance_.set_container_name(cache,"cache");
    cache_group_=cache;
    cache_.clear();
    prepare_group(*current_);
    if(number("preload_cache",1)!=0) {
        const auto prefix=instance_.source().containers[container_].name+"_DESIGN";
        const auto roots=instance_.source().roots;
        for(const auto root:roots) if(!instance_.removed(root)) preload_cache(root,prefix);
    }
}

// Scroller::execPerField 10007C50.
void Session::field() {
    check_trigger();
    if(number("active",0)!=0) exec_while_active();
}
// Scroller::execAction 10007370.
void Session::action(int which) {
    switch(which) {
    case 1: init();break;
    case 2: clear(*current_);clear(*other_);break;
    case 3: current_->counter=999999;other_->counter=999999;clear(*current_);clear(*other_);connect_to_source();break;
    case 4: check_for_trigger_=true;frames_since_trigger_=0;break;
    default: break;
    }
}
// Scroller::checkTrigger 10003880.
void Session::check_trigger() {
    if(number("active",0)!=0 || !check_for_trigger_) return;
    if(frames_since_trigger_>1 || !source_) return;
    ++frames_since_trigger_;
    std::string design;
    if(!source_->next_design(design)) return;
    if(design.empty()) {source_->reset();return;}
    check_for_trigger_=false;
    const auto director=text("trigger_director");
    if(!director.empty()) execute(hooks_.scene_location+"*STAGE*DIRECTOR*"+director+" START");
    else instance_.set_geometry_parameter(container_,"active",1);
}
// Scroller::execWhileActive 10007A00 (one field per call; the retrace delta is clamped to 1).
void Session::exec_while_active() {
    scroll(*current_,1);
    scroll(*other_,1);
    if(current_->can_retire && should_retire(*current_)) {
        if(other_->onscreen.empty()) {
            splice_in_after(*other_,*current_);
            std::swap(current_,other_);
        } else {
            log("should retire but other group is not empty\n");
            if(instance_.geometry_string(container_,"shouldRetireError"))
                instance_.set_geometry_string(container_,"shouldRetireError","should retire but other group is not empty\n");
        }
    }
    if(source_) tick(*current_,true); // ScrollerActions delay countdown is never started (no ScrollerAction).
    else {log("scroller: No element source.\n");tick(*current_,false);}
    tick(*other_,false);
}

// ---- cache and lookup ------------------------------------------------------------------
std::optional<std::size_t> Session::global_search(const std::string& name) const {
    const auto& source=instance_.source();
    std::optional<std::size_t> found;
    const auto walk=[&](auto&& self,std::size_t node)->void {
        if(found || instance_.removed(node)) return;
        if(source.containers[node].name==name) {found=node;return;}
        for(const auto child:source.containers[node].children) self(self,child);
    };
    for(const auto root:source.roots) walk(walk,root);
    return found;
}
// Scroller::lookupContainer 10006B40: cache, else global search from ROOT, then cached.
std::optional<std::size_t> Session::lookup(const std::string& name) {
    if(const auto it=cache_.find(name);it!=cache_.end()) {
        if(instance_.removed(it->second)) return std::nullopt;
        return it->second;
    }
    const auto found=global_search(name);
    if(found) cache_[name]=*found;
    return found;
}
// Scroller::preloadCache 10006EB0.
void Session::preload_cache(std::size_t subtree,const std::string& prefix) {
    const auto name=instance_.source().containers[subtree].name;
    if(name=="SrcGrp") return;
    bool design=false;
    if(starts_with(name,"DESIGN") || starts_with(name,prefix)) {design=true;precreate(subtree);}
    if(starts_with(name,"MATERIAL_") || starts_with(name,"IMAGE_") || starts_with(name,"DESIGN") ||
       starts_with(name,"TARGET_") || design) cache_[name]=subtree;
    const auto children=instance_.source().containers[subtree].children;
    for(const auto child:children) if(!instance_.removed(child)) preload_cache(child,prefix);
}
// Scroller::precreateInstances 10006C50: "..._Xnnn" designs get nnn pooled copies.
void Session::precreate(std::size_t design) {
    const auto& name=instance_.source().containers[design].name;
    const auto x=name.rfind('X');
    if(x==std::string::npos) return;
    for(int count=atoi_prefix(name.substr(x+1));count>=1;--count) {
        auto element=create_element(*current_,design);
        set_active(*element->object,false);
        reuse_pool_.insert({element->design,element});
    }
}
// indexParts 1000BF00 (initialize=false: no geometry rebuild).
void Session::index_parts(std::size_t subtree,std::map<std::string,std::size_t>& parts) {
    parts[instance_.source().containers[subtree].name]=subtree;
    for(const auto child:instance_.source().containers[subtree].children) index_parts(child,parts);
}
// ScrollGroup::createElement 1000E540.
std::shared_ptr<Element> Session::create_element(Group& g,std::size_t design) {
    if(!g.group) throw std::invalid_argument("invalid design given");
    const auto& children=instance_.source().containers[*g.group].children;
    const auto copy=children.empty()?instance_.copy_container(design,*g.group,TreePlace::first_child):
                                    instance_.copy_container(design,children.front(),TreePlace::next_sibling);
    auto element=std::make_shared<Element>();
    element->object=copy;
    set_active(copy,true);
    element->design=instance_.source().containers[design].name;
    index_parts(copy,element->parts);
    return element;
}

// ---- ScrollGroup -------------------------------------------------------------------------
// ScrollGroup::init 1000B9A0.
void Session::group_init(Group& g) {
    g.should_retire_limit=int(number("shouldRetireInterval",-900000));
    g.mode=int(number("mode",0));
    g.ready=false;
    switch(int(number("direction",0))) {
    case 1: g.direction=RIGHT;g.vertical=false;break;
    case 2: g.direction=UP;g.vertical=true;break;
    case 3: g.direction=DOWN;g.vertical=true;break;
    default: g.direction=LEFT;g.vertical=false;break;
    }
    g.x=0;g.y=0;
    if(g.mode!=scrolling) {g.insert_point[0]=0;g.insert_point[1]=0;}
    else reset_insert_point(g);
    move_to(g,6);
    g.counter=2147483646;
    g.onscreen.clear();
    g.awaiting_on_inside.clear();
    prepare_group(g);
}
// ScrollGroup::prepareGroup 10009DE0.
void Session::prepare_group(Group& g) {
    if(g.ready && g.group && !instance_.removed(*g.group)) return;
    const auto& children=instance_.source().containers[container_].children;
    std::size_t group;
    if(!children.empty()) group=instance_.add_container(children.front(),TreePlace::next_sibling);
    else {
        instance_.delete_container(container_,TreeDelete::under);
        group=instance_.add_container(container_,TreePlace::first_child);
    }
    g.group=group;
    instance_.set_container_name(group,"SrcGrp");
    set_position(group,0,0,0);
    g.ready=true;
}
// ScrollGroup::resetInsertPoint 10007EB0.
void Session::reset_insert_point(Group& g) {
    const auto speed=number("speed",1);
    if(g.vertical) {
        const float half=number("height",50)*0.5f;
        g.y=0;g.insert_point[0]=0;
        g.insert_point[1]=float((speed*5.0+half)*double(g.direction/2)-0.0);
    } else {
        const float half=number("width",500)*0.5f;
        g.x=0;g.insert_point[1]=0;
        g.insert_point[0]=float((speed*5.0+half)*double(g.direction)-0.0);
    }
}
// configure_state_machine 1000F230: 0->1->...->6->0, plus 0..5->6 and 6->6.
// 0..3->6 run unclean_jump_to_ready as the transition callback.
void Session::move_to(Group& g,int state) {
    const int from=g.state;
    const bool forward=state==from+1 && from>=0 && from<=5;
    const bool wrap=from==6 && state==0;
    const bool to_ready=state==6 && from>=0 && from<=6;
    if(!forward && !wrap && !to_ready) throw std::logic_error("No transition available");
    if(state==6 && from>=0 && from<=3) unclean_jump_to_ready(g);
    g.state=state;
}
// ScrollGroup::unclean_jump_to_ready 1000C6B0.
void Session::unclean_jump_to_ready(Group& g) {
    if(!g.next || !g.next->object || instance_.removed(*g.next->object)) return;
    g.next->on_exit.clear();
    set_active(*g.next->object,false);
    reuse_pool_.insert({g.next->design,g.next});
}
// ScrollGroup::tick 1000D150 and the per-state "during" callbacks.
void Session::tick(Group& g,bool try_insert) {
    g.try_insert=try_insert;
    switch(g.state) {
    case 0: move_to(g,1);break;                                   // during_copy_element
    case 1: move_to(g,2);break;                                   // during_wait_controll_obj_init
    case 2: configure_element(g,g.next);move_to(g,3);break;       // during_configure_element
    case 3: move_to(g,4);break;                                   // during_dummy_wait_frame
    case 4:                                                       // during_add_element_to_scroller_queue
        set_active(*g.next->object,true);
        g.onscreen.push_back(g.next);
        move_to(g,5);break;
    case 5:                                                       // during_read_bounding_box
        if(g.mode==scrolling) place_insert_point_after_last_element(g);
        move_to(g,6);break;
    case 6:                                                       // during_ready_for_next_element
        g.can_retire=true;
        try_evict(g);
        if(g.try_insert) {if(g.mode==flipping) try_flip(g);else try_insert_after_insert_point(g);}
        break;
    }
    if(g.mode==flipping) try_evict(g);
}
// ScrollGroup::scroll 1000C020 / slide 10008F50.
void Session::scroll(Group& g,unsigned delta) {
    if(g.mode!=scrolling) return;
    slide(g,number("speed",1)*float(delta));
    check_for_on_inside(g);
}
void Session::slide(Group& g,float delta) {
    if(!g.group) return;
    const auto position=instance_.pose()[*g.group].position.value_or(scene::Vec3{});
    if(g.vertical) {
        g.y=float(g.y-double(g.direction/2)*delta);
        set_position(*g.group,position.x,g.y,position.z);
    } else {
        g.x=float(g.x-double(g.direction)*delta);
        set_position(*g.group,g.x,position.y,position.z);
    }
}
// ScrollGroup::shouldRetire 10009CE0.
bool Session::should_retire(const Group& g) const {
    switch(g.direction) {
    case UP: return double(-g.should_retire_limit)<g.y;
    case RIGHT: return double(-g.should_retire_limit)<g.x;
    case LEFT: return !(double(g.should_retire_limit)<=g.x);
    case DOWN: return !(double(g.should_retire_limit)<=g.y);
    default: return false;
    }
}
// ScrollGroup::spliceInAfter 10009DA0.
void Session::splice_in_after(Group& g,const Group& other) {
    g.x=0;g.y=0;
    g.insert_point=other.insert_point;
    g.insert_point[0]+=other.x;
    g.insert_point[1]+=other.y;
}
// ScrollGroup::clear 1000C7F0: onExit commands are dropped, not executed.
void Session::clear(Group& g) {
    reset_insert_point(g);
    move_to(g,6);
    while(!g.onscreen.empty()) {
        auto element=g.onscreen.front();
        element->on_exit.clear();
        set_active(*element->object,false);
        reuse_pool_.insert({element->design,element});
        g.onscreen.pop_front();
    }
}
// ScrollGroup::tryEvict 1000CC40.
void Session::try_evict(Group& g) {
    while(!g.onscreen.empty()) {
        auto oldest=g.onscreen.front();
        bool evict=false;
        if(g.mode==flipping) evict=g.onscreen.size()>1;
        else if(g.vertical) {
            const float half=number("height",50)*0.5f;
            const float relative=oldest->bottom+g.y;
            if(g.direction==UP) evict=!(half>relative);
            else if(g.direction==DOWN) evict=-half>=relative;
        } else {
            const float half=number("width",500)*0.5f;
            const float relative=oldest->back+g.x;
            if(g.direction==LEFT) evict=!(-half<relative);
            else if(g.direction==RIGHT) evict=!(half>relative);
        }
        if(!evict) return;
        for(const auto& command:oldest->on_exit) execute(command);
        oldest->on_exit.clear();
        set_active(*oldest->object,false);
        reuse_pool_.insert({oldest->design,oldest});
        g.onscreen.pop_front();
    }
}
// ScrollGroup::try_insert_after_insert_point 1000EF20.
void Session::try_insert_after_insert_point(Group& g) {
    const float speed=number("speed",1);
    if(!g.vertical) {
        const float half=number("width",500)*0.5f;
        const float dir=float(g.direction);
        float position=g.x+g.insert_point[0];
        const float threshold=float((5.0*speed+half)*dir);
        const float snap=float((speed*4.0+half)*dir);
        if((g.direction==LEFT && position<half) || (g.direction==RIGHT && -half<position)) {
            g.insert_point[0]=snap-g.x;
            position=g.insert_point[0]+g.x;
        }
        if(dir*position>dir*threshold) return;
    } else {
        const float half=number("height",50)*0.5f;
        const float dir=float(g.direction/2);
        float position=g.y+g.insert_point[1];
        const float threshold=float((5.0*speed+half)*dir);
        const float snap=float((speed*4.0+half)*dir);
        if((g.direction==UP && -half<position) || (g.direction==DOWN && position<half)) {
            g.insert_point[1]=snap-g.y;
            position=g.insert_point[1]+g.y;
        }
        if(!(dir*position<=dir*threshold)) return;
    }
    insert_next_element(g);
}
// ScrollGroup::try_flip 1000F0D0.
void Session::try_flip(Group& g) {
    ++g.counter;
    int interval=int(number("flipInterval",500));
    if(!g.onscreen.empty() && g.onscreen.back()->duration!=0) interval=g.onscreen.back()->duration;
    if(g.counter>=interval) {
        g.counter=0;
        g.insert_point[0]=0;g.insert_point[1]=0;
        insert_next_element(g);
    }
}
// ScrollGroup::moveInsertPointForward 10009020.
void Session::move_insert_point_forward(Group& g,float distance) {
    switch(g.direction) {
    case LEFT: g.insert_point[0]+=distance;break;
    case RIGHT: g.insert_point[0]-=distance;break;
    case UP: g.insert_point[1]-=distance;break;
    case DOWN: g.insert_point[1]+=distance;break;
    default: log("ScrollGroup::moveInsertPointForward: Scroller direction not LEFT/RIGHT/UP/DOWN.");
    }
}
// ScrollGroup::insert_next_element 1000E780.
bool Session::insert_next_element(Group& g) {
    if(!g.onscreen.empty()) {
        auto& last=g.onscreen.back();
        for(const auto& command:last->on_inside) execute(command);
        last->on_inside.clear();
    }
    prepare_group(g);
    if(!g.group || instance_.removed(*g.group) || !source_) return false;
    std::string name;
    if(!source_->next_design(name)) {
        if(!g.source_down) log("element source '"+text("source")+"' stalled.");
        g.source_down=true;
        return false;
    }
    g.source_down=false;
    if(name.empty()) {source_->reset();return false;}
    move_to(g,0);
    g.next=std::make_shared<Element>();
    if(const auto pooled=reuse_pool_.find(name);pooled!=reuse_pool_.end()) {
        g.next=pooled->second;
        const auto object=*g.next->object;
        if(instance_.source().containers[object].parent!=g.group) {
            const auto& children=instance_.source().containers[*g.group].children;
            if(children.empty()) instance_.move_container(object,*g.group,TreePlace::first_child);
            else instance_.move_container(object,children.front(),TreePlace::next_sibling);
        }
        reuse_pool_.erase(pooled);
    } else if(name.find('*')!=std::string::npos) {
        log("scroller: design '"+name+"': GEOM location designs are not reconstructed");
        move_to(g,6);
        source_->reset();
        return false;
    } else {
        const auto design=lookup(name);
        if(!design) {
            log("  couldn't find template geom named '"+name+"'");
            move_insert_point_forward(g,number("speed",1)*50.0f);
            move_to(g,6);
            source_->reset();
            return false;
        }
        const auto& children=instance_.source().containers[*g.group].children;
        const auto copy=children.empty()?instance_.copy_container(*design,*g.group,TreePlace::first_child):
                                        instance_.copy_container(*design,children.front(),TreePlace::next_sibling);
        g.next->object=copy;
        g.next->design=name;
        index_parts(copy,g.next->parts);
    }
    auto& next=*g.next;
    next.front=g.insert_point[0];
    next.top=g.insert_point[1];
    next.min_spacing=number("minSpacing",0);
    next.padding=number("padding",0);
    next.duration=0;
    next.on_enter.clear();next.on_inside.clear();next.on_exit.clear();
    set_position(*next.object,g.insert_point[0],g.insert_point[1],g.insert_point[2]);
    g.can_retire=false;
    return true;
}
// ScrollGroup::configure_element 1000DAB0.
void Session::configure_element(Group& g,const std::shared_ptr<Element>& element) {
    std::string part,attribute,value;
    while(source_ && source_->property(part,attribute,value)) {
        if(attribute=="control") log("scroller: 'control' element property (ControlObject in) is not reconstructed");
        else if(attribute=="minSpacing") element->min_spacing=float(atoi_prefix(value));
        else if(attribute=="padding") element->padding=float(atoi_prefix(value));
        else if(attribute=="duration") element->duration=atoi_prefix(value);
        else if(attribute=="onEnter") element->on_enter.push_back(value);
        else if(attribute=="onInside") element->on_inside.push_back(value);
        else if(attribute=="onExit") element->on_exit.push_back(value);
        else {
            std::optional<std::size_t> target;
            if(const auto it=element->parts.find(part);it!=element->parts.end() && !instance_.removed(it->second)) target=it->second;
            if(!target) target=lookup(part);
            if(!target) log("Part '"+part+"' not found");
            if(!set_property(g,target,attribute,value)) log("property setting failed\n");
        }
    }
    for(const auto& command:element->on_enter) execute(command);
    element->on_enter.clear();
}
// ScrollGroup::setProperty 1000D180.
bool Session::set_property(Group&,std::optional<std::size_t> part,const std::string& attribute,std::string value) {
    if(!part) return false;
    if(attribute=="text") {
        if(instance_.source().containers[*part].text_state) instance_.set_text(*part,std::move(value));
        else log("scroller: 'text' property on a non-text geometry");
    } else if(attribute=="DPVariable" || attribute=="DPVarCopy") set_dp_variable(*part,value,false);
    else if(attribute=="DPVarLink") set_dp_variable(*part,value,true);
    else if(attribute=="active") set_active(*part,atoi_prefix(value)!=0);
    else if(attribute=="id" || attribute=="FeedView" || attribute=="FeedActivate" || attribute=="material" ||
            attribute=="texture" || attribute=="geometry")
        log("scroller: element property '"+attribute+"' is not reconstructed");
    else log("Unrecognized attribute '"+attribute+"'");
    return true;
}
// ScrollGroup::setDPVariable 1000A750 and bind_entry 10009120.
void Session::set_dp_variable(std::size_t part,const std::string& value,bool link) {
    const auto& plugins=instance_.source().function_plugins;
    std::optional<std::size_t> plugin;
    bool data_object=false;
    for(std::size_t p=0;p<plugins.size();++p)
        if(plugins[p].container==part && plugins[p].name=="DataObject") {plugin=p;data_object=true;break;}
    if(!plugin) for(std::size_t p=0;p<plugins.size();++p)
        if(plugins[p].container==part && plugins[p].name=="DataStructure") {plugin=p;break;}
    if(!plugin) {log("scroller: creating a DataStructure function for DPVariable is not reconstructed");return;}
    if(!hooks_.send_to_dp || !hooks_.bind_field) {
        log("scroller: DPVariable needs a scene DataPool session; element keeps its authored data");
        return;
    }
    auto entry=instance_.function_string(*plugin,"FieldName").value_or("");
    const auto prefix="scroller_dp_object_"+std::to_string(today_random())+"_";
    if(entry.empty() || !starts_with(entry,prefix)) {
        entry=prefix+std::to_string(object_counter++);
        if(data_object) {
            const auto type=instance_.function_string(*plugin,"TypeStr").value_or("");
            hooks_.send_to_dp("DATA",type+":"+entry+"={};");
        }
        hooks_.bind_field(*plugin,entry);
    }
    const auto action=entry+"="+value+";";
    if(link) hooks_.send_to_dp("LINK",action);
    else {
        hooks_.send_to_dp("LINK","~"+entry+";");
        hooks_.send_to_dp("COPY",action);
    }
}
// ScrollGroup::place_insert_point_after_last_element 1000CA20.
void Session::place_insert_point_after_last_element(Group& g) {
    if(g.onscreen.empty()) return;
    auto& last=*g.onscreen.back();
    std::array<float,6> box{};
    if(hooks_.bounds) if(const auto measured=hooks_.bounds(*last.object)) box=*measured;
    if(!hooks_.bounds) log("scroller: no bounding-box service; elements measure as zero size");
    const float width=box[3]-box[0],height=box[4]-box[1];
    const auto scale=instance_.pose()[*last.object].scaling.value_or(scene::Vec3{1,1,1});
    if(g.vertical) {
        const int d=g.direction/2;
        float extent=scale.y*height+last.padding;
        last.bottom=float(double(d)*extent+last.top);
        if(last.min_spacing>extent) extent=last.min_spacing;
        g.insert_point[1]=float(extent*double(d)+g.insert_point[1]);
    } else {
        float extent=scale.x*width+last.padding;
        last.back=float(double(g.direction)*extent+last.front);
        if(last.min_spacing>extent) extent=last.min_spacing;
        g.insert_point[0]=float(extent*double(g.direction)+g.insert_point[0]);
    }
    for(const auto& plugin:instance_.source().function_plugins)
        if(plugin.container==last.object && plugin.name=="ScrollerAction")
            log("scroller: ScrollerAction element actions are not reconstructed");
}
// ScrollGroup::checkForOnInside 1000BA80: only elements with ScrollerAction wait here.
void Session::check_for_on_inside(Group& g) {
    if(g.mode!=scrolling || g.awaiting_on_inside.empty()) return;
}

} // namespace videlicet::runtime::scroller
