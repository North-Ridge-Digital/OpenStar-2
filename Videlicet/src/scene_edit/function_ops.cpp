// Function plugins: FUNCTION::command 005C5C00 (add / delete by `FUNCTION SET BUILT_IN*FUNCTION*<name>`, routing by plugin name),
// FUNC_PLUGIN::command 005C3FA0 (the ACTIVE flag through CP_STATE_BOOL 00544F80) and Plugin::command 00607C60 (parameter SET / GET / PARAMETER SET)
// with Plugin::Set_Parameter 006078F0 for the value of each parameter type.
#include "videlicet/scene_edit.hpp"

#include "ops.hpp"
#include "stage_data.hpp"
#include "videlicet/tfx_plusplus.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <bit>

namespace videlicet::scene_edit {

using namespace doc;

namespace {

// Plugin::Set_Parameter 006078F0. Returns false for a type that has no SET (push buttons, info, data, resource lists): the engine's result 1.
bool set_parameter(PluginParameter& p, const std::string& argument) {
    switch (p.type) {
        case 1: {  // float
            const float v = static_cast<float>(c_atof(argument));
            p.scalar = std::bit_cast<std::uint32_t>(v);
            return true;
        }
        case 2: case 5: case 12: case 15:  // int / enum style values
            p.scalar = static_cast<std::uint32_t>(c_atoi(argument));
            return true;
        case 3:  // bool
            p.scalar = c_atoi(argument) != 0 ? 1u : 0u;
            return true;
        case 4: {  // colour: four fields, each (int64)(atof * 255), packed r | g << 8 | b << 16 | a << 24
            const Record r = Record::blanks(argument);
            if (r.num_fields() != 4) return false;
            const auto byte = [&](std::size_t i) { return static_cast<std::uint64_t>(static_cast<std::int64_t>(c_atof(r[i]) * 255.0)); };
            p.scalar = static_cast<std::uint32_t>(byte(1) | (byte(2) << 8) | (byte(3) << 16) | (byte(4) << 24));
            return true;
        }
        case 7: case 8: case 9: case 11: case 13: case 14: case 16:  // strings (Plugin::set_par_string truncates to the parameter's length; not modelled)
            p.text = argument;
            return true;
        default:
            return false;
    }
}

std::string parameter_text(const PluginParameter& p) {  // Plugin::command GET 00607C60
    switch (p.type) {
        case 1: return f6(std::bit_cast<float>(p.scalar));
        case 2: case 5: return std::to_string(static_cast<std::int32_t>(p.scalar));
        case 3: return p.scalar != 0 ? "1" : "0";
        case 4: {
            const auto b = [&](unsigned shift) { return f6(static_cast<double>((p.scalar >> shift) & 0xFFu) / 255.0); };
            return "{ " + b(0) + " " + b(8) + " " + b(16) + " " + b(24) + " } ";
        }
        case 7: case 8: case 9: case 11: case 13: case 14: case 16: return p.text;
        default: return {};
    }
}

bool state_bool(const std::string& location_field, const std::string& verb, const Record& args, const char* name, bool variable, bool& new_value,
                std::string& answer, bool& handled) {
    // CP_STATE_BOOL 00544F80: `<name> GET` answers 1/0, `<name> SET v` accepts 1/TRUE/YES/ON and 0/FALSE/NO/OFF (exactly one argument)
    handled = false;
    if (location_field != name) return false;
    handled = true;
    if (verb == "GET") {
        answer = variable ? "1" : "0";
        return false;
    }
    if (verb == "SET") {
        if (args.num_fields() == 1) {
            const std::string& v = args[0];
            if (v == "1" || v == "TRUE" || v == "YES" || v == "ON") { new_value = true; return true; }
            if (v == "0" || v == "FALSE" || v == "NO" || v == "OFF") { new_value = false; return true; }
        }
        throw CommandError("Command SET needs 1/TRUE/YES/ON or 0/FALSE/NO/OFF as argument");
    }
    throw CommandError(std::string("Location ") + name + " needs command SET or GET");
}

}  // namespace

// add_escape_sequences_for_gui 005CB920: a backslash before { } " and \ (the GUI reads the answer as a Tcl list)
static std::string gui_escape(const std::string& text) {
    std::string out;
    for (const char c : text) {
        if (c == '{' || c == '}' || c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out;
}

// Plugin::command 00607C60 `DATA GET`: for every registered parameter that evHideParameter did not hide, in registration order, one list element by type, ending in the
// parameter's enabled and shown flags ("%d %d", the GUI's `enable` and `show`): FLOAT " { %f e s } ", INT / RADIO / LIST / HLIST " { %d e s } ", BOOL " { %d e s } ",
// COLOR "{ r g b a e s } " (bytes / 255.0), PUSHBUTTON " { - e s } ", FILE / DIR " { {<text>} e s } ", STRING / TEXT " { \"<escaped text>\" e s } ", IMAGE / FONT / CONTAINER
// " { \"<text>\" e s } ", INFO " { \"<info text>\" s }"; any other type (the data and resource list types) fails the whole command with "PLUGIN has no parameter DATA".
// Plugin::initialize 00603560 sets every flag to 1; Plugin::command calls PLUGIN_GUI_STATUS (plugin code) before the list is made, and its evSendGuiStatus 00606D20 /
// evSendGuiParameterShow 00606FB0 calls set the flag of the first parameter of the given name. The plugin code is not run: the catalog carries the rules
// tests/recon/ida_plugin_gui_status.py extracted from its decompile (plugin_gui_status.hpp evaluates them on the stored values); a plugin whose rules could not be
// extracted answers an explicit error with the reason.
static std::string plugin_data_get(SceneEditor::Impl& m, const char* kind, const PluginRecord& pr) {
    std::optional<PluginSchema> schema;
    if (m.catalog) schema = m.catalog(kind, pr.name);
    if (!schema) throw Unreconstructed("Plugin DATA GET: the registration of " + pr.name + " is not in the plugin catalog (parameter flags and hidden parameters come from it)");
    if (schema->gui_state_dynamic)
        throw Unreconstructed("Plugin DATA GET of " + pr.name + ": the plugin sets the enabled / shown state of parameters at run time (evSendGuiStatus / evSendGuiParameterShow in PLUGIN_GUI_STATUS)" +
                              (schema->gui_stop.empty() ? std::string(", not reconstructed") : ", whose rules could not be extracted: " + schema->gui_stop));
    if (schema->parameters.size() != pr.parameters.size() || schema->hidden.size() != pr.parameters.size())
        throw Unreconstructed("Plugin DATA GET of " + pr.name + ": the saved parameters do not match the registration");
    for (std::size_t i = 0; i < pr.parameters.size(); ++i)
        if (schema->parameters[i].name != pr.parameters[i].name || schema->parameters[i].type != pr.parameters[i].type)
            throw Unreconstructed("Plugin DATA GET of " + pr.name + ": the saved parameter " + pr.parameters[i].name + " does not match the registration");
    std::vector<plugins::GuiFlags> flags(pr.parameters.size());
    if (!schema->gui_rules.empty()) {
        if (schema->offsets.size() != pr.parameters.size()) throw Unreconstructed("Plugin DATA GET of " + pr.name + ": the catalog has no data offsets for its parameters");
        std::vector<std::string> names;
        for (const auto& p : pr.parameters) names.push_back(p.name);
        // the value stored at a data offset: the registered parameter whose slot it is (a string parameter's slot holds the char* of its text)
        const auto read = [&](int offset) -> std::optional<plugins::GuiValue> {
            for (std::size_t i = 0; i < pr.parameters.size(); ++i) {
                if (schema->offsets[i] != offset) continue;
                const PluginParameter& p = pr.parameters[i];
                if (p.type == 6 || p.type == 10) continue;  // a push button / info text takes no slot: the next parameter shares the offset
                plugins::GuiValue v;
                switch (p.type) {
                    case 1: v.kind = plugins::GuiValue::Kind::Float; v.bits = p.scalar; break;
                    case 2: case 3: case 4: case 5: case 12: case 15: v.kind = plugins::GuiValue::Kind::Int; v.bits = p.scalar; break;
                    case 7: case 8: case 9: case 11: case 13: case 14: case 16: v.kind = plugins::GuiValue::Kind::String; v.text = p.text; break;
                    default: return std::nullopt;
                }
                return v;
            }
            return std::nullopt;
        };
        try {
            flags = plugins::gui_flags(schema->gui_rules, names, read);
        } catch (const plugins::GuiStatusError& e) {
            throw Unreconstructed("Plugin DATA GET of " + pr.name + ": " + e.what());
        }
    }
    std::string out;
    for (std::size_t i = 0; i < pr.parameters.size(); ++i) {
        const PluginParameter& p = pr.parameters[i];
        if (schema->hidden[i]) continue;
        const std::string flag_text = std::string(" ") + (flags[i].enabled ? "1" : "0") + " " + (flags[i].shown ? "1" : "0") + " } ";  // enabled, shown
        switch (p.type) {
            case 1: out += " { " + f6(std::bit_cast<float>(p.scalar)) + flag_text; break;
            case 2: case 5: case 12: case 15: out += " { " + std::to_string(static_cast<std::int32_t>(p.scalar)) + flag_text; break;
            case 3: out += std::string(" { ") + (p.scalar != 0 ? "1" : "0") + flag_text; break;
            case 4: {
                const auto b = [&](unsigned shift) { return f6(static_cast<double>((p.scalar >> shift) & 0xFFu) / 255.0); };
                out += "{ " + b(0) + " " + b(8) + " " + b(16) + " " + b(24) + flag_text;
                break;
            }
            case 6: out += " { -" + flag_text; break;
            case 7: case 9: out += " { {" + p.text + "}" + flag_text; break;
            case 8: case 11: out += " { \"" + gui_escape(p.text) + "\"" + flag_text; break;
            case 10:
                if (i < schema->info_unknown.size() && schema->info_unknown[i])
                    throw Unreconstructed("Plugin DATA GET of " + pr.name + ": the info text " + p.name + " is built at run time by the plugin");
                out += " { \"" + (i < schema->info_text.size() ? schema->info_text[i] : std::string()) + "\" " + (flags[i].shown ? "1" : "0") + " }"; break;
            case 13: case 14: case 16: out += " { \"" + p.text + "\"" + flag_text; break;
            default: throw CommandError("PLUGIN has no parameter DATA");
        }
    }
    return out;
}

// Plugin::command 00607C60 on a plugin record: DATA GET, PARAMETER SET (name value pairs), `<param> SET|GET|INVOKE`
namespace {
bool nodes_have_function_plugin(const std::vector<EditNode>& nodes, const std::string& name) {
    for (const auto& n : nodes) {
        const ContainerDoc& c = view(n);
        if (c.function)
            for (const auto& fp : c.function->plugins)
                if (fp.plugin && fp.plugin->name == name) return true;
        if (nodes_have_function_plugin(n.children, name)) return true;
    }
    return false;
}
// a function plugin of that name on the scene or on any container of the edit tree (State::roots; State::scene.tree stays empty while editing)
bool scene_has_function_plugin(const SceneEditor::Impl& m, const std::string& name) {
    if (m.state.scene.function)
        for (const auto& fp : m.state.scene.function->plugins)
            if (fp.plugin && fp.plugin->name == name) return true;
    return nodes_have_function_plugin(m.state.roots, name);
}
}  // namespace

// ControlObject.evp PLUGIN_EXEC_ACTION 10019920 case 0 (`store_stops`): store_director_stop_points("Default") 10019780.
//  - DirectorStopPoints::read_director_event_data 10006CA0 asks the engine `1 <scene>*STAGE*DIRECTOR*Default*EVENT GET`: AN_DIRECTOR::command's EVENT GET is
//    AN_CHANNEL_EVENT::Build_key_data 0041CFA0, "{" then "%d %f %d " per key (system number, time, value) then "} ".
//  - parsefrom_eventdata 10016F00 / parse_stops_and_tags 100164E0: tokens split on blanks with { and } kept; value 0 is a StopPoint, any other value (TAG, PAUSE,
//    NEXT, ...) a TagPoint; the time is lexical_cast<float> of the "%f" text.
//  - to_string 10013010: the stops joined by ",", then ";", then the tags joined by ","; TagPoint::to_string 10011BB0 = "(" lexical_cast<string>(float) "/" name ")",
//    the name from TagPoint::lookup_name 10011880 (`1 #<key>*DATA GET` = "KEYFRAME EVENT {name} ...": the fourth token, i.e. the first word of the name, unless it is
//    "}") or "unnamed".
//  - set_stops 10009AA0: the text goes to the `stops` parameter of the container's ControlObject (FUNCTION::set).
std::string control_object_store_stops(SceneEditor::Impl& m, PluginRecord& pr) {
    const DirectorDoc* d = stage_find_director(m, "Default");
    // store_director_stop_points 10019780 catches runtime_error ("Director Default is not defined.", "Invalid director data.") and bad_lexical_cast itself and only logs to
    // std::clog: the button changes nothing
    if (!d) return {};
    const auto lexical_float = [](float v) {  // boost::lexical_cast<std::string, float>: 9 significant digits
        char b[64];
        std::snprintf(b, sizeof b, "%.9g", static_cast<double>(v));
        return std::string(b);
    };
    std::string stops, tags;
    for (std::size_t i = 0; i < d->events.keys.size(); ++i) {
        const AnimKey& k = d->events.keys[i];
        char t[64];
        std::snprintf(t, sizeof t, "%f", static_cast<double>(k.time));  // the "%f" text of Build_key_data, read back as a float
        const float time = static_cast<float>(std::strtod(t, nullptr));
        // the tokens of "{name} " (the part of the DATA GET answer from the third token on) split like boost::char_separator(" \t\n", "{}")
        std::vector<std::string> tokens;
        {
            const std::string text = "{" + k.name + "} ";
            std::string cur;
            for (char ch : text) {
                if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '{' || ch == '}') {
                    if (!cur.empty()) tokens.push_back(cur);
                    cur.clear();
                    if (ch == '{' || ch == '}') tokens.emplace_back(1, ch);
                } else {
                    cur += ch;
                }
            }
        }
        std::string name = tokens.size() > 1 && tokens[1] != "}" ? tokens[1] : std::string();
        if (name.empty()) name = "unnamed";
        std::string& list = static_cast<int>(k.value[0]) == 0 ? stops : tags;
        if (!list.empty()) list += ",";
        list += "(" + lexical_float(time) + "/" + name + ")";
    }
    const auto target = std::find_if(pr.parameters.begin(), pr.parameters.end(), [](const PluginParameter& p) { return p.name == "stops"; });
    if (target == pr.parameters.end()) throw Unreconstructed("ControlObject store_stops: the plugin record has no stops parameter");
    target->text = stops + ";" + tags;
    return {};
}

// ControlObject remove_stops (PLUGIN_EXEC_ACTION 10019920 case 2, remove_stop_point_exec_action 10019860): toggle_other_director_name throws invalid_container in a scene
// tree and the handler's own catch (10019902) falls back to the director "Default"; remove_director_stop_points 10019640 reads its EVENT GET (DirectorStopPointsBase
// 10017C00, parse_stops_and_tags 100164E0: "<number> <time> <value>" per key, value 0 a stop, any other a tag) and sends
// "<scene>*STAGE*DIRECTOR*Default*KEY*#<number> DELETE" for the stops, then the tags (remove_all_from_director 1000E9D0, TagPoint::remove_from_director 1000D460):
// every event key goes. Errors are caught there (runtime_error, bad_lexical_cast) and logged; the commands' own error answers are not read.
std::string control_object_remove_stops(SceneEditor::Impl& m) {
    const DirectorDoc* d = stage_find_director(m, "Default");
    if (!d) return {};
    std::vector<std::uint32_t> stops, tags;
    for (std::size_t i = 0; i < d->events.keys.size(); ++i)
        (static_cast<int>(d->events.keys[i].value[0]) == 0 ? stops : tags).push_back(stage_event_key_number(m, "Default", i));
    stops.insert(stops.end(), tags.begin(), tags.end());
    for (const auto number : stops) {
        try {
            // the key by its own system number: DIRECTOR*Default*KEY*#<number> resolves to the same key object (AN_KEY DELETE)
            m.dispatch(Record::split("#" + std::to_string(number), '*'), 0, "DELETE", Record::blanks(""));
        } catch (const Unreconstructed&) {
            throw;
        } catch (const CommandError&) {  // vizutil::execute 10019BE0 sends with "0 " and ignores the answer
        }
    }
    return {};
}

// ControlObject restore_stops (case 1, restore_stop_point_exec_action 10017B30): the same fallback to "Default" (catch 10017BDC), then restore_director_stop_points
// 100178F0: parse_director_annotations 100177F0 splits the stops text at the first ";" (no ";": all of it are stops) and parse_annotation<StopPoint / TagPoint>
// 10016C70 / 10016DC0 read "(time/name)" items (parse_point 1000D6F0: the time is boost::lexical_cast<float> of the text between "(" and the first "/", the name the
// rest up to ")"). A missing "/" throws invalid_data, caught (10017A76: "ControlObject: parsing of stop points failed.") with the points read so far kept. Each point
// is sent as "<scene>*STAGE*DIRECTOR*Default*EVENT ADD <lexical_cast time> STOP|TAG" and the answer (the key) gets "<key>*NAME SET <name>" (StopPoint / TagPoint::
// add_to_director 10011F80 / 10011D30).
std::string control_object_restore_stops(SceneEditor::Impl& m, const PluginRecord& pr) {
    const auto source = std::find_if(pr.parameters.begin(), pr.parameters.end(), [](const PluginParameter& p) { return p.name == "stops"; });
    if (source == pr.parameters.end()) throw Unreconstructed("ControlObject restore_stops: the plugin record has no stops parameter");
    struct Point {
        bool stop;
        float time;
        std::string name;
    };
    std::vector<Point> points;
    // boost::lexical_cast<float>: the whole text is the number (no leading blank, nothing but blanks after it, the stream's decimal syntax)
    const auto lexical_float = [](const std::string& t, float& out) {
        if (t.empty() || t.find_first_not_of("0123456789+-.eE \t\n") != std::string::npos || t[0] == ' ' || t[0] == '\t' || t[0] == '\n') return false;
        char* end = nullptr;
        const double v = std::strtod(t.c_str(), &end);
        if (end == t.c_str() || std::string(end).find_first_not_of(" \t\n") != std::string::npos) return false;
        out = static_cast<float>(v);
        return true;
    };
    const auto parse = [&](const std::string& text, bool stop) {  // false: parse_point threw invalid_data
        std::size_t at = 0;
        while (at < text.size()) {
            const auto open = text.find('(', at), close = text.find(')', at);
            if (open == std::string::npos || close == std::string::npos)
                throw Unreconstructed("ControlObject restore_stops: a stops text without \"(\" or \")\" makes parse_annotation pass a null pointer to strstr (an access violation in the plugin)");
            const auto slash = text.find('/', open);
            if (slash == std::string::npos) return false;
            if (slash > close) throw Unreconstructed("ControlObject restore_stops: a \"/\" after the \")\" gives parse_point an inverted name range");
            float time = 0;
            if (!lexical_float(text.substr(open + 1, slash - open - 1), time))
                throw Unreconstructed("ControlObject restore_stops: a time that is not a number throws boost::bad_lexical_cast, which no handler on the path catches (viz.exe would end)");
            const std::string name = text.substr(slash + 1, close - slash - 1);
            if (name.empty()) throw Unreconstructed("ControlObject restore_stops: an empty name makes add_to_director look it up from key #-1 (TagPoint::lookup_name 10011880)");
            points.push_back({stop, time, name});
            at = close + 1;
        }
        return true;
    };
    const std::string& text = source->text;
    const auto semi = text.find(';');
    if (semi == std::string::npos)
        parse(text, true);
    else if (parse(text.substr(0, semi), true))
        parse(text.substr(semi + 1), false);
    for (const auto& p : points) {
        char t[64];
        std::snprintf(t, sizeof t, "%.9g", static_cast<double>(p.time));  // lexical_cast<std::string, float>
        std::string key;
        try {
            key = m.dispatch(Record::split("SCENE*" + m.location + "*STAGE*DIRECTOR*Default*EVENT", '*'), 0, "ADD", Record::blanks(std::string(t) + (p.stop ? " STOP" : " TAG")));
            // AN_CHANNEL_EVENT's ADD answers "#<system number>" of the new key; the document layer's channel command answers its position: the same key, by number
            if (key.size() > 1 && key[0] == '#' && key.find_first_not_of("0123456789", 1) == std::string::npos) {
                const std::size_t index = static_cast<std::size_t>(std::stoul(key.substr(1)));
                const DirectorDoc* d = stage_find_director(m, "Default");
                if (d && index >= 1 && index <= d->events.keys.size()) key = "#" + std::to_string(stage_event_key_number(m, "Default", index - 1));
            }
        } catch (const Unreconstructed&) {
            throw;
        } catch (const CommandError&) {  // the error answer becomes the location of the NAME SET, which fails as well
            continue;
        }
        try {
            m.dispatch(Record::split(key + "*NAME", '*'), 0, "SET", Record::blanks(p.name));
        } catch (const Unreconstructed&) {
            throw;
        } catch (const CommandError&) {
        }
    }
    return {};
}

std::string plugin_command(SceneEditor::Impl& m, const char* kind, PluginRecord& pr, const std::string& param, const std::string& verb, const Record& args) {
    if (param == "DATA" && verb == "GET") return plugin_data_get(m, kind, pr);
    if (param == "PARAMETER" && verb == "SET") {
        if (args.num_fields() % 2 == 0)
            for (std::size_t i = 1; i + 1 <= args.num_fields(); i += 2) {
                auto it = std::find_if(pr.parameters.begin(), pr.parameters.end(), [&](const PluginParameter& p) { return p.name == args[i]; });
                if (it != pr.parameters.end()) set_parameter(*it, args[i + 1]);
            }
        return {};
    }
    auto it = std::find_if(pr.parameters.begin(), pr.parameters.end(), [&](const PluginParameter& p) { return p.name == param; });
    if (verb == "SET") {
        if (it == pr.parameters.end() || !set_parameter(*it, args[0])) throw CommandError("Could not find parameter " + param + " or matching argument list");
        return {};
    }
    if (verb == "GET") {
        if (it == pr.parameters.end()) throw CommandError("PLUGIN has no parameter " + param);
        switch (it->type) {
            case 1: case 2: case 3: case 4: case 5: case 7: case 8: case 9: case 11: case 13: case 14: case 16: return parameter_text(*it);
            default: throw CommandError("PLUGIN has no parameter " + param);
        }
    }
    if (verb == "INVOKE") {
        // Plugin::command 00607C60 INVOKE (docs/PLUGIN_BUTTONS_EVIDENCE.md section 1): only a registered push button (type 6) runs the plugin's PLUGIN_EXEC_ACTION handler; any other
        // parameter, or a name the plugin does not register, runs nothing and answers an empty line. The handlers act on the render model / the files of the unit, which the document
        // layer does not hold: a registered button is an explicit gap.
        bool button = it != pr.parameters.end() && it->type == 6;
        if (!button && it == pr.parameters.end() && m.catalog) {
            if (const auto schema = m.catalog(kind, pr.name))
                for (const auto& q : schema->parameters)
                    if (q.name == param && q.type == 6) button = true;
        }
        if (button && pr.name == "TFXPlusPlus") {
            // TextFXPlusPlus.evp PLUGIN_EXEC_ACTION 10002FA0 -> 10002D30 (src/tfx_plusplus.cpp)
            auto named = [&](const std::string& name) {
                return std::find_if(pr.parameters.begin(), pr.parameters.end(), [&](const PluginParameter& p) { return p.name == name; });
            };
            if (const auto curve = runtime::tfx_plusplus::spline_button_curve(param)) {
                const auto source = named(*curve), target = named("return_value");
                if (source != pr.parameters.end() && target != pr.parameters.end()) {
                    const auto samples = runtime::tfx_plusplus::spline_samples(source->text);
                    if (!samples) throw Unreconstructed("TFXPlusPlus " + param + ": a curve of fewer than two points (the plugin's spline then reads index -1 of its point arrays, memory outside them: not reproducible)");
                    target->text = *samples;
                    return {};
                }
            }
            if (const auto reset = runtime::tfx_plusplus::reset_button(param)) {
                const auto curve = named(reset->curve);
                const auto max = reset->max_parameter.empty() ? pr.parameters.end() : named(reset->max_parameter);
                if (curve != pr.parameters.end() && (reset->max_parameter.empty() || max != pr.parameters.end())) {
                    curve->text = reset->text;
                    if (max != pr.parameters.end()) max->scalar = std::bit_cast<std::uint32_t>(reset->max);
                    return {};
                }
            }
        }
        if (button && pr.name == "Maxsize" && param == "INITIALIZE") {
            // Maxsize.evp PLUGIN_EXEC_ACTION 10001243 case 1: refreshes the plugin's working copies of its parameters and redraws; the document holds only the parameters
            return {};
        }
        if (button && pr.name == "DataTime" && (param == "Init" || param == "Reset")) {
            // DataTime's PLUGIN_EXEC_ACTION forwards to the helper's action 0 / 1 (DataTimeBinding::action): it re-reads the name tables and clears the
            // published-value caches of the running plugin. The document holds neither, so the document layer has nothing to change.
            return {};
        }
        if (button && pr.name == "LabelManager" && param == "TakecurrentHeight") {
            // LabelManager.evp PLUGIN_EXEC_ACTION 10010B40 -> CLabelManager::OnCommand 10010800 case 3: only in a navigator scene (CGeoObject::m_bIsNavigatorScene, which
            // only the Navigator plugin sets: CNavigator::CNavigator 100072C0 / OnPerField 1000A380) it takes the navigator camera's view height into the current view
            // distance range's maximum; anywhere else it does nothing
            if (scene_has_function_plugin(m, "Navigator"))
                throw Unreconstructed("LabelManager TakecurrentHeight in a navigator scene (the navigator camera and view distance ranges are not modelled)");
            return {};
        }
        if (button && pr.name == "ControlObject" && param == "store_stops") return control_object_store_stops(m, pr);
        // restore_stops / remove_stops work on the director named after the group container + "O" (toggle_other_director_name 10007260): toggle_group_container_name
        // 100070B0 climbs to the root container (locate_merge_point 100029D0) and then to the container that holds the merged object around it
        // (__api__container_level_up_2 005EA510). A scene tree has none: invalid_container is thrown and caught by the button's own handler, which uses "Default".
        if (button && pr.name == "ControlObject" && param == "restore_stops") return control_object_restore_stops(m, pr);
        if (button && pr.name == "ControlObject" && param == "remove_stops") return control_object_remove_stops(m);
        if (button) throw Unreconstructed("Plugin INVOKE of the push button " + param + " of " + pr.name + " runs the plugin's PLUGIN_EXEC_ACTION handler (not reconstructed in the document layer; docs/PLUGIN_BUTTONS_EVIDENCE.md section 3)");
        return {};
    }
    return {};
}

std::string SceneEditor::Impl::function_command(std::optional<FunctionList>& list, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    if (at >= location.fields.size()) {
        if (verb == "SET") {
            // FUNCTION::command: the argument is a location whose last `*` field is the plugin name; create_func_plugin 005C55E0 returns the plugin of
            // that name when the list already has one (a second SET of the same name is a no-op), else creates it from the registration.
            const std::string& arg = args[0];
            const auto star = arg.rfind('*');
            if (star == std::string::npos) throw CommandError("Invalid FUNCTION location " + arg);
            const std::string name = arg.substr(star + 1);
            if (list)
                for (const auto& fp : list->plugins)
                    if (fp.plugin && fp.plugin->name == name) return {};
            std::optional<PluginSchema> schema;
            if (catalog) schema = catalog("FUNCTION", name);
            if (!schema) throw CommandError("FUNCTION " + name + " not found");
            if (!list) list = FunctionList{};
            FunctionPlugin fp;
            PluginRecord pr;
            pr.name = schema->name;
            pr.active = Flag(true);  // FUNC_PLUGIN::FUNC_PLUGIN 005C3710: active = true
            pr.parameters = schema->parameters;
            fp.plugin = std::move(pr);
            list->plugins.push_back(std::move(fp));
            return {};
        }
        if (verb == "GET") {  // FUNCTION::command 005C5C00 -> add_function_types 005C4DD0: "FUNCTION*<name> " for every plugin of the list (the plugins this list holds, not the installed types)
            std::string types;
            if (list)
                for (const auto& fp : list->plugins)
                    if (fp.plugin) types += "FUNCTION*" + fp.plugin->name + " ";
            return types;
        }
        throw CommandError("invalid command");
    }
    const std::string& head = location.fields[at];
    if (head == "OBJECT_TYPE" && verb == "GET") return "FUNCTION";
    FunctionPlugin* found = nullptr;
    if (list)
        for (auto& fp : list->plugins)
            if (fp.plugin && fp.plugin->name == head) {
                found = &fp;
                break;
            }
    if (!found) {
        if (head == "ANIMATION") throw Unreconstructed("FUNCTION*ANIMATION (plugin parameter animation) is not reconstructed");
        throw CommandError("Invalid Location");
    }
    const bool last = at + 1 == location.fields.size();
    if (last && verb == "DELETE") {
        list->plugins.erase(list->plugins.begin() + (found - list->plugins.data()));
        if (list->plugins.empty()) list.reset();
        return {};
    }
    if (last && verb == "GET") return location.whole;
    // FUNC_PLUGIN::command: ANIMATION, then ACTIVE (CP_STATE_BOOL), then Plugin::command
    if (at + 1 >= location.fields.size()) throw CommandError("need location");
    const std::string& param = location.fields[at + 1];
    if (param == "ANIMATION") throw Unreconstructed("FUNC_PLUGIN ANIMATION (parameter animation) is not reconstructed");
    PluginRecord& pr = *found->plugin;
    bool new_value = false, handled = false;
    std::string answer;
    const bool current = pr.active ? static_cast<bool>(*pr.active) : false;
    if (state_bool(param, verb, args, "ACTIVE", current, new_value, answer, handled)) pr.active = Flag(new_value);
    if (handled) return answer;
    return plugin_command(*this, "FUNCTION", pr, param, verb, args);
}

// The generator side: the SET commands that reproduce a plugin's parameter values (types with a SET; `schema` supplies the defaults).
std::vector<std::string> plugin_parameter_commands(const PluginRecord& value, const PluginRecord& defaults) {
    std::vector<std::string> out;
    for (const auto& p : value.parameters) {
        const auto d = std::find_if(defaults.parameters.begin(), defaults.parameters.end(), [&](const PluginParameter& x) { return x.name == p.name; });
        if (d != defaults.parameters.end() && d->scalar == p.scalar && d->text == p.text) continue;
        std::string arg;
        switch (p.type) {
            case 1: arg = exact_float(std::bit_cast<float>(p.scalar)); break;
            case 2: case 5: case 12: case 15: arg = std::to_string(static_cast<std::int32_t>(p.scalar)); break;
            case 3: arg = p.scalar != 0 ? "1" : "0"; break;
            case 4: {
                const auto b = [&](unsigned shift) { return exact_double(static_cast<double>((p.scalar >> shift) & 0xFFu) / 255.0); };
                arg = b(0) + " " + b(8) + " " + b(16) + " " + b(24);
                break;
            }
            case 7: case 8: case 9: case 11: case 13: case 14: case 16: arg = p.text; break;
            default: continue;
        }
        out.push_back(p.name + " SET " + arg);
    }
    return out;
}

}  // namespace videlicet::scene_edit
