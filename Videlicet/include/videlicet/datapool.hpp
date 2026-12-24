#pragma once
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <vector>
#include <map>
#include <string_view>

namespace videlicet::datapool {
class Value;
class Structure;
class Field {
public:
    explicit Field(std::string name):name_(std::move(name)) {}
    virtual ~Field()=default;
    Field(const Field&)=delete;
    Field& operator=(const Field&)=delete;
    const std::string& name() const {return name_;}
    Structure* parent() const {return parent_;}
    virtual bool copy_from(Field&,int=0,int=0,int=-1) {return false;}
private:
    friend class Structure;
    friend class ObjectArray;
    std::string name_;
    Structure* parent_=nullptr;
};
struct Notification {
    bool changed;
    bool scalar;
    int first,last;
};
struct Handler {
    using Callback=std::function<void(const Value&,Notification)>;
    explicit Handler(Callback fn,bool on_change):callback(std::move(fn)),notify_on_change(on_change) {}
    Callback callback;
    bool notify_on_change;
    Value* field=nullptr;
};
// DataValue/DataField string-storage and notification subset of DataPoolLib.
// Structure routing and IDataHandler filtering are separate.
class Value : public Field {
public:
    explicit Value(std::string name):Field(std::move(name)) {}
    ~Value() override;
    Value(const Value&)=delete;
    Value& operator=(const Value&)=delete;
    const std::string& get(std::size_t index=0) const {return values_.at(index);}
    std::size_t size() const {return values_.size();}
    bool initialized() const {return initialized_;}
    void set_size(int count); // original grows but does not shrink
    void set(std::string data,int index=0);
    void set(std::span<const std::string> data,int first,int last=-1);
    bool copy_from(Field& source,int source_first=0,int target_first=0,int count=-1) override;
    void register_handler(std::shared_ptr<Handler> handler);
    void unregister_handler(const std::shared_ptr<Handler>& handler);
    void recount_change_handlers();
    void refresh();
    std::size_t change_handler_count() const {return change_handlers_;}
    std::size_t handler_count() const {return handlers_.size();}
    void add_target(Value& target);
    void remove_target(Value& target);
    void remove_source();
    void remove_all_targets();
    const Value* link_source() const {return source_;}
    std::size_t target_count() const {return targets_.size();}
private:
    void fire(bool changed,int first,int last);
    std::vector<std::string> values_{" "};
    std::vector<std::shared_ptr<Handler>> handlers_;
    std::size_t change_handlers_=0;
    bool initialized_=false;
    Value* source_=nullptr;
    std::vector<Value*> targets_;
};

// Core DataStructure routing. Custom object schemas, arrays and hash tables
// are distinct types, not silently replaced with plain nodes.
class Structure : public Field {
public:
    using FieldFactory=std::function<std::unique_ptr<Field>(std::string_view,std::string)>;
    explicit Structure(std::string name):Field(std::move(name)) {}
    ~Structure() override;
    virtual void set_factory(FieldFactory factory);
    Field& add(std::unique_ptr<Field> field);
    // Explicit producer ownership, independent of observers and name lookup.
    // The field must currently be a direct child of this structure.
    std::shared_ptr<Field> retain_field(Field& field) const;
    virtual Field* get_field(std::string_view path,int index=0);
    bool copy_from(Field& source,int source_first=0,int target_first=0,int count=-1) override;
    Field* by_index(int index) const;
    std::size_t size() const {return fields_.size();}
    bool add_link(std::string_view source,std::string_view target);
    bool remove_link(std::string_view target);
    virtual void register_value_handler(std::string_view path,const std::shared_ptr<Handler>& handler);
    virtual void unregister_value_handler(const std::shared_ptr<Handler>& handler);
private:
    Field& add_owned(std::shared_ptr<Field> field);
    std::shared_ptr<Field> take(Field& field);
    std::map<std::string,std::shared_ptr<Field>,std::less<>> fields_;
    std::map<Value*,std::shared_ptr<Handler>> dummy_handlers_;
protected:
    FieldFactory factory_;
};
class ObjectArray : public Structure {
public:
    using Factory=std::function<std::unique_ptr<Structure>(std::string)>;
    ObjectArray(std::string name,std::string type,Factory factory)
        :Structure(std::move(name)),type_(std::move(type)),element_factory_(std::move(factory)) {}
    void set_size(int count);
    void set_factory(FieldFactory factory) override;
    void unregister_value_handler(const std::shared_ptr<Handler>& handler) override;
    std::size_t element_count() const {return elements_.size();}
    Structure* element(int index) const;
    const std::string& type_name() const {return type_;}
    Field* get_field(std::string_view path,int index=0) override;
    bool copy_from(Field&,int=0,int=0,int=-1) override;
private:
    std::string type_;
    Factory element_factory_;
    std::vector<std::unique_ptr<Structure>> elements_;
};
// DataHashTable retains DataArray storage but adds non-creating keyed lookup.
class HashTable : public ObjectArray {
public:
    using ObjectArray::ObjectArray;
    Structure* object(std::string_view key) const;
    virtual Structure* select_object(std::string_view key) {return object(key);}
    Structure& new_object(std::string key);
    Field* get_field(std::string_view path,int index=0) override;
    std::size_t key_count() const {return keys_.size();}
private:
    std::map<std::string,Structure*,std::less<>> keys_;
};
// DataTable.evp's PDataHashTable overrides keyed selection with newObject.
class PluginHashTable : public HashTable {
public:
    using HashTable::HashTable;
    Structure* select_object(std::string_view key) override {return &new_object(std::string(key));}
};
}
