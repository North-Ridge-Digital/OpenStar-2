#include "videlicet/controller_replay.hpp"
#include <algorithm>
#include <charconv>
#include <stdexcept>
#include <string_view>
namespace videlicet::presentation {
namespace {
std::uint32_t number(std::string_view text) {
    std::uint32_t n=0;const auto result=std::from_chars(text.data(),text.data()+text.size(),n);
    if(text.empty() || result.ec!=std::errc{} || result.ptr!=text.data()+text.size())
        throw std::invalid_argument("invalid replay integer");
    return n;
}
void relative_scene(std::string_view text) {
    if(text.empty() || text.front()=='/' || text.find_first_of(":\\")!=text.npos)
        throw std::invalid_argument("replay scene must be a relative slash-separated path");
    while(!text.empty()) {
        const auto end=text.find('/');const auto part=text.substr(0,end);
        if(part.empty() || part=="." || part=="..") throw std::invalid_argument("unsafe replay scene path");
        if(end==text.npos) break;
        text.remove_prefix(end+1);
        if(text.empty()) throw std::invalid_argument("empty replay scene component");
    }
}
}
ControllerReplay read_controller_replay(std::istream& input) {
    ControllerReplay result;std::string line;bool header=false,commands=false;
    while(std::getline(input,line)) {
        if(!line.empty() && line.back()=='\r') line.pop_back();
        if(line.find('\0')!=line.npos) throw std::invalid_argument("NUL in replay");
        if(!header) {
            if(line!="LOT8_REPLAY\t1") throw std::invalid_argument("unsupported controller replay header");
            header=true;continue;
        }
        std::vector<std::string> fields;
        for(std::size_t at=0;;) {
            const auto end=line.find('\t',at);fields.push_back(line.substr(at,end-at));
            if(end==line.npos) break;
            at=end+1;
        }
        if(fields.size()<4) throw std::invalid_argument("truncated replay record");
        const bool command=fields[0]=="COMMAND";
        const auto shift=command?1u:0u;
        const auto window=number(fields[1+shift]);
        if(window<1 || window>12) throw std::invalid_argument("invalid replay window");
        const auto& scene=fields[2+shift];relative_scene(scene);
        const auto target=std::find_if(result.targets.begin(),result.targets.end(),[&](const auto& t){return t.window==window && t.scene==scene;});
        if(fields[0]=="SCENE") {
            if(commands || fields.size()!=4 || target!=result.targets.end()) throw std::invalid_argument("duplicate or late replay scene");
            result.targets.push_back({window,scene,number(fields[3]),{}});continue;
        }
        if(target==result.targets.end()) throw std::invalid_argument("undeclared replay target");
        if(fields[0]=="DATA") {
            if(commands || fields.size()!=4) throw std::invalid_argument("invalid or late replay DATA");
            target->data.push_back(fields[3]);continue;
        }
        if(!command || fields.size()!=7) throw std::invalid_argument("unknown replay record");
        commands=true;const auto frame=number(fields[1]);
        if(!result.commands.empty() && frame<result.commands.back().frame) throw std::invalid_argument("replay frames out of order");
        ReplayOperation op;
        if(fields[4]=="BIND") op=ReplayOperation::bind;
        else if(fields[4]=="SHOW") op=ReplayOperation::show;
        else if(fields[4]=="CONTINUE") op=ReplayOperation::resume;
        else if(fields[4]=="GOTO_TRIO") op=ReplayOperation::goto_trio;
        else if(fields[4]=="ACTIVE") op=ReplayOperation::active;
        else throw std::invalid_argument("unsupported replay operation");
        if(fields[5].empty() || (op==ReplayOperation::resume && !fields[6].empty())) throw std::invalid_argument("invalid replay command fields");
        result.commands.push_back({frame,static_cast<std::size_t>(target-result.targets.begin()),op,fields[5],fields[6]});
    }
    if(!header || result.targets.empty() || input.bad()) throw std::invalid_argument("incomplete controller replay");
    return result;
}
}
