#include "videlicet/data_driver.hpp"
#include "datapool_integer.hpp"
#include "videlicet/datetime_formatter.hpp"
#include "videlicet/container_reference.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <stdexcept>
namespace videlicet::datapool {
DataDriverBinding::DataDriverBinding(runtime::Instance& instance,std::size_t index,Structure& scope,runtime::DirectorTriggerDispatch dispatch,std::shared_ptr<runtime::ConvertCaseContext> case_context)
    :instance_(instance),plugin_(index),case_context_(std::move(case_context)),handler_([this](auto,auto value){update(value);},{},false) {
    const auto& p=instance.source().function_plugins.at(index);kind_=p.name;
    // DataKeyFrame2.evp is the same class (decompile byte-identical to DataKeyFrame.evp); only getPluginName differs.
    if(kind_=="DataKeyFrame2") kind_="DataKeyFrame";
    if(!p.container) throw std::invalid_argument("data driver requires container");
    owner_=*p.container;
    const auto number=[&](std::string_view name,double fallback=0) {
        for(const auto& param:p.parameters) if(param.name==name) {
            if(auto v=std::get_if<bool>(&param.value)) return double(*v);
            if(auto v=std::get_if<std::uint32_t>(&param.value)) return double(*v);
            if(auto v=std::get_if<float>(&param.value)) return double(*v);
            throw std::invalid_argument("invalid data driver number");
        }return fallback;
    };
    const auto string=[&](std::string_view name) {
        for(const auto& param:p.parameters) if(param.name==name) {
            if(auto v=std::get_if<std::string>(&param.value)) return *v;
            throw std::invalid_argument("invalid data driver string");
        }return std::string{};
    };
    for(auto name:{"IsRemote","UseConvTable"}) if(number(name)) throw std::invalid_argument("nonlocal/converted data driver unsupported");
    if(number("IsOther")) {
        // vizPluginData::getCurrentContainer 100154F0: WhichOther 0/1/2 climb
        // one/two/three parents; 3 uses the RemoteContainer resolved by
        // setRemoteContainer 10014980 (api get_objectid path, or #object id),
        // falling back to the plugin's own container when unresolved.
        if(kind_!="DataKeyFrame") throw std::invalid_argument("unsupported data driver target");
        const auto which=number("WhichOther");
        if(which==0 || which==1 || which==2) {
            for(int step=0;step<(which==0?1:which==1?2:3);++step) {
                const auto parent=instance.source().containers.at(owner_).parent;
                if(!parent) throw std::invalid_argument("DataKeyFrame target has no parent");
                owner_=*parent;
            }
        } else if(which==3) {
            const auto path=string("RemoteContainer");
            if(path.starts_with('#')) throw std::invalid_argument("DataKeyFrame remote object id not reconstructed");
            if(const auto target=scene::numeric_container_reference(instance.source(),path)) owner_=*target;
        } else throw std::invalid_argument("unsupported data driver target");
    }
    for(const auto& lane:p.parameter_channels)
        if(kind_!="DataAnim" || (lane.name!="IntValue" && lane.name!="FloatValue"))
            throw std::invalid_argument("animated data driver configuration unsupported");
    if(kind_=="DataAnim") {
        const auto mode=number("AnimType");
        if(mode!=0 && mode!=1) throw std::invalid_argument("unsupported DataAnim mode");
        mode_=static_cast<unsigned>(mode);
        if((mode_==0 && !instance.function_integer(index,"IntValue")) ||
           (mode_==1 && !instance.function_float(index,"FloatValue")))
            throw std::invalid_argument("missing typed DataAnim value");
    } else if(kind_=="DataNumber") {
        const auto choice=[&](std::string_view name,unsigned maximum,double fallback=0) {
            const auto value=number(name,fallback);
            if(!std::isfinite(value) || value<0 || value>maximum || value!=std::floor(value))
                throw std::invalid_argument("invalid DataNumber formatting option");
            return static_cast<unsigned>(value);
        };
        negative_=choice("negative",2);decimal_places_=choice("decimal_places",6);
        decimal_separator_=choice("decimal_sep",1)==0?'.':',';
        thousand_separator_=choice("separator_1000",1,1)==0?'.':',';
        replace_zero_=number("replace_zero")!=0;force_fraction_=number("force_fraction")!=0;
        group_thousands_=number("use_1000_separator")!=0;
        for(const auto& param:p.parameters) if(param.name=="replace_zero_string") zero_text_=string("replace_zero_string");
        prefix_=string("Prefix");suffix_=string("Suffix");
        (void)instance.text(owner_);
        range_=ScalarRange(number("dataMin"),number("dataMax",100),number("valMin"),number("valMax",100),number("clampData")!=0);
    } else if(kind_=="DataParameter") {
        parameter_=string("paramName");
        if(number("paramType")==1) {
            const auto name=string("functionName");
            if((name!="DateTimeFormatter" || parameter_!="InputString") &&
               (name!="DirectorTrigger" || parameter_!="InputValue") &&
               (name!="ConvertCase" || parameter_!="text") &&
               (name!="TFxWrite" || parameter_!="Text"))
                throw std::invalid_argument("DataParameter function callback not implemented");
            std::optional<std::size_t> target;
            for(std::size_t i=0;i<instance.source().function_plugins.size();++i) {
                const auto& f=instance.source().function_plugins[i];
                if(f.container==owner_ && f.name==name) {
                    if(target) throw std::invalid_argument("ambiguous DataParameter function target");
                    target=i;
                }
            }
            if(!target || !(name=="ConvertCase"?instance.function_multiline(*target,parameter_).has_value():
                            name=="TFxWrite"?(instance.function_multiline(*target,parameter_).has_value() ||
                                              instance.function_string(*target,parameter_).has_value()):
                            instance.function_string(*target,parameter_).has_value()))
                throw std::invalid_argument("missing DataParameter string target");
            function_target_=*target;mode_=1;
            if(name=="TFxWrite") mode_=3; // TextFxWrite.evp Text: PLUGIN_CHANGED_CALLBACK 10001E50 invalidates the stored progress, the next field rewrites the text
            else if(name=="DateTimeFormatter") (void)runtime::date_time_options(instance,function_target_);
            else if(name=="DirectorTrigger") director_trigger_=std::make_unique<runtime::DirectorTrigger>(instance,function_target_,std::move(dispatch));
            else {
                if(!case_context_) throw std::invalid_argument("ConvertCase requires font-code context");
                runtime::validate_convert_case(instance,function_target_);mode_=2;
            }
        } else {
            if(number("paramType")!=0) throw std::invalid_argument("DataParameter target kind unsupported");
            // Known SDK float registrations, not inference from float storage.
            const auto& c=instance.source().containers.at(owner_);
            if(c.plugin_names!=std::vector<std::string>{"Ring"} ||
                (parameter_!="Angle" && parameter_!="Rotation" && parameter_!="InnerRadius" && parameter_!="OuterRadius"))
                throw std::invalid_argument("DataParameter registration type not reconstructed");
            range_=ScalarRange(number("dataMin"),number("dataMax",100),number("valMin"),number("valMax",100),number("clamp")!=0);
        }
    } else if(kind_=="DataRotation") {
        const auto mode=number("Format",2);
        if(!std::isfinite(mode) || mode<0 || mode>std::numeric_limits<std::uint32_t>::max() || mode!=std::floor(mode))
            throw std::invalid_argument("invalid DataRotation format");
        mode_=static_cast<unsigned>(mode);incremental_=number("incremental")!=0;
        range_=ScalarRange(number("dataMin"),number("dataMax",100),number("rotMin"),number("rotMax",100),number("clamp")!=0);
    } else if(kind_=="DataPosition") {
        // onDataChange 10001820: Formats 0-6 are X/Y/Z/XY/XZ/YZ/XYZ. The
        // geographic/sphere formats 7-9 (geo_llz2rs, radius) are not reconstructed.
        const auto mode=number("Format",1);
        if(mode<0 || mode>6 || mode!=std::floor(mode)) throw std::invalid_argument("DataPosition geographic formats not reconstructed");
        mode_=static_cast<unsigned>(mode);incremental_=number("incremental")!=0;
        const bool clamp=number("clamp")!=0;
        range_=ScalarRange(number("dataMin"),number("dataMax",100),number("posMin"),number("posMax",100),clamp);
        // onFunctionInit 100014D0 / setRanges 10014CF0 / normalizeData 10014F00:
        // with "separate", slots 0/1/2 take the X/Y/Z ranges; otherwise every
        // axis normalizes through slot 0 (the common data/position range).
        if(number("separate")) for(auto axis:{"X","Y","Z"}) {
            const std::string a(axis),lower(1,char(a[0]-'X'+'x'));
            axis_ranges_.emplace_back(number(lower+"Min"),number(lower+"Max",100),number("pos"+a+"Min"),number("pos"+a+"Max",100),clamp);
        }
    } else if(kind_=="DataKeyFrame") {
        // Aux_onDataChange 10001600 / onDataChange 10001B20. Key time and the
        // reset-key director jump are not reconstructed (unused in the corpus).
        if(number("hasTime") || !string("ResetKeyframe").empty())
            throw std::invalid_argument("DataKeyFrame key time/reset not reconstructed");
        has_value_=number("hasValue",1)!=0;
        const auto format=number("Format");
        if(format<0 || format>6 || format!=std::floor(format)) throw std::invalid_argument("invalid DataKeyFrame format");
        mode_=static_cast<unsigned>(format);
        key_=string("Keyframe");if(key_.empty()) throw std::invalid_argument("empty DataKeyFrame name");
        // search_keyframe misses are a silent -1 return at data time; this only
        // surfaces ambiguous or unreconstructed key types early.
        (void)instance.named_key(owner_,key_);
        range_=ScalarRange(number("dataMin"),number("dataMax",100),number("valMin"),number("valMax",100),number("clampData")!=0);
    } else throw std::invalid_argument("unsupported data driver");
    const auto field=string("FieldName");
    if(field.empty() || field.find_first_of("/[]:")!=field.npos || field.find('\0')!=field.npos)
        throw std::invalid_argument("data driver requires direct scalar field");
    handler_.set_notify_on_change(number("ValChangeNotify")!=0);handler_.bind(scope,field);
    // Object registration can resolve an ancestor/root field instead of a
    // member in the requested scope. Use the actual mutable binding target.
    field_=const_cast<Value*>(handler_.field());if(!field_) throw std::invalid_argument("data driver missing scalar");
}
void DataDriverBinding::per_frame() {
    if(kind_!="DataAnim" || !instance_.source().function_plugins[plugin_].stored_flag) return;
    char text[100];
    if(mode_==0) {
        const auto value=instance_.function_integer(plugin_,"IntValue").value();
        if(!virgin_ && value==previous_int_) return;
        std::snprintf(text,sizeof(text),"%d",value);field_->set(text);previous_int_=value;
    } else {
        const auto value=instance_.function_float(plugin_,"FloatValue").value();
        if(!std::isfinite(value)) throw std::invalid_argument("nonfinite DataAnim");
        if(!virgin_ && value==previous_float_) return;
        std::snprintf(text,sizeof(text),"%f",value);field_->set(text);previous_float_=value;
    }
    virgin_=false;
}
void DataDriverBinding::param_changed(const std::string& parameter) {
    if(kind_!="DataKeyFrame") return;
    if(parameter!="dataMin" && parameter!="dataMax" && parameter!="valMin" && parameter!="valMax" && parameter!="clampData") return;
    const auto number=[&](const char* name,float fallback) {return instance_.function_float(plugin_,name).value_or(fallback);};
    bool clamp=false;
    if(const auto flag=instance_.function_bool(plugin_,"clampData")) clamp=*flag;
    else if(const auto integer=instance_.function_integer(plugin_,"clampData")) clamp=*integer!=0;
    range_=ScalarRange(number("dataMin",0),number("dataMax",100),number("valMin",0),number("valMax",100),clamp);
    handler_.refresh();
}
void DataDriverBinding::update(std::string_view text) {
    if(kind_=="DataAnim") return;
    if(text.find('\0')!=text.npos) throw std::invalid_argument("NUL in numeric data");
    if(kind_=="DataRotation") {
        const auto previous=instance_.pose()[owner_].rotation.value_or(scene::Vec3{});
        auto result=previous;const std::string input(text);int count=0;
        switch(mode_) {
        case 0:result.x=range_.normalize(static_cast<float>(std::atof(input.c_str())));break;
        case 1:result.y=range_.normalize(static_cast<float>(std::atof(input.c_str())));break;
        case 2:result.z=range_.normalize(static_cast<float>(std::atof(input.c_str())));break;
        case 3:
            count=std::sscanf(input.c_str(),"%f %f",&result.x,&result.y);
            result.x=range_.normalize(result.x);result.y=range_.normalize(result.y);
            if(count==1) result.y=result.x;
            break;
        case 4:
            count=std::sscanf(input.c_str(),"%f %f",&result.x,&result.z);
            result.x=range_.normalize(result.x);result.z=range_.normalize(result.z);
            if(count==1) result.z=result.x;
            break;
        case 5:
            count=std::sscanf(input.c_str(),"%f %f",&result.y,&result.z);
            result.y=range_.normalize(result.y);result.z=range_.normalize(result.z);
            if(count==1) result.z=result.y;
            break;
        case 6:
            count=std::sscanf(input.c_str(),"%f %f %f",&result.x,&result.y,&result.z);
            result.x=range_.normalize(result.x);
            if(count>1) result.y=range_.normalize(result.y);
            if(count>2) result.z=range_.normalize(result.z);
            break;
        default:break;
        }
        if(incremental_) {result.x+=previous.x;result.y+=previous.y;result.z+=previous.z;}
        instance_.set_plugin_rotation(owner_,result);return;
    }
    if(kind_=="DataParameter" && (mode_==1 || mode_==2 || mode_==3)) {
        // SDK string types 7/8 bypass numeric normalization; FUNCTION::set
        // notifies the target function's OnChanged callback.
        if(director_trigger_) {director_trigger_->input(std::string(text));return;}
        if(mode_==2) {runtime::update_convert_case_input(instance_,function_target_,std::string(text),*case_context_);return;}
        if(mode_==3) {
            // The effect reads Text at draw time (text_write_output); FUNCTION::set stores the string.
            if(instance_.function_multiline(function_target_,parameter_)) instance_.set_function_multiline(function_target_,parameter_,std::string(text));
            else instance_.set_function_string(function_target_,parameter_,std::string(text));
            return;
        }
        runtime::update_date_time_input(instance_,function_target_,std::string(text));return;
    }
    const std::string terminated(text);float value=0;
    if(kind_=="DataPosition") {
        // onDataChange 10001820. A short parse copies the first normalized
        // component into the missing one (XY: Y=X; XZ/YZ: Z=first), except
        // XYZ, which leaves unparsed axes at the current position.
        const auto normalize=[&](float input,unsigned axis) {
            return axis_ranges_.empty()?range_.normalize(input):axis_ranges_[axis].normalize(input);
        };
        const auto previous=instance_.pose()[owner_].position.value_or(scene::Vec3{});
        auto result=previous;
        float a=0,b=0,c=0;
        switch(mode_) {
        case 0: result.x=normalize(static_cast<float>(std::atof(terminated.c_str())),0);break;
        case 1: result.y=normalize(static_cast<float>(std::atof(terminated.c_str())),1);break;
        case 2: result.z=normalize(static_cast<float>(std::atof(terminated.c_str())),2);break;
        case 3: {
            a=result.x;b=result.y;
            const int n=std::sscanf(terminated.c_str(),"%f %f",&a,&b);
            result.x=normalize(a,0);result.y=normalize(b,1);
            if(n==1) result.y=result.x;
            break;
        }
        case 4: {
            a=result.x;c=result.z;
            const int n=std::sscanf(terminated.c_str(),"%f %f",&a,&c);
            result.x=normalize(a,0);result.z=normalize(c,2);
            if(n==1) result.z=result.x;
            break;
        }
        case 5: {
            b=result.y;c=result.z;
            const int n=std::sscanf(terminated.c_str(),"%f %f",&b,&c);
            result.y=normalize(b,1);result.z=normalize(c,2);
            if(n==1) result.z=result.y;
            break;
        }
        case 6: {
            a=result.x;b=result.y;c=result.z;
            const int n=std::sscanf(terminated.c_str(),"%f %f %f",&a,&b,&c);
            result.x=normalize(a,0);
            if(n>1) result.y=normalize(b,1);
            if(n>2) result.z=normalize(c,2);
            break;
        }
        default: break;
        }
        if(incremental_) {result.x+=previous.x;result.y+=previous.y;result.z+=previous.z;}
        instance_.set_plugin_position(owner_,result);
        return;
    }
    if(kind_=="DataKeyFrame") {
        if(!has_value_ || text.empty()) return;
        const auto key=instance_.named_key(owner_,key_);
        if(!key) return;
        float in[3]{};
        const int count=std::sscanf(terminated.c_str(),"%f %f %f",&in[0],&in[1],&in[2]);
        if(count<1) return;
        if(key->type==2) {
            instance_.set_named_key_value(owner_,key_,{static_cast<float>(range_.normalize_integer(detail::integer_prefix(text)))});
            return;
        }
        // Format picks the XYZ components written from successive data values;
        // a float key only ever receives its first ("x") slot.
        float out[3]{key->value[0],key->type==6?key->value[1]:0,key->type==6?key->value[2]:0};
        const auto need=[&](int n){return count>=n;};
        switch(mode_) {
        case 0: out[0]=range_.normalize(in[0]);break;
        case 1: out[1]=range_.normalize(in[0]);break;
        case 2: out[2]=range_.normalize(in[0]);break;
        case 3: case 4: if(!need(2)) return;out[0]=range_.normalize(in[0]);out[1]=range_.normalize(in[1]);break;
        case 5: if(!need(2)) return;out[1]=range_.normalize(in[0]);out[2]=range_.normalize(in[1]);break;
        case 6: if(!need(3)) return;
            for(int i=0;i<3;++i) out[i]=range_.normalize(in[i]);
            break;
        }
        if(key->type==6) instance_.set_named_key_value(owner_,key_,{out[0],out[1],out[2]});
        else instance_.set_named_key_value(owner_,key_,{out[0]});
        return;
    } else value=static_cast<float>(std::atof(terminated.c_str()));
    value=range_.normalize(value);
    if(kind_=="DataNumber") {
        // DataNumber::onDataChange 100013A0: replacement precedes rounding
        // and bypasses prefix/suffix. Fraction rounds separately with carry.
        if(!std::isfinite(value)) throw std::invalid_argument("nonfinite DataNumber");
        if(replace_zero_ && std::abs(double(value))<double(0.000001f)) {
            if(zero_text_.size()>=100) throw std::length_error("DataNumber buffer limit");
            instance_.set_text(owner_,zero_text_);return;
        }
        const auto magnitude=std::abs(double(value));
        if(magnitude>std::numeric_limits<std::int32_t>::max()) throw std::out_of_range("DataNumber integer overflow");
        auto whole=static_cast<std::int64_t>(magnitude);
        unsigned power=1;for(unsigned i=0;i<decimal_places_;++i) power*=10;
        auto fraction=static_cast<unsigned>((magnitude-double(whole))*power+0.5);
        if(fraction==power) {fraction=0;++whole;}
        if(whole>std::numeric_limits<std::int32_t>::max()) throw std::out_of_range("DataNumber integer overflow");
        const bool signed_negative=value<0 && (whole!=0 || (fraction!=0 && decimal_places_!=0));
        auto digits=std::to_string(whole);
        if(group_thousands_) for(auto pos=static_cast<int>(digits.size())-3;pos>0;pos-=3)
            digits.insert(static_cast<std::size_t>(pos),1,thousand_separator_);
        auto result=prefix_;
        if(signed_negative && negative_!=2) result+=negative_==0?'-':'(';
        result+=digits;
        if(decimal_places_>0 && (fraction>0 || force_fraction_)) {
            const auto decimals=std::to_string(fraction);
            result+=decimal_separator_;
            result.append(decimal_places_-decimals.size(),'0');result+=decimals;
        }
        if(signed_negative && negative_==1) result+=')';
        result+=suffix_;
        if(result.size()>=100) throw std::length_error("DataNumber buffer limit");
        instance_.set_text(owner_,std::move(result));
    } else if(kind_=="DataParameter") instance_.set_geometry_parameter(owner_,parameter_,value);
}
}
