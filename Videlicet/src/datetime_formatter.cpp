#include "videlicet/datetime_formatter.hpp"
#include "datapool_integer.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <limits>
#include <stdexcept>
namespace videlicet::runtime {
namespace {
constexpr const char* days[]{"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};
constexpr const char* months[]{"January","February","March","April","May","June","July","August","September","October","November","December"};
constexpr const char* adays[]{"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
constexpr const char* amonths[]{"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
// my_strftime 0x100065C0 on Rebuild's frame (0x10006D30): value[256] with
// the 0x28 bytes below it (result, padding, the dead struct tm) that the
// recursive %c/%x/%X back-steps write into. Positions are relative to
// value[0]; anything outside that span would corrupt the original's frame
// (saved `this`, return address) and is refused here.
class Frame {
public:
    static constexpr std::ptrdiff_t underflow=0x28,size=256;
    void put(std::ptrdiff_t at,char c) {
        if(at< -underflow) throw std::length_error("DateTimeFormatter back-step leaves Rebuild's frame");
        if(at>=size) throw std::length_error("DateTimeFormatter output buffer limit");
        bytes_[std::size_t(at+underflow)]=c;
    }
    std::string text() const {
        const char* value=bytes_.data()+underflow;
        return std::string(value,strnlen(value,std::size_t(size)));
    }
    std::uint32_t format(std::ptrdiff_t buf,std::uint32_t size,std::string_view format,const std::tm& tm) {
        const std::ptrdiff_t begin=buf;
        bool upper=false,informat=false;
        // add 0x10005D30: copies the text and its terminator, buf left on the
        // terminator. The limit compares an unsigned size with begin - buf.
        const auto add=[&](std::string_view text)->bool {
            for(std::size_t i=0;std::uint32_t(begin-buf)!=size;++i) {
                char c=i<text.size()?text[i]:'\0';
                if(upper && c>='a' && c<='z') c=char(c-'a'+'A');
                put(buf,c);
                if(c=='\0') return true;
                ++buf;
            }
            return false;
        };
        const auto number=[&](const char* pattern,int value) {
            char text[32];std::snprintf(text,sizeof text,pattern,value);return add(text);
        };
        const auto recurse=[&](std::string_view expansion)->bool {
            const auto result=this->format(buf,size-std::uint32_t(begin-buf),expansion,tm);
            if(result==0) return false;
            buf+=std::int32_t(result); // 32-bit pointer arithmetic: steps back by the expansion length
            return true;
        };
        constexpr std::uint32_t failed=std::uint32_t(-1);
        for(std::size_t i=0;i<format.size();++i) {
            char c=format[i];
            if(informat || c=='%') {
                if(!informat) {
                    informat=true;upper=false;
                    if(++i==format.size()) {
                        // '%' last: the terminator is copied and the original
                        // reads on past the format string; stop here.
                        if(size==std::uint32_t(begin-buf)) return failed;
                        put(buf++,'\0');
                        break;
                    }
                    c=format[i];
                }
                bool ok=true,literal=false;
                switch(c) {
                case '%':literal=true;break; // token mode stays on
                case 'A':if(unsigned(tm.tm_wday)>6) return 0;ok=add(days[tm.tm_wday]);break;
                case 'a':if(unsigned(tm.tm_wday)>6) return 0;ok=add(adays[tm.tm_wday]);break;
                case 'B':if(unsigned(tm.tm_mon)>11) return 0;ok=add(months[tm.tm_mon]);break;
                case 'b':if(unsigned(tm.tm_mon)>11) return 0;ok=add(amonths[tm.tm_mon]);break;
                case 'H':ok=number("%02d",tm.tm_hour);break;
                case 'I':ok=number("%02d",tm.tm_hour%12?tm.tm_hour%12:12);break;
                case 'i':ok=number("%d",tm.tm_hour%12?tm.tm_hour%12:12);break;
                case 'M':ok=number("%02d",tm.tm_min);break;
                case 'S':ok=number("%02d",tm.tm_sec);break;
                case 'Y':ok=number("%d",tm.tm_year+1900);break;
                case 'y':ok=number("%02d",tm.tm_year%100);break;
                case 'd':ok=number("%02d",tm.tm_mday);break;
                case 'e':ok=number("%d",tm.tm_mday);break;
                case 'm':ok=number("%02d",tm.tm_mon+1);break;
                case 'p':ok=add(tm.tm_hour>=12?"pm":"am");break;
                case 'q':ok=add(tm.tm_hour>=12?"p":"a");break;
                case 'u':upper=true;break;
                case 'X':ok=recurse("%H:%M:%S");break;
                case 'x':ok=recurse("%m/%d/%y");break;
                case 'c':ok=recurse(upper?"%ua %ub %d %H:%M:%S %Y":"%a %b %d %H:%M:%S %Y");break;
                default:informat=false;literal=true;break;
                }
                if(!ok) return failed;
                if(!literal) continue;
            }
            if(size==std::uint32_t(begin-buf)) return failed;
            put(buf++,c);
        }
        return std::uint32_t(begin-buf);
    }
private:
    std::array<char,std::size_t(underflow+size)> bytes_{};
};
}
std::string format_date_time(std::string_view input,const DateTimeFormat& options) {
    for(auto text:{input,std::string_view(options.input_format),std::string_view(options.output_format)})
        if(text.find('\0')!=text.npos) throw std::invalid_argument("NUL in DateTimeFormatter text");
    // Rebuild 0x10006D30: with all three strings empty nothing is parsed.
    if(input.empty() && options.input_format.empty() && options.output_format.empty()) return {};
    std::tm time{};
    if(options.epoch) {
        const auto epoch=datapool::detail::integer_prefix(input);
        if(epoch==std::numeric_limits<std::int32_t>::max()) return {};
        const __time64_t stamp=epoch;
        if(_localtime64_s(&time,&stamp)!=0) return {};
    } else {
        const auto extract=[&](std::string_view part,int fallback) {
            const auto at=options.input_format.find(part);
            if(at==options.input_format.npos) return fallback;
            if(at>=input.size()) return 0; // never read beyond the provided string
            return datapool::detail::integer_prefix(input.substr(at,part.size()));
        };
        time.tm_year=extract("YYYY",1900)-1900;time.tm_mon=extract("MM",1)-1;
        time.tm_mday=extract("DD",1);time.tm_hour=extract("hh",0);
        const auto at=options.input_format.find("tt");
        if(at!=options.input_format.npos && at<input.size() && input.size()-at>=2) {
            const auto a=input[at],m=input[at+1];
            if((m=='m'||m=='M') && (a=='a'||a=='A') && time.tm_hour==12) time.tm_hour=0;
            if((m=='m'||m=='M') && (a=='p'||a=='P') && time.tm_hour<12) time.tm_hour+=12;
        }
        time.tm_min=extract("mm",0);time.tm_sec=extract("ss",0);time.tm_isdst=-1;
    }
    if(unsigned(time.tm_sec)>=60 || unsigned(time.tm_min)>=60 || unsigned(time.tm_hour)>=24 ||
       time.tm_mday<1 || time.tm_mday>31 || unsigned(time.tm_mon)>=12 || time.tm_year<0 || time.tm_year>138) return {}; // 1900..2038 (0x10006589 jl)
    if(!options.epoch) (void)_mktime64(&time); // Original deliberately ignores -1. 64-bit mktime explicitly: the x86 (msvcrt) build's std::mktime stops at 2038-01-19
    // A zero (unsigned) result gives empty text; any other value, also the
    // failure value -1, keeps what the buffer holds.
    Frame frame;
    if(frame.format(0,Frame::size,options.output_format,time)==0) return {};
    return frame.text();
}
DateTimeFormat date_time_options(const Instance& instance,std::size_t plugin) {
    const auto& p=instance.source().function_plugins.at(plugin);
    if(p.name!="DateTimeFormatter" || !p.container || !p.parameter_channels.empty())
        throw std::invalid_argument("unsupported DateTimeFormatter target/configuration");
    (void)instance.text(*p.container);
    DateTimeFormat options;
    for(const auto& param:p.parameters) {
        if(param.name=="InputStringFormat") options.input_format=std::get<std::string>(param.value);
        if(param.name=="OutputFormatStr") options.output_format=std::get<std::string>(param.value);
        if(param.name=="InputStringType") options.epoch=std::get<std::uint32_t>(param.value)!=0;
    }
    return options;
}
void update_date_time_input(Instance& instance,std::size_t plugin,std::string input) {
    auto result=format_date_time(input,date_time_options(instance,plugin));
    instance.set_function_string(plugin,"InputString",std::move(input));
    instance.set_text(*instance.source().function_plugins[plugin].container,std::move(result));
}
}
