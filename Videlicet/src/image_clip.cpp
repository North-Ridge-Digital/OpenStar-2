#include "videlicet/image_clip.hpp"
#include "videlicet/runtime.hpp"
#include "crt_calendar.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <limits>
#include <stdexcept>

namespace videlicet::runtime::image_clip {
namespace {
constexpr std::size_t max_entries=1000000;
std::int32_t subtract(std::int32_t a,std::int32_t b) {
    return std::bit_cast<std::int32_t>(std::uint32_t(a)-std::uint32_t(b));
}
int integer(std::string_view s) {
    // Bounded atoi, preserving prefix/sign/zero-on-no-digits behavior.
    std::string copy(s);char* end=nullptr;
    const auto value=std::strtoll(copy.c_str(),&end,10);
    if(value<std::numeric_limits<int>::min() || value>std::numeric_limits<int>::max())
        throw std::invalid_argument("imageClip integer exceeds native range");
    return int(value);
}
bool space(char c) {return c==' ' || c=='\t' || c=='\r' || c=='\n' || c=='\v' || c=='\f';}
std::pair<std::string,std::optional<std::string>> tokens(std::string_view line) {
    std::string first;std::optional<std::string> second;
    for(unsigned i=0;i<2;++i) {
        while(!line.empty() && space(line.front())) line.remove_prefix(1);
        if(line.empty()) break;
        std::size_t n=0;while(n<line.size() && !space(line[n])) ++n;
        if(n>511) throw std::invalid_argument("imageClip token exceeds native buffer");
        if(i==0) first=line.substr(0,n);else second=std::string(line.substr(0,n));
        line.remove_prefix(n);
    }
    return {first,second};
}
std::string quoted(std::string_view line) {
    // 100051F0 accepts either quote as the terminator, not only a matching one.
    const auto begin=line.find_first_of("'\"\r\n");
    if(begin==line.npos || begin>=512 || (line[begin]!='\'' && line[begin]!='"'))
        throw std::invalid_argument("imageClip missing quoted string (unsafe native input)");
    line.remove_prefix(begin+1);
    const auto end=line.find_first_of("'\"\r\n");
    const auto count=end==line.npos?line.size():end;
    if(count>511) throw std::invalid_argument("imageClip quoted string exceeds native buffer");
    return std::string(line.substr(0,count));
}
std::string converted(std::string_view path,const PathConverter& convert) {
    auto result=convert?convert(path):std::string(path);
    if(result.size()>511 || result.find('\0')!=result.npos)
        throw std::invalid_argument("imageClip converted path exceeds native buffer");
    return result;
}
}
std::int32_t parse_time(std::string_view text) {
    if(text.size()<16 || text.find('\0')!=text.npos) return -1;
    std::tm time{}; // tm_isdst=0, NOT -1. Native offsets ignore separators.
    time.tm_year=integer(text.substr(0,4))-1900;time.tm_mon=integer(text.substr(5,2))-1;
    time.tm_mday=integer(text.substr(8,2));time.tm_hour=integer(text.substr(11,2));
    time.tm_min=integer(text.substr(14,2));
    std::lock_guard lock(detail::crt_calendar_mutex());
    const auto seconds=_mktime64(&time);
    if(seconds<=0) return -1;
    return std::bit_cast<std::int32_t>(std::uint32_t((seconds-1000000000LL)/60));
}
FileOptions file_options(const Instance& instance,std::size_t plugin) {
    if(instance.source().function_plugins.at(plugin).name!="imageClip")
        throw std::invalid_argument("imageClip options require an imageClip plugin");
    FileOptions result;
    result.time_mode=instance.function_bool(plugin,"bTimeMode").value_or(false);
    result.start_time=instance.function_string(plugin,"sStartTime").value_or("");
    result.end_time=instance.function_string(plugin,"sEndTime").value_or("");
    result.base_path=instance.function_string(plugin,"m_chBaseClipPath").value_or("");
    result.first_image=instance.function_integer(plugin,"m_iFirstImage").value_or(0);
    result.number_to_load=instance.function_integer(plugin,"m_iNofImagesToLoad").value_or(0);
    result.internal_format=instance.function_integer(plugin,"m_iInternalFormat").value_or(0);
    return result;
}
void FileList::allocate(std::size_t requested) {
    if(requested>max_entries) throw std::length_error("imageClip frame allocation exceeds safety bound");
    if(requested>=slots_.size()) {
        std::size_t capacity=256;
        while(capacity<requested && capacity<4096) capacity*=2;
        if(capacity<requested) capacity=2*requested;
        slots_.resize(capacity);
    }
    std::fill(slots_.begin(),slots_.end(),Entry{});
}
void FileList::read(std::string_view text,FileOptions options,TimeParser parse,PathConverter convert) {
    if(!parse) throw std::invalid_argument("imageClip requires a time parser");
    if(text.size()>64*1024*1024 || text.find('\0')!=text.npos || text.find('\x1a')!=text.npos)
        throw std::invalid_argument("unsupported imageClip text size/control byte");
    // Keep unsafe-input failures transactional; the native parser can overrun.
    FileList next=*this;next.options_=std::move(options);next.count_=0;next.georeference_file_.clear();
    next.start_=parse(next.options_.start_time);next.end_=parse(next.options_.end_time);
    const bool invalid=next.options_.invalid_time_range.value_or(next.start_<0 || next.end_<0);
    std::vector<std::string_view> lines;
    while(!text.empty()) {
        const auto eol=text.find('\n');auto line=text.substr(0,eol);
        if(!line.empty() && line.back()=='\r') line.remove_suffix(1); // Windows text mode.
        if(line.size()>1022) throw std::invalid_argument("imageClip line exceeds native fgets record");
        lines.push_back(line);
        if(eol==text.npos) break;
        text.remove_prefix(eol+1);
    }
    std::size_t declared=0,body_count=0,source_index=0;
    std::optional<Entry> before;
    bool have_after=false,first_loaded=true;
    std::string second;
    const auto append=[&](Entry value) {
        if(value.name.size()>259) throw std::invalid_argument("imageClip filename exceeds native entry buffer");
        if(next.count_>=next.slots_.size()) throw std::length_error("imageClip entry exceeds native allocation");
        next.slots_[next.count_++]=std::move(value);
    };
    for(unsigned pass=0;pass<2;++pass) {
        bool header=true;
        for(auto line:lines) {
            if(!line.empty() && line.front()=='#') continue; // Before whitespace removal.
            while(!line.empty() && (line.front()==' ' || line.front()=='\t')) line.remove_prefix(1);
            if(line.empty()) continue;
            const auto [first,token2]=tokens(line);if(token2) second=*token2;
            if(header) {
                if(!token2) {if(first=="{") header=false;continue;}
                if(first=="NOF_FRAMES") {
                    const auto count=integer(second);
                    if(count<=0) throw std::invalid_argument("nonpositive imageClip NOF_FRAMES is unsafe native input");
                    declared=std::size_t(count);next.allocate(declared);
                } else if(first=="BASE_PATH") next.options_.base_path=converted(quoted(line.substr(10)),convert);
                else if(first=="START_TIME") {next.options_.start_time=second;next.start_=parse(second);}
                else if(first=="END_TIME") {next.options_.end_time=second;next.end_=parse(second);}
                else if(first=="VGR_FILE") next.georeference_file_=converted(quoted(line.substr(9)),convert);
                else if(first=="FORMAT") {
                    const std::pair<std::string_view,int> formats[]{{"GL_ALPHA",1},{"GL_LUMINANCE",2},
                        {"GL_LUMINANCE_ALPHA",3},{"GL_RGB",4},{"GL_RGBA",5}};
                    for(const auto& [name,value]:formats) if(second==name) next.options_.internal_format=value;
                }
                // TIME_DATA is intentionally NOT a file-parser directive.
                continue;
            }
            if(first=="}") break;
            if(!declared) {if(++body_count>max_entries) throw std::length_error("imageClip frame count exceeds safety bound");continue;}
            if(next.count_>=declared) break;
            const auto time=next.options_.time_mode?parse(second):std::int32_t(next.count_);
            const auto entry=[&]{return Entry{"/"+quoted(line),time};};
            if(!next.options_.time_mode || invalid) {
                if(std::int64_t(source_index)>=next.options_.first_image &&
                   (next.options_.number_to_load==0 || std::int64_t(next.count_)<next.options_.number_to_load)) {
                    append(entry());next.end_=time;
                    if(first_loaded) {next.start_=time;first_loaded=false;}
                }
                ++source_index;
            } else {
                const bool inside=time>=next.start_ && time<=next.end_,earlier=time<next.start_;
                if(!have_after && time>next.end_) {append(entry());have_after=true;}
                if(inside) {
                    if(before) {append(*before);before.reset();}
                    append(entry());
                }
                if(earlier) before=entry();
            }
        }
        if(declared || !body_count) break;
        declared=body_count;next.allocate(declared);
    }
    *this=std::move(next);
}
std::int32_t FileList::earliest_key() const {
    if(slots_.empty()) return 0;
    std::size_t best=0;
    for(std::size_t i=1;i<slots_.size();++i)
        if(slots_[i].time!=-1 && slots_[i].time<slots_[best].time) best=i;
    return slots_[best].time;
}
std::int32_t FileList::valid_keys() const {
    std::int32_t count=0;
    for(const auto& slot:slots_) if(slot.time!=-1) ++count;
    return count;
}
void FileList::set_start(std::string text,TimeParser parse) {
    if(!parse) throw std::invalid_argument("imageClip requires a time parser");
    start_=parse(text);options_.start_time=std::move(text);
}
void FileList::set_end(std::string text,TimeParser parse) {
    if(!parse) throw std::invalid_argument("imageClip requires a time parser");
    end_=parse(text);options_.end_time=std::move(text);
}
void FileList::assign_compact(FileOptions options,std::vector<std::string> names) {
    if(names.size()>max_entries) throw std::length_error("imageClip frame count exceeds safety bound");
    FileList next=*this;next.options_=std::move(options);next.count_=0;
    next.start_=parse_time(next.options_.start_time);next.end_=parse_time(next.options_.end_time); // 10008850 caches +3596/+3600
    next.allocate(names.size());
    for(auto& name:names) {
        if(name.size()>259) throw std::invalid_argument("imageClip filename exceeds native entry buffer");
        next.slots_[next.count_]=Entry{std::move(name),std::int32_t(next.count_)};
        ++next.count_;
    }
    *this=std::move(next);
}
std::size_t FileList::read_inline(std::string_view text,FileOptions options,bool& time_data,
        const std::function<bool(const std::string&)>& importable,TimeParser parse,PathConverter convert) {
    if(!parse) throw std::invalid_argument("imageClip requires a time parser");
    if(!importable) throw std::invalid_argument("imageClip inline parser requires a path probe");
    if(text.size()>64*1024*1024 || text.find('\0')!=text.npos) throw std::invalid_argument("unsupported imageClip inline text");
    FileList next=*this;next.options_=std::move(options);next.count_=0;
    next.start_=parse(next.options_.start_time);next.end_=parse(next.options_.end_time);
    // 10006090(this, newline count, 1): the allocation counts '\n' characters, not lines.
    next.allocate(std::size_t(std::count(text.begin(),text.end(),'\n')));
    bool flag=time_data;
    std::string stale; // `String` is a stack buffer that keeps the previous line's second token.
    std::int32_t counter=0;
    while(true) {
        const auto eol=text.find('\n');
        auto line=text.substr(0,eol);
        if(line.size()>1023) throw std::invalid_argument("imageClip inline line exceeds native buffer");
        if(!line.empty() && line.front()!='#') {
            std::size_t first_char=0;
            while(first_char<line.size() && (line[first_char]==' ' || line[first_char]=='\t' || line[first_char]=='\r')) ++first_char;
            const auto body=line.substr(first_char);
            if(!body.empty()) {
                const auto [first,second]=tokens(body);
                if(second) stale=*second;
                const bool two=second.has_value();
                if(first=="TIME_DATA") {
                    flag=integer(stale)!=0;time_data=flag;
                } else if(first=="START_TIME" && two) {
                    next.options_.start_time=stale;next.start_=parse(stale);
                } else if(first=="END_TIME" && two) {
                    next.options_.end_time=stale;next.end_=parse(stale);
                } else {
                    if(first=="VGR_FILE") {
                        try {next.georeference_file_=converted(quoted(body.substr(std::min<std::size_t>(9,body.size()))),convert);}
                        catch(const std::invalid_argument&) {}
                    }
                    if(first!="}" && first!="{") {
                        try {
                            const auto source="/"+quoted(body);
                            auto path=converted(next.options_.base_path+source,convert);
                            if(importable(path)) {
                                const auto open=body.find('\'');
                                const auto close=open==body.npos?body.npos:body.find('\'',open+1);
                                if(close!=body.npos) {
                                    auto rest=body.substr(close+1);
                                    while(!rest.empty() && space(rest.front())) rest.remove_prefix(1);
                                    if(!rest.empty()) {
                                        std::size_t n=0;while(n<rest.size() && !space(rest[n])) ++n;
                                        stale=std::string(rest.substr(0,n)); // sscanf(v34, "' %s", String)
                                    }
                                }
                                if(next.count_>=next.slots_.size()) throw std::length_error("imageClip entry exceeds native allocation");
                                const auto key=flag||two?parse(stale):counter;
                                next.slots_[next.count_++]=Entry{source,key};
                                ++counter;
                            }
                        } catch(const std::invalid_argument&) {} // 100051F0 on a quote-less line yields junk that fails stat()
                    }
                }
            }
        }
        if(eol==text.npos) break;
        text.remove_prefix(eol+1);
    }
    const auto added=next.count_;
    *this=std::move(next);
    return added;
}
std::optional<std::size_t> FileList::find(std::int32_t time,bool closest,bool on_time) const {
    if(slots_.empty()) return std::nullopt;
    std::size_t best=0;std::int32_t distance=INT32_MAX;
    for(std::size_t i=0;i<slots_.size();++i) {
        const auto value=slots_[i].time;
        if(value==time) return i;
        if(value<0 || !closest) continue;
        auto delta=subtract(on_time?time:value,on_time?value:time);
        if(on_time) {if(delta<0 || delta>=subtract(distance,1)) continue;}
        else {
            if(delta<0) delta=subtract(0,delta);
            if(delta>=distance) continue;
        }
        distance=delta;best=i;
    }
    return closest?std::optional(best):std::nullopt;
}
std::optional<std::pair<std::int32_t,std::int32_t>> FileList::bracket(std::int32_t time) const {
    if(slots_.empty()) return std::nullopt;
    std::optional<std::pair<std::int32_t,std::int32_t>> result;
    for(std::size_t i=0;i+1<slots_.size();++i)
        if(slots_[i].time<=time && time<=slots_[i+1].time) result={{slots_[i].time,slots_[i+1].time}};
    if(result) return result; // Last inclusive matching pair, not the first.
    const auto endpoint=time>slots_[0].time?slots_.back().time:slots_[0].time;
    return std::pair{endpoint,endpoint};
}
std::int32_t FileList::time_at(float percentage) const {
    const float part=static_cast<float>(double(subtract(end_,start_))*percentage/100.0);
    const float rounded=static_cast<float>(std::ceil(double(part)));
    const double value=double(start_)+rounded;
    if(!std::isfinite(value) || value<INT32_MIN || value>INT32_MAX)
        throw std::invalid_argument("imageClip time position exceeds native integer range");
    return static_cast<std::int32_t>(value);
}
std::optional<std::string> FileList::path(std::int32_t time,PathConverter convert) const {
    const auto index=find(time,false);
    if(!index) return std::nullopt;
    return converted(options_.base_path+slots_[*index].name,convert);
}
}
