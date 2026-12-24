// The GUI state of plugin parameters (plugin_gui_status.hpp): the rule evaluator, the catalog lines that carry the rules and the data offsets, and Plugin DATA GET of
// the document layer with synthetic registrations (evSendGuiStatus 00606D20 / evSendGuiParameterShow 00606FB0 semantics, Plugin::initialize 00603560 defaults).
#include "videlicet/plugin_gui_status.hpp"
#include "videlicet/plugin_registry.hpp"
#include "videlicet/scene_edit.hpp"

#include <bit>
#include <cstdint>
#include <fstream>
#include <functional>
#include <map>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

using namespace videlicet;
using namespace videlicet::scene_edit;

void require(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}
template <class A, class B>
void require_eq(const A& a, const B& b, const std::string& what) {
    if (!(a == b)) {
        std::ostringstream s;
        s << what << ": got " << a << ", expected " << b;
        throw std::runtime_error(s.str());
    }
}

// a data block: offset -> value
std::function<std::optional<plugins::GuiValue>(int)> block(std::map<int, plugins::GuiValue> values) {
    return [values](int offset) -> std::optional<plugins::GuiValue> {
        const auto it = values.find(offset);
        if (it == values.end()) return std::nullopt;
        return it->second;
    };
}
plugins::GuiValue iv(std::uint32_t v) { plugins::GuiValue g; g.kind = plugins::GuiValue::Kind::Int; g.bits = v; return g; }
plugins::GuiValue fv(float v) { plugins::GuiValue g; g.kind = plugins::GuiValue::Kind::Float; g.bits = std::bit_cast<std::uint32_t>(v); return g; }
plugins::GuiValue sv(std::string v) { plugins::GuiValue g; g.kind = plugins::GuiValue::Kind::String; g.text = std::move(v); return g; }

void test_evaluate() {
    const auto d = block({{0, iv(3)}, {4, fv(2.5f)}, {8, sv("Hello")}, {12, iv(0xFFFFFFFFu)}});
    using plugins::gui_evaluate;
    require_eq(gui_evaluate("#7", d), 7.0, "integer literal");
    require_eq(gui_evaluate("%0.5", d), 0.5, "float literal");
    require_eq(gui_evaluate("(i 0)", d), 3.0, "int field");
    require_eq(gui_evaluate("(f 4)", d), 2.5, "float field");
    require_eq(gui_evaluate("(i 12)", d), -1.0, "int field is signed");
    require_eq(gui_evaluate("(b 12)", d), 255.0, "byte field");
    require_eq(gui_evaluate("(== (i 0) #3)", d), 1.0, "==");
    require_eq(gui_evaluate("(!= (i 0) #3)", d), 0.0, "!=");
    require_eq(gui_evaluate("(&& (== (i 0) #3) (> (f 4) #2))", d), 1.0, "&&");
    require_eq(gui_evaluate("(&& (== (i 0) #3) (< (f 4) #2))", d), 0.0, "&& needs both sides");
    require_eq(gui_evaluate("(&& (== (i 0) #4) (> (f 4) #2))", d), 0.0, "&& needs both sides (first false)");
    require_eq(gui_evaluate("(|| (== (i 0) #4) (< (f 4) #2))", d), 0.0, "||");
    require_eq(gui_evaluate("(! (i 0))", d), 0.0, "!");
    require_eq(gui_evaluate("(?: (i 0) #5 #6)", d), 5.0, "?:");
    require_eq(gui_evaluate("(<= (i 0) #3)", d), 1.0, "<=");
    require_eq(gui_evaluate("(>= (i 0) #4)", d), 0.0, ">=");
    require_eq(gui_evaluate("(- (* (i 0) #2) #1)", d), 5.0, "arithmetic");
    require_eq(gui_evaluate("(/ (i 0) #0)", d), 0.0, "division by zero is 0 here");
    require_eq(gui_evaluate("(% (i 0) #2)", d), 1.0, "%");
    require_eq(gui_evaluate("(& (i 0) #1)", d), 1.0, "&");
    require_eq(gui_evaluate("(| (i 0) #4)", d), 7.0, "|");
    require_eq(gui_evaluate("(^ (i 0) #1)", d), 2.0, "^");
    require_eq(gui_evaluate("(~ #0)", d), -1.0, "~");
    require_eq(gui_evaluate("(strlen (s 8))", d), 5.0, "strlen");
    require_eq(gui_evaluate("(strcmp (s 8) \"Hello\")", d), 0.0, "strcmp equal");
    require(gui_evaluate("(strcmp (s 8) \"Help\")", d) < 0, "strcmp order");
    require_eq(gui_evaluate("(stricmp (s 8) \"hello\")", d), 0.0, "stricmp");
    require_eq(gui_evaluate("(strncmp (s 8) \"Help\" #3)", d), 0.0, "strncmp");
    require_eq(gui_evaluate("(sc (s 8) #0)", d), 72.0, "character 0");
    require_eq(gui_evaluate("(sc (s 8) #9)", d), 0.0, "character past the end is the terminator");
    require_eq(gui_evaluate("(== (s 8) #0)", d), 0.0, "a string pointer is never null");
    require_eq(gui_evaluate("(atoi \"42\")", d), 42.0, "atoi");
    require_eq(gui_evaluate("(atof \"1.5\")", d), 1.5, "atof");
    require_eq(gui_evaluate("(abs (- #0 #3))", d), 3.0, "abs");
    require_eq(gui_evaluate("(== \"a\" \"a\")", d), 1.0, "string equality");
    // what the evaluator refuses: an offset no parameter has, a string read as a number, a number read as a string, unknown operators, bad syntax
    for (const char* bad : {"(i 20)", "(i 8)", "(s 0)", "(frob #1)", "(== #1", "(f 8)", "0)"}) {
        try {
            gui_evaluate(bad, d);
            throw std::runtime_error(std::string("accepted ") + bad);
        } catch (const plugins::GuiStatusError&) {
        }
    }
}

