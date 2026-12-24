"""Mutation check of artist_link_tests: apply one source mutation at a time, rebuild the test, expect it to FAIL, restore the file.
usage: python -I artist_link_mutation_check.py <VidelicetArtist repo> [Videlicet dir, default <repo>/../Videlicet] [build dir, default <repo>/build]
Since the split (docs/SPLIT.md) src/artist_link.cpp is in this repository and the engine files (src/viz_engine.cpp, src/gui_config.cpp, src/pool_browse.cpp) are Videlicet's: a path
is looked up in this repository first, then in Videlicet."""
import os
import shutil
import subprocess
import sys

repo = sys.argv[1]
videlicet = sys.argv[2] if len(sys.argv) > 2 else os.path.join(repo, "..", "Videlicet")
build_dir = sys.argv[3] if len(sys.argv) > 3 else os.path.join(repo, "build")
MUTATIONS = [
    ("src/artist_link.cpp", "return {tcl_ok, inbox_[inbox_front_++]};", "return {tcl_ok, inbox_[inbox_front_]};", "get hands out the same message forever"),
    ("src/artist_link.cpp", 'if (opened_) backend_.put_command(argv[2]);', 'backend_.put_command(argv[2]);', "put before open reaches the backend"),
    ("src/artist_link.cpp", 'return usage("Usage: everest [open put get] ?parameters?");', 'return usage("Usage: everest [put get] ?parameters?");', "wrong usage text without a subcommand"),
    ("src/viz_engine.cpp", "if(origin==Origin::gui) {", "if(false) {", "GUI commands go through the control-mode gate"),
    ("src/viz_engine.cpp", "if(!control_mode_command && !d.gui_incoming.empty()) {", "if(!d.gui_incoming.empty()) {", "GUI command also runs in a control-mode field"),
    ("src/viz_engine.cpp", "case 0x5452494Fu: trio(location,verb,arguments);return;", "case 0x54524F49u: trio(location,verb,arguments);return;", "TRIO letters swapped again"),
    # VIDEO*USER_DEFINED GET is answered by CONFIGURATION_DATA::command (Videlicet src/cfg_command.cpp, since A6b) from the configuration, no longer by viz_engine.cpp
    ("src/cfg_command.cpp", 'if (sub == "USER_DEFINED") {', 'if (sub == "USER_DEFINED") {c.ans(video_system_name(c.d.VID_output_system));return true;', "USER_DEFINED answers the system name"),
    ("src/viz_engine.cpp", 'if(location[3]=="SYSTEM" && verb=="GET") answer(hardware_name);', 'if(location[3]=="SYSTEM" && verb=="GET") answer("PC");', "hardware name"),
    ("src/gui_config.cpp", '    out += "))";', '    out += ")";', "HARDWARE_TYPE bracket"),
    ("src/gui_config.cpp", '{"1080P_2997_SMPTE274", "1080P_2997_SMPTE274", "1080P_2997_SMPTE274", 1920, 1080, 0.033366699f, false}', '{"1080P_2997_SMPTE274", "1080P_2997_SMPTE274", "1080P_2997_SMPTE274", 1920, 1080, 0.0333f, false}', "refresh period"),
    ("src/pool_browse.cpp", 'has_children ? "1" : "0"', 'has_children ? "0" : "1"', "sub folder flag inverted"),
    ("src/pool_browse.cpp", 'name != ".svn"', 'name != ".svnx"', ".svn folders listed"),
    ("src/pool_browse.cpp", 'return std::strcmp(a.name.c_str(), b.name.c_str()) < 0;', 'return std::strcmp(a.name.c_str(), b.name.c_str()) > 0;', "reverse order"),
]
build = ["cmake", "--build", build_dir, "--target", "artist_link_tests", "--", "-j8"]
exe = os.path.join(build_dir, "artist_link_tests.exe")
# the unmutated test must build and pass first, otherwise every "kill" below could be a broken environment (under Git bash the binary loads the
# wrong C++ runtime DLL and fails for every mutation)
subprocess.run(build, capture_output=True, text=True)
baseline = subprocess.run([exe], capture_output=True, text=True)
if baseline.returncode != 0 or "artist link tests passed" not in baseline.stdout:
    sys.exit("baseline test does not pass (exit %d): run this from PowerShell, with the toolchain DLLs first on PATH" % baseline.returncode)
results = []
for path, old, new, label in MUTATIONS:
    full = os.path.join(repo, path) if os.path.exists(os.path.join(repo, path)) else os.path.join(videlicet, path)
    backup = full + ".mutbak"
    shutil.copyfile(full, backup)
    try:
        text = open(full, encoding="utf-8", newline="").read()
        if old not in text:
            results.append((label, "PATTERN NOT FOUND"))
            continue
        open(full, "w", encoding="utf-8", newline="").write(text.replace(old, new, 1))
        b = subprocess.run(build, capture_output=True, text=True)
        if b.returncode != 0:
            results.append((label, "BUILD FAILED"))
            continue
        r = subprocess.run([exe], capture_output=True, text=True)
        results.append((label, "killed (test failed: %s)" % (r.stderr.strip()[:90] or r.stdout.strip()[:90]) if r.returncode != 0 else "SURVIVED"))
    finally:
        shutil.copyfile(backup, full)
        os.remove(backup)
subprocess.run(build, capture_output=True, text=True)
for label, result in results:
    print("%-50s %s" % (label, result))
print("restored; rebuilt:", subprocess.run([exe], capture_output=True, text=True).stdout.strip())
