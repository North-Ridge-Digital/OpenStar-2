#include "videlicet/director_trigger.hpp"
#include "videlicet/runtime.hpp"
#include <stdexcept>
namespace videlicet::runtime {
DirectorTrigger::DirectorTrigger(Instance& instance,std::size_t plugin,DirectorTriggerDispatch dispatch)
    :instance_(instance),plugin_(plugin),dispatch_(std::move(dispatch)) {
    const auto& p=instance.source().function_plugins.at(plugin);
    if(p.name!="DirectorTrigger" || !p.container || !p.parameter_channels.empty())
        throw std::invalid_argument("unsupported DirectorTrigger target/configuration");
    if(!dispatch_) throw std::invalid_argument("DirectorTrigger requires a scene command context");
    if(!instance.function_string(plugin,"InputValue")) throw std::invalid_argument("missing DirectorTrigger InputValue");
    const auto string=[&](const std::string& name) {
        const auto value=instance.function_string(plugin,name);
        if(!value) throw std::invalid_argument("missing DirectorTrigger string parameter");
        return *value;
    };
    (void)string("DirectorName");
    // RegisterParameterText uses a distinct saved type (11), not the SDK
    // string parameter types (7/8) used by InputValue and DirectorName.
    const auto points=instance.function_multiline(plugin,"DirectorPoints");
    if(!points) throw std::invalid_argument("missing DirectorTrigger text table");
    table_.rebuild(*points);
    console_=table_.printed();
    // Constructor 10012A50 rebuilds the table, but never triggers saved InputValue.
}
bool DirectorTrigger::input(std::string value) {
    instance_.set_function_string(plugin_,"InputValue",value);
    const auto section=table_.lookup(value);
    if(!section) {
        // OnChanged(0): viz_printf("CDirectorTrigger: Value \"%s\" not found\n").
        console_.push_back("CDirectorTrigger: Value \""+value.substr(0,value.find('\0'))+"\" not found\n");
        return false;
    }
    // OnChanged(1) has no work, but the native parameter pointer is live.
    const auto director=instance_.function_string(plugin_,"DirectorName");
    if(!director) throw std::invalid_argument("missing DirectorTrigger director name");
    dispatch_({*director,section->first,section->second});return true;
}
bool DirectorCommandContext::dispatch(const DirectorTriggerRequest& request) {
    try {
        // The native plugin constructs unquoted command words. Rich command
        // tokenization is not implemented here; reject it rather than reinterpret it.
        for(const auto* word:{&request.director,&request.from,&request.to})
            if(word->empty() || word->find_first_of(" \t\r\n*\"\\")!=word->npos || word->find('\0')!=word->npos)
                throw std::invalid_argument("DirectorTrigger command token syntax not implemented");
        std::optional<std::size_t> target;
        for(std::size_t i=0;i<instance_.directors().size();++i) if(instance_.directors()[i].name==request.director) {
            if(target) throw std::invalid_argument("ambiguous DirectorTrigger director");
            target=i;
        }
        if(!target) throw std::invalid_argument("DirectorTrigger director not found");
        instance_.goto_director_section(*target,request.from,request.to,retrace_);
        ++applied_;return true;
    } catch(const std::invalid_argument& e) {
        // OnChanged ignores EVEREST::send_command's result. Keep the failed
        // command observable without aborting the originating DataPool write.
        diagnostics_.push_back(request.director+" GOTO_TRIO $"+request.from+" $"+request.to+": "+e.what());
        return false;
    }
}
}
