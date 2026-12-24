#include "videlicet/datapool_conversion.hpp"
#include <stdexcept>

namespace videlicet::datapool {
namespace {
std::string_view lookup_key(std::string_view text) {
    // 10001100 copies through a 1024-byte C buffer. Reject overflow safely.
    text=text.substr(0,text.find('\0'));
    if(text.size()>=1024) throw std::invalid_argument("DataPool conversion key too long");
    while(!text.empty() && (text.front()==' ' || text.front()=='\t')) text.remove_prefix(1);
    // Assembly compares a sign-extended char to 0x6372, not CR (0x0d).
    while(!text.empty() && (text.back()==' ' || text.back()=='\t' || text.back()=='\n')) text.remove_suffix(1);
    return text;
}
}
void ConversionTables::install(std::string name,Entries entries) {
    tables_.insert_or_assign(std::move(name),std::move(entries));
}
std::string ConversionTables::convert(std::string_view table,std::string_view value) const {
    const auto found=tables_.find(lookup_key(table));
    if(found==tables_.end()) return {};
    const auto& entries=found->second;
    auto entry=entries.find(lookup_key(value));
    if(entry==entries.end()) entry=entries.find("__DEFAULT__");
    return entry==entries.end()?std::string{}:entry->second;
}
}
