// Animation commands: the key list of an AN_CHANNEL (AN_CHANNEL_BASE::_command 004178F0, AN_KEY_BASE::_command 00448E40) and the per kind commands:
//   Float   AN_CHANNEL_FLOAT::command 0041FD80 / AN_KEY_FLOAT::command 0044C5B0      Int     AN_CHANNEL_INT::command 00422400 / AN_KEY_INT::command 0044CBB0
//   Flag    AN_CHANNEL_FLAG::command 0041F2B0 / AN_KEY_FLAG::command 0044BF70        Pos     AN_CHANNEL_POS::command 00425BC0 / AN_KEY_POS::command 0044D5B0
//   Rotate  AN_CHANNEL_ROTATE::command 00429020 / AN_KEY_ROTATE::command 0044E3A0    Scale   AN_CHANNEL_SCALE::command 0042AB90 / AN_KEY_SCALE::command 0044F400
//   Color   AN_CHANNEL_COLOR::command 0041A110 / AN_KEY_COLOR::command 00449F20      Event   AN_KEY_EVENT::command 0044B420
//   BEZIER_HANDLE::command 0053E0D0, CONTAINER::Create_animation 00578550.
//
// Every command that changes a key ends in `parent->rebuild_frame_values()` (vtable slot +0x40, checked in the disassembly of AN_KEY_POS::command); for a Pos channel that is
// the retiming of src/position_rebuild.hpp (pos_rebuild.cpp), for the others the evaluation data (not part of the document).
//
// Not reconstructed (explicit Unreconstructed errors): keys addressed by system number (`KEY*#n`), the recording command `KEY UPDATE` and Update_key (they evaluate the
// channel at the time: AN_CHANNEL_BASE::Animate), the HSV commands of Color, the group wide key commands MOVE / SCALE / CLEANUP (AN_BASE::_command), the channel kinds of the
// device / sound / CGP / Targa channels.
#include "anim_ops.hpp"

#include "anim_update.hpp"
#include "pos_rebuild.hpp"

#include <algorithm>
#include <bit>
#include <cmath>

