#pragma once
#include <filesystem>
#include <span>
#include <string_view>

namespace videlicet::census {
// One row per function plugin that appears in the SD corpus. `engine_inert`
// means the original plugin's engine callbacks (per-field, changed, command,
// save, dispatcher) are empty or designer-only, so there is nothing for a
// reconstruction to execute; it is not a claim that Videlicet implements it.
enum class Status {implemented,partial,engine_inert,unhandled};
struct PluginStatus {
    std::string_view name;
    Status status;
    std::string_view where;    // implementing subsystem, or the missing dependency
    std::string_view evidence; // addresses / documents backing the status
};
std::span<const PluginStatus> plugin_statuses();
const PluginStatus* find_plugin_status(std::string_view name);
std::string_view status_name(Status status);

// Loads every scene under `root`, counts function-plugin instances and scenes
// by name, and prints one table: coverage, status, subsystem, evidence, then
// totals per status and any corpus plugin missing from the table.
int plugin_census(const std::filesystem::path& root);
}
