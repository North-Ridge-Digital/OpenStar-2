# Mutation harness for label_manager_unit / road_labels_unit: apply one source mutation, rebuild, run both tests, restore.
#   python tests/recon/label_manager_mutations.py [M1 M5b ...]   (uses the repository's ./build)
import subprocess, sys, os
root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
os.chdir(root)

MUTATIONS = [
    ('M1 adjacency: earlier-subset obstacles ignored', 'src/road_labels.cpp', 'if(placed<0) continue;', 'continue;'),
    ('M2 AddSubset order: append instead of descending view distance', 'src/road_labels.cpp',
     'while(position<result.subsets.size() && !(key.view_distance_mode>result.subsets[position].view_distance_mode)) ++position;', 'position=result.subsets.size();'),
    ('M3 view distance clamp removed', 'src/road_labels.cpp', 'if(static_cast<unsigned>(key.view_distance_mode)>0x82u) key.view_distance_mode=0;', ''),
    ('M4 culling uses label box for mode 0', 'src/road_labels.cpp', 'label.collision_mode==0?caption_rect(label.box):label_rect(label.box)', 'label_rect(label.box)'),
    ('M5 mode0: tip of a inside caption of b dropped', 'src/road_labels.cpp', 'if(point_rect_intersection(tip_of(a),caption_rect(b))) return true;', ''),
    ('M5b mode0: tip of b inside caption of a dropped', 'src/road_labels.cpp', 'if(point_rect_intersection(tip_of(b),caption_rect(a))) return true;', ''),
    ('M5c mode0: joint of a vs caption b dropped', 'src/road_labels.cpp', 'if(segment_rect_intersection(tip_of(a),joint_of(a),caption_rect(b))) return true;', ''),
    ('M5d mode0: joint of b vs caption a dropped', 'src/road_labels.cpp', 'if(segment_rect_intersection(tip_of(b),joint_of(b),caption_rect(a))) return true;', ''),
    ('M5e mode0: joint/joint dropped', 'src/road_labels.cpp', 'return segment_segment_intersection(tip_of(a),joint_of(a),tip_of(b),joint_of(b));', 'return false;'),
    ('M5f mode0: caption overlap dropped', 'src/road_labels.cpp', 'if(rect_rect_intersection(caption_rect(a),caption_rect(b),overlap)) return true;', ''),
    ('M5g mode 1/0 uses label rect of mode 0', 'src/road_labels.cpp', 'if(rect_rect_intersection(label_rect(a),caption_rect(b),overlap)) return true;', 'if(rect_rect_intersection(label_rect(a),label_rect(b),overlap)) return true;'),
    ('M5h mode 0/1 joint dropped', 'src/road_labels.cpp', 'return segment_rect_intersection(tip_of(a),joint_of(a),label_rect(b));', 'return false;'),
    ('M5i mode 1/0 tip dropped', 'src/road_labels.cpp', 'if(point_rect_intersection(tip_of(b),label_rect(a))) return true;', ''),
    ('M6 fade: alphaTime 0 not read as 1', 'src/road_labels.cpp', 'if(0.0==double(alpha_time)) alpha_time=1.0f;', ''),
    ('M7 point/rect not strict', 'src/road_labels.cpp', 'return double(rect.left)<double(point.x) && double(rect.right)>double(point.x) &&', 'return double(rect.left)<=double(point.x) && double(rect.right)>=double(point.x) &&'),
    ('M8 segment/segment ignores determinant', 'src/road_labels.cpp', 'return 0.0!=dx34*dy12-dy34*dx12;', 'return true;'),
    ('M9 trigger: per_field ignores pending', 'include/videlicet/label_manager.hpp', 'if(navigator_scene || !pending_) return false;', 'if(navigator_scene) return false;'),
    ('M10 trigger: Init does not clear m_bInit', 'include/videlicet/label_manager.hpp', 'bool recalculate() {pending_=false;++inits_;return true;}', 'bool recalculate() {++inits_;return true;}'),
    ('M11 trigger: per_field runs on navigator scenes', 'include/videlicet/label_manager.hpp', 'if(navigator_scene || !pending_) return false;', 'if(!pending_) return false;'),
    ('M12 trigger: INIT message does not set m_bInit', 'include/videlicet/label_manager.hpp', 'void init_message() {pending_=true;}', 'void init_message() {}'),
    ('M13 trigger: dropped command still runs Init', 'include/videlicet/label_manager.hpp', 'return dropped_by_background_load?false:recalculate();', 'return recalculate();'),
    ('M14 overlay: sign of the plane factor', 'src/label_manager.cpp', 'const double factor=double(float(-target_position[2]/v[2]));', 'const double factor=double(float(target_position[2]/v[2]));'),
    ('M15 overlay: target position not added', 'src/label_manager.cpp', 'return {double(float(v[0]*factor+target_position[0])),double(float(factor*v[1]+target_position[1])),0.0};', 'return {double(float(v[0]*factor)),double(float(factor*v[1])),0.0};'),
    ('M16 obstruct: priority rule dropped', 'src/road_labels.cpp', 'const bool obstructs=before.priority>now.priority ||', 'const bool obstructs=false ||'),
    ('M17 obstruct: hop rule dropped', 'src/road_labels.cpp', 'if(before.hop!=now.hop) continue;', ''),
    ('M18 obstruct: range min rule dropped', 'src/road_labels.cpp', '(double(before_range.min)<=double(now_range.max) && double(before_range.max)>=double(now_range.max));', '(double(before_range.max)>=double(now_range.max));'),
    ('M19 obstruct: range max rule dropped', 'src/road_labels.cpp', '(double(before_range.min)<=double(now_range.max) && double(before_range.max)>=double(now_range.max));', '(double(before_range.min)<=double(now_range.max));'),
    ('M20 FocusOnMap zeroing dropped', 'src/road_labels.cpp', 'if(options.focus_on_map) {key.view_distance_mode=0;key.hop=0;}', ''),
    ('M22 translated: joint not moved', 'src/label_manager.cpp', 'out.joint_x=x(out.joint_x);out.joint_y=y(out.joint_y);', ''),
    ('M23 fade: step size', 'src/road_labels.cpp', 'const float next=float(100.0/double(alpha_time)+double(current));', 'const float next=float(50.0/double(alpha_time)+double(current));'),
    ('M24 fade: shown overshoot not capped', 'src/road_labels.cpp', 'step.alpha=double(next)<=100.0?next:100.0f;', 'step.alpha=next;'),
    ('M25 mode0 center uses label box (rect center)', 'src/road_labels.cpp', 'const double x=double(rect.right-rect.left)*0.5+double(rect.left);', 'const double x=double(label.box.right-label.box.left)*0.5+double(label.box.left);'),
    ('M26 SearchLabels: cleared selected on re-solve (selected_preset never set)', 'src/road_labels.cpp', 'data_[std::size_t(p.label)].selected_preset=pi;', ''),
    ('M27 mode0 visibility overlap uses mode 1', 'src/road_labels.cpp', 'return presets_intersect(a.box,a.collision_mode,b.box,b.collision_mode,nullptr);', 'return presets_intersect(a.box,1,b.box,1,nullptr);'),
]

