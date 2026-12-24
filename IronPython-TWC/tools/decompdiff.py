"""Order-insensitive comparison of two `ilspycmd -p` project trees.

ilspycmd emits members in metadata order, which follows the order in which
csc saw the source files (partial classes) and the member order inside each
file.  To compare behaviour rather than layout, every type body is split into
member blocks (a block starts at a line indented exactly one level deeper
than the type's braces, preceded by a blank line), nested types are
normalised recursively, blocks are sorted, and the resulting texts diffed.

usage: python decompdiff.py <dirA> <dirB> [--ignore File.cs ...]
Exit code 0 when the trees are equal after normalisation.
"""
import difflib
import os
import re
import sys

TYPE_RE = re.compile(r"\b(class|struct|interface)\b")


def blocks(lines, depth):
    """Split the lines of a body whose members are indented `depth` tabs."""
    ind = "\t" * depth
    out, cur = [], []
    for ln in lines:
        member_start = ln.startswith(ind) and not ln.startswith(ind + "\t") \
            and ln.strip() not in ("{", "}", "")
        if member_start and cur and cur[-1].strip() == "":
            out.append(cur)
            cur = []
        cur.append(ln)
    if cur:
        out.append(cur)
    return out


def sort_attributes(text, ind):
    """csc 2.0 emits a member's custom attributes in no stable order: sort each run."""
    out, run = [], []
    for l in text:
        if l.startswith(ind + "[") and not l.startswith(ind + "\t"):
            run.append(l)
            continue
        out.extend(sorted(run))
        run = []
        out.append(l)
    out.extend(sorted(run))
    return out


def normalise_block(block, depth):
    ind = "\t" * depth
    text = sort_attributes([l for l in block if l.strip() != ""], ind)
    if ind + "{" not in text:
        return "\n".join(text)
    open_i = text.index(ind + "{")
    head = text[:open_i]
    decl = [h for h in head if not h.lstrip().startswith("[")]
    if decl and TYPE_RE.search(decl[-1]) and "(" not in decl[-1].split("class")[0] and text[-1] == ind + "}":
        body = text[open_i + 1:-1]
        # re-split on the original lines (blank lines delimit members)
        orig_open = block.index(ind + "{")
        orig_close = len(block) - 1 - [l.rstrip() for l in block][::-1].index(ind + "}")
        inner = sorted(normalise_block(b, depth + 1) for b in blocks(block[orig_open + 1:orig_close], depth + 1))
        return "\n".join(head) + "\n" + ind + "{\n" + "\n".join(inner) + "\n" + ind + "}"
    return "\n".join(text)


def normalise_file(path):
    with open(path, encoding="utf-8-sig") as f:
        lines = [l.rstrip("\r") for l in f.read().split("\n")]
    # ilspycmd writes file-scoped namespaces, so types start at depth 0
    return "\n".join(sorted(normalise_block(b, 0) for b in blocks(lines, 0))).split("\n")


def files(root, ignore):
    res = {}
    for d, _, fs in os.walk(root):
        for f in fs:
            if f.endswith(".cs") and f not in ignore:
                p = os.path.join(d, f)
                res[os.path.relpath(p, root).replace("\\", "/")] = p
    return res


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    a, b = sys.argv[1], sys.argv[2]
    ignore = set(sys.argv[4:]) if len(sys.argv) > 3 and sys.argv[3] == "--ignore" else set()
    fa, fb = files(a, ignore), files(b, ignore)
    rc = 0
    for k in sorted(set(fa) | set(fb)):
        if k not in fa or k not in fb:
            print(f"### only in {'A' if k in fa else 'B'}: {k}")
            rc = 1
            continue
        na, nb = normalise_file(fa[k]), normalise_file(fb[k])
        if na != nb:
            rc = 1
            for l in difflib.unified_diff(na, nb, "A/" + k, "B/" + k, n=2, lineterm=""):
                print(l)
    return rc


if __name__ == "__main__":
    sys.exit(main())
