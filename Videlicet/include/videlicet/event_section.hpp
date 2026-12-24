#pragma once
#include "videlicet/scene.hpp"
#include <optional>
#include <string_view>
namespace videlicet::runtime {
struct EventSection {double from=0,to=0;};
bool event_between(const std::vector<scene::EventKey>& keys,double from,double to);
// AN_CHANNEL_EVENT::search_key_trio_style, both selectors named. Names exclude '$'.
std::optional<EventSection> named_event_section(const std::vector<scene::EventKey>& keys,
                                              std::string_view from,std::string_view to);
}
