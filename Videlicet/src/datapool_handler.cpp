#include "videlicet/datapool_handler.hpp"
#include "videlicet/datapool_registry.hpp"
#include "videlicet/datapool_conversion.hpp"
#include <algorithm>
#include <limits>
#include <optional>
#include <stdexcept>

namespace videlicet::datapool {
struct HandlerBridge::State {
    ScalarCallback scalar;
    ArrayCallback array;
    std::shared_ptr<Handler> handler;
    bool path_bound=false;
    int offset=0;
    std::shared_ptr<const ConversionTables> tables;
    std::string table_name;
    bool use_conversion=false;
    std::string convert(std::string_view value) const {
        if(!use_conversion) return std::string(value);
        return tables?tables->convert(table_name,value):std::string{};
    }
};
HandlerBridge::HandlerBridge(ScalarCallback scalar,ArrayCallback array,bool notify_on_change)
    :state_(std::make_shared<State>()) {
    state_->scalar=std::move(scalar);state_->array=std::move(array);
    state_->handler=std::make_shared<Handler>([weak=std::weak_ptr<State>(state_)](const Value& value,Notification n) {
        auto state=weak.lock();
        if(!state || (!n.changed && state->handler->notify_on_change)) return;
        const std::string name=value.name();
        if(n.scalar) {
            const std::string data=state->convert(value.get(0));
            if(state->scalar) state->scalar(name,data);
        } else if(state->array) {
            std::vector<std::string> data;data.reserve(value.size());
            for(std::size_t i=0;i<value.size();++i) data.push_back(state->convert(value.get(i)));
            state->array(name,data,n.first,n.last);
        }
    },notify_on_change);
}
HandlerBridge::~HandlerBridge() {detach();}
void HandlerBridge::bind(Value& field) {
    // Direct IDataHandler overload unregisters on DataField, not its parent;
    // it must not erase a path-owned field before registering that same field.
    if(auto old=state_->handler->field) old->unregister_handler(state_->handler);
    state_->path_bound=false;field.register_handler(state_->handler);
}
void HandlerBridge::bind(Structure& scope,std::string_view path) {
    const bool previous=state_->path_bound;
    const auto old=state_->handler->field;
    state_->path_bound=true;
    try {scope.register_value_handler(path,state_->handler);}
    catch(...) {
        if(state_->handler->field==old) state_->path_bound=previous;
        throw;
    }
}
void HandlerBridge::detach() {
    if(auto field=state_->handler->field) {
        if(state_->path_bound && field->parent()) field->parent()->unregister_value_handler(state_->handler);
        else field->unregister_handler(state_->handler);
    }
}
void HandlerBridge::refresh() {
    if(auto field=state_->handler->field) field->refresh();
}
void HandlerBridge::set_notify_on_change(bool enabled) {
    state_->handler->notify_on_change=enabled;
}
const Value* HandlerBridge::field() const {return state_->handler->field;}
void HandlerBridge::set_conversion_tables(std::shared_ptr<const ConversionTables> tables) {
    state_->tables=std::move(tables);
}
void HandlerBridge::set_conversion_table_name(std::string_view name) {
    name=name.substr(0,name.find('\0'));
    if(name.size()>=100) throw std::invalid_argument("DataPool conversion table name too long");
    state_->table_name=name;
}
void HandlerBridge::set_use_conversion_table(bool enabled) {state_->use_conversion=enabled;}
int HandlerBridge::offset() const {return state_->offset;}
bool HandlerBridge::bind_expression(PoolRegistry& pools,int scene_id,std::string_view expression,Structure* scope) {
    auto fallback=pools.get(scene_id,false);
    if(expression.empty()) return false;
    if(!scope) scope=fallback;
    if(!scope) return false;
    expression=expression.substr(0,std::min(expression.size(),std::size_t(99)));
    if(auto zero=expression.find('\0');zero!=expression.npos) expression=expression.substr(0,zero);
    const auto left=[](std::string_view text) {
        const auto pos=text.find_first_not_of(" \t\r\n");
        return pos==text.npos?std::string_view{}:text.substr(pos);
    };
    expression=left(expression);
    // 10016590 protects a leading double-double-quoted token while searching
    // for the delimiter. A closing pair is the last pair in a quote run.
    const auto split=[](std::string_view text,char delimiter) {
        std::size_t search=0,start=0,end=text.size();
        if(text.starts_with("\"\"")) {
            start=2;search=2;bool closed=false;
            while(search+1<text.size()) {
                if(text[search]=='"' && text[search+1]=='"' &&
                   (search+2==text.size() || text[search+2]!='"')) {
                    end=search;search+=2;closed=true;break;
                }
                ++search;
            }
            if(!closed) throw std::invalid_argument("unterminated DataPool double quote");
        }
        const auto delimiter_pos=text.find(delimiter,search);
        if(start==0) end=delimiter_pos==text.npos?text.size():delimiter_pos;
        return std::pair{text.substr(start,end-start),
                         delimiter_pos==text.npos?std::optional<std::string_view>{}:
                         std::optional<std::string_view>{text.substr(delimiter_pos+1)}};
    };
    auto [name,selection]=split(expression,'[');
    while(!name.empty() && (name.back()==' ' || name.back()=='\t')) name.remove_suffix(1);
    if(name.empty()) throw std::invalid_argument("empty DataPool binding name");
    int start=0,count=1;
    if(selection) {
        auto range=split(left(*selection),']').first;
        range=range.substr(0,range.find(','));
        const auto dash=range.find('-');
        const auto number=[&](std::string_view text) {
            text=left(text);
            if(text.empty() || text[0]<'0' || text[0]>'9') return -1;
            int value=0;
            for(char c:text) {
                if(c<'0' || c>'9') break;
                if(value>(std::numeric_limits<int>::max()-(c-'0'))/10)
                    throw std::invalid_argument("DataPool binding number overflow");
                value=value*10+c-'0';
            }
            return value;
        };
        start=number(range.substr(0,dash));
        const int end=dash==range.npos?-1:number(range.substr(dash+1));
        if(start!=-1) {
            count=end;
            if(start==end || end==-1) {count=start;start=0;}
        }
    }
    // Original registers first (which may refresh), then writes offset and
    // requests sizing. The bracket bound is a count, not an inclusive +1.
    bind(*scope,name);
    state_->offset=std::max(start,0);
    if(auto value=dynamic_cast<Value*>(scope->get_field(name))) value->set_size(count);
    return true;
}
}
