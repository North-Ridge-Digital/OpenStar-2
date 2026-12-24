#pragma once
#include "videlicet/data_expression.hpp"
#include "videlicet/datapool_handler.hpp"
#include "videlicet/runtime.hpp"
#include <array>

namespace videlicet::datapool {
// DataAction.evp: run one DataExpression on every change of the bound field.
// scope is the plugin's resolved data scope; pool is the scene DataPool the
// original executes against (IDataHandlerImpl::getDataPool(SceneID)).
class DataActionBinding {
public:
    DataActionBinding(runtime::Instance& instance,std::size_t plugin,Structure& scope,Structure& pool);
private:
    Structure& pool_;
    DataExpression expression_;
    bool ignore_=false,ready_=false,lock_=false;
    HandlerBridge handler_;
    void run(int item);
    void scalar();
    void array(int first,int last);
};
// DataActionTable.evp: up to 20 value->action pairs plus a default action.
class DataActionTableBinding {
public:
    DataActionTableBinding(runtime::Instance& instance,std::size_t plugin,Structure& scope,Structure& pool);
    // findAction 10001270: first pair whose value and action are both
    // non-empty and that matches; 20 selects the default action.
    int find_action(std::string_view data) const;
private:
    Structure& pool_;
    bool numeric_=false,ready_=false,lock_=false;
    std::array<std::string,20> values_,actions_;
    std::array<DataExpression,21> expressions_;
    HandlerBridge handler_;
    void run(std::string_view data,int item);
};
}
