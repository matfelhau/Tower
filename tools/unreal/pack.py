"""Pakker figurer, fliser, farger og skrift fra assets/ til unreal/Content/Tower/tower.bin, som C++-kjernen leser."""
import base64, io, json, os, re, struct, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
SHEETS = ['warrior', 'wizard', 'hunter', 'skjelett', 'vokter', 'druknet', 'bueskytter', 'gjenferd', 'klokkeren', 'gast', 'kaller', 'gravvakt', 'skalle', 'dukke', 'm_warrior', 'm_wizard', 'm_hunter', 'prisoner', 'prisonerbow', 'prisonerfri', 'false', 'jailer', 'choirmaster', 'singergold', 'singerred', 'singergreen', 'queen', *('n_' + n for n in ('ildmur', 'tofrost', 'ildkrok', 'murhorn', 'krokhorn', 'frostkrok', 'ildhorn', 'tokrok', 'frosthorn', 'ildto', 'hornto', 'murkrok', 'murfrost', 'ildfrost', 'murto')), 'robber', 'portrett', 'tex', 'props']
THEMES = ['krypt', 'druknet', 'kapell', 'galleri', 'klokke']
out = io.BytesIO()
def w(f, *a): out.write(struct.pack('<' + f, *a))
def name(s): b = s.encode(); w('B', len(b)); out.write(b)
def rle(a):
    """PackBits: n<128 = n+1 rå byte, ellers gjentas neste byte n-125 ganger."""
    a = a.reshape(-1); cut = np.flatnonzero(np.diff(a)) + 1; st = np.r_[0, cut]; ln = np.diff(np.r_[st, a.size]); o = bytearray(); raw = bytearray()
    def flush():
        for i in range(0, len(raw), 128): p = raw[i:i + 128]; o.append(len(p) - 1); o.extend(p)
        raw.clear()
    for v, n in zip(a[st].tolist(), ln.tolist()):
        if n < 3: raw.extend([v] * n); continue
        flush()
        while n >= 3: k = min(n, 130); o.append(k + 125); o.append(v); n -= k
        raw.extend([v] * n)
    flush(); return bytes(o)
def load(n):
    s = open(f'{ROOT}/assets/{n}.js').read(); i = s.index('=', s.index('||{})')); e = s.find(';\nASSETS'); e = s.rindex(';') if e < 0 else e
    m = re.search(r"base64,([^']+)'", s); return json.loads(s[i + 1:e]), m and np.asarray(Image.open(io.BytesIO(base64.b64decode(m[1]))).convert('RGB'))
out.write(b'TWR1')
pal, _ = load('palette'); w('H', len(pal))
for k, v in pal.items():
    name(k); w('B', len(v)); [w('I', (c | 0xff000000) & 0xffffffff) for c in v]
w('H', len(SHEETS))
for n in SHEETS:
    o, im = load(n); fr = o.get('f', {}); names = list(fr) if isinstance(fr, dict) else []
    if n == 'tex': assert o['k'] == THEMES
    name(n); w('HH', im.shape[1], im.shape[0]); fr = [fr[k] for k in names] if names else (fr or []); w('H', len(fr)); [w('6h', *f) for f in fr]
    w('H', len(names)); [name(k) for k in names]
    an = o.get('a', {}); w('H', len(an)); [(name(k), w('HHH', *v)) for k, v in an.items()]
    fl = o.get('fl', {}); w('H', len(fl)); [(name(k), w('H', len(v)), [w('4f', *q) for q in v]) for k, v in fl.items()]
    for c in range(3): b = rle(im[..., c]); w('I', len(b)); out.write(b)
# Skrift: Jersey 10 i sin egen størrelse, én bit per piksel. Forstørres 20 ganger og leses av midt i hver piksel.
# Bokstav = kode, bredde, fremdrift, venstre kant, 20 rader. Rad 4 er toppen av store bokstaver, rad 13 er grunnlinjen.
ft = ImageFont.truetype(f'{ROOT}/tools/pixel/j.ttf', 1120 / 60 * 20); G = []
for code in list(range(32, 127)) + list(range(0xa1, 0x100)) + [0x2013]:
    im = Image.new('L', (480, 400)); ImageDraw.Draw(im).text((80, 280), chr(code), font=ft, fill=255, anchor='ls'); a = np.asarray(im)[10::20, 10::20] > 127
    xs = np.flatnonzero(a.any(0)); x0, x1 = (xs[0], xs[-1] + 1) if xs.size else (4, 4)
    G.append((code, x1 - x0, round(ft.getlength(chr(code)) / 20), x0 - 4, [sum(1 << i for i in range(x1 - x0) if a[y, x0 + i]) for y in range(20)]))
w('H', len(G)); [(w('HBBb', c, wd, ad, l), w('20H', *r)) for c, wd, ad, l, r in G]
# Ikonene til menyene, i ferdige farger: navn, side, og fire plan (rød, grønn, blå, dekning).
icons = []
for n in ('ikoner', 'helteikoner'):
    im = np.asarray(Image.open(f'{ROOT}/assets/ui/{n}.png').convert('RGBA'))
    icons += [(k, s, im[y:y + s, x:x + s]) for k, (x, y, s) in json.load(open(f'{ROOT}/assets/ui/{n}.json')).items()]
# Echoes har hvert ikon tegnet i tre størrelser. Den mellomste har navnet alene, de andre har størrelsen bak navnet
for size, at in json.load(open(f'{ROOT}/assets/ui/ekko.json')).items():
    im = np.asarray(Image.open(f'{ROOT}/assets/ui/ekko{size}.png').convert('RGBA'))
    icons += [(k + ('' if size == '24' else size), s, im[y:y + s, x:x + s]) for k, (x, y, s) in at.items()]
# Gear: ikonene til menyene, og de små bildene som ligger på gulvet, med g_ foran navnet
for n, before in (('gearikoner', ''), ('gearikoner3', ''), ('runer', ''), ('gearbakke', 'g_')):
    im = np.asarray(Image.open(f'{ROOT}/assets/ui/{n}.png').convert('RGBA'))
    icons += [(before + k, s, im[y:y + s, x:x + s]) for k, (x, y, s) in json.load(open(f'{ROOT}/assets/ui/{n}.json')).items()]
w('H', len(icons))
for k, s, im in icons:
    name(k); w('B', s)
    for c in range(4): b = rle(im[..., c]); w('I', len(b)); out.write(b)
# Bildene av stedene i journalen (steder.py): navn, bredde, høyde og tre plan
im = np.asarray(Image.open(f'{ROOT}/assets/ui/steder.png').convert('RGB')); ids = json.load(open(f'{ROOT}/assets/ui/steder.json')); h = im.shape[0] // len(ids)
w('H', len(ids))
for i, k in enumerate(ids):
    name(k); w('HH', im.shape[1], h)
    for c in range(3): b = rle(im[i * h:(i + 1) * h, :, c]); w('I', len(b)); out.write(b)
p = f'{ROOT}/unreal/Content/Tower/tower.bin'
if '--check' in sys.argv: sys.exit(0 if open(p, 'rb').read() == out.getvalue() else 'tower.bin er eldre enn assets/. Kjør: python3 tools/unreal/pack.py')
os.makedirs(os.path.dirname(p), exist_ok=True); open(p, 'wb').write(out.getvalue()); print(len(out.getvalue()) // 1024, 'kB', len(G), 'tegn')
