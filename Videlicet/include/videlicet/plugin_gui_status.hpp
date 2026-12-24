#pragma once
// The GUI state of plugin parameters: what viz.exe does with the SDK calls evSendGuiStatus 00606D20 and evSendGuiParameterShow 00606FB0 (viz\src\evPlugin_PLUGINEXTERN.h).
// Plugin::command 00607C60 calls the plugin's PLUGIN_GUI_STATUS(data) before every command on the plugin; the two calls look the named parameter up in the plugin
// instance's parameter list (the first of that name) and set its enabled byte (evSendGuiStatus: LOBYTE of the record's flag word) or shown byte (evSendGuiParameterShow:
// BYTE1 of the same word) to `state != 0` (a state > 1 is 1); a name that matches no parameter does nothing. Plugin::initialize 00603560 starts every parameter at enabled = shown = 1, and `DATA GET` prints the two bytes after each value.
// The plugin code itself is not run here: tests/recon/ida_plugin_gui_status.py turns the decompiled PLUGIN_GUI_STATUS of each plugin file into an ordered list of
// rules over the plugin's data block (one 4 byte slot per registered parameter in registration order, evRegisterParameter* 00608AC0..0060A2D0; push buttons and
// info texts take no slot, a Data parameter 8 bytes, evRegisterUserData 00606CE0 adds its bytes), which this evaluator applies to the stored parameter values.
// Platform-free.
#include <cstdint>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace videlicet::plugins {

// One evSendGuiStatus (`show == false`) or evSendGuiParameterShow (`show == true`) call of PLUGIN_GUI_STATUS: runs when `cond` (empty = always) is non-zero and sets the
// flag of parameter `name` to `state != 0`. Expressions are s-expressions (ida_plugin_gui_status.py): `#n` integer, `%x` float, `"text"`, `(i off)` / `(f off)` / `(b off)` /
// `(s off)` the int / float / byte / string parameter stored at data offset `off`, `(sc s k)` character k of a string, the C operators (== != < > <= >= && || ! + - * / %
// & | ^ ~ ?:) and strcmp / stricmp / strncmp / strnicmp / strlen / atoi / atof / abs / fabs.
struct GuiRule {
    bool show = false;
    std::string name, state, cond;
    // The rule is valid only while this expression holds (empty = always): the plugin code that runs before PLUGIN_GUI_STATUS (a helper such as checkStatus) writes a field the rule
    // reads under a condition `valid` excludes; when it does not hold the original's result is not reconstructed (gui_flags throws GuiStatusError).
    std::string valid;
};

// A stored parameter value as the rules read it.
struct GuiValue {
    enum class Kind { Int, Float, String } kind = Kind::Int;
    std::uint32_t bits = 0;  // Int: the value; Float: the float's bits
    std::string text;        // String
};

struct GuiFlags {
    bool enabled = true, shown = true;
};

// A rule that cannot be evaluated here (reads a data offset no parameter occupies, an expression the evaluator does not know): the caller reports it as not reconstructed.
struct GuiStatusError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Applies the rules in order to parameters `names` (registration order) whose values `read(offset)` supplies (std::nullopt when no parameter has that offset) and returns the
// enabled / shown flags per parameter, starting from enabled = shown = 1.
std::vector<GuiFlags> gui_flags(const std::vector<GuiRule>& rules, const std::vector<std::string>& names, const std::function<std::optional<GuiValue>(int offset)>& read);

// Evaluates one expression (for tests and tools): the numeric result; a string result is its numeric value as C compares a pointer (non-zero).
double gui_evaluate(const std::string& expression, const std::function<std::optional<GuiValue>(int offset)>& read);

}  // namespace videlicet::plugins
