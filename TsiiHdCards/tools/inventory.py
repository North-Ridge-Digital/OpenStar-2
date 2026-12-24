#!/usr/bin/env python3
"""Inventory of the decoder (TSTORM2) and encoder (MISTRAL) card root filesystems, and of
the DaVinci (DM6467 ARM) ramdisks they carry.

Reads the extracted trees under G:/i2cards/extracted (read-only) and their *.manifest.txt
sidecars (mode/uid/size/link/device for every entry), hashes every regular file, applies the
classification table below (path -> owner/component/version/reconstruct?), pulls version
strings out of third-party binaries, and writes docs/INVENTORY.md plus
docs/inventory.json.

usage: inventory.py <i2cards/extracted> <repo>
"""
import hashlib
import json
import os
import re
import sys

# (regex on path relative to the tree root, owner, component, note)
# owner: 3DC = written by The 3D Crew (TWC's in-house developer group in Atlanta, authors of the
#        IntelliStar software and cards); 3DC-cfg = 3D Crew script/config/data; 3DC-fw = 3D Crew
#        DSP boot image; 3DC-hw = 3D Crew hardware design (FPGA bitstream, not software);
#        3P = third party; 3P+3DC = third-party base built/adapted by the 3D Crew;
#        secret = key material (hash only)
RULES = [
    (r"^twc/tsii\.x$", "3DC", "tsii.x on-card daemon (C++, boost.thread 1.38)", "src/ppc/apps/tsii"),
    (r"^twc/modules/ts2_pcie\.ko$", "3DC", "PCIe/MSGQ/HMC/IMC/DMA kernel module", "src/ppc/modules/ts2_pcie"),
    (r"^twc/modules/ts2_fpga\.ko$", "3DC", "FPGA (resizer/blender/mailbox/VITC) kernel module", "src/ppc/modules/ts2_fpga"),
    (r"^twc/modules/ts2_davinci\.ko$", "3P+3DC", "DM646x PCI host driver (TI pcidrv.c sample, 3D Crew-modified)", "src/ppc/modules/davinci"),
    (r"^twc/davinci/(TWCDM6467Server|TWCEncServer|TWCSerialServer|davUtil|saBootApp)$", "3DC",
     "DaVinci control server / boot tool", "src/ppc/apps/davinci"),
    (r"^twc/utils/(fw_printenv|fw_setenv)$", "3P", "U-Boot tools/env (fw_printenv), GPL", None),
    (r"^twc/utils/nanocom$", "3P", "nanocom serial terminal, GPL", None),
    (r"^twc/utils/termAdsp$", "3DC-cfg", "shell wrapper (nanocom on the ADSP console)", None),
    (r"^twc/utils/", "3DC", "board utility", "src/ppc/apps/utils"),
    (r"^twc/davinci/dsp\.uImage$", "3P", "MontaVista Linux 2.6.10_mvl401 kernel for the DM6467 ARM (TI DVSDK)", None),
    (r"^twc/davinci/dsp\.ramdisk\.uImage$", "3P+3DC", "DM6467 ARM ramdisk: busybox/MontaVista userland + 3D Crew ARM apps (see DaVinci ramdisk section)", None),
    (r"^twc/davinci/u-boot\.davinci$", "3P", "U-Boot for the DM6467 ARM (TI DVSDK/PSP build)", None),
    (r"^twc/davinci/ublDaVinci.*\.bin$", "3P+3DC", "DM6467 user boot loader (TI UBL, speed-graded builds)", None),
    (r"^twc/davinci/bootscript.*\.img$", "3DC-cfg", "U-Boot script image for the DM6467 boot", None),
    (r"^twc/davinci/.*\.(par|cfg)$", "3DC-cfg", "TI codec parameter file (3D Crew settings)", None),
    (r"^twc/davinci/(bootAdsp|bootAdspMemTest|bootNielMemTest|encsetup|newsetup)$", "3DC-cfg", "shell script / setup text", None),
    (r"^twc/(davinci|nielsen)/.*\.bin$", "3DC-fw", "TI DSP boot-table image (TIPA) for the UART loader", None),
    (r"^twc/fpga/.*\.bin$", "3DC-hw", "FPGA bitstream (hardware design; out of scope)", None),
    (r"^twc/", "3DC-cfg", "3D Crew script", None),
    (r"^etc/dropbear/", "secret", "dropbear host key (hash only)", None),
    (r"^etc/(shadow|passwd)$", "3DC-cfg", "account database (not reproduced)", None),
    (r"^etc/", "3DC-cfg", "system configuration / init script", None),
    (r"^root/\.profile$", "3DC-cfg", "root shell profile", None),
    (r"^(bin|sbin|usr/bin|usr/sbin)/busybox$", "3P", "BusyBox", None),
    (r"^bin/(flashcp|flash_erase|flash_eraseall)$", "3P", "mtd-utils", None),
    (r"^usr/bin/dropbear$", "3P", "Dropbear SSH server", None),
    (r"^usr/bin/strace$", "3P", "strace", None),
    (r"^usr/bin/gdbserver$", "3P", "gdbserver", None),
    (r"^usr/share/udhcpc/", "3P", "BusyBox udhcpc default script", None),
    (r"^lib/libboost_", "3P", "Boost.Thread 1.38 (gcc42-mt)", None),
    (r"^lib/libstdc\+\+", "3P", "libstdc++ (GCC 4.2)", None),
    (r"^lib/libgcc_s", "3P", "libgcc_s (GCC 4.2)", None),
    (r"^lib/libz", "3P", "zlib", None),
    (r"^lib/", "3P", "GNU C library", None),
    (r"^usr/lib/", "3P", "library", None),
]

