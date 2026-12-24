#pragma once
#include "videlicet/data_expression.hpp"
#include "videlicet/datapool_handler.hpp"
#include "videlicet/runtime.hpp"

namespace videlicet::datapool {
int condition_string_compare(std::string_view a,std::string_view b);
int condition_number_compare(std::string_view a,std::string_view b,float precision);
// Scalar DataCondition (onDataChange 100019E0). The argument and both actions
// are DataExpressions; actions run on the scene DataPool. Scope/pool/instance
// outlive this binding. The array lane and vector formats are separate work.
class DataConditionBinding {
public:
    DataConditionBinding(runtime::Instance& instance,std::size_t plugin,Structure& scope,Structure& pool);
private:
    Structure& pool_;
    DataExpression argument_,action_,else_action_;
    unsigned condition_=3;
    unsigned format_=1;
    float precision_=0.001f;
    bool once_=false,else_enabled_=false,locked_=false,ready_=false;
    int previous_=-1;
    HandlerBridge handler_;
    int compare(std::string_view data,std::string_view argument,float precision) const;
    void execute_action(bool matched);
    void update(std::string_view data);
};
}
