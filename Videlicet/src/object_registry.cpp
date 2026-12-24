#include "videlicet/object_registry.hpp"
#include <algorithm>
#include <limits>
#include <stdexcept>
namespace videlicet::runtime {
namespace {
// Native pointer allocation uses signed 32-bit byte sizes. Reject overflow.
constexpr std::int32_t limit=std::numeric_limits<std::int32_t>::max()/4;
void extent(std::int64_t value) {if(value<2 || value>limit)throw std::length_error("object ID table extent unsupported");}
}
ObjectRegistry::ObjectRegistry(std::int32_t capacity) {extent(capacity);capacity_=std::size_t(capacity);}
void ObjectRegistry::set_slot(std::size_t index,void* value) {
    if(index>=slots_.size()) {
        if(!value) return; // Already empty.
        slots_.resize(std::min(capacity_,std::max(index+1,slots_.size()*2)),nullptr);
    }
    slots_[index]=value;
}
void ObjectRegistry::ensure_index(std::int32_t id) {
    if(id<0 || id>=limit)throw std::out_of_range("object ID outside allocation range");
    if(std::size_t(id)>=capacity_) {
        // Native: float(n+1), multiply by double 1.5, truncate to signed int.
        const auto grown=std::max<std::int64_t>(id+1,std::int64_t(double(float(id+1))*1.5));
        extent(grown);capacity_=std::size_t(grown);
    }
    allocated_=std::max(allocated_,id+1);
}
std::int32_t ObjectRegistry::insert(void* object) {
    if(!object)throw std::invalid_argument("cannot register a null object");
    std::lock_guard lock(mutex_);
    auto seek=seek_,last=last_seek_,maximum=maximum_;
    const auto capacity=std::int32_t(capacity_);std::int32_t id=-1;
    for(std::int64_t attempts=0;attempts<=capacity;++attempts) {
        seek%=capacity;if(seek==0)seek=1;
        if(!slot(seek)) {id=seek;last=seek++;break;}
        if(seek+1==last) {id=capacity;last=maximum;seek=maximum+1;break;}
        ++seek;
    }
    // Certain pathological fully occupied/last-seek states loop forever in the
    // original. Diagnose them instead of inventing a different allocation rule.
    if(id<0)throw std::runtime_error("native object ID search cannot progress");
    maximum=std::max(maximum,seek);
    ensure_index(id);set_slot(std::size_t(id),object);seek_=seek;last_seek_=last;maximum_=maximum;return id;
}
bool ObjectRegistry::erase(std::int32_t id,const void* expected) {
    std::lock_guard lock(mutex_);
    if(id<0 || std::size_t(id)>=capacity_ || !expected || slot(std::size_t(id))!=expected)return false;
    set_slot(std::size_t(id),nullptr);return true;
}
void* ObjectRegistry::find(std::int32_t id) const {
    std::lock_guard lock(mutex_);return id>=0 && std::size_t(id)<capacity_?slot(std::size_t(id)):nullptr;
}
void ObjectRegistry::reserve_free(std::int32_t count) {
    if(count<0)throw std::invalid_argument("negative object slot reserve");
    std::lock_guard lock(mutex_);
    std::int32_t free=0;
    for(std::size_t i=1;i<capacity_;++i)if(!slot(i) && ++free>=count)return;
    const auto size=std::int64_t(capacity_)+count-free;extent(size);capacity_=std::size_t(size);
}
std::int32_t ObjectRegistry::adopt_saved_id(std::int32_t id,std::int32_t saved_id,const void* expected) {
    std::lock_guard lock(mutex_);
    if(id<0 || std::size_t(id)>=capacity_ || !expected || slot(std::size_t(id))!=expected)
        throw std::invalid_argument("saved-ID remap requires the registered owner");
    ensure_index(saved_id);
    if(slot(std::size_t(saved_id)))return id;
    set_slot(std::size_t(saved_id),slot(std::size_t(id)));set_slot(std::size_t(id),nullptr);
    if(maximum_==id+1)--maximum_;
    return saved_id;
}
ObjectRegistry::State ObjectRegistry::state() const {
    std::lock_guard lock(mutex_);return {std::int32_t(capacity_),allocated_,maximum_,seek_,last_seek_};
}
}
