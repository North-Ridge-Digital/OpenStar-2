"""A/B a change against the engine's ScenePreview files.

For every scene that has a ScenePreview next to it, compare the mean absolute RGB
difference of two flat render directories (renders named <scene path with __>.png)
against that preview, and summarize improved / worsened among scenes that changed.
Crude by design: one render time per scene, editor decorations in previews included;
use it to catch regressions, not to score parity.

usage: python preview_ab.py <base-dir> <fix-dir> <scene-root> [min-changed-pixels]
"""
import os
import sys

import numpy as np
from PIL import Image

base_dir, fix_dir, scene_root = sys.argv[1:4]
min_changed = int(sys.argv[4]) if len(sys.argv) > 4 else 200


def load(path):
    return np.asarray(Image.open(path).convert("RGBA")).astype(int)


rows = []
for name in sorted(os.listdir(fix_dir)):
    if not name.endswith(".png"):
        continue
    rel = name[:-4].replace("__", os.sep)
    preview = os.path.join(scene_root, rel + "_ScenePreview.jpg")
    base_path = os.path.join(base_dir, name)
    if not (os.path.exists(preview) and os.path.exists(base_path)):
        continue
    base, fix = load(base_path), load(os.path.join(fix_dir, name))
    if base.shape != fix.shape:
        continue
    changed = int((np.abs(base - fix).max(axis=2) > 0).sum())
    if changed < min_changed:
        continue
    prev = Image.open(preview).convert("RGBA").resize((base.shape[1], base.shape[0]), Image.LANCZOS)
    prev = np.asarray(Image.alpha_composite(Image.new("RGBA", prev.size, (0, 0, 0, 255)), prev)).astype(int)[:, :, :3]
    d_base = np.abs(base[:, :, :3] - prev).mean()
    d_fix = np.abs(fix[:, :, :3] - prev).mean()
    rows.append((d_fix - d_base, name, changed, d_base, d_fix))
rows.sort()
better = [r for r in rows if r[0] < -0.05]
worse = [r for r in rows if r[0] > 0.05]
print(f"{len(rows)} changed scenes with previews: {len(better)} closer, {len(worse)} farther, {len(rows)-len(better)-len(worse)} unchanged (+-0.05)")
print("most improved:")
for r in rows[:10]:
    print(f"  {r[0]:+7.2f}  {r[1]}  changed={r[2]}  {r[3]:.1f} -> {r[4]:.1f}")
print("most worsened:")
for r in rows[-10:][::-1]:
    print(f"  {r[0]:+7.2f}  {r[1]}  changed={r[2]}  {r[3]:.1f} -> {r[4]:.1f}")
