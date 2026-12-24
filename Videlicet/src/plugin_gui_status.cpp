// The GUI state rules of plugin parameters (include/videlicet/plugin_gui_status.hpp): a small s-expression evaluator over the plugin's stored values and the
// first-match-by-name flag write of evSendGuiStatus 00606D20 / evSendGuiParameterShow 00606FB0.
#include "videlicet/plugin_gui_status.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace videlicet::plugins {

namespace {

struct Node {
    enum class Type { Number, Text, List } type = Type::Number;
    double number = 0;
    std::string text;  // Text: the string; List: the operator symbol
    std::vector<Node> items;
};

struct Parser {
    const std::string& s;
    std::size_t at = 0;
    explicit Parser(const std::string& text) : s(text) {}
    void skip() { while (at < s.size() && (s[at] == ' ' || s[at] == '\t' || s[at] == '\n' || s[at] == '\r')) ++at; }
    Node parse() {
        skip();
        if (at >= s.size()) throw GuiStatusError("GUI rule expression ends early: " + s);
        Node n;
        const char c = s[at];
        if (c == '(') {
            ++at;
            skip();
            std::size_t start = at;
            while (at < s.size() && s[at] != ' ' && s[at] != ')') ++at;
            n.type = Node::Type::List;
            n.text = s.substr(start, at - start);
            while (true) {
                skip();
                if (at >= s.size()) throw GuiStatusError("GUI rule expression misses ')': " + s);
                if (s[at] == ')') { ++at; break; }
                n.items.push_back(parse());
            }
            return n;
        }
        if (c == '#' || c == '%' || (c >= '0' && c <= '9') || (c == '-' && at + 1 < s.size() && s[at + 1] >= '0' && s[at + 1] <= '9')) {  // `#int`, `%float`, or a bare offset
            std::size_t start = (c == '#' || c == '%') ? ++at : at;
            while (at < s.size() && s[at] != ' ' && s[at] != ')') ++at;
            n.number = std::strtod(s.substr(start, at - start).c_str(), nullptr);
            return n;
        }
        if (c == '"') {
            ++at;
            n.type = Node::Type::Text;
            while (at < s.size() && s[at] != '"') {
                if (s[at] == '\\' && at + 1 < s.size()) {
                    ++at;
                    n.text += s[at] == 'n' ? '\n' : s[at] == 't' ? '\t' : s[at];
                } else {
                    n.text += s[at];
                }
                ++at;
            }
            if (at >= s.size()) throw GuiStatusError("GUI rule string is not closed: " + s);
            ++at;
            return n;
        }
        throw GuiStatusError("GUI rule expression not understood at '" + s.substr(at) + "'");
    }
};

struct Value {
    bool is_text = false;
    double number = 0;
    std::string text;
    double num() const { return is_text ? 1.0 : number; }  // a char* compared or tested as a number: the pointer, never null here
};

Value number(double d) { Value v; v.number = d; return v; }

const std::string& text_of(const Value& v) {
    if (!v.is_text) throw GuiStatusError("GUI rule uses a number as a string");
    return v.text;
}

struct Evaluator {
    const std::function<std::optional<GuiValue>(int)>& read;

    Value field(const Node& n, char kind) const {
        if (n.items.size() != 1) throw GuiStatusError("GUI rule field read needs one offset");
        const int off = static_cast<int>(n.items[0].number);
        const auto v = read(off);
        if (!v) throw GuiStatusError("PLUGIN_GUI_STATUS reads data offset " + std::to_string(off) + ", which no registered parameter occupies (a working field of the plugin)");
        switch (kind) {
            case 'i':
                if (v->kind == GuiValue::Kind::String) throw GuiStatusError("PLUGIN_GUI_STATUS reads the string at offset " + std::to_string(off) + " as an int");
                return number(static_cast<double>(static_cast<std::int32_t>(v->bits)));
            case 'b':
                if (v->kind == GuiValue::Kind::String) throw GuiStatusError("PLUGIN_GUI_STATUS reads the string at offset " + std::to_string(off) + " as a byte");
                return number(static_cast<double>(v->bits & 0xFFu));
            case 'f':
                if (v->kind == GuiValue::Kind::String) throw GuiStatusError("PLUGIN_GUI_STATUS reads the string at offset " + std::to_string(off) + " as a float");
                return number(static_cast<double>(std::bit_cast<float>(v->bits)));
            default: {
                if (v->kind != GuiValue::Kind::String) throw GuiStatusError("PLUGIN_GUI_STATUS reads offset " + std::to_string(off) + " as a string, but the parameter there is not one");
                Value s;
                s.is_text = true;
                s.text = v->text;
                return s;
            }
        }
    }

