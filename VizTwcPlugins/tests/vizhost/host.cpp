// vizhost runtime: trace formatting, configured stub results, parameter layout and the scenario
// interpreter. Built as tests/bin/viz.exe so that a plugin's imports from "viz.exe" bind to the
// stubs in stubs.cpp. usage: viz.exe <plugin.evp> <scenario.scn>
#include "host.h"

#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <fstream>
#include <map>
#include <sstream>
#include <vector>

namespace vh {

// ------------------------------------------------------------------ trace
static FILE* g_out = stdout;

void trace(const char* fmt, ...)
{
    va_list a;
    va_start(a, fmt);
    vfprintf(g_out, fmt, a);
    va_end(a);
    fputc('\n', g_out);
    fflush(g_out);
}

std::string fmt_f(double v)
{
    char b[64];
    sprintf(b, "%.9g", v);
    return b;
}

static std::string quote(const char* s)
{
    if (!s) return "NULL";
    std::string r = "\"";
    for (const unsigned char* p = (const unsigned char*)s; *p && r.size() < 4096; ++p) {
        if (*p == '\n') r += "\\n";
        else if (*p == '\t') r += "\\t";
        else if (*p == '"' || *p == '\\') { r += '\\'; r += (char)*p; }
        else if (*p < 32 || *p > 126) { char b[8]; sprintf(b, "\\x%02x", *p); r += b; }
        else r += (char)*p;
    }
    return r + "\"";
}

// ------------------------------------------------------------------ configured results
struct Value { bool isStr = false; double d = 0; std::string s; };
struct Seq { std::vector<Value> v; size_t pos = 0; const Value& next() { const Value& x = v[pos < v.size() ? pos : v.size() - 1]; if (pos < v.size()) ++pos; return x; } };
static std::map<std::string, Seq> g_ret;
static std::map<std::pair<std::string, int>, Seq> g_outs;
static std::vector<std::string> g_strpool;   // keeps returned strings alive

bool configured_out(const std::string& api, int idx, double& d, std::string& s, bool& isStr)
{
    auto it = g_outs.find({api, idx});
    if (it == g_outs.end() || it->second.v.empty()) return false;
    const Value& v = it->second.next();
    d = v.d; s = v.s; isStr = v.isStr;
    return true;
}

static const Value* configured_ret(const std::string& api)
{
    auto it = g_ret.find(api);
    if (it == g_ret.end() || it->second.v.empty()) return nullptr;
    return &it->second.next();
}

// ------------------------------------------------------------------ Call
Call::Call(const char* name, bool isGet) : name_(name), get_(isGet), idx_(0) { line_ = std::string(name) + "("; }
void Call::arg_i(long long v) { line_ += (idx_++ ? ", " : "") + std::to_string(v); }
void Call::arg_f(double v) { line_ += (idx_++ ? ", " : "") + fmt_f(v); }
void Call::arg_s(const char* s) { line_ += (idx_++ ? ", " : "") + quote(s); }
void Call::arg_p(const void* p) { line_ += (idx_++ ? ", " : "") + std::string(p ? "ptr" : "NULL"); }
void Call::arg_list(const char** l)
{
    std::string r = "[";
    for (int i = 0; l && l[i] && i < 256; ++i) r += (i ? ", " : "") + quote(l[i]);
    line_ += (idx_++ ? ", " : "") + r + "]";
}
void Call::arg_param(unsigned long v)
{
    line_ += (idx_++ ? ", " : "") + (v >= 0x10000 ? std::string("ptr") : std::to_string(v));
}
void Call::arg_typed(int t, const void* d)
{
    std::string v;
    if (!d) v = "NULL";
    else switch (t) {
    case 1: v = "(float)" + fmt_f(*(const float*)d); break;                  // EV_FLOAT
    case 2: case 5: v = "(int)" + std::to_string(*(const int*)d); break;      // EV_INT, EV_RADIO
    case 3: v = "(bool)" + std::to_string(*(const unsigned char*)d); break;   // EV_BOOL
    case 4: v = "(color)" + std::to_string(*(const unsigned long*)d); break;  // EV_COLOR
    case 7: case 8: case 11: case 13: case 14: case 16: case 17:              // string-like
        v = "(str)" + quote(*(const char* const*)d); break;   // data = &PLUGIN_PARAMETER::data (char*)
    default: v = "ptr";
    }
    line_ += (idx_++ ? ", " : "") + v;
}
void Call::out_s(const char** p)
{
    double d; std::string s; bool isStr;
    bool have = configured_out(name_, idx_, d, s, isStr);
    if (!p) { line_ += (idx_++ ? ", " : "") + std::string("NULL"); return; }
    if (get_ || have) {
        g_strpool.push_back(have ? s : std::string());
        *p = g_strpool.back().c_str();
        line_ += (idx_++ ? ", " : "") + std::string("&") + (have ? "=" + quote(s.c_str()) : "");
    } else {
        line_ += (idx_++ ? ", " : "") + std::string("*") + quote(*p);
    }
}
void Call::emit(const std::string& ret) { trace("  %s)%s", line_.c_str(), ret.c_str()); }
void Call::done() { emit(""); }
long long Call::ret_i()
{
    const Value* v = configured_ret(name_);
    long long r = v ? (long long)v->d : 0;
    emit(" -> " + std::to_string(r));
    return r;
}
double Call::ret_f()
{
    const Value* v = configured_ret(name_);
    double r = v ? v->d : 0.0;
    emit(" -> " + fmt_f(r));
    return r;
}
const char* Call::ret_s()
{
    const Value* v = configured_ret(name_);
    g_strpool.push_back(v ? v->s : std::string());
    emit(" -> " + quote(g_strpool.back().c_str()));
    return g_strpool.back().c_str();
}
void* Call::ret_p()
{
    emit(" -> NULL");
    return nullptr;
}

// ------------------------------------------------------------------ parameter layout
enum PType { P_INT, P_FLOAT, P_BOOL, P_STR, P_COLOR };
struct Param { std::string name; PType type; int offset; double d; std::string s; };
static std::vector<Param> g_params;     // registration order = changed-callback index
static int g_cursor = 0;                // next free byte in the instance block
static int g_totalSize = 0, g_userData = 0;

static void add(const char* name, PType t, double d, const char* s = "")
{
    int size = (t == P_BOOL) ? 1 : 4;
    g_cursor = (g_cursor + size - 1) / size * size;
    g_params.push_back({name ? name : "", t, g_cursor, d, s ? s : ""});
    g_cursor += size;
}
void hook_evRegisterParameterFloat(const char* n, const char*, float d, float, float) { add(n, P_FLOAT, d); }
void hook_evRegisterParameterInt(const char* n, const char*, int d, int, int) { add(n, P_INT, d); }
void hook_evRegisterParameterBool(const char* n, const char*, bool d) { add(n, P_BOOL, d); }
void hook_evRegisterParameterColor(const char* n, const char*, unsigned long d) { add(n, P_COLOR, (double)d); }
void hook_evRegisterParameterRadio(const char* n, const char*, int d, void*) { add(n, P_INT, d); }
void hook_evRegisterParameterString(const char* n, const char*, const char* d, int, int, const char*) { add(n, P_STR, 0, d); }
void hook_evRegisterParameterFileSelector(const char* n, const char*, const char* p, const char* f, const char*) { add(n, P_STR, 0, (std::string(p ? p : "") + (f ? f : "")).c_str()); }
void hook_evRegisterParameterDirSelector(const char* n, const char*, const char* p) { add(n, P_STR, 0, p); }
void hook_evRegisterParameterText(const char* n, const char* d, int, int) { add(n, P_STR, 0, d); }
void hook_evRegisterParameterList(const char* n, const char*, int d, void*, int, int) { add(n, P_INT, d); }
void hook_evRegisterParameterImage(const char* n, const char*, const char* d) { add(n, P_STR, 0, d); }
void hook_evRegisterParameterFont(const char* n, const char*, const char* d) { add(n, P_STR, 0, d); }
void hook_evRegisterParameterHList(const char* n, const char*, int d, void*, char, int, int) { add(n, P_INT, d); }
void hook_evRegisterParameterContainer(const char* n, const char*, const char* d) { add(n, P_STR, 0, d); }
void hook_evRegisterParameterData(const char* n) { add(n, P_STR, 0, ""); }
void hook_evRegisterParameterResourcesList(const char* n) { add(n, P_STR, 0, ""); }
void hook_evRegisterTotalSize(int s) { g_totalSize = s; }
void hook_evRegisterUserData(int s) { g_userData = s; }

}  // namespace vh

