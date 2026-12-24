#pragma once
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// ControlObject.evp (ControlObject.pdb): the redirector's command input path.
// See docs/CONTROL_OBJECT.md. Only the evidenced core is reconstructed; the
// entry/map/remap tables (`entries`, `map`, `remap`) and the ON/FOCUS/HIT/WITH
// commands that resolve through them are not, and throw when reached.
namespace videlicet::runtime::control {

// command::parse 100014D0: the first space-separated word is the command; the
// rest is everything after the run of spaces that follows it.
struct ParsedCommand {std::string word,rest;};
ParsedCommand parse_command_text(std::string_view text);

// redirector::eval_cmd_and_set_result 10014370 outcome for one command.
struct ControlObjectEvaluation {
    bool result_set=false; // false: the result string stays empty
    std::string result;
    std::string error;
};
using ControlObjectEvaluator=std::function<ControlObjectEvaluation(const ParsedCommand&)>;

// Per-instance state of one ControlObject (control_object, 0xE8 bytes).
struct ControlObjectState {
    // PLUGIN_DISPATCHER_CALLBACK 10019A30, message 0xBF509A0 (ControlAction
    // method 1 via do_control_action 10002510): text deferred until the next `in`.
    std::vector<std::string> deferred;
    // "FIRST <id> " / "MORE <id> " / "LAST <id> " command chunking (command_in 10015B80).
    std::map<std::string,std::string> command_buffers;
    // Result chunks not yet delivered (set_result 100141A0): front is the newest.
    std::deque<std::string> result_chunks;
    // The plugin parameters the callbacks write (set_result_and_pending_parameters 10009B30).
    std::string result,error;
    int pending_result_chunks=0;
    // The saved `entries` or `map` text holds at least one entry line (set_entry_map 100134E0 / parse_line
    // 100096F0; see control_object_entry_count: comment-only text, the editor default, holds none).
    bool has_entries=false;
    bool remap=false;
    // A ControlDPObject (binding::bind 100034D0 -> generic_binding_base::add_entry 1001A9E0) sits on this
    // container or below it. Its bind registers an automatic entry with every parent ControlObject, and LIST
    // writes manual and automatic entries (redirector_base::list 1000CF80), so the listing is not empty.
    bool bound_controls=false;
};

// set_entry_map 100134E0 applied to the `entries` / `map` parameter text: the number of lines that become
// table entries. Only lines ended by a newline are read (a last line without one is dropped); parse_line 100096F0
// ignores empty lines and lines starting with '#', and keeps a line only when it has two ':' with a
// non-empty location between them (key:location:rest).
std::size_t control_object_entry_count(std::string_view text);

// Message 0xBF509A0.
void control_object_defer(ControlObjectState& state,std::string_view text);
// PLUGIN_CHANGED_CALLBACK 10015DD0 for the `in` parameter -> command_in 10015B80.
// Sets state.result/error/pending_result_chunks through the evaluator; log
// receives the original's clog lines ("Unrecognized command: ...", result chunks discarded).
void control_object_input(ControlObjectState& state,std::string_view text,
                          const ControlObjectEvaluator& evaluator,const std::function<void(const std::string&)>& log);
// PLUGIN_EXEC_ACTION 10019920 case 3 -> get_next_result_chunk 100122D0.
void control_object_next_result_chunk(ControlObjectState& state);
// The evaluator for a ControlObject whose entry tables are empty. LIST answers
// the empty listing; every other command that resolves through entries throws.
ControlObjectEvaluator control_object_default_evaluator(const ControlObjectState& state,
                                                        const std::function<void(const std::string&)>& log);

// ControlAction do_control_action 10002510 / find_parent_controlobject 10001290:
// starting at the ControlAction's own container and walking up, the nearest
// container that has a ControlObject plugin.
std::optional<std::size_t> find_parent_control_object(const std::vector<std::optional<std::size_t>>& parents,
                                                      std::size_t container,
                                                      const std::function<bool(std::size_t)>& has_control_object);
} // namespace videlicet::runtime::control
