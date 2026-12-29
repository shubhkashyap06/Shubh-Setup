"""Draws the planner's icon in every form it needs: python3 art/planner_icon.py (needs cairocffi, numpy, OpenCV and Pillow).
A night sky with the planner's green light, and one tick in a ring."""
import io, math, os
import cairocffi as C, cv2, numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__)); root = os.path.join(here, '..')
def rgb(h): return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))
def sky(n):  # full to the edges
    y = np.linspace(0, 1, n, dtype=np.float32)[:, None]; a, b = np.array(rgb('123a4a'), np.float32), np.array(rgb('060a14'), np.float32)
    im = np.repeat((a * (1 - y) + b * y)[:, None, :], n, 1); q = n // 4
    for pts, w, col, k in (([(-.1, .62), (.25, .30), (.62, .34), (1.1, -.02)], .20, '35f0a0', .95), ([(-.1, .86), (.35, .52), (.7, .56), (1.1, .22)], .13, '1fb8c9', .60), ([(.1, 1.05), (.5, .80), (.8, .84), (1.1, .60)], .11, '7a5cff', .42)):
        m = np.zeros((q, q), np.uint8); t = np.linspace(0, 1, 60); p = np.array(pts); c = np.array([(1 - t) ** 3, 3 * (1 - t) ** 2 * t, 3 * (1 - t) * t * t, t ** 3]).T @ p
        cv2.polylines(m, [np.int32(c * q * 16)], False, 255, max(1, int(w * q)), cv2.LINE_AA, 4); m = cv2.GaussianBlur(m, (0, 0), q * .085); m = cv2.resize(m, (n, n), interpolation=cv2.INTER_CUBIC).astype(np.float32)[:, :, None] / 255 * k
        im = im * (1 - m) + np.array(rgb(col), np.float32) * m
    return Image.fromarray(np.clip(im, 0, 255).astype(np.uint8), 'RGB').convert('RGBA')
def mark(n, size=.56, col=(1, 1, 1), ring=True, thick=1.0):  # the tick in its ring, size: how much of the picture it takes
    s = C.ImageSurface(C.FORMAT_ARGB32, n, n); c = C.Context(s); c.translate(n / 2, n / 2); c.scale(n * size / 2, n * size / 2); c.set_line_cap(C.LINE_CAP_ROUND); c.set_line_join(C.LINE_JOIN_ROUND); c.set_source_rgb(*col)
    if ring: c.set_line_width(.155 * thick); c.arc(0, 0, .92, math.radians(-14), math.radians(284)); c.stroke()
    c.set_line_width(.235 * thick); k = 1 if ring else 1.55
    c.move_to(-.40 * k, .06 * k); c.line_to(-.08 * k, .38 * k); c.line_to((.80 if ring else .52) * (1 if ring else k), (-.62 if ring else -.36) * (1 if ring else k)); c.stroke()
    b = io.BytesIO(); s.write_to_png(b); b.seek(0); return Image.open(b).convert('RGBA')
def cut(im, r):  # round corners
    n = im.width; s = C.ImageSurface(C.FORMAT_A8, n, n); c = C.Context(s); q = n * r
    for x, y, a in ((n - q, q, -90), (n - q, n - q, 0), (q, n - q, 90), (q, q, 180)): c.arc(x, y, q, math.radians(a), math.radians(a + 90))
    c.close_path(); c.fill(); m = np.frombuffer(bytes(s.get_data()), np.uint8).reshape(n, s.get_stride())[:, :n]; im = im.copy(); im.putalpha(Image.fromarray(m.copy())); return im
def icon(n, corner=0, size=.56, small=False):
    im = sky(max(n, 256)); im = im.resize((n, n), Image.LANCZOS) if im.width != n else im
    im.alpha_composite(mark(n, .62 if small else size, ring=not small, thick=1.25 if small else 1)); return cut(im, corner) if corner else im
if __name__ == '__main__':
    out = os.path.join(root, 'planner', 'icons'); os.makedirs(out, exist_ok=True)
    icon(512, .225).save(f'{out}/icon-512.png'); icon(192, .225).save(f'{out}/icon-192.png'); icon(512, size=.50).save(f'{out}/maskable-512.png'); icon(180).save(f'{out}/apple-touch-icon.png'); icon(48, .24).save(f'{out}/favicon.png')
    mark(96, .92, thick=1.15).save(f'{out}/badge.png')
    ims = [icon(k, .24, small=k < 32) for k in (16, 20, 24, 32, 40, 48, 64, 256)]; ims[-1].save(os.path.join(root, 'src', 'planner.ico'), sizes=[i.size for i in ims], append_images=ims[:-1])
    sheet = Image.new('RGB', (1500, 560), (60, 60, 66)); x = 20
    for i in [icon(512, .225), icon(192, .225)] + [ims[k] for k in (6, 5, 3, 2, 0)] + [mark(96, .92, thick=1.15)]: sheet.paste(i, (x, 24), i); x += i.width + 22
    sheet.save('/tmp/icon-planner.png')
    for f in sorted(os.listdir(out)): print(f, os.path.getsize(f'{out}/{f}'))
