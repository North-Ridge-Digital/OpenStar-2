#include "videlicet/plugin_registry.hpp"

#include <cstdio>
#include <thread>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif
#include <cstdlib>
#include <stdexcept>

namespace videlicet::plugins {

namespace {

std::string unescape(std::string_view text) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\\' && i + 1 < text.size()) {
            ++i;
            out += text[i] == 't' ? '\t' : text[i] == 'n' ? '\n' : text[i] == 'r' ? '\r' : text[i];
        } else {
            out += text[i];
        }
    }
    return out;
}

std::vector<std::string_view> split_tabs(std::string_view line) {
    std::vector<std::string_view> fields;
    std::size_t start = 0;
    while (true) {
        const auto tab = line.find('\t', start);
        if (tab == std::string_view::npos) {
            fields.push_back(line.substr(start));
            break;
        }
        fields.push_back(line.substr(start, tab - start));
        start = tab + 1;
    }
    return fields;
}

// add_escape_sequences_for_gui 005CB920: a backslash before { } " and \ (the GUI reads the answer as a Tcl list)
std::string gui_escape(const std::string& text) {
    std::string out;
    for (const char c : text) {
        if (c == '{' || c == '}' || c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out;
}

std::string format(const char* pattern, double a) {
    char buffer[64];
    std::snprintf(buffer, sizeof buffer, pattern, a);
    return buffer;
}

}  // namespace

Registry Registry::parse(std::string_view text) {
    Registry registry;
    std::size_t at = 0;
    while (at < text.size()) {
        auto end = text.find('\n', at);
        if (end == std::string_view::npos) end = text.size();
        std::string_view line = text.substr(at, end - at);
        at = end + 1;
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (line.empty() || line.front() == '#') continue;
        const auto f = split_tabs(line);
        if (f[0] == "PLUGIN") {
            if (f.size() < 5 || f.size() > 7) throw std::runtime_error("plugin catalog: PLUGIN line needs 5 to 7 fields: " + std::string(line));
            Registration r;
            r.name = unescape(f[1]);
            r.type = std::atoi(std::string(f[2]).c_str());
            r.folder = unescape(f[3]);
            r.use_lod = f[4] == "1";
            r.incomplete = f.size() >= 6 && f[5] == "1";
            r.gui_state = f.size() == 7 && f[6] == "1";
            registry.plugins_.push_back(std::move(r));
        } else if (f[0] == "GUI") {  // GUI <status|show> <parameter> <state expression> <condition expression or empty>
            if (registry.plugins_.empty() || (f.size() != 5 && f.size() != 6) || (f[1] != "status" && f[1] != "show")) throw std::runtime_error("plugin catalog: bad GUI line: " + std::string(line));
            GuiRule rule;
            rule.show = f[1] == "show";
            rule.name = unescape(f[2]);
            rule.state = unescape(f[3]);
            rule.cond = unescape(f[4]);
            if (f.size() == 6) rule.valid = unescape(f[5]);
            registry.plugins_.back().gui_rules.push_back(std::move(rule));
        } else if (f[0] == "GUISTOP") {  // GUISTOP <reason>: the rules of this plugin's PLUGIN_GUI_STATUS could not be extracted
            if (registry.plugins_.empty() || f.size() != 2) throw std::runtime_error("plugin catalog: bad GUISTOP line: " + std::string(line));
            registry.plugins_.back().gui_stop = unescape(f[1]);
            registry.plugins_.back().gui_state = true;
        } else if (f[0] == "PARAM") {
            if (registry.plugins_.empty() || registry.plugins_.back().incomplete || f.size() < 15 || f.size() > 17) throw std::runtime_error("plugin catalog: bad PARAM line: " + std::string(line));
            Parameter p;
            p.kind = static_cast<Kind>(std::atoi(std::string(f[1]).c_str()));
            p.hidden = f[2] == "1";
            p.name = unescape(f[3]);
            p.label = unescape(f[4]);
            p.number = std::strtod(std::string(f[5]).c_str(), nullptr);
            p.min = std::strtod(std::string(f[6]).c_str(), nullptr);
            p.max = std::strtod(std::string(f[7]).c_str(), nullptr);
            p.width = std::atoi(std::string(f[8]).c_str());
            p.height = std::atoi(std::string(f[9]).c_str());
            p.separator = static_cast<char>(std::atoi(std::string(f[10]).c_str()));
            p.text = unescape(f[11]);
            p.text2 = unescape(f[12]);
            p.text3 = unescape(f[13]);
            std::string_view items = f[14];
            while (!items.empty()) {
                const auto sep = items.find('\x1f');
                p.items.push_back(unescape(items.substr(0, sep)));
                if (sep == std::string_view::npos) break;
                items.remove_prefix(sep + 1);
            }
            if (f.size() >= 16) p.offset = std::atoi(std::string(f[15]).c_str());
            if (f.size() == 17) {
                if (f[16] == "1") p.text_unknown = true;
                else if (f[16].substr(0, 4) == "cfg:") p.default_config = std::string(f[16].substr(4));
                else if (f[16] == "dp:types") p.datapool_type_items = true;
                else if (f[16] == "sys:cpus") p.system_max = "cpus";
                else throw std::runtime_error("plugin catalog: bad PARAM field 17: " + std::string(line));
            }
            registry.plugins_.back().parameters.push_back(std::move(p));
        } else {
            throw std::runtime_error("plugin catalog: unknown line: " + std::string(line));
        }
    }
    return registry;
}

const Registration* Registry::find(std::string_view name) const {
    for (const auto& r : plugins_)
        if (r.name == name) return &r;
    return nullptr;
}

bool Registry::parameter_get_unknown(const Registration& plugin) {
    for (const auto& p : plugin.parameters)
        if (!p.hidden && p.text_unknown) return true;
    return false;
}

std::string Registry::parameter_get(const Registration& plugin) {
    std::string s;
    for (const auto& p : plugin.parameters) {
        if (p.hidden) continue;
        s += "{ \"" + p.name + "\" \"" + p.label + "\"";
        char buffer[512];
        switch (p.kind) {
            case Kind::Float:
                std::snprintf(buffer, sizeof buffer, " FLOAT %f %f %f", static_cast<double>(static_cast<float>(p.number)), static_cast<double>(static_cast<float>(p.min)),
                              static_cast<double>(static_cast<float>(p.max)));
                s += buffer;
                break;
            case Kind::Int:  // the slots hold floats; the answer prints their integer values
                std::snprintf(buffer, sizeof buffer, " INT %d %d %d", static_cast<int>(static_cast<float>(p.number)), static_cast<int>(static_cast<float>(p.min)),
                              static_cast<int>(static_cast<float>(p.max)));
                s += buffer;
                break;
            case Kind::Bool:
                std::snprintf(buffer, sizeof buffer, " BOOL %d 0 1", p.number != 0 ? 1 : 0);
                s += buffer;
                break;
            case Kind::Color:
                std::snprintf(buffer, sizeof buffer, " COLOR %d 0 0", static_cast<int>(static_cast<unsigned>(p.number)));
                s += buffer;
                break;
            case Kind::Radio:
                std::snprintf(buffer, sizeof buffer, " RADIO %d ", static_cast<int>(p.number));
                s += buffer;
                for (const auto& item : p.items) s += "\"" + item + "\" ";
                break;
            case Kind::PushButton: s += " PUSHBUTTON"; break;
            case Kind::File: s += " FILE {" + p.text + "} {" + p.text2 + "} {" + p.text3 + "}"; break;
            case Kind::String:
                std::snprintf(buffer, sizeof buffer, "\" %d %d \"", static_cast<int>(p.min), static_cast<int>(p.max));
                s += " STRING \"" + gui_escape(p.text) + buffer + p.text2 + "\"";
                break;
            case Kind::Dir: s += " DIR {" + p.text + "}"; break;
            case Kind::Info: s += " INFO \"" + p.text + "\""; break;
            case Kind::Text:
                std::snprintf(buffer, sizeof buffer, "\" %d %d ", p.width, p.height);
                s += " TEXT \"" + gui_escape(p.text) + buffer;
                break;
            case Kind::List:
                std::snprintf(buffer, sizeof buffer, " LIST %d %d %d ", static_cast<int>(p.number), p.width, p.height);
                s += buffer;
                for (const auto& item : p.items) s += "\"" + item + "\" ";
                break;
            case Kind::Image: s += " IMAGE \"" + p.text + "\""; break;
            case Kind::Font: s += " FONT \"" + p.text + "\""; break;
            case Kind::HList:
                std::snprintf(buffer, sizeof buffer, " HLIST %d \"%c\" %d %d ", static_cast<int>(p.number), p.separator, p.width, p.height);
                s += buffer;
                for (const auto& item : p.items) s += "\"" + item + "\" ";
                break;
            case Kind::Container: s += " CONTAINER \"" + p.text + "\""; break;
        }
        s += "} ";
    }
    if (plugin.use_lod) s += "USE_LOD";
    return s;
}

int Registry::processor_count() {
#ifdef _WIN32
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return static_cast<int>(info.dwNumberOfProcessors);
#else
    const auto n = std::thread::hardware_concurrency();
    return n ? static_cast<int>(n) : 1;
#endif
}
}  // namespace videlicet::plugins
