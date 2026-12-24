#include "videlicet/datakeytime.hpp"
#include "videlicet/container_reference.hpp"
#include <stdexcept>
namespace videlicet::datapool {
DataKeyTimeBinding::DataKeyTimeBinding(runtime::Instance& instance,std::size_t index,Structure& scope,double period)
    :instance_(instance),period_(period),handler_([this](auto,auto text) {
        const auto time=key_time_seconds(text,range_,seconds_,period_);
        if(time && !key_.empty()) instance_.retime_named_key(target_,key_,static_cast<float>(*time));
    },{},false) {
    const auto& p=instance.source().function_plugins.at(index);
    if(p.name!="DataKeyTime" || !p.container || !p.parameter_channels.empty())
        throw std::invalid_argument("expected static local DataKeyTime");
    const auto number=[&](std::string_view name,double fallback=0) {
        for(const auto& v:p.parameters) if(v.name==name) {
            if(auto n=std::get_if<bool>(&v.value)) return double(*n);
            if(auto n=std::get_if<std::uint32_t>(&v.value)) return double(*n);
            if(auto n=std::get_if<float>(&v.value)) return double(*n);
            throw std::invalid_argument("invalid DataKeyTime numeric parameter");
        }
        return fallback;
    };
    const auto string=[&](std::string_view name) {
        for(const auto& v:p.parameters) if(v.name==name) {
            if(auto s=std::get_if<std::string>(&v.value)) return *s;
            throw std::invalid_argument("invalid DataKeyTime string parameter");
        }
        return std::string{};
    };
    if(number("KeyType")!=0 || number("IsRemote") || number("UseConvTable"))
        throw std::invalid_argument("unsupported DataKeyTime mode");
    target_=*p.container;
    if(number("IsOther")) {
        // vizPluginData::getCurrentContainer 100154F0: WhichOther 0/1/2 climb one/two/three
        // parents; 3 uses the RemoteContainer path (numeric T0/n/n form).
        const auto which=number("WhichOther");
        if(which==0 || which==1 || which==2) {
            for(int step=0;step<(which==0?1:which==1?2:3);++step) {
                const auto parent=instance.source().containers.at(target_).parent;
                if(!parent) throw std::invalid_argument("DataKeyTime target has no parent");
                target_=*parent;
            }
        } else if(which==3) {
            const auto path=string("RemoteContainer");
            if(path.starts_with('#')) throw std::invalid_argument("DataKeyTime remote object id not reconstructed");
            if(const auto remote=scene::numeric_container_reference(instance.source(),path)) target_=*remote;
        } else throw std::invalid_argument("unsupported DataKeyTime target");
    }
    key_=string("Keyframe");
    if(key_.find('\0')!=key_.npos) throw std::invalid_argument("NUL in DataKeyTime key name");
    range_=ScalarRange(float(number("dataTimeMin")),float(number("dataTimeMax",100)),
                       float(number("valTimeMin")),float(number("valTimeMax",100)),number("clamp")!=0);
    seconds_=number("timeFormat")==1;
    (void)key_time_seconds("",range_,seconds_,period_); // Validate clock even before data arrives.
    // KeyType 0 looks up `$<Keyframe>` on the current container's animation (callback 100013A0). Every
    // family that names keys is covered; a duplicate name across families is rejected, not guessed.
    if(!key_.empty()) (void)instance.named_key(target_,key_);
    const auto field=string("FieldName");
    if(field.empty() || field.find_first_of("/[]:")!=field.npos)
        throw std::invalid_argument("DataKeyTime requires direct scalar field");
    handler_.set_notify_on_change(number("ValChangeNotify")!=0);
    handler_.bind(scope,field);
}
}
