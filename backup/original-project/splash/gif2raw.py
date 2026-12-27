#!/usr/bin/env python3
# gif2raw.py  <input.gif> <W> <H> <outdir> [fps]
# Splits a GIF into frameNNN.raw files in RGB565 little-endian, sized WxH.
import sys, os
from PIL import Image, ImageSequence

inp, W, H, outdir = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
fps = float(sys.argv[5]) if len(sys.argv) > 5 else 15.0
os.makedirs(outdir, exist_ok=True)

im = Image.open(inp)
frames = [f.convert("RGB").resize((W, H)) for f in ImageSequence.Iterator(im)]

# Resample to a fixed fps over the gif's duration if it has timing; else keep frames
n = len(frames)
for i, fr in enumerate(frames):
    px = fr.load()
    out = bytearray(W * H * 2)
    k = 0
    for y in range(H):
        for x in range(W):
            r, g, b = px[x, y]
            v = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
            out[k] = v & 0xFF
            out[k+1] = (v >> 8) & 0xFF
            k += 2
    open(os.path.join(outdir, "frame%03d.raw" % i), "wb").write(out)
print("wrote %d frames at %dx%d -> %s" % (n, W, H, outdir))
print("suggested ms per frame for 2s:", int(2000 / max(n,1)))
