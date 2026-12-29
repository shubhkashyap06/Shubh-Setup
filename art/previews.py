"""Makes the pictures that Android shows in its list of widgets: PICTURES=/tmp/pics gradle testDebugUnitTest --tests '*PicturesTest' in android/, then python3 art/previews.py /tmp/pics (needs numpy and Pillow)."""
import os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__)); to = os.path.join(here, '..', 'android', 'src', 'main', 'res', 'drawable-nodpi'); os.makedirs(to, exist_ok=True); total = 0
def ground(w, h):  # something for the glass to stand on
    y, x = np.mgrid[0:h, 0:w].astype(np.float32); t = (x / max(w, h) * .45 + y / max(w, h) * .75)[..., None]; a, b, c = (np.array(v, np.float32) for v in ((34, 30, 96), (14, 92, 132), (98, 58, 176)))
    return np.where(t < .5, a + (b - a) * t * 2, b + (c - b) * np.minimum(1, t * 2 - 1))
for f in sorted(os.listdir(sys.argv[1])):
    if not f.startswith('dark-0-'): continue
    p = np.asarray(Image.open(os.path.join(sys.argv[1], f)).convert('RGBA'), np.float32); a = p[..., 3:] / 255; shape = np.minimum(1, a * 255 / 205); rgb = ground(p.shape[1], p.shape[0]) * (1 - a) + p[..., :3] * a
    im = Image.fromarray(np.dstack([np.clip(rgb, 0, 255), shape[..., 0] * 255]).astype(np.uint8), 'RGBA'); k = .72 if im.width > 500 else 1; im = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS); o = os.path.join(to, 'see_' + f[7:-4] + '.webp'); im.save(o, quality=84, method=6); total += os.path.getsize(o)
print(total, 'bytes')
