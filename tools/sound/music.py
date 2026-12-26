"""Musikken, spilt med ekte orkesterinstrumenter (VSCO 2 Community Edition, CC0). Alt er skrevet for spillet og går i d-moll.

music_hub      The Hearth: klaver, harpe, stryk og en cello som synger. Går i ring.
music_floor    Etasjene: et dypt teppe som skifter langsomt. Går i ring.
music_tension  Legges oppå teppet når fiender er våkne: dempede slag og korte celloer. Samme ring, delt i to.
music_phrase   Korte, ensomme fraser som spillet spiller i tilfeldig rekkefølge med stillhet imellom, så to etasjer aldri høres like ut.
music_boss     Sjefen: jagende celloer, pauker og mørkt messing. Går i ring.
music_cells    The Endless Cells: skritt som aldri kommer frem, og en fagott som synger for seg selv. Like lang som etasjene, så kamplaget passer til begge.
music_stair    The Endless Stair: fire lag som går i takt. Det første ligger alltid der, og de andre kommer inn når man klatrer."""
import functools, glob, json, re
from dsp import *
I = f'{HERE}/instruments'; ORC = f'{I}/orchestra/package/samples'
NOTE = dict(C=0, D=2, E=4, F=5, G=7, A=9, B=11)
def midi(n): return NOTE[n[0]] + ('#' in n) - ('b' in n) + 12 * (int(n[-1]) + 1)

@functools.lru_cache(None)
def bank(inst):
    """Alle opptakene av et instrument som (tone, fil, sløyfe). VSCO skriver oktaven én lavere enn vanlig, derfor +24 der."""
    wav = dict(cello=('strings', 'Cello Section/susvib', '_v1_1'), cellof=('strings', 'Cello Section/susvib', '_v3_1'), spic=('strings', 'Cello Section/spic', '_v1_RR'), spicf=('strings', 'Cello Section/spic', '_v2_RR'), violin=('strings', 'Violin Section/susVib', '_v1'), violinf=('strings', 'Violin Section/susVib', '_v2'),
               hornf=('brass', 'F Horn/sus', '_v3_1'), bone=('brass', 'Tenor Trombone/sus', '_v3_1'), bonep=('brass', 'Tenor Trombone/sus', '_v2_1'), tuba=('brass', 'Tuba/sus', '_v3_'))
    if inst == 'piano': return [(21.05 + 2 * int(p[-7:-4]), p, None) for p in glob.glob(f'{I}/*/package/VSCO-2-CE/Keys/Upright Piano/*.wav') if int(p[-7:-4]) < 40]
    if inst in wav:
        pack, d, tag = wav[inst]; r = re.compile(r'_([A-G]#?)(\d)' + tag); return [(NOTE[m[1][0]] + ('#' in m[1]) + 12 * int(m[2]) + 24, p, None) for p in sorted(glob.glob(f'{I}/{pack}/package/VSCO-2-CE/*/{d}/*.wav')) if (m := r.search(p))]
    man = json.load(open(f'{ORC}/manifest.json'))['instruments'][inst]
    return [(s.get('midi', 60), f"{ORC}/{s['file']}", (s['loopStart'], s['loopEnd']) if 'loopStart' in s and man.get('sustain') else None) for s in man['samples']]
@functools.lru_cache(None)
def sample(path):
    a = read(path, 2); m = a.mean(0); e = np.sqrt(np.convolve(m * m, np.ones(320) / 320, 'same')); a = a[:, max(0, int(np.argmax(e > .06 * e.max())) - 160):]; return a * db(-20 - loud(a, .4))
