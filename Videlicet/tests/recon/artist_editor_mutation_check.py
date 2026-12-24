"""Mutation check of the A3b tests (editor_pool_tests, artist_editor_tests, plugin_registry_tests, scene_edit_tests): apply one source mutation at a time, rebuild the
tests, expect at least one of them to FAIL, restore the file.
usage (PowerShell, toolchain on PATH): python -I artist_editor_mutation_check.py <repo> [first mutant index] [label|label|...]"""
import os
import shutil
import subprocess
import sys

repo = sys.argv[1]
M = [
    ("src/editor_pool.cpp", 'return answer("EDITOR*" + std::to_string(raw->id));', 'return answer("EDITOR*" + std::to_string(raw->id + 1));', "EDITOR CREATE answers the wrong number"),
    ("src/editor_pool.cpp", "if (hooks_.reference) hooks_.reference(next, +1);\n        if (layer == 6 && hooks_.scene_attached", "if (hooks_.reference) hooks_.reference(next, +2);\n        if (layer == 6 && hooks_.scene_attached", "SET_OBJECT takes two references"),
    ("src/editor_pool.cpp", 'if (!scene) return error("unknown object");', 'if (!scene) return error("unknown scene");', "SET_OBJECT error text"),
    ("src/editor_pool.cpp", 'if (!material) return error("unknown object");', 'if (!material) return error("unknown material");', "MATERIAL editor SET_OBJECT error text"),
    ("src/editor_pool.cpp", 'editor.window = window;\n        return answer(std::to_string(static_cast<unsigned long>(window)));', 'editor.window = window;\n        return answer(std::to_string(static_cast<unsigned long>(window) + 1));', "MATERIAL editor window handle answer"),
    ("src/editor_pool.cpp", '    if (verb == "WINDOW_RESIZE") {\n        if (arguments.size() != 2)', '    if (verb == "WINDOW_RESIZE") {\n        if (arguments.size() != 3)', "MATERIAL editor WINDOW_RESIZE argument count"),
    ("src/editor_pool.cpp", 'nullptr, 16));\n            editor.width = std::atoi(arguments[1].c_str());', 'nullptr, 10));\n            editor.width = std::atoi(arguments[1].c_str());', "MATERIAL editor parent window read as decimal"),
    ("src/editor_pool.cpp", 'if (material) {\n        // create_editor', 'if (false) {\n        // create_editor', "EDITOR CREATE of a material makes no material editor"),
    ("src/editor_pool.cpp", "if (camera <= 0) return answer(\"MULTI\");", "if (camera < 0) return answer(\"MULTI\");", "default camera 0 is not multi"),
    ("src/editor_pool.cpp", 'return answer(std::to_string(static_cast<unsigned long>(window)));  // sprintf("%lu", m_hWnd)', 'return answer(std::to_string(static_cast<unsigned long>(window) + 1));  // sprintf("%lu", m_hWnd)', "window handle answer"),
    ("src/editor_pool.cpp", 'if (verb == "WINDOW_RESIZE") {\n            if (arguments.size() != 2) return error("WINDOW_RESIZE needs width and height as argument");', 'if (verb == "WINDOW_RESIZE") {\n            if (arguments.size() != 3) return error("WINDOW_RESIZE needs width and height as argument");', "WINDOW_RESIZE argument count"),
    ("src/editor_pool.cpp", "std::strtoull(arguments[0].c_str(), nullptr, 16));  // _strtol(..., 16)", "std::strtoull(arguments[0].c_str(), nullptr, 10));  // _strtol(..., 16)", "parent window read as decimal"),
    ("src/editor_pool.cpp", 'case 0x53494445u: editor.window_type = 2; break;  // SIDE', 'case 0x53494445u: editor.window_type = 1; break;  // SIDE', "SIDE is MAIN"),
    ("src/viz_engine.cpp", "if(gui_origin && scene->edit) {edit_dispatch(*scene);return;}", "if(false && scene->edit) {edit_dispatch(*scene);return;}", "SCENE commands do not reach the document"),
    ("src/viz_engine.cpp", "path_inside(target,options.pool) || path_inside(target,options.config_directory) || path_inside(options.save_root,options.pool) ||\n           path_inside(options.save_root,options.config_directory) ||", "false ||", "a save root inside the pool or the configuration directory is accepted"),
    ("src/viz_engine.cpp", "path_inside(options.pool,options.save_root) || path_inside(options.config_directory,options.save_root)", "false || false", "a save root containing the pool is accepted"),
    ("src/viz_engine.cpp", "for(int channel=1;channel<=4;++channel)", "for(int channel=1;channel<=3;++channel)", "three video inputs"),
    ("src/viz_engine.cpp", 'if(verb=="SAVE" && !element.empty() && gui_origin) {save_scene(element);return;}', 'if(verb=="SAVE" && !element.empty() && !gui_origin) {save_scene(element);return;}', "SAVE from the wrong origin"),
    ("src/viz_engine.cpp", 'gui_command("ICON_CHANGED SCENE*"+location);', '(void)0;', "SAVE does not tell the GUI"),
    ("src/scene_edit/tree_ops.cpp", 'out += view(node).open ? " 1}" : " 0}";', 'out += view(node).open ? " 0}" : " 1}";', "open flag inverted in TREE GET"),
    ("src/scene_edit/tree_ops.cpp", "nodes_loop(all, node.children, 0, out);", "(void)0;", "TREE GET skips the children"),
    ("src/scene_edit/container_ops.cpp", 'if (c.alpha) s += "ALPHA ";', "", "PROPERTIES forgets ALPHA"),
    ("src/scene_edit/container_ops.cpp", 'std::string s = c.name + " " + (c.active ? "1 " : "0 ") + (c.locked ? "1 " : "0 ");', 'std::string s = c.name + " " + (c.active ? "1 " : "0 ") + (c.active ? "1 " : "0 ");', "DATA answers active twice"),
    ("src/scene_edit/transformation_ops.cpp", "%f %f %f %f %f %f %f %f %f 0.0 0.0 0.0 %f %f %f %d ", "%f %f %f %f %f %f %f %f %f 0.0 0.0 %f %f %f %d ", "transformation DATA lacks a literal 0.0"),
    ("src/scene_edit/scene_objects.cpp", 'return printf_text("%d ", static_cast<int>(member.byte));', 'return printf_text("%d", static_cast<int>(member.byte));', "clipper flag without its trailing blank"),
    ("src/scene_edit/scene_objects.cpp", "count += targa.foreground_target == 1;", "", "Targa target count ignores the foreground graphics"),
    ("src/scene_edit/scene_editor.cpp", 'text += "{ " + type + " " + where + " } ";', 'text += "{ " + type + " " + where + "} ";', "UNDO answer format"),
    ("src/scene_edit/scene_editor.cpp", "info = args.whole.substr(marker + 2);", "info = args.whole.substr(marker + 1);", "undo info text keeps the marker's angle bracket"),
    ("src/scene_edit/stage_ops.cpp", 'out += "{ #" + std::to_string(stage_director_number(*this, d.name))', 'out += "{ " + std::to_string(stage_director_number(*this, d.name))', "DIRECTOR_DATA without the #"),
    ("src/viz_engine.cpp", "if(plugin->incomplete) {pending(", "if(false) {pending(", "an incomplete registration answers PARAMETER GET"),
    ("src/viz_engine.cpp", "if(wanted==2) for(const auto& plugin:census::plugin_statuses())", "if(false) for(const auto& plugin:census::plugin_statuses())", "catalog mode drops the census plugins without a registration"),
    ("src/plugin_registry.cpp", 'r.incomplete = f.size() >= 6 && f[5] == "1";', "r.incomplete = false;", "the incomplete flag is ignored"),
    ("src/plugin_registry.cpp", 'r.gui_state = f.size() == 7 && f[6] == "1";', "r.gui_state = false;", "the run time GUI state flag is ignored"),
    ("src/scene_edit/function_ops.cpp", "if (schema->gui_state_dynamic)", "if (false)", "DATA GET answers for a plugin with run time GUI state"),
    ("src/scene_edit/function_ops.cpp", 'case 3: out += std::string(" { ") + (p.scalar != 0 ? "1" : "0") + flag_text; break;', 'case 3: out += std::string(" { ") + (p.scalar != 0 ? "0" : "1") + flag_text; break;', "bool DATA item inverted"),
    ("src/scene_edit/function_ops.cpp", "if (schema->hidden[i]) continue;", "if (false) continue;", "DATA GET lists hidden parameters"),
    ("src/plugin_registry.cpp", '" INT %d %d %d"', '" INT %d %d %d "', "INT format"),
    ("src/plugin_registry.cpp", "if (c == '{' || c == '}' || c == '\"' || c == '\\\\') out += '\\\\';", "if (c == '}' || c == '\"' || c == '\\\\') out += '\\\\';", "string escape forgets the opening brace"),
    # A4a: scene level commands and the editors' handlers
    ("src/viz_engine.cpp", 'if(part.empty() || part=="." || part==".." || !valid_pool_folder_name(part)', 'if(part.empty() || part=="." || !valid_pool_folder_name(part)', "a .. location is accepted for SAVE_AS"),
    ("src/viz_engine.cpp", 'if(prefix_checked) {fail("invalid location as parameter");return;}', "(void)0;", "SAVE_AS accepts a target without the pool prefix"),
    ("src/viz_engine.cpp", 'gui_command("ICON_CHANGED SCENE*"+target);', "(void)0;", "SAVE_AS does not announce the target icon"),
    ("src/viz_engine.cpp", "if(std::filesystem::is_regular_file(saved,error)) return saved;", "if(false) return saved;", "a saved scene does not shadow the pool file"),
    ("src/viz_engine.cpp", 'answer("SCENE*"+location);', 'answer(location);', "SCENE NEW answers without the pool"),
    ("src/viz_engine.cpp", "options.save_root.empty()?std::filesystem::path():options.save_root/directory)", "std::filesystem::path())", "the database listing ignores the saved scenes"),
    ("src/viz_engine.cpp", 'if(verb=="NEW" && element.empty() && gui_origin && arguments[0].empty())', 'if(verb=="NEW" && element.empty() && !gui_origin && arguments[0].empty())', "SCENE NEW from the wrong origin"),
    ("src/scene_edit/scene_ops.cpp", 's.enable_shadows != 0 ? "6" : "8"', 's.enable_shadows != 0 ? "8" : "6"', "NUMBER_OF_MASK_BITS swapped"),
    ("src/scene_edit/container_ops.cpp", 'return std::to_string(containers) + " 0 0";', 'return std::to_string(containers + 1) + " 0 0";', "STATISTICS counts a container too many"),
    ("src/scene_edit/material_ops.cpp", 'f6(static_cast<double>(m.alpha) * 100.0) + " " + std::to_string(m.enlighted ? 1 : 0)', 'f6(static_cast<double>(m.alpha) * 10.0) + " " + std::to_string(m.enlighted ? 1 : 0)', "Material DATA alpha not in percent"),
    ("src/scene_edit/texture_ops.cpp", 's += "MEMORY QUALITY ";', 's += "MEMORY ";', "INVALID_BUTTONS forgets QUALITY"),
    ("src/scene_edit/slot_ops.cpp", "w.track_container_active = Flag(true);", "w.track_container_active = Flag(false);", "tracking a container does not switch it on"),
    ("src/scene_edit/geometry_ops.cpp", 'case 2: return std::string("TEXT");', 'case 2: return std::string("IMAGE");', "geometry type 2 is not TEXT"),
    ("src/scene_edit/text_ops.cpp", 'return std::string(m.text_box_show[m.command_container] ? "1" : "0");', 'return std::string("0");', "TBOX SHOW GET ignores the flag"),
    # A4b: the scene objects (tests/scene_objects_tests.cpp), the engine's configuration reads and plugin groups (artist_link_tests, artist_editor_tests)
    ("src/scene_edit/object_ops.cpp", "if (limit != 0 && n > limit) continue;", "if (false) continue;", "ClipperTarget takes planes above 6"),
    ("src/scene_edit/object_ops.cpp", "to.fovy = from.fovy;\n    to.show = from.show;", "to.fovy = from.fovy;", "Projector operator= forgets show"),
    ("src/scene_edit/object_ops.cpp", "void assign_projection_target(ProjectionTargetDoc& to, const ProjectionTargetDoc& from) { to.layer = from.layer; }", "void assign_projection_target(ProjectionTargetDoc& to, const ProjectionTargetDoc& from) { (void)to; (void)from; }", "ProjectionTarget operator= copies nothing"),
    ("src/scene_edit/object_ops.cpp", "void assign_shadow_caster(ShadowCasterDoc& to, const ShadowCasterDoc& from) { to = from; }", "void assign_shadow_caster(ShadowCasterDoc& to, const ShadowCasterDoc& from) { to.layer = from.layer; }", "ShadowCaster operator= copies only the layer"),
    ("src/scene_edit/object_ops.cpp", "float limited_weight(float v) { return v > 10.0f ? 10.0f : v; }", "float limited_weight(float v) { return v > 100.0f ? 100.0f : v; }", "handle weight limit 10 -> 100"),
    ("src/scene_edit/object_ops.cpp", "h.right_angle = static_cast<float>(-0.0 - v);\n            }\n            return {};\n        }\n        if (verb != \"GET\") throw CommandError(\"Location LEFT_BIAS", "h.right_angle = static_cast<float>(v);\n            }\n            return {};\n        }\n        if (verb != \"GET\") throw CommandError(\"Location LEFT_BIAS", "locked handle: the right angle is not mirrored"),
    ("src/scene_edit/object_ops.cpp", 'if (v < 0.0) throw CommandError("LEFT_WEIGHT must be higher than 0.0");', "", "negative LEFT_WEIGHT accepted"),
    ("src/scene_edit/object_ops.cpp", "constexpr double kRadians = 3.14159265358979323846 / 180.0;", "constexpr double kRadians = 3.14159265358979323846 / 90.0;", "handle angle radians factor"),
    ("src/scene_edit/camera_light_ops.cpp", 'throw CommandError("invalid command");  // CUTOFF', 'return {};  // CUTOFF', "light CUTOFF is accepted silently"),
    ("src/scene_edit/camera_light_ops.cpp", "m.rotate_y(c.pan);\n    m.rotate_x(c.tilt);", "m.rotate_x(c.tilt);\n    m.rotate_y(c.pan);", "Update_Direction rotates in the other order"),
    ("src/scene_edit/camera_light_ops.cpp", "cam.fovy = v > 100.0f ? 100.0f :", "cam.fovy = v > 90.0f ? 90.0f :", "ZOOM upper clamp 100 -> 90"),
    ("src/scene_edit/camera_light_ops.cpp", "const float cx = f32(half_size(output_size) * static_cast<double>(percent) / 100.0);", "const float cx = f32(half_size(output_size) * static_cast<double>(percent) / 50.0);", "camera centre shift pixel conversion"),
    ("src/scene_edit/camera_light_ops.cpp", "if (v < low) v = low;\n            if (v > high) v = high;", "if (v < low) v = low;", "light EXPONENT has no upper limit"),
    ("src/scene_edit/scene_setup_ops.cpp", "const float v = value > out ? out : value;\n        in = v;", "const float v = value;\n        in = v;", "clip in is not limited by the out point"),
    ("src/scene_edit/scene_setup_ops.cpp", "if (cue > v) cue = v;\n    }\n    void set_cue", "}\n    void set_cue", "moving the out point leaves the cue behind"),
    ("src/scene_edit/scene_setup_ops.cpp", "cue = v <= out ? v : out;", "cue = v;", "clip cue is not limited by the out point"),
    ("src/scene_edit/scene_setup_ops.cpp", "const int has_clip = index >= 2 ? 1 : 0;", "const int has_clip = index >= 1 ? 1 : 0;", "Targa channel 2 has a clip"),
    ("src/scene_edit/scene_setup_ops.cpp", "member = f32(atof_of(args[0]) / 100.0);", "member = f32(atof_of(args[0]) / 10.0);", "Targa percent members scale"),
    ("src/scene_edit/scene_objects.cpp", "to.exponent = from.exponent;", "", "light copy forgets the exponent"),
    ("src/scene_edit/scene_objects.cpp", "to.reverse_plane = from.reverse_plane;", "", "clipper copy forgets reverse"),
    ("src/scene_edit/scene_objects.cpp", "to.cx_percent = camera_center_percent(from.cx_percent, config.output_size_x);", "to.cx_percent = from.cx_percent * 2.0f;", "camera copy centre shift conversion"),
    ("src/scene_edit/container_ops.cpp", "std::get<GeometryDoc>(c.geometry->object).type == 3) return;", "std::get<GeometryDoc>(c.geometry->object).type == 4) return;", "SHADOW_RECEIVER is_3d gate: picture type"),
    ("src/scene_edit/container_ops.cpp", "            s->active = 1;\n            if (source) {", "            s->active = 0;\n            if (source) {", "a created object is inactive"),
    ("src/editor_pool.cpp", 'if (word == "CAMERA") editor.hud |= 1u;', 'if (word == "CAMERA") editor.hud |= 2u;', "HUD SET CAMERA sets the wrong bit"),
    ("src/editor_pool.cpp", 'editor.center_shift_marker = verb == "SHOW" ? 1 : 0;', 'editor.center_shift_marker = verb == "SHOW" ? 0 : 1;', "CSC SHOW hides the marker"),
    ("src/viz_engine.cpp", 'location[3]=="SAFE_AREA" || location[3]=="TITLE_AREA" || location[3]=="AUDIO"', 'location[3]=="TITLE_AREA" || location[3]=="AUDIO"', "SAFE_AREA is not routed to the configuration reads"),
    ("src/viz_engine.cpp", 'text+=" { BUILT_IN*SHADER*"+plugin.name+" "+plugin.folder+" } ";', 'text+=" { BUILT_IN*SHADER*"+plugin.name+" "+plugin.folder+"} ";', "SHADER GET_BUILT_IN_GROUPS format"),
    ("src/viz_engine.cpp", '{fail("SHADER needs command GET_BUILT_IN or GET_BUILT_IN_GROUPS");return;}', '{pending("SHADER location");return;}', "SHADER with an unknown command"),
    ("src/viz_engine.cpp", 'text+=" { BUILT_IN*FUNCTION*"+plugin.name+" "+plugin.folder+" } ";', 'text+=" { BUILT_IN*FUNCTION*"+plugin.name+" } ";', "FUNCTION GET_BUILT_IN_GROUPS lacks the folder"),
    ('src/scene_edit/viewport.cpp', 'const float angle = f32(static_cast<double>(drag.start.pan) - pan_delta);', 'const float angle = f32(static_cast<double>(drag.start.pan) + pan_delta);', 'pan follows the mouse the wrong way'),
    ('src/scene_edit/viewport.cpp', '* 0.1 + static_cast<double>(drag.start.tilt));', '* -0.1 + static_cast<double>(drag.start.tilt));', 'tilt follows the mouse the wrong way'),
    ('src/scene_edit/viewport.cpp', 'const float pan_angle = f32(static_cast<double>(dx) * 0.3);', 'const float pan_angle = f32(static_cast<double>(dx) * 0.5);', 'orbit angle factor'),
    ('src/scene_edit/viewport.cpp', 'const float factor = f32(1.0 - static_cast<double>(dx) * 0.005);', 'const float factor = f32(1.0 - static_cast<double>(dx) * 0.01);', 'orbit dolly factor'),
    ('src/scene_edit/viewport.cpp', 'case 4: ox = 0; oy = 0; break;', 'case 4: ox = 0; oz = 0; break;', 'right button moves y instead of z'),
    ('src/scene_edit/viewport.cpp', 'out.fovy = v > 100.0f ? 100.0f :', 'out.fovy = v > 99.0f ? 99.0f :', 'fovy upper clamp'),
    ('src/scene_edit/viewport.cpp', 'yrot = -f32(std::atan2(static_cast<double>(v.x), static_cast<double>(v.z)));', 'yrot = f32(std::atan2(static_cast<double>(v.x), static_cast<double>(v.z)));', 'get_rotations pan sign'),
    ('src/scene_edit/viewport.cpp', 'static_cast<double>(2 * (height - y)) / static_cast<double>(height) - 1.0', 'static_cast<double>(2 * y) / static_cast<double>(height) - 1.0', 'UNPROJECT does not flip y'),
    ('src/scene_edit/viewport.cpp', 'rotate_axis(r, steps.x, vx);', 'rotate_axis(r, steps.x, vy);', 'trackball turns about the wrong axis'),
    ('src/scene_edit/viewport.cpp', '    if (c.reverse_rotation_order) {\n        m.rotate_z(c.rotation.z);', '    if (!c.reverse_rotation_order) {\n        m.rotate_z(c.rotation.z);', 'container matrix rotation order'),
    ('src/scene_edit/viewport.cpp', 'if (edited_number != 0 && (param_ & 8) == 0) {', 'if (edited_number != 0 && (param_ & 8) != 0) {', 'an edited ancestor wins without the F key'),
    ('src/scene_edit/viewport.cpp', 'if (keys & key::f) param_ |= 8u;', '', 'the F key is ignored'),
    ('src/scene_edit/viewport.cpp', 'if (std::abs(static_cast<int>(mx - mouse_pos_.x)) <= std::abs(static_cast<int>(my - mouse_pos_.y))) mx = mouse_pos_.x;', 'if (std::abs(static_cast<int>(mx - mouse_pos_.x)) >= std::abs(static_cast<int>(my - mouse_pos_.y))) mx = mouse_pos_.x;', 'Shift locks the axis that moved more'),
    ('src/scene_edit/viewport.cpp', 'const bool snap = (view.flags & 0x10u) != 0;', 'const bool snap = (view.flags & 0x20u) != 0;', 'snap uses the grid flag'),
    ('src/scene_edit/viewport.cpp', '(x - saved_x_) * 0.004999999888241291', '(saved_x_ - x) * 0.004999999888241291', 'depth move direction'),
    ('src/scene_edit/viewport.cpp', 'if (number != 0 && row && rows_[*row].locked) break;', 'if (false) break;', 'locked containers move'),
    ('src/scene_edit/viewport.cpp', 'if (now_ - timer_start_ < 0.2) return out;', 'if (now_ - timer_start_ < 0.02) return out;', 'the 0.2 s drag delay'),
    ('src/scene_edit/viewport.cpp', '            if (number != 0) {\n                remember_end();', '            if (number != 0) {', 'the release does not close the undo step'),
    ('src/scene_edit/viewport.cpp', 'if (action_ >= camera_direction && action_ <= camera_zoom) {', 'if (action_ > camera_direction && action_ <= camera_zoom) {', 'a key release does not close the direction step'),
    ('src/scene_edit/viewport.cpp', 'services_.gui(container_location(number) + " TRANSFORMATION");', 'services_.gui(container_location(number) + " TRANSFORMATIO");', 'TRANSFORMATION message text'),
    ('src/scene_edit/viewport_ops.cpp', 'row.locked = parent_locked || container.locked != 0;', 'row.locked = container.locked != 0;', 'ancestor locks are ignored'),
    ('include/videlicet/pick.hpp', 'return (rgb[2] >> 4) + (rgb[1] & 0xF0u) + 16u * (rgb[0] & 0xF0u);', 'return (rgb[2] >> 3) + (rgb[1] & 0xF0u) + 16u * (rgb[0] & 0xF0u);', 'pick id decode'),
    ('include/videlicet/pick.hpp', 'static_cast<std::uint8_t>(16u * (p >> 8))', 'static_cast<std::uint8_t>(8u * (p >> 8))', 'pick colour of the high nibble'),
    ('include/videlicet/pick.hpp', 'for (int side = 3; side <= 9; side += 2) {', 'for (int side = 3; side <= 7; side += 2) {', 'the 9 x 9 search stops at 7 x 7'),
    ('include/videlicet/pick.hpp', 'if (const auto hit = at(x - half, y - half + row)) return hit;\n            if (const auto hit = at(x + half, y - half + row)) return hit;', 'if (const auto hit = at(x + half, y - half + row)) return hit;\n            if (const auto hit = at(x - half, y - half + row)) return hit;', 'ring order: right column first'),
    ('src/render.cpp', 'for(const auto& node:opaque) pick_item(items[node.container],false);', '', 'the picking pass skips the opaque nodes'),
    ('src/render.cpp', 'buffer.width=width;buffer.height=height;buffer.view_projection=sort_projection;', 'buffer.width=width;buffer.height=height;', 'the picking pass loses the camera matrix'),
    ('src/viz_engine.cpp', 'const int y=editor.height-std::atoi(arguments[2].c_str());', 'const int y=std::atoi(arguments[2].c_str());', 'DROP does not flip y'),
    ('src/editor_overlay.cpp', 'if (s.group) glColor4f(1, 1, 0.5f, 1); else glColor4f(0, 1, 0, 1);', 'if (s.group) glColor4f(0, 1, 0, 1); else glColor4f(1, 1, 0.5f, 1);', 'bounding box colours swapped'),
    ('src/editor_overlay.cpp', '(100.0 - static_cast<double>(size_percent)) * 0.5 * 0.01', '(100.0 - static_cast<double>(size_percent)) * 0.5 * 0.02', 'area margin'),
    ('src/editor_overlay.cpp', 'static_cast<double>(lo) * 1.200000047683716 + centre', 'static_cast<double>(lo) * 1.1 + centre', 'axis length factor'),
    ('src/editor_pool.hpp', 'unsigned flags = 0x24;', 'unsigned flags = 0x04;', 'a new editor starts without the grid flag'),
    ('src/scene_edit/viewport.cpp', '        case 0:\n            x = x + static_cast<float>(-dx) / v4;', '        case 0:\n            x = x + static_cast<float>(dx) / v4;', 'FRONT pan follows the mouse the wrong way'),
    ('src/scene_edit/viewport.cpp', 'z = static_cast<float>(z + static_cast<double>(static_cast<float>(dy) / v5));', 'z = static_cast<float>(z + static_cast<double>(static_cast<float>(-dy) / v5));', 'TOP pan moves the wrong way in depth'),
    ('src/scene_edit/viewport.cpp', '        if (a < 10 || b < 10) {\n            a = 6;\n            b = 5;', '        if (a < 5 || b < 5) {\n            a = 6;\n            b = 5;', 'a tiny zoom rectangle is not replaced by 6 x 5'),
    ('src/scene_edit/viewport.cpp', 'const double v7 = w * 0.2000000029802322;', 'const double v7 = w * 0.25;', 'Z / X key zoom rectangle margin'),
    ('src/scene_edit/viewport.cpp', '            m.rotate_y(180.0f);\n            m.translate(f32(-0.0 - x), f32(-0.0 - y), 5000.0f);', '            m.translate(f32(-0.0 - x), f32(-0.0 - y), 5000.0f);', 'BACK view is not turned round'),
    ('src/scene_edit/viewport.cpp', '            m.translate(5000.0f, f32(-0.0 - y), f32(-0.0 - z));', '            m.translate(-5000.0f, f32(-0.0 - y), f32(-0.0 - z));', 'LEFT view looks from the wrong side'),
    ('src/scene_edit/viewport.cpp', 'count++ % 2 != 0 ? 2 : 1});\n    count = 0;\n    for (int g = size; static_cast<double>(top)', 'count++ % 2 != 0 ? 1 : 2});\n    count = 0;\n    for (int g = size; static_cast<double>(top)', 'grid shades alternate the wrong way'),
    ('src/scene_edit/viewport.cpp', '!(static_cast<double>(static_cast<float>(size)) > grid.min_grid_size && grid.min_grid_size < 100.0)', '!(static_cast<double>(static_cast<float>(size)) > grid.min_grid_size)', 'the grid is drawn although the view is zoomed far out'),
    ('src/scene_edit/viewport.cpp', 'const float near_side = f32(5000.0 - camera.near_plane - 1.0);', 'const float near_side = f32(5000.0 - camera.near_plane);', 'zoom rectangle plane distance'),
    ('src/scene_edit/viewport.cpp', '            } else if ((keys & key::c) || !perform_picking(view, x, y)) {', '            } else if (!perform_picking(view, x, y)) {', 'the C key does not pan over a container'),
    ('src/scene_edit/viewport.cpp', 'if (view.editor_type == 1) param_ = (key_pressed_ & key::left_alt) ? (param_ | 4u) : (param_ & ~4u);', 'if (view.editor_type == 1) param_ = (key_pressed_ & key::left_alt) ? (param_ & ~4u) : (param_ | 4u);', 'Alt toggles the snap the wrong way in a side view'),
    ('src/scene_edit/viewport.cpp', 'view.viewing->zoom_to_value(event.virtual_key == 88 ? 2 : 1);', 'view.viewing->zoom_to_value(event.virtual_key == 88 ? 1 : 2);', 'X zooms in and Z zooms out'),
    ('src/scene_edit/viewport.cpp', '        case zoom_in_rectangle:\n            if (view.viewing) view.viewing->zoom_to_rectangle(1);', '        case zoom_in_rectangle:\n            if (view.viewing) view.viewing->zoom_to_rectangle(2);', 'the zoom-in rectangle zooms out'),
    ('src/scene_edit/viewport.cpp', '            if (view.viewing) view.viewing->move_viewport(x - saved_x_, y - saved_y_);', '            if (view.viewing) view.viewing->move_viewport(x - pressed_x_, y - pressed_y_);', 'pan uses the offset from the press instead of the last event'),
    ('include/videlicet/viewing_state.hpp', '    state.top = 500.0f;', '', 'GRID HOME does not reset the zoom'),
    ('src/editor_pool.cpp', 'editor.viewing_camno = which == "FRONT" ? 0 : which == "BACK" ? 1 : which == "LEFT" ? 2 : which == "RIGHT" ? 3 : which == "TOP" ? 4 : 5;', 'editor.viewing_camno = which == "FRONT" ? 0 : which == "BACK" ? 1 : which == "LEFT" ? 2 : which == "RIGHT" ? 3 : which == "TOP" ? 5 : 4;', 'TOP and BOTTOM swapped'),
    ('src/viz_engine.cpp', '            if(editor.flags&0x20) {\n                const auto grid=viewport::side_grid(camera);', '            if(true) {\n                const auto grid=viewport::side_grid(camera);', 'GRID SHOW 0 still draws the grid'),
    ('src/viz_engine.cpp', '                editor.viewing[std::size_t(editor.viewing_camno)].zooming=camera.zooming;\n', '', 'the zoom rectangle does not remember that it was drawn'),
    ('src/render.cpp', '        camera.projection=2;camera.near_clip=selection.view_override->near_clip;', '        camera.near_clip=selection.view_override->near_clip;', 'the side view is drawn with a perspective projection'),
    ('src/render.cpp', '    if(selection.underlay) {selection.underlay();glMatrixMode(GL_MODELVIEW);glLoadIdentity();}', '', 'the underlay is never drawn'),
    ('src/editor_overlay.cpp', '{{0.6f, 1.0f, 0.6f}, {0.2f, 0.2f, 0.2f}, {0.5f, 0.5f, 0.5f}}', '{{0.6f, 1.0f, 0.6f}, {0.5f, 0.5f, 0.5f}, {0.2f, 0.2f, 0.2f}}', 'grid colours swapped'),
    ('src/editor_overlay.cpp', '        glColor3f(1.0f, 0.2f, 0.2f);\n        glBegin(GL_LINE_LOOP);', '        glColor3f(1.0f, 0.5f, 0.2f);\n        glBegin(GL_LINE_LOOP);', 'zoom rectangle colour'),
    ('src/viz_engine.cpp', 'if(options.editor_windows.visible && !options.editor_windows.visible(editor->window)) continue;  // stays dirty: drawn when it is shown', '', 'a window that is not visible is drawn'),
    # A5: the Stage editor's playback on the editors' render model (tests/stage_playback_tests.cpp)
    ("src/viz_engine.cpp", "if(scene->view_playing && scene->view) {", "if(false && scene->view) {", "the editors' stage does not advance with the fields"),
    ("src/viz_engine.cpp", "pose_drawn->second==scene->view_pose_stamp) continue;", "true) continue;", "a moved stage does not redraw the editor windows"),
    ("src/viz_engine.cpp", "if(director<scene.view->directors().size()) scene.view->show_director(director,seconds);", "(void)0;", "an edit rewinds the stage of the editors"),
    ("src/viz_engine.cpp", 'std::snprintf(text,sizeof text,"%f",instance.playback(index).timeline());', 'std::snprintf(text,sizeof text,"%.3f",instance.playback(index).timeline());', "GET_TIMELINE prints %.3f"),
    ("src/viz_engine.cpp", "scene.view_shown[d]=scene.view->playback(d).timeline();", "(void)0;", "the time of a SHOW is not remembered"),
    # the window placement of the host (tests/artist_window_tests.cpp)
    ("include/videlicet/window_clamp.hpp", "window.x = std::max(work.x, std::min(window.x, work.x + work.w - window.w));", "window.x = std::max(work.x, window.x);", "the right edge of a window can run off the monitor"),
    ("include/videlicet/window_clamp.hpp", "window.y = std::max(work.y, std::min(window.y, work.y + work.h - window.h));", "window.y = std::max(work.y, window.y);", "the bottom edge of a window can run off the monitor"),
    ("include/videlicet/window_clamp.hpp", "window.w = std::max(1, std::min(window.w, work.w));", "window.w = std::max(1, window.w);", "a window wider than the work area keeps its width"),
    ("include/videlicet/window_clamp.hpp", "window.h = std::max(1, std::min(window.h, work.h));", "window.h = std::max(1, window.h);", "a window higher than the work area keeps its height"),
    ("include/videlicet/window_clamp.hpp", "if (area > best_area) {", "if (area >= best_area) {", "a tie between monitors goes to the last one"),
    ("include/videlicet/window_clamp.hpp", "if (best_area > 0) return best;", "", "a straddling window goes to the nearest centre instead of the larger overlap"),
    ("include/videlicet/window_clamp.hpp", "const double scale = std::min(static_cast<double>(max_width) / width, static_cast<double>(max_height) / height);", "const double scale = std::max(static_cast<double>(max_width) / width, static_cast<double>(max_height) / height);", "the preview does not fit the box"),
    # A5: the stage objects of the Stage editor (tests/stage_data_tests.cpp)
    ("src/scene_edit/stage_data.cpp", "} else if (next_old < free_old.size()) {", "} else if (false) {", "a key whose time changed gets a new system number"),
    ("src/scene_edit/scene_editor.cpp", "if (f.size() >= 2 && f.front() == '{' && f.back() == '}') f = f.substr(1, f.size() - 2);", "", "a braced first element of REMEMBER_START is not an object"),
    ("src/scene_edit/scene_editor.cpp", "if (auto stage_object = describe_stage_object(*this, text)) return stage_object;", "", "UNDO does not name a stage object"),
    ("src/scene_edit/stage_data.cpp", "m.stage_rt->next = m.state.next_id + 500000u;", "m.stage_rt->next = m.state.next_id + 10000000u;", "stage numbers outside the editing session's number range"),
    # A6a: the database pools (tests/pool_store_tests.cpp)
    ("src/pool_store.cpp", "if (!(location.empty() || folder_exists(location)) || folder_exists(join(location, name)) || object_exists(join(location, name)))", "if (!(location.empty() || folder_exists(location)) || object_exists(join(location, name)))", "ADD_GROUP accepts an existing folder"),
    ("src/pool_store.cpp", "const auto destination = join(target, name);\n    if (object_exists(destination)) return failure(\"could not copy\");", "const auto destination = target;\n    if (object_exists(destination)) return failure(\"could not copy\");", "COPY_GROUP copies onto the target instead of into it"),
    ("src/pool_store.cpp", "if (folder_in_pool(location)) return failure(\"Videlicet: moving the folder \"", "if (false) return failure(\"Videlicet: moving the folder \"", "MOVE_GROUP of a pool folder is accepted"),
    ("src/pool_store.cpp", "if (in_pool) return failure(\"Videlicet: deleting the folder \"", "if (false) return failure(\"Videlicet: deleting the folder \"", "DELETE of a pool folder is accepted"),
    ("src/pool_store.cpp", "if (!is_file(mine)) return failure(\"Videlicet: deleting \" + location + \" is refused: it is a file of the read only pool\");", "if (false) return failure(\"\");", "DELETE of a pool object is accepted"),
    ("src/pool_store.cpp", "if (!fs::remove(overlay_ / location, ec) || ec) return answered(\"NOT_EMPTY\");", "fs::remove_all(overlay_ / location, ec);", "DELETE of a folder with files removes it"),
    ("src/pool_store.cpp", "if (const auto icon = sidecar_file(location, \".icon\")) fs::copy_file(*icon, overlay_ / (target + \".icon\"), fs::copy_options::overwrite_existing, ec);  // failure ignored", "", "COPY leaves the icon behind"),
    ("src/pool_store.cpp", "if (key != \"{}\") assets().add_object_to_key(key, location);", "assets().add_object_to_key(key, location);", "KEY_SET makes {} a key"),
    ("src/pool_store.cpp", "std::sort(found.begin(), found.end(), [](const std::string& a, const std::string& b) { return a < b; });", "", "SEARCH does not sort"),
    ("src/pool_store.cpp", "if (lower(keys_[i].key) == lower(key)) return static_cast<int>(i);", "if (keys_[i].key == key) return static_cast<int>(i);", "keys compare case sensitive"),
    ("src/pool_store.cpp", "keys_[i] = keys_.back();\n            keys_.pop_back();\n        }\n    }\n    return_key_ = -1;", "keys_.erase(keys_.begin() + static_cast<std::ptrdiff_t>(i));\n            --i;\n        }\n    }\n    return_key_ = -1;", "Delete_Object revisits the replaced key"),
    ("src/pool_store.cpp", "if (v3 == '*') goto star;", "if (v3 == '*') return true;", "MatchString: * matches without looking at the rest"),
    ("src/pool_store.cpp", "if (!(target.empty() || folder_exists(target))) {\n        // _frename", "if (false) {\n        // _frename", "MOVE_GROUP onto a folder that does not exist is accepted"),
    ("src/pool_store.cpp", "assets().rename_object(location, target);  // Asset::Rename_Object: memory only", "", "MOVE does not rename the object in the key database"),
    ("src/viz_engine.cpp", "if(!gui_origin) {pending(pool+\" \"+verb+\" (database file operation)\");return true;}\n        const bool scene=pool==\"SCENE\";", "const bool scene=pool==\"SCENE\";", "a TCP command writes into the pools"),
    ("src/viz_engine.cpp", "if(text.size()>pool.size()+1 && text.compare(0,pool.size()+1,pool+\"*\")==0) return text.substr(pool.size()+1);", "if(text.size()>pool.size()+1) return text.substr(pool.size()+1);", "the pool prefix of a COPY target is not checked"),
    ("src/viz_engine.cpp", "if(verb==\"IS_CHANGED\") {answer(material->saved<material->changed?\"1\":\"0\");return;}", "if(verb==\"IS_CHANGED\") {answer(\"0\");return;}", "a changed material is not changed"),
    ("src/viz_engine.cpp", "material->saved=material->changed;\n                gui_command(\"ICON_CHANGED MATERIAL*\"+element);", "gui_command(\"ICON_CHANGED MATERIAL*\"+element);", "SAVE leaves the material changed"),
    ("src/viz_engine.cpp", "if(!held->pool_location.empty()) {apply(store.copy_object(held->pool_location,*target));return;}", "", "a referenced geometry is saved as an inline one"),
    ("src/viz_engine.cpp", "if(pixels[i*4+3]!=pixels[(i-1)*4+3]) {has_alpha=true;break;}", "if(pixels[i*4+3]!=255) {has_alpha=true;break;}", "the alpha test compares with opaque"),
    ("src/viz_engine.cpp", "if(c==' ' || c=='*' || c=='~' || c=='$' || c=='|' || c=='?' || c=='@' || c=='&') c='_';", "if(c=='*' || c=='~' || c=='$' || c=='|' || c=='?' || c=='@' || c=='&') c='_';", "a space stays in an imported image's name"),
    ("src/viz_engine.cpp", "case 1: if(edited>=0) pointer=edited+1;break;", "case 1: if(edited>=0) pointer=edited;break;", "TREE SEARCH NEXT stays on the edited container"),
    ("src/viz_engine.cpp", "case 3: pointer=count-1;break;\n        }", "case 3: pointer=0;break;\n        }", "TREE SEARCH LAST selects the first"),
    ("src/viz_engine.cpp", "if(scene.search_remembered!=scene.edit_generation) {", "if(true) {", "TREE SEARCH rebuilds the list every time"),
    ("src/viz_engine.cpp", "if(!path_inside(path,import_root())) return", "if(false) return", "an import source outside the import directory is read"),
    ("src/editor_pool.cpp", "|| type.rfind(\"IMAGE*\", 0) == 0) {", "|| type.rfind(\"IMAGE*\", 0) == 1) {", "EDITOR CREATE of a pool image is an invalid location"),
    ("src/viz_engine.cpp", 'std::string text="Pool: MATERIAL ";', 'std::string text="Pool: MATERIAL";', "MATERIAL INFO lacks the blank after the pool name"),
    # A6b: TGA import (tests/tga_image_tests.cpp, pool_store_tests), the importable names, IMAGE PREVIEW, the configuration commands and the archive format
    ("src/tga_image.cpp", "case 1: x = w - number % w - 1; y = number / h; break;", "case 1: x = w - number % w - 1; y = number / w; break;", "TGA origin 1 divides by the width"),
    ("src/tga_image.cpp", "constexpr double kFive = 8.225799560546875;", "constexpr double kFive = 8.0;", "TGA 5 bit channel scale"),
    ("src/tga_image.cpp", "if (bits == 15 || (bits == 16 && alphabits == 1)) {", "if (bits == 15) {", "TGA 16 bit with an alpha bit is read as 565"),
    ("src/tga_image.cpp", "pixel |= 0xFF000000u;", "(void)pixel;", "TGA 24 bit pixels have no alpha 255"),
    ("src/tga_image.cpp", "count = (header & 0x7Fu) + 1;\n                for", "count = (header & 0x7Fu);\n                for", "TGA raw packet one pixel short"),
    ("src/tga_image.cpp", "if (cmap_first != 0) in.skip(std::size_t(entry_bytes) * cmap_first);", "", "TGA colormap first entry is not skipped"),
    ("src/tga_image.cpp", "if (bytes_per_pixel == 0) bytes_per_pixel = 1;", "", "TGA bits per pixel 0 reads nothing"),
    ("src/tga_image.cpp", "if (rgba[i * 4 + 3] != rgba[(i - 1) * 4 + 3]) return true;", "if (rgba[i * 4 + 3] != 255) return true;", "the alpha test compares with opaque (TGA)"),
    ("src/viz_engine.cpp", 'const bool tga=lowered.find(".tga")!=std::string::npos;  // import_picture: strstr(input_file, ".tga" / ".TGA")', 'const bool tga=lowered.find(".tgb")!=std::string::npos;  // import_picture: strstr(input_file, ".tga" / ".TGA")', "a TGA file is not imported"),
    ("src/viz_engine.cpp", 'has(".dxf")||has(".DXF")||', "", "dxf files are not importable objects"),
    ("src/viz_engine.cpp", 'if(in.gcount()==15 && std::strncmp(head,"#VRML V2.0",10)==0)', 'if(in.gcount()>=10 && std::strncmp(head,"#VRML V2.0",10)==0)', "a short VRML file is importable"),
    ("src/viz_engine.cpp", 'if(extension=="xsi" || extension=="XSI") return "SCENE "+object;', "", "xsi files are not importable scenes"),
    ("src/viz_engine.cpp", 'answer(kind.empty()?std::string("0"):kind);', 'answer(kind.empty()?std::string():kind);', "IS_IMPORTABLE of an unknown file answers nothing"),
    ("src/viz_engine.cpp", 'fail("file is not importable");return;}  // Scenepool::command', 'fail("not importable");return;}  // Scenepool::command', "SCENE IMPORT error text"),
    ("src/viz_engine.cpp", "answer(file.generic_string());\n        } catch(const std::exception&) {fail(\"preview failed\");}", "answer(\"./data/tmp/preview.icon\");\n        } catch(const std::exception&) {fail(\"preview failed\");}", "IMAGE PREVIEW answers the original relative name"),
    ("src/viz_engine.cpp", 'if(verb=="FTP") {pending(', 'if(verb=="FTPX") {pending(', "MAIN FTP is an unknown command"),
    ("src/cfg_command.cpp", 'else if (c.cmd == "RESET") c.d.multicast_ip = "224.1.1.1";', 'else if (c.cmd == "RESET") c.d.multicast_ip = "224.1.1.2";', "MULTICAST_IP RESET default"),
    ("src/cfg_command.cpp", "if (n <= 0x13) {", "if (n <= 0x12) {", "CLOCK_FORMAT 20 is out of range"),
    ("src/cfg_command.cpp", "if (c.GET()) {replace_all_slashes(field);c.ans(field);return;}", "if (c.GET()) {c.ans(field);return;}", "a path GET keeps the backslashes"),
    ("src/cfg_data.cpp", 'w.line("FrameThresholdInMS", d.bg_frame_threshold_ms);', "", "Save forgets FrameThresholdInMS"),
    ("src/cfg_data.cpp", 'if (has(line, "FrameThresholdInMS")) d.bg_frame_threshold_ms = to_int(value_of(line));', "", "Load forgets FrameThresholdInMS"),
    ("src/viz_engine.cpp", "const std::string group=collapse_slashes(group_text);\n            auto& store=store_of(pool,directory);", "const std::string group=group_text;\n            auto& store=store_of(pool,directory);", "a doubled slash in an archive location is not collapsed"),
    ("src/viz_engine.cpp", "if(!path_inside(target,options.save_root) || path_inside(target,options.pool) || path_inside(target,options.config_directory)) {\n            refusal=\"the archive", "if(false) {\n            refusal=\"the archive", "an archive outside the save root is written"),
    ("src/viz_engine.cpp", "if(arguments.fields()==0) {fail(\"need file to preview as parameter\");return;}", "if(false) {fail(\"need file to preview as parameter\");return;}", "IMAGE PREVIEW without a file"),
    ("src/archive.cpp", "if (data[i] == ESCAPE) bytes.push_back(ESCAPE);", "", "an FE byte of the data is not doubled"),
    ("src/archive.cpp", "static_cast<std::uint8_t>(token >> 8)", "static_cast<std::uint8_t>(token >> 7)", "token high byte"),
    ("src/archive.cpp", "if (exists && !force) {", "if (exists && force) {", "IMPORT overwrites existing objects without IMPORT_FORCE"),
    ("src/archive.cpp", "code = 39321;\n                found = false;", "code = 39322;\n                found = false;", "the 'objects exist' code"),
    ("src/viz_engine.cpp", "        write_editor_live_pose(*scene.edit,*scene.view);  // A5b: the pose the playback wrote into the live objects is the document's now (AN_*::Animate)\n", "", "A5b: a SHOW does not write the pose into the document"),
    ("src/viz_engine.cpp", "                    if(scene->edit) write_editor_live_pose(*scene->edit,*scene->view);  // A5b\n", "", "A5b: the per field tick does not write the pose"),
    ("src/viz_engine.cpp", "if(!execute_internal(queued.text)) log.push_back", "if(false && !execute_internal(queued.text)) log.push_back", "A5b: KEY EXECUTE does not run the queued commands"),
    ("src/viz_engine.cpp", "return scene_edit::convert_timecode_to_second(text.substr(1),1.0/options.field_rate);", "return 0.0;", "A5b: the engine's T time argument"),
    ("src/scene_edit/live_pose.cpp", "e.transformation.position.pos = *position_pose;", "", "A5b: the position member is not written"),
    ("src/scene_edit/scene_ops.cpp", "if (verb == \"GET\") return std::to_string(edited_path_handle + 1);", "if (verb == \"GET\") return std::to_string(edited_path_handle);", "A5b: EDITED_PATH_HANDLE GET answers n - 1"),
    ("src/scene_edit/anim_ops.cpp", "format_float(key->time) + \" \" + event_value_name(key->value[0]) + \" \" +", "format_float(key->time) + \" \" + \"TAG\" + \" \" +", "A5b: event key DATA GET always TAG"),
    ("src/scene_edit/anim_update.cpp", "if (negative) return;", "", "A5b: the countdown never stops the action"),
    ("src/scene_edit/anim_update.cpp", "replace_all(\"THIS_SCENE\", \"SCENE*\" + m.location);", "", "A5b: THIS_SCENE is not replaced"),
    # plugin-gui: the GUI status rules of plugin parameters (tests/plugin_gui_status_tests.cpp, artist_editor_tests, scene_edit_tests)
    ("src/plugin_gui_status.cpp", "(rule.show ? flags[i].shown : flags[i].enabled) = state;", "(rule.show ? flags[i].enabled : flags[i].shown) = state;", "evSendGuiParameterShow sets the enabled flag"),
    ("src/plugin_gui_status.cpp", "(rule.show ? flags[i].shown : flags[i].enabled) = state;\n            break;", "(rule.show ? flags[i].shown : flags[i].enabled) = state;", "a rule sets every parameter of that name, not the first"),
    ("src/plugin_gui_status.cpp", "if (!rule.cond.empty() && gui_evaluate(rule.cond, read) == 0) continue;", "", "the condition of a rule is ignored"),
    ("src/plugin_gui_status.cpp", "if (!rule.valid.empty() && gui_evaluate(rule.valid, read) == 0)", "if (!rule.valid.empty() && gui_evaluate(rule.valid, read) != 0)", "the validity expression of a rule is inverted"),
    ("src/plugin_gui_status.cpp", "const bool state = gui_evaluate(rule.state, read) != 0;", "const bool state = gui_evaluate(rule.state, read) == 0;", "the state of a rule is inverted"),
    ("src/plugin_gui_status.cpp", 'if (op == "&&") return number(arg(0).num() != 0 && arg(1).num() != 0 ? 1 : 0);', 'if (op == "&&") return number(arg(0).num() != 0 || arg(1).num() != 0 ? 1 : 0);', "&& evaluates as ||"),
    ("src/plugin_gui_status.cpp", 'if (op == "<=") return number(a.num() <= b.num() ? 1 : 0);', 'if (op == "<=") return number(a.num() < b.num() ? 1 : 0);', "<= evaluates as <"),
    ("src/plugin_gui_status.cpp", "return number(static_cast<double>(static_cast<std::int32_t>(v->bits)));", "return number(static_cast<double>(v->bits));", "an int field is read unsigned"),
    ("src/plugin_registry.cpp", 'rule.show = f[1] == "show";', 'rule.show = f[1] != "show";', "a GUI line's kind is inverted"),
    ("src/plugin_registry.cpp", "if (f.size() == 16) p.offset = std::atoi(std::string(f[15]).c_str());", "", "the data offset of a PARAM line is ignored"),
    ("src/plugin_registry.cpp", "if (f.size() == 6) rule.valid = unescape(f[5]);", "", "the validity expression of a GUI line is ignored"),
    ("src/scene_edit/function_ops.cpp", "if (!schema->gui_rules.empty()) {", "if (false) {", "the GUI rules of the catalog are not applied"),
    ("src/scene_edit/function_ops.cpp", "if (button) throw Unreconstructed(", "if (false) throw Unreconstructed(", "INVOKE of a registered push button is silent"),
    ("src/scene_edit/function_ops.cpp", "if (p.type == 6 || p.type == 10) continue;  // a push button / info text takes no slot: the next parameter shares the offset", "", "a push button's slot is read as a value"),
    ("src/viz_engine.cpp", "schema.gui_rules=plugin->gui_rules;  // plugin-gui: the PLUGIN_GUI_STATUS rules of the catalog", "", "the engine does not hand the GUI rules to the document layer"),
    ("src/viz_engine.cpp", "schema.offsets.push_back(p.offset);  // plugin-gui", "", "the engine does not hand the data offsets to the document layer"),
    ("src/scene_edit/scene_editor.cpp", 'if (parts.fields.size() >= 3 && parts.fields[parts.fields.size() - 2] == "FUNCTION") return std::make_pair(std::string("FUNCTION_PLUGIN"), global);', "", "UNDO of a function plugin edit names the plugin instead of FUNCTION_PLUGIN"),
]
ARTIST_GL_FIRST = len(M)  # `python -I artist_editor_mutation_check.py <repo> gl` runs only the mutants below (artist-gl, docs/ARTIST_GL.md)
M += [
    # the image editor's operations (src/picture_ops.cpp, PICTURE_DATA 005C0390 / 005BEC70 / 005C0660 / 005BD6A0 / 005BD7F0)
    ("src/picture_ops.cpp", "for (std::size_t x = 0; x < w / 2; ++x)", "for (std::size_t x = 0; x < w / 2 + 1; ++x)", "FLIP Y swaps the middle column back"),
    ("src/picture_ops.cpp", "for (std::size_t i = 3; i < size; i += 4) bytes[i] = std::uint8_t(0xFF - bytes[i]);", "for (std::size_t i = 2; i < size; i += 4) bytes[i] = std::uint8_t(0xFF - bytes[i]);", "INVERT ALPHA of RGBA starts at the blue byte"),
    ("src/picture_ops.cpp", "out[i * 2 + 1] = source[i * 4 + 3];", "out[i * 2 + 1] = source[i * 4 + 2];", "RGBA to LUMINANCE_ALPHA takes the blue byte as alpha"),
    ("src/picture_ops.cpp", "const int dx = x - left, dy = y - down;", "const int dx = x - left, dy = y - up;", "CROP places the rows with the wrong offset"),
    ("src/picture_ops.cpp", "x > 0x2000 || y > 0x2000)\n        return \"PICTURE_DATA: scale - invalid", "x > 0x4000 || y > 0x2000)\n        return \"PICTURE_DATA: scale - invalid", "SIZE SET accepts a width above 8192"),
    ("src/picture_ops.cpp", "for (std::size_t i = 0; i < count; ++i) out[i] = source[i * 3];  // the red byte", "for (std::size_t i = 0; i < count; ++i) out[i] = source[i * 3 + 1];  // the red byte", "RGB to ALPHA takes the green byte"),
    # (get_pow_of_two rounds half way up: only its equality with the argument is observable, so a half way change is an equivalent mutant; not listed)
    # the object editors' commands (src/object_editor_command.cpp, FONT_EDITOR / GEOM_EDITOR / IMAGE_EDITOR::command)
    ("src/object_editor_command.cpp", "if (static_cast<unsigned>(n - 10) > 0x3DEu)", "if (n > 1000)", "ZOOM SET below 10 is accepted"),
    ("src/object_editor_command.cpp", "v.image_zoom = static_cast<int>(static_cast<double>(n) / 100.0);", "v.image_zoom = static_cast<int>(static_cast<double>(n + 50) / 100.0);", "ZOOM rounds instead of truncating"),
    ("src/object_editor_command.cpp", "if (n < 0 || n > 5) return error(\"RESOLUTION", "if (n < 0 || n > 6) return error(\"RESOLUTION", "RESOLUTION 6 is accepted"),
    ("src/object_editor_command.cpp", "v.text = joined(arguments).empty() ? std::string(\" \") : joined(arguments);", "v.text = joined(arguments).empty() ? std::string(\"\") : joined(arguments);", "an empty STRING SET is not one blank"),
    ("src/object_editor_command.cpp", "if (verb == \"SET_OBJECT\" && !(geom && rest.empty())) {", "if (verb == \"SET_OBJECT\") {", "the geometry editor takes SET_OBJECT without a location"),
    ("src/object_editor_command.cpp", "if (!format || *format - 6407u > 3u) return error(\"can not view image in RGB\");", "if (!format) return error(\"can not view image in RGB\");", "an ALPHA image can be viewed as RGB"),
    ("src/object_editor_command.cpp", "else if (first == \"FLIP\") mode = 4;", "else if (first == \"FLIP\") mode = 3;", "MODE SET FLIP is the crop mode"),
    # the pool image object and the files it writes (src/viz_engine.cpp)
    ("src/viz_engine.cpp", "answer(pool==\"IMAGE\" && image!=loaded_images.end() && image->second.saved<image->second.changed?\"1\":\"0\");", "answer(pool==\"IMAGE\" && image!=loaded_images.end() && image->second.saved<image->second.changed?\"0\":\"1\");", "IS_CHANGED of an edited image is inverted"),
    ("src/viz_engine.cpp", "const auto edited=[&] {++image.changed;sync();};", "const auto edited=[&] {sync();};", "an image operation does not mark the image changed"),
    ("src/viz_engine.cpp", "if(arguments.fields()!=4) {fail(\"CROP needs left, right, top and bottom offset as parameter\");return;}", "if(arguments.fields()!=3) {fail(\"CROP needs left, right, top and bottom offset as parameter\");return;}", "CROP SET with three values"),
    ("src/viz_engine.cpp", "path.replace_extension(\".icon\");\n            std::ofstream out(path,std::ios::binary|std::ios::trunc);\n            out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));\n        } catch(const std::exception& e) {log.push_back(std::string(pool)", "path.replace_extension(\".ico\");\n            std::ofstream out(path,std::ios::binary|std::ios::trunc);\n            out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));\n        } catch(const std::exception& e) {log.push_back(std::string(pool)", "a saved scene's icon has the wrong file name"),
    # the probes of the document layer (src/scene_edit)
    ("src/scene_edit/container_ops.cpp", "return std::to_string(probe->statistics[0]) + \" \" + std::to_string(probe->statistics[1])", "return std::to_string(probe->statistics[1]) + \" \" + std::to_string(probe->statistics[0])", "STATISTICS GET swaps containers and vertices"),
    ("src/scene_edit/texture_ops.cpp", "return picture->compression_locked ? \"YES\" : \"NO\";", "return picture->compression_locked ? \"NO\" : \"YES\";", "COMPRESSION_LOCK GET is inverted"),
    # the drawing (src/artist_gl.cpp) moved to VidelicetArtist with its mutants: VidelicetArtist tests/recon/artist_gl_mutation_check.py
    ("src/picture_ops.cpp", "result[j] = int((double(sum_v) + double(sum_h)) * double(k) + double(c));", "result[j] = int((double(sum_v) + double(sum_h)) * double(k));", "BLUR drops the centre term"),
    ("src/picture_ops.cpp", "const float k = float(std::log(double(scalea)));", "const float k = float(std::log(double(scalea))) * 2.0f;", "BLUR doubles the kernel weight"),
]
targets = ["plugin_gui_status_tests", "cfg_tests", "archive_tests", "tga_image_tests", "pool_store_tests", "editor_pool_tests", "artist_editor_tests", "plugin_registry_tests", "scene_edit_tests", "scene_objects_tests", "viewport_tests", "stage_playback_tests", "artist_window_tests", "stage_data_tests", "anim_update_tests", "picture_ops_tests"]
build = ["cmake", "--build", os.path.join(repo, "build"), "--target"] + targets + ["--", "-j8"]
exes = [os.path.join(repo, "build", t + ".exe") for t in targets]


