"""Draws the two icons for the planner and the widgets: python3 art/icons.py (needs cairocffi and Pillow)."""
import io, math, os
import cairocffi as C
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__)); SIZES = [16, 20, 24, 32, 40, 48, 64, 256]
def rgb(h): return tuple(int(h[i:i + 2], 16) / 255 for i in (0, 2, 4))
def box(c, x, y, w, h, r):
    c.new_sub_path(); c.arc(x + w - r, y + r, r, -math.pi / 2, 0); c.arc(x + w - r, y + h - r, r, 0, math.pi / 2); c.arc(x + r, y + h - r, r, math.pi / 2, math.pi); c.arc(x + r, y + r, r, math.pi, 1.5 * math.pi); c.close_path()
def down(c, y0, y1, a, b):
    g = C.LinearGradient(0, y0, 0, y1); g.add_color_stop_rgb(0, *rgb(a)); g.add_color_stop_rgb(1, *rgb(b)); c.set_source(g); c.fill()
def planner(c, n):  # a night-blue page with a sun-yellow top and a tick
    small = n < 32
    box(c, 6, 10, 88, 84, 18); down(c, 10, 94, '2f4a9a', '18264f')
    c.save(); box(c, 6, 10, 88, 84, 18); c.clip(); c.rectangle(6, 10, 88, 26); down(c, 10, 36, 'ffe08a', 'ffc542'); c.restore()
    c.set_line_cap(C.LINE_CAP_ROUND); c.set_line_join(C.LINE_JOIN_ROUND)
    c.set_source_rgb(*rgb('dfe6ff')); c.set_line_width(9 if small else 7)
    for x in (30, 70): c.move_to(x, 6 if not small else 8); c.line_to(x, 18); c.stroke()
    c.set_source_rgb(1, 1, 1); c.set_line_width(13 if small else 10.5); c.move_to(31, 65); c.line_to(45, 78); c.line_to(70, 50); c.stroke()
def widgets(c, n):  # four glass tiles
    for x, y, a, b in ((6, 6, 'ffe08a', 'ffc542'), (53, 6, '6d8cf0', '4560cf'), (6, 53, '6d8cf0', '4560cf'), (53, 53, 'e6ebff', 'b9c5f2')): box(c, x, y, 41, 41, 12); down(c, y, y + 41, a, b)
for name, draw in (('planner', planner), ('widgets', widgets)):
    ims = []
    for n in SIZES:
        s = C.ImageSurface(C.FORMAT_ARGB32, n, n); c = C.Context(s); c.scale(n / 100, n / 100); draw(c, n); b = io.BytesIO(); s.write_to_png(b); b.seek(0); ims.append(Image.open(b).convert('RGBA'))
    p = os.path.join(here, '..', 'src', name + '.ico'); ims[-1].save(p, sizes=[(n, n) for n in SIZES], append_images=ims[:-1]); print(name, os.path.getsize(p))
    sheet = Image.new('RGB', (900, 300), (32, 38, 62)); x = 10
    for i in reversed(ims): sheet.paste(i, (x, 20), i); x += i.width + 14
    sheet.save('/tmp/icon-' + name + '.png')
