#include "videlicet/datatext.hpp"
#include "datapool_integer.hpp"
#include <stdexcept>

namespace videlicet::datapool {
DataTextBinding::DataTextBinding(runtime::Instance& instance,std::size_t plugin_index,Structure& scope)
    :instance_(instance),handler_([this](auto,auto value){update(value);},{},false) {
    const auto& plugin=instance.source().function_plugins.at(plugin_index);
    if(plugin.name!="DataText" || !plugin.container) throw std::invalid_argument("expected container DataText");
    const auto find=[&](std::string_view name)->const scene::PluginParameter* {
        for(const auto& p:plugin.parameters) if(p.name==name) return &p;
        return nullptr;
    };
    const auto number=[&](std::string_view name)->unsigned {
        auto p=find(name);if(!p) return 0;
        if(auto v=std::get_if<std::uint32_t>(&p->value)) return *v;
        if(auto v=std::get_if<bool>(&p->value)) return *v;
        throw std::invalid_argument("invalid DataText numeric parameter");
    };
    const auto string=[&](std::string_view name)->std::string {
        auto p=find(name);if(!p) return {};
        if(auto v=std::get_if<std::string>(&p->value)) {
            if(v->find('\0')!=v->npos) throw std::invalid_argument("NUL in DataText parameter");
            return *v;
        }
        throw std::invalid_argument("invalid DataText string parameter");
    };
    for(auto name:{"IsRemote","IsOther","UseConvTable","RebuildNow"})
        if(number(name)) throw std::invalid_argument("unsupported DataText option: "+std::string(name));
    if(!plugin.parameter_channels.empty()) throw std::invalid_argument("animated DataText options not implemented");
    container_=*plugin.container;
    (void)instance_.text(container_);
    prefix_=string("Prefix");suffix_=string("Suffix");
    trim_=number("TrimOptions")!=0;empty_=number("Empty")!=0;
    remove_until_=number("RemoveUntil")!=0;remove_from_=number("RemoveFrom")!=0;
    choose_entry_=number("ChooseEntry")!=0;choose_bytes_=number("ChooseBytes")!=0;
    if(find("Until")) until_=string("Until");
    if(find("From")) from_=string("From");
    if(find("Delimiter")) delimiter_=string("Delimiter");
    if(find("Range")) range_=string("Range");
    if(find("Number")) entry_=number("Number");
    if(trim_ && choose_entry_ && (entry_<1 || entry_>999)) throw std::invalid_argument("invalid DataText entry number");
    replace_eol_=number("ReplaceEOL")!=0;case_mode_=number("ConvertCase");
    if(case_mode_>4) throw std::invalid_argument("unsupported DataText case mode");
    const auto field=string("FieldName");
    if(field.empty() || field.find_first_of("[]")!=field.npos)
        throw std::invalid_argument("DataText requires a scalar field binding");
    handler_.set_notify_on_change(number("ValChangeNotify")!=0);
    handler_.bind(scope,field);
}
void DataTextBinding::update(std::string_view data) {
    // 10001410: ordered byte-string trimming, affixes, EOL, then ASCII case.
    if(data.find('\0')!=data.npos) throw std::invalid_argument("NUL in DataText value");
    if(trim_) {
        if(remove_until_ && !until_.empty()) {
            const auto pos=data.find(until_);
            if(pos!=data.npos) data.remove_prefix(pos+until_.size());else if(empty_) data={};
        }
        if(remove_from_ && !from_.empty()) {
            const auto pos=data.find(from_);
            if(pos!=data.npos) data=data.substr(0,pos);else if(empty_) data={};
        }
        if(choose_entry_ && !delimiter_.empty()) {
            auto end=data.find(delimiter_);
            if(end==data.npos) {if(empty_) data={};}
            else if(entry_==1) data=data.substr(0,end);
            else {
                std::size_t begin=0;
                for(unsigned entry=1;entry<entry_;++entry) {
                    if(end==data.npos) {begin=data.size();break;}
                    begin=end+delimiter_.size();end=data.find(delimiter_,begin);
                }
                data=data.substr(begin,end==data.npos?data.npos:end-begin);
            }
        }
        if(choose_bytes_ && !range_.empty()) {
            const auto dash=range_.find('-');
            if(dash==range_.npos) data={};
            else {
                const auto begin=std::int64_t(detail::integer_prefix(std::string_view(range_).substr(0,dash)))-1;
                const auto end=std::int64_t(detail::integer_prefix(std::string_view(range_).substr(dash+1)))-1;
                if(begin<0 || end<begin || std::uint64_t(begin)>=data.size()) data={};
                else data=data.substr(static_cast<std::size_t>(begin),static_cast<std::size_t>(end-begin+1));
            }
        }
    }
    std::string result=prefix_+std::string(data)+suffix_;
    if(result.size()>=2048) throw std::length_error("DataText buffer limit");
    if(replace_eol_) for(std::size_t i=0;i+1<result.size();++i)
        if(result[i]=='\\' && result[i+1]=='n') {result[i]='\r';result[++i]='\n';}
    const auto upper=[](char c){return c>='a' && c<='z'?char(c-'a'+'A'):c;};
    const auto lower=[](char c){return c>='A' && c<='Z'?char(c-'A'+'a'):c;};
    bool sentence=false;
    for(std::size_t i=0;i<result.size();++i) {
        auto& c=result[i];
        if(case_mode_==1) c=lower(c);
        else if(case_mode_==2) c=upper(c);
        else if(case_mode_==3) c=(i==0 || result[i-1]==' ')?upper(c):lower(c);
        else if(case_mode_==4) {
            if(i==0) c=upper(c);
            else if(c=='.') sentence=true;
            else if(sentence) {c=upper(c);if(c!=' ') sentence=false;}
            else c=lower(c);
        }
    }
    instance_.set_text(container_,std::move(result));
    // Frame construction currently rebuilds layout; no persistent GEOMETRY
    // invalidation or engine redraw scheduler is claimed by this adapter.
}
}
