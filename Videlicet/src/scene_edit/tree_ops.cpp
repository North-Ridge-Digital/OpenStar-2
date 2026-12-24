// SCENETREE::command 0065BE50: container add / delete / move / copy / collapse / lock, and the path resolution of
// SCENETREE::get_node_from_string 0065B730 (`#n`, `$name$name`, level paths `1/2/3`).
#include "videlicet/scene_edit.hpp"

#include "model.hpp"

#include <algorithm>
#include <functional>
#include <set>
#include <cstdlib>

namespace videlicet::scene_edit {

using namespace doc;

namespace {

// where codes of SCENETREE::add_node 00657350 / move_node 0065A210
enum Where { kBottom = 1, kTop = 2, kRight = 3, kRightBottom = 4 };

struct Located {
    std::vector<EditNode>* list = nullptr;  // sibling list that holds the node
    std::size_t index = 0;
    EditNode* node() const { return &(*list)[index]; }
};

bool locate_by_id(std::vector<EditNode>& list, std::uint32_t id, Located& out) {
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (list[i].id == id) {
            out = {&list, i};
            return true;
        }
        if (locate_by_id(list[i].children, id, out)) return true;
    }
    return false;
}

// SCENETREE::search_for_container_name_loop 00657680: preorder search of `list` (siblings and their subtrees), geometry trees aside.
// Returns the matched node. Hex-Rays: a node is compared, then its descendants (down), then its later siblings.
EditNode* name_loop(std::vector<EditNode>& list, std::size_t from, const std::string& name) {
    for (std::size_t i = from; i < list.size(); ++i) {
        if (view(list[i]).name == name) return &list[i];
        if (auto* found = name_loop(list[i].children, 0, name)) return found;
    }
    return nullptr;
}

// the sibling list and index of a node found by address
bool locate_address(std::vector<EditNode>& list, const EditNode* node, Located& out) {
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (&list[i] == node) {
            out = {&list, i};
            return true;
        }
        if (locate_address(list[i].children, node, out)) return true;
    }
    return false;
}

}  // namespace

EditNode* SceneEditor::Impl::find_by_id(std::uint32_t id) {
    Located l;
    return locate_by_id(state.roots, id, l) ? l.node() : nullptr;
}

EditNode* SceneEditor::Impl::find_by_path(const std::string& path) {
    if (state.roots.empty() || path.empty()) return nullptr;  // get_node_from_string: root null or empty string
    if (path[0] == '#') {  // search_for_container_number 006575D0: 1 .. max_number
        const int n = std::atoi(path.c_str() + 1);
        if (n < 1) return nullptr;
        return find_by_id(static_cast<std::uint32_t>(n));
    }
    if (path[0] == '$') {  // search_for_container_name 0065B470: each part searches from the previous match (inclusive of its later siblings)
        std::string work = path;
        while (!work.empty() && work.front() == '$') work.erase(work.begin());
        const Record record = Record::split(work, '$');
        std::vector<EditNode>* list = &state.roots;
        std::size_t from = 0;
        EditNode* found = nullptr;
        for (std::size_t i = 1; i <= record.num_fields(); ++i) {
            found = name_loop(*list, from, record[i]);
            if (!found) return nullptr;
            Located l;
            if (!locate_address(state.roots, found, l)) return nullptr;
            list = l.list;  // the next search starts from the matched node itself
            from = l.index;
        }
        return found;
    }
    if (path[0] == '@') throw Unreconstructed("control channel paths (@n) are not reconstructed");
    // search_for_container_level 0065B290: `1/2/3`: each number steps that many siblings, then descends to the first child
    std::string trimmed = path;
    while (!trimmed.empty() && trimmed.front() == '/') trimmed.erase(trimmed.begin());
    while (!trimmed.empty() && trimmed.back() == '/') trimmed.pop_back();
    if (trimmed.empty()) return nullptr;
    const Record record = Record::split(path, '/');
    std::vector<EditNode>* list = &state.roots;
    std::size_t index = 0;
    for (std::size_t i = 1; i <= record.num_fields(); ++i) {
        const int steps = std::atoi(record[i].c_str());
        if (steps == 0) return nullptr;
        if (steps > 1) {
            if (index + static_cast<std::size_t>(steps - 1) >= list->size()) return nullptr;  // the walk stops when next is missing
            index += static_cast<std::size_t>(steps - 1);
        }
        if (i == record.num_fields()) return &(*list)[index];
        if (record[i + 1] == "g") throw Unreconstructed("group geometry sub trees (path element g) are not reconstructed");
        EditNode& here = (*list)[index];
        if (here.children.empty()) return nullptr;
        list = &here.children;
        index = 0;
    }
    return nullptr;
}

