#pragma once
#include "videlicet/datapool.hpp"

namespace videlicet::datapool {
// DataNode DATA command path: scalar strings, structures/objects and keyed
// table rows. Returns scalar writes, not a Viz protocol response.
// Numeric array/range assignment and node links are not implemented here.
std::size_t execute_data(Structure& pool,std::string_view payload);
// Tokenizer 10016620: next token up to an unprotected delimiter (brace depth
// and double-double-quote state protect it); the rest when none is found.
std::string_view split_data_token(std::string_view& rest,char delimiter);
}
