"""Optional development parity check; Python is not an engine dependency.

Uses the later vizrender.animation reconstruction (not everest.runtime's
superseded empirical easing). Reads mode fields as integer dwords, matching
BEZIER_HANDLE::Load's storage and the evaluator's integer comparisons.
"""
import argparse
import math
from pathlib import Path
import struct
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--legacy", type=Path, required=True)
    parser.add_argument("--engine", type=Path, required=True)
    parser.add_argument("corpus", type=Path)
    parser.add_argument("--stage", action="store_true", help="check director-local position sampling")
    args = parser.parse_args()
    sys.path[:0] = [str(args.legacy), str(args.legacy / "work")]
    from peaklib.container import PeakFile
    from peaklib.tagtree import parse_tree
    from everest.vizrender.animation import BezierHandle, PosKey, PosChannel

    def walk(node):
        yield node
        for child in node.children:
            yield from walk(child)

    def containers(node):
        for child in node.children:
            if child.tag() == (3, 1):
                yield child
            elif child.tag() == (3, 3):
                yield from containers(child)

    def handle(node):
        values = [0.0, 0.3, 0, 0.0, 0.3, 0, 0]
        for leaf in node.children:
            if leaf.group == 14 and 1 <= leaf.sub <= 7:
                code = "I" if leaf.sub in (3, 6, 7) else "f"
                values[leaf.sub-1] = struct.unpack("<" + code, leaf.raw)[0]
        return BezierHandle(values)

    times = [-1.0, 0.0, 0.13, 0.7, 1.25, 2.002, 4.004, 10.0]
    paths = [args.corpus] if args.corpus.is_file() else sorted(args.corpus.rglob("*.peak"))
    samples = scenes = 0
    maximum = 0.0
    for path in paths:
        peak = PeakFile(path)
        if peak.kind != "Peak_Scene":
            continue
        tree = parse_tree(peak.payload)
        directors = []
        stage_count = sum(n.tag() == (12,24) for n in walk(tree))
        for director in (n for n in walk(tree) if n.tag() == (12,20)):
            record = next((n for n in walk(director) if n.tag() == (12,21)), None)
            if record is not None:
                offset, duration, size = struct.unpack("<ffI", record.raw[:12])
                directors.append((bytes(record.raw[12:12+size]), offset))
        if not stage_count and not directors:
            directors.append((b"Default", 0.0))
        if args.stage and stage_count > 1:
            raise AssertionError(f"{path}: multiple stages need explicit routing")
        root_list = next(n for n in walk(tree) if n.tag() == (3, 2))
        tracks = {}
        for index, container in enumerate(containers(root_list)):
            transform = container.find(4, 0)
            if transform is None:
                continue
            for prop in transform.children:
                if prop.group != 4 or prop.sub not in (1, 2, 3):
                    continue
                wrapper = prop.find(12, 17)
                header = wrapper.find(12, 15) if wrapper is not None else None
                if header is None:
                    continue
                keys = []
                for kn in header.findall(12, 16):
                    value = kn.find(12, 1)
                    if value is None or len(value.raw) != 12:
                        continue
                    time_node = value.find(12, 2)
                    if time_node is None:
                        continue
                    key = PosKey(struct.unpack("<f", time_node.raw)[0],
                                 struct.unpack("<3f", value.raw))
                    for node in walk(kn):
                        if node.tag() == (12, 33) and node.raw:
                            key.tangent = node.raw[0]
                        if node.tag() == (12, 47) and node.raw:
                            key.flag_2f = node.raw[0]
                        if node.tag() in ((12, 45), (12, 46)):
                            env = node.find(14, 0)
                            if env is not None:
                                if node.sub == 45:
                                    key.handle = handle(env)
                                else:
                                    key.speed_handle = handle(env)
                    keys.append(key)
                if not keys:
                    continue
                keys.sort(key=lambda k: k.time)
                flags = {n.sub: n.raw for n in header.children if n.group == 12}
                track = PosChannel(keys, swing=flags.get(38, b"\0")[0],
                                   loop=flags.get(39, b"\0")[0],
                                   loop_counter=struct.unpack("<I", flags.get(40, b"\2\0\0\0"))[0])
                assignment = container.find(3,18)
                offset = None
                if assignment is not None and directors:
                    size = struct.unpack("<I", assignment.raw[:4])[0]
                    name = bytes(assignment.raw[4:4+size])
                    offset = next((offset for label, offset in directors if label == name), directors[0][1]) if name else directors[0][1]
                tracks[index, prop.sub] = track, struct.unpack("<3f", prop.raw), offset
        result = subprocess.run([str(args.engine), "sample-stage" if args.stage else "sample", str(path), *map(str, times)],
                                capture_output=True, text=True, check=True)
        rows = [line.split() for line in result.stdout.splitlines()]
        if len(rows) != len(tracks)*len(times):
            raise AssertionError(f"{path}: missing or extra native samples")
        for row in rows:
            index, prop = int(row[0]), int(row[1])
            time = float(row[2])
            track, rest, offset = tracks[index, prop]
            local = max(0, time-offset) if args.stage and offset is not None else time
            changed = track.do_animate_calculation(local) if not args.stage or offset is not None else False
            expected = track.current if changed else rest
            for actual, value in zip(map(float, row[3:]), expected):
                value = struct.unpack("<f", struct.pack("<f", value))[0]
                maximum = max(maximum, abs(actual-value))
                if not math.isclose(actual, value, rel_tol=1e-6, abs_tol=1e-4):
                    print('keys:', [(k.time, k.value) for k in track.keys], flush=True)
                    print('segments:', [(s.start, s.end, s.length) for s in track.segments], flush=True)
                    raise AssertionError(f"{path}: container={index} property={prop} t={time}: {actual} != {value}")
            samples += 1
        scenes += 1
        if scenes % 25 == 0:
            print(f"checked {scenes}/{len(paths)} scenes, {samples} samples", flush=True)
    if scenes == 0 or samples == 0:
        raise AssertionError("no animation samples checked")
    print(f"scenes={scenes} samples={samples} max_component_difference={maximum:.9g}")


if __name__ == "__main__":
    main()