# DaVinci ARM ramdisk (inside dsp.ramdisk.uImage): the 3D Crew's apps live in /twc
DSP_RULES = [
    (r"^twc/(TWCDecode|TWCEncode|TWCAudEnc|TWCPreproc|twccp|mapdmaq.*|freqtst|disptest|mpeg2dump|TWCSerialServer|TWC\w+)$",
     "3DC", "DM6467 ARM application (TI Codec Engine client)", "src/davinci (see docs/davinci-arm.md for depth)"),
    (r"^twc/ts2_davinci\.ko$", "3DC", "DM6467 ARM-side kernel module (2.6.10)", "src/davinci/ts2_davinci"),
    (r"^twc/.*\.x64P$", "3P+3DC", "C64x+ DSP server image (TI codecs + Codec Server)", None),
    (r"^twc/(dsplinkk|cmemk)\.ko$", "3P", "TI DSP/BIOS Link / CMEM kernel module", None),
    (r"^twc/", "3DC-cfg", "script/config", None),
    (r"^", "3P", "MontaVista/BusyBox userland", None),
]

VERSION_PATTERNS = [
    rb"BusyBox v[0-9][0-9.]*[^\0\n]{0,40}",
    rb"GNU C Library [^\0\n]{0,80}",
    rb"Dropbear (?:sshd |SSH )?v?[0-9][0-9.]+",
    rb"dropbear_[0-9][0-9.]+",
    rb"strace -- version [0-9.]+|strace [0-9]\.[0-9.]+",
    rb"GNU gdbserver [^\0\n]{0,40}",
    rb"deflate [0-9.]+ Copyright[^\0\n]{0,40}",
    rb"GLIBCXX_3\.4\.[0-9]+",
    rb"U-Boot [0-9][^\0\n]{0,40}",
    rb"Linux version [^\0\n]{0,100}",
    rb"flashcp v?[0-9.]+|\$Revision: [0-9.]+ \$",
    rb"GCC: \([^)]*\) [0-9.]+",
]


def classify(rel, rules):
    for rx, owner, comp, src in rules:
        if re.search(rx, rel):
            return owner, comp, src
    return "?", "?", None


def versions(path):
    try:
        data = open(path, "rb").read()
    except OSError:
        return ""
    found = []
    for p in VERSION_PATTERNS:
        ms = sorted({m.group(0).decode("latin1").strip() for m in re.finditer(p, data)})
        if p == rb"GLIBCXX_3\.4\.[0-9]+" and ms:
            ms = [max(ms, key=lambda s: int(s.rsplit(".", 1)[1]))]
        if p == rb"GCC: \([^)]*\) [0-9.]+" and ms:
            ms = ms[:2]
        found += ms[:3]
    return "; ".join(found)


def read_manifest(path):
    ents = {}
    for ln in open(path, encoding="latin1"):
        ln = ln.rstrip("\n")
        if not ln:
            continue
        kind, rest = ln[0], ln[2:]
        parts = rest.split(" ")
        rel = parts[0]
        link = None
        if " -> " in rest:
            link = rest.split(" -> ", 1)[1]
        ents[rel] = {"kind": kind, "mode": parts[1] if len(parts) > 1 else "", "size": parts[4] if len(parts) > 4 else "",
                     "link": link, "raw": ln}
    return ents


