// UI themes (docs/ARTIST_THEMES.md): the Tcl-free colour remap the host applies to the scripts' explicit widget colours (src/artist/theme_remap.cpp).
#include "theme_remap.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace videlicet::artist::theme;

namespace {
void require(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}

void classes() {
    require(option_class("-background") == int(OptionClass::bg) && option_class("-bg") == int(OptionClass::bg), "background options");
    require(option_class("-fg") == int(OptionClass::fg) && option_class("-disabledforeground") == int(OptionClass::fg), "foreground options");
    require(option_class("-selectcolor") == int(OptionClass::select), "selectcolor");
    require(option_class("-selectbackground") == int(OptionClass::select_bg) && option_class("-selectforeground") == int(OptionClass::select_fg), "selection");
    require(option_class("-activebackground") == int(OptionClass::active_bg), "active background");
    require(option_class("-fill") == int(OptionClass::ink) && option_class("-outline") == int(OptionClass::ink), "canvas items");
    require(option_class("-text") < 0 && option_class("-relief") < 0 && option_class("red") < 0 && option_class("-") < 0, "not colour options");
    for (int c = 0; c < class_count; ++c) require(class_from_name(class_name(c)) == c, "class names round trip");
    require(class_from_name("nonsense") < 0, "unknown class name");
}

void subcommands() {
    for (const char* s : {"configure", "config", "conf", "itemconfigure", "itemconfig", "entryconfigure", "entryconfig", "create", "add", "tag", "style"})
        require(scans_subcommand(s), std::string("scans ") + s);
    for (const char* s : {"cget", "co", "insert", "delete", "get", "set", "itemcget", "info", "see"})
        require(!scans_subcommand(s), std::string("does not scan ") + s);
}

void remapping() {
    Remapper r;
    r.set_table(int(OptionClass::bg), {{"red", "#6b3a33"}, {"black", "#121212"}, {"#B0C0B0", "#1c1c1c"}});
    r.set_table(int(OptionClass::fg), {{"black", "#e4e4e4"}, {"red", "#e0614f"}});
    r.set_table(int(OptionClass::select), {{"#71C671", "#45736e"}});

    // the same stock colour, two roles: black text becomes the theme's text, a black background its background
    std::vector<std::string> w = {".b", "configure", "-bg", "black", "-fg", "black", "-text", "black"};
    require(r.remap(w, 2) == 2, "two values replaced");
    require(w[3] == "#121212" && w[5] == "#e4e4e4" && w[7] == "black", "bg / fg roles, -text untouched");

    // exact spellings: the lower-case form of a key and computed colours pass unchanged
    w = {"frame", ".f", "-background", "#b0c0b0", "-bg", "#B0C0B0"};
    require(r.remap(w, 2) == 1 && w[3] == "#b0c0b0" && w[5] == "#1c1c1c", "case-sensitive keys");

    // an option name as a value is not read as an option (pairs)
    w = {"radiobutton", ".r", "-selectcolor", "#71C671", "-indicatoron", "0"};
    require(r.remap(w, 2) == 1 && w[3] == "#45736e", "selectcolor");

    // canvas create: options after the coordinates; ink table empty -> unchanged, but counted by the census
    int seen = 0;
    r.census = [&](int cls, std::string_view opt, std::string_view value) {
        if (cls == int(OptionClass::ink) && opt == "-fill" && value == "red") ++seen;
    };
    w = {".c", "create", "line", "0", "-5", "10", "10", "-fill", "red", "-width", "2"};
    require(r.remap(w, 2) == 0 && w[8] == "red" && seen == 1, "canvas -fill not in table, census saw it");
    r.census = nullptr;

    // a trailing option without value is left alone
    w = {".b", "configure", "-bg"};
    require(r.remap(w, 2) == 0, "option without value");

    require(r.lookup("-bg", "red") && *r.lookup("-bg", "red") == "#6b3a33", "lookup bg");
    require(r.lookup("-fg", "red") && *r.lookup("-fg", "red") == "#e0614f", "lookup fg");
    require(!r.lookup("-text", "red") && !r.lookup("-bg", "green"), "lookup misses");
    r.clear();
    require(!r.lookup("-bg", "red") && r.size(int(OptionClass::bg)) == 0, "clear");
}
}  // namespace

int main() {
    try {
        classes();
        subcommands();
        remapping();
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
    std::cout << "theme_remap: all checks pass\n";
    return 0;
}
