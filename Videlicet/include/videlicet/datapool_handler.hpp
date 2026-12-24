#pragma once
#include "videlicet/datapool.hpp"

namespace videlicet::datapool {
class PoolRegistry;
class ConversionTables;
// IDataHandlerImpl value callbacks and expression binding.
// Node/type-change callbacks remain separate work.
class HandlerBridge {
public:
    using ScalarCallback=std::function<void(std::string_view,std::string_view)>;
    using ArrayCallback=std::function<void(std::string_view,std::span<const std::string>,int,int)>;
    HandlerBridge(ScalarCallback scalar,ArrayCallback array,bool notify_on_change);
    ~HandlerBridge();
    HandlerBridge(const HandlerBridge&)=delete;
    HandlerBridge& operator=(const HandlerBridge&)=delete;
    void bind(Value& field);
    // DataStructure::registerHandler value lane (no expression/offset parsing).
    void bind(Structure& scope,std::string_view path);
    bool bind_expression(PoolRegistry& pools,int scene_id,std::string_view expression,Structure* scope=nullptr);
    int offset() const;
    void detach();
    void refresh();
    void set_notify_on_change(bool enabled);
    void set_conversion_tables(std::shared_ptr<const ConversionTables> tables);
    void set_conversion_table_name(std::string_view name);
    void set_use_conversion_table(bool enabled);
    const Value* field() const;
private:
    struct State;
    std::shared_ptr<State> state_;
};
}
