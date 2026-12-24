#include "videlicet/control_plugins.hpp"
#include "videlicet/container_reference.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace videlicet::runtime::control {
namespace {
scene::PluginParameter string_parameter(std::string name,std::string value) {return {std::move(name),7,std::move(value)};}
scene::PluginParameter bool_parameter(std::string name,bool value) {return {std::move(name),3,value};}
scene::PluginParameter radio_parameter(std::string name,std::uint32_t value) {return {std::move(name),5,value};}

using Matrix=std::array<float,16>; // column-major, like evMatrix mat[16].
Matrix identity() {Matrix m{};m[0]=m[5]=m[10]=m[15]=1;return m;}
// evMatrix::translate 100016D0: M = M * T(x,y,z).
void translate(Matrix& m,float x,float y,float z) {
    for(int r=0;r<4;++r) m[12+r]+=m[r]*x+m[4+r]*y+m[8+r]*z;
}
// evMatrix::rotate 10001DB0: M = M * Rx * Ry * Rz, degrees; zero angles skipped.
void rotate(Matrix& m,float x,float y,float z) {
    const auto columns=[&](int a,int b,float degrees,bool swap_sign) {
        const float radians=degrees*0.0174532925199433f;
        const float c=std::cos(radians),s=std::sin(radians);
        for(int r=0;r<4;++r) {
            const float va=m[a*4+r],vb=m[b*4+r];
            // Rx/Rz: a' = a c + b s, b' = b c - a s. Ry: a' = a c - b s, b' = a s + b c.
            if(!swap_sign) {m[a*4+r]=va*c+vb*s;m[b*4+r]=vb*c-va*s;}
            else {m[a*4+r]=va*c-vb*s;m[b*4+r]=va*s+vb*c;}
        }
    };
    if(x!=0) columns(1,2,x,false);
    if(y!=0) columns(0,2,y,true);
    if(z!=0) columns(0,1,z,false);
}
// evMatrix::scale 10001C50: zero factors leave that column unchanged.
void scale(Matrix& m,float x,float y,float z) {
    const float f[3]={x,y,z};
    for(int col=0;col<3;++col) if(f[col]!=0) for(int r=0;r<4;++r) m[col*4+r]*=f[col];
}
}

scene::FunctionPlugin control_action_plugin() {
    scene::FunctionPlugin plugin;
    plugin.name="ControlAction";
    // default_field_id (the registered default of field_id/description/action)
    // is the empty string.
    plugin.parameters={
        string_parameter("field_id",""),
        string_parameter("description",""),
        bool_parameter("expert_mode",false),
        string_parameter("input","0"),
        bool_parameter("on_value_change",false),
        radio_parameter("action_method",0),
        string_parameter("action",""),
    };
    return plugin;
}

std::vector<std::string> split_actions(std::string_view s) {
    constexpr std::string_view sep=";";
    std::vector<std::string> result;
    auto first_not_of=s.find_first_not_of(sep,0);
    auto first_of=s.find_first_of(sep,first_not_of);
    while(first_not_of!=std::string_view::npos) {
        while(first_of!=std::string_view::npos) {
            if(first_of==0 || s[first_of-1]!='\\') break;
            first_of=s.find_first_of(sep,first_of+1);
        }
        result.emplace_back(s.substr(first_not_of,first_of==std::string_view::npos?std::string_view::npos:first_of-first_not_of));
        first_not_of=first_of==std::string_view::npos?std::string_view::npos:s.find_first_not_of(sep,first_of);
        first_of=first_not_of==std::string_view::npos?std::string_view::npos:s.find_first_of(sep,first_not_of);
    }
    return result;
}

std::string resolve_variables(std::string action,std::string_view scene_id) {
    constexpr std::string_view find="THIS_SCENE";
    for(std::size_t i=0;;) {
        const auto at=action.find(find,i);
        if(at==std::string::npos) break;
        action.replace(at,find.size(),scene_id);
        i=at+scene_id.size();
    }
    return action;
}

std::optional<ControlActionDispatch> control_action_input(ControlActionState& state,const Instance& instance,
                                                          std::size_t plugin,std::string_view scene_id) {
    const auto input=instance.function_string(plugin,"input").value_or("");
    std::optional<ControlActionDispatch> dispatch;
    if(!instance.function_bool(plugin,"on_value_change").value_or(false) || input!=state.previous) {
        ControlActionDispatch d;
        d.method=instance.function_integer(plugin,"action_method").value_or(0);
        for(auto& action:split_actions(instance.function_string(plugin,"action").value_or("")))
            d.actions.push_back(resolve_variables(std::move(action),scene_id));
        dispatch=std::move(d);
    }
    state.previous=input;
    return dispatch;
}

std::vector<std::size_t> i2_scroller_plugins(const Instance& instance) {
    std::vector<std::size_t> result;
    const auto& plugins=instance.source().function_plugins;
    for(std::size_t p=0;p<plugins.size();++p)
        if(plugins[p].name=="I2Scroller" && plugins[p].container && !instance.removed(*plugins[p].container)) result.push_back(p);
    return result;
}

