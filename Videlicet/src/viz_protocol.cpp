#include "videlicet/viz_protocol.hpp"
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

namespace videlicet::viz {
namespace {
const std::string empty_field;
long atol_prefix(std::string_view text) {
    // CRT atoi: optional leading blanks and sign, then digits; stops at the first non-digit.
    std::size_t i=0;
    while(i<text.size() && (text[i]==' ' || text[i]=='\t')) ++i;
    bool negative=false;
    if(i<text.size() && (text[i]=='+' || text[i]=='-')) negative=text[i++]=='-';
    long value=0;
    for(;i<text.size() && text[i]>='0' && text[i]<='9';++i) value=value*10+(text[i]-'0');
    return negative?-value:value;
}
}

Record Record::split(std::string_view text,char separator) {
    Record record;record.whole_=std::string(text);
    if(text.empty()) return record;
    std::size_t start=0;
    for(;;) {
        const auto end=text.find(separator,start);
        record.fields_.emplace_back(text.substr(start,end==text.npos?text.npos:end-start));
        if(end==text.npos) break;
        start=end+1;
    }
    return record;
}
Record Record::words(std::string_view text) {
    Record record;record.whole_=std::string(text);
    std::size_t i=0;
    while(i<text.size()) {
        while(i<text.size() && text[i]==' ') ++i;
        if(i==text.size()) break;
        const auto start=i;
        while(i<text.size() && text[i]!=' ') ++i;
        record.fields_.emplace_back(text.substr(start,i-start));
    }
    return record;
}
const std::string& Record::operator[](std::size_t index) const {
    if(index==0) return whole_;
    return index<=fields_.size()?fields_[index-1]:empty_field;
}

std::vector<std::string> Framer::feed(std::string_view bytes) {
    std::vector<std::string> commands;
    for(;;) {
        const auto nul=bytes.find('\0');
        if(nul==bytes.npos) {pending_.append(bytes);break;}
        pending_.append(bytes.substr(0,nul));
        commands.push_back(std::move(pending_));
        pending_.clear();
        bytes.remove_prefix(nul+1);
    }
    return commands;
}

std::optional<Command> parse_command(std::string_view raw) {
    const auto space=raw.find(' ');
    if(space==raw.npos) return std::nullopt;
    Command command;
    command.number=std::string(raw.substr(0,space));
    auto rest=raw.substr(space+1);
    while(!rest.empty() && rest.front()==' ') rest.remove_prefix(1);
    command.body=std::string(rest);
    return command;
}
bool split_body(Command& command) {
    std::string_view body=command.body;
    const auto space=body.find(' ');
    if(space==body.npos) return false;
    command.location=std::string(body.substr(0,space));
    const bool gui_text=command.location.find("*GUI_TEXT")!=std::string::npos;
    auto rest=body.substr(space+1);
    while(!rest.empty() && rest.front()==' ') rest.remove_prefix(1);
    const auto verb_end=rest.find(' ');
    if(verb_end==rest.npos) {command.verb=std::string(rest);command.arguments.clear();return true;}
    command.verb=std::string(rest.substr(0,verb_end));
    rest.remove_prefix(verb_end+1);
    if(!gui_text) while(!rest.empty() && rest.front()==' ') rest.remove_prefix(1);
    command.arguments=std::string(rest);
    return true;
}

std::uint32_t timecode_to_frames(std::string_view text) {
    // Copies the string, NUL-terminates offsets 2, 5 and 8, then atoi at 0/3/6/9.
    std::string buffer(text);
    if(buffer.size()<12) buffer.resize(12,'\0');
    buffer[2]=buffer[5]=buffer[8]='\0';
    const auto at=[&](std::size_t offset) {return atol_prefix(std::string_view(buffer.c_str()+offset));};
    return static_cast<std::uint32_t>(((at(0)*60+at(3))*60+at(6))*30+at(9));
}
std::string frames_to_timecode(std::uint32_t frames) {
    const auto within_hour=static_cast<int>(frames%108000u);
    char text[32];
    std::snprintf(text,sizeof text,"%02d:%02d:%02d:%02d",static_cast<int>(frames/108000u),
                  within_hour/1800,(within_hour%1800)/30,(within_hour%1800)%30);
    return text;
}

Vitc vitc_from_time_of_day(int hour,int minute,int second,int millisecond) {
    // VitcFromTod 0x405BE8, integer arithmetic as compiled (signed division)
    const int in_block=30*(millisecond+1000*(second+60*(minute%10)))/1001;  // NTSC frames into the 10-minute block
    const int dropped=in_block+2*((in_block-2)/1798);                        // skip frames 00/01 of minutes 1..9
    Vitc v;
    v.hour=hour;
    v.minute=minute-minute%10+dropped/1800%60;
    v.second=dropped/30%60;
    v.frame=dropped%30;
    return v;
}
std::uint32_t vitc_retrace_counter(const Vitc& v) {
    return static_cast<std::uint32_t>(v.frame+30*(v.second+60*(v.minute+60*v.hour)));
}

std::optional<TimedRequest> parse_timed(std::string_view raw) {
    const auto first=raw.find(' ');
    if(first==raw.npos) return std::nullopt;
    std::size_t cut=first; // v4: index whose "after" becomes the stored command.
    std::string_view schedule;
    const auto parse=raw.substr(first+1);
    const auto second=parse.find(' ');
    if(second==parse.npos) schedule=raw.substr(0,first);
    else {
        const auto token=parse.substr(0,second);
        if(token.size()==12 && token[0]=='T' && token[3]==':' && token[6]==':') {
            schedule=token;
            // 54EAE0 assigns the token-relative blank index to v4, then stores
            // after(command, v4). Reproduced; the i2 client never numbers these.
            cut=second;
        } else schedule=raw.substr(0,first);
    }
    if(schedule.size()<=1) return std::nullopt;
    const char kind=schedule[0];
    if(kind!='T' && kind!='F' && kind!='V' && kind!='A') return std::nullopt;
    const auto decode=schedule.substr(1);
    TimedRequest request;
    switch(kind) {
        case 'T': request.kind=TimedKind::timecode;request.when=timecode_to_frames(decode);request.timecode_answer=true;break;
        case 'F': request.kind=TimedKind::timecode;request.when=static_cast<std::uint64_t>(static_cast<std::int64_t>(atol_prefix(decode)));break;
        case 'V': request.kind=TimedKind::video_frame;request.when=static_cast<std::uint64_t>(static_cast<std::int64_t>(atol_prefix(decode)));break;
        default: {
            std::uint64_t value=0;
            std::from_chars(decode.data(),decode.data()+decode.size(),value);
            request.kind=TimedKind::accurate;request.when=value;
        }
    }
    request.stored="-1 "+std::string(cut+1<=raw.size()?raw.substr(cut+1):std::string_view{});
    return request;
}

std::string answer(std::string_view number,std::string_view text) {
    std::string result(number);result+=' ';result+=text;return result;
}
std::string error(std::string_view number,std::string_view raw,std::string_view message) {
    std::string result(number);
    result+=" ERROR <";result+=raw;result+=" > : ";result+=message;
    return result;
}
bool answer_required(std::string_view number) {return atol_prefix(number)!=-1;}

std::int32_t s4l(std::string_view text) {
    std::uint32_t value=0;
    for(std::size_t i=0;i<4;++i)
        value=(value<<8)|(i<text.size()?static_cast<unsigned char>(text[i]):0u);
    return static_cast<std::int32_t>(value);
}
} // namespace videlicet::viz
