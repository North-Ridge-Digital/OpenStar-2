#pragma once
#include "videlicet/datapool_schema.hpp"
#include "videlicet/datapool_data.hpp"
#include <algorithm>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace videlicet::datapool {
struct ObjectCommand {
    std::string operation, payload;
    bool operator==(const ObjectCommand&) const = default;
};

// ControlDPObject input_changed, 10002230: command-generation subset.
// Caller supplies the resolved binding field and already-trimmed input.
// This does not implement binding::setFieldName, sendToDP, or table execution.
inline std::vector<ObjectCommand> control_object_commands(
    std::string_view field, int type, bool is_table,
    std::string_view table, std::string_view input) {
    if(type<0 || type>2) throw std::invalid_argument("unsupported ControlDPObject input type");
    for(auto value:{field,table,input})
        if(value.find('\0')!=value.npos)
            throw std::invalid_argument("NUL in ControlDPObject command input");
    if(input.empty()) return {};
    std::vector<ObjectCommand> result;
    if(type==2) {
        result.push_back({"DATA",std::string(field)+"={"+std::string(input)+"};"});
        return result;
    }
    // Typed source declarations are sent before COPY/LINK. The original
    // strips through the first colon, retaining the untyped source name.
    const auto colon=input.find(':');
    if(colon!=input.npos) {
        result.push_back({"DATA",std::string(input)+"=;"});
        input.remove_prefix(colon+1);
    }
    auto source=is_table?std::string(table)+"["+std::string(input)+"]":std::string(input);
    result.push_back({type==0?"COPY":"LINK",std::string(field)+"="+source+";"});
    return result;
}

// Single-object COPY lane of DataNode::parseCopyCommand (100092F0) and
// executeCopyCommand (1000F950). Array/list expansion, DATA and LINK dispatch
// remain separate work. Returns false when any assignment found no source or
// destination.
inline bool execute_object_copy(Structure& pool,const ObjectCommand& command) {
    if(command.operation!="COPY")
        throw std::invalid_argument("expected DataPool COPY command");
    if(command.payload.find('\0')!=std::string::npos)
        throw std::invalid_argument("NUL in DataPool COPY command");
    const auto trim=[](std::string_view path) {
        // 10016410: leading SP/TAB/LF/CR, trailing SP/TAB only.
        const auto start=path.find_first_not_of(" \t\r\n");
        if(start==path.npos) return std::string_view{};
        path.remove_prefix(start);
        while(!path.empty() && (path.back()==' ' || path.back()=='\t')) path.remove_suffix(1);
        return path;
    };
    bool result=true;
    // parseCopyCommand: ';' statements via the brace-aware tokenizer
    // (10016620). Brackets do not protect ';', so a keyed source like
    // "table[a=b;]" splits into "table[a=b" and "]".
    std::string_view rest=command.payload;
    while(true) {
        rest=rest.substr(std::min(rest.size(),rest.find_first_not_of(" \t\r\n")));
        if(rest.empty()) break;
        const auto statement=split_data_token(rest,';');
        // executeCopyCommand: the first '=' (100163A0) splits destination
        // from source; a statement without one does nothing. A trailing
        // "[key]" selects the row, as "table[key]" routing does.
        const auto equals=statement.find('=');
        if(equals==statement.npos) continue;
        auto destination=pool.get_field(trim(statement.substr(0,equals)));
        if(!destination) {result=false;continue;}
        auto source=pool.get_field(trim(statement.substr(equals+1)));
        if(!source) {result=false;continue;}
        if(!dynamic_cast<Object*>(destination) || !dynamic_cast<Object*>(source))
            throw std::invalid_argument("only typed single-object COPY is implemented");
        result=destination->copy_from(*source) && result;
    }
    return result;
}
}
