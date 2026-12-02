"""Render sim.exe frames to animated GIFs (two eyes, as on the board)."""
import sys
from collections import OrderedDict
from PIL import Image, ImageDraw, ImageFilter

S = 14                      # px per mm
PITCH = 2.54                # LED pitch, mm
EYE_DX = 23.0               # eye centre spacing, mm (from the board)
W, H = int((EYE_DX + 14) * S), int(16 * S)
LED = (255, 196, 40)        # yellow 0805

def frame(vals, label):
    img = Image.new("RGB", (W, H), (12, 12, 16))
    glow = Image.new("RGB", (W, H), (0, 0, 0))
    d, g = ImageDraw.Draw(img), ImageDraw.Draw(glow)
    for ex in (7.0, 7.0 + EYE_DX):
        for y in range(5):
            for x in range(5):
                if (y in (0, 4)) and (x in (0, 4)):
                    continue
                v = vals[y * 5 + x] / 255.0
                cx, cy = (ex + (x - 2) * PITCH) * S, (8.5 + (y - 2) * PITCH) * S
                r = 0.55 * S
                col = tuple(int(30 + (c - 30) * v) for c in LED)
                d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=col)
                if v > 0:
                    rr = 1.3 * S
                    g.ellipse([cx - rr, cy - rr, cx + rr, cy + rr],
                              fill=tuple(int(c * v * 0.6) for c in LED))
    glow = glow.filter(ImageFilter.GaussianBlur(S * 0.8))
    img = Image.blend(img, Image.eval(glow, lambda p: p), 0.0)
    img = Image.fromarray(__import__("numpy").clip(
        __import__("numpy").asarray(img, dtype="int16") + __import__("numpy").asarray(glow, dtype="int16"), 0, 255).astype("uint8"))
    ImageDraw.Draw(img).text((8, 6), label, fill=(170, 170, 180))
    return img

seqs = OrderedDict()
for line in open(sys.argv[1]):
    p = line.split()
    seqs.setdefault(p[0], []).append([int(v) for v in p[1:]])

out = sys.argv[2]
for name, frames in seqs.items():
    imgs = [frame(f, name) for f in frames]
    imgs[0].save(f"{out}/{name}.gif", save_all=True, append_images=imgs[1:],
                 duration=20, loop=0, optimize=True)
    print(name, len(frames), "frames")
