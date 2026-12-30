"""Builds the small fonts in src/fonts from Inter and Phosphor Icons, and src/icons.h with the names of the icons.
   npm pack @fontsource-variable/inter @phosphor-icons/web   (unpack both), then
   python3 art/fonts.py <inter folder> <phosphor folder>     (needs fonttools and brotli)
   Inter is under the SIL Open Font License and Phosphor Icons under the MIT License; both texts are in src/fonts."""
import json, os, shutil, sys
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
here = os.path.dirname(os.path.abspath(__file__)); out = os.path.join(here, '..', 'src', 'fonts'); inter, phos = sys.argv[1], sys.argv[2]
LATIN = [*range(0x20, 0x7f), *range(0xa0, 0x100)]; MORE = [*range(0x100, 0x180), 0x218, 0x219, 0x21a, 0x21b, 0x2013, 0x2014, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2026, 0x20ac, 0x20b9, 0x2212, 0x2190, 0x2192]
ICONS = {'fill': 'drop fire target barbell calendar-blank calendar-check calendar-dots timer moon-stars sun sun-horizon smiley list-checks tray hourglass-medium sparkle trophy flag stop play gear-six note-pencil bell paw-print squares-four lightning palette eye-slash terminal-window clipboard-text keyboard app-window broom clock-countdown file-code chart-bar plus-circle dog coffee heart skip-back skip-forward play-pause git-branch chat-circle-dots code battery-high battery-charging memory speaker-high speaker-x music-notes pause copy'.split(),
         'bold': 'plus minus check caret-left caret-right arrow-up x align-left arrow-line-down eye-slash'.split()}
def build(name, upm, asc, desc, glyphs, cmap, note, licence):  # glyphs: name -> (outline, width)
    order = ['.notdef'] + [g for g in glyphs if g != '.notdef']; fb = FontBuilder(upm, isTTF=True); fb.setupGlyphOrder(order); fb.setupCharacterMap(cmap); fb.setupGlyf({g: glyphs[g][0] for g in order})
    fb.setupHorizontalMetrics({g: (int(glyphs[g][1]), fb.font['glyf'][g].xMin if hasattr(fb.font['glyf'][g], 'xMin') else 0) for g in order}); fb.setupHorizontalHeader(ascent=asc, descent=desc)
    fb.setupNameTable({'familyName': name, 'styleName': 'Regular', 'uniqueFontIdentifier': name, 'fullName': name, 'psName': name.replace(' ', ''), 'copyright': note, 'licenseDescription': licence, 'version': 'Version 1.0'}); fb.setupOS2(sTypoAscender=asc, sTypoDescender=desc, usWinAscent=asc, usWinDescent=-desc, fsType=0); fb.setupPost(keepGlyphNames=False)
    p = os.path.join(out, name.lower().replace(' ', '-') + '.ttf'); fb.font['head'].created = fb.font['head'].modified = 0; fb.save(p); print(name, len(order), 'glyphs', os.path.getsize(p), 'bytes')
def empty(): return TTGlyphPen(None).glyph()
def outline(gs, g, scale=1, dy=0):
    r = DecomposingRecordingPen(gs); gs[g].draw(r); t = TTGlyphPen(None); r.replay(TransformPen(Cu2QuPen(t, .6, reverse_direction=False), (scale, 0, 0, scale, 0, dy))); return t.glyph()
def text(name, opsz, wght, chars):
    glyphs, cmap = {'.notdef': (empty(), 1000)}, {}
    for f in ('inter-latin-standard-normal.woff2', 'inter-latin-ext-standard-normal.woff2'):
        t = instantiateVariableFont(TTFont(os.path.join(inter, f)), {'opsz': opsz, 'wght': wght}); gs, c = t.getGlyphSet(), t.getBestCmap(); upm, asc, desc = t['head'].unitsPerEm, t['hhea'].ascent, t['hhea'].descent
        for u in chars:
            if u in c and u not in cmap: g = 'u%04x' % u; glyphs[g] = (outline(gs, c[u]), gs[c[u]].width); cmap[u] = g
    print('  missing:', [hex(u) for u in chars if u not in cmap]); build(name, upm, asc, desc, glyphs, cmap, 'Copyright 2020 The Inter Project Authors (https://github.com/rsms/inter)', 'SIL Open Font License, Version 1.1')
os.makedirs(out, exist_ok=True)
text('Shubh Text', 14, 440, LATIN + MORE); text('Shubh Semi', 14, 620, LATIN + MORE); text('Shubh Big', 32, 690, LATIN + MORE)
glyphs, cmap, code, head = {'.notdef': (empty(), 1000)}, {}, 0xe001, ['// Made by art/fonts.py: the icons in src/fonts/shubh-icons.ttf', '#pragma once']
for kind, names in ICONS.items():
    d = {i['properties']['name']: i['properties']['code'] for i in json.load(open(os.path.join(phos, 'src', kind, 'selection.json')))['icons']}; t = TTFont(os.path.join(phos, 'src', kind, 'Phosphor-%s.ttf' % kind.capitalize())); gs, c = t.getGlyphSet(), t.getBestCmap(); u, a = t['head'].unitsPerEm, t['hhea'].ascent
    for n in names:
        g = 'i%04x' % code; glyphs[g] = (outline(gs, c[d[n + '-' + kind]], 1000 / u, 1000 - a * 1000 / u), 1000); cmap[code] = g; head.append('#define %s L"\\x%x"' % (('IC_' if kind == 'fill' else 'IB_') + n.upper().replace('-', '_'), code)); code += 1
build('Shubh Icons', 1000, 1000, 0, glyphs, cmap, 'Copyright (c) 2020-2021 Phosphor Icons', 'MIT License'); open(os.path.join(here, '..', 'src', 'icons.h'), 'w').write('\n'.join(head) + '\n')
shutil.copy(os.path.join(inter, '..', 'LICENSE') if os.path.exists(os.path.join(inter, '..', 'LICENSE')) else os.path.join(inter, 'LICENSE'), os.path.join(out, 'Inter-OFL.txt')); shutil.copy(os.path.join(phos, 'LICENSE'), os.path.join(out, 'Phosphor-MIT.txt'))
