"""Puts pictures of the planner and the widgets together for the README: python3 art/readme.py laptop.png phone.png widgets.png (needs Pillow)."""
import os, sys
from PIL import Image, ImageDraw, ImageFilter
docs = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'docs')
def device(im, w, r, edge):  # a screen with round corners and a dark rim
    k = 3; im = im.convert('RGB'); h = round(im.height * w / im.width); im = im.resize((w, h), Image.LANCZOS); m = Image.new('L', (w * k, h * k), 0); ImageDraw.Draw(m).rounded_rectangle((0, 0, w * k - 1, h * k - 1), r * k, fill=255); m = m.resize((w, h), Image.LANCZOS)
    W, H = w + 2 * edge, h + 2 * edge; o = Image.new('L', (W * k, H * k), 0); ImageDraw.Draw(o).rounded_rectangle((0, 0, W * k - 1, H * k - 1), (r + edge) * k, fill=255); o = o.resize((W, H), Image.LANCZOS); f = Image.new('RGBA', (W, H), (0, 0, 0, 0)); f.paste((52, 58, 70), (0, 0), o)
    i = Image.new('L', (W * k, H * k), 0); ImageDraw.Draw(i).rounded_rectangle((2 * k, 2 * k, (W - 2) * k - 1, (H - 2) * k - 1), (r + edge - 2) * k, fill=255); f.paste((8, 10, 14), (0, 0), i.resize((W, H), Image.LANCZOS)); f.paste(im, (edge, edge), m); return f
def put(on, d, x, y):
    s = Image.new('RGBA', on.size, (0, 0, 0, 0)); s.paste((0, 0, 0, 150), (x, y + 18), d.getchannel('A')); on.alpha_composite(s.filter(ImageFilter.GaussianBlur(26))); on.alpha_composite(d, (x, y))
laptop, phone, widgets = (Image.open(f) for f in sys.argv[1:4])
sky = laptop.convert('RGB').resize((160, 100)).filter(ImageFilter.GaussianBlur(9)).resize((1760, 1100), Image.BICUBIC); bg = Image.blend(sky, Image.new('RGB', sky.size, (10, 14, 22)), .62).crop((0, 60, 1760, 1040)).convert('RGBA')
put(bg, device(laptop, 1270, 16, 11), 60, 88); put(bg, device(phone, 330, 38, 9), 1010, 236); put(bg, device(widgets.crop((0, 0, 700, 1516)), 330, 38, 9), 1376, 150); bg.convert('RGB').save(os.path.join(docs, 'planner.jpg'), quality=86, optimize=True, progressive=True)
widgets.crop((0, 0, 1400, 1470)).convert('RGB').resize((980, 1029), Image.LANCZOS).save(os.path.join(docs, 'phone.jpg'), quality=86, optimize=True, progressive=True)
