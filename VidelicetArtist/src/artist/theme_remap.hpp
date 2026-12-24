#pragma once
// UI themes (docs/ARTIST_THEMES.md): the colour remap the host applies to the colours the original Viz Artist scripts give their widgets. Tcl-free part.
//
// The scripts colour their widgets in two ways: through Tk's option database (main\startup.itk, Tix's colour scheme) and with explicit colour options
// (`-background red`, `-selectcolor #71C671`, canvas `-fill black` ...). The option database is themed in tools/artist-tcl/themes.tcl. The explicit options are
// rewritten here, on their way into Tk: the host hooks the widget creation commands and every widget's command, and a colour option whose value is in the table of
// its class is replaced before Tk sees it. The scripts keep reading back what they wrote only where Tk returns the stored value (cget returns the theme colour).
// The tables are filled by themes.tcl from the theme's roles; with no theme (Viz Classic) nothing is hooked.
#include <array>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace videlicet::artist::theme {

// Which table a colour option is looked up in: the same stock colour means different roles depending on what it paints (black as text is the theme's text,
// black as a background is its background).
enum class OptionClass : int {
    fg = 0,     // -foreground -fg -disabledforeground -insertbackground -highlightcolor
    bg,         // -background -bg -highlightbackground -troughcolor -readonlybackground -disabledbackground -buttonbackground
    active_fg,  // -activeforeground
    active_bg,  // -activebackground
    select_fg,  // -selectforeground
    select_bg,  // -selectbackground -inactiveselectbackground
    select,     // -selectcolor (the face of a selected indicator-less radio / check button, a check box's fill)
    ink,        // canvas items: -fill -outline -activefill -activeoutline -disabledfill -disabledoutline
    count
};
inline constexpr int class_count = static_cast<int>(OptionClass::count);

// The class of a widget option name (`-background`), or -1 when the option is not a colour. Exact names only (the scripts and Tix spell them out).
int option_class(std::string_view option);
// The class name as themes.tcl spells it ("fg", "bg", "activefg", "activebg", "selectfg", "selectbg", "select", "ink"); -1 when unknown.
int class_from_name(std::string_view name);
const char* class_name(int cls);

// Widget subcommands whose arguments can carry colour options: configure / config, itemconfigure, entryconfigure (and abbreviations Tix uses), canvas `create`,
// menu `add`, text `tag configure`, HList `add` (its options) and `style`. Not `insert` (text: characters and tags).
bool scans_subcommand(std::string_view sub);

class Remapper {
public:
    // Replaces the table of one class: pairs from -> to. Keys are exact spellings (case-sensitive): the scripts' palette literals (`#71C671`, `red`) and the
    // values Tix and Tk put in the option database; computed colours (float_to_color writes lower-case `#rrggbb`) are not keys unless they equal one exactly.
    void set_table(int cls, std::vector<std::pair<std::string, std::string>> pairs);
    void clear();
    // The replacement of `value` for `option`, or nullptr (not a colour option, or not in the table).
    const std::string* lookup(std::string_view option, std::string_view value) const;
    // Rewrites the colour options among `words` (option / value pairs anywhere from `first`; a word that is a colour option name followed by a value). Returns the
    // number of values replaced. `census`, when set, sees every colour option / value pair passed (replaced or not).
    int remap(std::vector<std::string>& words, std::size_t first) const;
    std::size_t size(int cls) const { return tables_[cls].size(); }
    std::function<void(int cls, std::string_view option, std::string_view value)> census;

private:
    std::array<std::unordered_map<std::string, std::string>, class_count> tables_;
};

}  // namespace videlicet::artist::theme