using namespace vh;

// ------------------------------------------------------------------ scenario interpreter
static HMODULE g_plugin;
static unsigned char* g_data;
static int g_dataSize;

static Value parse_value(const std::string& tok)
{
    Value v;
    if (tok.size() >= 2 && tok.front() == '"' && tok.back() == '"') {
        v.isStr = true;
        std::string s = tok.substr(1, tok.size() - 2);
        std::string r;
        for (size_t i = 0; i < s.size(); ++i) {
            if (s[i] == '\\' && i + 1 < s.size()) {
                char c = s[++i];
                r += c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c;
            } else r += s[i];
        }
        v.s = r;
    } else {
        v.s = tok;   // an unquoted token is also usable as a string value
        v.d = strtod(tok.c_str(), nullptr);
        if (tok.size() > 2 && tok[0] == '0' && (tok[1] == 'x' || tok[1] == 'X')) v.d = (double)strtoul(tok.c_str(), nullptr, 16);
    }
    return v;
}

static std::vector<std::string> tokenize(const std::string& line)
{
    std::vector<std::string> t;
    size_t i = 0;
    while (i < line.size()) {
        while (i < line.size() && isspace((unsigned char)line[i])) ++i;
        if (i >= line.size() || line[i] == '#') break;
        size_t j = i;
        if (line[i] == '"') {
            ++j;
            while (j < line.size() && line[j] != '"') j += (line[j] == '\\') ? 2 : 1;
            ++j;
        } else
            while (j < line.size() && !isspace((unsigned char)line[j])) ++j;
        t.push_back(line.substr(i, j - i));
        i = j;
    }
    return t;
}