def note(inst, n, dur, bright=5000, up=.01, down=.25, rr=0):
    b = bank(inst); d = min(abs(q[0] - n) for q in b); c = [q for q in b if abs(q[0] - n) - d < .01]; root, path, loop = c[rr % len(c)]; k = 2 ** ((n - root) / 12); a = sample(path); need = int((dur + down) * RATE * k) + 2
    if loop:
        i, j = (int(q * RATE) for q in loop); x = min(int(.25 * RATE), i); w = np.linspace(0, np.pi / 2, x)
        body = a[:, i:j].copy(); body[:, -x:] = body[:, -x:] * np.cos(w) + a[:, i - x:i] * np.sin(w); a = np.concatenate([a[:, :i], np.tile(body, max(1, need // (j - i) + 1))], 1)
    m = min(a.shape[1], need); t = np.arange(0, m - 1, k); o = np.array([np.interp(t, np.arange(m), q[:m]) for q in a]); return fade(band(o, 28, bright), up, min(down, o.shape[1] / RATE / 2))

class Track:
    """Et tomt lerret med plass til klang. ring() folder halen tilbake til starten, så musikken går rundt uten skjøt."""
    def __init__(s, sec): s.n = int(sec * RATE); s.a = np.zeros((2, s.n * 3)); s.k = 0
    def add(s, inst, n, at, dur, gain=0., pan=0., **q):
        s.k += 1; x = note(inst, midi(n) if isinstance(n, str) else n, dur, rr=s.k, **q); i = int(at * RATE) + (s.n if at < 0 else 0); x = x[:, :s.a.shape[1] - i]
        th = (pan + 1) * np.pi / 4; s.a[:, i:i + x.shape[1]] += db(gain) * 1.414 * np.array([[np.cos(th)], [np.sin(th)]]) * x
    def pad(s, inst, ns, at, dur, gain=0., pan=0., spread=.25, **q):
        q = {'up': dur * .35, 'down': dur * .35, **q}
        for i, n in enumerate(ns.split()): s.add(inst, n, at, dur, gain, pan + spread * (i - (len(ns.split()) - 1) / 2), **q)
    def line(s, inst, text, at, beat, gain=0., pan=0., tie=1.05, **q):
        """Melodi skrevet som «A3:2 D4:1 -:1», tall er slag."""
        for w in text.split():
            n, b = w.split(':'); b = float(b) * beat
            if n != '-': s.add(inst, n, at, b * tie, gain, pan, **q)
            at += b
        return at
    def wet(s, room, amount):
        h = hall(room); return s.a + amount * np.array([fftconvolve(s.a[i], h[i])[:s.a.shape[1]] for i in range(2)]) + amount * .3 * np.array([fftconvolve(s.a[1 - i], h[i])[:s.a.shape[1]] for i in range(2)])
    def ring(s, room, amount, lufs):
        w = s.wet(room, amount); return finish(w[:, :s.n] + w[:, s.n:2 * s.n] + w[:, 2 * s.n:], lufs)
    def once(s, room, amount, lufs):
        w = s.wet(room, amount); e = np.flatnonzero(abs(w).max(0) > abs(w).max() * .004); return finish(fade(w[:, :e[-1] + 1], .001, .6), lufs)
def finish(a, lufs): a = bell(spectrum(a, lambda f: 1 / np.sqrt((1 + (30 / f) ** 4) * (1 + (f / 9000) ** 4))), 3000, -2, .9); return level(a, lufs, 3)

def hub():
    b = 60 / 66; bar = 4 * b; T = Track(24 * bar)
    chords = ['D2 A2 F3', 'Bb1 F2 D3', 'F2 C3 A3', 'C2 G2 E3', 'D2 A2 F3', 'G2 D3 Bb3', 'Bb1 F2 D3', 'A1 E2 C#3'] * 3; upper = ['A3 D4', 'F3 D4', 'A3 C4', 'G3 E4', 'A3 D4', 'Bb3 D4', 'F3 D4', 'A3 C#4'] * 3
    r = np.random.default_rng(3)
    for i, (lo, hi) in enumerate(zip(chords, upper)):
        t = i * bar; n = lo.split() + hi.split(); soft = 1700 if i < 8 else 2300
        for q, (k, at) in enumerate(((0, 0), (1, 1), (3, 1.5), (4, 2), (3, 3), (2, 3.5))):
            if i % 8 == 7 and q > 3: continue
            T.add('piano', n[k], t + at * b + r.uniform(0, .025), 3.2 * b, -9 - (q > 0) * 3 + r.uniform(-1.5, 1), -.15 + .06 * k, bright=soft, down=.9)
        if i >= 4: T.pad('cello', ' '.join(lo.split()[1:]), t - .6, bar + 1.2, -20, .25, bright=1300); T.pad('basses', lo.split()[0], t - .4, bar + .8, -20, .3, bright=600)
        if 8 <= i: T.pad('violas', hi, t - .6, bar + 1.2, -23, -.2, bright=1500)
        if i % 4 == 3 or i >= 16:
            for q, k in enumerate((1, 2, 3, 4)): T.add('harp', midi(n[k]) + 12, t + (2 + q * .5) * b, 3, -17 - q, .45, bright=2600, down=1.)
    song = 'A3:2 D4:2 F4:3 E4:.5 D4:.5 C4:3 A3:1 G3:2 C4:1 E4:1 D4:3 F4:1 G4:2 F4:1 D4:1 Bb3:2 D4:1 F4:1 E4:3.5 -:.5'
    T.line('cello', song, 8 * bar, b, -11, .1, bright=2100, up=.12, down=.35)
    T.line('clarinet', 'D4:3 A3:1 Bb3:2 F4:2 E4:3 C4:1 G4:4 F4:2 A4:2 Bb4:3 A4:1 F4:2 D4:2 C#4:3 -:1', 16 * bar, b, -17, -.3, bright=2200, up=.08, down=.3)
    T.line('cello', 'D3:4 F3:4 A3:3 G3:1 E3:4 F3:4 D3:3 G3:1 F3:4 E3:4', 16 * bar, b, -15, .2, bright=1700, up=.2, down=.5)
    return T.ring(2.8, .55, -27)

FLOOR = 64.
def floor():
    T = Track(FLOOR); s = 16.
    for i, (lo, mid, hi) in enumerate((('D2 A2', 'D3 A3', 'F4'), ('D2 Bb2', 'D3 F3', 'Eb4'), ('D2 G2', 'D3 Bb3', 'G4'), ('D2 A2', 'C#3 A3', 'E4'))):
        t = i * s; T.pad('basses', 'D2', t - 2, s + 4, -15, .1, bright=420); T.pad('basses', 'D2', t + 6, s, -17, -.1, bright=420)
        T.pad('cello', lo, t - 2, 9, -11, -.3, bright=1100); T.pad('cello', lo, t + 6, 9, -12, .3, bright=1000); T.pad('violas', mid, t + 1, 11, -12, -.4, bright=1300); T.pad('hornf', mid.split()[0], t + 5, 7, -15, .5, bright=900)
        T.pad('violin', hi, t + 6, 9, -21, .5, bright=1700)
    for at, g in ((14., -14), (46., -16)): T.add('bassdrum', 60, at, 3, g, 0, bright=300)
    T.add('timpaniRoll', 'D2', 29, 3, -25, -.4, bright=500, up=1.2, down=1.4)
    return T.ring(4.5, .8, -31)
def cells():
    """24 takter i 90 slag, altså FLOOR sekunder."""
    b = 60 / 90; bar = 4 * b; T = Track(FLOOR); r = np.random.default_rng(31)
    roots = ['D2'] * 4 + ['Eb2'] * 2 + ['D2'] * 2 + ['G2'] * 2 + ['Eb2'] * 2 + ['D2'] * 4 + ['Bb1'] * 2 + ['Eb2'] * 2 + ['A1'] * 2 + ['D2'] * 2
    for i, root in enumerate(roots):
        t = i * bar; n = midi(root); m = n + 12 if n < 36 else n
        for q, up in enumerate((0, 7, 0, 6 if i % 4 == 3 else 7)):
            if i % 8 == 7 and q > 1: continue
            T.add('celliPizz', m + up, t + q * b + r.uniform(0, .02), .8, -10 - (q % 2) * 3 + r.uniform(-1, 1), .25 - .5 * (q % 2), bright=1300, down=.5)
        if i % 2 == 0: T.pad('basses', root, t - .5, 2 * bar + 1, -14, .1, bright=420)
        if i % 4 == 2: T.add('timpani', 38, t + 2.5 * b, 1.5, -20, -.4, bright=420); T.add('timpani', 38, t + 3 * b, 1.5, -17, -.4, bright=420)
    for t, n, d in ((4, 'Bb3 Eb4', 4), (8, 'Bb3 D4', 4), (14, 'F3 D4', 4), (18, 'G3 Bb3', 2), (20, 'E3 C#4', 3)): T.pad('violas', n, t * bar, d * bar, -20, -.35, bright=1200)
    T.line('bassoon', '-:16 A3:6 Bb3:2 G3:5 F3:1 D3:2 -:8 D4:5 C4:1 Bb3:2 G3:6 -:2 -:4 A3:4 F3:3 E3:1 D3:6 -:2 Bb3:4 G3:4 E3:5 C#3:3 D3:6', 0, b, -12, .2, bright=1500, up=.12, down=.4)
    return T.ring(4., .8, -30)
def tension():
    b = 60 / 90; T = Track(FLOOR / 2); r = np.random.default_rng(8)
    for bar in range(12):
        t = bar * 4 * b; root = ('D2', 'D2', 'D2', 'Eb2', 'D2', 'D2', 'F2', 'Eb2', 'D2', 'D2', 'Bb1', 'C#2')[bar]
        for q, (at, g) in enumerate(((0, 0), (1.5, -5), (2.5, -3))): T.add('bassdrum', 60, t + at * b, 1.5, -10 + g + r.uniform(-1, 1), (-.2, .2, 0)[q], bright=420)
        for q in range(8):
            if q in (3, 6) and bar % 2: continue
            T.add('spic', midi(root) + (12 if q in (2, 5) else 0), t + q * b / 2 + r.uniform(0, .012), .5, -13 + (4 if q in (0, 3, 6) else 0) + r.uniform(-1.5, 1), .3, bright=1500, down=.2)
        if bar % 4 == 3: T.add('timpani', 'D2', t + 3 * b, 1, -14, -.4, bright=700); T.add('timpani', 'D2', t + 3.5 * b, 1, -11, -.4, bright=700)
    for t, n in ((8, 'D3 Eb3'), (24, 'A3 Bb3')): T.pad('violas', n, t, 8, -20, -.4, bright=1300, up=5.5, down=1.5)
    return T.ring(2.2, .4, -29)
def phrases():
    P = []; Q = dict(bright=1700, down=1.4)
    def one(*parts, room=5., wet=1.1, lufs=-31):
        T = Track(16); [T.line(i, s, at, b, g, p, **{**Q, **q}) for i, s, at, b, g, p, q in parts]; P.append(T.once(room, wet, lufs))
    slow = dict(up=.25, down=.6, bright=1500)
    one(('piano', 'A4:2 F4:1 D4:3 -:1 Bb3:1 A3:4', 0, .8, 0, -.2, dict(tie=2.5)))
    one(('piano', 'D4:1.5 C4:1.5 A3:3 G3:1.5 F3:4', 0, .85, 0, .2, dict(tie=2.5)), ('piano', '-:6 D2:4', 0, .85, -6, 0, dict(tie=2)))
    one(('cello', 'D3:3 F3:1 A3:4 G3:2 F3:1 D3:5', 0, .7, 0, .3, slow))
    one(('hornf', 'A3:2 D4:4 -:1 C4:1 A3:5', 0, .8, 0, -.4, {**slow, 'bright': 1000}))
    one(('harp', 'D3:.5 A3:.5 D4:.5 F4:.5 A4:3 G4:.5 F4:.5 D4:.5 A3:4', 0, .7, 0, .4, dict(tie=4, bright=2200)))
    one(('clarinet', 'F4:3 Eb4:1 D4:4 C4:1 Bb3:1 A3:5', 0, .7, 0, -.3, slow))
    one(('bassoon', 'D3:2 F3:2 Eb3:1 D3:4 A2:4', 0, .75, 0, .2, slow))
    one(('piano', 'F5:1 -:1 D5:1 -:1.5 A4:1 -:1 Bb4:4', 0, .8, 0, .3, dict(tie=3, bright=2200)), ('harp', '-:8 D3:.4 A3:3', 0, .8, -4, -.3, dict(tie=3)))
    one(('violas', 'A3:4 Bb3:2 A3:2 F3:3 E3:1 D3:5', 0, .65, 0, -.2, slow), ('basses', '-:8 D2:8', 0, .65, -4, .2, {**slow, 'bright': 500}))
    one(('flute', 'D5:3 C5:1 A4:4 -:.5 G4:1 A4:4', 0, .7, 0, .35, {**slow, 'bright': 1800}))
    return P

def boss():
    b = 60 / 126; bar = 4 * b; T = Track(32 * bar); r = np.random.default_rng(5)
    roots = ['D2'] * 4 + ['Bb1'] * 2 + ['A1'] * 2 + ['D2'] * 4 + ['G1', 'G1', 'A1', 'A1'] + ['Bb1', 'Bb1', 'C2', 'C2', 'D2', 'D2', 'A1', 'A1'] + ['G1', 'G1', 'Bb1', 'Bb1', 'Eb2', 'Eb2', 'A1', 'A1']
    third = {'D2': 3, 'Bb1': 4, 'A1': 4, 'G1': 3, 'C2': 4, 'Eb2': 4}
    for i, root in enumerate(roots):
        t = i * bar; n = midi(root); m = n + 12 if n < 36 else n; full = i >= 8
        for q in range(16 if full else 8):
            step = b / (4 if full else 2); accent = q % (8 if full else 4) == 0 or (q % 16 in (6, 11) if full else q == 3); up = (0, 0, 12, 0, 0, 7, 0, third[root])[q % 8]
            T.add('spicf' if accent else 'spic', m + up, t + q * step + r.uniform(0, .008), .35, -14 + (5 if accent else 0) + r.uniform(-1.2, 1), .3 - .1 * (q % 2), bright=2600 if accent else 1900, down=.15)
        for at, g in ((0, 0), (1.5, -4), (3, -2)) if i % 2 == 0 else ((0, -1), (2.5, -3), (3, -5), (3.5, -2)): T.add('bassdrum', 60, t + at * b, 1.2, -6 + g, 0, bright=500)
        if i % 2 == 0 or full: T.add('timpani', max(38, n + 12 if n < 38 else n), t, 1.5, -10, -.4, bright=900)
        if i % 4 == 3:
            for q in range(4): T.add('timpani', 38 if q % 2 else 45, t + (3 + q / 4) * b, .8, -15 + q * 1.5, -.4, bright=900)
        if i % 2 == 0 and i >= 4: T.pad('tuba', root, t, 1.7 * bar, -15, .1, bright=700, up=.05, down=.5); T.add('basses', n, t, 1.8 * bar, -12, .3, bright=600, up=.05, down=.4)
        if i % 8 == 0 and i: T.add('cymbal', 60, t, 3, -25, .2, bright=4500, down=1.5)
    T.line('hornf', 'D3:6 F3:2 A3:6 G3:1 F3:1', 4 * bar, b, -10, -.4, bright=1500, up=.05, down=.35)
    T.line('bone', 'D3:3 A3:1 F3:4 E3:3 F3:1 D3:4 Bb2:3 D3:1 G3:4 A3:4 E3:2 C#3:2', 8 * bar, b, -12, .4, bright=1700, up=.04, down=.3)
    for t, s in ((16, 'D4:3 F4:1 Bb4:4 G4:3 E4:1 C5:4 A4:6 F4:2 E4:4 C#4:4'), (24, 'D4:4 G4:4 F4:4 D4:4 Bb4:4 G4:4 A4:4 C#5:3 -:1')):
        T.line('violin', s, t * bar, b, -14, -.35, bright=2600, up=.07, down=.3); T.line('cellof', re.sub(r'(\D)(\d):', lambda m: f'{m[1]}{int(m[2]) - 1}:', s), t * bar, b, -15, .2, bright=2000, up=.06, down=.3); T.line('hornf', re.sub(r'(\D)(\d):', lambda m: f'{m[1]}{int(m[2]) - 1}:', s), t * bar, b, -17, -.4, bright=1500, up=.06, down=.3)
    return T.ring(2., .35, -25)
def stair(part):
    """24 takter i 90 slag. Alle lagene følger de samme akkordene, så de kan legges oppå hverandre når som helst."""
    b = 60 / 90; bar = 4 * b; T = Track(24 * bar); r = np.random.default_rng(20 + part)
    chords = (['D2 A2 F3'] * 2 + ['Bb1 F2 D3'] * 2 + ['G1 D2 Bb2'] * 2 + ['A1 E2 C#3'] * 2) * 2 + ['F2 C3 A3', 'F2 C3 A3', 'C2 G2 E3', 'C2 G2 E3', 'Bb1 F2 D3', 'G1 D2 Bb2', 'A1 E2 A2', 'A1 E2 C#3']
    for i, c in enumerate(chords):
        t = i * bar; n = [midi(q) for q in c.split()]; low = n[0] + 12 if n[0] < 36 else n[0]
        if part == 0:  # trappen: et trinn om gangen, oppover
            for q, k in enumerate((0, 1, 2, 3, 4, 3, 2, 1)): T.add('harp', (n + [n[0] + 24, n[1] + 24 if n[1] < 50 else n[1] + 12])[k] + 12, t + q * b / 2 + r.uniform(0, .015), 1.6, -13 - (q > 0) * 2 + r.uniform(-1, 1), .3, bright=1900, down=.8)
            if i % 2 == 0: T.pad('basses', c.split()[0], t - .5, 2 * bar + 1, -13, .1, bright=480); T.pad('cello', ' '.join(c.split()[1:]), t - .5, 2 * bar + 1, -17, -.3, bright=1100)
        if part == 1:  # puls
            for q in range(8): T.add('spic', low + (12 if q in (3, 6) else 0), t + q * b / 2 + r.uniform(0, .01), .45, -12 + (4 if q in (0, 3, 6) else 0) + r.uniform(-1.2, 1), .25, bright=1600, down=.18)
            for at, g in ((0, 0), (2.5, -4)): T.add('bassdrum', 60, t + at * b, 1.4, -10 + g, 0, bright=420)
        if part == 2:  # pauker og bratsj
            for at, g in ((0, 0), (1.5, -4), (3, -3)) if i % 2 == 0 else ((0, -1), (2, -4), (3, -3), (3.5, -1)): T.add('timpani', 38 if n[0] % 12 in (2, 10, 5) else 45, t + at * b, 1, -11 + g, -.4, bright=800)
            for q in range(8): T.add('spicf' if q % 4 == 0 else 'spic', low + (12, 19 if n[1] - n[0] == 7 else 12, 24, 12)[q % 4], t + (q + .5) * b / 2, .3, -16 + r.uniform(-1, 1), -.35, bright=2100, down=.12)
            if i % 2 == 0: T.pad('tuba', 'D2' if low == 38 else c.split()[0], t, 1.7 * bar, -17, .1, bright=650, up=.08, down=.5)
        if part == 3 and i % 8 == 0 and i: T.add('cymbal', 60, t, 3, -26, .2, bright=4200, down=1.5)
        if part == 3: T.add('bassdrum', 60, t + 1.5 * b, 1., -11, .1, bright=460); T.add('bassdrum', 60, t + 3.5 * b, 1., -12, -.1, bright=460)
    if part == 1: T.line('cello', 'D3:6 F3:2 D3:6 Bb2:2 G3:5 F3:1 D3:2 E3:4 C#3:4', 8 * bar, b, -12, .15, bright=1700, up=.12, down=.4)
    if part == 2: T.line('hornf', 'D3:4 A3:4 Bb3:6 A3:2 G3:4 Bb3:4 A3:8 F3:4 A3:4 D4:6 C4:2 Bb3:4 G3:4 E3:4 C#4:4 C4:4 A3:4 G3:4 E3:4 F3:4 G3:4 A3:8', 0, b, -11, -.4, bright=1400, up=.07, down=.4)
    if part == 3:
        song = 'F4:4 A4:3 G4:1 F4:4 D4:4 G4:4 Bb4:4 A4:6 E4:2 F4:3 E4:1 D4:4 Bb4:5 A4:1 F4:2 G4:4 D4:4 C#4:4 E4:4 A4:6 C5:2 G4:4 E4:4 F4:4 D4:2 G4:2 A4:4 C#5:4'
        T.line('violin', song, 0, b, -13, -.35, bright=2400, up=.08, down=.35); T.line('cellof', re.sub(r'(\D)(\d):', lambda m: f'{m[1]}{int(m[2]) - 1}:', song), 0, b, -14, .25, bright=1900, up=.07, down=.35)
        T.line('bone', 'D3:8 D3:8 Bb2:8 C#3:8 D3:8 D3:8 Bb2:8 C#3:8 F3:8 E3:8 D3:4 Bb2:4 A2:4 C#3:4', 0, b, -15, .4, bright=1300, up=.06, down=.4)
    return T.ring(2.6, .5, (-31, -31, -31, -30)[part])
def make(name, *a): return globals()[name](*a)
def tracks():
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(3) as pool: s = [pool.submit(make, 'stair', i) for i in range(4)]; a = list(pool.map(make, ('hub', 'boss', 'phrases', 'floor', 'tension', 'cells'))); s = [q.result() for q in s]
    return dict(music_hub=[a[0]], music_floor=[a[3]], music_tension=[a[4]], music_phrase=a[2], music_boss=[a[1]], music_cells=[a[5]], **{f'music_stair{i + 1}': [q] for i, q in enumerate(s)})
