// AN_STAGE::command 0045D8F0 and AN_DIRECTOR::command 0043BEA0: directors, their event keys and actions, and the director assignment of containers.
// The objects below the scene that are addressed as `LIGHTn`, `CLIPPERn`, `CAMERAn` are not reconstructed (explicit errors).
//
// Not reconstructed: the playback commands (START, STOP, CONTINUE, SHOW, GOTO ... they change no document member), director SCALE / LENGTH (they rescale every key
// of the stage), the actions' own events, DEVICE, TARGA3200 / CGP_CLIP / AUDIO channels and cameras / lights as director objects.
#include "videlicet/scene_edit.hpp"

#include "anim_ops.hpp"
#include "ops.hpp"
#include "stage_data.hpp"

#include <algorithm>
#include <functional>

namespace videlicet::scene_edit {

using namespace doc;

namespace {

DirectorDoc* find_director(SceneEditor::Impl& m, const std::string& name) {  // AN_STAGE::get_director_for_name
    for (auto& d : m.state.scene.stage.directors)
        if (d.name == name) return &d;
    return nullptr;
}

void for_each_node(std::vector<EditNode>& nodes, const std::function<void(EditNode&)>& fn) {
    for (auto& n : nodes) {
        fn(n);
        for_each_node(n.children, fn);
    }
}

// every object that holds a director reference moves from `from` to `to` (rename, DELETE: AN_DIRECTOR::move_all_objects_to_director 00439FB0)
void retarget_director(SceneEditor::Impl& m, const std::string& from, const std::string& to, bool containers_only = false) {
    for_each_node(m.state.roots, [&](EditNode& n) {
        if (view(n).director && *view(n).director == from) edit(n).director = to;
    });
    if (containers_only) return;  // AN_DIRECTOR::move_all_objects_to_director 00439FB0 walks the actor list (containers) only
    auto& s = m.state.scene;
    for (auto& l : s.lights)
        if (l.director && *l.director == from) l.director = to;
    for (auto& c : s.cameras)
        if (c.director && *c.director == from) c.director = to;
    for (auto& c : s.sound.channels)
        if (c.director && *c.director == from) c.director = to;
    if (s.cgp)
        for (auto& c : s.cgp->channels)
            if (c.director && *c.director == from) c.director = to;
    if (s.targa)
        for (auto& c : s.targa->channels)
            if (c.animation && c.animation->director == from) c.animation->director = to;
}

EditNode* resolve_container(SceneEditor::Impl& m, std::string text) {  // root_get_object_for_location, containers only
    const std::string prefix = "SCENE*" + m.location + "*TREE*";
    if (text.rfind(prefix, 0) == 0) text.erase(0, prefix.size());
    return m.find_by_path(text);
}

std::string trim_copy(const std::string& s) {  // OTC_String::trim
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return {};
    return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}

Table<DirectorDoc> build_director_table() {
    Table<DirectorDoc> t("DIRECTOR", 0x0043BEA0);
    t.add("OFFSET", "GET", 0x0043BEA0, "", "answers the offset as %f", [](SceneEditor::Impl&, DirectorDoc& d, const Record&) { return f6(d.offset); });
    {
        auto& op = t.add("OFFSET", "SET", 0x0043BEA0, "<time>", "sets the director's offset (negative values are refused)", [](SceneEditor::Impl&, DirectorDoc& d, const Record& a) {
            const double v = convert_time(a[0]);
            if (v < 0.0) throw CommandError("OFFSET must not be negativ");
            d.offset = static_cast<float>(v);
            return std::string();
        });
        op.emit = [](const DirectorDoc& d) -> std::optional<std::string> { return exact_float(d.offset); };
    }
    t.add("NAME", "GET", 0x0043BEA0, "", "answers the name", [](SceneEditor::Impl&, DirectorDoc& d, const Record&) { return d.name; });
    t.add("NAME", "SET", 0x0043BEA0, "<name>", "renames the director (not to or from 'Default'); objects that use it follow",
          [](SceneEditor::Impl& m, DirectorDoc& d, const Record& a) {
              if (a.num_fields() != 1) throw CommandError("Location NAME SET needs the name as parameter");
              if (d.name == "Default") throw CommandError("Cannot rename the 'Default' director");
              if (a[0] == "Default") throw CommandError("Cannot rename a director to 'Default'");
              const std::string old = d.name;
              d.name = a[0];
              retarget_director(m, old, d.name);
              return std::string();
          });
    // A5b: the Stage editor's director editor asks `#<director>*DIRECTION GET` (AN_DIRECTOR::get_play_animation_reverse 004403D0: NORMAL / REVERSE). The document has no playback: NORMAL; the
    // engine's editor playback answers it itself for the forms it intercepts.
    t.add("DIRECTION", "GET", 0x0043BEA0, "", "answers NORMAL (the document does not play)", [](SceneEditor::Impl&, DirectorDoc&, const Record&) { return std::string("NORMAL"); });
    t.add("OPEN", "GET", 0x0043BEA0, "", "answers 1 / 0", [](SceneEditor::Impl&, DirectorDoc& d, const Record&) { return std::string(d.open ? "1" : "0"); });
    {
        auto& op = t.add("OPEN", "SET", 0x0043BEA0, "<0|1>", "opens / closes the director in the timeline (atoi != 0)", [](SceneEditor::Impl&, DirectorDoc& d, const Record& a) {
            d.open = Flag(c_atoi(a[0]) != 0);
            return std::string();
        });
        op.emit = [](const DirectorDoc& d) -> std::optional<std::string> { return std::string(d.open ? "1" : "0"); };
    }
    t.add("AUTO_START", "GET", 0x0043BEA0, "", "answers 1 / 0", [](SceneEditor::Impl&, DirectorDoc& d, const Record&) { return std::string(d.auto_start ? "1" : "0"); });
    {
        auto& op = t.add("AUTO_START", "SET", 0x0043BEA0, "<0|1>", "starts the director when the scene is loaded (atoi != 0)", [](SceneEditor::Impl&, DirectorDoc& d, const Record& a) {
            d.auto_start = Flag(c_atoi(a[0]) != 0);
            return std::string();
        });
        op.emit = [](const DirectorDoc& d) -> std::optional<std::string> { return std::string(d.auto_start ? "1" : "0"); };
    }
    t.add("", "ADD", 0x0043BEA0, "<time> [STOP|TAG|PAUSE|NEXT|<other>]",
          "AN_CHANNEL_BASE::Add_key(time) on the director's event channel (the key within 0.01 s when there is one); a value argument runs AN_KEY_EVENT::set_value 0041C8D0 "
          "(STOP 0, TAG 1, PAUSE 3, NEXT 4, anything else 2); answers #<key system number> (stage_data.cpp numbers)",
          [](SceneEditor::Impl& m, DirectorDoc& d, const Record& a) {
              AnimKey& k = add_key(d.events, c_atof(a[1]));
              if (a.num_fields() > 1) {
                  const std::string& w = a[2];
                  k.value[0] = w == "STOP" ? 0.0f : w == "TAG" ? 1.0f : w == "PAUSE" ? 3.0f : w == "NEXT" ? 4.0f : 2.0f;
              }
              std::size_t index = 0;
              for (const auto& key : d.events.keys) {
                  if (&key == &k) break;
                  ++index;
              }
              return "#" + std::to_string(stage_event_key_number(m, d.name, index));
          });
    t.add("ACTION", "GET", 0x0043BEA0, "", "answers the action names, each followed by a blank", [](SceneEditor::Impl&, DirectorDoc& d, const Record&) {
        std::string out;
        for (const auto& a : d.actions) out += a.name + " ";
        return out;
    });
    t.add("ACTION", "ADD", 0x0043BEA0, "<name>", "appends an AN_ACTION with that name", [](SceneEditor::Impl&, DirectorDoc& d, const Record& a) {
        const std::string name = trim_copy(a[0]);
        if (name.empty()) throw CommandError("command ADD needs NAME as argument");
        ActionDoc act;
        act.name = name;
        act.events = empty_channel(ChannelKind::Action);
        d.actions.push_back(std::move(act));
        return std::string();
    });
    t.add("OBJECT", "SET", 0x0043BEA0, "<object location>...",
          "assigns each container to this director (AN_DIRECTOR::Remove on its current one, then AN_DIRECTOR::Add); `SCENE*<scene>*TREE*<path>` or `#<n>` locations",
          [](SceneEditor::Impl& m, DirectorDoc& d, const Record& a) {
              for (std::size_t i = 1; i <= a.num_fields(); ++i) {
                  EditNode* node = resolve_container(m, a[i]);
                  if (!node) throw CommandError("invalid OBJECT location " + a[i] + " in argument");
                  edit(*node).director = d.name;
              }
              return std::string();
          });
    t.add("OBJECT", "REMOVE", 0x0043BEA0, "<object location>...", "removes each container from its director", [](SceneEditor::Impl& m, DirectorDoc&, const Record& a) {
        for (std::size_t i = 1; i <= a.num_fields(); ++i) {
            EditNode* node = resolve_container(m, a[i]);
            if (!node) throw CommandError("invalid OBJECT location " + a[i] + " in argument");
            edit(*node).director.reset();
        }
        return std::string();
    });
    // AN_DIRECTOR::command 0043BEA0 compares the first field with OBJECT_TYPE, OFFSET, NAME, START_TIME, END_TIME, OPEN, AUTO_START, DATA, DIRECTION, OBJECT, ACTION,
    // DEVICE, CAMERA, LIGHT, EVENT, TARGA3200, CGP_CLIP and AUDIO; any other word goes to the director's event channel (the AN_CHANNEL_EVENT at +0x58, set up by
    // AN_DIRECTOR::AN_DIRECTOR 0043B9B0): AN_CHANNEL_EVENT::command 0041CBE0 -> AN_CHANNEL_BASE::_command 004178F0 (KEY, SWING, LOOP, LOOP_COUNTER), then OBJECT_TYPE and
    // DATA, then the verb: ADD adds an event key (not reconstructed for a location word: a stop), anything else is "invalid command"
    t.native_words({"OBJECT_TYPE", "OFFSET", "NAME", "START_TIME", "END_TIME", "OPEN", "AUTO_START", "DATA", "DIRECTION", "OBJECT", "ACTION", "DEVICE", "CAMERA", "LIGHT",
                    "EVENT", "TARGA3200", "CGP_CLIP", "AUDIO", "KEY", "SWING", "LOOP", "LOOP_COUNTER"},
                   [](const std::string& verb) { return verb == "ADD" ? std::string() : std::string("invalid command"); });
    return t;
}

}  // namespace

const Table<DirectorDoc>& director_table() {
    static const Table<DirectorDoc> table = build_director_table();
    return table;
}

std::string SceneEditor::Impl::stage_command(const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    StageDoc& stage = state.scene.stage;
    if (at >= location.fields.size()) {
        if (verb == "ADD") {  // AN_STAGE::command ADD <name>: a new director (AN_DIRECTOR::AN_DIRECTOR 0043B9B0) with that name
            const std::string name = trim_copy(args[0]);
            if (name.empty()) throw CommandError("command ADD needs NAME as argument");
            if (find_director(*this, name)) throw CommandError("DIRECTOR already exists");
            DirectorDoc d;
            d.name = name;
            d.offset = 0;
            d.scale = 1;
            d.open = true;
            d.auto_start = false;
            d.events = empty_channel(ChannelKind::Event);
            stage.directors.push_back(std::move(d));
            return {};
        }
        bool handled = false;
        std::string answer = stage_global_command(*this, std::string(), verb, args, handled);  // DIRECTOR_NAME_EXISTS, CONVERT_*_TO_*
        if (handled) return answer;
        throw Unreconstructed("SCENE*STAGE " + verb + " (playback command, no document member) is not reconstructed");
    }
    const std::string& part = location.fields[at];
    if (part == "ANIMATION") return stage_animation_command(*this, verb, args);  // GET_DIRECTOR_DATA, GET_OBJECT_DATA ... (stage_data.cpp)
    if (part == "DIRECTOR_DATA" && verb == "GET") {  // AN_STAGE::command 0045D8F0: "{ #<system number> <name> } " per director
        std::string out;
        for (const auto& d : stage.directors) out += "{ #" + std::to_string(stage_director_number(*this, d.name)) + " " + d.name + " } ";
        return out;
    }
    {
        bool handled = false;
        std::string answer = stage_global_command(*this, part, verb, args, handled);  // START_TIME, END_TIME, LENGTH, STOP_TO_PAUSE_TIME ... (stage_data.cpp)
        if (handled) return answer;
    }
    if (part == "DIRECTOR") {
        if (at + 1 >= location.fields.size()) {
            if (verb != "GET") throw CommandError("location DIRECTOR needs GET as command");
            std::string out;
            for (const auto& d : stage.directors) out += d.name + " ";
            return out;
        }
        DirectorDoc* d = stage_find_director(*this, location.fields[at + 1]);  // AN_STAGE::get_director_for_name: a name or `#<system number>`
        if (!d) throw CommandError("DIRECTOR not found");
        const std::string name = d->name;
        if (at + 2 >= location.fields.size() && verb == "DELETE") {
            if (name == "Default") throw CommandError("can not remove DIRECTOR <Default>");
            retarget_director(*this, name, stage.directors.front().name, true);  // AN_DIRECTOR::move_all_objects_to_director into the first director (containers only)
            stage.directors.erase(stage.directors.begin() + (d - stage.directors.data()));
            return {};
        }
        const std::size_t sub = at + 2;
        {
            bool handled = false;
            std::string answer = director_extra_command(*this, *d, location, sub, verb, args, handled);  // MOVE, SCALE, START_TIME ... (stage_data.cpp)
            if (handled) return answer;
        }
        if (sub < location.fields.size() && (location.fields[sub] == "EVENT" || location.fields[sub] == "KEY"))
            return channel_command(*this, d->events, location, location.fields[sub] == "EVENT" ? sub + 1 : sub, verb, args, "DIRECTOR*" + name + "*EVENT");
        if (sub < location.fields.size() && location.fields[sub] == "ACTION" && sub + 1 < location.fields.size()) {
            for (auto it = d->actions.begin(); it != d->actions.end(); ++it)
                if (it->name == location.fields[sub + 1]) {
                    if (sub + 2 >= location.fields.size() && verb == "DELETE") {
                        d->actions.erase(it);
                        return {};
                    }
                    // AN_ACTION::command 0040F040: OBJECT_TYPE and NAME of the action, everything else is the command of its event channel (AN_CHANNEL_ACTION)
                    if (sub + 2 == location.fields.size() - 1) {
                        const std::string& word = location.fields[sub + 2];
                        if (word == "OBJECT_TYPE" && verb == "GET") return "AN_ACTION";
                        if (word == "NAME") {
                            if (verb == "SET") {
                                it->name = args[0];
                                return {};
                            }
                            if (verb == "GET") return it->name;
                            throw CommandError("Location NAME needs GET or SET as command");
                        }
                    }
                    return channel_command(*this, it->events, location, sub + 2, verb, args, "DIRECTOR*" + name + "*ACTION*" + it->name);
                }
            throw CommandError("ACTION <" + location.fields[sub + 1] + "> not found");
        }
        return director_table().run(*this, *d, location, sub, verb, args);
    }
    if (part == "DURATION_ACTIVE") {
        if (verb == "GET") return stage.duration_active ? "1" : "0";
        if (verb == "SET") {
            stage.duration_active = Flag(c_atoi(args[0]) != 0);
            return {};
        }
        throw CommandError("Location DURATION_ACTIVE needs command SET or GET");
    }
    if (part == "DURATION") {  // AN_STAGE::command: GET answers duration (-1.0 while DURATION_ACTIVE is off), SET stores convert_frame_to_second
        if (verb == "GET") return stage.duration_active ? f6(stage.duration) : std::string("-1.0");
        if (verb == "SET") {
            stage.duration = convert_time(args[0]);
            return {};
        }
        throw CommandError("Location DURATION needs command SET or GET");
    }
    // AN_STAGE::command 0045D8F0 compares the sublocation with these names (OBJECT_TYPE with GET only) and ends with error_cb("unknown location")
    static const char* const known[] = {"ANIMATION", "AUTOSTART_DIRECTORS", "CONVERT_STOPS_TO_PAUSES", "DEVICE", "DIRECTOR", "DIRECTOR_DATA", "DURATION",
                                        "DURATION_ACTIVE", "END_TIME", "LENGTH", "START_TIME", "STOP_TO_PAUSE_TIME"};
    if (!(part == "OBJECT_TYPE" && verb == "GET") && std::none_of(std::begin(known), std::end(known), [&](const char* k) { return part == k; }))
        throw CommandError("unknown location");
    throw Unreconstructed("SCENE*STAGE*" + part + " " + verb + " is not reconstructed");
}

}  // namespace videlicet::scene_edit
