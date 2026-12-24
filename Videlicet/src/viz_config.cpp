#include "videlicet/viz_config.hpp"
#include <array>
#include <fstream>

namespace videlicet::runtime {
namespace {
constexpr std::array<std::string_view,6> font_codes{"DEFAULT","JIS","SJIS","EUC","UNICODE","UTF_8"};
}
std::optional<std::string> viz_cfg_value(const std::filesystem::path& config_directory,std::string_view key) {
    std::ifstream config(config_directory/"VIZ.cfg");
    for(std::string line;std::getline(config,line);) {
        const auto eq=line.find('=');
        if(eq==std::string::npos) continue;
        auto name=line.substr(0,eq);
        name.erase(0,name.find_first_not_of(" \t"));
        name.erase(name.find_last_not_of(" \t")+1);
        if(name!=key) continue;
        auto value=line.substr(eq+1);
        value.erase(0,value.find_first_not_of(" \t"));
        value.erase(value.find_last_not_of(" \t\r")+1);
        return value;
    }
    return std::nullopt;
}
std::optional<std::string> viz_cfg_section_value(const std::filesystem::path& config_directory,std::string_view section,std::string_view key) {
    std::ifstream config(config_directory/"VIZ.cfg");
    bool inside=false;
    for(std::string line;std::getline(config,line);) {
        while(!line.empty() && (line.back()=='\r' || line.back()==' ')) line.pop_back();
        if(line.rfind("SECTION ",0)==0) {inside=line.substr(8)==section;continue;}
        if(!inside) continue;
        const auto eq=line.find('=');
        if(eq==std::string::npos) continue;
        auto name=line.substr(0,eq);
        name.erase(0,name.find_first_not_of(" \t"));
        name.erase(name.find_last_not_of(" \t")+1);
        if(name!=key) continue;
        auto value=line.substr(eq+1);
        value.erase(0,value.find_first_not_of(" \t"));
        return value;
    }
    return std::nullopt;
}
std::optional<std::string> font_code_token(std::string_view stored) {
    for(std::size_t i=0;i<font_codes.size();++i)
        if(stored==std::to_string(i)) return std::string(font_codes[i]);
    return std::nullopt;
}
bool valid_font_code_token(std::string_view token) {
    for(const auto code:font_codes) if(code==token) return true;
    return false;
}
}
