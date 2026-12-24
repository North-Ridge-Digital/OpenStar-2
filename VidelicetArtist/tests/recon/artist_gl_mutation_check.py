"""Mutation check of the editor's drawing (src/artist_gl.cpp, src/editor_overlay.cpp; docs/ARTIST_GL.md): apply one source mutation at a time, rebuild the tests, expect at
least one of them to FAIL, restore the file. The mutants of src/artist_gl.cpp were part of Videlicet's tests/recon/artist_editor_mutation_check.py before the split (docs/SPLIT.md).
usage (PowerShell, toolchain on PATH): python -I artist_gl_mutation_check.py <repo> [build dir, default <repo>/build] [label|label|...]"""
import os
import shutil
import subprocess
import sys

repo = sys.argv[1]
build_dir = sys.argv[2] if len(sys.argv) > 2 else os.path.join(repo, "build")
M = [
    ("src/artist_gl.cpp", "double(largest) > double(area_xy) * 1.1", "double(largest) > double(area_xy) * 1.0", "the geometry icon turns for a face 4 percent larger"),
    ("src/artist_gl.cpp", "matrix.translate((0.0f - center_x) * scale, (0.0f - center_y) * scale, -2.2f - high[2] * scale);", "matrix.translate((0.0f - center_x) * scale, (0.0f - center_y) * scale, -2.2f);", "the geometry icon ignores the depth of the box"),
    ("src/artist_gl.cpp", "std::int64_t(width) * height > 0x4000", "std::int64_t(width) * height > 0x8000", "the glyph bitmaps accept more than 0x4000 pixels"),
    ("src/artist_gl.cpp", "glPixelZoom(zoom_factor, zoom_factor);", "glPixelZoom(1.0f, 1.0f);", "the image editor ignores the zoom"),
    ("src/artist_gl.cpp", "(view.stipple >> 1) | 0x8000u", "(view.stipple >> 1) | 0x4000u", "the stipple pattern rotates into the wrong bit"),
    ("src/artist_gl.cpp", "glClearColor(0.69999999f, 0.69999999f, 0.69999999f, 1.0f);", "glClearColor(0.6f, 0.6f, 0.6f, 1.0f);", "the font editor clears to another gray"),
    ("src/artist_gl.cpp", "glClearColor(0.80000001f, 0.80000001f, 0.80000001f, 0.0f);", "glClearColor(0.9f, 0.9f, 0.9f, 0.0f);", "the image editor clears to another gray"),
    ("src/artist_gl.cpp", "(ury - v11) * 0.5f", "(ury - v11) * 0.25f", "the font editor centres the string wrongly"),
    ("src/editor_overlay.cpp", "static_cast<float>(static_cast<double>(lo) * 1.200000047683716 + centre)", "static_cast<float>(static_cast<double>(lo) * 1.25 + centre)", "the overlay axes are 1.25 times the half size"),
    ("src/editor_overlay.cpp", "(100.0 - static_cast<double>(size_percent)) * 0.5 * 0.01", "(100.0 - static_cast<double>(size_percent)) * 0.5 * 0.0101", "the safe area margin is computed in double"),
    # the colours and extents that only the pixels show (artist_engine_unit, the engine's frames with this drawing)
    ("src/editor_overlay.cpp", "if (s.group) glColor4f(1, 1, 0.5f, 1); else glColor4f(0, 1, 0, 1);", "if (!s.group) glColor4f(1, 1, 0.5f, 1); else glColor4f(0, 1, 0, 1);", "group and object box colours swapped"),
    ("src/editor_overlay.cpp", "glColor4f(1, 0, 0, 1); glVertex3f(0, 0, 0); glVertex3f(length[1], 0, 0);", "glColor4f(1, 0, 0, 1); glVertex3f(0, 0, 0); glVertex3f(length[1] * 0.8f, 0, 0);", "the right x axis is drawn short"),
    ("src/editor_overlay.cpp", "glColor4f(0.5f, 0.5f, 0.7f, 1);", "glColor4f(0.5f, 1, 0.5f, 1);", "the title area in the safe area colour"),
    ("src/editor_overlay.cpp", "glVertex2f(static_cast<float>(r[2]), static_cast<float>(r[3]));\n            glVertex2f(static_cast<float>(r[0]), static_cast<float>(r[3]));", "glVertex2f(static_cast<float>(r[2]), static_cast<float>(r[3]) - 3);\n            glVertex2f(static_cast<float>(r[0]), static_cast<float>(r[3]) - 3);", "the area frames' top side lower"),
    ("src/editor_overlay.cpp", "glColor3f(1.0f, 0.2f, 0.2f);", "glColor3f(1.0f, 1.0f, 1.0f);", "the zoom rectangle is white"),
    ("src/editor_overlay.cpp", "{{0.6f, 1.0f, 0.6f}, {0.2f, 0.2f, 0.2f}, {0.5f, 0.5f, 0.5f}}", "{{0.6f, 1.0f, 0.6f}, {0.5f, 0.5f, 0.5f}, {0.2f, 0.2f, 0.2f}}", "grid shades swapped"),
]
targets = ["artist_gl_tests", "artist_overlay_tests", "artist_link_tests", "artist_engine_tests"]
build = ["cmake", "--build", build_dir, "--target"] + targets + ["--", "-j8"]
exes = [os.path.join(build_dir, t + ".exe") for t in targets]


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
only = sys.argv[3].split("|") if len(sys.argv) > 3 else None
for path, old, new, label in M:
    if only and not any(o in label for o in only):
        continue
    full = os.path.join(repo, path)
    backup = full + ".mutbak"
    shutil.copyfile(full, backup)
    try:
        text = open(full, encoding="utf-8", newline="").read()
        if "\r\n" in text:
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
