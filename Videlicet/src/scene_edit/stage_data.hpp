#pragma once
// The data commands of the Stage editor: `<scene>*STAGE*ANIMATION GET_DIRECTOR_DATA | GET_OBJECT_DATA | GET_OBJECT_CHILD_DATA | OPEN_TREE | CLOSE_TREE | OPEN_ABOVE |
// OPEN_OBJECT_AND_ABOVE | SEARCH_KEYFRAME | GET_SEARCH_RESULT` and the other document-only commands of AN_STAGE::command 0045D8F0, the system numbers (`#n`) the data strings
// hand out for directors, channels and keys, and the routing of a `#n` location back to the object it names (docs/ARTIST_ANIMATION.md "Stage data commands").
#include "ops.hpp"

namespace videlicet::scene_edit {

// Run time state of the stage commands: not saved, not part of the undo state (like the engine's system numbers, the AN_BASE::open flags, the found key list)
struct StageRuntime;
StageRuntime& stage_runtime(SceneEditor::Impl& m);

// AN_STAGE::command below `ANIMATION` (`<scene>*STAGE*ANIMATION <verb> ...`)
std::string stage_animation_command(SceneEditor::Impl& m, const std::string& verb, const Record& args);

// The other stage level commands this module reconstructs (everything but DURATION*, DIRECTOR*, ADD, which stage_ops.cpp keeps). `handled` is false when the command
// is none of them.
std::string stage_global_command(SceneEditor::Impl& m, const std::string& part, const std::string& verb, const Record& args, bool& handled);

// True when `token` is `#<n>` and n is a stage object number handed out so far (the Stage editor names the objects of an UNDOREDO REMEMBER_START like that)
bool is_stage_number(SceneEditor::Impl& m, const std::string& token);
// (type name, location) of the stage object `#n` as UNDOREDO UNDO / REDO answer it ("{ AN_KEY_FLOAT #500019 } "; the Stage editor refreshes on the AN_ types, undo_functions.itk)
std::optional<std::pair<std::string, std::string>> describe_stage_object(SceneEditor::Impl& m, const std::string& token);

// A location that starts with `#n` where n is a stage object number (director, action, channel, key ...): the command is routed to the location the number stands for.
// nullopt when n is not a stage object number (the caller then treats it as a container number).
std::optional<std::string> stage_number_command(SceneEditor::Impl& m, const std::string& head, const Record& location, std::size_t at, const std::string& verb, const Record& args);

// AN_DIRECTOR::command 0043BEA0 verbs on a director that stage_ops.cpp does not know (MOVE, SCALE, SET_LENGTH, GET_TIMELINE, START_TIME, END_TIME, DATA, DIRECTION ...);
// `handled` is false when the verb is none of them. `location`/`at` point at the fields below the director.
std::string director_extra_command(SceneEditor::Impl& m, doc::DirectorDoc& d, const Record& location, std::size_t at, const std::string& verb, const Record& args, bool& handled);

// the commands handed to command_cb since the last call (SceneEditor::take_engine_commands)
std::vector<std::string>& stage_engine_commands(SceneEditor::Impl& m);
// convert_stops_to_pauses / stop_to_pause_time of the stage (false / 1.0 while no command set them)
std::pair<bool, double> stage_stop_conversion(const SceneEditor::Impl& m);

// AN_STAGE::get_director_for_name 0045CAF0: "" is the first director, "#n" the director with that system number, anything else the name (nullptr: none)
doc::DirectorDoc* stage_find_director(SceneEditor::Impl& m, const std::string& text);
// The system number (`#n`) the stage data strings give the director with that name (DIRECTOR_DATA GET, GET_DIRECTOR_DATA, DIRECTOR_NAME_EXISTS)
std::uint32_t stage_director_number(SceneEditor::Impl& m, const std::string& name);

// The system number of the index-th (0 based) key of the director's event channel
std::uint32_t stage_event_key_number(SceneEditor::Impl& m, const std::string& director, std::size_t index);

// AN_DIRECTOR::get_start / get_end 004360A0 / 00436530 of the director with that name (the stage's own START_TIME / END_TIME are the min / max of them)
double director_start(SceneEditor::Impl& m, const std::string& name);
double director_end(SceneEditor::Impl& m, const std::string& name);

}  // namespace videlicet::scene_edit
