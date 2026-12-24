// Script text (escape, run) and plugin catalog files.
#include "videlicet/scene_edit.hpp"

#include <algorithm>
#include <charconv>
#include <map>
#include <sstream>

namespace videlicet::scene_edit {

using namespace doc;

std::string script_escape(std::string_view text) {
    std::string out;
    for (const char c : text) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out += c;
        }
    }
    return out;
}

std::string script_unescape(std::string_view text) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\\' && i + 1 < text.size()) {
            switch (text[++i]) {
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                default: out += text[i];
            }
        } else {
            out += text[i];
        }
    }
    return out;
}

std::size_t run_script(SceneEditor& editor, std::string_view script) {
    std::size_t executed = 0, line_number = 0;
    std::size_t pos = 0;
    while (pos <= script.size()) {
        const auto nl = script.find('\n', pos);
        std::string_view line = script.substr(pos, nl == std::string_view::npos ? std::string_view::npos : nl - pos);
        pos = nl == std::string_view::npos ? script.size() + 1 : nl + 1;
        ++line_number;
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (line.empty() || line.front() == '#') continue;
        try {
            editor.execute(script_unescape(line));
        } catch (const CommandError& e) {
            throw CommandError("script line " + std::to_string(line_number) + ": " + e.what());
        }
        ++executed;
    }
    return executed;
}

// ---- catalog ------------------------------------------------------------------------------------------------------------------------

namespace {

bool is_text_type(std::uint32_t t) { return t == 7 || t == 8 || t == 9 || t == 11 || t == 13 || t == 14 || t == 16; }

std::string default_text(const PluginParameter& p) {
    if (is_text_type(p.type)) return script_escape(p.text);
    char buf[24];
    std::snprintf(buf, sizeof buf, "0x%x", p.scalar);
    return buf;
}

}  // namespace

std::string write_catalog(const std::vector<std::pair<std::string, PluginSchema>>& schemas) {
    std::string out = "# plugin catalog: PLUGIN <kind> <name>, then PARAM <name> <type> <default> (0x.. raw bits, or escaped text for string types)\n";
    for (const auto& [kind, schema] : schemas) {
        out += "PLUGIN " + kind + " " + schema.name + "\n";
        for (const auto& p : schema.parameters) out += "PARAM " + p.name + " " + std::to_string(p.type) + " " + default_text(p) + "\n";
    }
    return out;
}

PluginCatalog read_catalog(std::string_view text) {
    auto table = std::make_shared<std::map<std::pair<std::string, std::string>, PluginSchema>>();
    PluginSchema* current = nullptr;
    std::istringstream in{std::string(text)};
    for (std::string line; std::getline(in, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        if (line.rfind("PLUGIN ", 0) == 0) {
            const auto sp = line.find(' ', 7);
            const std::string kind = line.substr(7, sp - 7), name = line.substr(sp + 1);
            current = &(*table)[{kind, name}];
            current->name = name;
        } else if (line.rfind("PARAM ", 0) == 0 && current) {
            const auto a = line.find(' ', 6);
            const auto b = line.find(' ', a + 1);
            PluginParameter p;
            p.name = line.substr(6, a - 6);
            p.type = static_cast<std::uint32_t>(std::stoul(line.substr(a + 1, b - a - 1)));
            const std::string def = b == std::string::npos ? "" : line.substr(b + 1);
            if (is_text_type(p.type)) p.text = script_unescape(def);
            else if (!def.empty()) p.scalar = static_cast<std::uint32_t>(std::stoul(def, nullptr, 16));
            current->parameters.push_back(std::move(p));
        }
    }
    return [table](std::string_view kind, std::string_view name) -> std::optional<PluginSchema> {
        const auto it = table->find({std::string(kind), std::string(name)});
        if (it == table->end()) return std::nullopt;
        return it->second;
    };
}

namespace {

struct Counter {
    std::map<std::pair<std::uint32_t, std::string>, int> counts;
};

void note_plugin(std::map<std::pair<std::string, std::string>, std::pair<PluginSchema, std::map<std::string, Counter>>>& acc, const std::string& kind, const PluginRecord& r) {
    auto& entry = acc[{kind, r.name}];
    if (entry.first.name.empty()) {
        entry.first.name = r.name;
        for (const auto& p : r.parameters) {
            PluginParameter q;
            q.name = p.name;
            q.type = p.type;
            entry.first.parameters.push_back(std::move(q));
        }
    }
    for (const auto& p : r.parameters) ++entry.second[p.name].counts[{p.scalar, p.text}];
}

void walk_containers(const std::vector<ContainerNode>& nodes, std::map<std::pair<std::string, std::string>, std::pair<PluginSchema, std::map<std::string, Counter>>>& acc) {
    for (const auto& n : nodes) {
        const auto& c = n.container;
        if (c.function)
            for (const auto& fp : c.function->plugins)
                if (fp.plugin) note_plugin(acc, "FUNCTION", *fp.plugin);
        if (c.geometry && std::holds_alternative<GeometryDoc>(c.geometry->object)) {
            const auto& g = std::get<GeometryDoc>(c.geometry->object);
            if (std::holds_alternative<GeomPlugin>(g.data) && std::get<GeomPlugin>(g.data).plugin) note_plugin(acc, "GEOM", *std::get<GeomPlugin>(g.data).plugin);
        }
        walk_containers(n.children, acc);
    }
}

}  // namespace

std::vector<std::pair<std::string, PluginSchema>> catalog_from_documents(const std::vector<const SceneDoc*>& scenes) {
    std::map<std::pair<std::string, std::string>, std::pair<PluginSchema, std::map<std::string, Counter>>> acc;
    for (const SceneDoc* s : scenes) {
        if (s->function)
            for (const auto& fp : s->function->plugins)
                if (fp.plugin) note_plugin(acc, "FUNCTION", *fp.plugin);
        walk_containers(s->tree.roots, acc);
    }
    std::vector<std::pair<std::string, PluginSchema>> out;
    for (auto& [key, value] : acc) {
        PluginSchema schema = value.first;
        for (auto& p : schema.parameters) {
            const auto& counts = value.second[p.name].counts;
            int best = -1;
            for (const auto& [k, n] : counts)
                if (n > best) {
                    best = n;
                    p.scalar = k.first;
                    p.text = k.second;
                }
        }
        out.emplace_back(key.first, std::move(schema));
    }
    return out;
}

}  // namespace videlicet::scene_edit
