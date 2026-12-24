"""Contact sheet + difference metric: engine ScenePreview vs our renders of the same scene at several times.

  python tests/recon/image_clip_preview_sheet.py <preview.png> <out.png> <render.png> [<render.png> ...]

Each panel is composited over mid grey, previews are resized to the render size. Prints, per render, the mean absolute difference over
the pixels where the preview alpha is above 12 (the engine's own bounding-box rule) and over the whole frame. The preview shows the
editor state at save (not recorded), so the metric only ranks the times; it is not a parity claim (docs/PREVIEW_PARITY.md).
"""
import sys
import numpy as np
from PIL import Image

def flat(im):
    base = Image.new('RGBA', im.size, (128, 128, 128, 255))
    return Image.alpha_composite(base, im.convert('RGBA'))

def main():
    preview, out, *renders = sys.argv[1:]
    p = Image.open(preview).convert('RGBA')
    first = Image.open(renders[0]).convert('RGBA')
    p = p.resize(first.size, Image.LANCZOS)
    mask = np.asarray(p)[:, :, 3] > 12
    panels = [flat(p)]
    print('preview opaque pixels: %.1f%%' % (100.0 * mask.mean()))
    for r in renders:
        im = Image.open(r).convert('RGBA')
        a = np.asarray(flat(p)).astype(float)[:, :, :3]
        b = np.asarray(flat(im)).astype(float)[:, :, :3]
        print('%-60s mean|diff| inside preview alpha %.2f   whole frame %.2f' % (r.replace('\\', '/').split('/')[-1], np.abs(a - b)[mask].mean(), np.abs(a - b).mean()))
        panels.append(flat(im))
    w, h = panels[0].size
    scale = 0.5
    tile = [x.resize((int(w * scale), int(h * scale))) for x in panels]
    sheet = Image.new('RGBA', (tile[0].width * len(tile), tile[0].height), (0, 0, 0, 255))
    for i, t in enumerate(tile): sheet.paste(t, (i * tile[0].width, 0))
    sheet.convert('RGB').save(out)

if __name__ == '__main__':
    main()
