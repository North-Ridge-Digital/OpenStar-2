# Mutation check for tests/scene_edit_tests.cpp: applies one deliberate defect at a time to the editor sources, rebuilds scene_edit_tests, reports how many test groups
# fail, and restores the file (also on error). Run from a clean tree:
#   powershell -File tests\recon\scene_edit_mutation_check.ps1
# Every mutation must report at least one failing group. Uses the existing build directory (Release, Ninja).
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..\..")
$mutations = @(
    @{ file = "src/scene_edit/container_ops.cpp"; old = 'if (v >= 2 || v < 0) throw CommandError("ACTIVE SET needs 0 or 1");'; new = 'if (false) throw CommandError("ACTIVE SET needs 0 or 1");'; why = "ACTIVE range check removed" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = '<= static_cast<double>(0.0099999998f); }'; new = '<= 0.00001; }'; why = "Add_key merge tolerance 0.01 -> 0.00001" },
    @{ file = "src/scene_edit/material_ops.cpp"; old = 'lim(m.color.x * 0.800000011920929)'; new = 'lim(m.color.x * 0.7)'; why = "update_material diffuse factor" },
    @{ file = "src/scene_edit/tree_ops.cpp"; old = 'list.insert(list.begin() + static_cast<std::ptrdiff_t>(index), std::make_move_iterator(kids.begin()), std::make_move_iterator(kids.end()));'; new = ''; why = "DELETE drops the children" },
    @{ file = "src/scene_edit/scene_editor.cpp"; old = 'if (steps.size() > 100)'; new = 'if (steps.size() > 50)'; why = "undo ring 100 -> 50" },
    @{ file = "src/scene_edit/scene_editor.cpp"; old = 'state = steps[position].before;'; new = 'state = steps[position].after;'; why = "undo restores the wrong snapshot" },
    @{ file = "src/scene_edit/container_ops.cpp"; old = 'c.geometry = ContainerDoc::GeometrySlot{c.texture->active ? 1u : 0u, image_geometry()};'; new = 'c.geometry = ContainerDoc::GeometrySlot{0u, image_geometry()};'; why = "picture geometry inactive" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = '        if (!(keys[i - 1].time >= keys[i].time)) continue;'; new = '        continue;'; why = "key list not re-sorted after TIME SET" },
    @{ file = "src/scene_edit/text_ops.cpp"; old = 'g.font_style = 0xFFFFFFFFu;'; new = 'g.font_style = 0u;'; why = "STYLE with an unknown word" },
    @{ file = "src/scene_edit/stage_ops.cpp"; old = 'if (name == "Default") throw CommandError("can not remove DIRECTOR <Default>");'; new = ''; why = "Default director can be deleted" },
    @{ file = "src/scene_edit/scene_editor.cpp"; old = 'tail.find_first_not_of("0123456789", n) == std::string::npos'; new = 'true'; why = "CAMERA1X is taken for a scene camera" },
    @{ file = "src/scene_edit/script_gen.cpp"; old = 'g.line(tp + "*IMAGE SET " + std::get<std::string>(c.texture->object.image));'; new = 'g.line(tp + "*TEXTURE*IMAGE SET " + std::get<std::string>(c.texture->object.image));'; why = "generator uses TEXTURE*IMAGE SET (no picture geometry)" },
    @{ file = "src/scene_edit/stage_ops.cpp"; old = 'k.value[0] = w == "STOP" ? 0.0f : w == "TAG" ? 1.0f : w == "PAUSE" ? 3.0f'; new = 'k.value[0] = w == "STOP" ? 0.0f : w == "TAG" ? 2.0f : w == "PAUSE" ? 3.0f'; why = "event value TAG = 2" },
    @{ file = "src/scene_edit/defaults.cpp"; old = 's.stage.duration = 10.0;'; new = 's.stage.duration = 9.0;'; why = "stage duration default" },
    @{ file = "src/scene_edit/anim_ops.cpp"; old = 'c.director = d.front().name;'; new = 'c.director = d.back().name;'; why = "Create_animation takes the last director" },
    @{ file = "src/scene_edit/transformation_ops.cpp"; old = 'native_math::set_center(o, c);'; new = 'o.center = c;'; why = "CENTER SET does not move the position" }
)
$missed = 0
foreach ($m in $mutations) {
    $path = Join-Path (Get-Location) $m.file
    $text = [IO.File]::ReadAllText($path)
    $old = $m.old; $new = $m.new
    if (-not $text.Contains($old)) { $old = $old.Replace("`n", "`r`n"); $new = $new.Replace("`n", "`r`n") }  # CRLF working copies
    if (-not $text.Contains($old)) { "SKIP (pattern not found): $($m.why)"; $missed++; continue }
    [IO.File]::WriteAllText($path, $text.Replace($old, $new))
    try {
        $build = cmake --build build --target scene_edit_tests 2>&1 | Out-String
        if ($build -match "error") { "BUILD ERROR: $($m.why)"; $missed++ }
        else {
            $out = & .\build\scene_edit_tests.exe 2>&1 | Out-String
            $fails = ([regex]::Matches($out, "FAIL")).Count
            $summary = ($out -split "`n" | Where-Object { $_ -match "test groups passed" } | Select-Object -First 1)
            if ($fails -eq 0) { $missed++ }
            "{0,-58} -> {1} failing group(s); {2}" -f $m.why, $fails, $summary.Trim()
        }
    } finally {
        [IO.File]::WriteAllText($path, $text)
    }
}
cmake --build build --target scene_edit_tests 2>&1 | Out-Null
"restored; baseline: " + ((& .\build\scene_edit_tests.exe | Select-Object -Last 1)) + "; mutations not detected: $missed"
