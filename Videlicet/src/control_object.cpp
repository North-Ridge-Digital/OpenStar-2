#include "videlicet/control_object.hpp"
#include <stdexcept>

namespace videlicet::runtime::control {
namespace {
constexpr std::size_t result_chunk_limit=0xFA00;  // set_result: split only above this length
constexpr std::size_t result_chunk_size=64000;
constexpr std::size_t error_limit=0x10000;        // parse_command's strncpy bound

// command_chunk::check_for_chunking_prefix_command 100027A0.
struct CommandChunk {
    std::string chunk,buffer_id;
    bool was_complete=false;
    bool has_prefix(std::string_view prefix) {
        if(chunk.size()<prefix.size() || chunk.compare(0,prefix.size(),prefix)!=0) return false;
        const auto space=chunk.find(' ',prefix.size());
        was_complete=space!=std::string::npos;
        if(was_complete) {
            buffer_id=chunk.substr(prefix.size(),space-prefix.size());
            chunk=chunk.substr(space+1);
        }
        return true;
    }
};

// set_result 100141A0 followed by the parameter write of the chunk taken from the back.
void set_result(ControlObjectState& state,const std::string& result,const std::function<void(const std::string&)>& log) {
    if(!state.result_chunks.empty()) {
        if(log) log("Warning: result chunks discarded! (ControlObject)");
        state.result_chunks.clear();
    }
    if(result.size()>result_chunk_limit) {
        for(std::size_t at=0;at<result.size();at+=result_chunk_size)
            state.result_chunks.push_front(result.substr(at,result_chunk_size));
    } else state.result_chunks.push_front(result);
    state.result=state.result_chunks.back();
    state.pending_result_chunks=int(state.result_chunks.size())-1;
    state.result_chunks.pop_back();
}

// redirector::parse_command 100150F0.
void parse_command(ControlObjectState& state,const std::string& text,const ControlObjectEvaluator& evaluator,
                   const std::function<void(const std::string&)>& log) {
    const auto command=parse_command_text(text);
    ControlObjectEvaluation evaluation=evaluator(command);
    set_result(state,evaluation.result_set?evaluation.result:std::string{},log);
    state.error=evaluation.error.substr(0,error_limit);
}
}

std::size_t control_object_entry_count(std::string_view text) {
    std::size_t count=0,start=0;
    for(std::size_t i=0;i<text.size();++i) {
        if(text[i]!='\n') continue;
        const auto line=text.substr(start,i-start);
        start=i+1;
        if(line.empty() || line.front()=='#') continue;
        const auto key_end=line.find(':');
        if(key_end==std::string_view::npos) continue;
        const auto location_end=line.find(':',key_end+1);
        if(location_end==std::string_view::npos) continue;
        if(location_end>key_end+1) ++count;
    }
    return count;
}

ParsedCommand parse_command_text(std::string_view text) {
    ParsedCommand parsed;
    const auto space=text.find(' ');
    parsed.word=std::string(text.substr(0,space));
    if(space!=std::string_view::npos) {
        const auto next=text.find_first_not_of(' ',space);
        if(next!=std::string_view::npos) parsed.rest=std::string(text.substr(next));
    }
    return parsed;
}

void control_object_defer(ControlObjectState& state,std::string_view text) {state.deferred.emplace_back(text);}

void control_object_input(ControlObjectState& state,std::string_view text,const ControlObjectEvaluator& evaluator,
                          const std::function<void(const std::string&)>& log) {
    CommandChunk command{std::string(text),{},false};
    if(command.has_prefix("FIRST ")) {
        if(command.was_complete) state.command_buffers[command.buffer_id]=command.chunk;
        return;
    }
    if(command.has_prefix("MORE ")) {
        if(command.was_complete) state.command_buffers[command.buffer_id]+=command.chunk;
        return;
    }
    if(command.has_prefix("LAST ")) {
        // A LAST chunk without its id ends command_in here, leaving the deferred queue alone.
        if(!command.was_complete) return;
        command.chunk=state.command_buffers[command.buffer_id]+command.chunk;
        state.command_buffers.erase(command.buffer_id);
    }
    parse_command(state,command.chunk,evaluator,log);
    // The loop re-reads the vector end each pass, so commands deferred by a
    // command that runs here are executed in the same call.
    for(std::size_t i=0;i<state.deferred.size();++i) {
        const auto deferred=state.deferred[i];
        parse_command(state,deferred,evaluator,log);
    }
    state.deferred.clear();
}

void control_object_next_result_chunk(ControlObjectState& state) {
    std::string chunk;
    if(!state.result_chunks.empty()) {
        chunk=state.result_chunks.back();
        state.result_chunks.pop_back();
    }
    state.result=chunk;
    state.pending_result_chunks=int(state.result_chunks.size());
}

ControlObjectEvaluator control_object_default_evaluator(const ControlObjectState& state,
                                                        const std::function<void(const std::string&)>& log) {
    return [&state,log](const ParsedCommand& command)->ControlObjectEvaluation {
        // redirector::eval_cmd_and_set_result 10014370.
        if(command.word=="LIST") {
            if(state.has_entries || state.remap || state.bound_controls)
                throw std::runtime_error("ControlObject LIST with entry/map tables or bound controls not reconstructed");
            return {true,std::string{},std::string{}};
        }
        if(command.word=="ON" || command.word=="FOCUS" || command.word=="HIT" || command.word=="WITH")
            throw std::runtime_error("ControlObject "+command.word+" resolves through the entry tables (not reconstructed)");
        if(log) log("Unrecognized command: "+command.word);
        return {};
    };
}

std::optional<std::size_t> find_parent_control_object(const std::vector<std::optional<std::size_t>>& parents,
                                                      std::size_t container,
                                                      const std::function<bool(std::size_t)>& has_control_object) {
    std::optional<std::size_t> at=container;
    for(std::size_t steps=0;at && steps<=parents.size();++steps) {
        if(*at>=parents.size()) return std::nullopt;
        if(has_control_object(*at)) return at;
        at=parents[*at];
    }
    return std::nullopt;
}
}
