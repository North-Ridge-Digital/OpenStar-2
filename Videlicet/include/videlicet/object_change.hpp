#pragma once
#include <cstdint>
#include <stdexcept>

namespace videlicet::runtime {
// OBJECTBASE +2C change state and +4 parent link, not the global object registry.
// Parents are borrowed and must outlive children. Stable identity is required.
class ObjectChange {
public:
    explicit ObjectChange(ObjectChange* parent=nullptr):parent_(parent) {}
    ObjectChange(const ObjectChange&)=delete;
    ObjectChange& operator=(const ObjectChange&)=delete;
    std::uint32_t value() const {return value_;}
    ObjectChange* parent() const {return parent_;}
    void set_parent(ObjectChange* parent) {
        // Diagnostic graph validation, not an original cycle-breaking rule.
        for(auto* ancestor=parent;ancestor;ancestor=ancestor->parent_)
            if(ancestor==this) throw std::invalid_argument("cyclic object change parent");
        parent_=parent;
    }
    void assign(std::uint32_t value) {value_=value;} // 5E5790: local assignment.
    void changed_local() {++value_;} // 601DD0: no parent traversal.
    void changed() { // 5E1F90: self first, then each parent. Unsigned wrap matches ADD.
        for(auto* object=this;object;object=object->parent_) ++object->value_;
    }
private:
    ObjectChange* parent_=nullptr;
    std::uint32_t value_=0; // 5E22E0 constructor.
};
}