    Value eval(const Node& n) const {
        if (n.type == Node::Type::Number) return number(n.number);
        if (n.type == Node::Type::Text) { Value v; v.is_text = true; v.text = n.text; return v; }
        const std::string& op = n.text;
        if (op == "i" || op == "f" || op == "b" || op == "s") return field(n, op[0]);
        auto arg = [&](std::size_t k) { if (k >= n.items.size()) throw GuiStatusError("GUI rule operator " + op + " misses an argument"); return eval(n.items[k]); };
        auto both_text = [&](const Value& a, const Value& b) { return a.is_text && b.is_text; };
        if (op == "!") return number(arg(0).num() == 0 ? 1 : 0);
        if (op == "~") return number(static_cast<double>(~static_cast<std::int32_t>(arg(0).num())));
        if (op == "?:") return arg(0).num() != 0 ? arg(1) : arg(2);
        if (op == "&&") return number(arg(0).num() != 0 && arg(1).num() != 0 ? 1 : 0);
        if (op == "||") return number(arg(0).num() != 0 || arg(1).num() != 0 ? 1 : 0);
        if (op == "sc") {
            const Value s = arg(0);
            const auto k = static_cast<std::size_t>(arg(1).num());
            const std::string& t = text_of(s);
            return number(k < t.size() ? static_cast<double>(static_cast<unsigned char>(t[k])) : 0.0);
        }
        if (op == "strlen") return number(static_cast<double>(text_of(arg(0)).size()));
        if (op == "strcmp") return number(static_cast<double>(std::strcmp(text_of(arg(0)).c_str(), text_of(arg(1)).c_str())));
        if (op == "stricmp") {
            std::string a = text_of(arg(0)), b = text_of(arg(1));
            for (auto& c : a) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            for (auto& c : b) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return number(static_cast<double>(std::strcmp(a.c_str(), b.c_str())));
        }
        if (op == "strncmp" || op == "strnicmp") {
            std::string a = text_of(arg(0)), b = text_of(arg(1));
            const auto k = static_cast<std::size_t>(arg(2).num());
            if (op == "strnicmp") {
                for (auto& c : a) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                for (auto& c : b) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            return number(static_cast<double>(std::strncmp(a.c_str(), b.c_str(), k)));
        }
        if (op == "atoi") return number(static_cast<double>(std::atoi(text_of(arg(0)).c_str())));
        if (op == "atof") return number(std::atof(text_of(arg(0)).c_str()));
        if (op == "abs") return number(std::fabs(arg(0).num()));
        if (op == "fabs") return number(std::fabs(arg(0).num()));
        const Value a = arg(0), b = arg(1);
        if (op == "==") return number(both_text(a, b) ? (a.text == b.text ? 1 : 0) : (a.num() == b.num() ? 1 : 0));
        if (op == "!=") return number(both_text(a, b) ? (a.text != b.text ? 1 : 0) : (a.num() != b.num() ? 1 : 0));
        if (op == "<") return number(a.num() < b.num() ? 1 : 0);
        if (op == ">") return number(a.num() > b.num() ? 1 : 0);
        if (op == "<=") return number(a.num() <= b.num() ? 1 : 0);
        if (op == ">=") return number(a.num() >= b.num() ? 1 : 0);
        if (op == "+") return number(a.num() + b.num());
        if (op == "-") return number(a.num() - b.num());
        if (op == "*") return number(a.num() * b.num());
        if (op == "/") return number(b.num() == 0 ? 0 : a.num() / b.num());
        if (op == "%") { const auto y = static_cast<std::int64_t>(b.num()); return number(y == 0 ? 0 : static_cast<double>(static_cast<std::int64_t>(a.num()) % y)); }
        if (op == "&") return number(static_cast<double>(static_cast<std::int64_t>(a.num()) & static_cast<std::int64_t>(b.num())));
        if (op == "|") return number(static_cast<double>(static_cast<std::int64_t>(a.num()) | static_cast<std::int64_t>(b.num())));
        if (op == "^") return number(static_cast<double>(static_cast<std::int64_t>(a.num()) ^ static_cast<std::int64_t>(b.num())));
        throw GuiStatusError("GUI rule operator not known: " + op);
    }
};

}  // namespace

double gui_evaluate(const std::string& expression, const std::function<std::optional<GuiValue>(int)>& read) {
    Parser p(expression);
    const Node n = p.parse();
    p.skip();
    if (p.at != expression.size()) throw GuiStatusError("GUI rule expression has trailing text: " + expression);
    return Evaluator{read}.eval(n).num();
}

std::vector<GuiFlags> gui_flags(const std::vector<GuiRule>& rules, const std::vector<std::string>& names, const std::function<std::optional<GuiValue>(int)>& read) {
    std::vector<GuiFlags> flags(names.size());
    for (const auto& rule : rules) {
        if (!rule.valid.empty() && gui_evaluate(rule.valid, read) == 0)
            throw GuiStatusError("the GUI state of " + rule.name + " depends on a write the plugin code makes before PLUGIN_GUI_STATUS (a helper such as checkStatus changes a field the rule reads), which is not reconstructed for these values");
        if (!rule.cond.empty() && gui_evaluate(rule.cond, read) == 0) continue;
        const bool state = gui_evaluate(rule.state, read) != 0;  // evSendGuiStatus: a state above 1 is 1, else state != 0
        for (std::size_t i = 0; i < names.size(); ++i) {  // the first parameter of that name; none: nothing
            if (names[i] != rule.name) continue;
            (rule.show ? flags[i].shown : flags[i].enabled) = state;
            break;
        }
    }
    return flags;
}

}  // namespace videlicet::plugins
