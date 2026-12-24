#include "videlicet/datacondition.hpp"
#include <stdexcept>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace videlicet::datapool {
int condition_string_compare(std::string_view a,std::string_view b) {
    if(a.find('\0')!=a.npos || b.find('\0')!=b.npos) throw std::invalid_argument("NUL in condition string");
    // 10001030 ignores one extra terminal LF only when lengths differ by one.
    if(a.size()==b.size()+1 && a.ends_with('\n')) a.remove_suffix(1);
    else if(b.size()==a.size()+1 && b.ends_with('\n')) b.remove_suffix(1);
    return a.compare(b);
}
int condition_number_compare(std::string_view a,std::string_view b,float precision) {
    if(a.find('\0')!=a.npos || b.find('\0')!=b.npos || !std::isfinite(precision))
        throw std::invalid_argument("invalid numeric condition input");
    // compNumberFunc 100010D0: atof prefixes (blank/non-numeric => zero).
    const double left=std::atof(std::string(a).c_str()),right=std::atof(std::string(b).c_str());
    if(!std::isfinite(left) || !std::isfinite(right)) throw std::invalid_argument("nonfinite numeric condition");
    const double difference=left-right;
    if(precision<0 && std::abs(difference)<=std::abs(precision)) return 0;
    return difference<0?-1:difference>0?1:0;
}
DataConditionBinding::DataConditionBinding(runtime::Instance& instance,std::size_t index,Structure& scope,Structure& pool)
    :pool_(pool),handler_([this](auto,auto data){update(data);},{},false) {
    const auto& p=instance.source().function_plugins.at(index);
    if(p.name!="DataCondition" || !p.container) throw std::invalid_argument("expected local DataCondition");
    (void)instance.visible(*p.container);
    const auto number=[&](std::string_view name,unsigned fallback=0)->unsigned {
        for(const auto& v:p.parameters) if(v.name==name) {
            if(auto n=std::get_if<bool>(&v.value)) return *n;
            if(auto n=std::get_if<std::uint32_t>(&v.value)) return *n;
            throw std::invalid_argument("invalid DataCondition numeric parameter");
        }
        return fallback;
    };
    const auto string=[&](std::string_view name)->std::string {
        for(const auto& v:p.parameters) if(v.name==name) {
            if(auto s=std::get_if<std::string>(&v.value);s && s->find('\0')==s->npos) return *s;
            throw std::invalid_argument("invalid DataCondition string parameter");
        }
        return {};
    };
    for(auto name:{"IsRemote","IsOther","UseConvTable","CompareVectors"})
        if(number(name)) throw std::invalid_argument("unsupported DataCondition option: "+std::string(name));
    format_=number("Format");
    if(format_>1 || !p.parameter_channels.empty())
        throw std::invalid_argument("only static scalar DataCondition is implemented");
    for(const auto& v:p.parameters) if(v.name=="Precision") {
        auto value=std::get_if<float>(&v.value);
        if(!value || !std::isfinite(*value) || *value<0) throw std::invalid_argument("invalid DataCondition precision");
        precision_=*value;
    }
    condition_=number("Condition",3);
    if(condition_>8) throw std::invalid_argument("unsupported DataCondition predicate");
    else_enabled_=number("ElseEnable")!=0;
    once_=number("doOnce")!=0;
    const auto field=string("FieldName");
    if(field.empty()) throw std::invalid_argument("DataCondition requires a FieldName");
    handler_.set_notify_on_change(number("ValChangeNotify")!=0);
    // Register 100014D0 / onFunctionInit 100013C0: bind, then parse the
    // argument (param 2), Action (6) and ElseAction (8), then refresh.
    handler_.bind(scope,field);
    argument_.parse(string("Arguments"),handler_.field(),pool_);
    action_.parse(string("Action"),handler_.field(),pool_);
    else_action_.parse(string("ElseAction"),handler_.field(),pool_);
    ready_=true;
    handler_.refresh();
}
int DataConditionBinding::compare(std::string_view data,std::string_view argument,float precision) const {
    return format_==1?condition_string_compare(data,argument):condition_number_compare(data,argument,precision);
}
void DataConditionBinding::execute_action(bool matched) {
    // executeAction 100015B0: doOnce skips an unchanged result; a false
    // result without Else only records it.
    if(once_ && previous_==int(matched)) return;
    locked_=true;
    try {
        if(matched) (void)action_.execute(pool_,0);
        else if(else_enabled_) (void)else_action_.execute(pool_,0);
    } catch(...) {locked_=false;throw;}
    locked_=false;previous_=matched;
}
void DataConditionBinding::update(std::string_view data) {
    if(!ready_ || locked_) return;
    if(condition_==6) {execute_action(true);return;}
    if(condition_==7) {execute_action(false);return;}
    const auto argument=argument_.evaluate(0);
    switch(condition_) {
        // 8: evaluated argument is true unless it starts with '0' (empty => true).
        case 8:execute_action(argument.empty() || argument.front()!='0');return;
        case 5: {
            // sscanf "%s %s" bounds; precision is not negated here.
            std::istringstream words(argument);std::string low,high;words>>low>>high;
            execute_action(compare(data,low,precision_)>=0 && compare(data,high,precision_)<0);
            return;
        }
        default:break;
    }
    // Only equality negates precision (fchs at 10001AB6).
    const auto comparison=compare(data,argument,condition_==4?-precision_:precision_);
    switch(condition_) {
        case 0:execute_action(comparison<0);break;
        case 1:execute_action(comparison>0);break;
        case 2:execute_action(comparison<=0);break;
        case 3:execute_action(comparison>=0);break;
        case 4:execute_action(comparison==0);break;
    }
}
}
