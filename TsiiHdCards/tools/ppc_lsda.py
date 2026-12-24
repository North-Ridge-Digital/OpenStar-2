#!/usr/bin/env python3
"""Dump the C++ exception tables of a 32-bit big-endian PowerPC ELF executable.

For every FDE with an LSDA (.gcc_except_table) it prints the function start, each
call-site range [start, end) -> landing pad and the action chain, i.e. the catch clauses
(typeinfo names; 0 = catch(...)) or cleanup. This recovers the try { } blocks and the
order of the catch handlers that Hex-Rays drops.

usage: ppc_lsda.py ELF [--func 0xADDR ...] [--json OUT]
Typeinfo names come from .dynsym (imported/exported typeinfo objects, copy-relocated or
referenced by R_PPC_ADDR32 relocations) and from the typeinfo-name strings they point at.
"""
import argparse
import json
import struct
import sys


class Elf:
    def __init__(self, path):
        self.d = open(path, "rb").read()
        d = self.d
        shoff, = struct.unpack_from(">I", d, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from(">HHH", d, 0x2E)
        self.secs = []
        for i in range(shnum):
            v = struct.unpack_from(">IIIIIIIIII", d, shoff + i * shentsize)
            self.secs.append(dict(name_off=v[0], type=v[1], flags=v[2], addr=v[3], off=v[4], size=v[5],
                                  link=v[6], info=v[7], entsize=v[9]))
        sh = self.secs[shstrndx]
        for s in self.secs:
            s["name"] = self.cstr(sh["off"] + s["name_off"])

    def cstr(self, off):
        e = self.d.index(b"\0", off)
        return self.d[off:e].decode("latin1")

    def sec(self, n):
        for s in self.secs:
            if s["name"] == n:
                return s

    def a2o(self, a):
        for s in self.secs:
            if s["type"] != 8 and s["addr"] and s["addr"] <= a < s["addr"] + s["size"]:
                return s["off"] + a - s["addr"]
        return None

    def u32(self, a):
        o = self.a2o(a)
        return struct.unpack_from(">I", self.d, o)[0] if o is not None else None

    def symbols(self):
        out = {}
        ds = self.sec(".dynsym")
        st = self.secs[ds["link"]]
        for i in range(ds["size"] // 16):
            nm, val, size, info, oth, shndx = struct.unpack_from(">IIIBBH", self.d, ds["off"] + 16 * i)
            if val:
                out[val] = self.cstr(st["off"] + nm)
        # R_PPC_ADDR32 relocations to imported typeinfo objects
        rd = self.sec(".rela.dyn")
        if rd:
            for i in range(rd["size"] // 12):
                off, inf, add = struct.unpack_from(">IIi", self.d, rd["off"] + 12 * i)
                if inf & 0xFF in (1, 19):  # ADDR32, COPY
                    nm, = struct.unpack_from(">I", self.d, ds["off"] + 16 * (inf >> 8))
                    out.setdefault(off, self.cstr(st["off"] + nm))
        return out


def uleb(d, p):
    r = s = 0
    while True:
        b = d[p]; p += 1
        r |= (b & 0x7F) << s; s += 7
        if b < 0x80:
            return r, p


def sleb(d, p):
    r = s = 0
    while True:
        b = d[p]; p += 1
        r |= (b & 0x7F) << s; s += 7
        if b < 0x80:
            if b & 0x40:
                r -= 1 << s
            return r, p


def read_enc(d, p, enc, pc):
    if enc == 0xFF:
        return None, p
    fmt = enc & 0x0F
    if fmt == 0x01:
        v, p2 = uleb(d, p)
    elif fmt == 0x09:
        v, p2 = sleb(d, p)
    elif fmt in (0x00, 0x03):
        v, = struct.unpack_from(">I", d, p); p2 = p + 4
    elif fmt == 0x0B:
        v, = struct.unpack_from(">i", d, p); p2 = p + 4
    elif fmt == 0x02:
        v, = struct.unpack_from(">H", d, p); p2 = p + 2
    else:
        raise ValueError("enc %x" % enc)
    if enc & 0x70 == 0x10:
        v = (v + pc) & 0xFFFFFFFF
    return v, p2


def parse(path):
    e = Elf(path)
    d = e.d
    eh = e.sec(".eh_frame")
    syms = e.symbols()
    cies = {}
    p = eh["off"]
    end = eh["off"] + eh["size"]
    out = []
    while p < end:
        ln, = struct.unpack_from(">I", d, p)
        if ln == 0:
            break
        q = p + 4
        cid, = struct.unpack_from(">I", d, q)
        if cid == 0:  # CIE
            r = q + 5
            aug = d[r:d.index(b"\0", r)].decode()
            r += len(aug) + 1
            _, r = uleb(d, r); _, r = sleb(d, r); r += 1  # code/data align, RA reg (v1)
            info = {"aug": aug, "lsda_enc": 0xFF, "fde_enc": 0}
            if aug.startswith("z"):
                alen, r = uleb(d, r)
                ra = r
                for ch in aug[1:]:
                    if ch == "P":
                        penc = d[ra]; ra += 1
                        _, ra = read_enc(d, ra, penc, eh["addr"] + ra - eh["off"])
                    elif ch == "L":
                        info["lsda_enc"] = d[ra]; ra += 1
                    elif ch == "R":
                        info["fde_enc"] = d[ra]; ra += 1
            cies[p] = info
        else:
            cie = cies[q - cid]
            r = q + 4
            pc0, r = read_enc(d, r, cie["fde_enc"], eh["addr"] + r - eh["off"])
            rng, r = read_enc(d, r, cie["fde_enc"] & 0x0F, 0)
            lsda = None
            if cie["aug"].startswith("z"):
                alen, r = uleb(d, r)
                if "L" in cie["aug"]:
                    lsda, _ = read_enc(d, r, cie["lsda_enc"], eh["addr"] + r - eh["off"])
            if lsda:
                out.append(parse_lsda(e, syms, pc0, rng, lsda))
        p += 4 + ln
    return out


def tname(e, syms, a):
    if a == 0:
        return "..."
    n = syms.get(a, "")
    if n.startswith("_ZTI"):
        return n[4:]
    # local typeinfo: [vptr][name ptr]
    np = e.u32(a + 4)
    if np:
        o = e.a2o(np)
        if o is not None:
            return e.cstr(o)
    return "0x%x" % a


def parse_lsda(e, syms, fstart, frange, lsda):
    d = e.d
    p = e.a2o(lsda)
    base = lsda - p  # addr = off + base
    lpenc = d[p]; p += 1
    lpstart = fstart
    if lpenc != 0xFF:
        lpstart, p = read_enc(d, p, lpenc, base + p)
    ttenc = d[p]; p += 1
    ttbase = None
    if ttenc != 0xFF:
        off, p = uleb(d, p)
        ttbase = p + off
    csenc = d[p]; p += 1
    cslen, p = uleb(d, p)
    csend = p + cslen
    sites = []
    while p < csend:
        st, p = read_enc(d, p, csenc, 0)
        ln, p = read_enc(d, p, csenc, 0)
        lp, p = read_enc(d, p, csenc, 0)
        act, p = uleb(d, p)
        sites.append((st, ln, lp, act))
    actbase = csend

    def tt(idx):
        sz = {0x00: 4, 0x03: 4, 0x0B: 4, 0x02: 2}[ttenc & 0x0F]
        q = ttbase - idx * sz
        v, _ = read_enc(d, q, ttenc, base + q)
        return v

    res = {"func": fstart, "end": fstart + frange, "sites": []}
    for st, ln, lp, act in sites:
        chain = []
        if act:
            q = actbase + act - 1
            while True:
                filt, q2 = sleb(d, q)
                nxt, _ = sleb(d, q2)
                if filt > 0:
                    chain.append("catch(%s)" % tname(e, syms, tt(filt)))
                elif filt == 0:
                    chain.append("cleanup")
                else:
                    chain.append("exception-spec")
                if nxt == 0:
                    break
                q = q2 + nxt
        res["sites"].append({"start": fstart + st, "end": fstart + st + ln,
                             "lp": (lpstart + lp) if lp else None, "actions": chain or ["(no landing pad)" if not lp else "cleanup"]})
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("elf")
    ap.add_argument("--func", nargs="*")
    ap.add_argument("--json")
    a = ap.parse_args()
    res = parse(a.elf)
    if a.json:
        json.dump(res, open(a.json, "w"), indent=1)
    want = {int(x, 16) for x in (a.func or [])}
    for f in res:
        if want and f["func"] not in want:
            continue
        cat = [s for s in f["sites"] if any(x.startswith("catch") for x in s["actions"])]
        if want or cat:
            print("func 0x%08x..0x%08x" % (f["func"], f["end"]))
            for s in f["sites"]:
                if want or any(x.startswith("catch") for x in s["actions"]):
                    print("   [0x%08x,0x%08x) lp=%s  %s" % (s["start"], s["end"],
                          ("0x%08x" % s["lp"]) if s["lp"] else "-", ", ".join(s["actions"])))


if __name__ == "__main__":
    main()
