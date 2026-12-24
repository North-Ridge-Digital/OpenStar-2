#pragma once
#include "videlicet/datapool_handler.hpp"
#include "videlicet/datapool_range.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/director_trigger.hpp"
#include "videlicet/convert_case.hpp"
#include <memory>
namespace videlicet::datapool {
// Local numeric lanes and recovered DataParameter string-function callbacks.
class DataDriverBinding {
public:
    DataDriverBinding(runtime::Instance&,std::size_t,Structure&,runtime::DirectorTriggerDispatch={},std::shared_ptr<runtime::ConvertCaseContext> case_context={});
    void per_frame();
    // FUNCTION SET reached this plugin's parameter. DataKeyFrame::onParamChange 10001340 (params
    // 11..15 = dataMin, dataMax, valMin, valMax, clampData) re-runs vizDataHandler::setRanges from
    // the live parameter values and refreshes the field. Other plugins/parameters: no callback here.
    void param_changed(const std::string& parameter);
private:
    runtime::Instance& instance_;
    std::size_t plugin_,owner_;
    std::size_t function_target_=0;
    std::unique_ptr<runtime::DirectorTrigger> director_trigger_;
    std::shared_ptr<runtime::ConvertCaseContext> case_context_;
    std::string kind_,parameter_,key_,prefix_,suffix_;
    std::string zero_text_="-";
    unsigned negative_=0,decimal_places_=0;
    char decimal_separator_='.',thousand_separator_=',';
    bool replace_zero_=false,force_fraction_=false,group_thousands_=false;
    ScalarRange range_{0,100,0,100,false};
    // DataPosition "separate": vizDataHandler range slots 0/1/2 (X/Y/Z).
    std::vector<ScalarRange> axis_ranges_;
    unsigned mode_=0;
    bool virgin_=true;
    bool incremental_=false,has_value_=true;
    std::int32_t previous_int_=0;
    float previous_float_=0;
    Value* field_=nullptr;
    HandlerBridge handler_;
    void update(std::string_view);
};
}
