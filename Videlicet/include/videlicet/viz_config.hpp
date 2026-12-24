#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace videlicet::runtime {
// <config_directory>\VIZ.cfg; reference installs keep it beside the data pool
// (<viz>\VIZ.cfg, pool <viz>\data). First "key = value" entry, trimmed.
std::optional<std::string> viz_cfg_value(const std::filesystem::path& config_directory,std::string_view key);
// The same inside `SECTION <section>` of the file: the first "key = value" entry between that header and the next one.
std::optional<std::string> viz_cfg_section_value(const std::filesystem::path& config_directory,std::string_view section,std::string_view key);
// CONFIGURATION_DATA::command 00566C00: FONT_CODE GET token for a stored
// font_code (0 DEFAULT ... 5 UTF_8). Invalid stored values have no token.
std::optional<std::string> font_code_token(std::string_view stored);
bool valid_font_code_token(std::string_view token);
}
