#include "theme_remap.hpp"

namespace videlicet::artist::theme {

namespace {
struct Entry {
    std::string_view option;
    OptionClass cls;
};
constexpr Entry kOptions[] = {
    {"-foreground", OptionClass::fg},
    {"-fg", OptionClass::fg},
    {"-disabledforeground", OptionClass::fg},
    {"-insertbackground", OptionClass::fg},
    {"-highlightcolor", OptionClass::fg},
    {"-background", OptionClass::bg},
    {"-bg", OptionClass::bg},
    {"-highlightbackground", OptionClass::bg},
    {"-troughcolor", OptionClass::bg},
    {"-readonlybackground", OptionClass::bg},
    {"-disabledbackground", OptionClass::bg},
    {"-buttonbackground", OptionClass::bg},
    {"-activeforeground", OptionClass::active_fg},
    {"-activebackground", OptionClass::active_bg},
    {"-selectforeground", OptionClass::select_fg},
    {"-selectbackground", OptionClass::select_bg},
    {"-inactiveselectbackground", OptionClass::select_bg},
    {"-selectcolor", OptionClass::select},
    {"-fill", OptionClass::ink},
    {"-outline", OptionClass::ink},
    {"-activefill", OptionClass::ink},
    {"-activeoutline", OptionClass::ink},
    {"-disabledfill", OptionClass::ink},
    {"-disabledoutline", OptionClass::ink},
};
constexpr const char* kClassNames[class_count] = {"fg", "bg", "activefg", "activebg", "selectfg", "selectbg", "select", "ink"};
}  // namespace

int option_class(std::string_view option) {
    if (option.size() < 3 || option[0] != '-') return -1;
    for (const auto& e : kOptions)
        if (e.option == option) return static_cast<int>(e.cls);
    return -1;
}

int class_from_name(std::string_view name) {
    for (int i = 0; i < class_count; ++i)
        if (name == kClassNames[i]) return i;
    return -1;
}

const char* class_name(int cls) { return cls >= 0 && cls < class_count ? kClassNames[cls] : "?"; }

bool scans_subcommand(std::string_view sub) {
    // configure and its abbreviations down to "conf" (Tix writes `config`), the item / entry forms, and the verbs that take options
    if (sub.size() >= 4 && std::string_view("configure").starts_with(sub)) return true;
    if (sub.size() >= 8 && std::string_view("itemconfigure").starts_with(sub)) return true;
    if (sub.size() >= 9 && std::string_view("entryconfigure").starts_with(sub)) return true;
    return sub == "create" || sub == "add" || sub == "tag" || sub == "style";
}

void Remapper::set_table(int cls, std::vector<std::pair<std::string, std::string>> pairs) {
    auto& t = tables_.at(static_cast<std::size_t>(cls));
    t.clear();
    for (auto& [from, to] : pairs) t[std::move(from)] = std::move(to);
}

void Remapper::clear() {
    for (auto& t : tables_) t.clear();
}

const std::string* Remapper::lookup(std::string_view option, std::string_view value) const {
    const int cls = option_class(option);
    if (cls < 0) return nullptr;
    const auto& t = tables_[static_cast<std::size_t>(cls)];
    const auto it = t.find(std::string(value));
    return it == t.end() ? nullptr : &it->second;
}

int Remapper::remap(std::vector<std::string>& words, std::size_t first) const {
    int replaced = 0;
    for (std::size_t i = first; i + 1 < words.size(); ++i) {
        const int cls = option_class(words[i]);
        if (cls < 0) continue;
        if (census) census(cls, words[i], words[i + 1]);
        const auto& t = tables_[static_cast<std::size_t>(cls)];
        const auto it = t.find(words[i + 1]);
        if (it != t.end()) {
            words[i + 1] = it->second;
            ++replaced;
        }
        ++i;  // the value is not an option name
    }
    return replaced;
}

}  // namespace videlicet::artist::theme
