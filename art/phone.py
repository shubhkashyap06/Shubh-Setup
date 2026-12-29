"""Makes the files that the phone app shares with the laptop app: python3 art/phone.py (after art/gogo.py, art/fonts.py and art/planner_icon.py)."""
import os, re, struct, sys, shutil
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here); root = os.path.join(here, '..'); res = os.path.join(root, 'android', 'src', 'main', 'res')
from planner_icon import sky, mark
# the dog
s = open(os.path.join(root, 'src', 'gogo_art.h')).read(); nums = lambda n: [int(x, 0) for x in re.search(r'\b' + n + r'\[\] = \{(.*?)\}', s, re.S).group(1).replace('\n', '').split(',') if x.strip()]
tone, at, art = nums('ART_COLOUR'), nums('ART_AT'), nums('ART')
os.makedirs(f'{res}/raw', exist_ok=True); open(f'{res}/raw/gogo.bin', 'wb').write(bytes([len(tone)]) + b''.join(struct.pack('>I', t) for t in tone) + bytes([len(at) - 1]) + b''.join(struct.pack('>H', a) for a in at) + bytes(art))
# the fonts
os.makedirs(f'{res}/font', exist_ok=True)
for f in ('text', 'semi', 'big', 'icons'): shutil.copy(os.path.join(root, 'src', 'fonts', f'shubh-{f}.ttf'), f'{res}/font/shubh_{f}.ttf')
# the icon: a picture behind, the mark in front, each 108 units wide of which the middle 72 always show
for d, k in (('mdpi', 1), ('hdpi', 1.5), ('xhdpi', 2), ('xxhdpi', 3), ('xxxhdpi', 4)):
    p = f'{res}/mipmap-{d}'; os.makedirs(p, exist_ok=True); n = int(108 * k); sky(max(n, 256)).resize((n, n)).convert('RGB').save(f'{p}/ic_back.webp', quality=88); mark(n, .56 * 72 / 108).save(f'{p}/ic_front.webp', lossless=True)
print('ok', os.path.getsize(f'{res}/raw/gogo.bin'))
