#include "videlicet/data_time.hpp"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bit>
#include <cerrno>
#include <cstdlib>
#include <cstdio>
#include <limits>
#include <stdexcept>

namespace videlicet::datapool {
namespace {
constexpr std::int64_t epoch=116444736000000000LL,day_ticks=864000000000LL;
FILETIME file_time(std::int64_t ticks) {
    const auto bits=std::bit_cast<std::uint64_t>(ticks);
    return {static_cast<DWORD>(bits),static_cast<DWORD>(bits>>32)};
}
std::int64_t ticks(const DataTimeCalendar& c) {
    if(c.year>65535 || c.month>12 || c.day>31 || c.hour>23 || c.minute>59 || c.second>59 || c.millisecond>999)
        throw std::out_of_range("invalid DataTime calendar");
    SYSTEMTIME st{static_cast<WORD>(c.year),static_cast<WORD>(c.month),0,static_cast<WORD>(c.day),
        static_cast<WORD>(c.hour),static_cast<WORD>(c.minute),static_cast<WORD>(c.second),static_cast<WORD>(c.millisecond)};
    FILETIME ft{};
    if(!SystemTimeToFileTime(&st,&ft)) throw std::out_of_range("DataTime calendar outside FILETIME range");
    return std::bit_cast<std::int64_t>((std::uint64_t(ft.dwHighDateTime)<<32)|ft.dwLowDateTime);
}
std::string digits(unsigned n,unsigned width=0) {
    auto s=std::to_string(n);if(s.size()<width) s.insert(0,width-s.size(),'0');return s;
}
template<std::size_t N> void names(std::array<std::string,N>& out,const std::string& text) {
    std::vector<std::string> entries;
    for(std::size_t start=0;start<text.size() && entries.size()<N;) {
        start=text.find_first_not_of(",|;",start);if(start==text.npos) break;
        const auto end=text.find_first_of(",|;",start);
        entries.push_back(text.substr(start,end==text.npos?text.size()-start:end-start));
        if(end==text.npos) break;
        start=end+1;
    }
    if(entries.size()==N) std::copy(entries.begin(),entries.end(),out.begin());
}
}
DataTimeCalendar machine_calendar(runtime::WallTime now) {
    const auto ms=std::chrono::floor<std::chrono::milliseconds>(now.time_since_epoch()).count();
    if(ms> (std::numeric_limits<std::int64_t>::max()-epoch)/10000 || ms< -epoch/10000)
        throw std::out_of_range("DataTime wall time outside FILETIME range");
    const auto ft=file_time(ms*10000+epoch);SYSTEMTIME utc{},local{};
    if(!FileTimeToSystemTime(&ft,&utc) || !SystemTimeToTzSpecificLocalTime(nullptr,&utc,&local))
        throw std::out_of_range("DataTime machine time conversion failed");
    return {local.wYear,local.wMonth,local.wDay,local.wHour,local.wMinute,local.wSecond,local.wMilliseconds};
}
std::string DataTimeBinding::text(const char* name,std::string fallback) const {
    const auto& p=instance_.source().function_plugins.at(plugin_);
    for(const auto& param:p.parameters) if(param.name==name) {
        if(auto value=instance_.function_string(plugin_,name)) return *value;
        throw std::invalid_argument("invalid DataTime string parameter");
    }
    return fallback;
}
int DataTimeBinding::number(const char* name,int fallback) const {
    const auto& p=instance_.source().function_plugins.at(plugin_);
    for(const auto& param:p.parameters) if(param.name==name) {
        if(auto value=instance_.function_integer(plugin_,name)) return *value;
        if(auto value=std::get_if<bool>(&param.value)) return *value;
        throw std::invalid_argument("invalid DataTime integer parameter");
    }
    return fallback;
}
DataTimeBinding::DataTimeBinding(runtime::Instance& instance,std::size_t plugin,Structure& scope,
        Structure& pool,std::shared_ptr<DataTimeContext> context)
    :instance_(instance),plugin_(plugin),scope_(scope),pool_(pool),context_(std::move(context)),
     handler_([this](auto,auto data){update(data);},{},false) {
    const auto& p=instance.source().function_plugins.at(plugin);
    if(p.name!="DataTime" || !p.container || *p.container>=instance.source().containers.size() || !context_)
        throw std::invalid_argument("DataTime requires container and module context");
    if(!p.parameter_channels.empty()) throw std::invalid_argument("animated DataTime configuration not implemented");
    for(auto name:{"IsRemote","IsOther","UseConvTable"}) if(number(name))
        throw std::invalid_argument("remote/other/converted DataTime input not implemented");
    init_names();init_fields();
    handler_.set_notify_on_change(number("ValChangeNotify")!=0);
    const auto field=text("FieldName");
    if(!field.empty()) {
        if(field.find_first_of("[]")!=field.npos) throw std::invalid_argument("DataTime array input not implemented");
        handler_.bind(scope_,field);
        check_local_scope();
    }
}
void DataTimeBinding::reset() {previous_.fill(-1);}
void DataTimeBinding::init_names() {
    days_={"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};
    months_={"January","February","March","April","May","June","July","August","September","October","November","December"};
    for(unsigned h=0;h<24;++h) hours_[h]=digits(h,number("LeadingZero")?2:0);
    for(auto name:{"DayNames","MonthNames","HourNames"}) if(text(name).size()>=1000)
        throw std::invalid_argument("DataTime names exceed native buffer");
    names(days_,text("DayNames"));names(months_,text("MonthNames"));names(hours_,text("HourNames"));reset();
}
void DataTimeBinding::init_fields() {
    outputs_.fill({});input_=nullptr;input_parent_=nullptr;input_name_.clear();reset();
    Structure* output=&pool_;
    if(number("VarScope")==0) {
        const Field* field=handler_.field();
        if(!field) field=scope_.get_field(text("FieldName"));
        if(!field || !field->parent()) return;
        input_=field;input_parent_=field->parent();input_name_=field->name();output=input_parent_;
    }
    const auto prefix=text("VarPrefix","T1");
    if(prefix.size()>88 || prefix.find_first_of("/:[]")!=prefix.npos || prefix.find('\0')!=prefix.npos)
        throw std::invalid_argument("unsupported DataTime output prefix");
    const char* suffixes[]{"DAY","HOUR","HOUR_SHORT","AMPM","HOURNAME","MIN","SEC","MSEC",
        "FHOUR","WEEKDAY","DAYNAME","MONTH","MONTHNAME","YEAR","RELDAY","RELDAYNAME"};
    for(unsigned i=0;i<outputs_.size();++i) {
        const auto name=prefix+"_"+suffixes[i];auto* field=output->get_field(name);
        if(!field && number("VarScope")!=0) field=&output->add(std::make_unique<Value>(name));
        if(!field) continue; // Local getField does not create missing variables.
        auto* value=dynamic_cast<Value*>(field);
        if(!value || value->size()!=1) throw std::invalid_argument("DataTime output requires scalar field");
        outputs_[i]=std::static_pointer_cast<Value>(output->retain_field(*value));
    }
}
void DataTimeBinding::check_local_scope() {
    if(number("VarScope")!=0) return;
    const Field* field=handler_.field();
    // During registration the bridge publishes before setting its back-pointer.
    if(!field) field=scope_.get_field(text("FieldName"));
    if(!field || field!=input_ || field->parent()!=input_parent_ || field->name()!=input_name_) init_fields();
}
void DataTimeBinding::publish(unsigned i,const std::string& value) {
    // Retain across recursive callbacks which may reset this binding's outputs.
    const auto field=outputs_.at(i);if(field) field->set(value);
}
void DataTimeBinding::update(std::optional<std::string_view> data) {
    check_local_scope();
    auto local=context_->now();const bool machine=number("inputIsLocalTime")!=0;
    std::int64_t timestamp;
    if(machine) timestamp=ticks(local);
    else {
        if(data) {
            if(data->find('\0')!=data->npos) throw std::invalid_argument("NUL in DataTime input");
            const std::string s(*data);errno=0;char* end=nullptr;
            const auto parsed=std::strtoll(s.c_str(),&end,10);
            if(errno==ERANGE) throw std::out_of_range("DataTime input integer overflow");
            context_->previous_input=parsed;
        }
        const auto resolution=number("Res",1);
        const std::uint64_t factor=resolution==0?600000000:resolution==1?10000000:resolution==2?10000:1;
        // x86 __allmul/add wrap at 64 bits. Avoid signed C++ overflow.
        timestamp=std::bit_cast<std::int64_t>(std::bit_cast<std::uint64_t>(context_->previous_input)*factor+epoch);
    }
    constexpr std::uint64_t units[]{day_ticks,36000000000ULL,600000000,10000000,10000};
    const auto offset_field=number("offsetField",1);
    if(offset_field>=0 && offset_field<5)
        timestamp=std::bit_cast<std::int64_t>(std::bit_cast<std::uint64_t>(timestamp)+
            static_cast<std::uint64_t>(static_cast<std::int64_t>(number("offset")))*units[offset_field]);
    if(timestamp<0) timestamp=0;
    const auto ft=file_time(timestamp);SYSTEMTIME c{};
    if(!FileTimeToSystemTime(&ft,&c) || c.wYear<1900 || c.wYear>2999)
        throw std::out_of_range("DataTime year outside safe native number tables");
    local.hour=local.minute=local.second=local.millisecond=0;
    const auto midnight=ticks(local);
    const unsigned width=number("LeadingZero")?2:0;
    if(previous_[0]!=c.wDay) {publish(0,digits(c.wDay));previous_[0]=c.wDay;}
    bool time_changed=false;
    if(previous_[1]!=c.wHour) {
        publish(1,digits(c.wHour,width));publish(2,digits(c.wHour%12?c.wHour%12:12,width));
        publish(3,c.wHour<12?"AM":"PM");publish(4,hours_[c.wHour]);previous_[1]=c.wHour;time_changed=true;
    }
    if(previous_[2]!=c.wMinute) {publish(5,digits(c.wMinute,width));previous_[2]=c.wMinute;time_changed=true;}
    if(previous_[3]!=c.wSecond) {publish(6,digits(c.wSecond,width));previous_[3]=c.wSecond;time_changed=true;}
    if(previous_[4]!=c.wMilliseconds) {publish(7,digits(c.wMilliseconds,width?3:0));previous_[4]=c.wMilliseconds;time_changed=true;}
    if(time_changed) {
        char buffer[100];std::snprintf(buffer,sizeof(buffer),"%f",c.wHour+c.wMinute/60.0+c.wSecond/3600.0);
        publish(8,buffer); // Original explicitly uses zero for the millisecond term.
    }
    if(previous_[5]!=c.wDayOfWeek) {publish(9,digits(c.wDayOfWeek+1));publish(10,days_[c.wDayOfWeek]);previous_[5]=c.wDayOfWeek;}
    if(previous_[6]!=c.wMonth) {publish(11,digits(c.wMonth));publish(12,months_[c.wMonth-1]);previous_[6]=c.wMonth;}
    if(previous_[7]!=c.wYear) {
        const auto suffix=digits(c.wYear-(c.wYear>=2000?2000:1900),3).substr(1);
        publish(13,std::string(c.wYear>=2000?"20":"19")+suffix);previous_[7]=c.wYear;
    }
    const auto relative=timestamp<midnight?-1-(midnight-timestamp)/day_ticks:(timestamp-midnight)/day_ticks;
    publish(14,std::to_string(relative));
    publish(15,relative==-1?"Yesterday":relative==0?"Today":relative==1?"Tomorrow":days_[c.wDayOfWeek]);
    // Original never updates prev_rel_day: preserve repeated notifications.
}
void DataTimeBinding::per_frame() {
    check_local_scope();
    if(number("inputIsLocalTime") && (number("UpdateMode")==1 || previous_[3]==-1)) update({});
}
void DataTimeBinding::action(unsigned handle) {
    if(handle==0) init_names();else if(handle==1) reset();
}
void DataTimeBinding::parameter_changed(unsigned handle) {
    if(handle<=1) init_fields();
    reset();update({});
}
}
