"""A6a corpus check: the engine's database listings and icons against the file system.

usage: python -I pool_listing_check.py <data directory> <dump file made by pool_listing_dump>

The data directory (a unit's `data`) is read only. The expectation is built here with os.walk / os.stat / open (no engine code):
 * every pool: the set of folders GET_ALL_GROUPS lists equals the set of directories whose names pass the folder rules of Pool::is_valid_directory_name /
   select_dir_0 (no `*()!#$%^"'?/\\`, not `.svn`, no `.peak` `.icon` `.asset` in the name);
 * every folder (and the root): GET_DETAIL lists exactly the `<name>.peak` files, in byte order, with `%010ld` modification times equal to os.stat;
   GET_GROUPS_DETAIL lists the sub folders with the flag 1 when a valid sub folder exists;
 * every object: the icon the engine sends has the width, height and bytes of the `<name>.icon` file (P6 header skipped), `none` when there is no file.
Prints a summary and exits 1 on the first kind of mismatch it finds more than zero times."""
import os
import re
import sys

POOLS = {"SCENE": "scene", "GEOM": "geom", "MATERIAL": "material", "FONT": "font", "IMAGE": "image"}
BAD = set('*()!#$%^"\'?/\\')


def valid_folder(name):
    return not (set(name) & BAD) and name != ".svn"


def skipped(name):
    return ".peak" in name or ".icon" in name or ".asset" in name


def folders_of(root):
    out = []
    for base, dirs, _files in os.walk(root):
        dirs[:] = sorted(d for d in dirs if valid_folder(d) and not skipped(d))
        rel = os.path.relpath(base, root).replace("\\", "/")
        if rel != ".":
            out.append(rel)
    return out


def read_icon(path):
    data = open(path, "rb").read()
    m = re.match(rb"P6[ \n]+(\d+)[ \n]+(\d+)[ \n]+255[ \n]", data)
    if not m:
        return None
    w, h = int(m.group(1)), int(m.group(2))
    rgb = data[m.end():m.end() + w * h * 3]
    if len(rgb) < w * h * 3:
        return None
    return w, h, sum(rgb), rgb[0], rgb[-1]


def main():
    data_dir, dump = sys.argv[1], sys.argv[2]
    lines = [l.rstrip("\n").split("\t") for l in open(dump, encoding="utf-8", errors="replace")]
    problems = {}
    counts = {"folders": 0, "objects": 0, "icons": 0, "icons_none": 0}

    def bad(kind, text):
        problems.setdefault(kind, []).append(text)

    expected_objects = {}
    for pool, directory in POOLS.items():
        root = os.path.join(data_dir, directory)
        if not os.path.isdir(root):
            continue
        want = set(folders_of(root))
        listed = [l for l in lines if l[0] == "ALL" and l[1] == pool]
        got = set(t[len(pool) + 1:] for t in (listed[0][2].split() if listed else []) if t.startswith(pool + "*"))
        counts["folders"] += len(want)
        if got != want:
            bad("folders", "%s: %d listed, %d on disk; only listed %s; only on disk %s" % (pool, len(got), len(want), sorted(got - want)[:3], sorted(want - got)[:3]))
        for folder in [""] + sorted(want):
            path = os.path.join(root, folder) if folder else root
            names = [n[:-5] for n in sorted(n for n in os.listdir(path) if n.endswith(".peak") and os.path.isfile(os.path.join(path, n)))]  # alphasort: the file names with their extension
            row = [l for l in lines if l[0] == "DETAIL" and l[1] == pool and l[2] == folder]
            answer = row[0][3] if row else ""
            items = re.findall(r"\{%s\*(\S+) \{\} \{\} \{\} (\S+) \}" % re.escape(pool), answer)
            got_names = [i[0].rsplit("/", 1)[-1] for i in items]
            counts["objects"] += len(names)
            if got_names != names:
                bad("objects", "%s/%s: %d listed, %d on disk" % (pool, folder, len(got_names), len(names)))
                continue
            for (location, date), name in zip(items, names):
                expected_objects[(pool, location)] = os.path.join(path, name)
                if location != (folder + "/" + name if folder else name):
                    bad("locations", "%s: %s" % (pool, location))
                want_date = "%010d" % (int(os.stat(os.path.join(path, name + ".peak")).st_mtime) & 0x7FFFFFFF)
                if date != want_date:
                    bad("dates", "%s/%s: %s vs %s" % (pool, location, date, want_date))
            sub = [d for d in sorted(os.listdir(path)) if os.path.isdir(os.path.join(path, d)) and valid_folder(d) and not skipped(d)]
            row = [l for l in lines if l[0] == "GROUPS" and l[1] == pool and l[2] == folder]
            answer = row[0][3] if row else ""
            groups = re.findall(r"\{ %s\*(\S+)  ([01]) \}" % re.escape(pool), answer)
            if [g[0].rsplit("/", 1)[-1] for g in groups] != sub:
                bad("groups", "%s/%s: %s vs %s" % (pool, folder, [g[0] for g in groups][:3], sub[:3]))
            for (g, flag), name in zip(groups, sub):
                child = os.path.join(path, name)
                has = any(os.path.isdir(os.path.join(child, d)) and valid_folder(d) and not skipped(d) for d in os.listdir(child))
                if (flag == "1") != has:
                    bad("flags", "%s/%s: %s" % (pool, g, flag))
    for l in lines:
        if l[0] != "ICON":
            continue
        pool, location = l[1], l[2]
        base = expected_objects.get((pool, location))
        if base is None:
            continue
        want = read_icon(base + ".icon") if os.path.isfile(base + ".icon") else None
        if want is None:
            if l[3] != "none":
                bad("icons", "%s/%s: the engine sent an icon, there is no file" % (pool, location))
            counts["icons_none"] += 1
            continue
        counts["icons"] += 1
        got = (" ".join(l[3:]) if len(l) > 3 else "").replace("\t", " ").split()
        if [int(x) for x in got] != [want[0], want[1], want[2], want[3], want[4]]:
            bad("icons", "%s/%s: %s vs %s" % (pool, location, got, want))
    print("folders %(folders)d, objects %(objects)d, icons compared %(icons)d, objects without icon file %(icons_none)d" % counts)
    if problems:
        for kind, items in problems.items():
            print("MISMATCH %s: %d, e.g. %s" % (kind, len(items), items[0]))
        sys.exit(1)
    print("every listing, date, folder flag and icon equals the file system")


main()
