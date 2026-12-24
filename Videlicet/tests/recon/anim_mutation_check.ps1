# Mutation check for tests/anim_edit_tests.cpp (phase A5): applies one deliberate defect at a time to the animation sources, rebuilds anim_edit_tests, reports how many test
# groups fail, and restores the file (also on error). Run from a clean tree:
#   powershell -File tests\recon\anim_mutation_check.ps1
# Every mutation must report at least one failing group. Uses the existing build directory (Release, Ninja).
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..\..")
$mutations = @(
    @{ file = "src/position_rebuild.hpp"; old = 'if (near_endpoint(time) || key.locked || key.speed_enabled) {'; new = 'if (near_endpoint(time) || key.speed_enabled) {'; why = "locked Pos keys are not nodes of the speed curve" },
    @{ file = "src/position_rebuild.hpp"; old = 'if (!key.speed_enabled) handle.left_mode = handle.right_mode = 1;'; new = ''; why = "keys without speed handle keep smooth speed handles" },
    @{ file = "src/position_rebuild.hpp"; old = 'return std::abs(float(t) - float(start)) <= 0.01f || std::abs(float(t) - float(end)) <= 0.01f;'; new = 'return false;'; why = "no key is near a run end" },
    @{ file = "src/position_rebuild.hpp"; old = 'return (b[0] - a[0]) / (b[1] - a[1]) * (double(value) - a[1]) + a[0];'; new = 'return a[0];'; why = "Calculate_switched_axis does not interpolate" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = 'k.handle.left_weight = 0.5f;'; new = 'k.handle.left_weight = 0.3f;'; why = "AN_KEY_POS handle weight 0.5 -> 0.3" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = 'if (h.lock_mode == 0) h.right_angle = -0.0f - angle;'; new = 'if (h.lock_mode == 0) h.right_angle = angle;'; why = "LEFT_BIAS of a LOCKED handle does not negate" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = 'void set_left_weight(BezierHandle& h, float v) {  // BEZIER_HANDLE::set_left_weight 0044D130 (limit 10)
    if (v > 10.0f) v = 10.0f;'; new = 'void set_left_weight(BezierHandle& h, float v) {
    if (v > 100.0f) v = 100.0f;'; why = "handle weight limit 10 -> 100" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = 'h.right_mode = 2;
                h.lock_mode = 1;'; new = 'h.right_mode = 2;'; why = "JUMP does not make the handle SINGLE" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = 'while (at > 0 && keys[at - 1].time >= keys[i].time) --at;'; new = 'while (at > 0 && keys[at - 1].time > keys[i].time) --at;'; why = "key sort keeps equal times in order" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = '<= static_cast<double>(0.0099999998f); }'; new = '<= 0.00001; }'; why = "Add_key merge tolerance" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = 'const bool locked = word != "AUTO_VELOCITY";'; new = 'const bool locked = word == "AUTO_VELOCITY";'; why = "AUTO_VELOCITY locks" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = 'if (old_time - t > offset) offset = old_time - t + 0.02;'; new = 'if (old_time - t < offset) offset = old_time - t + 0.02;'; why = "Float Move_key keeps no distance to the previous key" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = 'else if (!prev && next && values_equal(ch.kind, cur, *next)) remove = true;'; new = ''; why = "Cleanup keeps a first key equal to the second" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = 'if (args.num_fields() == 4) key->value[3] = static_cast<float>(c_atof(args[4]));'; new = 'if (args.num_fields() >= 3) key->value[3] = static_cast<float>(c_atof(args[4]));'; why = "Color VALUE SET with three fields clears the alpha" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = '"POSITION", "PAN", "TILT", "TWIST", "ZOOM", "FOCAL_PLANE_NEAR"'; new = '"POSITION", "TILT", "PAN", "TWIST", "ZOOM", "FOCAL_PLANE_NEAR"'; why = "camera channel names swapped" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = '        director.reset();
        animation.reset();
        return {};'; new = '        animation.reset();
        return {};'; why = "light / camera ANIMATION DELETE keeps the director" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = 'key->count_down_value = static_cast<std::uint32_t>(c_atoi(args[0]));'; new = ''; why = "COUNTDOWN SET does nothing" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = 'return h.right_mode == 0 ? "LOCKED" : h.right_mode == 2 ? "MIRROR" : h.right_mode == 1 ? "SINGLE" : "";'; new = 'return h.lock_mode == 0 ? "LOCKED" : h.lock_mode == 2 ? "MIRROR" : h.lock_mode == 1 ? "SINGLE" : "";'; why = "LOCK_MODE GET reads lock_mode" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = 'if (t < 0.0) t = 0.0;
            if (t == static_cast<double>(key->time)) return {};'; new = 'if (t == static_cast<double>(key->time)) return {};'; why = "TIME MOVE is not clamped at zero" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = 'key.locked = Flag(ch.runtime.default_locked.value_or(cfg.path_animation_speed != 0));'; new = 'key.locked = Flag(true);'; why = "new Pos key locked" },
    @{ file = "src/scene_edit/script_gen.cpp"; old = 'if (kind == ChannelKind::Pos) g.line(kp(i) + "*LOCK SET 1");'; new = ''; why = "generator does not lock Pos keys while building" },
    # A5b: KEY UPDATE, the live pose, group commands, HSV, timecode (tests/anim_update_tests.cpp)
    @{ target = "anim_update_tests"; file = "src/scene_edit/anim_update.cpp"; old = 'if (keys.size() == 1 && equal(keys[0])) {'; new = 'if (false) {'; why = "Update_key: the single equal key does not move" },
    @{ target = "anim_update_tests"; file = "src/scene_edit/anim_update.cpp"; old = 'if (current && equal_value(*current)) return nullptr;'; new = ''; why = "Update_key: the evaluated value never drops the update" },
    @{ target = "anim_update_tests"; file = "src/scene_edit/anim_update.cpp"; old = 'if (idx + 1 < keys.size() && equal(keys[idx + 1])) {  // the run of equal values that starts at cur begins at the time now'; new = 'if (false) {'; why = "Update_key: the first key of a run is not moved" },
    @{ target = "anim_update_tests"; file = "src/scene_edit/anim_update.cpp"; old = 'if (idx > 0 && equal(keys[idx - 1])) return nullptr;  // the value is held across the time already'; new = ''; why = "Update_key: a held value is recorded again" },
    @{ target = "anim_update_tests"; file = "src/scene_edit/anim_update.cpp"; old = 'stage_engine_commands(m).push_back(text);'; new = ''; why = "no ANIMATOR RECOMPUTE" },
    @{ target = "anim_update_tests"; file = "src/scene_edit/anim_update.cpp"; old = 'update_slot(m, c.alpha->object.animation, 0, time, float_value(percent(c.alpha->object.alpha)));'; new = 'update_slot(m, c.alpha->object.animation, 0, time, float_value(c.alpha->object.alpha));'; why = "AN_ALPHA records the alpha without * 100" },
    @{ target = "anim_update_tests"; file = "src/scene_edit/anim_update.cpp"; old = 'update_slot(m, mat.animation, 1, time, colour(mat.diffuse, 0.0f));'; new = 'update_slot(m, mat.animation, 1, time, colour(mat.diffuse, 1.0f));'; why = "AN_MATERIAL diffuse with alpha 1" },
    @{ target = "anim_update_tests"; file = "src/scene_edit/anim_update.cpp"; old = 'if (mat.enlighted) {'; new = 'if (!mat.enlighted) {'; why = "AN_MATERIAL enlighted members inverted" },
    @{ target = "anim_update_tests"; file = "src/scene_edit/anim_update.cpp"; old = 'double offset = c.animation ? static_cast<double>(c.animation->offset) : 0.0;'; new = 'double offset = 0.0;'; why = "container MOVE / SCALE without the animation offset" },
    @{ target = "anim_update_tests"; file = "src/scene_edit/anim_update.cpp"; old = 'for (auto& child : n.children) self(self, child, apply);'; new = ''; why = "ANIMATION_KEYFRAME stops at the container" },
    @{ target = "anim_update_tests"; file = "src/scene_edit/anim_update.cpp"; old = 'case 2: rgba = {p, v, t, rgba[3]}; break;'; new = 'case 2: rgba = {p, v, q, rgba[3]}; break;'; why = "set_hsv sector 2" },
    @{ target = "anim_update_tests"; file = "src/scene_edit/anim_update.cpp"; old = 'return (frames + frames) * refresh_rate + seconds + static_cast<double>(static_cast<float>(extra));'; new = 'return frames * refresh_rate + seconds + static_cast<double>(static_cast<float>(extra));'; why = "timecode frames not doubled" },
    @{ target = "anim_update_tests"; file = "src/scene_edit/anim_ops.cpp"; old = 'if (c == ''F'' || c == ''f'') return c_atof(text.substr(1)) * time_refresh_rate();'; new = 'if (c == ''F'' || c == ''f'') return c_atof(text.substr(1)) * 2 * time_refresh_rate();'; why = "F<n> doubled" },
    @{ target = "anim_update_tests"; file = "src/scene_edit/live_pose.cpp"; old = 'return group && slot < group->channels.size() && group->channels[slot].keys.size() >= 2;'; new = 'return group && slot < group->channels.size();'; why = "the live pose is written below two keys" },
    @{ target = "anim_update_tests"; file = "src/scene_edit/anim_update.cpp"; old = 'if (ch.keys[after - 1].interpolation == 1)'; new = 'if (false)'; why = "QUATERNION keys evaluated as splines" }
)
$missed = 0
foreach ($m in $mutations) {
    $target = if ($m.target) { $m.target } else { "anim_edit_tests" }
    $path = Join-Path (Get-Location) $m.file
    $text = [IO.File]::ReadAllText($path)
    $old = $m.old; $new = $m.new
    if (-not $text.Contains($old)) { $old = $old.Replace("`n", "`r`n"); $new = $new.Replace("`n", "`r`n") }  # CRLF working copies
    if (-not $text.Contains($old)) { "SKIP (pattern not found): $($m.why)"; $missed++; continue }
    [IO.File]::WriteAllText($path, $text.Replace($old, $new))
    try {
        $build = cmake --build build --target $target 2>&1 | Out-String
        if ($build -match " error") { "BUILD ERROR: $($m.why)"; $missed++ }
        else {
            $out = & ".\build\$target.exe" 2>&1 | Out-String
            $fails = ([regex]::Matches($out, "FAIL")).Count
            $summary = ($out -split "`n" | Where-Object { $_ -match "test groups passed" } | Select-Object -First 1)
            if ($fails -eq 0) { $missed++ }
            "{0,-58} -> {1} failing group(s); {2}" -f $m.why, $fails, $summary.Trim()
        }
    } finally {
        [IO.File]::WriteAllText($path, $text)
    }
}
cmake --build build --target anim_edit_tests anim_update_tests 2>&1 | Out-Null
"restored; baseline: " + ((& .\build\anim_edit_tests.exe | Select-Object -Last 1)) + " / " + ((& .\build\anim_update_tests.exe | Select-Object -Last 1)) + "; mutations not detected: $missed"
