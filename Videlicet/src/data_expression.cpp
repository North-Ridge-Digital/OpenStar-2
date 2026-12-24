#include "videlicet/data_expression.hpp"
#include "videlicet/datapool_data.hpp"
#include <cctype>
#include <stdexcept>

namespace videlicet::datapool {
namespace {
bool space(char c) {return c==' ' || c=='\t' || c=='\n' || c=='\r';}
// sub_100163E0: skip blanks (space, tab, LF, CR).
std::string_view skip_blanks(std::string_view text) {
    while(!text.empty() && space(text.front())) text.remove_prefix(1);
    return text;
}
// vizDataHandler::parseMacro 100175D0 names. They read engine container/scene
// state that a data session does not model; anything else yields NULL.
bool engine_macro(std::string_view name) {
    for(auto macro:{"CONTAINER","CONTNAME","CONTAINER_NAME","LOCAL_CONTAINER","LOCAL_CONTNAME",
                    "LOCAL_CONTAINER_NAME","SCENE","THIS_SCENE","SCENE_NAME","SCENE_FULLNAME",
                    "SCENE_PATH","HOSTNAME","HOSTIP"})
        if(name==macro) return true;
    return false;
}
}
std::string full_path(const Field& field) {
    std::vector<const Field*> chain;
    for(const Field* node=&field;node;node=node->parent()) chain.push_back(node);
    std::string path;
    const int top=static_cast<int>(chain.size())-2; // the pool root is excluded
    for(int j=top;j>=0;--j) {
        const auto* node=chain[j];
        if(auto array=dynamic_cast<const ObjectArray*>(node)) {
            if(j!=0) {
                if(j!=top) path+='/';
                int index=-1;
                for(std::size_t k=0;k<array->element_count();++k)
                    if(array->element(static_cast<int>(k))==chain[j-1]) {index=static_cast<int>(k);break;}
                if(index<0) throw std::logic_error("DataPool array element outside its array");
                path+=node->name()+"["+std::to_string(index)+"]";
                --j;
                continue;
            }
            // j==0: the original appends an array's own name without a separator.
        } else if(j!=top) path+='/';
        path+=node->name();
    }
    return path;
}
void DataExpression::parse(std::string_view input,const Field* host,Structure& pool) {
    segments_.clear();
    if(input.find('\0')!=input.npos) throw std::invalid_argument("NUL in DataExpression");
    // setHostField/parse: the scope is the host field's parent, else the pool.
    Structure* scope=host && host->parent()?host->parent():&pool;
    const auto add=[&](Kind kind,std::string text) {
        // DataExpression holds a fixed array of 100 DataExpSegment slots.
        if(segments_.size()>=100) throw std::invalid_argument("DataExpression exceeds 100 segments");
        Segment segment;segment.kind=kind;segment.text=std::move(text);segment.scope=scope;
        segments_.push_back(std::move(segment));
    };
    const auto add_variable=[&](std::string_view source) {
        // sub_10003E90: drop "$(", skip blanks, cut at ")" then at a blank.
        auto name=skip_blanks(source.substr(std::min<std::size_t>(2,source.size())));
        if(auto close=name.find(')');close!=name.npos) name=name.substr(0,close);
        for(std::size_t i=0;i<name.size();++i) if(space(name[i])) {name=name.substr(0,i);break;}
        if(name=="INDEX") {add(Kind::index,{});return;}
        int element=-1;
        if(auto open=name.find('[');open!=name.npos) {
            auto selector=name.substr(open+1);
            if(auto end=selector.find(']');end!=selector.npos) selector=selector.substr(0,end);
            selector=selector.substr(0,selector.find(','));
            selector=skip_blanks(selector.substr(0,selector.find('-')));
            if(!selector.empty() && std::isdigit(static_cast<unsigned char>(selector.front()))) {
                element=0;
                for(char c:selector) {
                    if(!std::isdigit(static_cast<unsigned char>(c))) break;
                    if(element>99999999) throw std::invalid_argument("DataExpression selector overflow");
                    element=element*10+(c-'0');
                }
            }
            name=name.substr(0,open);
        }
        add(Kind::variable,std::string(name));
        segments_.back().element=element;
    };
    auto rest=skip_blanks(input);
    while(true) {
        const auto open=rest.find("$(");
        if(open==rest.npos) {add(Kind::literal,std::string(rest));return;}
        if(open!=0) add(Kind::literal,std::string(rest.substr(0,open)));
        const auto from=rest.substr(open);
        const auto close=from.find(')');
        if(close==from.npos) {add(Kind::literal,std::string(from));return;}
        const auto token=from.substr(0,close+1);
        if(token=="$(REFRESH)") throw std::invalid_argument("DataExpression $(REFRESH) not reconstructed");
        else if(token=="$(PARENT)") add(Kind::full_path,{});
        else if(token=="$(PARENT_NAME)") add(Kind::literal,scope->name());
        else if(token=="$(PARENT_FULL_NAME)") add(Kind::literal,full_path(*scope));
        else if(token=="$(FIELD_NAME)") {if(host) add(Kind::literal,host->name());}
        else if(token=="$(FIELD_FULL_NAME)") {if(host) add(Kind::literal,full_path(*host));}
        else if(token=="$(FIELD_DATA)") {if(host) add_variable("$("+host->name());}
        else add_variable(from);
        if(close+1>=from.size()) return;
        rest=from.substr(close+1);
    }
}
std::optional<std::string> DataExpression::variable(const Segment& segment,int item) const {
    // sub_10003E10 walks the captured scope and its ancestors; a found field
    // stays referenced (DataBaseType::ref) for later evaluations.
    if(!segment.field && !segment.text.empty()) {
        for(Structure* node=segment.scope;node;node=node->parent())
            if(auto* found=node->get_field(segment.text)) {
                if(!dynamic_cast<Value*>(found) || !found->parent())
                    throw std::invalid_argument("DataExpression structure variable not reconstructed: "+segment.text);
                segment.field=found->parent()->retain_field(*found);
                break;
            }
    }
    if(!segment.field) return std::nullopt;
    auto* value=static_cast<Value*>(segment.field.get());
    // sub_10003FD0 case 0: single values read index 0; otherwise the explicit
    // selector, else the item being processed.
    const auto index=value->size()==1?0:segment.element==-1?item:segment.element;
    if(index<0 || static_cast<std::size_t>(index)>=value->size()) return std::nullopt;
    return value->get(static_cast<std::size_t>(index));
}
std::string DataExpression::evaluate(int item) const {
    std::string result;
    for(const auto& segment:segments_) {
        switch(segment.kind) {
            case Kind::literal:result+=segment.text;break;
            case Kind::index:result+=std::to_string(item);break;
            case Kind::full_path:result+=full_path(*segment.scope);break;
            case Kind::variable:
                if(auto value=variable(segment,item)) result+=*value;
                // DataVariableQuery::getData -> vizDataHandler::parseMacro.
                else if(engine_macro(segment.text))
                    throw std::invalid_argument("DataExpression engine macro not reconstructed: "+segment.text);
                break;
        }
    }
    return result;
}
std::size_t DataExpression::execute(Structure& pool,int item) const {
    const auto text=evaluate(item);
    if(text.find("==0 ")!=text.npos) throw std::invalid_argument("DataExpression Viz-command evaluation not reconstructed");
    std::size_t writes=0;
    std::string_view rest=text;
    // sub_100041C0: plain ';' split; an empty statement ends execution.
    while(true) {
        const auto semicolon=rest.find(';');
        auto statement=rest.substr(0,semicolon);
        if(statement.empty()) break;
        while(!statement.empty() && statement.front()==' ') statement.remove_prefix(1);
        if(statement.starts_with("0 ")) throw std::invalid_argument("DataExpression Viz command action not reconstructed");
        if(statement.starts_with("C ")) throw std::invalid_argument("DataExpression COPY action not reconstructed");
        if(statement.starts_with("L ")) throw std::invalid_argument("DataExpression LINK action not reconstructed");
        writes+=execute_data(pool,statement); // DataNode::parseCommand
        if(semicolon==rest.npos) break;
        rest.remove_prefix(semicolon+1);
    }
    return writes;
}
}
