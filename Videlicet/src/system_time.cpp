#include "videlicet/system_time.hpp"
#include "crt_calendar.hpp"
#include <ctime>
#include <cstdlib>
#include <locale.h>
#include <ctype.h>
#include <mutex>
#include <limits>
#include <stdexcept>
#if !defined(_UCRT)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace videlicet::runtime {
namespace {
// The CRT calls whose behaviour the output depends on (zone, locale names, strftime_l). The x86 (i686) build links msvcrt, whose import library has no
// _strftime_l and whose locales differ; it takes the same functions from the Universal CRT (ucrtbase.dll, present on every supported Windows) so both
// builds format alike. The zone is set in that CRT too, since its strftime reads its own zone state.
#if defined(_UCRT)
struct Crt {
    static int putenv_s(const char* name,const char* value) {return _putenv_s(name,value);}
    static void tzset() {_tzset();}
    static _locale_t create_locale(int category,const char* name) {return _create_locale(category,name);}
    static void free_locale(_locale_t locale) {_free_locale(locale);}
    static std::size_t strftime_l(char* buffer,std::size_t size,const char* format,const std::tm* calendar,_locale_t locale) {return _strftime_l(buffer,size,format,calendar,locale);}
    static int tolower_l(int c,_locale_t locale) {return _tolower_l(c,locale);}
    static errno_t localtime64_s(std::tm* calendar,const __time64_t* stamp) {return _localtime64_s(calendar,stamp);}
};
#else
struct Crt {
    template<class F> static F get(const char* name) {
        static const HMODULE module=LoadLibraryA("ucrtbase.dll");
        const auto function=module?reinterpret_cast<F>(reinterpret_cast<void*>(GetProcAddress(module,name))):nullptr;
        if(!function) throw std::runtime_error(std::string("ucrtbase.dll has no ")+name);
        return function;
    }
    static int putenv_s(const char* name,const char* value) {static const auto f=get<int(__cdecl*)(const char*,const char*)>("_putenv_s");return f(name,value);}
    static void tzset() {static const auto f=get<void(__cdecl*)()>("_tzset");f();}
    static _locale_t create_locale(int category,const char* name) {static const auto f=get<_locale_t(__cdecl*)(int,const char*)>("_create_locale");return f(category,name);}
    static void free_locale(_locale_t locale) {static const auto f=get<void(__cdecl*)(_locale_t)>("_free_locale");f(locale);}
    static std::size_t strftime_l(char* buffer,std::size_t size,const char* format,const std::tm* calendar,_locale_t locale) {
        static const auto f=get<std::size_t(__cdecl*)(char*,std::size_t,const char*,const std::tm*,_locale_t)>("_strftime_l");return f(buffer,size,format,calendar,locale);
    }
    static int tolower_l(int c,_locale_t locale) {static const auto f=get<int(__cdecl*)(int,_locale_t)>("_tolower_l");return f(c,locale);}
    static errno_t localtime64_s(std::tm* calendar,const __time64_t* stamp) {static const auto f=get<errno_t(__cdecl*)(std::tm*,const __time64_t*)>("_localtime64_s");return f(calendar,stamp);}
};
#endif
struct ZoneScope {
    std::string previous;
    bool changed=false;
    explicit ZoneScope(const std::string& zone) {
        if(zone.empty()) return;
        if(auto old=std::getenv("TZ")) previous=old;
        if(Crt::putenv_s("TZ",zone.c_str())) throw std::runtime_error("cannot select System_time zone");
        Crt::tzset();changed=true;
    }
    ~ZoneScope() {if(changed) {Crt::putenv_s("TZ",previous.c_str());Crt::tzset();}}
};
struct Locale {
    _locale_t value;
    explicit Locale(int language) {
        const char* names[]{"","english","deu","nor"};
        if(language<0 || language>3) throw std::invalid_argument("invalid System_time language");
        value=Crt::create_locale(LC_ALL,names[language]);
        if(!value) throw std::runtime_error("System_time locale unavailable");
    }
    ~Locale() {Crt::free_locale(value);}
};
}
std::string format_system_time(const SystemTimeOptions& options,WallTime now) {
    for(const auto* s:{&options.format,&options.zone,&options.system_zone})
        if(s->find('\0')!=s->npos) throw std::invalid_argument("NUL in System_time option");
    if(options.format.size()>4096) throw std::length_error("System_time format too long");
    // The original mutates process TZ/locale. Scope CRT state to this operation
    // so one clock's explicit zone cannot corrupt another clock or the host.
    std::lock_guard lock(detail::crt_calendar_mutex());
    ZoneScope zone(options.zone);
    Locale locale(options.language);
    auto seconds=std::chrono::floor<std::chrono::seconds>(now.time_since_epoch()).count();
    // 100017A0: offsets apply only when Show Time Zone is empty. system_tz
    // alone does nothing; with an explicit zone it is overwritten before localtime.
    const std::int64_t offset=options.zone.empty()?std::int64_t(options.seconds_offset)+3600LL*options.hours_offset:0;
    if((offset>0 && seconds>std::numeric_limits<std::int64_t>::max()-offset) ||
       (offset<0 && seconds<std::numeric_limits<std::int64_t>::min()-offset)) throw std::out_of_range("System_time overflow");
    const __time64_t stamp=seconds+offset;std::tm calendar{};
    if(Crt::localtime64_s(&calendar,&stamp)) throw std::out_of_range("System_time outside CRT calendar range");
    // format_time 10001150: the stored format has no percent prefixes. Three
    // custom tokens provide unpadded day, twelve-hour hour, and month.
    std::string format;
    for(char c:options.format) {
        if(c=='D') format+=std::to_string(calendar.tm_mday);
        else if(c=='i') format+=std::to_string(calendar.tm_hour%12?calendar.tm_hour%12:12);
        else if(c=='l') format+=std::to_string(calendar.tm_mon+1);
        else {
            if(std::string_view("ABHIMSUWXYZabcdjmpwxyz").find(c)!=std::string_view::npos) format+='%';
            format+=c;
        }
    }
    // Avoid invoking the CRT's invalid-parameter handler for malformed formats.
    for(std::size_t i=0;i<format.size();++i) if(format[i]=='%') {
        if(++i==format.size()) throw std::invalid_argument("unfinished System_time percent directive");
        if(format[i]=='#' && ++i==format.size()) throw std::invalid_argument("unfinished System_time directive");
        if(std::string_view("%aAbBcdHIjmMpSUwWxXyYzZ").find(format[i])==std::string_view::npos)
            throw std::invalid_argument("invalid System_time directive");
    }
    char buffer[511]{};
    std::string result=Crt::strftime_l(buffer,sizeof(buffer),format.c_str(),&calendar,locale.value)?buffer:"####";
    if(options.lowercase) for(char& c:result) c=static_cast<char>(Crt::tolower_l(static_cast<unsigned char>(c),locale.value));
    return result;
}
std::size_t update_show_time_code(Instance& instance,const std::string& timecode) {
    const auto& source=instance.source();
    std::size_t written=0;
    for(const auto& plugin:source.function_plugins) {
        if(plugin.name!="ShowTimeCode" || !plugin.stored_flag || !plugin.container) continue;
        const auto c=*plugin.container;
        // sub_10001500: the container's geometry must be valid; GEOMETRY::set of
        // PLUGIN_PARAMETER("Text","text") only lands on a Text geometry.
        if(instance.removed(c) || !source.containers[c].geometry_kind || !source.containers[c].text_state) continue;
        instance.set_text(c,timecode);
        ++written;
    }
    return written;
}
std::vector<std::string> update_system_time(Instance& instance,WallTime now) {
    std::vector<std::string> diagnostics;
    const auto& plugins=instance.source().function_plugins;
    for(std::size_t i=0;i<plugins.size();++i) {
        const auto& p=plugins[i];if(p.name!="System_time" || !p.stored_flag) continue;
        try {
            if(!p.container) throw std::invalid_argument("System_time requires a container");
            const auto text=[&](const char* name,std::string fallback={}) {
                for(const auto& value:p.parameters) if(value.name==name) {
                    if(auto s=instance.function_string(i,name)) return *s;
                    throw std::invalid_argument("invalid System_time string");
                }return fallback;
            };
            SystemTimeOptions options;options.format=text("FORMAT","H:M:S");
            options.zone=text("tz");options.system_zone=text("system_tz");
            options.language=instance.function_integer(i,"LANGUAGE").value_or(0);
            options.seconds_offset=instance.function_integer(i,"OFFSET").value_or(0);
            options.hours_offset=instance.function_integer(i,"HOFFSET").value_or(0);
            for(const auto& value:p.parameters) if(value.name=="lowercase") {
                if(auto b=instance.function_bool(i,"lowercase")) options.lowercase=*b;
                else throw std::invalid_argument("invalid System_time lowercase flag");
            }
            const auto value=format_system_time(options,now);
            for(unsigned char c:value) if(c>=128) throw std::invalid_argument("System_time non-ASCII font transcoding not reconstructed");
            instance.set_text(*p.container,value);
        } catch(const std::exception& e) {diagnostics.push_back("System_time #"+std::to_string(i)+": "+e.what());}
    }
    return diagnostics;
}
}
