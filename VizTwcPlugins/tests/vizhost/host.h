// vizhost: a stand-in for viz.exe that loads one Viz plugin (.evp), drives it from a scenario
// script and traces every call the plugin makes into the host API. See tests/README.md and
// docs/VIZHOST_STUBS.md.
#pragma once
#include <string>

namespace vh {

// One traced host-API call. Arguments are appended in order; the destructor-free protocol is:
// construct, arg_*/out*, then exactly one of done()/ret_*().
class Call
{
public:
    Call(const char* name, bool isGet);
    void arg_i(long long v);
    void arg_f(double v);
    void arg_s(const char* s);
    void arg_p(const void* p);
    void arg_list(const char** list);
    // dispatcher message parameter: small values traced as numbers, pointers as "ptr"
    void arg_param(unsigned long v);
    // data of _api__set_*_params*: decoded by PLUGIN_PARAMETER::type (evPlugin_PLUGIN_PARAMETER.h)
    void arg_typed(int dataType, const void* data);
    // Pointer to a scalar: for getter-like APIs an output (configured value or 0 is written),
    // otherwise an input whose current value is traced (and overwritten only if configured).
    template <class T> void out(T* p);
    void out_s(const char** p);
    void done();
    long long ret_i();
    double ret_f();
    const char* ret_s();
    void* ret_p();

private:
    bool next_out(double& d, std::string& s, bool& isStr);
    void emit(const std::string& ret);
    std::string name_;
    std::string line_;
    bool get_;
    int idx_;
};

void trace(const char* fmt, ...);
bool configured_out(const std::string& api, int idx, double& d, std::string& s, bool& isStr);
std::string fmt_f(double v);

template <class T> void Call::out(T* p)
{
    double d; std::string s; bool isStr;
    bool have = configured_out(name_, idx_, d, s, isStr);
    if (!p) { line_ += (idx_++ ? ", " : "") + std::string("NULL"); return; }
    if (get_) {
        *p = have ? (T)d : (T)0;
        line_ += (idx_++ ? ", " : "") + std::string("&") + (have ? "=" + fmt_f(d) : "");
    } else {
        line_ += (idx_++ ? ", " : "") + std::string("*") + fmt_f((double)*p);
        if (have) *p = (T)d;
    }
}

// Registration hooks (layout of the instance block).
void hook_evRegisterParameterFloat(const char*, const char*, float, float, float);
void hook_evRegisterParameterInt(const char*, const char*, int, int, int);
void hook_evRegisterParameterBool(const char*, const char*, bool);
void hook_evRegisterParameterColor(const char*, const char*, unsigned long);
void hook_evRegisterParameterRadio(const char*, const char*, int, void*);
void hook_evRegisterParameterString(const char*, const char*, const char*, int, int, const char*);
void hook_evRegisterParameterFileSelector(const char*, const char*, const char*, const char*, const char*);
void hook_evRegisterParameterDirSelector(const char*, const char*, const char*);
void hook_evRegisterParameterText(const char*, const char*, int, int);
void hook_evRegisterParameterList(const char*, const char*, int, void*, int, int);
void hook_evRegisterParameterImage(const char*, const char*, const char*);
void hook_evRegisterParameterFont(const char*, const char*, const char*);
void hook_evRegisterParameterHList(const char*, const char*, int, void*, char, int, int);
void hook_evRegisterParameterContainer(const char*, const char*, const char*);
void hook_evRegisterParameterData(const char*);
void hook_evRegisterParameterResourcesList(const char*);
void hook_evRegisterTotalSize(int);
void hook_evRegisterUserData(int);

}  // namespace vh
