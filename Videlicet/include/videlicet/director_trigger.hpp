#pragma once
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <functional>
#include <vector>
#include <cstdint>
namespace videlicet::runtime {
class Instance;
struct DirectorTriggerRequest {std::string director,from,to;};
using DirectorTriggerDispatch=std::function<void(const DirectorTriggerRequest&)>;
// DirectorTrigger::OnChanged(2), including readline's early-termination rules.
// This table does not execute commands or imply audio/lifecycle support.
class DirectorTriggerTable {
public:
    using Section=std::pair<std::string,std::string>;
    explicit DirectorTriggerTable(std::string_view points={}) {rebuild(points);}
    void rebuild(std::string_view points) {
        entries_.clear();printed_.clear();
        const auto nul=points.find('\0');
        if(nul!=points.npos) points=points.substr(0,nul);
        while(!points.empty()) {
            const auto newline=points.find('\n');
            // Native readline returns false on EOF or after 127 non-LF bytes.
            // A LF at offset 126 succeeds: newline is checked before the limit.
            if(newline==points.npos || newline>=127) break;
            const auto line=points.substr(0,newline);points.remove_prefix(newline+1);
            const auto first=line.find(' ');
            if(first==line.npos) continue;
            const auto second=line.find(' ',first+1);
            if(second==line.npos) continue;
            // The end event is the whole rest of the line: further spaces
            // and a CR before the LF stay in it ("2 a b c\r" -> a, "b c\r").
            const auto& section=entries_[std::string(line.substr(0,first))]={
                std::string(line.substr(first+1,second-first-1)),
                std::string(line.substr(second+1))};
            printed_.push_back("CDirectorTrigger: Value \""+std::string(line.substr(0,first))+"\" mapped to \""+
                               section.first+"\", \""+section.second+"\".\n");
        }
    }
    std::optional<Section> lookup(std::string_view input) const {
        // Native InputValue is a NUL-terminated string.
        const auto nul=input.find('\0');
        if(nul!=input.npos) input=input.substr(0,nul);
        const auto found=entries_.find(input);
        if(found==entries_.end()) return {};
        return found->second;
    }
    std::size_t size() const {return entries_.size();}
    // EVEREST::viz_printf lines of the last rebuild, one per parsed mapping.
    const std::vector<std::string>& printed() const {return printed_;}
private:
    std::map<std::string,Section,std::less<>> entries_;
    std::vector<std::string> printed_;
};
// Local plugin callback adapter. Does not pretend to provide the Viz wire protocol.
class DirectorTrigger {
public:
    DirectorTrigger(Instance&,std::size_t plugin,DirectorTriggerDispatch);
    bool input(std::string value); // false: unmapped input, no command sent
    // EVEREST::viz_printf console output (mapping lines at construction,
    // "Value ... not found" for unmapped input); no scene effect.
    const std::vector<std::string>& console() const {return console_;}
private:
    Instance& instance_;
    std::size_t plugin_;
    DirectorTriggerTable table_;
    DirectorTriggerDispatch dispatch_;
    std::vector<std::string> console_;
};
// Explicit scene/retrace context for synchronous local GOTO_TRIO dispatch.
// Instance playback must be configured by the owner before any command arrives.
class DirectorCommandContext {
public:
    explicit DirectorCommandContext(Instance& instance):instance_(instance) {}
    void set_retrace(std::uint32_t value) {retrace_=value;}
    bool dispatch(const DirectorTriggerRequest&);
    std::size_t applied() const {return applied_;}
    const auto& diagnostics() const {return diagnostics_;}
private:
    Instance& instance_;
    std::uint32_t retrace_=0;
    std::size_t applied_=0;
    std::vector<std::string> diagnostics_;
};
}
