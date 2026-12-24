#include "videlicet/scroller_data.hpp"
#include "videlicet/datapool_data.hpp"
#include "videlicet/control_dp_object.hpp"

namespace videlicet::runtime::scroller {
// A DPVariable source row that has never been written (an empty DataTable row created on demand by PluginHashTable::select_object)
// would copy only schema defaults (" "). Preserve the authored design text/backgrounds of a crawl until the row carries data; a row
// with any written field, including an explicit empty string, copies normally.
bool copy_source_is_unwritten_row(datapool::Structure& pool,std::string_view command) {
    const auto equal=command.find('=');
    if(equal==std::string::npos) return false;
    std::string source(command.substr(equal+1));
    while(!source.empty() && (source.back()==';' || source.back()==' ' || source.back()=='\t')) source.pop_back();
    while(!source.empty() && (source.front()==' ' || source.front()=='\t')) source.erase(source.begin());
    if(source.empty()) return false;
    try {
        auto* object=dynamic_cast<datapool::Object*>(pool.get_field(source));
        if(!object) return false;
        for(std::size_t i=0;i<object->size();++i) {
            auto* value=dynamic_cast<datapool::Value*>(object->by_index(static_cast<int>(i)));
            if(!value || value->initialized()) return false; // a value, not an all-unwritten object row
        }
        return true;
    } catch(const std::exception&) {return false;}
}
void attach_data_session(Hooks& hooks,Instance& instance,datapool::LocalDataSession& data,
                         std::function<void(const std::string&)> log) {
    hooks.send_to_dp=[&data,log](std::string_view token,std::string_view command) {
        auto& pool=data.pool();
        try {
            if(token=="DATA") (void)datapool::execute_data(pool,command);
            else if(token=="COPY") {
                if(copy_source_is_unwritten_row(pool,command)) return;
                if(!datapool::execute_object_copy(pool,{"COPY",std::string(command)}))
                    log("scroller: DataPool COPY found no source/destination: "+std::string(command));
            } else if(token=="LINK" && !command.empty() && command.front()=='~') {
                // Cancels a link; Videlicet never creates DataPool links, so none exists.
            } else log("pending: DataPool "+std::string(token)+" "+std::string(command));
        } catch(const std::exception& e) {
            log("scroller: DataPool "+std::string(token)+" "+std::string(command)+": "+e.what());
        }
    };
    hooks.bind_field=[&instance,&data,log](std::size_t plugin,const std::string& field) {
        instance.set_function_string(plugin,"FieldName",field);
        data.register_new_plugins();
        try {data.bind_object(plugin,field);}
        catch(const std::exception& e) {log("scroller: DataObject binding: "+std::string(e.what()));}
    };
}
}
