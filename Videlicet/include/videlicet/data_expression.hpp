#pragma once
#include "videlicet/datapool.hpp"
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace videlicet::datapool {
// DataPoolLib DataExpression (parse 10004350, evaluate 10004880,
// executeExtended 10004B10): `$(...)` substitution against the host field's
// parent scope, then ';'-separated statements run on the scene DataPool.
// See docs/DATA_EXPRESSION.md. Viz-command ("0 "), COPY ("C "), LINK ("L ")
// and "==0 " statements and engine macros throw: they are not reconstructed.
class DataExpression {
public:
    // host: the handler's bound field (may be null); pool: the scene DataPool.
    // As in the original, scope and captured names are fixed at parse time.
    void parse(std::string_view text,const Field* host,Structure& pool);
    std::string evaluate(int item) const;
    // Runs evaluate(item) on pool; returns scalar writes.
    std::size_t execute(Structure& pool,int item) const;
    std::size_t segment_count() const {return segments_.size();}
private:
    enum class Kind {variable=0,literal=1,index=2,full_path=4};
    struct Segment {
        Kind kind=Kind::literal;
        std::string text;             // literal text, or the variable name
        Structure* scope=nullptr;     // lookup scope / $(PARENT) node
        int element=-1;               // explicit [n] selector, -1 when absent
        mutable std::shared_ptr<Field> field; // DataBaseType::ref'd resolution
    };
    std::vector<Segment> segments_;
    std::optional<std::string> variable(const Segment&,int item) const;
};
// DataField::getFullPath 100110B0: '/'-joined names below the pool root,
// with DataArray ancestors rendered as name[index].
std::string full_path(const Field& field);
}
