#pragma once
#include "videlicet/local_data_session.hpp"
#include "videlicet/scroller.hpp"

#include <functional>
#include <string>

namespace videlicet::runtime::scroller {
// True when a DPVariable COPY's source is an object row none of whose values has ever been written (a DataTable row created on
// demand by PluginHashTable::select_object). Its schema defaults (" ") are not data.
bool copy_source_is_unwritten_row(datapool::Structure& pool,std::string_view command);
// Scroller hooks onto a scene's DataPool session, shared by `serve` and
// offline renders: sendToDP 100090B0 ("DATA"/"COPY"/"LINK") and the 'FIEL'
// dispatcher binding of DataObject/DataStructure plugins.
void attach_data_session(Hooks& hooks,Instance& instance,datapool::LocalDataSession& data,
                         std::function<void(const std::string&)> log);
}
