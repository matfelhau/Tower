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
def bones(n, seed, level):
    r = np.random.default_rng(seed); return mix(*[layer(f'{I}impactWood_light_00{r.integers(5)}', r.uniform(.4, 1), r.uniform(1.15, 1.9), i * .045 + r.uniform(0, .035), lo=250) for i in range(n)], layer(f'{I}impactGeneric_light_00{seed % 5}', .8, .9), level=level, room=.22)
S = {
 'swing': [mix(layer(O + w, 1, p, lo=90, hi=5000), layer(R + k, .33, .8, cut=.24, hi=5200, attack=.03), level=.11) for w, k, p in (('whoosh-5', 'knifeSlice', .8), ('whoosh-2', 'knifeSlice2', .62), ('whoosh-5', 'knifeSlice2', .68))],
 'heavy': [mix(layer(O + 'whoosh-5', 1, p, lo=60, hi=4000), layer(R + 'drawKnife3', .5, .72, cut=.4, hi=4800), layer(R + 'cloth1', .5, .9, cut=.3), level=.16) for p in (.5, .56)],
 'hit': [mix(layer(f'{I}impactPunch_medium_00{i}', 1, 1.05), layer(f'{I}impactGeneric_light_00{i}', .55, .95), layer(f'{I}impactWood_light_00{i}', .35, 1.3, .012), level=.2) for i in range(4)],
 'crush': [mix(layer(f'{I}impactPunch_heavy_00{i}', 1, .9), layer(f'{I}impactPlate_heavy_00{i}', .4, .8, hi=2600), layer(f'{I}impactWood_light_00{i + 1}', .4, 1.1, .02), level=.27) for i in range(3)],
 'shot': [mix(layer(O + 'whoosh-5', 1, p, .015, lo=200), layer(f'{I}impactWood_light_00{i}', .6, 1.5, lo=300), layer(R + 'cloth4', .3, 1.5, cut=.12), level=.12) for i, p in ((0, 1.5), (1, 1.7), (3, 1.35))],
 'magic': [mix(layer(O + 'magic-1', 1, p, start=.12, cut=.55, hi=4200, attack=.02), layer(f'{I}impactSoft_heavy_000', .7), level=.11, room=.3) for p in (1.1, 1.22, 1.0)],
 'boom': [mix(layer(f'sci-fi-sounds__explosionCrunch_00{i}', 1, 1.15, cut=.5, hi=3200), layer(O + 'magic-5', .35, .9, start=.2, cut=.45, hi=4500), layer(f'{I}impactSoft_heavy_001', .8), level=.18, room=.25) for i in (0, 1)],
 'dash': [mix(layer(R + c, 1, 1.15, cut=.32, hi=5500), layer(O + 'whoosh-5', .9, .6, .02, hi=2500), layer(f'{I}footstep_concrete_00{i}', .5), layer(f'{I}impactSoft_medium_00{i}', .5, 1.2, .2), level=.13) for i, c in ((0, 'cloth1'), (1, 'cloth3'))],
 'step': [mix(layer(f'{I}footstep_concrete_00{i}', 1, .95, hi=3000), layer(f'{R}footstep0{i + 4}', .35, 1.05, cut=.16, hi=4000), level=.035, room=.3) for i in range(5)],
 'hurt': [mix(layer(f'{I}impactPunch_heavy_00{i}', 1, .8), layer(f'{I}impactPlate_medium_00{i}', .55, .9, hi=3500), layer(R + 'cloth2', .4, .9), level=.27) for i in (0, 3)],
 'bone': [bones(6, s, .15) for s in (1, 2, 3)],
 'collapse': [bones(13, s, .2) for s in (4, 5, 6)],
 'soul': [mix(layer(O + 'magic-1', 1, p, start=.12, cut=.5, hi=3200, attack=.04), layer(I + 'impactBell_heavy_001', .5, p * 1.9, .05, lo=300, hi=3000), level=.06, room=.5, tail=.9) for p in (1.3, 1.4, 1.5)],
 'bell': [mix(layer(I + 'impactBell_heavy_001', 1, .42, hi=2600), layer(I + 'impactBell_heavy_000', .4, .33, hi=1800), level=.2, room=.5, tail=1.6)],
 'candle': [mix(layer(O + 'magic-1', 1, .8, hi=2600, cut=1., attack=.05), layer(I + 'impactBell_heavy_001', .7, .95, .1, hi=2600), layer(O + 'whoosh-5', .7, .5, hi=1200), level=.11, room=.45, tail=1.)],
 'gate': [mix(layer('freesound__gate-2', 1, .8, cut=2.2, hi=2600), layer(I + 'impactMining_000', 1.1, .7, 0), layer(I + 'impactBell_heavy_001', .5, .5, .15, hi=2200), level=.2, room=.35, tail=1.2)],
 'fall': [mix(layer(O + 'whoosh-5', 1, .32, hi=1600), layer(I + 'impactSoft_heavy_003', .5, .7, .35), level=.1, room=.5, tail=1.)],
 'death': [mix(layer(I + 'impactSoft_heavy_003', 1, .6), layer(I + 'impactBell_heavy_001', .7, .3, .1, hi=1500), layer(I + 'impactPlate_heavy_002', .4, .7, .25, hi=2200), level=.27, room=.5, tail=1.8)],
 'click': [mix(layer('interface-sounds__click_002', 1, .9, hi=5000), level=.05, room=.05, tail=.1)],
}
w = band(load(O + 'wind-4')[:RATE * 14], 60, 900); k = RATE * 2; w[:k] = w[:k] * np.sin(np.linspace(0, np.pi / 2, k)) + w[-k:] * np.cos(np.linspace(0, np.pi / 2, k)); S['wind'] = [w[:-k] * .02 / np.sqrt((w ** 2).mean())]
out = {f'{n}_{i}': np.round(a * 32767).astype(np.int16) for n, l in S.items() for i, a in enumerate(l)}
np.savez_compressed(f'{HERE}/../../assets/sounds.npz', **out)
for n, a in out.items():
    f = a / 32768; q = abs(np.fft.rfft(f)) ** 2; print(f'{n:12}{f.size / RATE:5.2f} s  styrke {loud(f):.3f}  topp {abs(f).max():.2f}  midt {(q * np.fft.rfftfreq(f.size, 1 / RATE)).sum() / q.sum():5.0f} Hz')
