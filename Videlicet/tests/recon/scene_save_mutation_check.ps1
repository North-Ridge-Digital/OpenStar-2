# Mutation check for tests/scene_save_tests.cpp: applies one deliberate defect at a time to the writer sources, rebuilds
# scene_save_tests, reports how many test groups fail, and restores the file (also on error). Run from a clean tree:
#   powershell -File tests\recon\scene_save_mutation_check.ps1
# Every mutation must report at least one failing group. Uses the existing build directory (Release, Ninja).
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..\..")
$mutations = @(
    @{ file = "src/scene_save/scene.cpp"; old = "    io.b_u32(0x0313, c.locked);`n    io.b_u32(0x034e, c.rotation_order);"; new = "    io.b_u32(0x034e, c.rotation_order);`n    io.b_u32(0x0313, c.locked);"; why = "swap 0313/034E order in CONTAINER" },
    @{ file = "src/scene_save/geometry.cpp"; old = "io.b_f64(0x0245, g.clock_min);"; new = "io.b_f64(0x0246, g.clock_min);"; why = "wrong token for clock_min" },
    @{ file = "src/scene_save/doc.cpp"; old = "            return end() != 0.0;`n        default:"; new = "            return true;`n        default:"; why = "channel key gate removed" },
    @{ file = "src/peak/writer.cpp"; old = "for(auto b:bytes) {bytes_.push_back(b);if(b==0xfe) bytes_.push_back(b);}"; new = "for(auto b:bytes) {bytes_.push_back(b);}"; why = "FE escaping removed" },
    @{ file = "src/scene_save/anim.cpp"; old = "            if (ends_with_mp3(k.clipname)) {"; new = "            if (false) {"; why = "mp3 .idx twin removed" },
    @{ file = "src/scene_save/scene.cpp"; old = "        if (!nodes.empty()) io.stray_end(0x0303);"; new = "        if (false) io.stray_end(0x0303);"; why = "top-level ~0303 removed" },
    @{ file = "src/scene_save/scene.cpp"; old = "return animation_end(c, io.options()) != 0.0; },"; new = "return true; },"; why = "AN_CONTAINER gate always open" },
    @{ file = "src/scene_save/geometry.cpp"; old = "        for (const auto& v : g.properties) any = any || !props_default(v);"; new = "        for (const auto& v : g.properties) any = any || props_default(v);"; why = "glyph property rule inverted" },
    @{ file = "src/scene_save/objects.cpp"; old = "    io.m_vec3(0x0504, m.emission);`n    io.m_vec3(0x0503, m.specular);"; new = "    io.m_vec3(0x0503, m.specular);`n    io.m_vec3(0x0504, m.emission);"; why = "material emission/specular order" }
)
foreach ($m in $mutations) {
    $path = Join-Path (Get-Location) $m.file
    $text = [IO.File]::ReadAllText($path)
    $old = $m.old; $new = $m.new
    if (-not $text.Contains($old)) { $old = $old.Replace("`n", "`r`n"); $new = $new.Replace("`n", "`r`n") }  # CRLF working copies
    if (-not $text.Contains($old)) { "SKIP (pattern not found): $($m.why)"; continue }
    [IO.File]::WriteAllText($path, $text.Replace($old, $new))
    try {
        $build = cmake --build build --target scene_save_tests 2>&1 | Out-String
        if ($build -match "error") { "BUILD ERROR: $($m.why)" }
        else {
            $out = & .\build\scene_save_tests.exe 2>&1 | Out-String
            $fails = ([regex]::Matches($out, "FAIL")).Count
            $summary = ($out -split "`n" | Where-Object { $_ -match "tests passed" } | Select-Object -First 1)
            "{0,-38} -> {1} failing group(s); {2}" -f $m.why, $fails, $summary.Trim()
        }
    } finally {
        [IO.File]::WriteAllText($path, $text)
    }
}
cmake --build build --target scene_save_tests 2>&1 | Out-Null
"restored; baseline: " + ((& .\build\scene_save_tests.exe | Select-Object -Last 1))
