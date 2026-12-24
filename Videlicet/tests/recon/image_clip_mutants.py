"""Mutation check of the imageClip modes work (docs/IMAGE_CLIP_MODES_EVIDENCE.md, section 5).

  python tests/recon/image_clip_mutants.py [mutant-id ...]      # run from the repository root, from PowerShell

Each mutant edits one expression in src/, rebuilds image_clip_tests and image_clip_session_tests, runs both and restores the file. A mutant
counts as killed only when a test exits non-zero WITH an assertion message on stderr: the built exes do not start from a bash-launched
python (0xC0000139), which makes every mutant look killed.
"""
import subprocess, sys, os
m = []
def add(id, file, old, new): m.append({"id": id, "file": file, "old": old, "new": new})
S = "src/image_clip_scan.cpp"
I = "src/image_clip.cpp"
F = "src/image_clip_frame_selection.cpp"
C = "src/image_clip_session.cpp"
m = []
def add(id, file, old, new): m.append({"id": id, "file": file, "old": old, "new": new})
add("S1-case-sensitive-match", S, "if(std::tolower(static_cast<unsigned char>(a[i]))!=std::tolower(static_cast<unsigned char>(b[i]))) return false;", "if(a[i]!=b[i]) return false;")
add("S2-limit-gt", S, "if(number>=limit) break;", "if(number>limit) break;")
add("S3-window-10001", S, "+10000u)) break;", "+10001u)) break;")
add("S4-no-relocation", S, "if(state==1) {scan.start=number;state=2;}", "if(state==1) {state=2;}")
add("S5-no-clamp", S, "if(range.last>scan.highest) range.last=scan.highest;", "")
add("S6-padding-rule", S, "padding=run_length!=1?run_length:0;", "padding=run_length;")
add("S7-digit-char", S, "text.push_back(char(digit_value+48));", "text.push_back(char(digit_value+49));")
add("S8-name-slash", S, 'return "/"+scan.prefix+std::to_string(number)+scan.suffix;', 'return scan.prefix+std::to_string(number)+scan.suffix;')
add("S9-first-image", S, "range.first=first_image+scan.start;", "range.first=scan.start;")
add("I1-two-token-key", I, "const auto key=flag||two?parse(stale):counter;", "const auto key=flag?parse(stale):counter;")
add("I2-stale-reset", I, "if(second) stale=*second;", "stale=second?*second:std::string{};")
add("I3-counter", I, "++counter;", "")
add("I5-base-path-directive", I, 'if(first!="}" && first!="{") {', 'if(first!="}" && first!="{" && first!="BASE_PATH") {')
add("I7-start-time", I, "next.options_.start_time=stale;next.start_=parse(stale);", "next.options_.start_time=stale;")
add("I9-earliest-key", I, "if(slots_[i].time!=-1 && slots_[i].time<slots_[best].time) best=i;", "if(slots_[i].time<slots_[best].time) best=i;")
add("I10-compact-keys", I, "next.slots_[next.count_]=Entry{std::move(name),std::int32_t(next.count_)};", "next.slots_[next.count_]=Entry{std::move(name),std::int32_t(next.count_+1)};")
add("I11-vgr", I, "try {next.georeference_file_=converted(quoted(body.substr(std::min<std::size_t>(9,body.size()))),convert);}", "try {(void)converted(quoted(body.substr(std::min<std::size_t>(9,body.size()))),convert);}")
add("F1-percent-double-divide", F, "result.percent=position;", "result.percent=position/100.0f;")
add("F2-on-time", F, 'result.on_time=instance.function_integer(plugin,"iChangeTiming").value_or(0)==1;', "result.on_time=false;")
add("C1-mode2-compaction", C, "const auto named=key_path(id);", "const auto named=slot_path(id<0||std::size_t(id)>=valid_.size()?0:valid_[std::size_t(id)]);")
add("C2-time-mode-unwired", C, "    options.blending=blend_flag_;                   // 10006F50", "    if(options.time_mode) return -1;\n    options.blending=blend_flag_;                   // 10006F50")
add("C3-blend-flag-ignored", C, "    options.blending=blend_flag_;                   // 10006F50", "    options.blending=false;                         // 10006F50")
add("C4-no-parameter-publish", C, "shader_active_?BlendTarget::parameter:BlendTarget::none", "BlendTarget::none")
add("C5-slot-target", C, "slot_target_=int(blend_.selected);      // +3576 = +1464", "slot_target_=0;      // +3576 = +1464")
add("C6-mix-swapped", C, "const float mixed=float(sb[i])*(1.0f-f)+float(sa[i])*f;", "const float mixed=float(sa[i])*(1.0f-f)+float(sb[i])*f;")
add("C7-texturemap-ignored", C, 'shader_active_=blend_flag_ && !flag(instance_,plugin_,"TextureMap");', "shader_active_=blend_flag_;")
add("C8-playmode-reset", C, "if(blend_flag_ && mode!=4) reset_blend();", "if(false) reset_blend();")
add("C9-inline-clear", C, 'instance_.set_function_string(plugin_,"sVlnCommand",std::string{}); // *(char *)+160 = 0', ";")
add("C10-inline-name", C, 'instance_.set_function_string(plugin_,"imageLoadFileName",*selected);', "(void)selected;")
add("C11-vln-case", C, 'if(path.find(".vln")==std::string::npos) {     // strstr', 'if(lower(path).find(".vln")==std::string::npos) {     // strstr')
add("C12-start-time-changed", C, 'files_.set_start(instance_.function_string(plugin_,"sStartTime").value_or(""));', "(void)0;")
add("C13-end-time-changed", C, 'files_.set_end(instance_.function_string(plugin_,"sEndTime").value_or(""));', "(void)0;")
add("C14-ready-flags", C, "blend_.ready={true,true};", "blend_.ready={false,false};")
add("C15-composite-at-100", C, "fblend_<100 && a->pixels.width()==b->pixels.width()", "fblend_<=100 && a->pixels.width()==b->pixels.width()")
add("C16-message-bstringinit", C, 'instance_.set_function_bool(plugin_,"bStringInit",true);', ";")
add("C17-init-reset-blend", C, 'if(blend_flag_ && !instance_.function_bool(plugin_,"bTimeMode").value_or(false) &&', 'if(false && blend_flag_ && !instance_.function_bool(plugin_,"bTimeMode").value_or(false) &&')
add("C18-numbered-importable", C, "if(importable_path(scan->directory+\"/\"+name)) names.push_back(name);", "names.push_back(name);")
add("C19-count-valid-keys", C, "status_.count=files_.valid_keys();           // +188", "status_.count=int(files_.entries().size());           // +188")
add("C20-inline-selection-fallback", C, "if(key<0) key=status_.count-1;", "if(key<0) key=0;")
add("W1-list-write-back", C, "write_back(before,files_.options());", ";")
add("W2-case43", C, 'if(flag(instance_,plugin_,"bStringInit")) reset();', ";")
add("W3-numbered-base-write-back", C, "write_back(before,files_.options());            // 100073D0", ";            // 100073D0")

