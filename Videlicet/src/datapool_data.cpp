#include "videlicet/datapool_data.hpp"
#include <stdexcept>

namespace videlicet::datapool {
namespace {
std::string_view left(std::string_view text) {
    const auto start=text.find_first_not_of(" \t\r\n");
    return start==text.npos?std::string_view{}:text.substr(start);
}
std::string_view trim(std::string_view text) {
    text=left(text);
    while(!text.empty() && (text.back()==' ' || text.back()=='\t')) text.remove_suffix(1);
    return text;
}
// 10016620: brace nesting and double-double-quote state protect delimiters.
// No delimiter found (including unbalanced braces or an open quote) makes the
// whole remainder the token; a stray '}' drives the depth negative, which
// then suppresses every later split. Neither case is an error.
std::string_view split(std::string_view& rest,char delimiter) {
    int depth=0;bool quoted=false;char previous=0;
    for(std::size_t i=0;i<rest.size();++i) {
        auto c=rest[i];
        if(c==delimiter && depth==0 && !quoted) {
            auto result=rest.substr(0,i);rest.remove_prefix(i+1);return result;
        }
        if(c=='{' && !quoted) ++depth;
        else if(c=='}' && !quoted) --depth;
        else if(c=='"' && previous=='"') {quoted=!quoted;c=0;}
        previous=c;
    }
    auto result=rest;rest={};return result;
}
// DataObject/DataStructure::parse 100098C0/100096F0: text after the first
// '{' up to its nesting-aware '}', or to the end when unclosed.
std::string_view body(std::string_view text) {
    const auto open=text.find('{');
    if(open==text.npos) throw std::invalid_argument("DataPool object requires braces");
    text.remove_prefix(open+1);
    return split(text,'}');
}
std::string scalar(std::string_view text) {
    text=left(text);
    if(text.starts_with("\"\"")) {
        text.remove_prefix(2);
        for(std::size_t i=0;i+1<text.size();++i)
            if(text[i]=='"' && text[i+1]=='"' && (i+2==text.size() || text[i+2]!='"'))
                return std::string(text.substr(0,i));
        throw std::invalid_argument("unterminated DataPool string");
    }
    // 10016590's unquoted lane stops at the first comma, without right trim.
    return std::string(text.substr(0,text.find(',')));
}
std::size_t commands(Structure& scope,std::string_view text,unsigned depth);
std::size_t assign(Field& field,std::string_view selection,bool selected,std::string_view data,unsigned depth) {
    if(depth>64) throw std::invalid_argument("DataPool nesting limit");
    if(auto table=dynamic_cast<HashTable*>(&field)) {
        if(!selected) return 0; // DataHashTable::parse requires a selector.
        auto rows=body(data);
        std::size_t writes=0;
        do {
            const auto comma=selection.find(',');
            const auto key=selection.substr(0,comma);
            auto row_data=split(rows,',');
            // Hash parse calls the virtual selector without getField's trim.
            if(auto row=table->select_object(key)) writes+=commands(*row,body(row_data),depth+1);
            if(comma==selection.npos || rows.empty()) break;
            selection.remove_prefix(comma+1);
        } while(true);
        return writes;
    }
    if(dynamic_cast<ObjectArray*>(&field)) throw std::invalid_argument("DataPool array DATA not implemented");
    if(selected) throw std::invalid_argument("DataPool numeric/range DATA not implemented");
    if(auto node=dynamic_cast<Structure*>(&field)) return commands(*node,body(data),depth+1);
    if(auto value=dynamic_cast<Value*>(&field)) {value->set(scalar(data));return 1;}
    throw std::invalid_argument("unsupported DataPool DATA target");
}
std::size_t commands(Structure& scope,std::string_view text,unsigned depth) {
    if(depth>64) throw std::invalid_argument("DataPool nesting limit");
    std::size_t writes=0;
    while(!(text=left(text)).empty()) {
        auto statement=split(text,';');
        const auto equals=statement.find('=');
        if(equals==statement.npos) continue; // executeCommand ignores no '='.
        auto path=trim(statement.substr(0,equals));
        auto data=left(statement.substr(equals+1));
        std::string_view selection;
        bool selected=false;
        if(path.ends_with(']')) {
            const auto open=path.rfind('[');
            if(open==path.npos) throw std::invalid_argument("invalid DataPool selector");
            selection=path.substr(open+1,path.size()-open-2);
            path=path.substr(0,open);selected=true;
        }
        // executeCommand requests getField(..., resolveHash=false): preserve
        // a terminal table selector for parse, while intermediate paths route.
        if(auto field=scope.get_field(path)) writes+=assign(*field,selection,selected,data,depth);
    }
    return writes;
}
}
std::string_view split_data_token(std::string_view& rest,char delimiter) {return split(rest,delimiter);}
std::size_t execute_data(Structure& pool,std::string_view payload) {
    if(payload.find('\0')!=payload.npos) throw std::invalid_argument("NUL in DataPool DATA payload");
    return commands(pool,payload,0);
}
}