static Param* find_param(const std::string& n, int* index)
{
    for (size_t i = 0; i < g_params.size(); ++i)
        if (g_params[i].name == n) { if (index) *index = (int)i; return &g_params[i]; }
    return nullptr;
}

static void store(const Param& p, const Value& v)
{
    if (!g_data) return;
    unsigned char* at = g_data + p.offset;
    switch (p.type) {
    case P_INT: *(int*)at = (int)v.d; break;
    case P_COLOR: *(unsigned long*)at = (unsigned long)v.d; break;
    case P_FLOAT: *(float*)at = (float)v.d; break;
    case P_BOOL: *(bool*)at = v.d != 0; break;
    case P_STR: *(char**)at = _strdup(v.s.c_str()); break;
    }
}

typedef void(__cdecl* F0)();
typedef void(__cdecl* F1)(void*);
typedef void(__cdecl* F3)(void*, int, int);
typedef void(__cdecl* FDisp)(void*, unsigned long, unsigned long, unsigned long&);

static int run(const char* pluginPath, const char* scenarioPath)
{
    std::ifstream in(scenarioPath);
    if (!in) { fprintf(stderr, "cannot open %s\n", scenarioPath); return 2; }
    std::string line;
    int lineno = 0;
    while (std::getline(in, line)) {
        ++lineno;
        std::vector<std::string> t = tokenize(line);
        if (t.empty()) continue;
        const std::string& cmd = t[0];
        if (cmd == "load") {
            g_plugin = LoadLibraryA(pluginPath);
            if (!g_plugin) { trace("! LoadLibrary failed, error %lu", GetLastError()); return 3; }
            F0 init = (F0)GetProcAddress(g_plugin, "PLUGIN_INIT");
            trace("> PLUGIN_INIT");
            if (init) init();
        } else if (cmd == "new") {
            int size = g_totalSize ? g_totalSize : g_cursor + g_userData;
            if (size < g_cursor) size = g_cursor;
            g_dataSize = size + 64;   // slack: a reconstruction that is larger than the original shows in `dump`
            g_data = (unsigned char*)calloc(1, g_dataSize);
            for (auto& p : g_params) { Value v; v.d = p.d; v.s = p.s; v.isStr = p.type == P_STR; store(p, v); }
            trace("> new: %d params, block %d bytes", (int)g_params.size(), size);
            F1 f = (F1)GetProcAddress(g_plugin, "PLUGIN_INIT_FUNCTION");
            trace("> PLUGIN_INIT_FUNCTION");
            if (f) f(g_data);
        } else if (cmd == "set" && t.size() >= 3) {
            Param* p = find_param(t[1], nullptr);
            if (!p) { trace("! unknown parameter %s (line %d)", t[1].c_str(), lineno); continue; }
            store(*p, parse_value(t[2]));
            trace("> set %s %s", t[1].c_str(), t[2].c_str());
        } else if (cmd == "changed" && t.size() >= 2) {
            int idx = -1;
            if (!find_param(t[1], &idx)) idx = atoi(t[1].c_str());
            F3 f = (F3)GetProcAddress(g_plugin, "PLUGIN_CHANGED_CALLBACK");
            trace("> PLUGIN_CHANGED_CALLBACK %d (%s)", idx, t[1].c_str());
            if (f) f(g_data, idx, 0);
        } else if (cmd == "call" && t.size() >= 2) {
            int a = t.size() > 2 ? atoi(t[2].c_str()) : 0, b = t.size() > 3 ? atoi(t[3].c_str()) : 0;
            FARPROC fp = GetProcAddress(g_plugin, t[1].c_str());
            trace("> %s %d %d", t[1].c_str(), a, b);
            if (!fp) { trace("! no export %s", t[1].c_str()); continue; }
            if (t[1] == "PLUGIN_INIT") ((F0)fp)();
            else if (t[1] == "PLUGIN_DISPATCHER_CALLBACK") {
                unsigned long ret = 0;
                ((FDisp)fp)(g_data, (unsigned long)a, (unsigned long)b, ret);
                trace("< ret %lu", ret);
            } else ((F3)fp)(g_data, a, b);
        } else if (cmd == "ret" && t.size() >= 3) {
            Seq s;
            for (size_t i = 2; i < t.size(); ++i) s.v.push_back(parse_value(t[i]));
            g_ret[t[1]] = s;
        } else if (cmd == "out" && t.size() >= 4) {
            Seq s;
            for (size_t i = 3; i < t.size(); ++i) s.v.push_back(parse_value(t[i]));
            g_outs[{t[1], atoi(t[2].c_str())}] = s;
        } else if (cmd == "dump") {
            // String slots hold host heap pointers: shown as "pppppppp" so traces stay comparable.
            std::vector<bool> isPtr(g_dataSize, false);
            for (auto& p : g_params) if (p.type == P_STR) for (int k = 0; k < 4; ++k) isPtr[p.offset + k] = true;
            std::string hex;
            int blockSize = g_dataSize - 64;
            bool slackDirty = false;
            for (int i = blockSize; i < g_dataSize; ++i) slackDirty |= g_data && g_data[i] != 0;
            for (int i = 0; i < blockSize; ++i) {
                char b[4];
                if (isPtr[i]) strcpy(b, "pp"); else sprintf(b, "%02x", g_data ? g_data[i] : 0);
                hex += b;
            }
            trace("> dump %s%s", hex.c_str(), slackDirty ? " (wrote past the registered size!)" : "");
        } else if (cmd == "print") {
            trace("# %s", line.c_str() + line.find("print") + 6);
        } else {
            trace("! unknown command '%s' (line %d)", cmd.c_str(), lineno);
        }
    }
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 3) { fprintf(stderr, "usage: viz.exe <plugin.evp> <scenario.scn> [trace.txt]\n"); return 1; }
    if (argc > 3) g_out = fopen(argv[3], "w");
    // A plugin that faults is a result, not a harness failure: report it in the trace.
    __try {
        return run(argv[1], argv[2]);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        trace("! exception 0x%08lx", GetExceptionCode());
        return 4;
    }
}