I2ScrollerSession::I2ScrollerSession(Instance& instance,std::size_t plugin,I2ScrollerHooks hooks)
    :instance_(instance),plugin_(plugin),hooks_(std::move(hooks)) {
    const auto& p=instance_.source().function_plugins.at(plugin);
    if(p.name!="I2Scroller" || !p.container) throw std::invalid_argument("not a container-owned I2Scroller plugin");
    container_=*p.container;
}

// CI2Scroller::OnCommand 10003AB0.
void I2ScrollerSession::command(int id) {
    if(id==1) {ready_to_reinit_=true;return;}
    if(id!=2) return;
    if(instance_.function_integer(plugin_,"Mode").value_or(0)!=0) {
        const int previous=scrolled_++;
        if(previous<=0) {
            if(instance_.function_bool(plugin_,"VariableSpeed").value_or(false)) set_variable_speed();
        } else {
            // HideOnEndContainer when valid, otherwise the plugin's own container.
            instance_.set_visible(hide_on_end().value_or(container_),false);
        }
    } else if(ready_to_reinit_) ready_to_fire_=true;
}

// CI2Scroller::OnExecPerField 10003910.
void I2ScrollerSession::field() {
    if(!ready_to_fire_) return;
    if(instance_.removed(container_)) {log("I2Scroller: node is not valid.");return;}
    if(!instance_.source().containers[container_].geometry_kind) {log("I2Scroller: get_geometry failed for the plugin's container.");return;}
    const auto command=hooks_.geometry_object(container_)+"*reinitialize INVOKE";
    if(hooks_.execute && hooks_.execute(command)) {ready_to_fire_=false;ready_to_reinit_=false;}
    else log("I2Scroller: failed to send_command: '1 "+command+"'.");
}

// HideOnEndContainer holds a container reference. At runtime the plugin sees
// "#<object id>" (atoi of text+1); the saved scene form "T0/..." names the
// same container through the scene tree.
std::optional<std::size_t> I2ScrollerSession::hide_on_end() const {
    for(const auto& parameter:instance_.source().function_plugins[plugin_].parameters) {
        if(parameter.name!="HideOnEndContainer") continue;
        const auto* text=std::get_if<std::string>(&parameter.value);
        if(!text || text->empty()) return std::nullopt;
        try {
            if(const auto found=scene::numeric_container_reference(instance_.source(),*text);found && !instance_.removed(*found))
                return found;
        } catch(const std::exception&) {}
        log("I2Scroller: HideOnEndContainer '"+*text+"' does not resolve; hiding the plugin's own container");
        return std::nullopt;
    }
    return std::nullopt;
}

// OnCommand 2, Mode != 0, first scroll event with VariableSpeed.
void I2ScrollerSession::set_variable_speed() {
    const auto& source=instance_.source();
    // CONTAINER::local, level_down, next, level_down.
    std::optional<std::size_t> cont;
    if(const auto& children=source.containers[container_].children;!children.empty()) {
        const auto& siblings=children;
        const auto at=std::find(siblings.begin(),siblings.end(),children.front());
        if(at+1!=siblings.end()) {
            const auto& grand=source.containers[*(at+1)].children;
            if(!grand.empty()) cont=grand.front();
        }
    }
    // An invalid CONTAINER leaves the zero-initialized evVertex3D corners.
    std::array<float,6> box{};
    Matrix m=identity();
    if(cont) {
        if(hooks_.bounds) if(const auto b=hooks_.bounds(*cont)) box=*b;
        const auto& pose=instance_.pose()[*cont];
        const auto p=pose.position.value_or(scene::Vec3{});
        const auto r=pose.rotation.value_or(scene::Vec3{});
        const auto s=pose.scaling.value_or(scene::Vec3{1,1,1});
        const auto c=pose.center.value_or(scene::Vec3{});
        // CVizmapsCommon::Transform 10001330.
        translate(m,p.x,p.y,p.z);rotate(m,r.x,r.y,r.z);scale(m,s.x,s.y,s.z);translate(m,c.x,c.y,c.z);
    } else log("I2Scroller: VariableSpeed element container not found; measuring zero width");
    // CVizmapsCommon::GetContainerFrame 100010F0: eight corners through M.
    float left=3.4e38f,right=-3.4e38f;
    for(int i=0;i<8;++i) {
        const float x=(i&1)?box[3]:box[0],y=(i&2)?box[4]:box[1],z=(i&4)?box[5]:box[2];
        const float tx=m[0]*x+m[4]*y+m[8]*z+m[12];
        left=std::min(left,tx);right=std::max(right,tx);
    }
    const float width=right-left;
    const auto& values=instance_.geometry_parameters(container_);
    const auto scroller_width=values.find("width");
    if(scroller_width==values.end() || !values.contains("speed")) {
        log("I2Scroller: the plugin's container has no Scroller width/speed parameters");return;
    }
    const float scroll_amount=scroller_width->second+width;
    const float fields=float(instance_.function_integer(plugin_,"ScrollTime").value_or(1800));
    float speed=scroll_amount/fields;
    const float max_speed=instance_.function_float(plugin_,"MaxSpeed").value_or(20.0f);
    const float min_speed=instance_.function_float(plugin_,"MinSpeed").value_or(0.001f);
    if(speed>=max_speed) speed=max_speed;
    if(speed<=min_speed) speed=min_speed;
    instance_.set_geometry_parameter(container_,"speed",speed);
}

} // namespace videlicet::runtime::control
