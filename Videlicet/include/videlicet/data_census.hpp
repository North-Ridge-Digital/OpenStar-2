#pragma once
#include <filesystem>

namespace videlicet::datapool {
// Loads every scene under root into a serve-equivalent LocalDataSession and
// prints the function plugins it cannot bind, by scene coverage.
int data_census(const std::filesystem::path& root,const std::filesystem::path& pool,
                const std::filesystem::path& schema_directory={});
}