std::optional<std::uint32_t> SceneEditor::object_number(std::string_view path) const {
    auto* node = impl_->find_by_path(std::string(path));
    if (!node) return std::nullopt;
    return node->id;
}

EditNode* SceneEditor::Impl::find_owner(std::uint32_t number) {
    EditNode* found = nullptr;
    const std::function<void(std::vector<EditNode>&)> walk = [&](std::vector<EditNode>& nodes) {
        for (auto& n : nodes) {
            if (found) return;
            if (n.id == number || n.geometry_id == number || n.material_id == number) {found = &n; return;}
            walk(n.children);
        }
    };
    walk(state.roots);
    return found;
}
std::optional<std::uint32_t> SceneEditor::container_of_object(std::uint32_t number) const {
    const EditNode* node = impl_->find_owner(number);
    if (!node) return std::nullopt;
    return node->id;
}
std::uint32_t SceneEditor::geometry_number(std::uint32_t container) const {
    const EditNode* node = impl_->find_by_id(container);
    return node && node->geometry_id ? node->geometry_id : container;
}
std::uint32_t SceneEditor::material_number(std::uint32_t container) const {
    const EditNode* node = impl_->find_by_id(container);
    return node && node->material_id ? node->material_id : container;
}

namespace {

// SCENETREE::get_string_from_node 00657710: `1/2/3`, the 1-based position of the node and of each ancestor among its siblings
std::string string_from_node(const std::vector<EditNode>& roots, const EditNode* node) {
    std::vector<std::size_t> path;
    std::function<bool(const std::vector<EditNode>&)> walk = [&](const std::vector<EditNode>& list) {
        for (std::size_t i = 0; i < list.size(); ++i) {
            if (&list[i] == node) {
                path.push_back(i + 1);
                return true;
            }
            if (walk(list[i].children)) {
                path.insert(path.begin(), i + 1);
                return true;
            }
        }
        return false;
    };
    if (!walk(roots)) return {};
    // walk() appends the leaf first and prepends ancestors: the order is root ... leaf
    std::string s;
    // the leaf is at the end already when it was found at depth 0; normalise: rebuild from the recorded order
    // (path holds ancestors prepended, leaf pushed first, so it is [ancestors..., leaf] only if built in that order)
    for (std::size_t i = 0; i < path.size(); ++i) s += (i ? "/" : "") + std::to_string(path[i]);
    return s;
}

// copy of a subtree: CONTAINER::operator= 005786B0 copies the whole container (name, transformation, material/geometry/texture/..., function, animation) and
// copy_node_loop 006580A0 the children, with fresh object numbers
EditNode copy_subtree(const EditNode& src, std::uint32_t& next_id) {
    EditNode n;
    n.id = next_id++;
    ContainerDoc c = *src.container;
    c.rotation_order = c.rotation_order != 0 ? 1u : 0u;  // `this->rotation_order = src->rotation_order != 0`
    n.container = std::make_shared<ContainerDoc>(std::move(c));
    for (const auto& child : src.children) n.children.push_back(copy_subtree(child, next_id));
    return n;
}

bool contains(const EditNode& ancestor, const EditNode* node) {
    if (&ancestor == node) return true;
    for (const auto& c : ancestor.children)
        if (contains(c, node)) return true;
    return false;
}

// SCENETREE::get_nodes 00659270 / get_nodes_loop 00657B60: for the node `from` (the root when null), then its subtree, then its later siblings, every node as
// " {<path> <system number> <name>}" with the open flag (" 1}" / " 0}") when the node has children. The system number is the `#n` of the editor.
void nodes_loop(const std::vector<EditNode>& all, const std::vector<EditNode>& list, std::size_t from, std::string& out) {
    for (std::size_t i = from; i < list.size(); ++i) {
        const EditNode& node = list[i];
        out += " {" + string_from_node(all, &node) + " " + std::to_string(node.id) + " " + view(node).name;
        if (!node.children.empty()) out += view(node).open ? " 1}" : " 0}";
        else out += "}";
        nodes_loop(all, node.children, 0, out);
    }
}

std::string nodes_string(const std::vector<EditNode>& roots, const EditNode* from) {
    std::string out;
    if (!from) {
        nodes_loop(roots, roots, 0, out);
        return out;
    }
    std::function<bool(const std::vector<EditNode>&)> walk = [&](const std::vector<EditNode>& list) {
        for (std::size_t i = 0; i < list.size(); ++i) {
            if (&list[i] == from) {
                nodes_loop(roots, list, i, out);
                return true;
            }
            if (walk(list[i].children)) return true;
        }
        return false;
    };
    walk(roots);
    return out;
}

}  // namespace