void test_flags() {
    const auto d = block({{0, iv(2)}, {4, iv(0)}});
    const std::vector<std::string> names = {"mode", "a", "b", "a", "c"};
    std::vector<plugins::GuiRule> rules;
    rules.push_back({true, "a", "(== (i 0) #3)", ""});        // show a when mode == 3 (it is 2: hidden)
    rules.push_back({false, "b", "(i 4)", ""});               // enable b from the int at 4 (0)
    rules.push_back({true, "c", "#7", ""});                   // a state above 1 is 1
    rules.push_back({false, "c", "#0", "(== (i 0) #3)"});     // not taken: the condition fails
    rules.push_back({true, "nobody", "#0", ""});              // a name no parameter has: nothing
    const auto f = plugins::gui_flags(rules, names, d);
    require_eq(f.size(), names.size(), "one flag pair per parameter");
    require(f[0].enabled && f[0].shown, "untouched parameter keeps 1 1");
    require(!f[1].shown && f[1].enabled, "first `a` hidden by the rule");
    require(f[3].shown && f[3].enabled, "second `a` not touched (evSendGuiParameterShow stops at the first name)");
    require(!f[2].enabled && f[2].shown, "b disabled, still shown");
    require(f[4].enabled && f[4].shown, "c: show 7 -> 1, the conditional disable not taken");
    // the same rules with mode == 3: a hidden, c disabled
    const auto g = plugins::gui_flags(rules, names, block({{0, iv(3)}, {4, iv(1)}}));
    require(g[1].shown && g[2].enabled && !g[4].enabled, "rules follow the values");
    // a rule whose `valid` expression fails: the plugin code before PLUGIN_GUI_STATUS may have written a field the rule reads
    plugins::GuiRule guarded{true, "a", "#1", "", "(== (i 0) #3)"};
    try {
        plugins::gui_flags({guarded}, names, d);
        throw std::runtime_error("accepted a rule whose validity expression is false");
    } catch (const plugins::GuiStatusError& e) {
        require(std::string(e.what()).find("before PLUGIN_GUI_STATUS") != std::string::npos, std::string("validity error text: ") + e.what());
    }
    guarded.valid = "(== (i 0) #2)";
    require(plugins::gui_flags({guarded}, names, d)[1].shown, "a rule whose validity expression holds is applied");
    // a rule that reads an offset no parameter has is an error, not a guess
    try {
        plugins::gui_flags({{true, "a", "(i 8)", ""}}, names, d);
        throw std::runtime_error("accepted a working-field read");
    } catch (const plugins::GuiStatusError&) {
    }
}

