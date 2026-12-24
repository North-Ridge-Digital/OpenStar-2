#pragma once
// Plugin registrations as the plugin binaries declare them (evRegisterPlugin / evRegisterPluginType / evRegisterPluginFolder / evRegisterParameter* of the SDK header
// viz\src\evPlugin_PLUGINEXTERN.h), and the answers viz.exe builds from them: `BUILT_IN*<KIND>*<plugin>*PARAMETER GET` (PluginHandler::built_in_command 00604D80) and
// the plugin lists of `GET_BUILT_IN`. The registrations are data read from the unit's own .evp files by tests/recon/ida_plugin_parameters.py and
// tests/recon/plugin_catalog_build.py; this library only parses that catalog and formats answers. Platform-free.
#include "videlicet/plugin_gui_status.hpp"

#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace videlicet::plugins {

// PLUGIN_PARAMETER::type numbers of Plugin / PluginHandler::built_in_command (the switch of 00604D80).
enum class Kind : int { Float = 1, Int = 2, Bool = 3, Color = 4, Radio = 5, PushButton = 6, File = 7, String = 8, Dir = 9, Info = 10, Text = 11, List = 12, Image = 13, Font = 14, HList = 15, Container = 16 };

struct Parameter {
    Kind kind = Kind::Float;
    std::string name, label;
    // FLOAT / INT: default, min, max; STRING: `min` = widget length, `max` = maximum length (the slots 00604D80 prints as the two numbers after the default text);
    // BOOL / COLOR / RADIO / LIST / HLIST: `number` = default (a colour as its unsigned 32 bit value)
    double number = 0, min = 0, max = 0;
    std::vector<std::string> items;                    // RADIO / LIST / HLIST labels
    std::string text, text2, text3;                     // STRING: default, check; TEXT / INFO / IMAGE / FONT / CONTAINER / DIR: the text; FILE: file, path, filter
    int width = 0, height = 0;                          // TEXT / LIST / HLIST
    char separator = 0;                                 // HLIST
    bool hidden = false;                                // evHideParameter
    int offset = -1;                                    // the parameter's slot in the plugin's data block (evRegisterParameter*: 4 bytes each, in registration order); -1 = not in the catalog
    bool text_unknown = false;                          // the text (INFO) or the items (RADIO / LIST / HLIST) are built at run time and could not be extracted (17th field `1`);
                                                        // neither changes the data slots
    std::string default_config;                         // the default is the VIZ.cfg value of this key, read when the plugin registers (17th field `cfg:<key>`); `number` is 0
    std::string system_max;                             // INT: the maximum is a property of the machine, read when the plugin registers (17th field `sys:<what>`):
                                                        // "cpus" = GetSystemInfo dwNumberOfProcessors (SoftClip / SoftClipDrawPixels preferred_cpu); `max` is 0
    bool datapool_type_items = false;                   // LIST: the items are the DataPool object types (17th field `dp:types`; DataObject / DataTable / DataArray onInit:
                                                        // DataPoolLib DataObject::getTypeNames 10009900 -> DataObjectTypesTable::getTypesList 100082A0, the names
                                                        // of the types the *.dp files define, sorted by strcmp (sort 10008C20, lessTypes 100051A0), or
                                                        // "OBJECT TYPES NOT DEFINED" when there is none; then Extra_Type_0.. for DataPool.ini Nof_Extra_Types)
};

// One evSendGuiStatus / evSendGuiParameterShow rule of the plugin's PLUGIN_GUI_STATUS (plugin_gui_status.hpp)
struct GuiRule;

struct Registration {
    std::string name;
    int type = 1;           // evRegisterPluginType (SDK evPlugin_PLUGINEXTERN.h): EV_GEOMETRY 1 (the default), EV_FUNCTION / EV_FUNCTION_CONTAINER 2, EV_FUNCTION_SCENE 4,
                            // EV_FUNCTION_CAMERA 5, EV_FUNCTION_LIGHT 6, EV_SHADER 8
    std::string folder;
    bool use_lod = false;   // evRegisterUseLOD
    bool incomplete = false;  // a registration of the plugin could not be extracted: only name / type / folder are known, `parameters` is empty
    bool gui_state = false;   // the plugin file imports evSendGuiStatus or evSendGuiParameterShow and its PLUGIN_GUI_STATUS could not be turned into `gui_rules`: the enabled /
                              // shown state is then not reconstructed (`gui_stop` says why)
    std::vector<Parameter> parameters;
    std::vector<GuiRule> gui_rules;  // the rules of PLUGIN_GUI_STATUS in call order (tests/recon/ida_plugin_gui_status.py); empty when the plugin sets no GUI state
    std::string gui_stop;            // why the rules could not be extracted (with gui_state)
};

class Registry {
public:
    // The catalog text (one `PLUGIN` line per plugin, then its `PARAM`, `GUI` and `GUISTOP` lines; see plugin_catalog_build.py). Unknown lines are an error (std::runtime_error).
    static Registry parse(std::string_view text);
    const Registration* find(std::string_view name) const;
    const std::vector<Registration>& all() const { return plugins_; }
    // PluginHandler::built_in_command 00604D80 PARAMETER GET: `{ "name" "label" <TYPE ...>} ` per visible parameter, then `USE_LOD` for a plugin that uses it.
    static std::string parameter_get(const Registration& plugin);
    // a visible parameter whose text parameter_get would print is not known (Parameter::text_unknown)
    static bool parameter_get_unknown(const Registration& plugin);
    // GetSystemInfo dwNumberOfProcessors (the logical processors of the machine) on Windows, std::thread::hardware_concurrency elsewhere (at least 1)
    static int processor_count();

private:
    std::vector<Registration> plugins_;
};

}  // namespace videlicet::plugins
