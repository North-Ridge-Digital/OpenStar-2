#include "videlicet/event_section.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace videlicet::runtime {
bool event_between(const std::vector<scene::EventKey>& keys,double from,double to) {
    if(!std::isfinite(from) || !std::isfinite(to)) throw std::invalid_argument("nonfinite section boundary");
    if(from>to) std::swap(from,to);
    for(const auto& key:keys) {
        if(!std::isfinite(key.time)) throw std::invalid_argument("nonfinite event time");
        if(key.time>from && key.time<to &&
           std::abs(float(key.time)-float(from))>0.01f &&
           std::abs(float(key.time)-float(to))>0.01f) return true;
    }
    return false;
}
std::optional<EventSection> named_event_section(const std::vector<scene::EventKey>& keys,
                                              std::string_view from,std::string_view to) {
    // Forward candidates across all source matches precede the reverse fallback.
    for(std::size_t i=0;i<keys.size();++i) if(keys[i].name==from)
        for(std::size_t j=i+1;j<keys.size();++j) if(keys[j].name==to && !event_between(keys,keys[i].time,keys[j].time))
            return EventSection{keys[i].time,keys[j].time};
    for(std::size_t i=0;i<keys.size();++i) if(keys[i].name==from)
        for(std::size_t j=i;j>0;) {
            --j;
            if(keys[j].name==to && !event_between(keys,keys[i].time,keys[j].time))
                return EventSection{keys[i].time,keys[j].time};
        }
    return {};
}
}
