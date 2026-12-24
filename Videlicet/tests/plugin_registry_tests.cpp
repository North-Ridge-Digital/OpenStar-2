// Plugin registrations: the catalog text and the PARAMETER GET answer of PluginHandler::built_in_command 00604D80, one parameter of every type. The wanted texts are the
// printf formats of the decompile (" FLOAT %f %f %f", " INT %d %d %d", " BOOL %d 0 1", " COLOR %d 0 0", " RADIO %d " + quoted items, " PUSHBUTTON",
// " FILE {%s} {%s} {%s}", " STRING \"%s\" %d %d \"%s\"", " DIR {%s}", " INFO \"%s\"", " TEXT \"%s\" %d %d ", " LIST %d %d %d " + items, " IMAGE \"%s\"",
// " FONT \"%s\"", " HLIST %d \"%c\" %d %d " + items, " CONTAINER \"%s\""), `{ "name" "label"` before and "} " after, USE_LOD last.
#include "videlicet/plugin_registry.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

using namespace videlicet::plugins;

namespace {

void require(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}
void expect(const std::string& actual, const std::string& wanted, const std::string& what) {
    if (actual != wanted) throw std::runtime_error(what + ": got <" + actual + "> wanted <" + wanted + ">");
}

// PARAM fields: kind hidden name label number min max width height sep text text2 text3 items
std::string param(int kind, int hidden, const std::string& name, const std::string& label, const std::string& number = "0", const std::string& min = "0", const std::string& max = "0",
                  int width = 0, int height = 0, int sep = 0, const std::string& text = "", const std::string& text2 = "", const std::string& text3 = "", const std::string& items = "") {
    return "PARAM\t" + std::to_string(kind) + "\t" + std::to_string(hidden) + "\t" + name + "\t" + label + "\t" + number + "\t" + min + "\t" + max + "\t" + std::to_string(width) + "\t" +
           std::to_string(height) + "\t" + std::to_string(sep) + "\t" + text + "\t" + text2 + "\t" + text3 + "\t" + items + "\n";
}

void test_every_parameter_type() {
    const std::string catalog =
        "# a comment\n"
        "PLUGIN\tDemo\t2\tTools\t1\n" +
        param(1, 0, "Speed", "Speed", "0.5", "-1", "100") + param(2, 0, "Count", "Count", "3", "0", "10") + param(3, 0, "On", "On", "1") + param(4, 0, "Tint", "Tint", "16711935") +
        param(5, 0, "Axis", "Axis", "1", "0", "0", 0, 0, 0, "", "", "", "X\x1fY\x1fZ") + param(6, 0, "Go", "Go Now") + param(7, 0, "File", "File", "0", "0", "0", 0, 0, 0, "a.txt", "C:/x", "*.txt") +
        param(8, 0, "Text1", "Name", "0", "20", "50", 0, 0, 0, "he{l}lo\\\\\"", "[a-z]") + param(9, 0, "Dir", "Dir", "0", "0", "0", 0, 0, 0, "C:/d") + param(10, 0, "info", "", "0", "0", "0", 0, 0, 0, "About") +
        param(11, 0, "Body", "", "0", "0", "0", 30, 4, 0, "line") + param(12, 0, "Pick", "Pick", "2", "0", "0", 12, 5, 0, "", "", "", "one\x1ftwo") + param(13, 0, "Pic", "Pic", "0", "0", "0", 0, 0, 0, "IMAGE*x") +
        param(14, 0, "Fnt", "Fnt", "0", "0", "0", 0, 0, 0, "FONT*y") + param(15, 0, "Tree", "Tree", "0", "0", "0", 20, 6, '/', "", "", "", "a/b\x1f" "c") + param(16, 0, "Con", "Con", "0", "0", "0", 0, 0, 0, "CONT") +
        param(1, 1, "Hidden", "Hidden", "1", "0", "1");
    const auto registry = Registry::parse(catalog);
    require(registry.all().size() == 1 && registry.all()[0].parameters.size() == 17, "parsed one plugin with 17 parameters");
    const auto* demo = registry.find("Demo");
    require(demo && demo->type == 2 && demo->folder == "Tools" && demo->use_lod, "plugin header");
    expect(Registry::parameter_get(*demo),
           "{ \"Speed\" \"Speed\" FLOAT 0.500000 -1.000000 100.000000} "
           "{ \"Count\" \"Count\" INT 3 0 10} "
           "{ \"On\" \"On\" BOOL 1 0 1} "
           "{ \"Tint\" \"Tint\" COLOR 16711935 0 0} "
           "{ \"Axis\" \"Axis\" RADIO 1 \"X\" \"Y\" \"Z\" } "
           "{ \"Go\" \"Go Now\" PUSHBUTTON} "
           "{ \"File\" \"File\" FILE {a.txt} {C:/x} {*.txt}} "
           "{ \"Text1\" \"Name\" STRING \"he\\{l\\}lo\\\\\\\"\" 20 50 \"[a-z]\"} "
           "{ \"Dir\" \"Dir\" DIR {C:/d}} "
           "{ \"info\" \"\" INFO \"About\"} "
           "{ \"Body\" \"\" TEXT \"line\" 30 4 } "
           "{ \"Pick\" \"Pick\" LIST 2 12 5 \"one\" \"two\" } "
           "{ \"Pic\" \"Pic\" IMAGE \"IMAGE*x\"} "
           "{ \"Fnt\" \"Fnt\" FONT \"FONT*y\"} "
           "{ \"Tree\" \"Tree\" HLIST 0 \"/\" 20 6 \"a/b\" \"c\" } "
           "{ \"Con\" \"Con\" CONTAINER \"CONT\"} "
           "USE_LOD",
           "PARAMETER GET");
}

void test_errors_and_lookup() {
    bool threw = false;
    try {
        Registry::parse("BOGUS\tline\n");
    } catch (const std::runtime_error&) {
        threw = true;
    }
    require(threw, "an unknown line is an error");
    threw = false;
    try {
        Registry::parse("PARAM\t1\t0\tx\n");
    } catch (const std::runtime_error&) {
        threw = true;
    }
    require(threw, "a PARAM before any PLUGIN, or with too few fields, is an error");
    const auto registry = Registry::parse("PLUGIN\tA\t1\t\t0\nPLUGIN\tB\t8\t\t0\n");
    require(registry.find("A") && registry.find("B") && !registry.find("C"), "lookup by name");
    expect(Registry::parameter_get(*registry.find("A")), "", "a plugin without parameters answers the empty text");
    // the sixth PLUGIN field marks a registration that could not be extracted; PARAM lines under it are an error (they are never written)
    const auto flagged = Registry::parse("PLUGIN\tI\t2\tF\t0\t1\nPLUGIN\tC\t2\tF\t0\t0\n" + param(3, 0, "On", "On", "1"));
    require(flagged.find("I")->incomplete && !flagged.find("C")->incomplete, "incomplete flag");
    require(flagged.find("I")->parameters.empty() && flagged.find("C")->parameters.size() == 1, "parameters belong to the last plugin");
    threw = false;
    try {
        Registry::parse("PLUGIN\tI\t2\tF\t0\t1\n" + param(3, 0, "On", "On", "1"));
    } catch (const std::runtime_error&) {
        threw = true;
    }
    require(threw, "a PARAM under an incomplete plugin is an error");
    // the 17th PARAM field: an info line whose text the plugin builds at run time (plugin_catalog_build.py keeps the registration and marks the text unknown)
    {
        const auto info = Registry::parse("PLUGIN\tR\t1\t\t0\t0\n" + param(1, 0, "w", "Width", "1").substr(0, param(1, 0, "w", "Width", "1").size() - 1) + "\t4\n" +
                                          "PARAM\t10\t0\tinfo\t\t0\t0\t0\t0\t0\t0\t\t\t\t\t8\t1\n");
        const auto* r = info.find("R");
        require(r && r->parameters.size() == 2 && !r->parameters[0].text_unknown && r->parameters[1].text_unknown && r->parameters[0].offset == 4, "PARAM text unknown flag");
        require(Registry::parameter_get_unknown(*r), "PARAMETER GET of a visible unknown info text is unknown");
        const auto hidden = Registry::parse("PLUGIN\tR\t1\t\t0\t0\nPARAM\t10\t1\tinfo\t\t0\t0\t0\t0\t0\t0\t\t\t\t\t8\t1\n");
        require(!Registry::parameter_get_unknown(*hidden.find("R")), "a hidden info line is not printed");
        threw = false;
        try {
            Registry::parse("PLUGIN\tR\t1\t\t0\t0\nPARAM\t10\t0\tinfo\t\t0\t0\t0\t0\t0\t0\t\t\t\t\t8\t1\tx\n");
        } catch (const std::runtime_error&) {
            threw = true;
        }
        require(threw, "a PARAM line with 18 fields is an error");
        const auto cfg = Registry::parse("PLUGIN\tC\t2\t\t0\t0\nPARAM\t2\t0\tw\tW\t0\t4\t4096\t0\t0\t0\t\t\t\t\t12\tcfg:MapServerDefaultImageWidth\n");
        require(cfg.find("C")->parameters[0].default_config == "MapServerDefaultImageWidth" && !cfg.find("C")->parameters[0].text_unknown, "a default from the configuration");
        threw = false;
        try {
            Registry::parse("PLUGIN\tC\t2\t\t0\t0\nPARAM\t2\t0\tw\tW\t0\t4\t4096\t0\t0\t0\t\t\t\t\t12\tx\n");
        } catch (const std::runtime_error&) {
            threw = true;
        }
        require(threw, "an unknown 17th field is an error");
        const auto dp = Registry::parse("PLUGIN\tD\t2\t\t0\t0\nPARAM\t12\t0\tType\tType\t0\t0\t0\t400\t80\t0\t\t\t\t\t0\tdp:types\n");
        require(dp.find("D")->parameters[0].datapool_type_items, "a list of the DataPool types");
        const auto cpus = Registry::parse("PLUGIN\tS\t2\t\t0\t0\nPARAM\t2\t0\tpreferred_cpu\tPreferred CPU (0 = Any)\t0\t0\t0\t0\t0\t0\t\t\t\t\t40\tsys:cpus\n");
        require(cpus.find("S")->parameters[0].system_max == "cpus", "a maximum from the machine");
        require(Registry::processor_count() >= 1, "at least one processor");
        threw = false;
        try {
            Registry::parse("PLUGIN\tS\t2\t\t0\t0\nPARAM\t2\t0\tp\tP\t0\t0\t0\t0\t0\t0\t\t\t\t\t40\tsys:ram\n");
        } catch (const std::runtime_error&) {
            threw = true;
        }
        require(threw, "an unknown sys: kind is an error");
    }
    // tabs, newlines and backslashes in text are escaped
    const auto escaped = Registry::parse("PLUGIN\tA\\tB\t1\tF\\\\G\t0\n");
    require(escaped.all()[0].name == "A\tB" && escaped.all()[0].folder == "F\\G", "escape sequences");
}

}  // namespace

int main() {
    try {
        test_every_parameter_type();
        test_errors_and_lookup();
    } catch (const std::exception& e) {
        std::cerr << "plugin registry test failed: " << e.what() << "\n";
        return 1;
    }
    std::cout << "plugin registry tests passed\n";
    return 0;
}