// SCENETREE::command 0065BE50, SEARCH_FOR_CONTAINER_WITH_PROPERTY <property> [<location>]: search_for_container_property_all 0065B1E0 walks the tree in pre order
// (search_for_container_property_loop 0065A620, merged geometry trees included) and answers "#<n> " per container that holds the property. The answer here; the
// found list it also leaves behind (SEARCH_SELECT_ALL reads it) is the engine's (viz_engine tree_search).
std::string SceneEditor::Impl::container_property_search(const Record& args) {
    // numFields == 1: the property alone and an empty location, else arguments 1 and 2
    const std::string property = args.num_fields() >= 1 ? args[1] : std::string();
    const std::string where = args.num_fields() >= 2 ? args[2] : std::string();
    const std::string after_star = where.substr(where.rfind('*') == std::string::npos ? 0 : where.rfind('*') + 1);
    // the properties decided by the container alone; the others compare objects by location (MATERIAL, TEXTURE, IMAGE, GEOM, BUILT_IN*GEOM) or are run time objects
    // (MASK_*, SHADOW_*, PROJECTOR, PROJECTION_TARGET, PRIORITY, EXTRUSION)
    static const std::set<std::string> later{"MASK_SOURCE", "MASK_TARGET", "SHADOW_CASTER", "SHADOW_RECEIVER", "PROJECTOR", "PROJECTION_TARGET", "PRIORITY", "EXTRUSION",
                                             "MATERIAL", "TEXTURE", "IMAGE", "GEOM", "BUILT_IN*GEOM", "ANIMATION"};
    if (later.count(property)) throw Unreconstructed("TREE SEARCH_FOR_CONTAINER_WITH_PROPERTY " + property + " is not reconstructed");
    std::string out;
    std::function<void(const std::vector<EditNode>&)> walk = [&](const std::vector<EditNode>& list) {
        for (const auto& n : list) {
            const auto& c = view(n);
            bool has = false;
            if (property == "FUNCTION") {
                // FUNCTION::get_func_plugin of the name after the location's last `*`
                if (c.function)
                    for (const auto& fp : c.function->plugins) has = has || (fp.plugin && fp.plugin->name == after_star);
            } else if (property == "ALPHA") has = c.alpha.has_value();
            else if (property == "KEY") has = c.key.has_value();
            else if (property == "EXPERT") has = c.expert.has_value();
            // FONT compares the location of an object that is never set (`alpha` is still null there): it never matches; any other word matches nothing
            if (has) out += "#" + std::to_string(n.id) + " ";
            if (c.geometry && std::holds_alternative<doc::GeometryDoc>(c.geometry->object) && !std::get<doc::GeometryDoc>(c.geometry->object).tree.empty())
                throw Unreconstructed("TREE SEARCH_FOR_CONTAINER_WITH_PROPERTY inside a merged geometry's tree is not reconstructed");
            walk(n.children);
        }
    };
    walk(state.roots);
    return out;
}

