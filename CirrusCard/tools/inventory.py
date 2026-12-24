#!/usr/bin/env python3
"""inventory.py -- classify every file of the Cirrus (i2Jr ADOM card) rootfs and the
card package, with sizes, sha256 and version evidence; writes docs/INVENTORY.md.

usage: python3 tools/inventory.py <rootfs dir> <package dir> > docs/INVENTORY.md

The classification table below is the result of the RE survey (strings, .comment,
.modinfo, source paths embedded in the binaries); each entry names its evidence.
"""
import hashlib
import os
import re
import sys

TWC = "3D Crew"
TWC_BUILT = "third-party, built by the 3D Crew"
THIRD = "third-party"
CONF = "configuration"

# path -> (class, what, evidence / version, where reconstructed)
CLASS = {
    # --- 3D Crew applications -------------------------------------------------------------
    "twc/dispatcher.arm": (TWC, "card daemon: PCIe message rings, frame DMA, composite video/audio/CC/GPI playout, PCR->VCXO servo, stats", "6.15.0.5692; asserts name dispatcher.cpp, composite_thread.cpp, twc_thread.cpp, PcieMsgQ.cpp, pwm_control.cpp", "src/dispatcher"),
    "twc/run": (TWC, "boot script: loads modules + HDVPSS firmware, starts dispatcher", "shell", "scripts/twc"),
    "twc/run_dispatcher": (TWC, "runs dispatcher.arm, LED state, bypass on exit", "shell", "scripts/twc"),
    "twc/factory_test": (TWC, "factory test entry (kernel cmdline)", "shell", "scripts/twc"),
    "etc/init.d/rcS": (TWC, "init script: hostname I2Jr, MAC from EEPROM, /mnt/data/debug/runme, twc/run", "shell", "scripts/etc"),
    "etc/init.d/rc0": (TWC, "shutdown script", "shell", "scripts/etc"),
    "etc/version.txt": (TWC, "build stamp", "6.15.0.5692 Tue Jan 5 14:01:40 EST 2016", "-"),
    "lib/modules/2.6.37/twc_dma.ko": (TWC, "EDMA PCIe-outbound -> DDR frame copier, /dev/twc_dma, /proc/twc_dma", "modinfo description \"DMA driver for TWC cirrus board\"", "src/modules/twc_dma"),
    "lib/modules/2.6.37/pwm.ko": (TWC, "ti81xx_pwm: DMTIMER PWM output for the VCXO control voltage", "modinfo author ysun@weather.com", "src/modules/pwm"),
    "lib/modules/2.6.37/pwm_dev.ko": (TWC, "ti81xx_pwm platform device", "modinfo author ysun@weather.com", "src/modules/pwm_dev"),
    "lib/modules/2.6.37/timer.ko": (TWC, "dmtimer sysfs (/sys/kernel/dmtimer*): request/id/clksrc", "modinfo author ysun@weather.com", "src/modules/timer"),
    # --- TI / third-party built in the 3D Crew tree ----------------------------------------
    "bin/firmware_loader": (TWC_BUILT, "TI SysLink slave loader sample", "syslink_2_10_03_20 samples (built from /home/celliott/ti-ezsdk_dm814x-evm_5_04_00_11)", "decomp only"),
    "lib/modules/2.6.37/syslink.ko": (TWC_BUILT, "TI SysLink IPC", "syslink_2_10_03_20, built by ysun under .../i2Jr/cirrus/src/embedded", "not reimplemented"),
    "lib/modules/2.6.37/vpss.ko": (TWC_BUILT, "TI HDVPSS proxy driver", "TI PSP 04.01 (Yihe Hu)", "not reimplemented"),
    "lib/modules/2.6.37/ti81xxfb.ko": (TWC_BUILT, "TI HDVPSS framebuffer", "TI PSP", "not reimplemented"),
    "lib/modules/2.6.37/ti81xxvo.ko": (TWC_BUILT, "TI HDVPSS V4L2 video output (/dev/video3 = SD VENC)", "TI PSP", "not reimplemented"),
    "lib/modules/2.6.37/tvp7002.ko": (TWC_BUILT, "TVP7002 video decoder", "upstream/RidgeRun", "not reimplemented"),
    "usr/share/ti/ti-media-controller-utils/dm814x_hdvpss.xem3": (THIRD, "HDVPSS M3 firmware", "HDVPSS_01_00_01_37 (omx-ti81xx-src_05_02_00_38, bios 6_32/6_33, ipc 1_23_02_27)", "-"),
    "lib/libtirpe.so.1.00": (THIRD, "TI RPE (remote processor execute) library", "Rpe_create...; unused by 3D Crew binaries", "-"),
    # --- generic userland ----------------------------------------------------------------
    "bin/busybox": (THIRD, "BusyBox", "v1.20.2 (2015-10-14)", "-"),
    "bin/dropbearmulti": (THIRD, "Dropbear SSH", "2012.55", "-"),
    "usr/sbin/ethtool": (THIRD, "ethtool", "2.6.35", "-"),
    "lib/libasound.so.2.0.0": (THIRD, "alsa-lib", "1.0.24.1", "-"),
    "lib/libstdc++.so.6.0.10": (THIRD, "libstdc++ (GCC 4.3)", "Sourcery G++ Lite 2009q1-203", "-"),
    "lib/libgcc_s.so.1": (THIRD, "libgcc", "Sourcery G++ Lite 2009q1-203", "-"),
}
PREFIX = [
    ("twc/", (TWC, "3D Crew test/maintenance tool", "Sourcery G++ 2009q1-203 build; see docs/TOOLS.md", "src/tools")),
    ("lib/", (THIRD, "glibc", "2.8 (Sourcery G++ Lite 2009q1-203)", "-")),
    ("usr/share/alsa/", (THIRD, "alsa-lib configuration", "alsa-lib 1.0.24.1", "-")),
    ("usr/share/udhcpc/", (THIRD, "BusyBox udhcpc script", "BusyBox example", "-")),
    ("etc/dropbear/", (CONF, "Dropbear host key (private key: content not reproduced)", "-", "-")),
    ("etc/", (CONF, "system configuration", "BusyBox-style", "-")),
    ("root/", (CONF, "root profile", "-", "-")),
]

