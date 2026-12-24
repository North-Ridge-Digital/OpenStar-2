#include "videlicet/data_clock.hpp"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdio>
#include <stdexcept>

namespace videlicet::datapool {
namespace {
SYSTEMTIME calendar(const DataTimeCalendar& c,FILETIME& ft) {
    if(c.year>65535 || c.month>12 || c.day>31 || c.hour>23 || c.minute>59 || c.second>59 || c.millisecond>999)
        throw std::out_of_range("invalid DataClock calendar");
    SYSTEMTIME st{static_cast<WORD>(c.year),static_cast<WORD>(c.month),0,static_cast<WORD>(c.day),
        static_cast<WORD>(c.hour),static_cast<WORD>(c.minute),static_cast<WORD>(c.second),static_cast<WORD>(c.millisecond)};
    // Local civil time encoded directly as FILETIME, deliberately not UTC.
    if(!SystemTimeToFileTime(&st,&ft) || !FileTimeToSystemTime(&ft,&st))
        throw std::out_of_range("DataClock calendar outside FILETIME range");
    return st;
}
std::array<unsigned,7> components(const SYSTEMTIME& c) {
    return {c.wHour,c.wMinute,c.wSecond,c.wMonth,c.wYear,c.wDay,c.wDayOfWeek};
}
std::string digits(unsigned n,bool padded=false) {
    auto s=std::to_string(n);if(padded && s.size()<2) s.insert(0,1,'0');return s;
}
}
int DataClockBinding::number(const char* name,int fallback) const {
    if(auto value=instance_.function_bool(plugin_,name)) return *value;
    return fallback;
}
DataClockBinding::DataClockBinding(runtime::Instance& instance,std::size_t plugin,Structure& pool,
        std::shared_ptr<DataTimeContext> context)
    :instance_(instance),plugin_(plugin),context_(std::move(context)) {
    const auto& p=instance.source().function_plugins.at(plugin);
    if(p.name!="DataClock" || !context_) throw std::invalid_argument("DataClock requires module clock context");
    if(!p.parameter_channels.empty()) throw std::invalid_argument("animated DataClock options not implemented");
    const char* names[]{"HOURS","HOURS_SHORT","MINS","SECS","MILISECS","COUNTER","LOCAL_TIME",
        "YEAR","MONTH","DAY","WEEKDAY","MONTH_NAME","DAY_NAME","AMPM"};
    for(unsigned i=0;i<outputs_.size();++i) {
        auto* field=pool.get_field(names[i]);
        if(!field) field=&pool.add(std::make_unique<Value>(names[i]));
        auto* value=dynamic_cast<Value*>(field);
        if(!value || value->size()!=1) throw std::invalid_argument("DataClock output requires scalar field");
        outputs_[i]=std::static_pointer_cast<Value>(pool.retain_field(*value));
    }
    FILETIME ft{};previous_=components(calendar(context_->now(),ft));
    for(auto& v:previous_) v=static_cast<WORD>(v-1);
}
void DataClockBinding::publish(unsigned index,const std::string& value) {
    const auto field=outputs_.at(index);field->set(value);
}
void DataClockBinding::per_frame() {
    FILETIME ft{};const auto c=calendar(context_->now(),ft);
    const auto current=components(c);
    const auto changed=[&](unsigned i){return previous_[i]!=current[i];};
    if(changed(0)) {
        publish(0,digits(c.wHour,number("LeadingZeroAll",1)!=0));
        publish(13,c.wHour<12?"AM":"PM");
        publish(1,digits(c.wHour%12?c.wHour%12:12,number("LeadingZeroAll",1)!=0));
    }
    if(changed(1)) publish(2,digits(c.wMinute,number("LeadingZeroAll",1)||number("LeadingZeroMinsSecs")));
    if(changed(2)) publish(3,digits(c.wSecond,number("LeadingZeroAll",1)||number("LeadingZeroMinsSecs")));
    static constexpr const char* months[]{"January","February","March","April","May","June","July","August","September","October","November","December"};
    static constexpr const char* days[]{"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};
    if(changed(3)) {publish(8,digits(c.wMonth));publish(11,months[c.wMonth-1]);}
    if(changed(4)) publish(7,digits(c.wYear));
    if(changed(5)) publish(9,digits(c.wDay));
    if(changed(6)) {publish(10,digits(c.wDayOfWeek+1));publish(12,days[c.wDayOfWeek]);}
    publish(4,digits(c.wMilliseconds));
    char buffer[64];std::snprintf(buffer,sizeof(buffer),"%.3f",c.wSecond+60*(c.wMinute+60*c.wHour)+c.wMilliseconds/1000.0);
    publish(5,buffer);
    publish(6,std::to_string((std::uint64_t(ft.dwHighDateTime)<<32)|ft.dwLowDateTime));
    previous_=current;
    // The current replay path redraws every frame; native SCENE::redraw has
    // no additional scheduling effect until on-demand rendering is introduced.
}
void DataClockBinding::parameter_changed(unsigned handle) {
    if(handle==0 && number("LeadingZeroAll",1)) instance_.set_function_bool(plugin_,"LeadingZeroMinsSecs",false);
    else if(handle==1 && number("LeadingZeroMinsSecs")) instance_.set_function_bool(plugin_,"LeadingZeroAll",false);
    // Original does not reset cached components or republish on option changes.
}
}
