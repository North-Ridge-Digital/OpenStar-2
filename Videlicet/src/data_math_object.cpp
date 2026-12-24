#include "videlicet/data_math_object.hpp"
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

namespace videlicet::datapool {
namespace {
double number(const scene::FunctionPlugin& plugin,std::string_view name,double fallback=0) {
    for(const auto& p:plugin.parameters) if(p.name==name) {
        if(auto v=std::get_if<bool>(&p.value)) return *v;
        if(auto v=std::get_if<std::uint32_t>(&p.value)) return *v;
        throw std::invalid_argument("invalid DataMathObject numeric parameter: "+std::string(name));
    }
    return fallback;
}
std::string string(const scene::FunctionPlugin& plugin,std::string_view name) {
    for(const auto& p:plugin.parameters) if(p.name==name) {
        if(auto v=std::get_if<std::string>(&p.value);v && v->find('\0')==v->npos) return *v;
        throw std::invalid_argument("invalid DataMathObject string parameter: "+std::string(name));
    }
    return {};
}
std::string printf_string(const char* format,auto value) {
    char buffer[100];
    const int n=std::snprintf(buffer,sizeof(buffer),format,value);
    if(n<0 || n>=int(sizeof(buffer))) throw std::invalid_argument("DataMathObject result exceeds its 100-byte buffer");
    return buffer;
}
}

std::string calculate(const MathOperation& op,const std::string& arg1,const std::string& arg2) {
    const auto& first=op.swap?arg2:arg1;
    const auto& second=op.swap?arg1:arg2;
    const double a=std::atof(first.c_str()),b=std::atof(second.c_str());
    const int ai=std::atoi(first.c_str()),bi=std::atoi(second.c_str());
    if(op.type==0) {
        double r=0;
        switch(op.float_op) {
        case 0: r=b+a;break;
        case 1: r=a-b;break;
        case 2: r=b*a;break;
        case 3: r=b==0.0?0.0:a/b;break;
        case 4: r=std::pow(a,b);break;
        default: throw std::invalid_argument("DataMathObject float operation not reconstructed");
        }
        const auto format="%."+std::to_string(op.digits)+"f";
        return printf_string(format.c_str(),r);
    }
    if(op.type==1) {
        int r=0;
        switch(op.int_op) {
        case 0: r=bi==0?0:ai/bi;break;
        case 1: r=bi==0?0:ai%bi;break;
        case 2: r=ai+1;break;
        case 3: r=ai-1;break;
        default: throw std::invalid_argument("DataMathObject integer operation not reconstructed");
        }
        return printf_string("%d",r);
    }
    throw std::invalid_argument("DataMathObject operation type not reconstructed");
}

DataMathObjectBinding::DataMathObjectBinding(runtime::Instance& instance,std::size_t index,Structure& scope,Structure& pool)
    :pool_(pool),handler_([this](auto,auto data){update(data);},{},false) {
    const auto& plugin=instance.source().function_plugins.at(index);
    if(plugin.name!="DataMathObject" || !plugin.container) throw std::invalid_argument("expected container DataMathObject");
    if(!plugin.parameter_channels.empty()) throw std::invalid_argument("animated DataMathObject parameters not implemented");
    for(auto option:{"IsRemote","IsOther","UseConvTable"})
        if(number(plugin,option)) throw std::invalid_argument("unsupported DataMathObject option: "+std::string(option));
    // onFunctionInit 10001960 converts a legacy "operation" (<18) into the
    // split OperType/*Oper selectors; only the split form is present here.
    if(number(plugin,"operation",18)!=18) throw std::invalid_argument("DataMathObject legacy operation index not reconstructed");
    operation_.type=unsigned(number(plugin,"OperType"));
    operation_.float_op=unsigned(number(plugin,"FltOper"));
    operation_.int_op=unsigned(number(plugin,"IntOper"));
    operation_.swap=number(plugin,"operOrder")!=0;
    operation_.digits=unsigned(number(plugin,"NOFDigits",3));
    if(operation_.digits>8) throw std::invalid_argument("invalid DataMathObject decimal places");
    if((operation_.type==0 && operation_.float_op>4) || (operation_.type==1 && operation_.int_op>3) || operation_.type>1)
        throw std::invalid_argument("DataMathObject operation not reconstructed");
    arg2_=string(plugin,"arg2");
    result_=string(plugin,"result");
    arg2_global_=number(plugin,"arg2Scope")!=0;
    result_global_=number(plugin,"resScope")!=0;
    const auto field=string(plugin,"FieldName");
    if(field.empty()) throw std::invalid_argument("DataMathObject requires a FieldName");
    handler_.set_notify_on_change(number(plugin,"ValChangeNotify")!=0);
    handler_.bind(scope,field);
    handler_.refresh();
}
void DataMathObjectBinding::update(std::string_view data) {
    // onDataChange 100016C0.
    if(lock_) return;
    const char lead=arg2_.empty()?'\0':arg2_.front();
    const bool literal=lead=='\0' || lead=='-' || lead=='+' || std::isdigit(static_cast<unsigned char>(lead));
    Structure* parent=nullptr;
    if(!result_global_ || (!literal && !arg2_global_)) {
        const auto* field=handler_.field();
        if(!field) return;
        parent=field->parent();
        if(!parent || !parent->parent()) return; // empty parent full path
    }
    std::string second=arg2_;
    if(!literal) {
        auto* source=dynamic_cast<Value*>(arg2_global_?pool_.get_field(arg2_):parent->get_field(arg2_));
        if(!source) return;
        second=source->get();
    }
    const auto text=calculate(operation_,std::string(data),second);
    auto* result=dynamic_cast<Value*>(result_global_?pool_.get_field(result_):parent->get_field(result_));
    if(!result) return;
    lock_=true;
    try {result->set(text);} catch(...) {lock_=false;throw;}
    lock_=false;
}
}