// SCENETREE::command 0065BE50, CONTROL_CHANNEL: the scene's named channels, each naming an object (the Control editor, control_editor.itk CONTROL_CHANNEL_EDITOR)
std::string SceneEditor::Impl::control_channel_command(const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    auto& slots = state.control_slots;
    const auto bound = [&](const ControlSlot& s) -> EditNode* { return s.node ? find_by_id(s.node) : nullptr; };
    // check_control_channels 006594D0: a slot whose object is gone (or never set) loses its name
    const auto check = [&] {
        for (auto& s : slots)
            if (s.opaque.empty() && !bound(s)) {
                s.name.clear();
                s.node = 0;
            }
    };
    const auto object_location = [&](const ControlSlot& s) -> std::string {
        if (!s.opaque.empty()) throw Unreconstructed("TREE*CONTROL_CHANNEL of an object below a container (" + s.opaque + ") is not reconstructed");
        return "SCENE*" + this->location + "*TREE*#" + std::to_string(bound(s)->id);
    };
    const auto is_free = [&](const ControlSlot& s) { return s.opaque.empty() && !bound(s) && s.name.empty(); };
    if (verb == "ADD") {
        // the first slot without object and name, else a new one at the end; answers get_global_location(tree) + "CONTROL_CHANNEL*<n>" (the tree's location is "*TREE*")
        std::size_t i = 0;
        while (i < slots.size() && !is_free(slots[i])) ++i;
        if (i == slots.size()) slots.emplace_back();
        slots[i] = ControlSlot{};
        return "SCENE*" + this->location + "*TREE*CONTROL_CHANNEL*" + std::to_string(i + 1);
    }
    if (at + 1 >= location.fields.size()) {
        if (verb != "GET") throw CommandError("need location");
        check();
        // " {<n> <name> <object location>}" for a slot with an object, " {<n> <name> }" for one with only a name
        std::string out;
        for (std::size_t i = 0; i < slots.size(); ++i) {
            const auto& s = slots[i];
            if (!s.opaque.empty() || bound(s)) out += " {" + std::to_string(i + 1) + " " + s.name + " " + object_location(s) + "}";
            else if (!s.name.empty()) out += " {" + std::to_string(i + 1) + " " + s.name + " }";
        }
        return out;
    }
    const int n = std::atoi(location.fields[at + 1].c_str()) - 1;
    if (n < 0 || n >= static_cast<int>(slots.size())) throw CommandError("invalid CONTROL_CHANNEL id");
    auto& s = slots[static_cast<std::size_t>(n)];
    if (verb == "GET") {
        if (s.opaque.empty() && !bound(s)) throw CommandError("invalid CONTROL_CHANNEL id");
        return s.name + " " + object_location(s);
    }
    if (verb == "DELETE") {
        s = ControlSlot{};
        return {};
    }
    if (verb != "SET") throw CommandError("location CONTROL_CHANNEL*ID need GET, SET or DELETE as command");
    // the original reads location[my_location + 2] after checking only numFields >= my_location + 1, so the sublocation must be there to be compared
    const std::string sub = at + 2 < location.fields.size() ? location.fields[at + 2] : std::string();
    if (sub == "NAME") {
        s.name = args.fields.empty() ? std::string() : args[0];
        return {};
    }
    if (sub != "OBJECT") throw CommandError("location CONTROL_CHANNEL*ID need GET, SET or DELETE as command");
    const std::string target = args.fields.empty() ? std::string() : args[0];
    if (target.empty()) throw CommandError("command SET need object as parameter");
    // root_get_object_for_location: any object of the engine; a container of this scene is modelled
    const std::string prefix = "SCENE*" + this->location + "*TREE*";
    if (target.rfind(prefix, 0) == 0) {
        const Record parts = Record::split(target.substr(prefix.size()), '*');
        EditNode* node = parts.fields.empty() ? nullptr : find_by_path(parts.fields[0]);
        if (node && parts.fields.size() == 1) {
            s.node = node->id;
            s.opaque.clear();
            return {};
        }
        if (node) throw Unreconstructed("TREE*CONTROL_CHANNEL*OBJECT SET of an object below a container is not reconstructed");
        throw CommandError("location " + target + " not found");
    }
    throw Unreconstructed("TREE*CONTROL_CHANNEL*OBJECT SET of an object outside this scene's tree (" + target + ") is not reconstructed");
}

