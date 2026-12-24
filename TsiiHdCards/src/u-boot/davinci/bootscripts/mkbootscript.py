#!/usr/bin/env python3
"""Rebuild the DaVinci boot-script images from the decoded texts.

Equivalent to U-Boot 1.x  "mkimage -A arm -O linux -T script -C none
-a 0 -e 0 -n 'Boot Script File' -d <txt> <img>"  run at the original time
(TWC built the decoder set at 2015-08-27 20:23:41 UTC and the encoder 64M set
at 21:04:33 UTC).  Output is byte-identical to the shipped images; the
expected sha256 values are checked.

usage: mkbootscript.py <out_dir>
"""
import os, struct, sys, zlib, hashlib

HERE = os.path.dirname(os.path.abspath(__file__))
T_DEC = 0x55DF71CD          # 2015-08-27 20:23:41 UTC
T_ENC = 0x55DF7B61          # 2015-08-27 21:04:33 UTC
IMAGES = [  # (text, image, time, sha256 of the shipped image)
    ('decoder/bootscript0.txt', 'bootscript0.img', T_DEC,
     '5d86d1a7df03cb04b6dd51767b6b3db4a1049fafd952250d135981d2f3123d31'),
    ('decoder/bootscript1.txt', 'bootscript1.img', T_DEC,
     '0487f5fdf68823082077490a3836e7be1c597c5fdcda5c94546f8e7ce53fd997'),
    ('encoder/bootscript0_64M_1ghz.txt', 'bootscript0_64M_1ghz.img', T_ENC,
     'e33efd55f7f07ff77fe82ffedede521ebfd5327df19ba2ad339451f789c92d6d'),
    ('encoder/bootscript0_64M_729.txt', 'bootscript0_64M_729.img', T_ENC,
     'a1dc2895f478c6c0392b9ffeaeed23a6efd0cd52a973657a4394de85d7e9a8bb'),
    ('encoder/bootscript1_64M_1ghz.txt', 'bootscript1_64M_1ghz.img', T_ENC,
     '38300e390a3040b3f262a19a9c0b0f7dd70e13f8d792a3409a9d5c4b7135e35c'),
    ('encoder/bootscript1_64M_729.txt', 'bootscript1_64M_729.img', T_ENC,
     '3610ac2827b27078de91240107f5f22a5c8e9f2ee5d8a45df49a1d24ae128197'),
    ('encoder/bootscript2_64M_1ghz.txt', 'bootscript2_64M_1ghz.img', T_ENC,
     '473d2ca0d69d2cc471bef5e502c31f19d816c7484ffb9369d84c64fbbca3603f'),
    ('encoder/bootscript2_64M_729.txt', 'bootscript2_64M_729.img', T_ENC,
     '01281394a5f9cb05cfc40bbe8b7ff4fbd779fa2eee3b3faab24d3d4ace8cfadd'),
    ('encoder/bootscript3_64M_1ghz.txt', 'bootscript3_64M_1ghz.img', T_ENC,
     'af81d932930a56d9ace7067c1ce35972674e3b83de98c18bf04ca3969dc4596f'),
    ('encoder/bootscript3_64M_729.txt', 'bootscript3_64M_729.img', T_ENC,
     '4bcde9a2c94f91f83a6375b20d0ce821b77fea09d08ff694f95f9c9dc63e25e0'),
]
# The encoder also ships bootscript0.img / bootscript1.img: identical to the
# decoder's (same sha256); its "run" script uses only the *_64M_* ones.


def mkscript(text, tstamp):
    data = struct.pack('>II', len(text), 0) + text      # length list + 0, script
    name = b'Boot Script File'.ljust(32, b'\0')
    hdr = struct.pack('>7I4B', 0x27051956, 0, tstamp, len(data), 0, 0,
                      zlib.crc32(data) & 0xffffffff, 5, 2, 6, 0) + name
    hcrc = zlib.crc32(hdr) & 0xffffffff
    return hdr[:4] + struct.pack('>I', hcrc) + hdr[8:] + data


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else '.'
    os.makedirs(out, exist_ok=True)
    bad = 0
    for txt, img, t, sha in IMAGES:
        b = mkscript(open(os.path.join(HERE, txt), 'rb').read(), t)
        open(os.path.join(out, img), 'wb').write(b)
        ok = hashlib.sha256(b).hexdigest() == sha
        bad += not ok
        print('%-26s %s' % (img, 'identical' if ok else 'DIFFERS'))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
