"""Lager lydeffektene av opptakene i src/: lag på lag, tilpasset tonehøyde, klang fra et steinrom. Skriver assets/sounds.npz.
Hver effekt har flere varianter, så samme lyd ikke gjentas. Trenger numpy og ffmpeg."""
import os, subprocess
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); RATE = 32000; rng = np.random.default_rng(4)
def load(n):
    return np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', f'{HERE}/src/{n}.mp3', '-ac', '1', '-ar', str(RATE), '-f', 's16le', '-'], capture_output=True, check=True).stdout, np.int16) / 32768
def band(a, lo, hi):
    """Myk demping under lo og over hi."""
    n = a.size + 2048; f = np.fft.rfftfreq(n, 1 / RATE) + 1e-9
    return np.fft.irfft(np.fft.rfft(a, n) / np.sqrt((1 + (lo / f) ** 4) * (1 + (f / hi) ** 4)), n)[:a.size]
def layer(n, gain=1., pitch=1., at=0., cut=None, lo=30, hi=14000, start=0., attack=0.):
    a = load(n)[int(start * RATE):]; a = np.interp(np.arange(0, a.size - 1, pitch), np.arange(a.size), a); a = band(a, lo, hi)
    if cut: k = min(a.size, int(cut * RATE)); a = a[:k] * np.minimum(1, np.linspace(3, 0, k)) ** 1.5
    if attack: k = min(a.size, int(attack * RATE)); a[:k] *= np.linspace(0, 1, k)
    return gain * a / (loud(a) + 1e-9), int(at * RATE)