def run_all():
    out = []
    for exe in exes:
        r = subprocess.run([exe], capture_output=True, text=True)
        if r.returncode != 0:
            out.append("%s: %s" % (os.path.basename(exe), (r.stderr.strip() or r.stdout.strip().splitlines()[-1] if r.stdout.strip() else "")[:110]))
    return out


subprocess.run(build, capture_output=True, text=True)
baseline = run_all()
if baseline:
    sys.exit("baseline does not pass: %s" % baseline)
results = []
first = (ARTIST_GL_FIRST if sys.argv[2] == "gl" else int(sys.argv[2])) if len(sys.argv) > 2 else 0  # a start index skips the earlier mutants (A4b ones start at 52)
only = sys.argv[3].split("|") if len(sys.argv) > 3 else None  # a third argument: labels (substrings, separated by |) to run
for path, old, new, label in M[first:]:
    if only and not any(o in label for o in only):
        continue
    full = os.path.join(repo, path)
    backup = full + ".mutbak"
    shutil.copyfile(full, backup)
    try:
        text = open(full, encoding="utf-8", newline="").read()
        if "\r\n" in text:  # the sources have CRLF line ends
            old, new = old.replace("\n", "\r\n"), new.replace("\n", "\r\n")
        if old not in text:
            results.append((label, "PATTERN NOT FOUND"))
            continue
        open(full, "w", encoding="utf-8", newline="").write(text.replace(old, new, 1))
        b = subprocess.run(build, capture_output=True, text=True)
        if b.returncode != 0:
            results.append((label, "BUILD FAILED: " + b.stdout[-200:]))
            continue
        failed = run_all()
        results.append((label, ("killed by " + "; ".join(failed)) if failed else "SURVIVED"))
    finally:
        shutil.copyfile(backup, full)
        os.remove(backup)
subprocess.run(build, capture_output=True, text=True)
for label, result in results:
    print("%-55s %s" % (label, result))
print("restored; tests after restore:", run_all() or "all pass")
