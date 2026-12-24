#include "videlicet/datapool.hpp"
#include <iterator>
#include <stdexcept>
#include <charconv>
#include <limits>

namespace videlicet::datapool {
Structure::~Structure() {
    // Retained children can outlive their former pool. Never leave them with
    // a dangling parent pointer after the structure releases its ownership.
    for(auto& [name,field]:fields_) field->parent_=nullptr;
}
std::shared_ptr<Field> Structure::retain_field(Field& field) const {
    const auto found=fields_.find(field.name());
    if(found==fields_.end() || found->second.get()!=&field)
        throw std::invalid_argument("cannot retain a field outside its owning structure");
    return found->second;
}
std::shared_ptr<Field> Structure::take(Field& field) {
    auto found=fields_.find(field.name());
    if(found==fields_.end() || found->second.get()!=&field) return {};
    auto owned=std::move(found->second);fields_.erase(found);
    owned->parent_=nullptr;return owned;
}
void Structure::register_value_handler(std::string_view path,const std::shared_ptr<Handler>& handler) {
    if(!handler || path.empty()) throw std::invalid_argument("invalid DataPool path binding");
    auto resolved=get_field(path);
    auto target=dynamic_cast<Value*>(resolved);
    if(resolved && !target) throw std::invalid_argument("value handler cannot bind to DataPool node");
    auto old=handler->field;
    if(old && old==target) return; // unlike direct IDataHandler field rebind
    std::shared_ptr<Field> displaced;
    if(old) {
        old->unregister_handler(handler);
        if(!old->handler_count() && old->parent()) displaced=old->parent()->take(*old);
    }
    if(!target) {
        if(displaced) {
            // 1000DEE0 reuses an unobserved field, even when a producer retains
            // it. Preserve identity, value and links rather than cloning it.
            displaced->name_=std::string(path);
            target=static_cast<Value*>(&add_owned(std::move(displaced)));
        } else target=static_cast<Value*>(&add(std::make_unique<Value>(std::string(path))));
    }
    target->register_handler(handler);
}
void Structure::unregister_value_handler(const std::shared_ptr<Handler>& handler) {
    if(!handler || !handler->field) return;
    auto value=handler->field;
    value->unregister_handler(handler);
    if(!value->handler_count() && value->parent()) {
        auto removed=value->parent()->take(*value);
    }
}
void Structure::set_factory(FieldFactory factory) {
    factory_=std::move(factory);
    for(auto& [name,field]:fields_)
        if(auto node=dynamic_cast<Structure*>(field.get())) node->set_factory(factory_);
}
Field& Structure::add(std::unique_ptr<Field> field) {
    return add_owned(std::shared_ptr<Field>(std::move(field)));
}
Field& Structure::add_owned(std::shared_ptr<Field> field) {
    if(!field || field->parent()) throw std::invalid_argument("invalid owned DataPool field");
    const auto name=field->name();
    if(fields_.contains(name)) throw std::invalid_argument("duplicate DataPool field");
    if(factory_) if(auto node=dynamic_cast<Structure*>(field.get())) node->set_factory(factory_);
    auto [it,inserted]=fields_.emplace(name,std::move(field));
    it->second->parent_=this;
    return *it->second;
}
Field* Structure::by_index(int index) const {
    if(index<0) throw std::invalid_argument("negative DataPool field index");
    if(static_cast<std::size_t>(index)>=fields_.size()) return nullptr;
    return std::next(fields_.begin(),index)->second.get();
}
bool Structure::copy_from(Field& field,int,int,int) {
    auto source=dynamic_cast<Structure*>(&field);
    if(!source || dynamic_cast<ObjectArray*>(source)) return false;
    const auto count=std::min(size(),source->size());
    for(std::size_t i=0;i<count;++i) {
        auto target=by_index(static_cast<int>(i));
        auto value=source->get_field(target->name());
        if(!value) return false;
        target->copy_from(*value); // Original ignores child copy return values.
    }
    return true;
}
Field* Structure::get_field(std::string_view path,int index) {
    if(path.size()>=512 || path.find('\0')!=path.npos)
        throw std::invalid_argument("invalid DataPool path length or NUL");
    // 100163A0 splits only the first delimiter, in-place. Slash is split
    // before colon, and '[' is removed from the local name after that.
    const auto slash=path.find('/');
    auto head=path.substr(0,slash);
    const auto tail=slash==path.npos?std::string_view{}:path.substr(slash+1);
    const auto colon=head.find(':');
    const bool typed=colon!=head.npos;
    const auto type=typed?head.substr(0,colon):std::string_view{};
    if(typed) head.remove_prefix(colon+1);
    const auto bracket=head.find('[');
    const auto selector=bracket==head.npos?std::string_view{}:head.substr(bracket+1);
    head=head.substr(0,bracket);
    // Original declaration: DataHashTable:tableName:ObjectType.
    std::string hash_type;
    if(type=="DataHashTable") {
        const auto separator=head.find(':');
        if(separator==head.npos) return nullptr;
        hash_type="DataHashTable:"+std::string(head.substr(separator+1));
        head=head.substr(0,separator);
    }
    if(head.starts_with('*')) throw std::invalid_argument("DataPool wildcard enumeration not implemented");
    if(head.starts_with("..") && parent()) {
        if(slash==path.npos) throw std::invalid_argument("DataPool parent path requires suffix");
        return parent()->get_field(tail,index);
    }
    auto found=fields_.find(head);
    Field* field=found==fields_.end()?nullptr:found->second.get();
    if(!field && typed) {
        if(type=="string") field=&add(std::make_unique<Value>(std::string(head)));
        else if(type=="node") field=&add(std::make_unique<Structure>(std::string(head)));
        else if(factory_) {
            auto created=factory_(hash_type.empty()?type:std::string_view(hash_type),std::string(head));
            if(created) field=&add(std::move(created));
        } else throw std::invalid_argument("DataPool object schema/type not implemented: "+std::string(type));
    }
    if(!field) return nullptr;
    if(typed) {
        if(auto value=dynamic_cast<Value*>(field);value && !dummy_handlers_.contains(value)) {
            // Original installs a DUMMY DataHandler. Its base callback is a
            // no-op; its ctor leaves the notify member undefined. Use false.
            auto dummy=std::make_shared<Handler>([](const Value&,Notification){},false);
            dummy_handlers_.emplace(value,dummy);
            value->register_handler(dummy);
        }
    }
    if(auto table=dynamic_cast<HashTable*>(field)) {
        if(bracket==path.npos) return table;
        auto key=selector.substr(0,selector.find(']'));
        if(key.find(',')!=key.npos)
            throw std::invalid_argument("DataPool hash multi-key routing not implemented");
        // 10016410 strips leading SP/TAB/LF/CR, trailing SP/TAB only.
        while(!key.empty() && (key.front()==' ' || key.front()=='\t' || key.front()=='\n' || key.front()=='\r')) key.remove_prefix(1);
        while(!key.empty() && (key.back()==' ' || key.back()=='\t')) key.remove_suffix(1);
        // DataHashTable is non-creating; PDataHashTable overrides selection.
        auto object=table->select_object(key);
        return object && slash!=path.npos?object->get_field(tail,index):object;
    }
    if(slash!=path.npos) {
        if(auto node=dynamic_cast<Structure*>(field)) {
            int selected=0;
            if(bracket!=std::string_view::npos) {
                auto [end,error]=std::from_chars(selector.data(),selector.data()+selector.size(),selected);
                if(error!=std::errc{} || (end!=selector.data()+selector.size() && *end!=']' && *end!=',' && *end!='-'))
                    throw std::invalid_argument("unsupported DataPool array selector");
            }
            return node->get_field(tail,selected);
        }
        // Original returns a non-node even when a suffix remains.
    }
    return field;
}
bool Structure::add_link(std::string_view from,std::string_view to) {
    auto source=dynamic_cast<Value*>(get_field(from));
    auto target=dynamic_cast<Value*>(get_field(to));
    if(!source || !target) return false;
    source->add_target(*target);return true;
}
bool Structure::remove_link(std::string_view to) {
    auto target=dynamic_cast<Value*>(get_field(to));
    if(!target) return false;
    target->remove_source();return true;
}
void ObjectArray::set_size(int count) {
    if(count<0) throw std::invalid_argument("negative DataPool object array size");
    // 10012940 grows only, naming objects Type-#index.
    while(elements_.size()<static_cast<std::size_t>(count)) {
        auto object=element_factory_(type_+"-#"+std::to_string(elements_.size()));
        if(!object) throw std::runtime_error("DataPool array factory failed");
        if(factory_) object->set_factory(factory_);
        object->parent_=this;
        elements_.push_back(std::move(object));
    }
}
void ObjectArray::unregister_value_handler(const std::shared_ptr<Handler>& handler) {
    // Same original implementation as DataObject::unregisterHandler.
    if(handler && handler->field) handler->field->unregister_handler(handler);
}
bool ObjectArray::copy_from(Field&,int,int,int) {
    throw std::invalid_argument("DataPool array copy not implemented");
}
void ObjectArray::set_factory(FieldFactory factory) {
    Structure::set_factory(std::move(factory));
    for(auto& element:elements_) element->set_factory(factory_);
}
Structure* ObjectArray::element(int index) const {
    return index<0 || static_cast<std::size_t>(index)>=elements_.size()?nullptr:elements_[index].get();
}
Field* ObjectArray::get_field(std::string_view path,int index) {
    auto object=element(index);
    return object?object->get_field(path,index):nullptr;
}
Structure* HashTable::object(std::string_view key) const {
    const auto found=keys_.find(key);
    return found==keys_.end()?nullptr:found->second;
}
Field* HashTable::get_field(std::string_view,int) {
    // DataArray::getField calls virtual getObject(int); the original hash
    // iteration order is not its backing array's insertion order.
    throw std::invalid_argument("DataPool hash numeric enumeration not implemented");
}
Structure& HashTable::new_object(std::string key) {
    if(key.find('\0')!=key.npos) throw std::invalid_argument("NUL in DataPool hash key");
    if(auto existing=object(key)) return *existing;
    if(element_count()>=static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw std::length_error("DataPool hash table too large");
    const auto next=static_cast<int>(element_count());
    set_size(next+1);
    auto created=element(next);
    keys_.emplace(std::move(key),created);
    return *created;
}
}
