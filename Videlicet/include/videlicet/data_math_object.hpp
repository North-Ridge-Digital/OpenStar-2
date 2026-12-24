#pragma once
#include "videlicet/datapool.hpp"
#include "videlicet/datapool_handler.hpp"
#include "videlicet/runtime.hpp"
#include <string>

namespace videlicet::datapool {
// DataMathObject::calculation 10001180 for the reconstructed operation
// families: OperType 0 (float + - * / pow) and 1 (integer quotient,
// remainder, increment, decrement).
struct MathOperation {unsigned type=0,float_op=0,int_op=0;bool swap=false;unsigned digits=3;};
std::string calculate(const MathOperation& op,const std::string& arg1,const std::string& arg2);

// DataMathObject.evp: result = data (op) arg2, where arg2 is a numeric
// literal or a field; both field lookups honor their Local/Global scope.
class DataMathObjectBinding {
public:
    DataMathObjectBinding(runtime::Instance& instance,std::size_t plugin,Structure& scope,Structure& pool);
private:
    Structure& pool_;
    MathOperation operation_;
    std::string arg2_,result_;
    bool arg2_global_=false,result_global_=false,lock_=false;
    HandlerBridge handler_;
    void update(std::string_view data);
};
}
