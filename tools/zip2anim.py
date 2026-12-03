#!/usr/bin/env python3
"""Convert an animation into a .anim file for the badge.

Input can be:
  * a frame-pack zip (png/<name>_NN.png frames plus <name>_leds.json), or
  * a folder of 128x64 PNG frames, played in filename order.

Usage:
  python3 tools/zip2anim.py dragon_frames.zip  -o firmware/dnd-badge/data/anims/dragon.anim --title "Dragon"
  python3 tools/zip2anim.py my_frames_folder/  -o firmware/dnd-badge/data/anims/mine.anim --title "Mine" --ms 80

.anim file layout (little-endian):
  Header, 64 bytes:
    0   'DNDA'            magic
    4   u8  version (1)
    5   u8  width (128)
    6   u8  height (64)
    7   u8  LED count in the design (0 = no LED data)
    8   u16 frame count
    10  u16 reserved
    12  char[32] title, NUL padded
    44  20 bytes reserved
  Then one record per frame:
    u16 duration in ms
    LED count x 3 bytes: R, G, B (0,0,0 = off)
    width*height/8 bytes: the picture, XBM bit order (rows top to bottom,
                          16 bytes a row, lowest bit = leftmost pixel).
                          Draw it with u8g2.drawXBM(0, 0, 128, 64, buf).

Needs Pillow:  pip install pillow
"""
import argparse, io, json, os, re, struct, sys, zipfile
from PIL import Image

W, H = 128, 64
MAGIC = b'DNDA'


def to_xbm(img):
    img = img.convert('L').resize((W, H)) if img.size != (W, H) else img.convert('L')
    px = img.load()
    out = bytearray()
    for y in range(H):
        for bx in range(W // 8):
            v = 0
            for k in range(8):
                if px[bx * 8 + k, y] >= 128:
                    v |= 1 << k
            out.append(v)
    return bytes(out)


def hex_rgb(h):
    if not h:
        return (0, 0, 0)
    h = h.lstrip('#')
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def load_zip(path):
    z = zipfile.ZipFile(path)
    names = sorted(n for n in z.namelist() if re.match(r'^png/.*\.png$', n))
    frames = [Image.open(io.BytesIO(z.read(n))) for n in names]
    leds_name = next((n for n in z.namelist() if n.endswith('_leds.json')), None)
    ms, leds, led_count = [None] * len(frames), [None] * len(frames), 0
    if leds_name:
        j = json.loads(z.read(leds_name))
        led_count = int(j.get('led_count', 0))
        for i, f in enumerate(j['frames'][:len(frames)]):
            ms[i] = int(f['ms'])
            leds[i] = [hex_rgb(c) for c in f['leds']]
    return frames, ms, leds, led_count


def load_folder(path):
    names = sorted(n for n in os.listdir(path) if n.lower().endswith('.png'))
    frames = [Image.open(os.path.join(path, n)) for n in names]
    return frames, [None] * len(frames), [None] * len(frames), 0


def write_anim(out, title, frames, ms, leds, led_count, default_ms=80):
    if not frames:
        sys.exit('no frames found')
    hdr = MAGIC + struct.pack('<BBBBHH', 1, W, H, led_count, len(frames), 0)
    hdr += title.encode('utf-8')[:31].ljust(32, b'\0')
    hdr = hdr.ljust(64, b'\0')
    body = bytearray()
    for i, img in enumerate(frames):
        body += struct.pack('<H', max(10, min(65535, ms[i] or default_ms)))
        if led_count:
            cols = leds[i] or [(0, 0, 0)] * led_count
            for r, g, b in cols[:led_count]:
                body += bytes((r, g, b))
        body += to_xbm(img)
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(out, 'wb') as f:
        f.write(hdr + body)
    return len(hdr) + len(body)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('src', help='frame-pack zip or folder of PNGs')
    ap.add_argument('-o', '--out', required=True, help='output .anim file')
    ap.add_argument('--title', help='name shown on the badge (default: file name)')
    ap.add_argument('--ms', type=int, default=80, help='frame time when the source has none (default 80)')
    a = ap.parse_args()
    src = a.src
    frames, ms, leds, n = load_zip(src) if src.lower().endswith('.zip') else load_folder(src)
    title = a.title or os.path.splitext(os.path.basename(a.out))[0].replace('-', ' ').title()
    size = write_anim(a.out, title, frames, ms, leds, n, a.ms)
    print('%s: %d frames, %d LEDs, %.1f KB -> %s' % (title, len(frames), n, size / 1024, a.out))


if __name__ == '__main__':
    main()