void test_catalog_lines() {
    const std::string text =
        "# test\n"
        "PLUGIN\tGated\t2\tTools\t0\t0\t0\n"
        "PARAM\t2\t0\tmode\tMode\t1\t0\t3\t0\t0\t0\t\t\t\t\t0\n"
        "PARAM\t6\t0\tgo\tGo\t0\t0\t0\t0\t0\t0\t\t\t\t\t4\n"
        "PARAM\t1\t0\twidth\tWidth\t10\t0\t100\t0\t0\t0\t\t\t\t\t4\n"
        "GUI\tshow\twidth\t(== (i 0) #2)\t\n"
        "GUI\tstatus\tgo\t#0\t(< (f 4) #5)\t(! (i 0))\n"
        "PLUGIN\tStopped\t2\tTools\t0\t0\t0\n"
        "PARAM\t2\t0\tmode\tMode\t1\t0\t3\t0\t0\t0\t\t\t\t\n"
        "GUISTOP\tcall *(void (__thiscall **)(int))(*(_DWORD *)v1 + 20)\n";
    const auto reg = plugins::Registry::parse(text);
    const auto* gated = reg.find("Gated");
    require(gated && !gated->gui_state && gated->gui_stop.empty(), "Gated has rules, no stop");
    require_eq(gated->parameters.size(), std::size_t(3), "Gated parameters");
    require_eq(gated->parameters[0].offset, 0, "offset of mode");
    require_eq(gated->parameters[1].offset, 4, "a push button shares the next slot");
    require_eq(gated->parameters[2].offset, 4, "offset of width");
    require_eq(gated->gui_rules.size(), std::size_t(2), "two rules");
    require(gated->gui_rules[0].show && gated->gui_rules[0].name == "width" && gated->gui_rules[0].state == "(== (i 0) #2)" && gated->gui_rules[0].cond.empty(), "rule 1");
    require(!gated->gui_rules[1].show && gated->gui_rules[1].cond == "(< (f 4) #5)" && gated->gui_rules[1].valid == "(! (i 0))" && gated->gui_rules[0].valid.empty(), "rule 2");
    const auto* stopped = reg.find("Stopped");
    require(stopped && stopped->gui_state && stopped->gui_stop.find("__thiscall") != std::string::npos, "GUISTOP sets the flag and the reason");
    require_eq(stopped->parameters[0].offset, -1, "a 15 field PARAM line has no offset");
    // PARAMETER GET is unchanged by the GUI lines (PluginHandler::built_in_command prints the registration only)
    require_eq(plugins::Registry::parameter_get(*gated), std::string("{ \"mode\" \"Mode\" INT 1 0 3} { \"go\" \"Go\" PUSHBUTTON} { \"width\" \"Width\" FLOAT 10.000000 0.000000 100.000000} "), "PARAMETER GET");
    for (const char* bad : {"PLUGIN\tX\t2\t\t0\t0\t0\nGUI\tshow\tonly\n", "PLUGIN\tX\t2\t\t0\t0\t0\nGUI\thide\tp\t#1\t\n", "GUISTOP\tx\n", "PLUGIN\tX\t2\t\t0\t0\t0\nGUISTOP\n"}) {
        try {
            plugins::Registry::parse(bad);
            throw std::runtime_error(std::string("accepted ") + bad);
        } catch (const std::runtime_error& e) {
            require(std::string(e.what()).find("plugin catalog") != std::string::npos, std::string("wrong error for ") + bad + ": " + e.what());
        }
    }
}

std::string read_text(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    require(in.good(), "cannot read " + path);
    return std::string((std::istreambuf_iterator<char>(in)), {});
}

