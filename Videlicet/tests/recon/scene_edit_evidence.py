"""Builds docs/SCENE_EDIT_EVIDENCE.md from a hand written template and the measurements.

usage: python -I scene_edit_evidence.py <template.md> <inv.json> <ops_table.tsv> <measurements-dir> <out.md>

  inv.json         output of command_inventory.py (every `<Class>::command` of viz.exe: verbs, parts, callees; the `engine` mark is a literal match in src/viz_engine.cpp)
  ops_table.tsv    output of scene_edit_ops_table (the operations of the editor with the viz.exe function each follows)
  measurements-dir renders/a2: corpus/<unit>.summary.txt, property_<unit>.txt, proof_renders report (render_report.txt)

Placeholders in the template: {{INVENTORY}} (families ranked by manual chapter, coverage by word), {{OPS}} (the full operation table), {{CORPUS}}, {{PROPERTY}}, {{RENDERS}}, {{PROOFS}}.
Coverage is a word match (verbs and location parts of the inventory against the words of the editor's own rows): a first filter, the hand marks in the template decide.
"""
import collections
import json
import os
import re
import sys

CHAPTERS = [
    # (chapter of the viz|artist manual, regex on the command function name)
    ("Scene Tree", r"^SCENETREE::"),
    ("Container editor", r"^CONTAINER::"),
    ("Transformation editor", r"^(TRANSFORMATION|POSXYZ|ROTATION|SCALING|CENTER)::"),
    ("Geometry editor", r"^(GEOMETRY|GEOM_[A-Z_]+|EPolygon|EV_GEOM|GEOM_IMPORTED|GEOM_BASE)::"),
    ("Text editor", r"^GEOM_TEXT::"),
    ("Material editor", r"^(Material|Color)::"),
    ("Texture editor", r"^(TEXTURE|PICTURE|Picture)::"),
    ("Alpha editor", r"^ALPHA::"),
    ("Key editor", r"^KEY::"),
    ("Expert editor", r"^EXPERT::"),
    ("Mask editor", r"^(WindowMask|CACHE_SOURCE|CACHE_TARGET)::"),
    ("Shadow, projector, extrusion editors", r"^(SHADOW|ShadowCaster|ShadowReceiver|Projector|PROJECTOR|EXTRUSION|Extrusion|ProjectionTarget)[A-Za-z_]*::"),
    ("Light editor", r"^(LIGHT|Light)::"),
    ("Camera editor", r"^(Rendercamera|Camera)::"),
    ("Stage editor: stage, directors, keyframes", r"^AN_(STAGE|DIRECTOR|ACTION|BASE|CHANNEL_BASE|KEY_BASE|KEY_EVENT|CHANNEL_EVENT|KEY_ACTION|CHANNEL_ACTION)"),
    ("Stage editor: animation channels and keys", r"^AN_"),
    ("Function database / plugins", r"^(FUNCTION|FUNC_PLUGIN|Plugin|SHADER|SHADER_PLUGIN|GEOM_PLUGIN)::"),
    ("Scene setup menu / scene settings", r"^SCENE::"),
    ("Devices, audio, Targa3200, CGP", r"^(SoundChannel|Sound|Targa3200|CVTarga3200Channel|CgpClip|CgpClipChannel|AN_DEVICE)"),
    ("Undo / redo", r"^UNDOREDO::"),
]


def chapter_of(name):
    for title, pattern in CHAPTERS:
        if re.search(pattern, name):
            return title
    return "Other (pools, system, communication, playlists)"


def words_of_row(path, verb):
    return set(re.findall(r"[A-Z][A-Z0-9_]{1,}", path + " " + verb))