std::string SceneEditor::Impl::tree_command(const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    // SCENETREE::command 0065BE50
    EditNode* target = nullptr;
    if (at < location.fields.size()) target = find_by_path(location.fields[at]);  // get_node_from_string, null when the field is no node
    if (at < location.fields.size()) {
        const std::string& head = location.fields[at];
        if (head == "OBJECT_TYPE" && verb == "GET") return "TREE";
        if (head == "DATA") {  // SCENETREE::command 0065BE50: DATA GET answers get_nodes(target, 1); `target` is null here ("DATA" is no node), so the whole tree
            if (verb == "GET") return nodes_string(state.roots, nullptr);
            return {};
        }
        if (head == "CONTROL_CHANNEL") return control_channel_command(location, at, verb, args);
        if (at + 1 < location.fields.size()) {  // a further field: the container's own command
            if (target) return container_command(*target, location, at + 1, verb, args);
            throw CommandError("Valid container location needed");
        }
    }

    if (verb == "ADD") {
        if (!state.roots.empty() && !target) throw CommandError("need container location");
        int where = 0;
        if (args.fields.size() >= 1) {  // arguments[1]
            const std::string& w = args[1];
            if (w == "RIGHT") where = kRight;
            if (w == "TOP") where = kTop;
            if (w == "BOTTOM") where = kBottom;
        }
        if (where == 0 && target) throw CommandError("need position to add container");
        EditNode fresh;
        fresh.id = allocate_id();
        fresh.container = std::make_shared<ContainerDoc>(default_container(config));
        const EditNode* added = nullptr;
        if (!target) {  // SCENETREE::add_node(base == null): the first node becomes the root
            state.roots.push_back(std::move(fresh));
            added = &state.roots.back();
        } else {
            Located l;
            locate_address(state.roots, target, l);
            switch (where) {
                case kBottom: l.list->insert(l.list->begin() + static_cast<std::ptrdiff_t>(l.index) + 1, std::move(fresh)); added = &(*l.list)[l.index + 1]; break;
                case kTop: l.list->insert(l.list->begin() + static_cast<std::ptrdiff_t>(l.index), std::move(fresh)); added = &(*l.list)[l.index]; break;
                default: target->children.insert(target->children.begin(), std::move(fresh)); added = &target->children.front(); break;  // RIGHT: first child
            }
        }
        return string_from_node(state.roots, added);
    }

    if (verb == "DELETE") {
        if (!target) return " ";  // answers a blank
        Located l;
        locate_address(state.roots, target, l);
        const std::size_t index = l.index;
        std::vector<EditNode>& list = *l.list;
        std::string mode = args.num_fields() != 0 ? args[1] : "";
        if (args.num_fields() == 0) {
            // delete_node 00657510: the children take the node's place in its sibling list
            std::vector<EditNode> kids = std::move(list[index].children);
            list.erase(list.begin() + static_cast<std::ptrdiff_t>(index));
            list.insert(list.begin() + static_cast<std::ptrdiff_t>(index), std::make_move_iterator(kids.begin()), std::make_move_iterator(kids.end()));
        } else if (mode == "ALL") {
            list.erase(list.begin() + static_cast<std::ptrdiff_t>(index));  // delete_node_all: the node with everything below
        } else if (mode == "UNDER") {
            list[index].children.clear();  // delete_node_all_loop(target->down)
        } else {
            // numFields != 0 with an unknown word: the engine neither deletes nor errors (both branches skipped), then answers " "
        }
        return " ";
    }

    if (verb == "GET") return nodes_string(state.roots, target);  // get_nodes(target, 0) 00659270

    if (verb == "MOVE" || verb == "COPY") {
        if (!target) throw CommandError("need source container location for " + verb);
        if (args.num_fields() < 1) throw CommandError("need valid target location as paramter for " + verb);
        // root_get_object_for_location(arguments[1]): a full `SCENE*<scene>*TREE*<path>` location (the port protocol's form)
        // or the scene-local tree path (the editor windows' form).
        std::string base_path = args[1];
        const std::string scene_tree = "SCENE*" + this->location + "*TREE*";
        if (base_path.rfind(scene_tree, 0) == 0) base_path.erase(0, scene_tree.size());
        EditNode* base = find_by_path(base_path);
        if (!base) throw CommandError("need valid target location as paramter for " + verb);
        int where = 0;
        const std::string w = args.num_fields() >= 2 ? args[2] : "";
        if (w == "RIGHT") where = kRight;
        if (w == "TOP") where = kTop;
        if (w == "BOTTOM") where = kBottom;
        if (w == "RIGHT_BOTTOM") where = kRightBottom;
        else if (where == 0) throw CommandError("need RIGHT, TOP or BOTTOM as parameter for " + verb);
        if (verb == "MOVE") {
            if (where == kRightBottom)
                throw Unreconstructed("MOVE ... RIGHT_BOTTOM: SCENETREE::move_node 0065A210 has no case 4 and leaves the node unlinked from the tree (engine defect, not reproduced)");
            if (contains(*target, base)) return {};  // the target is the source or inside it: move_node does nothing
            Located src;
            locate_address(state.roots, target, src);
            EditNode moving = std::move((*src.list)[src.index]);
            src.list->erase(src.list->begin() + static_cast<std::ptrdiff_t>(src.index));
            // the target address may have moved with the erase: find it again by id
            Located dst;
            locate_by_id(state.roots, base->id, dst);
            EditNode* t = dst.node();
            switch (where) {
                case kBottom: dst.list->insert(dst.list->begin() + static_cast<std::ptrdiff_t>(dst.index) + 1, std::move(moving)); break;
                case kTop: dst.list->insert(dst.list->begin() + static_cast<std::ptrdiff_t>(dst.index), std::move(moving)); break;
                default: t->children.insert(t->children.begin(), std::move(moving)); break;  // RIGHT: first child
            }
            return {};
        }
        // COPY: copy_node 006592C0 = add_node(target, where) + CONTAINER::operator= + copy_node_loop(children); answers #<new>
        // A copy into the source's own subtree: the freshly added node is skipped by copy_node_loop (work_node), so the copy never contains itself.
        EditNode copy;
        {
            std::uint32_t next = state.next_id;
            EditNode src_copy = copy_subtree(*target, next);  // the source as it is now (before the new node exists)
            state.next_id = next;
            copy = std::move(src_copy);
        }
        const std::uint32_t new_id = copy.id;
        Located dst;
        locate_by_id(state.roots, base->id, dst);
        EditNode* t = dst.node();
        switch (where) {
            case kBottom: dst.list->insert(dst.list->begin() + static_cast<std::ptrdiff_t>(dst.index) + 1, std::move(copy)); break;
            case kTop: dst.list->insert(dst.list->begin() + static_cast<std::ptrdiff_t>(dst.index), std::move(copy)); break;
            case kRight: t->children.insert(t->children.begin(), std::move(copy)); break;
            default: t->children.push_back(std::move(copy)); break;  // RIGHT_BOTTOM: add_node case 4
        }
        return "#" + std::to_string(new_id);
    }

    if (verb == "OPEN_ALL") {  // sets `open` on the node and every ancestor
        if (!target) throw CommandError("need container location");
        std::function<bool(std::vector<EditNode>&)> walk = [&](std::vector<EditNode>& list) {
            for (auto& n : list) {
                if (&n == target || walk(n.children)) {
                    edit(n).open = 1;
                    return true;
                }
            }
            return false;
        };
        walk(state.roots);
        return {};
    }
    if (verb == "LOCK_ALL" || verb == "UNLOCK_ALL" || verb == "COLLAPSE" || verb == "OPEN") {  // change_lock_loop / collapse_loop 00658720 / 006586E0 over the whole tree
        const bool on = (verb == "LOCK_ALL" || verb == "OPEN");
        std::function<void(std::vector<EditNode>&)> walk = [&](std::vector<EditNode>& list) {
            for (auto& n : list) {
                if (verb == "LOCK_ALL" || verb == "UNLOCK_ALL") edit(n).locked = on ? 1u : 0u;
                else edit(n).open = on ? 1u : 0u;
                walk(n.children);
            }
        };
        walk(state.roots);
        return {};
    }
    if (verb == "SHOW_ALL" || verb == "HIDE_ALL") {  // show_all_loop: sets `active` of every container
        const bool on = verb == "SHOW_ALL";
        std::function<void(std::vector<EditNode>&)> walk = [&](std::vector<EditNode>& list) {
            for (auto& n : list) {
                edit(n).active = on ? 1u : 0u;
                walk(n.children);
            }
        };
        walk(state.roots);
        return {};
    }
    if (verb == "OPEN_FOLDER") {  // SCENETREE::command 0065BE50: open = atoi != 0 on the node, then collapse_loop 006586E0 over its children
        if (!target) throw CommandError("need container location");
        const bool on = std::atoi(args[0].c_str()) != 0;
        edit(*target).open = on ? 1u : 0u;
        std::function<void(std::vector<EditNode>&)> walk = [&](std::vector<EditNode>& list) {
            for (auto& n : list) {
                edit(n).open = on ? 1u : 0u;
                walk(n.children);
            }
        };
        walk(target->children);
        return {};
    }
    // SEARCH_RESET only sets remember_changed = -1, the mark that makes the next search walk the tree again: nothing of the document changes.
    if (verb == "SEARCH_RESET") return {};
    // The search family keeps a found-container list and the selection (search_for_container and the property searches); INITIALIZE runs
    // initialize_loop over the run time containers. Neither is held by the document layer.
    if (verb == "SEARCH_FOR_CONTAINER_WITH_PROPERTY") return container_property_search(args);
    if (verb == "SEARCH" || verb == "SEARCH_PROPERTY" || verb == "SEARCH_FOR_PROPERTY" || verb == "SEARCH_SELECT_ALL" ||
        verb == "GET_SEARCH_RESULT" || verb == "INITIALIZE")
        throw Unreconstructed("TREE " + verb + " is not reconstructed");
    // Every other verb ends SCENETREE::command with error_cb("invalid command").
    throw CommandError("invalid command");
}

}  // namespace videlicet::scene_edit
