#include "videlicet/data_in_range.hpp"
#include <cstdlib>
#include <stdexcept>

namespace videlicet::datapool {
namespace {
ValueRange parse_range(std::string text) {
    ValueRange range;
    if(text.empty()) return range;
    // Every delimiter is overwritten with NUL during the scan; the last
    // occurrence of each kind wins.
    std::optional<std::size_t> open,close,comma,equals;
    for(std::size_t i=0;i<text.size();++i) {
        const char ch=text[i];
        if(ch=='(' || ch=='[') {open=i;range.left_inclusive=ch!='(';}
        else if(ch==')' || ch==']') {close=i;range.right_inclusive=ch!=')';}
        else if(ch==',') comma=i;
        else if(ch=='=') equals=i;
        else continue;
        text[i]='\0';
    }
    if(!open || !close || !comma || !equals) return range;
    const auto terminated=[&](std::size_t at){return std::string(text.c_str()+at);};
    range.left=static_cast<float>(std::atof(terminated(*open+1).c_str()));
    range.right=static_cast<float>(std::atof(terminated(*comma+1).c_str()));
    range.value=terminated(*equals+1);
    return range;
}
double number(const scene::FunctionPlugin& plugin,std::string_view name) {
    for(const auto& p:plugin.parameters) if(p.name==name) {
        if(auto v=std::get_if<bool>(&p.value)) return *v;
        if(auto v=std::get_if<std::uint32_t>(&p.value)) return *v;
        throw std::invalid_argument("invalid DataInRange numeric parameter: "+std::string(name));
    }
    return 0;
}
std::string string(const scene::FunctionPlugin& plugin,std::string_view name) {
    for(const auto& p:plugin.parameters) if(p.name==name) {
        if(auto v=std::get_if<std::string>(&p.value);v && v->find('\0')==v->npos) return *v;
        throw std::invalid_argument("invalid DataInRange string parameter: "+std::string(name));
    }
    return {};
}
}

const std::string* ValueRange::check(float f) const {
    const double v=f;
    if(double(left)>v || double(right)<v || !value) return nullptr;
    if((double(left)<v && double(right)>v) || (left_inclusive && double(left)==v)) return &*value;
    if(right_inclusive && double(right)==v) return &*value;
    return nullptr;
}

std::vector<ValueRange> parse_ranges(std::string_view text) {
    std::vector<ValueRange> ranges;
    for(std::size_t at=0;at<text.size();) {
        const auto end=text.find(';',at);
        if(end==text.npos) break; // unterminated description is not added
        const auto segment=text.substr(at,end-at);
        if(segment.size()>=128) throw std::invalid_argument("DataInRange description exceeds its 128-byte buffer");
        if(segment.empty() || segment.front()!='#') ranges.push_back(parse_range(std::string(segment)));
        at=end+1;
    }
    return ranges;
}

DataInRangeBinding::DataInRangeBinding(runtime::Instance& instance,std::size_t index,Structure& scope,Structure& pool)
    :pool_(pool),handler_([this](auto,auto data){update(data);},{},false) {
    const auto& plugin=instance.source().function_plugins.at(index);
    if(plugin.name!="DataInRange" || !plugin.container) throw std::invalid_argument("expected container DataInRange");
    if(!plugin.parameter_channels.empty()) throw std::invalid_argument("animated DataInRange parameters not implemented");
    for(auto option:{"IsRemote","IsOther","UseConvTable"})
        if(number(plugin,option)) throw std::invalid_argument("unsupported DataInRange option: "+std::string(option));
    result_=string(plugin,"result");
    global_=number(plugin,"resScope")!=0;
    ranges_=parse_ranges(string(plugin,"ranges"));
    const auto field=string(plugin,"FieldName");
    if(field.empty()) throw std::invalid_argument("DataInRange requires a FieldName");
    handler_.set_notify_on_change(number(plugin,"ValChangeNotify")!=0);
    handler_.bind(scope,field);
    handler_.refresh(); // onFunctionInit 10001320
}
void DataInRangeBinding::update(std::string_view data) {
    // onDataChange 100015D0.
    Field* target=nullptr;
    if(global_) target=pool_.get_field(result_);
    else {
        const auto* field=handler_.field();
        if(!field) return;
        auto* parent=field->parent();
        if(!parent || !parent->parent()) return; // empty parent full path
        target=parent->get_field(result_);
    }
    auto* result=dynamic_cast<Value*>(target);
    if(!result) return;
    const auto value=static_cast<float>(std::atof(std::string(data).c_str()));
    for(const auto& range:ranges_) if(const auto* text=range.check(value)) {result->set(*text);return;}
}
}
