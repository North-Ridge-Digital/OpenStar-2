"""Summarises the traffic log of a videlicet-artist run (--verbose, the .err file): every distinct command shape the UI sent, which of them the engine answered with an ERROR,
and the error text. Numbers after '#' and the scene location are normalised, so one line is one kind of request.
usage: python -I log_errors.py <run.err> [--all] [--from <marker text>]
"""
import re
import sys


def shape(command):
    command = re.sub(r"SCENE\*[^ *]+(?:\*[^ *]+)*?\*TREE", "SCENE*<loc>*TREE", command)
    command = re.sub(r"#\d+", "#N", command)
    command = re.sub(r"\bGEOM\*\d+", "GEOM*N", command)
    command = re.sub(r"EDITOR\*\d+", "EDITOR*n", command)
    command = re.sub(r"0x[0-9a-fA-F]+", "0xH", command)
    return command


def main():
    path = sys.argv[1]
    show_all = "--all" in sys.argv
    marker = None
    if "--from" in sys.argv:
        marker = sys.argv[sys.argv.index("--from") + 1]
    sent = {}
    seen = {}
    order = []
    started = marker is None
    with open(path, "r", errors="replace") as f:
        for line in f:
            line = line.rstrip("\n")
            if not started:
                if marker in line:
                    started = True
                continue
            m = re.match(r"\[artist\] < (-?\d+) (.*)", line)
            if m:
                sent[m.group(1)] = m.group(2)
                if m.group(1) == "-1":
                    key = shape(m.group(2))
                    if key not in seen:
                        seen[key] = [0, "(no answer wanted)"]
                        order.append(key)
                    seen[key][0] += 1
                continue
            m = re.match(r"\[artist\] > (\d+) (.*)", line)
            if m and m.group(1) in sent:
                key = shape(sent[m.group(1)])
                answer = m.group(2)
                err = answer.startswith("ERROR")
                if key not in seen:
                    seen[key] = [0, ("ERROR " + re.sub(r"^ERROR <[^>]*> : ", "", answer)) if err else answer[:80]]
                    order.append(key)
                seen[key][0] += 1
    for key in order:
        count, answer = seen[key]
        if show_all or answer.startswith("ERROR"):
            print("%4d  %s   =>  %s" % (count, key, answer[:200]))


main()
