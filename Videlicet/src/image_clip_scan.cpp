#include "videlicet/image_clip_scan.hpp"
#include <cctype>
#include <climits>
#include <cstdio>
#include <filesystem>
#include <system_error>
namespace videlicet::runtime::image_clip {
namespace {
// 100057D0: float power by squaring (every product stored back to a float).
float power_of_ten(int exponent) {
    unsigned bits=unsigned(exponent<0?-exponent:exponent);
    float base=10.0f,accumulated=1.0f;
    while(true) {
        if(bits&1u) accumulated=float(double(accumulated)*double(base));
        bits>>=1;
        if(bits==0) break;
        base=float(double(base)*double(base));
    }
    return exponent<0?float(1.0/double(accumulated)):accumulated;
}
bool digit(char c) {return std::isdigit(static_cast<unsigned char>(c))!=0;}
bool same_name(const std::string& a,const std::string& b) {
    if(a.size()!=b.size()) return false;
    for(std::size_t i=0;i<a.size();++i)
        if(std::tolower(static_cast<unsigned char>(a[i]))!=std::tolower(static_cast<unsigned char>(b[i]))) return false;
    return true;
}
}
std::optional<std::string> format_padded(std::int32_t value,int width) {
    if(width>10) return std::nullopt;
    std::string text;
    double remaining=double(value);
    for(int position=width-1;position>=0;--position) {
        const double power=double(power_of_ten(position));
        const int digit_value=int(remaining/power);
        text.push_back(char(digit_value+48));
        remaining=double(int(remaining-power*double(digit_value)));
    }
    return text;
}
std::vector<std::string> list_directory(const std::string& directory) {
    std::vector<std::string> names;
    if(directory.empty()) return names;
    std::error_code error;
    for(std::filesystem::directory_iterator it(std::filesystem::path(directory),std::filesystem::directory_options::skip_permission_denied,error),end;
        !error && it!=end;it.increment(error))
        names.push_back(it->path().filename().string());
    return names;
}
std::optional<NumberedScan> scan_numbered(std::string_view path,const DirectoryLister& lister) {
    NumberedScan scan;
    const auto slash=path.find_last_of("\\/");
    if(slash==path.npos || slash==0) return std::nullopt; // native: no directory part keeps scanning "/*"; slash at 0 returns 0
    const std::string directory(path.substr(0,slash));
    const std::string name(path.substr(slash+1));
    if(name.empty()) return std::nullopt;
    long end=long(name.size())-1;
    while(end>=0 && !digit(name[std::size_t(end)])) --end;
    if(end<0) return std::nullopt;                            // no trailing number
    const long run_end=end+1;
    long cursor=end;
    while(cursor>=0 && digit(name[std::size_t(cursor)])) --cursor;
    if(cursor<0) return std::nullopt;                          // number at the very start: native reads name[-1]
    const long run_start=cursor+1;
    const int run_length=int(run_end-run_start);
    scan.suffix=name.substr(std::size_t(run_end));
    int padding=0;
    if(name[std::size_t(run_start)]=='0') padding=run_length!=1?run_length:0;
    std::uint32_t value=0,weight=1;
    for(long i=run_start+run_length-1;i>=run_start;--i) {
        value+=weight*std::uint32_t(name[std::size_t(i)]-48);
        weight*=10u;
    }
    scan.prefix=name.substr(0,std::size_t(run_start));
    scan.directory=directory;
    scan.padding=padding;
    scan.start=std::int32_t(value);
    const auto listing=lister?lister(directory):std::vector<std::string>{};
    if(listing.empty()) return std::nullopt;
    std::int32_t limit=0;
    if(padding!=0) {
        const double largest=double(power_of_ten(padding))-1.0;
        limit=largest>double(INT_MAX)||largest<double(INT_MIN)?INT_MIN:int(largest); // x87 cvttss2si indefinite value
    }
    std::int32_t number=scan.start;
    int state=1;
    while(true) {
        std::string candidate;
        if(padding!=0) {
            if(number>=limit) break;
            const auto digits=format_padded(number,padding);
            if(!digits) return std::nullopt;
            candidate=scan.prefix+*digits+scan.suffix;
        } else candidate=scan.prefix+std::to_string(number)+scan.suffix;
        bool found=false;
        for(const auto& entry:listing) if(same_name(entry,candidate)) {found=true;break;}
        if(found) {
            ++scan.count;scan.highest=number;
            if(state==1) {scan.start=number;state=2;}
        } else if(state==2) state=0;
        if(++number>=std::int32_t(std::uint32_t(scan.start)+10000u)) break; // the window follows the first match
    }
    return scan;
}
NumberedRange numbered_range(const NumberedScan& scan,std::int32_t first_image,std::int32_t images_to_load) {
    NumberedRange range;
    range.first=first_image+scan.start;
    range.last=images_to_load!=0?images_to_load+range.first-1:scan.count+range.first;
    if(range.last>scan.highest) range.last=scan.highest;
    return range;
}
std::string numbered_name(const NumberedScan& scan,std::int32_t number) {
    if(scan.padding!=0) {
        const auto digits=format_padded(number,scan.padding);
        return "/"+scan.prefix+digits.value_or(std::string{})+scan.suffix;
    }
    return "/"+scan.prefix+std::to_string(number)+scan.suffix;
}
}
