"""Trace the PEAK tag stack (mirrors src/peak/tags.cpp parse_tags) and print
events in a byte window. Read-only.

usage: python peak_trace.py <file.peak> <from> <to>
"""
import sys
sys.path.insert(0, __file__.rsplit("\\", 1)[0].rsplit("/", 1)[0])
from peak_payload import payload

PSTR = {0x021e, 0x0220, 0x023e, 0x0c1f, 0x0a05}
U8 = {0x0224, 0x0c26, 0x0c27}
U32 = {0x0221, 0x0223, 0x0242, 0x025d, 0x025f, 0x0261, 0x026b, 0x0408, 0x0409,
       0x0c28, 0x0e01, 0x0e03, 0x0e04, 0x0e06, 0x0e07, 0x0215, 0x021c, 0x0272,
       0x023b, 0x0601}
F32 = {0x0222, 0x026a, 0x0c02, 0x0e02, 0x0e05, 0x023a, 0x0602}
F64 = {0x2a08, 0x2a09, 0x2a0a, 0x2a0b}
THREE = {0x0265, 0x0266, 0x0267}


def leaf_len(tag, d, pos):
    if tag in PSTR:
        return 4 + int.from_bytes(d[pos:pos + 4], "little"), True
    if tag in U8:
        return 1, False
    if tag in F64:
        return 8, False
    if tag in THREE:
        return 12, False
    if tag in U32 | F32:
        return 4, False
    return None, False


def trace(d, lo, hi):
    stack = [(0, 0, 0)]
    pos = 0
    last_close = (-1, 0, 0)
    while pos < len(d):
        if d[pos] != 0xfe:
            pos += 1
            continue
        if d[pos + 1] == 0xfe:
            pos += 2
            continue
        g, s = d[pos + 1], d[pos + 2]
        ind = "  " * (len(stack) - 1)
        show = lo <= pos <= hi
        if len(stack) > 1 and g == (~stack[-1][0] & 255) and s == (~stack[-1][1] & 255):
            if show:
                print("%d %sCLOSE %02x:%02x" % (pos, ind[:-2], stack[-1][0], stack[-1][1]))
            stack.pop()
            last_close = (pos + 3, g, s)
            pos += 3
            continue
        rec = False
        for depth in range(len(stack), 2, -1):
            a = stack[depth - 2]
            if g == (~a[0] & 255) and s == (~a[1] & 255):
                if show:
                    print("%d %sRECOVER-CLOSE %02x:%02x (drops %d) stack=%s" % (pos, ind, a[0], a[1], len(stack) - (depth - 2), " ".join("%02x:%02x@%d" % (x, y, p) for x, y, p in stack)))
                del stack[depth - 2:]
                last_close = (pos + 3, g, s)
                pos += 3
                rec = True
                break
        if rec:
            continue
        if pos == last_close[0] and (g, s) == last_close[1:]:
            if show:
                print("%d %sDUP-CLOSE %02x:%02x" % (pos, ind, g, s))
            pos += 3
            last_close = (pos, g, s)
            continue
        if g == 0xfc and s == 0xfc and stack[-1][:2] == (3, 2):
            pos += 3
            continue
        if g >= 0x80:
            print("%d FAIL unmatched close %02x:%02x stack=%s" % (pos, g, s, [("%02x:%02x" % (a, b)) for a, b, _ in stack]))
            return
        tag = (g << 8) | s
        n, _ = leaf_len(tag, d, pos + 3)
        if n is not None:
            p = pos + 3
            if tag in PSTR:
                p += 4
                length = n - 4
            else:
                length = n
            got = 0
            while p < len(d) and (tag in PSTR or got < length):
                if d[p] == 0xfe:
                    if d[p + 1] == 0xfe:
                        got += 1
                        p += 2
                        continue
                    break
                got += 1
                p += 1
            if len(d) - p >= 3 and d[p] == 0xfe and d[p + 1] == (~g & 255) and d[p + 2] == (~s & 255):
                p += 3
            if show:
                print("%d %sleaf %02x:%02x len=%d" % (pos, ind, g, s, length))
            pos = p
            continue
        if show:
            print("%d %sOPEN %02x:%02x" % (pos, ind, g, s))
        stack.append((g, s, pos))
        pos += 3


if __name__ == "__main__":
    d = payload(sys.argv[1])
    trace(d, int(sys.argv[2]), int(sys.argv[3]))
