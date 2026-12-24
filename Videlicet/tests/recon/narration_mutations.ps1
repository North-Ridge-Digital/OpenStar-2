# Mutation check for the narration module (docs/NARRATION_EVIDENCE.md).
# Compiles tests\narration_tests.cpp against a mutated copy of src\narration.cpp (written under
# build\scratch\mutations, gitignored) and expects every mutant to fail the tests.
#   powershell -File tests\recon\narration_mutations.ps1 [-RealUnits "<unit root>;<unit root>"]  (verify each unit by content; letters change)
# The first group runs the unit-free tests only; with -RealUnits the mutants that only the real-unit
# comparisons can catch (dropped intro clips) are run too.
param([string]$RealUnits = "")
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$src = Get-Content "$root\src\narration.cpp" -Raw
$work = "$root\build\scratch\mutations"
New-Item -ItemType Directory -Force $work | Out-Null

$mutants = @(
  @{ name = "reuse_test_lt_to_le";   from = "if(max_ms<previous_ms || previous_ms==0)"; to = "if(max_ms<=previous_ms || previous_ms==0)"; real = $false;
     why = "an exact fit (8.000 s in the 8 s slot) must be reused, not rebuilt" },
  @{ name = "ms_rounding_truncated"; from = "(seconds>=0?0.5:-0.5)"; to = "0.0"; real = $false;
     why = "WaveFileReader.TotalTime rounds to the nearest millisecond (TimeSpan.FromSeconds)" },
  @{ name = "accept_partial_code";   from = "if(resolved+1==pairs.size()) {"; to = "if(true) {"; real = $false;
     why = "a vocal-code part with an unresolvable secondary code is dropped" },
  @{ name = "stable_sort";           from = "quick_sort(group->entries,0,long(group->entries.size())-1,[](const LiveEntry& x,const LiveEntry& y){return x.order-y.order;});";
     to = "std::stable_sort(group->entries.begin(),group->entries.end(),[](const LiveEntry& x,const LiveEntry& y){return x.order<y.order;});"; real = $false;
     why = "the recorded <audioCodes> order comes from the unstable .NET quicksort, re-applied per validation" },
  @{ name = "required_ignored";      from = "if(!exists && entry.required) {valid=false;break;}"; to = "if(false) {valid=false;break;}"; real = $false;
     why = "a required entry without its clip invalidates the group" },
  @{ name = "drop_intro_sequences";  from = "if(info.intro_section[0]) n.seqs=config_.intro(info.intro_section);"; to = ""; real = $true;
     why = "CC_INTRO2 / DAYPART_DEFAULT1 lead the sequence list (AddSimpleAudioSeq)" }
)

$failed = 0
foreach ($m in $mutants) {
  if ($m.real -and -not $RealUnits) { "{0,-24} SKIPPED (needs -RealUnits)" -f $m.name; continue }
  if (-not $src.Contains($m.from)) { "{0,-24} MUTATION TEXT NOT FOUND" -f $m.name; $failed++; continue }
  $dir = "$work\$($m.name)"
  New-Item -ItemType Directory -Force $dir | Out-Null
  Set-Content "$dir\narration.cpp" -Value $src.Replace($m.from, $m.to) -NoNewline -Encoding utf8
  $env:VIDELICET_I2_UNITS = if ($m.real) { $RealUnits } else { "NONE:\" }
  & g++ -O1 -std=c++20 "-I$root\include" "$root\tests\narration_tests.cpp" "$dir\narration.cpp" -o "$dir\t.exe" 2>&1 | Select-Object -First 5
  $out = (& "$dir\t.exe" 2>&1) -join " "
  if ($LASTEXITCODE -ne 0) { "{0,-24} CAUGHT   {1}" -f $m.name, $out }
  else { "{0,-24} SURVIVED (tests passed): {1}" -f $m.name, $m.why; $failed++ }
}
Remove-Item Env:\VIDELICET_I2_UNITS -ErrorAction SilentlyContinue
if ($failed) { "$failed mutant(s) not caught"; exit 1 } else { "all mutants caught" }
