#pragma once
#include "videlicet/data_3d_object.hpp"
#include "videlicet/datapool_handler.hpp"
#include "videlicet/runtime.hpp"
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace videlicet::datapool {
// DataMultiParam.evp (evp+pdb decompile, docs/DATA_MULTI_PARAM.md). One data field is split at
// the Separator character (first character of the string, a space when empty) and each piece,
// trimmed by removeSpaces 10001260, is delivered in order to the parameters named by the Format
// text: whitespace separated words, `GEOMETRY plugin param`, `FUNCTION plugin param`,
// `COMMAND word word`, `POSITION|ROTATION|SCALING|CENTER X|Y|Z|XY|XZ|YZ|XYZ`, `ACTIVE`, `IGNORE`.
// Pieces past the last parameter are dropped; missing pieces leave the remaining parameters alone.
struct MultiParamItem {
    enum class Kind {ignored,geometry,function,position,rotation,scaling,center,active,command};
    Kind kind=Kind::ignored;
    std::string plugin,name;
    unsigned format=6; // getXYZData axes: 0 X, 1 Y, 2 Z, 3 XY, 4 XZ, 5 YZ, 6 XYZ
};
// DataMultiParam::parseFormat 10002620.
std::vector<MultiParamItem> parse_multi_param_format(std::string_view format);
// removeSpaces 10001260: skips leading space/tab/LF/CR, trims trailing space/tab.
std::string multi_param_trim(std::string_view piece);
// onDataChange 10001D80 splitting; `separator` is already the effective character.
std::vector<std::string> multi_param_split(std::string_view data,char separator,std::size_t parameters);

class DataMultiParamBinding {
public:
    // FunctionChanged reports a FUNCTION SET so the target plugin's changed callback can run.
    using FunctionChanged=std::function<void(std::size_t plugin,const std::string& parameter)>;
    DataMultiParamBinding(runtime::Instance&,std::size_t plugin,Structure& scope,ContainerCommand command,FunctionChanged changed);
    const std::vector<std::string>& diagnostics() const {return diagnostics_;}
private:
    runtime::Instance& instance_;
    std::size_t owner_=0;
    char separator_=' ';
    std::vector<MultiParamItem> items_;
    ContainerCommand command_;
    FunctionChanged changed_;
    std::vector<std::string> diagnostics_;
    HandlerBridge handler_;
    void update(std::string_view data);
    void apply(const MultiParamItem&,const std::string& data);
};
}
