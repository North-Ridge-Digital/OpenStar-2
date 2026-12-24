#include "videlicet/data_action.hpp"
#include "videlicet/datacondition.hpp"
#include <cstdlib>
#include <stdexcept>

namespace videlicet::datapool {
namespace {
struct Parameters {
    const scene::FunctionPlugin& plugin;
    unsigned number(std::string_view name) const {
        for(const auto& p:plugin.parameters) if(p.name==name) {
            if(auto v=std::get_if<bool>(&p.value)) return *v;
            if(auto v=std::get_if<std::uint32_t>(&p.value)) return *v;
            throw std::invalid_argument("invalid "+plugin.name+" numeric parameter: "+std::string(name));
        }
        return 0;
    }
    std::string string(std::string_view name) const {
        for(const auto& p:plugin.parameters) if(p.name==name) {
            if(auto v=std::get_if<std::string>(&p.value);v && v->find('\0')==v->npos) return *v;
            throw std::invalid_argument("invalid "+plugin.name+" string parameter: "+std::string(name));
        }
        return {};
    }
};
const scene::FunctionPlugin& checked(runtime::Instance& instance,std::size_t index,std::string_view name) {
    const auto& plugin=instance.source().function_plugins.at(index);
    if(plugin.name!=name || !plugin.container) throw std::invalid_argument("expected container "+std::string(name));
    if(!plugin.parameter_channels.empty()) throw std::invalid_argument("animated "+std::string(name)+" parameters not implemented");
    const Parameters p{plugin};
    for(auto option:{"IsRemote","IsOther","UseConvTable"})
        if(p.number(option)) throw std::invalid_argument("unsupported "+std::string(name)+" option: "+option);
    (void)instance.visible(*plugin.container);
    return plugin;
}
std::string field_name(const Parameters& p) {
    auto field=p.string("FieldName");
    if(field.empty() || field.find('\0')!=field.npos) throw std::invalid_argument(p.plugin.name+" requires a FieldName");
    return field;
}
}
DataActionBinding::DataActionBinding(runtime::Instance& instance,std::size_t index,Structure& scope,Structure& pool)
    :pool_(pool),handler_([this](auto,auto){scalar();},[this](auto,auto,int first,int last){array(first,last);},false) {
    const Parameters p{checked(instance,index,"DataAction")};
    ignore_=p.number("ignore")!=0;
    handler_.set_notify_on_change(p.number("ValChangeNotify")!=0);
    // Register 10001100 holds "ignore" set across vizDataHandler::Register,
    // parses Action against the now-bound field, then refreshes once.
    handler_.bind(scope,field_name(p));
    expression_.parse(p.string("Action"),handler_.field(),pool_);
    ready_=true;
    handler_.refresh();
}
void DataActionBinding::run(int item) {
    lock_=true;
    try {(void)expression_.execute(pool_,item);}
    catch(...) {lock_=false;throw;}
    lock_=false;
}
void DataActionBinding::scalar() {
    // onDataChange 10001300: currentItem is -1 outside array dispatch -> 0.
    if(!ready_ || lock_ || ignore_) return;
    run(0);
}
void DataActionBinding::array(int first,int last) {
    // onDataChange(vector) 10001380 runs once per item from..to (offset 0);
    // the per-item container switch only affects engine macros.
    if(!ready_ || lock_ || ignore_) return;
    for(int i=first+handler_.offset();i<=last;++i) run(i);
}
DataActionTableBinding::DataActionTableBinding(runtime::Instance& instance,std::size_t index,Structure& scope,Structure& pool)
    :pool_(pool),handler_([this](auto,std::string_view data){if(ready_) run(data,0);},
        [this](auto,std::span<const std::string> data,int first,int last) {
            if(!ready_) return;
            for(int i=first+handler_.offset();i<=last;++i)
                if(i>=0 && static_cast<std::size_t>(i)<data.size()) run(data[static_cast<std::size_t>(i)],i);
        },false) {
    const Parameters p{checked(instance,index,"DataActionTable")};
    numeric_=p.number("isNumeric")!=0;
    for(std::size_t i=0;i<20;++i) {
        values_[i]=p.string("Value"+std::to_string(i+1));
        actions_[i]=p.string("Action"+std::to_string(i+1));
    }
    handler_.set_notify_on_change(p.number("ValChangeNotify")!=0);
    // Register 100011C0: vizDataHandler::Register, then initAllActions parses
    // all 21 expressions against the bound field; onFunctionInit refreshes.
    handler_.bind(scope,field_name(p));
    for(std::size_t i=0;i<20;++i) expressions_[i].parse(actions_[i],handler_.field(),pool_);
    expressions_[20].parse(p.string("DefaultAction"),handler_.field(),pool_);
    ready_=true;
    handler_.refresh();
}
int DataActionTableBinding::find_action(std::string_view data) const {
    for(int i=0;i<20;++i) {
        const auto& value=values_[static_cast<std::size_t>(i)];
        if(value.empty() || actions_[static_cast<std::size_t>(i)].empty()) continue;
        if(numeric_) {
            if(std::atof(std::string(data).c_str())==std::atof(value.c_str())) return i;
        } else if(condition_string_compare(value,data)==0) return i;
    }
    return 20;
}
void DataActionTableBinding::run(std::string_view data,int item) {
    if(lock_) return;
    const auto action=find_action(data);
    lock_=true;
    try {(void)expressions_[static_cast<std::size_t>(action)].execute(pool_,item);}
    catch(...) {lock_=false;throw;}
    lock_=false;
}
}