def main():
    template, inv_path, ops_path, meas, out = sys.argv[1:6]
    inv = json.load(open(inv_path, encoding="utf-8"))
    rows = []
    for line in open(ops_path, encoding="utf-8"):
        f = line.rstrip("\n").split("\t")
        if len(f) >= 8:
            rows.append(f[:8])
    by_addr = collections.defaultdict(set)
    for fam, cmd, path, verb, addr, args, effect, kind in rows:
        w = words_of_row(path, verb)
        by_addr[cmd.upper()] |= w
        by_addr[addr.upper()] |= w
    # ---- inventory ----------------------------------------------------------------------------------------------------------------------------
    grouped = collections.defaultdict(list)
    for fn in inv:
        grouped[chapter_of(fn["name"])].append(fn)
    total_words = covered_words = 0
    out_lines = ["| manual chapter | command functions | words (verbs + location parts) | handled by the editor | functions with at least one handled word |", "|---|---|---|---|---|"]
    detail = []
    for title, _ in CHAPTERS + [("Other (pools, system, communication, playlists)", "")]:
        fns = grouped.get(title, [])
        if not fns:
            continue
        w_all = w_cov = touched = 0
        for fn in sorted(fns, key=lambda x: x["name"]):
            vocab = {v for v in fn["verbs"]} | {p.rstrip("*") for p in fn["parts"]}
            vocab = {v for v in vocab if re.fullmatch(r"[A-Z][A-Z0-9_]+", v)}
            mine = by_addr.get(fn["addr"].upper(), set())
            cov = vocab & mine
            w_all += len(vocab)
            w_cov += len(cov)
            touched += 1 if cov else 0
            engine_hits = sum(1 for v in vocab if fn["verbs"].get(v, {}).get("engine", "").startswith("literal"))
            detail.append((title, fn["name"], fn["addr"], fn["size"], len(vocab), len(cov), engine_hits, sorted(vocab - mine)))
        total_words += w_all
        covered_words += w_cov
        out_lines.append("| %s | %d | %d | %d | %d |" % (title, len(fns), w_all, w_cov, touched))
    out_lines.append("| **all** | **%d** | **%d** | **%d** | |" % (len(inv), total_words, covered_words))
    inventory = "\n".join(out_lines)
    inventory += "\n\nPer command function (only functions the editor touches or that belong to a scene editing chapter; `missing words` are the verbs and parts the editor does not handle):\n\n"
    inventory += "| chapter | function | address | bytes | words | handled | words with a literal in `serve` | missing words |\n|---|---|---|---|---|---|---|---|\n"
    for title, name, addr, size, nw, nc, eh, missing in detail:
        if title.startswith("Other") or title.startswith("Devices"):
            continue
        inventory += "| %s | `%s` | %s | %d | %d | %d | %d | %s |\n" % (title, name, addr, size, nw, nc, eh, ", ".join(missing[:14]) + (" ..." if len(missing) > 14 else ""))
    # ---- operation table ----------------------------------------------------------------------------------------------------------------------
    fam_rows = collections.OrderedDict()
    for r in rows:
        fam_rows.setdefault(r[0], []).append(r)
    ops = ""
    counts = collections.Counter()
    for fam, items in fam_rows.items():
        ops += "\n#### %s (command function %s)\n\n| location | verb | follows | arguments | effect | |\n|---|---|---|---|---|---|\n" % (fam, items[0][1])
        for _fam, _cmd, path, verb, addr, args, effect, kind in items:
            ops += "| %s | %s | %s | %s | %s | %s |\n" % (("`%s`" % path) if path else "", verb, addr, ("`%s`" % args) if args else "", effect.replace("|", "\\|"), kind)
            counts[kind or "table"] += 1
    ops_summary = "%d rows: %d from the table driven handlers (%d of them with an `emit` that the script generator uses), %d hand written." % (
        len(rows), sum(1 for r in rows if r[7] != "hand written"), sum(1 for r in rows if r[7] == "generated"), sum(1 for r in rows if r[7] == "hand written"))
    # ---- measurements -------------------------------------------------------------------------------------------------------------------------
    def read(path):
        p = os.path.join(meas, path)
        return open(p, encoding="utf-8-sig").read() if os.path.exists(p) else "(not generated)\n"

    corpus = ""
    for unit in ("hd", "xd", "sd"):
        s = read(os.path.join("corpus", unit + ".summary.txt")).split("\n")
        corpus += "- %s: %s\n" % (unit, s[0])
    prop = ""
    for unit in ("hd", "xd", "sd"):
        s = [l for l in read("property_%s.txt" % unit).split("\n") if l.startswith("scenes")]
        prop += "- %s: %s\n" % (unit, s[0] if s else "(not generated)")
    residuals = ""
    for unit in ("hd", "xd", "sd"):
        lines = read(os.path.join("corpus", unit + ".summary.txt")).split("\n")
        head = lines[0]
        res_i = next((k for k, l in enumerate(lines) if l.startswith("residual field paths")), None)
        notes_i = next((k for k, l in enumerate(lines) if l.startswith("not reproduced notes")), None)
        residuals += "\n**%s** (%s)\n\n| scenes | residual field path (normalised) |\n|---|---|\n" % (unit, head)
        res = [l.split("\t") for l in lines[res_i + 1:notes_i] if "\t" in l] if res_i is not None and notes_i is not None else []
        for n, p in res[:14]:
            residuals += "| %s | `%s` |\n" % (n, p.replace("tree.roots.[*].children[*]+.container", "container"))
        residuals += "\n| occurrences | not reproduced (no command, or the command is rejected) |\n|---|---|\n"
        notes = []
        if notes_i is not None:
            for l in lines[notes_i + 1:]:
                if not l.strip():
                    break
                notes.append(l.split("\t"))
        for n, p in notes[:8]:
            residuals += "| %s | %s |\n" % (n, p.replace("|", "\\|"))
    renders = read("render_report.txt")
    proofs = ""
    for line in open(os.path.join(os.path.dirname(template), "..", "..", "tests", "scene_edit", "proofs.tsv"), encoding="utf-8") if os.path.exists(os.path.join(os.path.dirname(template), "..", "..", "tests", "scene_edit", "proofs.tsv")) else []:
        f = line.rstrip("\n").split("\t")
        if len(f) >= 6:
            proofs += "| `%s` | %s | `%s` | `%s` | %s |\n" % (f[2], f[1], f[3][:16], f[4][:16], f[5])
    text = open(template, encoding="utf-8").read()
    text = text.replace("{{INVENTORY}}", inventory).replace("{{OPS}}", ops_summary + "\n" + ops).replace("{{CORPUS}}", corpus).replace("{{PROPERTY}}", prop).replace("{{RESIDUALS}}", residuals)
    text = text.replace("{{RENDERS}}", "```\n" + renders.strip() + "\n```").replace("{{PROOFS}}", proofs)
    open(out, "w", encoding="utf-8").write(text)
    print("wrote", out, len(text), "bytes;", len(inv), "command functions;", len(rows), "operation rows")


main()
