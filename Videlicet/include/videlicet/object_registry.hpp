#pragma once
#include <cstdint>
#include <mutex>
#include <vector>
namespace videlicet::runtime {
// OBJECTBASE::all identity table, shared by an engine, not a scene-local index.
// Non-owning: registered objects must unregister before destruction. Returned
// pointers are borrowed; callers retain ownership across concurrent operations.
class ObjectRegistry {
public:
    struct State {
        std::int32_t capacity,allocated,maximum,seek,last_seek;
        bool operator==(const State&) const=default;
    };
    // Native static initializer uses 500000; smaller capacities aid diagnostics.
    explicit ObjectRegistry(std::int32_t capacity=500000);
    std::int32_t insert(void* object);
    bool erase(std::int32_t id,const void* expected);
    void* find(std::int32_t id) const;
    void reserve_free(std::int32_t count);
    // OBJECTBASE::Load: an occupied saved ID leaves the original ID unchanged.
    // Unlike constructor allocation, this low-level path can adopt ID zero.
    std::int32_t adopt_saved_id(std::int32_t id,std::int32_t saved_id,const void* expected);
    State state() const;
private:
    void ensure_index(std::int32_t id);
    // The native table is capacity_ slots long (500000 by default), but almost
    // all of it is empty. slots_ holds only the touched prefix; every index at
    // or past slots_.size() (and below capacity_) is an empty slot. Semantics
    // are those of a full zero-filled table without allocating 4 MB per registry.
    void* slot(std::size_t index) const {return index<slots_.size()?slots_[index]:nullptr;}
    void set_slot(std::size_t index,void* value);
    mutable std::mutex mutex_;
    std::vector<void*> slots_;
    std::size_t capacity_=0;
    std::int32_t allocated_=0,maximum_=1,seek_=0,last_seek_=0;
};
}