GCC = re.compile(rb"GCC: \([^)]*\) [0-9.]+")


def classify(rel):
    if rel in CLASS:
        return CLASS[rel]
    for p, c in PREFIX:
        if rel.startswith(p):
            return c
    return ("?", "", "", "")


def sha(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def compiler(path):
    with open(path, "rb") as f:
        data = f.read()
    if not data.startswith(b"\x7fELF"):
        return ""
    found = sorted(set(m.group(0).decode() for m in GCC.finditer(data)))
    return "; ".join(found)


def main():
    root, pkg = sys.argv[1], sys.argv[2]
    files, links = [], {}
    for dp, dns, fns in os.walk(root):
        dns.sort()
        for fn in sorted(fns + [d for d in dns if os.path.islink(os.path.join(dp, d))]):
            p = os.path.join(dp, fn)
            rel = os.path.relpath(p, root).replace(os.sep, "/")
            if os.path.islink(p):
                links.setdefault(os.readlink(p).replace(os.sep, "/"), []).append(rel)
            elif os.path.isfile(p):
                files.append(rel)
    out = sys.stdout
    out.write("# Cirrus card software inventory\n\n")
    out.write("Generated by `tools/inventory.py` from the extracted card package "
              "(`G:\\i2cards\\extracted\\cirrus`, rootfs of 6.15.0.5692, and "
              "`G:\\i2cards\\extracted\\raw\\cirrus`). Classes: **3D Crew** = written by The 3D Crew "
              "(reconstructed here), *third-party, built by the 3D Crew* = TI/upstream source compiled "
              "in the 3D Crew's tree, *third-party* = shipped binary, *configuration* = data.\n\n")
    counts = {}
    out.write("## Rootfs files\n\n| path | size | sha256 | class | what | version / evidence | compiler (.comment) | here |\n|---|---:|---|---|---|---|---|---|\n")
    for rel in files:
        p = os.path.join(root, rel)
        c = classify(rel)
        counts[c[0]] = counts.get(c[0], 0) + 1
        out.write("| `%s` | %d | `%s` | %s | %s | %s | %s | %s |\n" % (
            rel, os.path.getsize(p), sha(p)[:16], c[0], c[1], c[2], compiler(p), c[3]))
    out.write("\nsha256 truncated to 16 hex digits; full values are in PROVENANCE.json for the 3D Crew files.\n")
    out.write("\n## Symbolic links (%d)\n\n| target | links |\n|---|---|\n" % sum(len(v) for v in links.values()))
    for tgt in sorted(links):
        names = links[tgt]
        shown = ", ".join("`%s`" % n for n in names[:12]) + (" ... (%d)" % len(names) if len(names) > 12 else "")
        out.write("| `%s` | %s |\n" % (tgt, shown))
    out.write("\n## Card package (flashed by the host)\n\n| file | size | sha256 | class | what |\n|---|---:|---|---|---|\n")
    for fn in sorted(os.listdir(pkg)):
        p = os.path.join(pkg, fn)
        if os.path.isfile(p):
            out.write("| `%s` | %d | `%s` | see docs/BOOT.md | |\n" % (fn, os.path.getsize(p), sha(p)[:16]))
    out.write("\n## Totals\n\n")
    for k in sorted(counts):
        out.write("* %s: %d files\n" % (k, counts[k]))


if __name__ == "__main__":
    main()
