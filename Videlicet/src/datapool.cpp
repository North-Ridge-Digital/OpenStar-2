#include "videlicet/datapool.hpp"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace videlicet::datapool {
Value::~Value() {
    remove_source();remove_all_targets();
    for(auto& h:handlers_) if(h->field==this) h->field=nullptr;
}
bool Value::copy_from(Field& field,int source_first,int target_first,int count) {
    auto source=dynamic_cast<Value*>(&field);
    if(!source) return false;
    if(source_first<0 || target_first<0 || count< -1)
        throw std::invalid_argument("invalid DataPool copy range");
    auto length=std::min(size(),source->size());
    if(count>=0) length=std::min(length,static_cast<std::size_t>(count));
    if(static_cast<std::size_t>(source_first)>source->size() ||
       static_cast<std::size_t>(target_first)>size() ||
       length>source->size()-source_first || length>size()-target_first)
        throw std::out_of_range("DataPool copy range exceeds storage");
    // 1000CCA0 compares even without change-sensitive handlers and copies
    // storage directly, unlike setData: no outgoing link propagation.
    const std::vector<std::string> data(source->values_.begin()+source_first,
                                      source->values_.begin()+source_first+length);
    bool changed=false;
    for(std::size_t i=0;i<length;++i) {
        changed|=values_[target_first+i]!=data[i];
        values_[target_first+i]=data[i];
    }
    initialized_=true;
    fire(changed,target_first,target_first+static_cast<int>(length)-1);
    return true;
}
void Value::add_target(Value& target) {
    if(&target==this || std::find(targets_.begin(),targets_.end(),&target)!=targets_.end()) return;
    // Original has no cycle protection and recurses indefinitely on a write.
    // Reject cyclic topology before detaching any previous valid source.
    for(auto ancestor=this;ancestor;ancestor=ancestor->source_)
        if(ancestor==&target) throw std::invalid_argument("cyclic DataPool link");
    targets_.push_back(&target);
    target.remove_source();
    target.source_=this;
}
void Value::remove_target(Value& target) {
    auto found=std::find(targets_.begin(),targets_.end(),&target);
    if(found==targets_.end()) return;
    targets_.erase(found);
    if(target.source_==this) target.source_=nullptr;
}
void Value::remove_source() {
    if(source_) {auto old=source_;source_=nullptr;old->remove_target(*this);}
}
void Value::remove_all_targets() {
    for(auto target:targets_) if(target->source_==this) target->source_=nullptr;
    targets_.clear();
}
void Value::set_size(int count) {
    if(count<0) throw std::invalid_argument("negative DataValue size");
    if(static_cast<std::size_t>(count)>values_.size()) values_.resize(count);
}
void Value::recount_change_handlers() {
    change_handlers_=std::count_if(handlers_.begin(),handlers_.end(),[](const auto& h){return h->notify_on_change;});
}
void Value::refresh() {
    recount_change_handlers();
    fire(true,0,static_cast<int>(size())-1);
}
void Value::fire(bool changed,int first,int last) {
    if(!initialized_) return;
    const Notification note{changed,values_.size()==1,first,std::max(first,last)};
    // Stable ownership avoids the original iterator invalidation on removal.
    const auto snapshot=handlers_;
    for(const auto& h:snapshot)
        if(std::find(handlers_.begin(),handlers_.end(),h)!=handlers_.end()) h->callback(*this,note);
}
void Value::register_handler(std::shared_ptr<Handler> h) {
    if(!h || !h->callback) throw std::invalid_argument("empty DataPool handler");
    if(h->field && h->field!=this) throw std::invalid_argument("unregister DataPool handler before rebinding");
    if(std::find(handlers_.begin(),handlers_.end(),h)==handlers_.end()) {
        handlers_.push_back(h);
        try {fire(true,0,static_cast<int>(size())-1);}
        catch(...) {
            if(std::find(handlers_.begin(),handlers_.end(),h)!=handlers_.end()) h->field=this;
            recount_change_handlers();throw;
        }
    }
    // Original stores the back-pointer and recounts after the refresh.
    if(std::find(handlers_.begin(),handlers_.end(),h)!=handlers_.end()) h->field=this;
    recount_change_handlers();
}
void Value::unregister_handler(const std::shared_ptr<Handler>& h) {
    auto found=std::find(handlers_.begin(),handlers_.end(),h);
    if(found!=handlers_.end()) {(*found)->field=nullptr;handlers_.erase(found);}
    recount_change_handlers();
}
void Value::set(std::string data,int index) {
    if(index<0) throw std::invalid_argument("negative DataValue index");
    const auto targets=targets_;
    for(auto target:targets)
        if(std::find(targets_.begin(),targets_.end(),target)!=targets_.end()) target->set(data,index);
    if(static_cast<std::size_t>(index)>=values_.size()) return;
    const bool changed=change_handlers_==0 || values_[index]!=data;
    initialized_=true;
    values_[index]=std::move(data);
    fire(changed,index,0);
}
void Value::set(std::span<const std::string> data,int first,int last) {
    if(first<0 || last< -1) throw std::invalid_argument("invalid DataValue range");
    if(data.size()>static_cast<std::size_t>(std::numeric_limits<int>::max()-first))
        throw std::length_error("DataValue input range overflow");
    const auto targets=targets_;
    for(auto target:targets)
        if(std::find(targets_.begin(),targets_.end(),target)!=targets_.end()) target->set(data,first,last);
    if(last==-1) last=first+static_cast<int>(data.size())-1;
    last=std::min(last,static_cast<int>(size())-1);
    if(data.empty() && first<=last) throw std::invalid_argument("empty DataValue range source");
    initialized_=true;
    if(static_cast<std::size_t>(first)>=size()) return;
    bool changed=change_handlers_==0;
    std::size_t source=0;
    for(int i=first;i<=last;++i) {
        if(change_handlers_) changed|=values_[i]!=data[source];
        values_[i]=data[source];
        if(source+1<data.size()) ++source; // repeat final input over explicit range
    }
    fire(changed,first,last);
}
}
