#pragma once
#include <functional>
#include <string>
#include <string_view>
#include <cstdint>
namespace videlicet::runtime {
class Instance;
struct ConvertedCase {std::string output;std::string stored_input;};
// Share one context across scenes for the native plugin-module font-code cache.
// The host supplies MAIN*CONFIGURATION*FONT_CODE, not a scene-specific fallback.
class ConvertCaseContext {
public:
    explicit ConvertCaseContext(std::function<std::string()> query);
    ConvertedCase convert(std::string_view input,std::int32_t mode);
private:
    std::function<std::string()> query_;
    std::string cached_code_;
    const std::string& font_code();
};
void validate_convert_case(const Instance&,std::size_t plugin);
void update_convert_case_input(Instance&,std::size_t plugin,std::string input,ConvertCaseContext&);
}
