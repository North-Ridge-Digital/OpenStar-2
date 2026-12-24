"""Mutation check for the plugin-button / ControlObject tests (docs/PLUGIN_BUTTONS_EVIDENCE.md section 6).

usage: python -B -I plugin_button_mutants.py <repo-root> <build-dir> [mutant-name-prefix ...]
Each mutant rewrites one source line, rebuilds the named test executables and expects at least one of them to
fail (non-zero exit or a build error counts as "killed only if the build succeeded and a test failed"; a build
error is reported as BUILD-ERROR and does not count). The source is restored after every mutant.
"""
import os
import subprocess
import sys

root, build = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
only = sys.argv[3:]  # optional name prefixes, e.g. P7 E7
PB = 'src/plugin_buttons.cpp'
CO = 'src/control_object.cpp'
VE = 'src/viz_engine.cpp'
UNIT = ['plugin_buttons_tests', 'control_object_tests']
MUTANTS = [
    # name, file, old, new
    ('P1 non-button INVOKE no longer a no-op', PB, 'if(declared_type!=push_button_type) return {Invoke::no_effect,{}};', ''),
    ('P2 undeclared parameter decided', PB, 'if(declared_type==0) return {};', ''),
    ('P3 PlayFromStart graph commands changed', PB, '{"ButtonPlayFromStart","CmdSeek(PositionIn*10000);CmdPlay"}', '{"ButtonPlayFromStart","CmdPlay"}'),
    ('P4 ButtonClear claimed', PB, 'if(parameter=="ButtonClear") return {};', ''),
    ('P5 ClipURI backslashes kept', PB, "std::replace(result.begin(),result.end(),'\\\\','/');", ''),
    ('P6 ButtonEject missing', PB, '{"ButtonEject","CmdEject"},', ''),
    ('P7 only MoViz buttons accepted for any plugin', PB, 'if(plugin=="MoViz") {', 'if(true) {'),
    ('C1 comment lines parsed as entries', CO, "line.front()=='#'", 'false'),
    ('C2 last line without newline read', CO, "for(std::size_t i=0;i<text.size();++i) {\n        if(text[i]!='\\n') continue;", "for(std::size_t i=0;i<=text.size();++i) {\n        if(i<text.size() && text[i]!='\\n') continue;"),
    ('C3 empty location accepted', CO, 'if(location_end>key_end+1) ++count;', '++count;'),
    ('C4 LIST ignores bound controls', CO, 'state.has_entries || state.remap || state.bound_controls', 'state.has_entries || state.remap'),
    ('E1 ClipURI conversion dropped', VE, 'if(parameter=="ClipURI") instance.set_function_string(*plugin,parameter,runtime::plugin_buttons::moviz_clip_uri_changed(value));', ''),
    ('E2 integer GET answers wrong', VE, 'answer(std::to_string(*v));return;}\n                if(type==3)', 'answer(std::to_string(*v+1));return;}\n                if(type==3)'),
    ('E3 bound ControlDPObject not detected', VE, 'if(*at==*owner) {state.bound_controls=true;return;}', 'if(*at==*owner) {return;}'),
    ('E4 entries read as a plain string (type 11 ignored)', VE, 'instance.function_multiline(plugin,"entries")', 'instance.function_string(plugin,"entries")'),
    ('E5 INVOKE disposition ignored', VE, 'if(disposition.kind==runtime::plugin_buttons::Invoke::graph_command) {', 'if(false) {'),
    ('E7 float GET format changed', VE, 'std::snprintf(text,sizeof text,"%f",double(*v));', 'std::snprintf(text,sizeof text,"%g",double(*v));'),
    ('E8 bool GET always 1', VE, 'answer(*v?"1":"0");return;}', 'answer("1");return;}'),
    ('E9 $DATA_ROOT path answered from the saved text', VE, 'if(!(type==7 && v->starts_with("$DATA_ROOT"))) {answer(*v);return;}', '{answer(*v);return;}'),
    ('E10 animated parameter GET answered from storage', VE, 'if(declared!=declared_parameters.end() && !animated) {', 'if(declared!=declared_parameters.end()) {'),
    ('E6 non-button no-op ignored', VE, 'if(disposition.kind==runtime::plugin_buttons::Invoke::no_effect) return;', ''),
]


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


killed = survived = errors = 0
for name, rel, old, new in MUTANTS:
    if only and not any(name.startswith(prefix) for prefix in only):
        continue
    path = os.path.join(root, rel)
    original = open(path, encoding='utf-8', newline='').read()
    lf, crlf = chr(10), chr(13) + chr(10)
    eol = crlf if crlf in original else lf
    old, new = old.replace(lf, eol), new.replace(lf, eol)
    if old not in original:
        print('SKIP (pattern not found): %s' % name)
        errors += 1
        continue
    try:
        open(path, 'w', encoding='utf-8', newline='').write(original.replace(old, new, 1))
        built = run(['ninja', '-C', build] + UNIT)
        if built.returncode != 0:
            print('BUILD-ERROR: %s\n%s' % (name, built.stdout[-400:]))
            errors += 1
            continue
        failed = [t for t in UNIT if run([os.path.join(build, t + '.exe')]).returncode != 0]
        if failed:
            killed += 1
            print('killed  : %-55s by %s' % (name, ', '.join(failed)))
        else:
            survived += 1
            print('SURVIVED: %s' % name)
    finally:
        open(path, 'w', encoding='utf-8', newline='').write(original)
run(['ninja', '-C', build] + UNIT)
print('mutants: %d killed, %d survived, %d not run' % (killed, survived, errors))