def sha(path):
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        for b in iter(lambda: fh.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def tree(root, manifest, rules, override=None):
    """override: a better extraction of the same filesystem; regular files are read from it
    when present (the G:\\i2cards DaVinci ramdisk extraction truncates files that need ext2
    double-indirect blocks, i.e. everything over 0x43000 bytes)."""
    man = read_manifest(manifest)
    out = []
    for rel, m in sorted(man.items()):
        if m["kind"] == "d":
            continue
        rec = {"path": rel, "kind": m["kind"], "mode": m["mode"]}
        p = os.path.join(root, rel)
        if override and os.path.isfile(os.path.join(override, rel)):
            p = os.path.join(override, rel)
        if m["kind"] == "f":
            rec["size"] = os.path.getsize(p)
            rec["sha256"] = sha(p)
        elif m["kind"] == "l":
            rec["link"] = m["link"]
        else:
            rec["dev"] = m["raw"]
        owner, comp, src = classify(rel, rules)
        if m["kind"] == "l":
            owner, comp, src = ("3P" if "busybox" in (m["link"] or "") else "link"), "symlink -> " + (m["link"] or ""), None
        if m["kind"] in "cb":
            owner, comp, src = "dev", "device node", None
        rec.update(owner=owner, component=comp, source=src)
        if m["kind"] == "f" and owner in ("3P", "3P+3DC") or rel.endswith((".ko", ".x")) or rel.startswith("twc/utils/"):
            rec["versions"] = versions(p)
        out.append(rec)
    return out


# debugfs rdump of dsp.ramdisk.uImage (64-byte header stripped, gunzipped), see docs/INVENTORY.md
RAMDISK_FULL = "G:/OS2-stage/hdcards/davinci-ramdisk-full"


def main():
    ex, repo = sys.argv[1], sys.argv[2]
    tools = os.path.join(ex, "tools")
    inv = {
        "decoder": tree(os.path.join(ex, "decoder"), os.path.join(ex, "decoder.manifest.txt"), RULES),
        "encoder": tree(os.path.join(ex, "encoder"), os.path.join(ex, "encoder.manifest.txt"), RULES),
        "dsp_ramdisk_dec": tree(os.path.join(tools, "dsp_ramdisk_dec_x"), os.path.join(tools, "dsp_ramdisk_dec_manifest.txt"), DSP_RULES,
                                os.path.join(RAMDISK_FULL, "dec")),
        "dsp_ramdisk_enc": tree(os.path.join(tools, "dsp_ramdisk_enc_x"), os.path.join(tools, "dsp_ramdisk_enc_manifest.txt"), DSP_RULES,
                                os.path.join(RAMDISK_FULL, "enc")),
    }
    os.makedirs(os.path.join(repo, "docs"), exist_ok=True)
    json.dump(inv, open(os.path.join(repo, "docs", "inventory.json"), "w"), indent=1)
    md = []
    for name, ents in inv.items():
        files = [e for e in ents if e["kind"] == "f"]
        by = {}
        for e in files:
            by[e["owner"]] = by.get(e["owner"], 0) + 1
        md.append(f"## {name}: {len(files)} files, {sum(e['kind']=='l' for e in ents)} symlinks, "
                  f"{sum(e['kind'] in 'cb' for e in ents)} device nodes")
        md.append("")
        md.append("by owner: " + ", ".join(f"{k} {v}" for k, v in sorted(by.items())))
        md.append("")
        md.append("| path | size | sha256 (first 16) | owner | component | versions / notes | reconstruction |")
        md.append("|---|---|---|---|---|---|---|")
        for e in ents:
            if e["kind"] == "l" and e["owner"] == "3P":
                continue  # busybox applet links: counted above
            if e["kind"] != "f":
                if e["kind"] == "l":
                    md.append(f"| {e['path']} | link | | {e['owner']} | {e['component']} | | |")
                continue
            md.append(f"| {e['path']} | {e['size']} | {e['sha256'][:16]} | {e['owner']} | {e['component']} | "
                      f"{e.get('versions','').replace('|','/')} | {e['source'] or ''} |")
        md.append("")
    # encoder/decoder differences
    d = {e["path"]: e for e in inv["decoder"] if e["kind"] != "d"}
    n = {e["path"]: e for e in inv["encoder"] if e["kind"] != "d"}
    md.append("## Decoder vs encoder rootfs")
    md.append("")
    md.append("| path | decoder | encoder |")
    md.append("|---|---|---|")
    for p in sorted(set(d) | set(n)):
        a, b = d.get(p), n.get(p)
        ka = a and (a.get("sha256") or a.get("link") or a.get("dev"))
        kb = b and (b.get("sha256") or b.get("link") or b.get("dev"))
        if ka != kb:
            fa = "absent" if not a else (f"{a.get('size','')} {ka[:16]}" if a.get("sha256") else ka)
            fb = "absent" if not b else (f"{b.get('size','')} {kb[:16]}" if b.get("sha256") else kb)
            md.append(f"| {p} | {fa} | {fb} |")
    md.append("")
    open(os.path.join(repo, "docs", "inventory-tables.md"), "w", encoding="utf-8").write("\n".join(md) + "\n")
    print("ok", {k: len(v) for k, v in inv.items()})


if __name__ == "__main__":
    main()