only = sys.argv[1:]
def run(cmd, timeout=900):
    return subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
survivors = []
for mu in m:
    if only and mu["id"] not in only:
        continue
    path = mu["file"]
    original = open(path, encoding="utf-8", newline="").read()
    if mu["old"] not in original:
        print(mu["id"], "PATTERN-MISSING", flush=True)
        survivors.append(mu["id"])
        continue
    open(path, "w", encoding="utf-8", newline="").write(original.replace(mu["old"], mu["new"], 1))
    try:
        build = run(["cmake", "--build", "build", "--target", "image_clip_tests", "image_clip_session_tests"])
        if build.returncode != 0:
            status = "BUILD-FAIL"
        else:
            r1 = run([os.path.join("build", "image_clip_tests.exe")])
            r2 = run([os.path.join("build", "image_clip_session_tests.exe")])
            msgs = [("unit: " + r1.stderr.strip()) if r1.returncode != 0 and r1.stderr.strip() else "",
                    ("session: " + r2.stderr.strip()) if r2.returncode != 0 and r2.stderr.strip() else ""]
            msgs = [x for x in msgs if x]
            status = "KILLED " + "; ".join(msgs) if msgs else "SURVIVED"
    finally:
        open(path, "w", encoding="utf-8", newline="").write(original)
    print(mu["id"], status, flush=True)
    if not status.startswith("KILLED"): survivors.append(mu["id"])
run(["cmake", "--build", "build", "--target", "image_clip_tests", "image_clip_session_tests"])
print("not killed:", survivors)
