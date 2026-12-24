"""Seeded synthetic parameter sets for the SDK geometry plugin oracle (docs/GEOMETRY_ORACLE.md), beyond the corpus:
every Noggi mode/alignment/crop, Ring partial sweeps and hole-less fans, Rectangle tessellation/bevel/vertex colours, Sphere tessellation/opening/texture modes.
usage: python geometry_oracle_synthetic.py <output> [count per plugin]"""
import random, sys

def f(x):
    return '%.6g' % x

def main():
    out, n = sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 150
    r = random.Random(20261218)
    lines = []
    for _ in range(n):
        lines.append('Circle corners=%d' % r.choice([3, 4, 5, 7, 12, 33, 80, 150, 300, 301]))
        inner = r.choice([0, 0, 10, 25, 49.5, 60, -5])
        lines.append('Ring Angle=%s InnerRadius=%s OuterRadius=%s Rotation=%s corners=%d' % (
            f(r.choice([360, 360, 90, 45.5, 180, 270, 1, 359.9, r.uniform(0.5, 360)])), f(inner),
            f(r.choice([50, 0.5, 80, 120, 25])), f(r.choice([0, 360, 90, 203.5, 720.25, r.uniform(0, 1000)])),
            r.choice([3, 10, 64, 150, 1000])))
        bevel = r.choice([0, 0, 2, 5, 12.5, 50])
        colors = ' '.join('#%s=%08x' % (k, r.getrandbits(32)) for k in ('upperleft', 'lowerleft', 'upperright', 'lowerright'))
        lines.append('Rectangle Tesselation=%d bevel=%s corners=%d height=%s use_vertexcolors=%d width=%s %s' % (
            r.choice([1, 1, 2, 3, 7]), f(bevel), r.choice([0, 1, 3, 10, 20, 100]), f(r.choice([100, 0.5, 37.3, 250])),
            r.choice([0, 1]), f(r.choice([100, 1000, 12.25, 300])), colors))
        crop = [r.choice([-50, -20, -60]), r.choice([50, 20.5, 60]), r.choice([-50, -10, -70]), r.choice([50, 33, 80])]
        lines.append(('Noggi bevel_0=%s bevel_1=%s bevel_2=%s bevel_3=%s crop_bottom=%s crop_left=%s crop_right=%s crop_top=%s '
                      'doCrop=%d geomType=%d hAlignment=%d height=%s innerOutline=%d noEdgePoints=%d outlineWidth=%s stretch=%s '
                      'vAlignment=%d width=%s') % (
            f(r.choice([0, 0, 5, 10, 30])), f(r.choice([0, 5, 10, 49])), f(r.choice([0, 2, 10])), f(r.choice([0, 10, 25])),
            f(crop[2]), f(crop[0]), f(crop[1]), f(crop[3]), r.choice([0, 1]), r.choice([0, 0, 1]), r.choice([0, 1, 2]),
            f(r.choice([100, 4.5, 60, 0.5])), r.choice([0, 1, 2]), r.choice([0, 1, 4, 10, 30]),
            f(r.choice([1, 0.5, 3, 10])), f(r.choice([0, 0, 0.2, -0.4, 1])), r.choice([0, 1, 2]),
            f(r.choice([100, 244.1, 9.5, 0.75]))))
    # Sphere (2026-12-18): its own generator so the earlier plugins' sets stay as they were
    s = random.Random(20261219)
    for _ in range(n):
        lines.append('Sphere angle_lon=%s rotation_lon=%s tesselation=%d texture=%d' % (
            f(s.choice([0, 0, 90, 180, 359.5, 360, s.uniform(0, 360)])), f(s.choice([0, 0, 45, 90.25, 270, s.uniform(0, 360)])),
            s.choice([3, 4, 5, 8, 16, 33, 40, 40, 64, 100, 361]), s.choice([0, 1, 2])))
    with open(out, 'w') as o:
        o.write('\n'.join(sorted(set(lines))) + '\n')

if __name__ == '__main__':
    main()