def loud(a):
    w = min(a.size, RATE // 25); return np.sqrt(np.convolve(a * a, np.ones(w) / w, 'valid').max())
def mix(*ls, level=.2, room=.16, tail=.5):
    """Styrken måles i de høyeste 40 ms. room er andelen klang."""
    a = np.zeros(max(l.size + p for l, p in ls) + int(tail * RATE))
    for l, p in ls: a[p:p + l.size] += l
    t = np.arange(int(tail * RATE)) / RATE; ir = band(np.random.default_rng(9).normal(size=t.size) * np.exp(-t * 6.9 / tail) * (t > .012), 180, 3200); ir /= np.sqrt((ir ** 2).sum())
    w = np.fft.irfft(np.fft.rfft(a, a.size * 2) * np.fft.rfft(ir, a.size * 2))[:a.size]; a = a + room * w
    e = np.flatnonzero(abs(a) > abs(a).max() * .004); a = a[:e[-1] + 1]; k = min(a.size, 640); a[-k:] *= np.linspace(1, 0, k)
    return np.clip(a * level / loud(a), -1, 1)
I, O, R = 'impact-sounds__', 'opengameart__', 'rpg-audio__'
T = lambda d: np.arange(int(d * RATE)) / RATE
def env(d, up, k=5.):
    """Rask vekst til up sekunder, så avtagende."""
    t = T(d); return np.minimum(1, t / up) * np.exp(-np.maximum(0, t - up) * k)
def sweep(d, fs, w=.5, seed=0):
    """Sus der tonehøyden følger fs. w er bredden i oktaver."""
    n = int(d * RATE); N = 1024; h = N // 4; x = np.random.default_rng(seed).normal(size=n + 2 * N); o = np.zeros(n + 2 * N); win = np.hanning(N); f = np.fft.rfftfreq(N, 1 / RATE) + 1
    for i in range(0, n + N, h):
        c = np.exp(np.interp(i / n, np.linspace(0, 1, len(fs)), np.log(fs))); o[i:i + N] += np.fft.irfft(np.fft.rfft(x[i:i + N] * win) * np.exp(-(np.log2(f / c) / w) ** 2)) * win
    return o[N // 2:N // 2 + n]
def tones(d, l, glide=1., vib=0., k=4.):
    """l = (frekvens, styrke, demping)."""
    t = T(d); g = np.cumsum(glide ** (t / d) * (1 + vib * np.sin(t * 34))) / RATE; return sum(a * np.sin(2 * np.pi * f * g + i) * np.exp(-t * k * q) for i, (f, a, q) in enumerate(l))
VOW = dict(a=(730, 1090, 2440), o=(500, 850, 2400), u=(320, 800, 2300), e=(480, 1750, 2450))
def voice(d, f0, v, breath=.3, seed=0):
    """Stemme uten ord: en grov tone og pust gjennom en munn. f0 er tonehøyden over tid, v er vokalene."""
    t = T(d); r = np.random.default_rng(seed); f = np.interp(t / d, np.linspace(0, 1, len(f0)), f0) * (1 + .012 * np.sin(t * 31) + .02 * np.interp(t, np.linspace(0, d, 40), r.normal(size=40))); p = np.cumsum(f) / RATE
    x = sum(np.sin(2 * np.pi * p * n) / n ** 1.1 for n in range(1, 26)) * (1 - breath) + r.normal(size=t.size) * breath * 1.6; o = np.zeros(t.size); N = 2048; w = np.hanning(N); fr = np.fft.rfftfreq(N, 1 / RATE); x = np.r_[x, np.zeros(N)]; o = np.zeros(x.size)
    for i in range(0, t.size, N // 4):
        q = i / t.size * (len(v) - 1); a, b = VOW[v[int(q)]], VOW[v[min(len(v) - 1, int(q) + 1)]]; m = sum(g * np.exp(-((fr - (y + (z - y) * (q % 1))) / bw) ** 2) for y, z, g, bw in zip(a, b, (1, .5, .2), (110, 140, 220))); s_ = x[i:i + N]
        o[i:i + s_.size] += np.fft.irfft(np.fft.rfft(s_ * w[:s_.size], N) * m)[:s_.size] * w[:s_.size]
    return o[:t.size]
def raw(a, gain=1., at=0.): return gain * a / (loud(a) + 1e-9), int(at * RATE)
steel = lambda p, k=9.: tones(.5, [(2130 * p, 1, 1), (3410 * p, .7, 1.3), (5180 * p, .5, 1.7), (7240 * p, .25, 2.4)], k=k)
def cut_(seed, p, deep): return [raw(sweep(.13, [5200 * p, 2600 * p, 900 * p], .7, seed) * env(.13, .004, 26), 1.), raw(sweep(.10, [700, 260], .8, seed + 9) * env(.10, .003, 30), deep)]
def ash(seed, d=.7): return raw(sweep(d, [2600, 1500, 700], .8, seed) * env(d, .10, 5), .35, .06)
def tumble(seed, n, d):
    r = np.random.default_rng(seed); return [layer(f'{I}impactWood_light_00{r.integers(5)}', r.uniform(.15, .4) * (1 - i / n * .6), r.uniform(.8, 1.15), d * (i / n) ** .8 + r.uniform(0, .03), lo=160, hi=2200) for i in range(n)]
shimmer = lambda p, seed, up=1.5, d=.6: tones(d, [(520 * p, 1, .6), (783 * p, .7, .8), (1046 * p, .6, 1), (1568 * p, .4, 1.3), (2093 * p, .25, 1.8)], up, .02, 5) * np.minimum(1, T(d) / .03)
S = {
 'swing': [mix(raw(sweep(.24, f, .55, i) * np.hanning(int(.24 * RATE)) ** 1.4, 1), raw(steel(p), .10, .05), level=.075, room=.12) for i, (f, p) in enumerate((([420, 1500, 2300, 800], 1.), ([380, 1250, 2000, 700], .9), ([500, 1700, 2500, 900], 1.08)))],
 'heavy': [mix(raw(sweep(.36, f, .6, i + 5) * np.hanning(int(.36 * RATE)) ** 1.3, 1), raw(steel(.72), .14, .08), layer(R + 'cloth1', .3, .9, cut=.3), level=.10, room=.15) for i, f in enumerate(([240, 800, 1700, 420], [220, 700, 1500, 380]))],
 'hit': [mix(*cut_(i, p, .9), layer(f'{O}squish-{q}', .5, .85, hi=3800), layer(f'{I}impactPunch_medium_00{i}', .55, .9, hi=900), raw(steel(1.1 * p, 16), .12, .01), level=.15, room=.12) for i, (p, q) in enumerate(((1, 3), (.88, 5), (1.1, 1), (.95, 3)))],
 'crush': [mix(*cut_(i + 20, .72, 1.1), layer(f'{O}squish-{q}', .7, .65, hi=3000), layer(f'{I}impactPunch_heavy_00{i}', .9, .75, hi=700), raw(tones(.3, [(95, 1, 1)], .5, k=11), .8), level=.22, room=.18) for i, q in enumerate((1, 3, 5))],
 'stick': [mix(raw(sweep(.06, [3200, 900], .7, i) * env(.06, .002, 50), .8), layer(f'{I}impactPunch_medium_00{i}', .8, 1.25, hi=1300), layer(O + 'twig_snap-1', .2, 1.1, cut=.3, hi=4500), level=.12, room=.12) for i in range(3)],
 'block': [mix(layer(O + 'clang-1', .7, 1.2, cut=.5, hi=2600), layer(f'{I}impactPunch_medium_00{i}', 1, .8, hi=1200), level=.10, room=.2) for i in range(2)],
 'shot': [mix(raw(tones(.16, [(150 * p, 1, 1), (301 * p, .6, 1.3), (455 * p, .4, 1.8)], .8, .03, 26), 1), raw(sweep(.2, [900, 2600, 1200], .5, i) * env(.2, .03, 16), .55, .01), layer(R + 'cloth4', .2, 1.4, cut=.1), level=.09) for i, p in enumerate((1., 1.12, .9))],
 'magic': [mix(raw(shimmer(p, i), .8), raw(sweep(.5, [300, 900, 2400], .4, i) * env(.5, .12, 7), .6), layer(f'{O}magic-{q}', .55, 1.1, cut=.7, hi=4000), raw(tones(.35, [(110 * p, 1, 1), (165 * p, .6, 1)], 1.6, k=8), .5), level=.085, room=.5, tail=1.1) for i, (p, q) in enumerate(((1, 2), (1.122, 3), (.891, 4)))],
 'boom': [mix(raw(tones(.6, [(130, 1, 1), (196, .4, 1.5)], .32, k=6), 1), layer(O + 'portal-4', .6, .9), raw(shimmer(p, i, .7, .8), .4, .03), raw(sweep(.5, [2400, 900, 300], .7, i) * env(.5, .01, 8), .5), level=.13, room=.45, tail=1.2) for i, p in enumerate((1.5, 1.33))],
 'dash': [mix(raw(sweep(.3, [250, 900, 500], .6, i) * np.hanning(int(.3 * RATE)), 1), layer(R + c, .5, 1.1, cut=.3, hi=3000), level=.065) for i, c in enumerate(('cloth1', 'cloth3'))],
 'step': [mix(layer(f'{I}footstep_carpet_00{i}', 1, .85, hi=420), level=.010, room=.1, tail=.2) for i in range(5)],
 'hurt': [mix(layer(f'{I}impactPunch_heavy_00{i}', 1, .75, hi=1400), layer(f'{O}squish-{q}', .4, .7, hi=2500), raw(tones(.4, [(82, 1, 1)], .6, k=8), .8), raw(voice(.3, [150, 105], 'oa', .45, i) * env(.3, .02, 9), .45), level=.22) for i, q in ((0, 1), (3, 5))],
 'bone': [mix(*tumble(s, 6, .4), raw(voice(.8, [62, 80, 70], 'uo', .6, s) * np.hanning(int(.8 * RATE)), .5), level=.07, room=.4) for s in (1, 2, 3)],
 'collapse': [mix(layer(f'{O}zombie-{z}', .9, p, hi=1700, attack=.02), *tumble(s, 7, .5), ash(s), raw(tones(.3, [(75, 1, 1)], .6, k=10), .5), level=.10, room=.35, tail=.9) for s, z, p in ((4, 3, .72), (5, 5, .66), (6, 4, .7), (7, 3, .6))],
 'fade': [mix(raw(voice(1.1, f, v, .55, s) * np.sin(np.linspace(0, np.pi, int(1.1 * RATE)) ** .7), 1), ash(s, .9), level=.075, room=.7, tail=1.8) for s, f, v in ((1, [330, 300, 170], 'uoa'), (2, [290, 310, 150], 'oau'))],
 'groan': [mix(layer(f'{O}zombie-{z}', 1, p, hi=2000, attack=.04), level=.06, room=.6, tail=1.5) for z, p in ((1, .78), (2, .7), (3, .62), (4, .75), (5, .6))],
 'rattle': [mix(*[layer(f'{I}impactWood_light_00{r.integers(5)}', r.uniform(.3, 1), r.uniform(1.0, 1.35), k * .075 + r.uniform(0, .03), cut=.07, lo=300, hi=3000) for k in range(int(r.integers(4, 9)))], raw(voice(.9, [58, 70, 52], 'oe', .7, s) * np.hanning(int(.9 * RATE)), .8), level=.045, room=.6, tail=1.3) for s in (1, 2, 3) for r in [np.random.default_rng(s)]],
 'whisper': [mix(raw(voice(1.6, f, v, .92, s) * (.55 + .45 * np.sin(T(1.6) * w)) * np.hanning(int(1.6 * RATE)), 1), level=.05, room=.8, tail=2.) for s, f, v, w in ((1, [210, 240, 190], 'eaoue', 19), (2, [250, 200, 180], 'uaeo', 23))],
 'soul': [mix(raw(shimmer(p * 1.2, 1, 1.12, .5), 1), raw(voice(.5, [330 * p, 390 * p], 'ua', .5) * np.hanning(int(.5 * RATE)), .4), level=.04, room=.6, tail=1.2) for p in (1, 1.122, 1.26)],
 'bell': [mix(layer(I + 'impactBell_heavy_001', 1, .42, hi=2600), layer(I + 'impactBell_heavy_000', .4, .33, hi=1800), level=.2, room=.5, tail=1.6)],
 'candle': [mix(raw(sweep(.5, [300, 1200, 500], .7, 3) * env(.5, .08, 6), 1), raw(shimmer(.75, 1, 1.05, 1.), .5, .08), level=.08, room=.5, tail=1.2)],
 'gate': [mix(layer('freesound__gate-3', 1, .62, cut=2.6, hi=1100), layer(O + 'chain-1', .30, .8, hi=3800), layer(R + 'creak2', .5, .5, .5, hi=1500), layer('sci-fi-sounds__lowFrequency_explosion_000', 1., .9, 1.9), raw(voice(2.6, [98, 98, 110], 'uoa', .3) * np.hanning(int(2.6 * RATE)), .35, .6), level=.15, room=.5, tail=1.8)],
 'locked': [mix(layer(O + 'chain-3', .8, .75, hi=4200), layer(I + 'impactWood_heavy_000', 1, .9), layer(O + 'unlock-4', .4, .8, .06, hi=3500), level=.09, room=.3)],
 'unlock': [mix(layer(O + 'unlock-3', .8, .8, hi=3800), layer(O + 'chain-1', .6, .85, .25, hi=4200), layer(O + 'clang-3', .5, .7, .45, hi=1600), raw(shimmer(1, 1, 1.05, 1.2), .3, .5), level=.13, room=.5, tail=1.4)],
 'learn': [mix(raw(shimmer(.75, 1, 1.0, 1.4), 1), raw(shimmer(1.12, 2, 1.0, 1.2), .7, .14), raw(voice(1.6, [220, 220, 330], 'uoa', .25) * np.hanning(int(1.6 * RATE)), .7), level=.09, room=.7, tail=2.)],
 'death': [mix(layer(I + 'impactSoft_heavy_003', 1, .6), layer(I + 'impactBell_heavy_001', .6, .3, .1, hi=1500), raw(voice(2.2, [110, 98, 73], 'aou', .4) * env(2.2, .3, 1.6), .7, .1), level=.24, room=.6, tail=2.2)],
 'roar': [mix(layer(f'{O}roar-{i}', 1, .75, hi=2200), raw(tones(.6, [(70, 1, 1)], .7, k=5), .5), level=.16, room=.6, tail=1.8) for i in (4, 5)],
 'click': [mix(layer('interface-sounds__click_002', 1, .9, hi=5000), level=.05, room=.05, tail=.1)],
}
def ambience(d=56):
    """Bakgrunnen: lav drone, kor uten ord, vind og fjerne lyder i en stor hall. Går i ring."""
    r = np.random.default_rng(12); n = d * RATE; L = np.zeros(n); t = np.arange(n) / RATE; c = lambda f: np.round(f * d) / d
    def add(a, at, g): a = a * g / (loud(a) + 1e-9); np.add.at(L, (np.arange(a.size) + int(at * RATE)) % n, a)
    for f, g, m in ((55, 1, 3), (55.3, .8, 4), (82.4, .5, 5), (110.2, .35, 7), (58.27, .22, 2), (164.8, .10, 9)): L += .016 * g * np.sin(2 * np.pi * c(f) * t) * (.6 + .4 * np.sin(2 * np.pi * m * t / d + f))
    for i, ch in enumerate(((220, 261.6, 329.6), (174.6, 220, 261.6), (146.8, 220, 233.1), (164.8, 207.7, 246.9))):
        for f in ch: q = 17; add(voice(q, [f * .995, f, f * 1.004], 'uoau', .22, int(f)) * np.hanning(q * RATE), i * 14, .0105)
    w = load(O + 'wind-4')[:RATE * 14]
    for i in range(6): add(band(w, 60, 700) * np.hanning(w.size), i * d / 6, .014)
    far = lambda a, k=1500: np.r_[band(a, 90, k), np.zeros(RATE)]
    for at, a, g in ((6, layer('freesound__wolf_howl-1', 1, .55)[0], .010), (19, layer(O + 'zombie-1', 1, .5)[0], .011), (26, layer(O + 'chain-1', 1, .6)[0], .006), (31, layer(I + 'impactBell_heavy_001', 1, .36)[0], .014), (38, layer(O + 'laugh-1', 1, .55)[0], .008), (44, layer(R + 'creak2', 1, .45)[0], .010), (50, layer(O + 'roar-5', 1, .5)[0], .012)): add(far(a), at, g)
    for at in np.sort(r.uniform(0, d, 9)): add(far(layer('freesound__drip-2', 1, r.uniform(.8, 1.2), cut=.35)[0], 3500), at, r.uniform(.003, .007))
    for at in (13, 35): add(voice(3.2, [190, 220, 170], 'eaoue', .95, int(at)) * (.5 + .5 * np.sin(T(3.2) * 21)) * np.hanning(int(3.2 * RATE)), at, .009)
    k = RATE * 4; ir = band(np.random.default_rng(5).normal(size=k) * np.exp(-np.arange(k) / RATE * 1.9), 120, 2600); ir /= np.sqrt((ir ** 2).sum()); return .75 * L + .65 * np.fft.irfft(np.fft.rfft(L) * np.fft.rfft(ir, n), n)
S['ambience'] = [ambience()]
out = {f'{n}_{i}': np.round(a * 32767).astype(np.int16) for n, l in S.items() for i, a in enumerate(l)}
np.savez_compressed(f'{HERE}/../../assets/sounds.npz', **out)
for n, a in out.items():
    f = a / 32768; q = abs(np.fft.rfft(f)) ** 2; print(f'{n:12}{f.size / RATE:5.2f} s  styrke {loud(f):.3f}  topp {abs(f).max():.2f}  midt {(q * np.fft.rfftfreq(f.size, 1 / RATE)).sum() / q.sum():5.0f} Hz')
