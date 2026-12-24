#pragma once
#include <map>
#include <string>
#include <string_view>

namespace videlicet::datapool {
// Lookup over already loaded tables. Original file parsing is separate work.
class ConversionTables {
public:
    using Entries=std::map<std::string,std::string,std::less<>>;
    void install(std::string name,Entries entries);
    std::string convert(std::string_view table,std::string_view value) const;
private:
    std::map<std::string,Entries,std::less<>> tables_;
};
}