namespace videlicet::scene_edit {

using namespace doc;

AnimChannel empty_channel(ChannelKind kind) {
    AnimChannel c;
    c.kind = kind;
    return c;
}

AnimGroup empty_group(GroupKind kind) {
    AnimGroup g;
    g.kind = kind;
    for (const ChannelKind k : group_layout(kind)) g.channels.push_back(empty_channel(k));
    return g;
}

double convert_time(const std::string& text) {
    // A5b: convert_frame_to_second(OTC_String, 0) 005CBBF0: `F<n>` is n * VID_refresh_rate (the field period: the text form does not double the count as the int form does),
    // `T<hh:mm:ss:ff>` convert_timecode_to_second 005CAB90; the rate is the configuration's (set_time_refresh_rate)
    if (text.size() > 1) {
        const char c = text[0];
        if (c == 'F' || c == 'f') return c_atof(text.substr(1)) * time_refresh_rate();
        if (c == 'T' || c == 't') return convert_timecode_to_second(text.substr(1), time_refresh_rate());
    }
    return c_atof(text);
}

namespace {

// __basedata.lfData[2] / [3] (CvPvwLicenseClient::updateBaseData 00590F40: the doubles 3F91DF46A2529D39 and 404CA5DC1A63C1F8): degrees -> radians, radians -> degrees
const double kDegToRad = std::bit_cast<double>(0x3f91df46a2529d39ull);
const double kRadToDeg = std::bit_cast<double>(0x404ca5dc1a63c1f8ull);

// AN_CHANNEL_BASE::Add_key / Delete_key compare a key's time (a double, shown as its float) with the requested time against the float 0.0099999998
bool same_time(double key_time, double time) { return std::fabs(static_cast<double>(static_cast<float>(key_time)) - time) <= static_cast<double>(0.0099999998f); }

const char* kind_name(ChannelKind kind) {
    switch (kind) {
        case ChannelKind::Float: return "FLOAT";
        case ChannelKind::Int: return "INT";
        case ChannelKind::Flag: return "FLAG";
        case ChannelKind::Pos: return "POS";
        case ChannelKind::Rotate: return "ROTATE";
        case ChannelKind::Scale: return "SCALE";
        case ChannelKind::Color: return "COLOR";
        case ChannelKind::Event: return "EVENT";
        case ChannelKind::Action: return "ACTION";
        default: return "OTHER";
    }
}

// the table `ON` (0x00AF5110) indexed by get_object_type: AN_CHANNEL_* and AN_KEY_* names
const char* channel_type_name(ChannelKind kind) {
    switch (kind) {
        case ChannelKind::Event: return "AN_CHANNEL_EVENT";
        case ChannelKind::Action: return "AN_CHANNEL_ACTION";
        case ChannelKind::Color: return "AN_CHANNEL_COLOR";
        case ChannelKind::Flag: return "AN_CHANNEL_FLAG";
        case ChannelKind::Float: return "AN_CHANNEL_FLOAT";
        case ChannelKind::Int: return "AN_CHANNEL_INT";
        case ChannelKind::Pos: return "AN_CHANNEL_POS";
        case ChannelKind::Rotate: return "AN_CHANNEL_ROTATE";
        case ChannelKind::Scale: return "AN_CHANNEL_SCALE";
        default: return "";
    }
}
const char* key_type_name(ChannelKind kind) {
    switch (kind) {
        case ChannelKind::Event: return "AN_KEY_EVENT";
        case ChannelKind::Action: return "AN_KEY_ACTION";
        case ChannelKind::Pos: return "AN_KEY_POS";
        case ChannelKind::Float: return "AN_KEY_FLOAT";
        case ChannelKind::Int: return "AN_KEY_INT";
        case ChannelKind::Flag: return "AN_KEY_FLAG";
        case ChannelKind::Rotate: return "AN_KEY_ROTATE";
        case ChannelKind::Color: return "AN_KEY_COLOR";
        case ChannelKind::Scale: return "AN_KEY_SCALE";
        default: return "";
    }
}

bool has_header(ChannelKind k) {
    return k == ChannelKind::Float || k == ChannelKind::Int || k == ChannelKind::Flag || k == ChannelKind::Pos || k == ChannelKind::Rotate || k == ChannelKind::Scale ||
           k == ChannelKind::Color;
}

// list_iter<AN_KEY_BASE*>::sort 004177C0 with sort_channel_sort_function 00416CA0: an insertion sort in which an element moves in front of every element before it whose time
// is greater OR EQUAL (the comparison result >= 0 keeps walking back), so keys of equal time end up in reverse order of insertion.
void sort_channel(AnimChannel& ch) {
    auto& keys = ch.keys;
    for (std::size_t i = 1; i < keys.size(); ++i) {
        if (!(keys[i - 1].time >= keys[i].time)) continue;
        std::size_t at = i - 1;
        while (at > 0 && keys[at - 1].time >= keys[i].time) --at;
        std::rotate(keys.begin() + static_cast<std::ptrdiff_t>(at), keys.begin() + static_cast<std::ptrdiff_t>(i), keys.begin() + static_cast<std::ptrdiff_t>(i) + 1);
    }
}

// parent->rebuild_frame_values(): the only part of it that a scene file keeps is the retiming of a Pos channel
void rebuild(AnimChannel& ch) {
    if (ch.kind == ChannelKind::Pos) rebuild_pos_channel(ch);
}

// ---- Bezier handles ------------------------------------------------------------------------------------------------------------------

void set_left_mode(BezierHandle& h, std::uint32_t v) {  // BEZIER_HANDLE::set_left_mode 0041F750
    h.left_mode = v;
    if (h.lock_mode == 0 || h.lock_mode == 2) h.right_mode = v;
}
void set_right_mode(BezierHandle& h, std::uint32_t v) {  // BEZIER_HANDLE::set_right_mode 0041F770
    h.right_mode = v;
    if (h.lock_mode == 0 || h.lock_mode == 2) {
        if (v == 2) h.lock_mode = 1;
        else h.left_mode = v;
    }
}
void set_left_angle(BezierHandle& h, float v) {  // BEZIER_HANDLE::set_left_angle 004E5D90
    h.left_angle = v;
    if (h.lock_mode == 0) h.right_angle = -0.0f - v;
    else if (h.lock_mode == 2) h.right_angle = v;
}
void set_right_angle(BezierHandle& h, float v) {  // BEZIER_HANDLE::set_right_angle 004E5DD0
    h.right_angle = v;
    if (h.lock_mode == 0) h.left_angle = -0.0f - v;
    else if (h.lock_mode == 2) h.left_angle = v;
}
void set_left_weight(BezierHandle& h, float v) {  // BEZIER_HANDLE::set_left_weight 0044D130 (limit 10)
    if (v > 10.0f) v = 10.0f;
    h.left_weight = v;
    if (h.lock_mode == 0 || h.lock_mode == 2) h.right_weight = v;
}
void set_right_weight(BezierHandle& h, float v) {  // BEZIER_HANDLE::set_right_weight 0044D160
    if (v > 10.0f) v = 10.0f;
    h.right_weight = v;
    if (h.lock_mode == 0 || h.lock_mode == 2) h.left_weight = v;
}

// BEZIER_HANDLE::convert_data_to_string 0053DF60
std::string handle_data(const BezierHandle& h) {
    std::string s;
    if (h.left_mode == 0) s += "SMOOTH";
    else if (h.left_mode == 1) s += "LINEAR";
    s += " " + f6(static_cast<float>(h.left_angle * kRadToDeg)) + " " + f6(static_cast<double>(h.left_weight) * 100.0) + " ";
    if (h.right_mode == 0) s += "SMOOTH";
    else {
        if (h.right_mode == 1) s += "LINEAR";
        if (h.right_mode == 2) s += "JUMP";
    }
    s += " " + f6(static_cast<float>(h.right_angle * kRadToDeg)) + " " + f6(static_cast<double>(h.right_weight) * 100.0) + " ";
    if (h.lock_mode == 0) s += "LOCKED";
    else if (h.lock_mode == 2) s += "MIRROR";
    else if (h.lock_mode == 1) s += "SINGLE";
    return s + " ";
}

// BEZIER_HANDLE::command 0053E0D0 below `HANDLE` / `SPEED_HANDLE` (location field `at`). Returns the answer; `changed` is the engine's return value (the callers then rebuild the
// channel). A name the command does not know returns 0 without a message, like the engine.
std::string handle_command(BezierHandle& h, const Record& location, std::size_t at, const std::string& verb, const Record& args, bool& changed) {
    changed = false;
    if (at >= location.fields.size()) throw CommandError("invalid location");
    const std::string& part = location.fields[at];
    if (part == "DATA" && verb == "GET") return handle_data(h);
    if (part == "LEFT_BIAS") {
        if (verb == "SET") {
            const double v = c_atof(args[0]) * kDegToRad;
            const float angle = static_cast<float>(v);
            h.left_angle = angle;
            if (h.lock_mode == 0) h.right_angle = -0.0f - angle;
            else if (h.lock_mode == 2) h.right_angle = angle;
            changed = true;
            return {};
        }
        if (verb == "GET") return f6(static_cast<float>(h.left_angle * kRadToDeg));
        throw CommandError("Location LEFT_BIAS need command SET or GET");
    }
    if (part == "LEFT_WEIGHT") {
        if (verb == "SET") {
            const double v = c_atof(args[0]);
            if (v < 0.0) throw CommandError("LEFT_WEIGHT must be higher than 0.0");
            set_left_weight(h, static_cast<float>(v / 100.0));
            changed = true;
            return {};
        }
        if (verb == "GET") return f6(static_cast<double>(h.left_weight) * 100.0);
        throw CommandError("Location LEFT_WEIGHT need command SET or GET");
    }
    if (part == "LEFT_MODE") {
        if (verb == "SET") {
            if (args[0] == "SMOOTH") set_left_mode(h, 0);
            else if (args[0] == "LINEAR") set_left_mode(h, 1);
            else throw CommandError("LEFT_MODE must be SMOOTH or LINEAR");
            changed = true;
            return {};
        }
        if (verb == "GET") return h.left_mode == 0 ? "SMOOTH" : h.left_mode == 1 ? "LINEAR" : "";
        throw CommandError("Location LEFT_MODE need command SET or GET");
    }
    if (part == "RIGHT_BIAS") {
        if (verb == "SET") {
            set_right_angle(h, static_cast<float>(c_atof(args[0]) * kDegToRad));
            changed = true;
            return {};
        }
        if (verb == "GET") return f6(static_cast<float>(h.right_angle * kRadToDeg));
        throw CommandError("Location RIGHT_BAIS need command SET or GET");  // sic
    }
    if (part == "RIGHT_WEIGHT") {
        if (verb == "SET") {
            const double v = c_atof(args[0]);
            if (v < 0.0) throw CommandError("RIGHT_WEIGHT must be higher than 0.0");
            set_right_weight(h, static_cast<float>(v / 100.0));
            changed = true;
            return {};
        }
        if (verb == "GET") return f6(static_cast<double>(h.right_weight) * 100.0);
        throw CommandError("Location RIGHT_WEIGHT need command SET or GET");
    }
    if (part == "RIGHT_MODE") {
        if (verb == "SET") {
            // the engine writes the members directly (not through set_right_mode): the left side follows while the handle is LOCKED or MIRROR; JUMP makes it SINGLE
            if (args[0] == "SMOOTH" || args[0] == "LINEAR") {
                const std::uint32_t v = args[0] == "SMOOTH" ? 0 : 1;
                h.right_mode = v;
                if (h.lock_mode == 0 || h.lock_mode == 2) h.left_mode = v;
            } else if (args[0] == "JUMP") {
                h.right_mode = 2;
                h.lock_mode = 1;
            } else {
                throw CommandError("RIGHT_MODE must be SMOOTH or LINEAR");
            }
            changed = true;
            return {};
        }
        if (verb == "GET") return h.right_mode == 0 ? "SMOOTH" : h.right_mode == 1 ? "LINEAR" : h.right_mode == 2 ? "JUMP" : "";
        throw CommandError("Location RIGHT_MODE need command SET or GET");
    }
    if (part == "LOCK_MODE") {
        if (verb == "SET") {
            if (args[0] == "LOCKED") {
                h.right_weight = h.left_weight;
                h.right_angle = -0.0f - h.left_angle;
                h.lock_mode = 0;
                h.right_mode = h.left_mode;
            } else if (args[0] == "MIRROR") {
                h.right_angle = h.left_angle;
                h.right_mode = h.left_mode;
                h.lock_mode = 2;
                h.right_weight = h.left_weight;
            } else if (args[0] == "SINGLE") {
                h.lock_mode = 1;
            } else {
                throw CommandError("LOCK_MODE must be SMOOTH, LINEAR or SINGLE");
            }
            changed = true;
            return {};
        }
        if (verb == "GET") {
            // the engine's GET switches on right_mode, not on lock_mode (0053E9F6..: `mov edi, [edi+14h]`): LOCKED for 0, MIRROR for 2, SINGLE for 1
            return h.right_mode == 0 ? "LOCKED" : h.right_mode == 2 ? "MIRROR" : h.right_mode == 1 ? "SINGLE" : "";
        }
        throw CommandError("Location LOCK_MODE need command SET or GET");
    }
    return {};
}

// ---- keys ----------------------------------------------------------------------------------------------------------------------------

// create_keyframe of each kind: AN_KEY_FLOAT::AN_KEY_FLOAT 0041F9B0 (value 0, weights 0.3), AN_KEY_INT 00421470 / AN_KEY_FLAG 0041E3B0 (value 0), AN_KEY_POS 0044D280
// (value 0, locked, handle weights 0.5, speed handle weights 0.3), AN_KEY_ROTATE 00428CE0, AN_KEY_SCALE 0042A8D0 (scale 1 1 1, lock 0), AN_KEY_COLOR 00419F60 (0 0 0 1),
// AN_KEY_EVENT 0041CA70 (value 0 = STOP, direction 0 = BOTH)
AnimKey new_key(ChannelKind kind) {
    AnimKey k;
    switch (kind) {
        case ChannelKind::Float:
        case ChannelKind::Rotate:
        case ChannelKind::Scale:
            k.handle.left_weight = 0.30000001f;
            k.handle.right_weight = 0.30000001f;
            break;
        case ChannelKind::Int:
        case ChannelKind::Flag:
        case ChannelKind::Event:
        case ChannelKind::Action:  // AN_KEY_ACTION::AN_KEY_ACTION 00415EB0: empty text, mode 0 (COMMAND), direction 0 (BOTH), no countdown
            break;
        case ChannelKind::Pos:
            k.locked = true;
            k.handle.left_weight = 0.5f;
            k.handle.right_weight = 0.5f;
            k.speed_handle.left_weight = 0.30000001f;
            k.speed_handle.right_weight = 0.30000001f;
            break;
        case ChannelKind::Color:
            k.value[3] = 1.0f;
            break;
        default:
            throw Unreconstructed("keys of this channel kind (create_keyframe of Action / Sound / CGP clip / Device / Targa channels) are not reconstructed");
    }
    return k;
}

AnimKey& insert_key(AnimChannel& ch, double time) {
    auto at = ch.keys.begin();
    while (at != ch.keys.end() && !(static_cast<double>(at->time) > time)) ++at;
    AnimKey key = new_key(ch.kind);
    key.time = static_cast<float>(time);
    return *ch.keys.insert(at, std::move(key));
}

// the index of the key that `selector` (KEY*<selector>) names: $name (AN_CHANNEL_BASE::search_key 004173D0: the first key of that name) or the 1-based list position
std::size_t select_key(AnimChannel& ch, const std::string& selector, bool& by_name) {
    by_name = false;
    if (selector[0] == '#') throw Unreconstructed("keys addressed by system number (KEY*#n) are not reconstructed");
    if (selector[0] == '$') {
        by_name = true;
        const std::string wanted = selector.substr(1);
        for (std::size_t i = 0; i < ch.keys.size(); ++i)
            if (ch.keys[i].name == wanted) return i;
        throw CommandError("Invalid KEY location");
    }
    const int n = c_atoi(selector);
    if (n <= 0 || static_cast<std::size_t>(n) > ch.keys.size()) throw CommandError("invalid location");
    return static_cast<std::size_t>(n - 1);
}

void delete_key(AnimChannel& ch, double time) {  // AN_CHANNEL_BASE::Delete_key 00417220, then rebuild_frame_values
    for (auto it = ch.keys.begin(); it != ch.keys.end(); ++it) {
        if (same_time(it->time, time)) {
            ch.keys.erase(it);
            break;
        }
        if (!(static_cast<double>(it->time) <= time)) break;
    }
    rebuild(ch);
}

// AN_KEY_EVENT::set_value 0041C8D0: STOP 0, TAG 1, PAUSE 3, NEXT 4, any other word 2
void set_event_value(AnimKey& key, const std::string& word) {
    key.value[0] = word == "STOP" ? 0.0f : word == "TAG" ? 1.0f : word == "PAUSE" ? 3.0f : word == "NEXT" ? 4.0f : 2.0f;
}
std::string event_value_name(float v) {
    switch (static_cast<int>(v)) {
        case 0: return "STOP";
        case 1: return "TAG";
        case 3: return "PAUSE";
        case 4: return "NEXT";
        default: return "NONE";
    }
}

// "%f" answers with a trailing blank (X / Y / Z of Pos, Rotate and Scale keys)
std::string answer_blank(double v) { return format_float(v) + " "; }

std::string name_of(const AnimKey& k) { return k.name; }

// KEY*<n>*VALUE for the three float kinds (Pos / Rotate / Scale): `SET x y z` needs exactly three fields, X / Y / Z one field each
std::string xyz_value(float* x, float* y, float* z, const Record& location, std::size_t at, const std::string& verb, const Record& args, const char* what, bool& changed) {
    changed = false;
    if (at + 1 >= location.fields.size()) {  // VALUE is the last location field
        if (verb == "SET") {
            if (args.num_fields() != 3) throw CommandError(std::string("KEYFRAME ") + what + " needs x, y and z as parameters");
            *x = static_cast<float>(c_atof(args[1]));
            *y = static_cast<float>(c_atof(args[2]));
            *z = static_cast<float>(c_atof(args[3]));
            changed = true;
            return {};
        }
        if (verb == "GET") return format_float(*x) + " " + format_float(*y) + " " + format_float(*z);
        throw CommandError("Location VALUE need command SET or GET");
    }
    const std::string& axis = location.fields[at + 1];
    float* target = axis == "X" ? x : axis == "Y" ? y : axis == "Z" ? z : nullptr;
    if (!target) throw CommandError("invalid Location");
    if (verb == "GET") return answer_blank(*target);
    if (verb == "SET") {
        *target = static_cast<float>(c_atof(args[0]));
        changed = true;
        return {};
    }
    throw CommandError(std::string("Location ") + axis + " need command SET or GET");
}

// the per kind and base commands of one key (location below `KEY*<n>`)
std::string key_command(SceneEditor::Impl& m, const std::string& what, AnimChannel& ch, std::size_t index, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    if (at >= location.fields.size()) throw CommandError("Location needed");
    const std::string& part = location.fields[at];
    AnimKey* key = &ch.keys[index];
    if (part == "NAME") {  // AN_KEY_BASE::_command 00448E40
        if (verb == "SET") {
            key->name = args[0];
            return {};
        }
        if (verb == "GET") return key->name;
        throw CommandError("Location NAME need command SET or GET");
    }
    if (part == "TIME") {
        if (verb == "SET") {  // time = convert_frame_to_second, sort_channel, parent->rebuild
            key->time = static_cast<float>(convert_time(args[0]));
            sort_channel(ch);
            rebuild(ch);
            return {};
        }
        if (verb == "MOVE" || verb == "ADD") {
            double t = convert_time(args[0]) + static_cast<double>(key->time);
            if (t < 0.0) t = 0.0;
            if (t == static_cast<double>(key->time)) return {};
            key->time = static_cast<float>(t);
            sort_channel(ch);
            rebuild(ch);
            return {};
        }
        if (verb == "GET") return format_float(key->time);
        throw CommandError("Location TIME need command SET or GET");
    }
    if (part == "OBJECT_TYPE" && verb == "GET") return key_type_name(ch.kind);
    bool changed = false;
    switch (ch.kind) {
        case ChannelKind::Event: {  // AN_KEY_EVENT::command 0044B420
            if (part == "DATA" && verb == "GET" && what.rfind("ANIMATION*", 0) == 0)  // AN_KEY_EVENT::command 0044B420: with a container above the key (a plugin's push button
                // channel) "KEYFRAME PUSH_BUTTON {name} %f " without the type word, then the direction and " %f" pause length as below
                return "KEYFRAME PUSH_BUTTON {" + key->name + "} " + format_float(key->time) + " " +
                       (key->direction == 0 ? "BOTH" : key->direction == 1 ? "NORMAL" : key->direction == 2 ? "REVERSE" : "") + " " + format_float(key->pause_length);
            if (part == "DATA" && verb == "GET")  // A5b: "KEYFRAME EVENT {name} %f <STOP|TAG|PAUSE|NEXT|NONE> <BOTH|NORMAL|REVERSE> %f"
                return "KEYFRAME EVENT {" + key->name + "} " + format_float(key->time) + " " + event_value_name(key->value[0]) + " " +
                       (key->direction == 0 ? "BOTH" : key->direction == 1 ? "NORMAL" : key->direction == 2 ? "REVERSE" : "") + " " + format_float(key->pause_length);
            if (part == "VALUE") {
                if (verb == "SET") {
                    set_event_value(*key, args[0]);
                    return {};
                }
                if (verb == "GET") return event_value_name(key->value[0]);
                throw CommandError("Location VALUE need command SET or GET");
            }
            if (part == "DIRECTION") {
                if (verb == "SET") {
                    if (args[0] == "BOTH") key->direction = 0;
                    else if (args[0] == "NORMAL") key->direction = 1;
                    else if (args[0] == "REVERSE") key->direction = 2;
                    else throw CommandError("Command SET needs BOTH, NORMAL or REVERSE as arguments");
                    return {};
                }
                if (verb == "GET") return key->direction == 0 ? "BOTH" : key->direction == 1 ? "NORMAL" : key->direction == 2 ? "REVERSE" : "";
                throw CommandError("Location MODE need command SET or GET");
            }
            if (part == "PAUSE_LENGTH") {
                if (verb == "SET") {
                    key->pause_length = static_cast<float>(c_atof(args[0]));
                    return {};
                }
                if (verb == "GET") return format_float(key->pause_length);
                throw CommandError("Location PAUSE_LENGTH need command SET or GET");
            }
            throw CommandError("invalid command");
        }
        case ChannelKind::Action: {  // AN_KEY_ACTION::command 00448530
            if (part == "DATA" && verb == "GET")
                return "KEYFRAME ACTION {" + key->name + "} " + format_float(key->time) + " {" + key->text + "} " + (key->mode != 0 ? "TASK " : "COMMAND ") +
                       (key->direction == 0 ? "BOTH" : key->direction == 1 ? "NORMAL" : key->direction == 2 ? "REVERSE" : "") + (key->use_count_down ? " 1 " : " 0 ") +
                       std::to_string(static_cast<int>(key->count_down_value));
            if (part == "VALUE") {
                if (verb == "SET") {
                    key->text = args[0];
                    return {};
                }
                if (verb == "GET") return key->text;
                throw CommandError("Location VALUE need command SET or GET");
            }
            if (part == "MODE") {
                if (verb == "SET") {
                    if (args[0] == "COMMAND") key->mode = 0;
                    else if (args[0] == "TASK") key->mode = 1;
                    else throw CommandError("Command SET needs COMMAND or TASK as arguments");
                    return {};
                }
                if (verb == "GET") return key->mode == 0 ? "COMMAND" : "TASK";
                throw CommandError("Location MODE need command SET or GET");
            }
            if (part == "USE_COUNTDOWN") {
                if (verb == "SET") {
                    key->use_count_down = Flag(c_atoi(args[0]) != 0);
                    return {};
                }
                if (verb == "GET") return key->use_count_down ? "1" : "0";
                throw CommandError("Location USE_COUNTDOWN need command SET or GET");
            }
            if (part == "COUNTDOWN") {  // sets the value and the running counter (m_iCountDownCurrent, run time)
                if (verb == "SET") {
                    key->count_down_value = static_cast<std::uint32_t>(c_atoi(args[0]));
                    m.action_countdown.erase(what + "#" + std::to_string(index));  // A5b: the running counter starts again from the value
                    return {};
                }
                if (verb == "GET") return std::to_string(static_cast<int>(key->count_down_value));
                throw CommandError("Location COUNTDOWN need command SET or GET");
            }
            if (part == "DIRECTION") {
                if (verb == "SET") {
                    if (args[0] == "BOTH") key->direction = 0;
                    else if (args[0] == "NORMAL") key->direction = 1;
                    else if (args[0] == "REVERSE") key->direction = 2;
                    else throw CommandError("Command SET needs BOTH, NORMAL or REVERSE as arguments");
                    return {};
                }
                if (verb == "GET") return key->direction == 0 ? "BOTH" : key->direction == 1 ? "NORMAL" : key->direction == 2 ? "REVERSE" : "";
                throw CommandError("Location MODE need command SET or GET");  // sic
            }
            throw CommandError("invalid command");
        }
        case ChannelKind::Int:  // AN_KEY_INT::command 0044CBB0
        case ChannelKind::Flag: {  // AN_KEY_FLAG::command 0044BF70
            const bool is_int = ch.kind == ChannelKind::Int;
            if (part == "DATA" && verb == "GET") {
                if (is_int) return "KEYFRAME INT {" + key->name + "} " + format_float(key->time) + " " + std::to_string(static_cast<int>(key->value[0])) + " -10000000000000.000000 10000000000000.000000";
                return "KEYFRAME FLAG {" + key->name + "} " + format_float(key->time) + " " + std::to_string(static_cast<int>(key->value[0]));
            }
            if (part != "VALUE") throw CommandError("invalid command");
            if (verb == "SET") {
                key->value[0] = static_cast<float>(c_atoi(args[0]));
                rebuild(ch);
                return {};
            }
            if (verb == "GET") return std::to_string(static_cast<int>(key->value[0]));
            throw CommandError("Location VALUE need command SET or GET");
        }
        case ChannelKind::Float: {  // AN_KEY_FLOAT::command 0044C5B0
            if (part == "HANDLE") {
                const std::string answer = handle_command(key->handle, location, at + 1, verb, args, changed);
                if (changed) rebuild(ch);
                return answer;
            }
            if (part == "DATA" && verb == "GET")
                return "KEYFRAME FLOAT {" + key->name + "} " + format_float(key->time) + " " + format_float(key->value[0]) + " -10000000000000.000000 10000000000000.000000 ";
            if (part != "VALUE") throw CommandError("invalid command");
            if (verb == "SET") {
                key->value[0] = static_cast<float>(c_atof(args[0]));
                rebuild(ch);
                return {};
            }
            if (verb == "GET") return format_float(key->value[0]);
            throw CommandError("Location VALUE need command SET or GET");
        }
        case ChannelKind::Pos: {  // AN_KEY_POS::command 0044D5B0
            if (part == "HANDLE" || part == "SPEED_HANDLE") {
                const std::string answer = handle_command(part == "HANDLE" ? key->handle : key->speed_handle, location, at + 1, verb, args, changed);
                if (changed) rebuild(ch);
                return answer;
            }
            if (part == "DATA" && verb == "GET")
                return "KEYFRAME POSITION {" + key->name + "} " + format_float(key->time) + " " + format_float(key->value[0]) + " " + format_float(key->value[1]) + " " + format_float(key->value[2]) +
                       " " + (key->locked ? "1" : "0") + " " + (key->use_speed_handle ? "1" : "0");
            if (part == "LOCK" || part == "USE_SPEED_HANDLE") {
                Flag& flag = part == "LOCK" ? key->locked : key->use_speed_handle;
                if (verb == "SET") {
                    flag = Flag(args[0] != "0");  // !OTC_String::operator==(arg, "0"): a text comparison
                    rebuild(ch);
                    return {};
                }
                if (verb == "GET") return flag ? "1" : "0";
                throw CommandError("Location " + part + " need command SET or GET");
            }
            if (part != "VALUE") throw CommandError("invalid command");
            const std::string answer = xyz_value(&key->value[0], &key->value[1], &key->value[2], location, at, verb, args, "POSITION", changed);
            if (changed) rebuild(ch);
            return answer;
        }
        case ChannelKind::Rotate: {  // AN_KEY_ROTATE::command 0044E3A0
            if (part == "HANDLE") {
                const std::string answer = handle_command(key->handle, location, at + 1, verb, args, changed);
                if (changed) rebuild(ch);
                return answer;
            }
            if (part == "DATA" && verb == "GET")
                return "KEYFRAME ROTATION {" + key->name + "} " + format_float(key->time) + " " + format_float(key->rotation.x) + " " + format_float(key->rotation.y) + " " +
                       format_float(key->rotation.z) + " " + std::to_string(key->extra_spins) + "  " + (key->interpolation == 0 ? "AXIS" : key->interpolation == 1 ? "QUATERNION" : "");
            if (part == "SPIN") {
                if (verb == "SET") {
                    key->extra_spins = static_cast<std::uint32_t>(c_atoi(args[0]));
                    return {};
                }
                if (verb == "GET") return std::to_string(key->extra_spins);
                throw CommandError("Location SPIN need command SET or GET");
            }
            if (part == "INTERPOLATION") {
                if (verb == "SET") {
                    if (args[0] == "AXIS") key->interpolation = 0;
                    else if (args[0] == "QUATERNION") key->interpolation = 1;
                    else throw CommandError("Command SET need AXIS or QUATERNION as parameter");
                    return {};
                }
                if (verb == "GET") return key->interpolation == 0 ? "AXIS" : key->interpolation == 1 ? "QUATERNION" : "";
                throw CommandError("Location INTERPOLATION need command SET or GET");
            }
            if (part != "VALUE") throw CommandError("invalid command");
            const std::string answer = xyz_value(&key->rotation.x, &key->rotation.y, &key->rotation.z, location, at, verb, args, "ROTATION", changed);
            if (changed) rebuild(ch);
            return answer;
        }
        case ChannelKind::Scale: {  // AN_KEY_SCALE::command 0044F400
            if (part == "HANDLE") {
                const std::string answer = handle_command(key->handle, location, at + 1, verb, args, changed);
                if (changed) rebuild(ch);
                return answer;
            }
            if (part == "DATA" && verb == "GET")
                return "KEYFRAME SCALING {" + key->name + "} " + format_float(key->time) + " " + format_float(key->scale.x) + " " + format_float(key->scale.y) + " " + format_float(key->scale.z) + " " +
                       std::to_string(key->scale.locking) + " ";
            if (part == "LOCK") {
                if (verb == "SET") {
                    key->scale.locking = static_cast<std::uint32_t>(c_atoi(args[0]));
                    return {};
                }
                if (verb == "GET") return std::to_string(key->scale.locking);
                throw CommandError("Location LOCK need command SET or GET");
            }
            if (part != "VALUE") throw CommandError("invalid command");
            const std::string answer = xyz_value(&key->scale.x, &key->scale.y, &key->scale.z, location, at, verb, args, "SCALING", changed);
            if (changed) rebuild(ch);
            return answer;
        }
        case ChannelKind::Color: {  // AN_KEY_COLOR::command 00449F20 -> Color::command 005B1250 on the value
            if (part == "DATA" && verb == "GET")
                return "KEYFRAME COLOR {" + key->name + "} " + format_float(key->time) + " " + format_float(key->value[0]) + " " + format_float(key->value[1]) + " " + format_float(key->value[2]) + " " +
                       format_float(key->value[3]) + " 1";  // the last number is the channel's has_alpha flag (AN_CHANNEL_COLOR::AN_CHANNEL_COLOR sets it)
            if (part != "VALUE") throw CommandError("invalid command");
            if (at >= location.fields.size()) throw CommandError("invalid Location");
            if (verb == "GET" || verb == "GET_RGB")
                return format_float(key->value[0]) + " " + format_float(key->value[1]) + " " + format_float(key->value[2]) + " " + format_float(key->value[3]);
            if (verb == "SET" || verb == "SET_RGB") {
                if (args.num_fields() < 3) throw CommandError("SET/SET_RGB needs three floats");
                key->value[0] = static_cast<float>(c_atof(args[1]));
                key->value[1] = static_cast<float>(c_atof(args[2]));
                key->value[2] = static_cast<float>(c_atof(args[3]));
                if (args.num_fields() == 4) key->value[3] = static_cast<float>(c_atof(args[4]));
                return {};
            }
            if (verb == "GET_HSV") {  // A5b: Color::command GET_HSV: "%f %f %f %f" of h s v and the alpha (Color::get_hsv 005B0F90)
                const auto hsv = color_get_hsv(key->value);
                return format_float(hsv[0]) + " " + format_float(hsv[1]) + " " + format_float(hsv[2]) + " " + format_float(key->value[3]);
            }
            if (verb == "SET_HSV") {  // Color::set_hsv 005B0710 of the three floats, the fourth is the alpha
                if (args.num_fields() < 3) throw CommandError("SET_HSV needs three floats");
                color_set_hsv(key->value, static_cast<float>(c_atof(args[1])), static_cast<float>(c_atof(args[2])), static_cast<float>(c_atof(args[3])));
                if (args.num_fields() == 4) key->value[3] = static_cast<float>(c_atof(args[4]));
                return {};
            }
            throw CommandError("Color needs command SET, SET_RGB, SET_HSV, GET, GET_RGB or GET_HSV");
        }
        default:
            throw Unreconstructed(std::string("key commands of ") + kind_name(ch.kind) + " channels are not reconstructed");
    }
}

}  // namespace

std::string bezier_handle_command(BezierHandle& h, const Record& location, std::size_t at, const std::string& verb, const Record& args, bool& changed) {
    return handle_command(h, location, at, verb, args, changed);
}
double degrees_to_radians_factor() { return kDegToRad; }
double radians_to_degrees_factor() { return kRadToDeg; }

void sort_keys_like_engine(AnimChannel& ch) { sort_channel(ch); }
std::string channel_object_type(ChannelKind kind) { return channel_type_name(kind); }
std::string key_object_type(ChannelKind kind) { return key_type_name(kind); }

// ---- Move_key / Scale_key / Cleanup ---------------------------------------------------------------------------------------------------------

namespace {
constexpr double kTime = static_cast<double>(0.0099999998f);  // AN_BASE::refresh_rate_for_time_is_equal (a float variable, here its value)
bool near_time(double a, double b) { return std::fabs(a - b) <= kTime; }

// the equality the kind's Cleanup uses between neighbouring keys: value_is_equal(float / Vertex3D / ROTATION / SCALING / Color / int) 0041F940 005CB9E0 005CBB40 005CBA90 005CB7A0 0041E340
bool values_equal(ChannelKind kind, const AnimKey& a, const AnimKey& b) {
    const auto close = [](float x, float y) { return std::fabs(static_cast<double>(x - y)) <= 0.00099; };
    switch (kind) {
        case ChannelKind::Float: return close(a.value[0], b.value[0]);
        case ChannelKind::Int:
        case ChannelKind::Flag: return static_cast<int>(a.value[0]) == static_cast<int>(b.value[0]);
        case ChannelKind::Pos: return close(a.value[0], b.value[0]) && close(a.value[1], b.value[1]) && close(a.value[2], b.value[2]);
        case ChannelKind::Rotate: return close(a.rotation.x, b.rotation.x) && close(a.rotation.y, b.rotation.y) && close(a.rotation.z, b.rotation.z);
        case ChannelKind::Scale: return close(a.scale.x, b.scale.x) && close(a.scale.y, b.scale.y) && close(a.scale.z, b.scale.z);
        case ChannelKind::Color: return a.value == b.value;
        default: return false;
    }
}
}  // namespace

// AN_CHANNEL_BASE::Move_key 004186D0 (the base version; AN_CHANNEL_FLOAT::Move_key 00420570 differs in how it keeps moved keys behind the previous unmoved key)
void channel_move_keys(AnimChannel& ch, double start, double end, double offset) {
    auto& keys = ch.keys;
    if (keys.empty()) return;
    const bool is_float = ch.kind == ChannelKind::Float;
    const auto selected = [&](double t, double from) { return near_time(from, t) || near_time(end, t) || (end > t && t > from); };
    if (is_float) {
        double old_time = 0.0;
        for (auto& k : keys) {
            const double t = k.time;
            if (selected(t, start)) {
                if (old_time - t > offset) offset = old_time - t + 0.02;
                k.time = static_cast<float>(t + offset);
            } else {
                old_time = t;
            }
        }
        sort_channel(ch);
        rebuild(ch);
        return;
    }
    // the first key at or after `start` becomes the start; `previous` is the time of the key before it
    double previous = 0.0, from = start;
    for (const auto& k : keys) {
        const double t = k.time;
        if (std::fabs(static_cast<double>(static_cast<float>(start) - static_cast<float>(t))) <= kTime || t > start) {
            from = t;
            break;
        }
        previous = t;
    }
    double move = offset;
    const double target = from + offset;
    if (near_time(target, previous) || previous > target) move = previous == 0.0 ? 0.0 - from : previous - from + 0.02;
    if (move == 0.0) return;
    for (auto& k : keys) {
        const double t = k.time;
        if (near_time(from, t) || near_time(end, t) || (end > t && t > from)) k.time = static_cast<float>(t + move);
    }
    sort_channel(ch);
    rebuild(ch);
}

// AN_CHANNEL_BASE::Scale_key 00418900 (AN_CHANNEL_FLOAT::Scale_key 004206B0 has none of the clamps)
void channel_scale_keys(AnimChannel& ch, double start, double end, double origin, double factor) {
    auto& keys = ch.keys;
    if (keys.empty()) return;
    const bool is_float = ch.kind == ChannelKind::Float;
    if (!is_float) {
        if (start < 0.0) start = 0.0;
        if (origin < 0.0) origin = 0.0;
        if ((start - origin) * factor + origin < -0.000001) factor = -0.0 - origin / (start - origin);
    }
    for (auto& k : keys) {
        const double t = k.time;
        if (near_time(start, t) || near_time(end, t) || (end > t && t > start)) k.time = static_cast<float>((t - origin) * factor + origin);
    }
    sort_channel(ch);
    rebuild(ch);
}

// the Cleanup of each kind (AN_CHANNEL_FLOAT 004207C0, POS 00425220, ROTATE 00429980, SCALE 0042B420, COLOR 0041AA40, INT 00421E60, FLAG 0041ED10): drop a key that is within 0.01 s of
// its successor, the first key when it equals the second, the last when it equals its predecessor, a middle key that equals both neighbours; a lone key goes too
void channel_cleanup(AnimChannel& ch) {
    auto& keys = ch.keys;
    bool again = !keys.empty();
    while (again) {
        again = false;
        for (std::size_t i = 0; i < keys.size(); ++i) {
            const AnimKey* prev = i > 0 ? &keys[i - 1] : nullptr;
            const AnimKey* next = i + 1 < keys.size() ? &keys[i + 1] : nullptr;
            const AnimKey& cur = keys[i];
            bool remove = false;
            if (next && std::fabs(static_cast<double>(static_cast<float>(static_cast<float>(cur.time) - static_cast<double>(next->time)))) <= kTime) remove = true;  // "removed KEYFRAME because of time difference"
            else if (!prev && !next) remove = true;
            else if (!prev && next && values_equal(ch.kind, cur, *next)) remove = true;
            else if (!next && prev && values_equal(ch.kind, cur, *prev)) remove = true;
            else if (prev && next && values_equal(ch.kind, *prev, cur) && values_equal(ch.kind, cur, *next)) remove = true;
            if (remove) {
                keys.erase(keys.begin() + static_cast<std::ptrdiff_t>(i));
                again = !keys.empty();
                break;
            }
        }
    }
    rebuild(ch);
}

// ---- Add_key -----------------------------------------------------------------------------------------------------------------------------

AnimKey& add_key(AnimChannel& ch, double time) {  // AN_CHANNEL_BASE::Add_key(double) 00417110
    for (auto& k : ch.keys)
        if (same_time(k.time, time)) return k;
    return insert_key(ch, time);
}

namespace {

// AN_CHANNEL_POS::add_and_setup_keyframe 00423D50 after Add_key: value, `locked` = default_locked_value, the handle modes of the channel's default interpolation; the default 991
// (F_L_LINEAR) gives the first and the last key LINEAR handles and puts the neighbour that stops being an end key back to SMOOTH
AnimKey& pos_setup_key(const SceneConfig& cfg, AnimChannel& ch, AnimKey& key, const std::array<float, 4>& value) {
    const std::uint32_t interp = ch.runtime.default_interpolate.value_or(cfg.path_animation_path == 0 ? 1u : 0u);
    key.value = value;
    key.locked = Flag(ch.runtime.default_locked.value_or(cfg.path_animation_speed != 0));
    if (interp == 991) {
        const auto both = [](BezierHandle& h, std::uint32_t v) {
            set_left_mode(h, v);
            h.right_mode = v;
            if (h.lock_mode == 0 || h.lock_mode == 2) h.left_mode = v;
        };
        if (&key == &ch.keys.front()) {
            both(key.handle, 1);
            if (ch.keys.size() > 1 && &ch.keys[1] != &ch.keys.back()) both(ch.keys[1].handle, 0);
        }
        if (&key == &ch.keys.back()) {
            both(key.handle, 1);
            if (ch.keys.size() > 1 && &ch.keys[ch.keys.size() - 2] != &ch.keys.front()) both(ch.keys[ch.keys.size() - 2].handle, 0);
        }
    } else {
        set_left_mode(key.handle, interp);   // handle.left_mode = d (+ right when LOCKED / MIRROR) ...
        set_right_mode(key.handle, interp);  // ... handle.right_mode = d (+ left, or SINGLE when d == 2)
    }
    return key;
}

// ADD of a channel: Add_key(time), then the channel specific part. The new key takes the channel's live value `current_value`, which only evaluation changes (Animate): in
// the document that is the constructor's value (Float / Int / Flag 0, Pos and Rotate zero, Scale 1 1 1, Color 0 0 0 1).
std::string channel_add(SceneEditor::Impl& m, AnimChannel& ch, const Record& args) {
    const std::uint32_t interp = ch.runtime.default_interpolate.value_or(ch.kind == ChannelKind::Pos && m.config.path_animation_path == 0 ? 1u : 0u);  // Pos only: the others start SMOOTH
    double time = c_atof(args[0]);
    std::string name;
    bool named = false;
    if (ch.kind == ChannelKind::Pos && args.num_fields() > 1) {  // AN_CHANNEL_POS::command ADD: with two or more fields the time is the first field and the second is the name
        time = c_atof(args[1]);
        if (args.num_fields() > 1) {
            name = args[2];
            named = true;
        }
    }
    AnimKey* k = &add_key(ch, time);
    switch (ch.kind) {
        case ChannelKind::Float: {  // AN_CHANNEL_FLOAT::command ADD 0041FD80
            k->value[0] = 0.0f;
            set_left_mode(k->handle, interp);
            set_right_mode(k->handle, interp);
            break;
        }
        case ChannelKind::Int:  // AN_CHANNEL_INT::command ADD 00422400 / AN_CHANNEL_FLAG::command ADD 0041F2B0: value = current_value
        case ChannelKind::Flag:
            k->value[0] = 0.0f;
            break;
        case ChannelKind::Color:  // AN_CHANNEL_COLOR::command ADD 0041A110
            k->value = {0.0f, 0.0f, 0.0f, 1.0f};
            break;
        case ChannelKind::Action:  // AN_CHANNEL_ACTION::command ADD 00416100: the new key as constructed
            break;
        case ChannelKind::Event:  // AN_CHANNEL_EVENT::command ADD 0041CBE0: Add_key(atof(field 1)), then AN_KEY_EVENT::set_value(field 2) when there is one
            if (args.num_fields() > 1) set_event_value(*k, args[2]);
            break;
        case ChannelKind::Rotate:  // AN_CHANNEL_ROTATE::command ADD 00429020: AN_KEY_ROTATE::set_value(current_value); interpolation = default_key_rotate_interpolation
            k->rotation = {0.0f, 0.0f, 0.0f};
            k->interpolation = ch.runtime.default_rotate_interpolation;
            break;
        case ChannelKind::Scale:  // AN_CHANNEL_SCALE::command ADD 0042AB90
            k->scale = Scaling{};
            set_left_mode(k->handle, interp);
            set_right_mode(k->handle, interp);
            break;
        case ChannelKind::Pos:  // AN_CHANNEL_POS::add_and_setup_keyframe 00423D50 with current_value (0 0 0)
            k = &pos_setup_key(m.config, ch, *k, {0.0f, 0.0f, 0.0f, 0.0f});
            if (named) k->name = name;
            break;
        default:
            throw Unreconstructed(std::string("ADD on ") + kind_name(ch.kind) + " channels is not reconstructed");
    }
    std::size_t index = 1;
    for (const auto& key : ch.keys) {
        if (&key == k) break;
        ++index;
    }
    return "#" + std::to_string(index);
}

// CHANGE_INTERPOLATE of each kind (the new default of the channel and every key's handle modes)
void channel_change_interpolate(AnimChannel& ch, const Record& args) {
    const std::string& word = args[0];
    switch (ch.kind) {
        case ChannelKind::Float:
        case ChannelKind::Scale: {
            std::uint32_t v;
            if (word == "SMOOTH") v = 0;
            else if (word == "LINEAR") v = 1;
            else throw CommandError("command CHANGE_INTERPOLATE needs SMOOTH or LINEAR as parameter");
            ch.runtime.default_interpolate = v;
            for (auto& k : ch.keys) {
                set_left_mode(k.handle, v);
                set_right_mode(k.handle, v);
            }
            break;
        }
        case ChannelKind::Rotate: {
            std::uint32_t v;
            if (word == "AXIS") v = 0;
            else if (word == "QUATERNION") v = 1;
            else throw CommandError("command CHANGE_INTERPOLATE needs QUATERNION or AXIS as parameter");
            ch.runtime.default_rotate_interpolation = v;
            for (auto& k : ch.keys) k.interpolation = v;
            break;
        }
        case ChannelKind::Pos: {
            if (word == "AUTO_VELOCITY" || word == "MANUAL_VELOCITY") {
                const bool locked = word != "AUTO_VELOCITY";
                for (auto& k : ch.keys) k.locked = locked;
                ch.runtime.default_locked = locked;
                break;
            }
            std::uint32_t v;
            if (word == "SMOOTH") v = 0;
            else if (word == "LINEAR") v = 1;
            else if (word == "F_L_LINEAR") v = 991;
            else throw CommandError("command CHANGE_INTERPOLATE needs SMOOTH, LINEAR, AUTO_VELOCITY or MANUAL_VELOCITY as parameter");
            ch.runtime.default_interpolate = v;
            if (!ch.keys.empty()) {
                const std::uint32_t mode = v == 991 ? 0 : v;
                for (auto& k : ch.keys) {
                    set_left_mode(k.handle, mode);
                    set_right_mode(k.handle, mode);
                }
                if (v == 991) {
                    for (AnimKey* k : {&ch.keys.front(), &ch.keys.back()}) {
                        set_left_mode(k->handle, 1);
                        k->handle.right_mode = 1;
                        if (k->handle.lock_mode == 0 || k->handle.lock_mode == 2) k->handle.left_mode = 1;
                    }
                }
            }
            break;
        }
        default:
            throw CommandError("invalid command");
    }
    rebuild(ch);
}

std::string channel_data(const AnimChannel& ch) {
    const std::string tail = std::to_string(ch.swing ? 1 : 0) + " " + std::to_string(ch.loop ? 1 : 0) + " " + std::to_string(ch.loop_counter);
    switch (ch.kind) {
        case ChannelKind::Float: return "CHANNEL FLOAT " + tail + " ";
        case ChannelKind::Int: return "CHANNEL INT " + tail;
        case ChannelKind::Flag: return "CHANNEL FLAG " + tail;
        case ChannelKind::Pos: return "CHANNEL POSITION " + tail + " " + std::to_string(ch.closed ? 1 : 0);
        case ChannelKind::Rotate: return "CHANNEL ROTATION " + tail + " ";
        case ChannelKind::Scale: return "CHANNEL SCALING " + tail + " ";
        case ChannelKind::Color: return "CHANNEL COLOR " + tail + " ";
        case ChannelKind::Action: return "CHANNEL ACTION " + tail;
        case ChannelKind::Event: return "CHANNEL EVENT";  // AN_CHANNEL_EVENT::command 0041CBE0
        default: throw Unreconstructed(std::string("DATA GET of ") + kind_name(ch.kind) + " channels is not reconstructed");
    }
}

// AN_CHANNEL_POS::set_closed 004254B0
void set_closed(const SceneConfig& cfg, AnimChannel& ch, bool value) {
    ch.closed = Flag(value);
    if (!ch.keys.empty()) {
        const auto same = [](const AnimKey& a, const AnimKey& b) {
            for (int i = 0; i < 3; ++i)
                if (!(std::fabs(static_cast<double>(a.value[i] - b.value[i])) <= 0.00099)) return false;
            return true;
        };
        if (!value) {
            if (same(ch.keys.front(), ch.keys.back())) {
                // the last key is deleted, then the (new) last key gets the old last time
                const double last_time = ch.keys.back().time;
                delete_key(ch, last_time);
                if (!ch.keys.empty()) ch.keys.back().time = static_cast<float>(last_time);
            }
        } else if (ch.keys.size() >= 2 && !same(ch.keys.front(), ch.keys.back())) {
            const double last_time = ch.keys.back().time;
            double t = (static_cast<double>(ch.keys[ch.keys.size() - 2].time) + last_time) * 0.5;
            if (std::fabs(static_cast<double>(static_cast<float>(t)) - static_cast<float>(last_time)) <= 0.0099999998) {
                t = t - 0.02;
                if (t < 0.0) t = 0.0;
            }
            ch.keys.back().time = static_cast<float>(t);
            const std::array<float, 4> first_value = ch.keys.front().value;
            pos_setup_key(cfg, ch, add_key(ch, last_time), first_value);
        }
    }
    rebuild(ch);
}

}  // namespace

std::string channel_command(SceneEditor::Impl& m, AnimChannel& ch, const Record& location, std::size_t at, const std::string& verb, const Record& args, const std::string& what) {
    if (!has_header(ch.kind) && ch.kind != ChannelKind::Event && ch.kind != ChannelKind::Action) throw Unreconstructed(what + ": commands of this channel kind are not reconstructed");
    const bool header = has_header(ch.kind);
    const bool has_part = at < location.fields.size();
    const std::string part = has_part ? location.fields[at] : std::string();
    if (has_part) {
        if (part == "OBJECT_TYPE" && verb == "GET") return channel_type_name(ch.kind);
        if (part == "DATA" && verb == "GET") return channel_data(ch);
        if (ch.kind == ChannelKind::Pos && part == "CLOSE_PATH") {  // AN_CHANNEL_POS::command 00425BC0
            if (verb == "SET") {
                set_closed(m.config, ch, c_atoi(args[0]) != 0);
                return {};
            }
            if (verb == "GET") return ch.closed ? "1" : "0";
            throw CommandError("location CLOSE_PATH needs GET or SET as command");
        }
        if ((ch.kind == ChannelKind::Flag || ch.kind == ChannelKind::Int) && part == "KEY" && (verb == "VALUE" || verb == "UPDATE")) {
            // AN_CHANNEL_FLAG::command 0041F2B0 / AN_CHANNEL_INT::command 00422400: `KEY VALUE <time> <value>` Set_key_value, `KEY UPDATE <time> <value>` Update_key
            if (verb == "UPDATE") {  // A5b: AN_CHANNEL_INT::Update_key 004220C0 / AN_CHANNEL_FLAG::Update_key 0041EF70 with the typed value
                if (args.num_fields() != 2) throw CommandError("KEY UPDATE needs TIME and VALUE as arguments");
                KeyValue v;
                v.i = c_atoi(args[2]);
                update_key(m, ch, c_atof(args[1]), v);
                return {};
            }
            if (args.num_fields() != 2) throw CommandError("KEY VALUE needs TIME and VALUE as arguments");
            const double time = c_atof(args[1]);
            const int value = c_atoi(args[2]);
            for (auto& k : ch.keys) {  // AN_CHANNEL_FLAG::Set_key_value 0041E870
                if (same_time(k.time, time)) {
                    if (static_cast<int>(k.value[0]) != value) k.value[0] = static_cast<float>(value);
                    break;
                }
                if (!(static_cast<double>(k.time) <= time)) break;
            }
            return {};
        }
    }
    // AN_CHANNEL_BASE::_command 004178F0
    if (has_part) {
        if (part == "KEY") {
            const bool has_selector = at + 1 < location.fields.size() && !location.fields[at + 1].empty();
            if (has_selector) {
                const std::string& selector = location.fields[at + 1];
                const bool numeric = selector[0] != '#' && selector[0] != '$';
                std::size_t index;
                if (numeric) {
                    const int n = c_atoi(selector);
                    if (n <= 0 || static_cast<std::size_t>(n) > ch.keys.size()) throw CommandError("invalid location");
                    index = static_cast<std::size_t>(n - 1);
                } else {
                    bool by_name;
                    index = select_key(ch, selector, by_name);
                }
                if (at + 2 < location.fields.size()) return key_command(m, what, ch, index, location, at + 2, verb, args);
                if (verb == "DELETE") {
                    delete_key(ch, ch.keys[index].time);
                    return {};
                }
                if (verb == "EXECUTE" && ch.kind == ChannelKind::Action) {  // A5b: AN_KEY_ACTION::command 00448530 (the last verb of its chain; the timeline editor sends `<key> EXECUTE`): AN_KEY_ACTION::execute 00448060
                    execute_action_key(m, what + "#" + std::to_string(index), ch.keys[index]);  // queued for the engine's interpreter, see SceneEditor::take_action_commands
                    return {};
                }
                throw CommandError(numeric ? "invalid location" : "Invalid KEY incomplete");
            }
            // KEY without a selector: GET_ID <time>, DELETE <time>, MOVE <start> <end> <offset>, SCALE <start> <end> <origin> <factor>
            if (verb == "GET_ID") {
                const double time = c_atof(args[0]);
                std::size_t index = 1;
                for (const auto& k : ch.keys) {
                    if (same_time(k.time, time)) return "#" + std::to_string(index);
                    if (!(static_cast<double>(k.time) <= time)) break;
                    ++index;
                }
                return " ";
            }
            if (verb == "DELETE") {
                if (args.num_fields() != 1) throw CommandError("KEY DELETE needs TIME as argument");
                delete_key(ch, c_atof(args[1]));
                return {};
            }
            if (verb == "MOVE") {  // AN_CHANNEL_BASE::_command: Move_key <start> <end> <offset> (virtual: AN_CHANNEL_FLOAT overrides it)
                if (args.num_fields() != 3) throw CommandError("MOVE needs start, end and the offset as parameter");
                channel_move_keys(ch, c_atof(args[1]), c_atof(args[2]), c_atof(args[3]));
                return {};
            }
            if (verb == "SCALE") {  // Scale_key <start> <end> <origin> <factor>
                if (args.num_fields() != 4) throw CommandError("SCALE needs start, end, origin and scale factor as parameter");
                if (std::fabs(c_atof(args[4])) < 0.01) throw CommandError("Factor must be higher than 0.01");
                channel_scale_keys(ch, c_atof(args[1]), c_atof(args[2]), c_atof(args[3]), c_atof(args[4]));
                return {};
            }
            throw CommandError("Location KEYFRAME need command DELETE, VALUE, UPDATE, MOVE, SCALE or GET");
        }
        if (header && part == "SWING") {
            if (verb == "GET") return ch.swing ? "1" : "0";
            if (verb == "SET") {
                ch.swing = Flag(c_atoi(args[0]) != 0);
                return {};
            }
            throw CommandError("Location SWING needs command GET or SET");
        }
        if (header && part == "LOOP") {
            if (verb == "GET") return ch.loop ? "1" : "0";
            if (verb == "SET") {
                ch.loop = Flag(c_atoi(args[0]) != 0);
                return {};
            }
            throw CommandError("Location SWING needs command GET or SET");  // sic: the engine's text
        }
        if (header && part == "LOOP_COUNTER") {
            if (verb == "GET") return std::to_string(ch.loop_counter);
            if (verb == "SET") {
                const int n = c_atoi(args[0]);
                if (n < 2) throw CommandError("Location LOOP_COUNTER needs number higher 1 as argument");
                ch.loop_counter = static_cast<std::uint32_t>(n);
                return {};
            }
            throw CommandError("Location LOOP_COUNTER needs command GET or SET");
        }
    } else {
        if (verb == "DELETE") {  // AN_CHANNEL_BASE::Delete 00417050: every key, then rebuild_frame_values
            ch.keys.clear();
            rebuild(ch);
            return {};
        }
        if (verb == "NEXT" || verb == "PREVIOUS") throw Unreconstructed(what + " " + verb + " (answers the system number of the neighbouring key) is not reconstructed");
    }
    if (verb == "CHANGE_INTERPOLATE") {
        channel_change_interpolate(ch, args);
        return {};
    }
    if (verb == "ADD") {
        return channel_add(m, ch, args);
    }
    throw CommandError("invalid command");
}

// The channel of a function plugin parameter (AN_FUNCTION::command 00442D60 -> AN_FUNC_PLUGIN::command 00440A70 -> the channel named like the parameter). AN_FUNC_PLUGIN::AN_FUNC_PLUGIN
// 004422C0 makes one channel per animatable parameter: type 1 float -> AN_CHANNEL_FLOAT, 2 int -> INT, 3 and 5 flag -> FLAG, 4 colour -> COLOR, 6 push button ->
// AN_CHANNEL_EVENT (has_push_button_channel; AN_GEOM_PLUGIN::AN_GEOM_PLUGIN 00445240 has no case 6, so a geometry plugin's push button has no channel). The document keeps
// only the keyed channels, in parameter order, so the channel is created here on first use.
namespace {
// The same for every plugin kind: AN_GEOM_PLUGIN and AN_SHADER_PLUGIN build their channels from the plugin's parameters like AN_FUNC_PLUGIN does.
AnimChannel& named_plugin_channel(NamedChannels& channels, const PluginRecord& plugin, const std::string& parameter, bool function_plugin) {
    for (auto& nc : channels.channels)
        if (nc.name == parameter) return nc.channel;
    std::size_t index = 0;
    const PluginParameter* param = nullptr;
    for (std::size_t i = 0; i < plugin.parameters.size(); ++i)
        if (plugin.parameters[i].name == parameter) {
            param = &plugin.parameters[i];
            index = i;
        }
    if (!param) throw CommandError("Invalid location FUNCTION");  // no channel of that name: the engine walks off the list silently, here an error
    ChannelKind kind;
    if (param->type == 1) kind = ChannelKind::Float;
    else if (param->type == 2) kind = ChannelKind::Int;
    else if (param->type == 3 || param->type == 5) kind = ChannelKind::Flag;
    else if (param->type == 4) kind = ChannelKind::Color;
    else if (param->type == 6 && function_plugin) kind = ChannelKind::Event;
    else throw CommandError("Invalid location FUNCTION");  // the other parameter types have no channel (AN_FUNC_PLUGIN::AN_FUNC_PLUGIN 004422C0 switches on 1..6 only)
    // keep the channels in parameter order
    auto at = channels.channels.begin();
    while (at != channels.channels.end()) {
        std::size_t other = 0;
        for (std::size_t i = 0; i < plugin.parameters.size(); ++i)
            if (plugin.parameters[i].name == at->name) other = i;
        if (other > index) break;
        ++at;
    }
    NamedChannel nc;
    nc.name = parameter;
    nc.channel = empty_channel(kind);
    return at == channels.channels.end() ? channels.channels.emplace_back(std::move(nc)).channel : channels.channels.insert(at, std::move(nc))->channel;
}
}  // namespace

AnimChannel& function_plugin_channel(ContainerDoc& c, const std::string& plugin, const std::string& parameter) {
    if (!c.function) throw CommandError("Invalid location FUNCTION");
    for (auto& fp : c.function->plugins) {
        if (!fp.plugin || fp.plugin->name != plugin) continue;
        if (!fp.animation) throw CommandError("Invalid location FUNCTION");
        return named_plugin_channel(*fp.animation, *fp.plugin, parameter, true);
    }
    throw CommandError("Invalid location FUNCTION");
}

// AN_GEOMETRY::command 00446350 hands the location on to the data object's animation (AN_GEOM_PLUGIN::command 00443E10: the channel named like the parameter)
AnimChannel& geometry_plugin_channel(ContainerDoc& c, const std::string& parameter) {
    if (!c.geometry || std::holds_alternative<std::string>(c.geometry->object)) throw CommandError("Invalid location GEOMETRY");
    auto& geo = std::get<GeometryDoc>(c.geometry->object);
    if (!std::holds_alternative<GeomPlugin>(geo.data) || !std::get<GeomPlugin>(geo.data).plugin || !geo.animation) throw CommandError("Invalid location GEOMETRY");
    if (!geo.animation->plugin) geo.animation->plugin = NamedChannels{};
    return named_plugin_channel(*geo.animation->plugin, *std::get<GeomPlugin>(geo.data).plugin, parameter, false);
}

// The animation of a container's shader. SHADER::Create_animation makes an AN_SHADER and, through the shader plugin, its AN_SHADER_PLUGIN (AN_SHADER_PLUGIN::AN_SHADER_PLUGIN
// 0045AB00: one channel per parameter of type 1 float, 2 int, 3 / 5 flag, 4 colour; no push button channel). The document keeps the AN_SHADER_PLUGIN's keyed channels (2B03), so
// the AN_SHADER exists here exactly when the plugin's channel list does.
// AN_SHADER::command 004590D0: AN_BASE::_command 004111C0 first (KEY, OPEN), then OBJECT_TYPE GET (ON[0x79] "AN_SHADER"), then SHADER_PLUGIN goes to the plugin's animation
// (nothing when it has none); any other word is "invalid location". AN_SHADER_PLUGIN::command 004597A0: AN_BASE::_command, OBJECT_TYPE GET (ON[0x7A] "AN_SHADER_PLUGIN"), then the
// channel whose name is the field; a name with no channel ends the walk without an answer.
std::string shader_animation_command(SceneEditor::Impl& m, ContainerDoc& c, const Record& location, std::size_t at, const std::string& verb, const Record& args, const std::string& label) {
    const auto& f = location.fields;
    if (!c.shader || !c.shader->object.plugin || !c.shader->object.plugin->record || !c.shader->object.plugin->animation) return {};
    auto& plugin = *c.shader->object.plugin;
    // both commands read the field at `at` without checking that the location has it (__invalid_parameter_noinfo in the original)
    if (at >= f.size()) throw Unreconstructed(label + " " + verb + ": the engine reads a location field that is not there");
    if (f[at] == "KEY" || f[at] == "OPEN") throw Unreconstructed(label + "*" + f[at] + " (AN_BASE::_command of the AN_SHADER) is not reconstructed");
    if (f[at] == "OBJECT_TYPE" && verb == "GET") return "AN_SHADER";
    if (f[at] != "SHADER_PLUGIN") throw CommandError("invalid location");
    const std::size_t p = at + 1;
    if (p >= f.size()) throw Unreconstructed(label + "*SHADER_PLUGIN " + verb + ": the engine reads a location field that is not there");
    if (f[p] == "KEY" || f[p] == "OPEN") throw Unreconstructed(label + "*SHADER_PLUGIN*" + f[p] + " (AN_BASE::_command of the AN_SHADER_PLUGIN) is not reconstructed");
    if (f[p] == "OBJECT_TYPE" && verb == "GET") return "AN_SHADER_PLUGIN";
    AnimChannel* channel = nullptr;
    try {
        channel = &named_plugin_channel(*plugin.animation, *plugin.record, f[p], false);
    } catch (const CommandError&) {
        return {};  // no channel of that name
    }
    return channel_command(m, *channel, location, p + 1, verb, args, label + "*SHADER_PLUGIN*" + f[p]);
}

// ---- LIGHT / Rendercamera animation ---------------------------------------------------------------------------------------------------------
// LIGHT::command 005D97F0 and Rendercamera::command 00624EB0 below `ANIMATION`: `UPDATE | COPY | MOVE` call Create_animation first (LIGHT 005D9640, Rendercamera 00624E00: the
// AN_LIGHT / AN_CAMERA object, and AN_STAGE::add_object 0045CCC0 puts the object into the stage's first director when it has none); `DELETE` as the last field is
// Delete_animation (LIGHT 005D8640, Rendercamera 0061DCF0: out of the director, animation freed); everything else is the command of the animation object (AN_LIGHT::command 00453CD0,
// AN_CAMERA::command 00414670): OBJECT_TYPE, the channel by its name, and the group wide key commands of AN_BASE::_command 004111C0.
std::string object_animation_command(SceneEditor::Impl& m, std::optional<AnimGroup>& animation, std::optional<std::string>& director, GroupKind kind, const Record& location, std::size_t at,
                                     const std::string& verb, const Record& args, const std::string& label) {
    if (verb == "UPDATE" || verb == "COPY" || verb == "MOVE" || (verb == "CREATE" && at >= location.fields.size())) {  // CREATE: this editor's name for the call alone
        if (!animation) {
            animation = empty_group(kind);
            if (!director) {
                const auto& d = m.state.scene.stage.directors;
                if (d.empty()) throw CommandError("no director");
                director = d.front().name;
            }
        }
        if (verb == "CREATE") return {};
    }
    if (!animation) return " ";
    if (at >= location.fields.size() && verb == "DELETE") {
        director.reset();
        animation.reset();
        return {};
    }
    if (at >= location.fields.size()) {
        // AN_BASE::_command 004111C0 without a location field: NEXT / PREVIOUS (key times), GET (global location), DELETE, MOVE / COPY <source object>; any other verb (the UPDATE that
        // created the animation) is "invalid location" in the engine, after the animation exists. Commands are atomic here, an error would undo the creation: UPDATE answers nothing.
        if (verb == "UPDATE") return {};
        throw Unreconstructed(label + "*ANIMATION " + verb + " is not reconstructed");
    }
    const std::string& part = location.fields[at];
    static const std::vector<const char*> camera_names = {"POSITION", "PAN", "TILT", "TWIST", "ZOOM", "FOCAL_PLANE_NEAR", "FOCAL_RANGE_NEAR", "FOCAL_VALUE_NEAR", "FOCAL_PLANE_FAR", "FOCAL_RANGE_FAR", "FOCAL_VALUE_FAR"};
    static const std::vector<const char*> light_names = {"POSITION", "ROTATION", "EXPONENT", "CONST_ATTENUATION", "LINEAR_ATTENUATION", "QUAD_ATTENUATION", "COLOR", "ACTIVE"};
    const auto& names = kind == GroupKind::Camera ? camera_names : light_names;
    if (part == "OBJECT_TYPE" && verb == "GET") return kind == GroupKind::Camera ? "AN_CAMERA" : "AN_LIGHT";
    if (part == "KEY" && at + 1 >= location.fields.size()) {  // AN_BASE::_command: DELETE <time>, CLEANUP, MOVE <start> <end> <offset>, SCALE <start> <end> <origin> <factor> on every channel
        if (verb == "DELETE") {
            if (args.num_fields() != 1 && args.whole.empty()) throw CommandError("KEY DELETE needs TIME as argument");
            for (auto& ch : animation->channels) {
                std::vector<AnimKey>& keys = ch.keys;
                const double t = c_atof(args[0]);
                for (auto it = keys.begin(); it != keys.end(); ++it) {
                    if (near_time(it->time, t)) {
                        keys.erase(it);
                        break;
                    }
                    if (!(static_cast<double>(it->time) <= t)) break;
                }
                rebuild(ch);
            }
            return {};
        }
        if (verb == "CLEANUP") {
            for (auto& ch : animation->channels) channel_cleanup(ch);
            return {};
        }
        if (verb == "MOVE") {
            if (args.num_fields() != 3) throw CommandError("MOVE needs start, end and the offset as parameter");
            for (auto& ch : animation->channels) channel_move_keys(ch, c_atof(args[1]), c_atof(args[2]), c_atof(args[3]));
            return {};
        }
        if (verb == "SCALE") {
            if (args.num_fields() != 4) throw CommandError("SCALE needs start, end, origin and scale factor as parameter");
            if (std::fabs(c_atof(args[4])) < 0.01) throw CommandError("Factor must be higher than 0.01");
            for (auto& ch : animation->channels) channel_scale_keys(ch, c_atof(args[1]), c_atof(args[2]), c_atof(args[3]), c_atof(args[4]));
            return {};
        }
        if (verb == "UPDATE") throw Unreconstructed(label + "*ANIMATION*KEY UPDATE reached the group without its object");  // A5b: camera_command / light_command record it first
        throw CommandError("Location KEY need command UPDATE, DELETE, MOVE, SCALE or GET");
    }
    for (std::size_t i = 0; i < names.size() && i < animation->channels.size(); ++i)
        if (part == names[i]) return channel_command(m, animation->channels[i], location, at + 1, verb, args, label + "*ANIMATION*" + part);
    throw CommandError("invalid loation");  // sic (AN_CAMERA::command / AN_LIGHT::command)
}

// CONTAINER::Delete_animation 00577050: the container leaves its director (AN_DIRECTOR::Remove), the AN_CONTAINER and the animation of every object it holds are freed
// (TRANSFORMATION 00674370 also clears the tracked rotation and takes FOLLOW_PATH back to NONE; GEOMETRY 004AF8A0, FUNCTION 005C4610 and each FUNC_PLUGIN 005C34B0, SHADER 004778C0)
void delete_container_animation(ContainerDoc& c) {
    c.director.reset();
    c.animation.reset();
    c.transformation.position.animation.reset();
    c.transformation.rotation.animation.reset();
    c.transformation.scaling.animation.reset();
    if (c.transformation.auto_rotation == 2) c.transformation.auto_rotation = 0;
    if (c.alpha) c.alpha->object.animation.reset();
    if (c.geometry && std::holds_alternative<GeometryDoc>(c.geometry->object)) std::get<GeometryDoc>(c.geometry->object).animation.reset();
    if (c.texture) c.texture->object.animation.reset();
    if (c.expert) c.expert->object.animation.reset();
    if (c.window_mask) c.window_mask->object.animation.reset();
    if (std::holds_alternative<MaterialDoc>(c.material)) std::get<MaterialDoc>(c.material).animation.reset();
    if (c.key) c.key->object.animation.reset();
    if (c.function)
        for (auto& fp : c.function->plugins) fp.animation.reset();
    if (c.shader && c.shader->object.plugin) c.shader->object.plugin->animation.reset();
}

// ---- CONTAINER::Create_animation 00578550 ---------------------------------------------------------------------------------------------------------
void create_container_animation(SceneEditor::Impl& m, ContainerDoc& c) {
    if (!c.animation) {
        ContainerDoc::AnimationBlock block;  // AN_CONTAINER::AN_CONTAINER 00578340: offset 0 and an AN_CHANNEL_FLAG
        block.active = empty_channel(ChannelKind::Flag);
        c.animation = block;
        if (!c.director) {
            // AN_STAGE::add_object(object) 0045CCC0: the first director of the stage
            const auto& d = m.state.scene.stage.directors;
            if (d.empty()) throw CommandError("no director");
            c.director = d.front().name;
        }
    }
    auto ensure = [](std::optional<AnimGroup>& slot, GroupKind kind) {
        if (!slot) slot = empty_group(kind);
    };
    ensure(c.transformation.position.animation, GroupKind::Position);  // TRANSFORMATION::Create_animation 00675400
    ensure(c.transformation.rotation.animation, GroupKind::Rotation);
    ensure(c.transformation.scaling.animation, GroupKind::Scaling);
    if (c.alpha) ensure(c.alpha->object.animation, GroupKind::Alpha);
    // GEOMETRY::Create_animation 004B0F80 makes an AN_GEOMETRY (and, for a plugin geometry, its AN_GEOM_PLUGIN: GEOM_PLUGIN::Create_animation 0049CAC0); the writer only keeps it
    // once a key exists (AN_GEOMETRY::Save is gated on Get_animation_end)
    if (c.geometry && std::holds_alternative<GeometryDoc>(c.geometry->object)) {
        auto& geo = std::get<GeometryDoc>(c.geometry->object);
        if (!geo.animation) geo.animation = GeometryDoc::Animation{};
        if (std::holds_alternative<GeomPlugin>(geo.data) && std::get<GeomPlugin>(geo.data).plugin && !geo.animation->plugin) geo.animation->plugin = NamedChannels{};
    }
    if (c.texture) ensure(c.texture->object.animation, GroupKind::Texture);  // the first texture slot
    if (c.expert) ensure(c.expert->object.animation, GroupKind::Expert);
    if (c.window_mask) ensure(c.window_mask->object.animation, GroupKind::WindowMask);
    if (std::holds_alternative<MaterialDoc>(c.material)) ensure(std::get<MaterialDoc>(c.material).animation, GroupKind::Material);
    if (c.key) ensure(c.key->object.animation, GroupKind::Key);
    if (c.function)  // FUNCTION::Create_animation 005C4530: AN_FUNC_PLUGIN for every plugin, channels per parameter; only keyed channels are saved
        for (auto& fp : c.function->plugins)
            if (fp.plugin && !fp.animation) fp.animation = NamedChannels{};
    if (c.shader && c.shader->object.plugin && c.shader->object.plugin->record && !c.shader->object.plugin->animation) c.shader->object.plugin->animation = NamedChannels{};
}

// ---- A5b: the pieces anim_update.cpp (KEY UPDATE) shares with the commands above -----------------------------------------------------------------------------------
void handle_set_left_mode(BezierHandle& h, std::uint32_t v) { set_left_mode(h, v); }
void handle_set_right_mode(BezierHandle& h, std::uint32_t v) { set_right_mode(h, v); }
bool key_values_equal(ChannelKind kind, const AnimKey& a, const AnimKey& b) { return values_equal(kind, a, b); }
bool key_time_equal(double key_time, double time) { return same_time(key_time, time); }
AnimKey& insert_key_at(AnimChannel& ch, double time) { return insert_key(ch, time); }
AnimKey& pos_add_and_setup_keyframe(const SceneConfig& cfg, AnimChannel& ch, double time, const std::array<float, 4>& value) { return pos_setup_key(cfg, ch, add_key(ch, time), value); }
void rebuild_channel(AnimChannel& ch) { rebuild(ch); }

}  // namespace videlicet::scene_edit