only = sys.argv[1:]
results = []
for name, path, old, new in MUTATIONS:
    if only and not any(name.startswith(o + ' ') or name.split()[0] == o for o in only):
        continue
    text = open(path, encoding='utf-8', newline='').read()
    if old not in text:
        results.append((name, 'PATTERN-NOT-FOUND'))
        continue
    open(path, 'w', encoding='utf-8', newline='').write(text.replace(old, new, 1))
    try:
        b = subprocess.run(['cmake', '--build', 'build', '--target', 'label_manager_tests', 'road_labels_tests'], capture_output=True, text=True)
        if b.returncode != 0:
            results.append((name, 'BUILD-FAILED ' + b.stdout[-300:]))
        else:
            r1 = subprocess.run([r'build\label_manager_tests.exe'], capture_output=True, text=True)
            r2 = subprocess.run([r'build\road_labels_tests.exe'], capture_output=True, text=True)
            out = ''
            if r1.returncode != 0: out += 'label_manager_unit FAILS: ' + (r1.stderr.strip() or r1.stdout.strip())
            if r2.returncode != 0: out += ' road_labels_unit FAILS: ' + (r2.stderr.strip() or r2.stdout.strip())
            results.append((name, out if out else 'SURVIVED (all tests pass)'))
    finally:
        open(path, 'w', encoding='utf-8', newline='').write(text)
for n, r in results:
    print(n, '=>', r)