// Plugin DATA GET through the document layer: the flags of the answer follow the rules; a plugin whose rules could not be extracted is an explicit error with the reason.
void test_data_get() {
    const std::string kData = VIDELICET_SCENE_EDIT_DATA;
    auto ed = SceneEditor::new_scene(SceneConfig::from_viz_cfg(read_text(kData + "/viz_cfg_hd.txt")), "t/gui");
    const std::string S = "SCENE*t/gui";
    const auto catalog = [](std::string_view kind, std::string_view name) -> std::optional<PluginSchema> {
        if (kind != "FUNCTION" || (name != "Gated" && name != "Stopped" && name != "NoOffsets")) return std::nullopt;
        PluginSchema s;
        s.name = std::string(name);
        doc::PluginParameter mode, go, width, label, info;
        mode.name = "mode"; mode.type = 2; mode.scalar = 1;
        go.name = "go"; go.type = 6;
        width.name = "width"; width.type = 1; width.scalar = std::bit_cast<std::uint32_t>(10.0f);
        label.name = "label"; label.type = 8; label.text = "abc";
        info.name = "about"; info.type = 10;
        s.parameters = {mode, go, width, label, info};
        s.hidden = {false, false, false, false, false};
        s.info_text = {"", "", "", "", "About"};
        if (name == "Stopped") {
            s.gui_state_dynamic = true;
            s.gui_stop = "virtual call on the plugin object";
            return s;
        }
        if (name == "NoOffsets") {
            s.gui_rules.push_back({true, "width", "#1", ""});
            return s;  // rules without offsets: the catalog line was 15 fields
        }
        s.offsets = {0, 4, 4, 8, 12};
        s.gui_rules.push_back({true, "width", "(== (i 0) #2)", ""});                         // shown only in mode 2
        s.gui_rules.push_back({false, "go", "#0", "(< (f 4) #5)"});                           // disabled while width < 5
        s.gui_rules.push_back({false, "label", "(! (strcmp (s 8) \"abc\"))", ""});             // enabled while the text is "abc"
        s.gui_rules.push_back({true, "about", "(strlen (s 8))", ""});                           // the info line shown while the text is not empty
        return s;
    };
    ed.set_plugin_catalog(catalog);
    ed.execute(S + "*TREE ADD");
    const std::string c = S + "*TREE*1";
    ed.execute(c + "*FUNCTION SET BUILT_IN*FUNCTION*Gated");
    // defaults: mode 1 -> width hidden; width 10 -> go enabled; label "abc" -> enabled; about shown
    require_eq(ed.execute(c + "*FUNCTION*Gated*DATA GET"), std::string(" { 1 1 1 }  { - 1 1 }  { 10.000000 1 0 }  { \"abc\" 1 1 }  { \"About\" 1 }"), "DATA GET with the defaults");
    ed.execute(c + "*FUNCTION*Gated*mode SET 2");
    ed.execute(c + "*FUNCTION*Gated*width SET 3");
    ed.execute(c + "*FUNCTION*Gated*label SET xyz");
    require_eq(ed.execute(c + "*FUNCTION*Gated*DATA GET"), std::string(" { 2 1 1 }  { - 0 1 }  { 3.000000 1 1 }  { \"xyz\" 0 1 }  { \"About\" 1 }"), "DATA GET after the edits");
    ed.execute(c + "*FUNCTION*Gated*label SET ");
    require_eq(ed.execute(c + "*FUNCTION*Gated*DATA GET"), std::string(" { 2 1 1 }  { - 0 1 }  { 3.000000 1 1 }  { \"\" 0 1 }  { \"About\" 0 }"), "info line hidden by the rule");
    ed.execute(c + "*FUNCTION SET BUILT_IN*FUNCTION*Stopped");
    try {
        ed.execute(c + "*FUNCTION*Stopped*DATA GET");
        throw std::runtime_error("Stopped DATA GET did not fail");
    } catch (const Unreconstructed& e) {
        require(std::string(e.what()).find("virtual call on the plugin object") != std::string::npos, std::string("the reason is reported: ") + e.what());
    }
    ed.execute(c + "*FUNCTION SET BUILT_IN*FUNCTION*NoOffsets");
    try {
        ed.execute(c + "*FUNCTION*NoOffsets*DATA GET");
        throw std::runtime_error("NoOffsets DATA GET did not fail");
    } catch (const Unreconstructed& e) {
        require(std::string(e.what()).find("offsets") != std::string::npos, std::string("missing offsets reported: ") + e.what());
    }
}

}  // namespace

int main() {
    try {
        test_evaluate();
        test_flags();
        test_catalog_lines();
        test_data_get();
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
    std::cout << "plugin_gui_status_tests: ok\n";
    return 0;
}
