"""Lager alle lydeffektene av opptakene i src/, og setter dem sammen med musikken til unreal/Content/Tower/sound.bin.

    python3 tools/sound/fetch.py     # én gang: henter instrumentene
    python3 tools/sound/build.py     # lager alt på nytt

Regler som holder lyden behagelig: ekte opptak i bunnen, ingen spisse topper, det skarpe området rundt 3 kHz er dempet,
og hver lyd har en fast styrke (LUFS) etter hvor viktig den er. Klangen fra rommet legges på i spillet (Audio.cpp)."""
import os, struct, sys
import numpy as np
import music
from dsp import *

BRIGHT = 1.7  # hvor lyse alle effektene er: lavere er mørkere og mykere
T = lambda d: np.arange(int(d * RATE)) / RATE
def src(n): return next(p for e in ('mp3', 'flac') if os.path.exists(p := f'{HERE}/src/{n}.{e}'))
def rec(n, gain=0., p=1., at=0., cut=None, a=0., lo=50, hi=7000, up=.002, down=None):
    """Et opptak: a til a+cut sekunder, i tonehøyde p, lagt inn etter at sekunder. gain i dB."""
    x = read(src(n)); x = x[int(a * RATE):int((a + cut) * RATE) if cut else None]; x = band(pitch(x, p), lo, hi * BRIGHT)
    return level(fade(x, up, down or min(.06, x.size / RATE / 3)), gain), at
def air(d, fs, gain=0., at=0., w=.8, peak=.45, seed=1):
    """Luft som flyttes: mykt sus der tonehøyden følger fs."""
    n = int(d * RATE); N = 1024; h = N // 4; x = np.random.default_rng(seed).normal(size=n + 2 * N); o = np.zeros(x.size); win = np.hanning(N); f = np.fft.rfftfreq(N, 1 / RATE) + 1
    for i in range(0, n + N, h):
        c = np.exp(np.interp(i / n, np.linspace(0, 1, len(fs)), np.log(fs))); o[i:i + N] += np.fft.irfft(np.fft.rfft(x[i:i + N] * win) * np.exp(-(np.log2(f / c) / w) ** 2)) * win
    t = np.linspace(0, 1, n); e = np.where(t < peak, np.sin(t / peak * np.pi / 2) ** 2, np.cos((t - peak) / (1 - peak) * np.pi / 2) ** 2); return level(o[N // 2:N // 2 + n] * e, gain), at
def tone(d, l, gain=0., at=0., glide=1., up=.004, k=5.):
    """Klokkeaktig klang: l er (frekvens, styrke, hvor fort den dør)."""
    t = T(d); g = np.cumsum(glide ** (t / d)) / RATE; x = sum(a * np.sin(2 * np.pi * f * g + i * 1.7) * np.exp(-t * k * q) for i, (f, a, q) in enumerate(l)); return level(fade(x, up, .05), gain), at
def thump(f, d=.18, gain=0., at=0., drop=.6): return tone(d, [(f, 1, 1), (f * 1.5, .25, 1.6)], gain, at, drop, .003, 14)
def glow(p, gain=0., at=0., d=1.2, up=.09, seed=0):
    """Magisk glød: to tette toner per stemme svever mot hverandre. Holder seg under 1,6 kHz, så den ikke piper."""
    r = np.random.default_rng(seed); t = T(d); x = sum(a * np.sin(2 * np.pi * f * p * t * (1 + s * .0022) + r.uniform(0, 6)) * np.exp(-t * q) for f, a, q in ((220, .8, 2.2), (330, 1, 2.6), (440, .6, 3), (587, .4, 3.6), (880, .16, 5)) for s in (-1, 1)); return level(fade(x, up, .2), gain), at
def grain(seed, names, n, d, gain=0., p=(.8, 1.2), hi=2600, lo=140, thin=.7):
    """Mange små lyder etter hverandre: bein som faller, skår som spres."""
    r = np.random.default_rng(seed); o = np.zeros(int((d + .6) * RATE))
    for i in range(n):
        x, at = rec(names[int(r.integers(len(names)))], r.uniform(-7, 0) - 9 * thin * i / n, r.uniform(*p), d * (i / n) ** 1.25 + r.uniform(0, .02), lo=lo, hi=hi); x = x[:o.size - int(at * RATE)]; o[int(at * RATE):int(at * RATE) + x.size] += x
    return level(o, gain), 0.
def song(n, d, gain=0., at=0., seed=0): return level(music.sing(n, d, .02, 4, 0, 0, seed).mean(0), gain), at
def organ(n, d, gain=0., at=0., down=.5): return level(music.note('organf', n, d, 1900, .006, down).mean(0), gain), at
def pitch_down(x, end):
    """Tonen siger mens den dør, ned til end ganger tonehøyden."""
    k = np.cumsum(np.interp(np.arange(int(x.size * 1.3)), [0, .2 * RATE, x.size * 1.3], [1, 1, end])); return fade(np.interp(k[k < x.size - 1], np.arange(x.size), x), .01, .8)
def mix(lufs, *ls, top=9500, drop=9):
    n = max(x.size + int(at * RATE) for x, at in ls); a = np.zeros(n)
    for x, at in ls: a[int(at * RATE):int(at * RATE) + x.size] += x
    a = bell(band(tame(a, drop), 45, top * BRIGHT), 3300, -4.5, .8); q = np.flatnonzero(abs(a) > abs(a).max() * .003); return level(fade(a[:q[-1] + 1], .0015, .03), lufs)

I, O, R, F, K, S_ = 'impact-sounds__', 'opengameart__', 'rpg-audio__', 'freesound__', 'sfx-kit__', 'sci-fi-sounds__'
WOOD = [f'{I}impactWood_light_00{i}' for i in range(5)]; BONE = [*WOOD, O + 'wood_chop-2', R + 'chop', O + 'wood_chop-4']; PUNCH = [f'{I}impactPunch_medium_00{i}' for i in range(4)]; HARD = [f'{I}impactPunch_heavy_00{i}' for i in range(4)]
# Enkeltskuddene i de to opptakene av ekte piler
ARROW = [(O + 'arrow-1', .50, .40), (O + 'arrow-1', 1.08, .42), (O + 'arrow-1', 2.15, .32), (O + 'arrow-2', .60, .40), (O + 'arrow-2', 1.78, .30)]
SWISH = [K + 'swish-soft', K + 'swish-medium', K + 'whoosh-fast-soft', K + 'whoosh-fast-medium']
def sfx():
    S = {}
    # Sverd: luft og klær, med et svakt drag av stål. Ingen metallklang når det ikke treffer noe.
    S['swing'] = [mix(-28, air(.24, f, 0, 0, .9, .4, i), rec(SWISH[i % 4], -5, p, .02, hi=3200), rec(R + 'cloth4', -13, 1.1, cut=.2, hi=2200), rec(R + 'knifeSlice', -17, p * .8, a=.10, cut=.18, lo=900, hi=4200), top=5200) for i, (f, p) in enumerate((([260, 900, 420], .9), ([230, 780, 360], .8), ([300, 1000, 460], 1.), ([250, 860, 330], .85), ([280, 940, 500], .95)))]
    S['heavy'] = [mix(-25, air(.38, f, 0, 0, 1., .45, i + 9), rec(K + 'whoosh-medium-medium', -4, .8, 0, hi=2600), rec(R + 'cloth1', -10, .8, hi=1600), top=4200) for i, f in enumerate(([170, 620, 240], [150, 540, 210], [185, 680, 260]))]
    S['lunge'] = [mix(-30, air(.3, f, 0, 0, 1., .5, i + 20), rec(R + 'cloth2', -7, .75, hi=1500), top=2600) for i, f in enumerate(([190, 520, 230], [160, 460, 200], [210, 580, 260], [180, 490, 180]))]
    S['hit'] = [mix(-22, rec(PUNCH[i % 4], 0, .85 + .05 * i, hi=1900), rec(R + 'chop', -7, .75 + .04 * i, hi=3600), rec(f'{O}squish-{(1, 3, 4, 5)[i % 4]}', -11, .7, hi=2400), thump(88 - 4 * i, .16, -7), top=5200) for i in range(5)]
    S['crush'] = [mix(-19, rec(HARD[i], 0, .7, hi=1500), rec(O + 'wood_chop-3', -4, .8, .005, hi=1800), rec(f'{O}squish-{q}', -10, .6, .01, hi=2200), thump(66, .3, -3), rec(K + 'impact-deep-soft', -3, 1.1, cut=.6, hi=900), top=4500) for i, q in enumerate((1, 3, 4))]
    S['stick'] = [mix(-24, rec(O + 'wood_chop-5', 0, .9 + .07 * i, hi=2200), rec(PUNCH[i], -4, 1.05, hi=1500), rec(ARROW[i][0], -12, .8, 0, .1, ARROW[i][1] + .02, hi=3000), thump(110, .1, -5), top=4200) for i in range(4)]
    S['block'] = [mix(-24, rec(f'{O}clang-{c}', -2, .9, cut=.5, hi=1900, down=.35), rec(HARD[i], 0, .9, hi=1200), rec(I + 'impactPlate_medium_000', -12, .7, hi=2400), top=3800) for i, c in enumerate((1, 2, 3))]
    # Bue: skinn og tre som strekkes, et mykt slag i strengen og pila gjennom luften
    S['draw'] = [mix(-37, rec(R + c, 0, p, cut=.3, hi=1700, up=.03), rec(R + 'creak3', -9, .6 * p, .05, hi=1300, up=.03), top=2400) for c, p in (('handleSmallLeather', .8), ('handleSmallLeather2', .7), ('handleSmallLeather', .7))]
    S['shot'] = [mix(-27, rec(n, 0, .82, 0, cut, a, hi=3000, down=.14), thump(92 + 5 * i, .12, -7, 0, .75), rec(O + 'wing_flap-2', -9, .9, 0, .2, .08, hi=1500), air(.22, [700, 420, 240], -9, .03, .9, .25, i), top=4000) for i, (n, a, cut) in enumerate(ARROW)]
    # Magi: varm glød med et pust, ulik tone hver gang (alle passer til musikken i d-moll)
    S['magic'] = [mix(-27, glow(p, 0, 0, 1.1, .05, i), air(.5, [240, 760, 380], -4, 0, 1., .3, i), air(.3, [900, 2500, 1300], -11, 0, .8, .25, i + 60), thump(73 * p, .3, -12), rec(f'{O}magic-{q}', -13, .6, 0, 1., hi=1600, down=.4), top=3600) for i, (p, q) in enumerate(((1, 1), (1.189, 4), (1.335, 3), (.891, 4), (1.059 * 1.26, 1)))]
    S['hex'] = [mix(-29, glow(p, 0, 0, .9, .10, i + 7), glow(p * 1.06, -5, .02, .8, .1, i + 8), air(.6, [500, 260, 150], -2, 0, 1., .4, i + 3), top=2400) for i, p in enumerate((.5, .595, .445))]
    S['boom'] = [mix(-22, rec(K + 'impact-deep-soft', 0, .9 + .1 * i, hi=700), air(.7, [900, 420, 170], -3, 0, 1.2, .08, i + 5), glow(.75 + .09 * i, -8, .02, 1.2, .03, i), rec(S_ + 'lowFrequency_explosion_001', -10, 1., hi=500), air(.35, [2400, 1200], -10, 0, 1., .06, i + 70), top=3600) for i in range(3)]
    S['dash'] = [mix(-31, air(.32, f, 0, 0, 1., .35, i + 40), rec(R + c, -3, .9, hi=1800), top=3000) for i, (c, f) in enumerate((('cloth1', [200, 600, 260]), ('cloth3', [180, 540, 230]), ('cloth2', [220, 660, 300])))]
    S['hurt'] = [mix(-21, rec(HARD[i], 0, .72, hi=1300), rec(f'{F}gasp-{g}', -8, p, .02, .5, hi=1500), thump(62, .3, -1), top=3200) for i, (g, p) in enumerate(((1, .8), (2, .78), (1, .72)))]
    # Skjeletter er tørt tre, de kjøttfulle er stønn og tyngde
    S['bone'] = [mix(-27, grain(i, BONE, 8, .45, 0, (.75, 1.1), 2800), rec(S_ + 'slime_000', -18, .6, hi=900), top=3200) for i in range(4)]
    S['collapse'] = [mix(-24, grain(10 + i, BONE, 12, .7, 0, (.6, 1.), 2600), rec(O + 'wood_chop-3', -2, .75, 0, hi=1200), rec(PUNCH[i % 4], -4, .7, .12, hi=900), air(.7, [600, 300, 160], -9, .1, 1., .3, i), top=3200) for i in range(5)]
    S['slump'] = [mix(-24, rec(f'{O}zombie-{z}', 0, p, 0, hi=1100, up=.03, down=.3), rec(HARD[i % 4], -4, .6, .38, hi=700), rec(R + 'dropLeather', -5, .7, .4, hi=900), rec(O + 'squish-3', -14, .55, .4, hi=1500), top=2400) for i, (z, p) in enumerate(((3, .62), (4, .58), (5, .55), (3, .52)))]
    S['fade'] = [mix(-28, rec(f'{F}wolf_howl-2', 0, p, 0, 1.6, .0, hi=1000, up=.15, down=1.), air(1.4, [700, 380, 180], -3, 0, .9, .25, i), glow(.5 * p, -8, 0, 1.6, .2, i), top=2200) for i, p in enumerate((.62, .7, .55))]
    S['groan'] = [mix(-30, rec(f'{O}zombie-{z}', 0, p, hi=1000, up=.08, down=.35), top=2000) for z, p in ((1, .62), (2, .55), (4, .6), (3, .7), (2, .66), (5, .5))]
    S['rattle'] = [mix(-32, *[rec(BONE[int(r.integers(7))], r.uniform(-8, 0), r.uniform(.8, 1.05), k * r.uniform(.07, .1), cut=.09, lo=200, hi=1900) for k in range(int(r.integers(4, 8)))], rec(O + 'roar-1', -9, .8, 0, .9, .2, hi=600, up=.1, down=.4), top=2600) for s in range(5) for r in [np.random.default_rng(s)]]
    S['whisper'] = [mix(-33, rec(O + 'breath-3', 0, p, 0, .8, a, hi=1500, up=.15, down=.4), air(1.4, [320, 700, 280], -4, 0, .6, .5, i), top=2400) for i, (p, a) in enumerate(((.7, .1), (.62, 1.25), (.75, 2.35)))]
    S['soul'] = [mix(-33, glow(p, 0, 0, .9, .03, i), glow(p * 1.498, -5, .07, .8, .03, i + 3), top=2400) for i, p in enumerate((1.335, 1.498, 1.782, 1.587))]
    S['bell'] = [mix(-21, rec(I + 'impactBell_heavy_001', 0, .42, hi=1500, down=.5), rec(I + 'impactBell_heavy_000', -6, .33, hi=1100, down=.5), tone(3.2, [(73.4, 1, .25), (146.8, .7, .4), (174.6, .5, .5), (220, .4, .7), (293.7, .25, 1)], -2, 0, 1, .004, 4), top=2600)]
    S['candle'] = [mix(-29, air(.55, [260, 900, 420], 0, 0, 1., .2, i), rec(O + 'campfire-2', -7, 1, .1, .5, .9 + i * .7, hi=2600), glow(1.335, -4, .06, 1.2, .05, i), top=3200) for i in range(2)]
    S['gate'] = [mix(-24, rec(F + 'gate-2', 0, .72, 0, 2.6, .1, hi=1100, up=.05, down=.5), rec(R + 'doorOpen_2', -5, .6, 0, hi=1200), rec(S_ + 'lowFrequency_explosion_000', -4, .9, 1.7, hi=300), top=2600)]
    S['locked'] = [mix(-28, rec(O + 'unlock-4', -5, .7, 0, hi=2200), rec(I + 'impactWood_heavy_000', 0, .8, hi=1200), rec(O + 'chain-3', -15, .5, .02, hi=3000), top=3200), mix(-28, rec(O + 'lever-1', -4, .7, 0, hi=2000), rec(I + 'impactWood_heavy_001', 0, .75, hi=1200), top=3200)]
    S['unlock'] = [mix(-24, rec(O + 'unlock-3', 0, .72, hi=2400), rec(O + 'chain-1', -12, .5, .3, 1.4, hi=3000), rec(O + 'clang-3', -6, .7, .5, 1.2, hi=900, down=.6), glow(1., -5, .45, 1.6, .1, 1), top=3600)]
    S['learn'] = [mix(-24, *[glow(p, -i, .13 * i, 2.2, .04, i) for i, p in enumerate((.668, 1, 1.189, 1.498))], air(1.6, [200, 600, 300], -8, 0, 1., .35, 2), top=3000)]
    S['death'] = [mix(-20, rec(K + 'cinematic-drum-big', 0, .8, hi=900), rec(I + 'impactBell_heavy_001', -5, .3, .1, hi=900, down=.8), tone(3.4, [(73.4, 1, .3), (87.3, .6, .4), (110, .5, .6)], -3, .1, .97, .1, 2.5), air(2., [500, 200, 120], -10, 0, 1., .2, 3), top=2200)]
    S['roar'] = [mix(-20, rec(f'{O}roar-{i}', 0, p, hi=1200, up=.03, down=.6), rec(O + 'roar-4', -5, .6, hi=900), thump(48, .8, -2, .05, .8), top=2400) for i, p in ((3, .8), (1, .7), (3, .68))]
    S['click'] = [mix(-37, rec(R + c, 0, p, cut=.12, hi=2400), top=3000) for c, p in (('bookPlace1', 1.3), ('bookPlace2', 1.3), ('bookPlace3', 1.2))]
    # Nye
    S['smash'] = [mix(-24, rec(f'{F}porcelain-{q}', -3, .72, 0, .3, a, hi=2600), grain(30 + i, [F + 'porcelain-1', I + 'impactGlass_light_000', *WOOD], 9, .5, -5, (.6, .95), 2600), rec(O + 'wood_chop-4', 0, .7, hi=1500), thump(85, .14, -4), top=3800) for i, (q, a) in enumerate(((2, .42), (3, .23), (4, .49), (5, 0)))]
    S['crate'] = [mix(-24, rec(f'{O}wood_chop-{q}', 0, p, hi=2200), rec(f'{I}impactWood_heavy_00{i % 2}', -2, .8, .005, hi=1300), grain(60 + i, [*WOOD, R + 'chop', O + 'wood_chop-2'], 8, .4, -5, (.65, 1.), 2400), rec(R + 'creak3', -14, .9, .03, .3, hi=1600), thump(92, .14, -5), top=3600) for i, (q, p) in enumerate(((3, .85), (5, .8), (4, .72), (3, .74)))]
    S['chest'] = [mix(-22, rec(O + 'wood_chop-3', 0, .62, hi=1700), rec(f'{I}impactWood_heavy_00{i}', 0, .6, .005, hi=1000), grain(66 + i, [*WOOD, R + 'chop'], 10, .55, -5, (.5, .8), 2000), rec(O + 'unlock-4', -12, .7, .06, hi=2200), rec(O + 'chain-3', -17, .55, .16, .6, hi=2400), thump(68, .22, -3), top=3200) for i in range(2)]
    S['freeze'] = [mix(-25, rec(f'{O}ice-{q}', 0, .72, 0, 1., a, hi=2600, down=.4), rec(I + 'impactGlass_light_002', -12, .6, .05, hi=2400), glow(1.498, -7, .02, 1.4, .02, i), air(.8, [900, 500, 260], -7, 0, 1., .1, i), top=3600) for i, (q, a) in enumerate(((2, .35), (4, .1)))]
    S['slam'] = [mix(-18, rec(f'{O}ground_slam-{q}', 0, .75, hi=1100), rec(K + 'impact-deep-hard', 0, .9, hi=700), grain(50 + i, [I + 'impactMining_000', I + 'impactMining_001'], 6, .5, -10, (.5, .7), 1500), thump(50, .4, 1), top=3000) for i, q in enumerate((4, 3))]
    S['vanish'] = [mix(-28, rec(K + 'reverse-whoosh-medium-soft', 0, 1.2, 0, hi=1600), air(.7, [700, 300, 150], -3, .5, 1., .05, i), glow(.75, -7, .4, 1., .05, i), top=2600) for i in range(2)]
    # Evnene fra talenttreet. Freeze, slam og vanish over hører også til dem
    S['shield'] = [mix(-26, *[rec(BONE[int(r.integers(8))], -1.2 * q, r.uniform(.7, .95), .05 * q + r.uniform(0, .015), cut=.12, lo=140, hi=2200) for q in range(9)], air(.8, [220, 620, 300], -3, 0, 1., .4, i + 80), glow(.668, -8, .3, 1.1, .1, i), thump(82, .2, -7, .46), top=3000) for i in range(2) for r in [np.random.default_rng(80 + i)]]
    S['harvest'] = [mix(-24, air(1., f, 0, 0, .9, .6, i + 84), rec(F + 'wolf_howl-2', -8, .5 * p, 0, 1., .3, hi=800, up=.2, down=.5), rec(HARD[i], -3, .6, .5, hi=900), glow(p * .75, -6, .5, 1.3, .03, i), glow(p * 1.123, -9, .6, 1.2, .03, i + 4), top=2800) for i, (p, f) in enumerate(((1, [180, 420, 900, 300]), (.891, [160, 380, 820, 280])))]
    S['reap'] = [mix(-22, air(.55, f, 0, 0, 1.1, .45, i + 88), rec(K + 'whoosh-medium-medium', -2, .62, 0, hi=2200), rec(R + 'knifeSlice2', -13, .55, .14, lo=500, hi=3200), thump(58, .3, -6, .18), top=3800) for i, f in enumerate(([130, 720, 180], [120, 640, 170], [140, 780, 200]))]
    S['lance'] = [mix(-25, air(.5, f, 0, 0, .8, .18, i + 92), glow(p, -2, 0, 1.1, .015, i + 2), glow(p * 1.498, -7, .03, 1., .02, i + 3), rec(K + 'whoosh-fast-medium', -5, .75, 0, hi=2600), thump(78, .22, -5), top=3800) for i, (p, f) in enumerate(((1.335, [1700, 900, 300]), (1.189, [1500, 800, 280]), (1.498, [1850, 1000, 330])))]
    S['fan'] = [mix(-26, *[rec(SWISH[q % 4], -abs(q - 2) * 1.5, r.uniform(.95, 1.25), .028 * q, hi=3200) for q in range(5)], rec(f'{R}drawKnife{i + 1}', -12, .8, 0, .35, lo=600, hi=3600), air(.35, [400, 1100, 420], -3, 0, 1., .35, i + 96), top=4600) for i in range(3) for r in [np.random.default_rng(96 + i)]]
    # Echoes: samme lille motiv i tre farger, og hele akkorden når familien er samlet. Toner fra d-moll
    FLAME = lambda i, g=0: [rec(O + 'campfire-2', g - 4, .9, 0, 1.1, .6 + i, hi=2600, up=.05, down=.5), air(.9, [240, 900, 380], g - 3, 0, 1., .25, i + 100)]
    BONES = lambda i, g=0: [(grain(100 + i, BONE, 7, .5, g - 3, (.6, .9), 2200)[0], .02), thump(73.4, .4, g - 4)]
    SOULS = lambda i, g=0: [rec(O + 'breath-3', g - 7, .62, 0, 1., 1.25, hi=1400, up=.2, down=.5), air(1.3, [300, 760, 320], g - 6, 0, .7, .5, i + 104)]
    two = lambda p, q, d=1.6: [glow(p, 0, .04, d, .03, 1), glow(q, -2, .2, d, .03, 2)]
    S['flame'] = [mix(-27, *two(.668, 1), *FLAME(0), top=3200)]; S['bones'] = [mix(-27, *two(.5, .668), *BONES(0), top=3000)]; S['souls'] = [mix(-28, *two(1, 1.335), *SOULS(0), top=2800)]
    whole = lambda ps: [glow(p, -i, .11 * i, 2.6, .04, i) for i, p in enumerate(ps)] + [rec(I + 'impactBell_heavy_001', -9, .42, 0, hi=1200, down=.6), thump(55, .5, -9)]
    S['flameall'] = [mix(-23, *whole((.5, .668, .794, 1)), *FLAME(1, -2), top=3400)]; S['bonesall'] = [mix(-23, *whole((.334, .5, .595, .668)), *BONES(1, -1), top=3000)]; S['soulsall'] = [mix(-23, *whole((.668, 1, 1.189, 1.335)), *SOULS(1, -2), top=3000)]
    # The Bargain: en tone som gnisser mot naboen sin, og noe som lukker seg
    S['curse'] = [mix(-24, glow(.668, 0, 0, 2., .12, 4), glow(.708, -3, .15, 1.9, .2, 5), glow(.334, -4, 0, 2., .12, 6), rec(I + 'impactBell_heavy_000', -5, .3, 0, hi=900, down=.8), rec(O + 'breath-3', -9, .5, .3, 1.1, .1, hi=1100, up=.3, down=.5), rec(O + 'chain-1', -13, .45, .25, 1., hi=1600), thump(49, .5, -9), top=2200)]
    # The Endless Cells. En venn puster ut i dur, en fiende knurrer i moll, så de aldri kan forveksles
    S['lever'] = [mix(-26, rec(R + 'creak3', -3, p, 0, .5, hi=1500, up=.02), rec(O + 'lever-1', -2, .6, .30, hi=1900), rec(I + 'impactWood_heavy_000', 0, .75, .32, hi=1100), rec(O + 'chain-3', -13, .55, .36, .6, hi=2200), top=3000) for p in (.75, .66)]
    S['bars'] = [mix(-23, *[rec(O + 'chain-3', -9 - q % 2 * 2, .5 + .02 * q, .09 * q, .16, .02, hi=2000) for q in range(8)], rec(R + c, -3, .55, 0, .9, hi=1000, up=.05, down=.3), rec(f'{I}impactMetal_heavy_00{i}', -5, .5, .78, hi=1300, down=.3), rec(HARD[i], -2, .6, .78, hi=700), top=2600) for i, c in enumerate(('creak1', 'creak2'))]
    S['cage'] = [mix(-25, rec(O + 'chain-1', -2, .5, 0, 1.6, hi=1700, up=.05, down=.4), rec(R + 'creak2', -3, .5, .2, hi=900, up=.05), rec(I + 'impactMetal_heavy_001', -4, .42, 1.35, hi=1000, down=.4), thump(60, .3, -4, 1.35), top=2400)]
    S['friend'] = [mix(-26, rec(f'{F}gasp-{g}', -9, .85, 0, .6, hi=1500, up=.05, down=.2), rec(O + 'chain-3', -14, .6, .1, .5, hi=2000), glow(.668, -3, .25, 1.4, .06, i), glow(.842, -2, .37, 1.4, .06, i + 1), glow(1, -3, .49, 1.6, .06, i + 2), top=3000) for i, g in enumerate((1, 2))]
    S['fiend'] = [mix(-23, rec(f'{O}roar-{q}', 0, p, 0, 1.3, hi=1100, up=.05, down=.5), rec(f'{O}zombie-{z}', -5, .5, .1, hi=900, up=.05, down=.3), rec(O + 'chain-1', -10, .55, 0, .9, hi=1800), glow(.5, -7, .05, 1.3, .1, 3), glow(.53, -9, .1, 1.3, .1, 4), top=2400) for q, p, z in ((3, .75, 2), (1, .66, 4))]
    S['alarm'] = [mix(-25, *[y for q in range(3) for y in (rec(I + 'impactBell_heavy_001', -q, .72, .42 * q, .7, hi=1500, down=.3), rec(O + 'clang-3', -12 - q, .6, .42 * q, .4, hi=1100))], top=2400)]
    # Sjefene: dørene låses, sjefen kommer, navnet fyller skjermen, og til slutt faller den
    S['seal'] = [mix(-22, rec(HARD[1], 0, .55, 0, hi=800), rec(I + 'impactWood_heavy_001', -1, .55, .005, hi=1000), rec(I + 'impactMetal_heavy_000', -6, .45, .16, hi=1200, down=.3), rec(R + 'metalLatch', -9, .7, .34, hi=2000), thump(55, .35, -1), top=2400)]
    S['ringer'] = [mix(-19, rec(O + 'ground_slam-4', 0, .62, 0, hi=900), rec(K + 'impact-deep-hard', -2, .75, 0, hi=600), rec(I + 'impactBell_heavy_001', -2, .36, .06, hi=1300, down=.8), rec(I + 'impactBell_heavy_000', -7, .27, .06, hi=900, down=.8), grain(110, [I + 'impactMining_000', I + 'impactMining_001'], 9, .8, -11, (.5, .75), 1400), tone(2.8, [(73.4, 1, .3), (110, .5, .5), (146.8, .4, .7)], -5, .06, 1, .01, 4), top=2400)]
    S['warden'] = [mix(-20, *[y for q in range(3) for y in (rec(HARD[q], -2 + q, .62, .5 * q, hi=900), thump(62, .25, -9 + q, .5 * q))], rec(R + 'handleCoins2', -9, .62, .12, hi=2200, up=.03), rec(R + 'handleCoins2', -10, .55, .66, hi=2000, up=.03), rec(I + 'impactMetal_heavy_001', -5, .4, 1.02, hi=1100, down=.5), tone(2., [(73.4, 1, .4), (87.3, .5, .6)], -7, 1., 1, .05, 3), top=2500)]
    S['herald'] = [mix(-23, rec(K + 'cinematic-drum-big', 0, .72, 0, hi=800), *[glow(p, -3 - q, .02 * q, 1.8, .03, q + 7) for q, p in enumerate((.334, .5, .595, .668))], air(.9, [260, 700, 240], -8, 0, 1., .1, 111), top=2600)]
    S['fallen'] = [mix(-20, rec(K + 'impact-deep-soft', 0, .6, 0, hi=600), air(2.4, [900, 300, 110], -4, 0, 1.1, .12, 112), rec(F + 'wolf_howl-2', -8, .42, .1, 1.6, hi=700, up=.2, down=1.), *[glow(p, -4 - q, .9 + .16 * q, 2.4, .1, q + 11) for q, p in enumerate((.5, .668, .842, 1))], thump(46, .6, -4), top=2400)]
    # Killing Spree: samme rop i tre størrelser, og luften som går ut når rekken slutter
    S['spree'] = [mix(-25, rec(K + 'cinematic-drum-big', -2, 1., 0, .9, hi=1000), *[glow(p, -2 - q, .07 * q, 1.1, .02, q + 21) for q, p in enumerate((.668, 1, 1.335))], air(.5, [300, 1300, 700], -5, 0, 1., .3, 120), top=3400)]
    S['blaze'] = [mix(-23, rec(K + 'cinematic-drum-big', -1, .85, 0, 1.2, hi=900), *[glow(p, -2 - q, .08 * q, 1.5, .02, q + 25) for q, p in enumerate((.668, 1, 1.189, 1.335))], air(1.1, [200, 1100, 500], -1, 0, 1.2, .15, 121), rec(O + 'campfire-2', -5, .9, .05, 1.2, .9, hi=2800, up=.05, down=.6), thump(55, .5, -6), top=3400)]
    S['rampage'] = [mix(-20, rec(K + 'cinematic-drum-big', 0, .7, 0, 1.6, hi=800), rec(K + 'cinematic-drum-big', -4, .8, .26, 1.4, hi=800), rec(O + 'roar-3', -6, .62, .1, hi=1000, up=.05, down=.6), *[glow(p, -3 - .7 * q, .08 * q, 2.4, .02, q + 30) for q, p in enumerate((.5, .668, 1, 1.189, 1.335))], air(1.4, [180, 1000, 300], -3, 0, 1.2, .15, 122), thump(46, .7, -5), top=3200)]
    S['cooled'] = [mix(-32, air(1., [700, 320, 160], 0, 0, 1., .08, 123), glow(1, -4, 0, .9, .03, 34), glow(.668, -4, .16, 1.3, .05, 35), top=2200)]
    # The Horde: en bølge kommer, og rommet er ryddet
    S['wave'] = [mix(-21, *[rec(K + 'cinematic-drum-big', -4 + 2 * q, p, .3 * q, 1.2, hi=800) for q in range(3)], *[rec(f'{O}zombie-{z}', -7, r.uniform(.5, .75), r.uniform(.2, .8), hi=900, up=.08, down=.4) for z in (1, 2, 3, 4, 5)], rec(O + 'roar-1', -8, .6, .5, hi=800, up=.1, down=.6), thump(52, .5, -5, .6), top=2400) for p, r in ((.75, np.random.default_rng(130)), (.68, np.random.default_rng(131)))]
    S['cleared'] = [mix(-23, rec(K + 'cinematic-drum-big', -1, .8, 0, 1.4, hi=800), *[glow(p, -2 - .5 * q, .12 * q, 2., .03, q + 40) for q, p in enumerate((.668, .842, 1, 1.335))], rec(O + 'unlock-3', -12, .7, .5, hi=2200), top=3000)]
    # The Drowned Queen. Ripple varsler hvor noe kommer opp
    WATER = O + 'water_flow-2'
    S['queen'] = [mix(-20, rec(O + 'ocean_wave-1', 0, .7, 0, hi=1600, up=.1, down=.8), rec(O + 'splash-3', -5, .55, 1.1, hi=1800, down=.6), rec(F + 'wolf_howl-2', -6, .75, .9, 1.6, hi=900, up=.25, down=1.), *[glow(p, -6 - q, 1.1 + .1 * q, 2.4, .2, q + 50) for q, p in enumerate((.668, .708, 1))], thump(49, .7, -4, 1.1), top=2400)]
    S['rise'] = [mix(-24, rec(WATER, 0, .6, 0, 2.6, 1., hi=1500, up=.9, down=1.4), rec(O + 'ocean_wave-1', -3, .6, .3, hi=1100, up=.3, down=1.2), rec(O + 'bubbles-1', -10, .6, .4, 2.4, hi=900, up=.3, down=.8), rec(S_ + 'lowFrequency_explosion_000', -8, .7, .2, hi=250, up=.3, down=1.), top=2200)]
    S['ripple'] = [mix(-33, rec(O + f'bubbles-{q}', 0, p, 0, hi=1300), rec(f'{F}drip-{1 + i}', -5, .7, .12, cut=.4, hi=2000), top=2400) for i, (q, p) in enumerate(((3, .8), (5, .75), (3, .68)))]
    S['dive'] = [mix(-25, rec(O + f'splash-{q}', -2, .62, 0, hi=2200, down=.3), rec(O + 'ocean_wave-2', -4, .75, .02, hi=1300, up=.05, down=.8), rec(O + 'bubbles-1', -7, .7, .4, 1.4, .3 * i, hi=900, up=.1, down=.7), thump(62, .3, -5), top=2800) for i, q in enumerate((2, 5))]
    S['surface'] = [mix(-23, rec(O + 'bubbles-1', -9, .8, 0, .5, 1.2 * i, hi=1000, up=.1), rec(O + f'splash-{q}', 0, p, .3, hi=2400, down=.4), rec(O + 'ocean_wave-4', -4, .8, .32, 1.8, .2, hi=1600, up=.03, down=1.), thump(66, .3, -4, .3), top=3000) for i, (q, p) in enumerate(((3, .7), (5, .55)))]
    S['drowned'] = [mix(-27, rec(O + f'splash-{q}', -4, .75, 0, hi=2000, down=.2), rec(O + 'bubbles-5', -3, .7, 0, hi=1100), rec(f'{O}zombie-{z}', -1, p, .12, hi=800, up=.1, down=.4), rec(O + 'bubbles-1', -8, .65, .2, .9, .5 * i, hi=800, up=.1, down=.4), top=2300) for i, (q, z, p) in enumerate(((1, 2, .58), (2, 5, .55), (5, 3, .62), (1, 4, .56)))]
    S['lash'] = [mix(-22, air(.45, [160, 620, 300], -3, 0, 1., .6, 140 + i), rec(O + f'splash-{q}', 0, p, .28, hi=2200, down=.3), rec(HARD[i], -2, .62, .28, hi=900), rec(O + 'ocean_wave-2', -5, .9, .3, hi=1500, up=.03, down=.8), thump(58, .3, -3, .28), top=2900) for i, (q, p) in enumerate(((3, .8), (5, .6), (2, .6)))]
    # The Choirmaster. Taktstokken slår tre slag, og koret trekker pusten. Hush er en sanger som blir borte
    S['maestro'] = [mix(-21, *[rec(I + 'impactWood_light_003', -7 + q, .8, .6 * q, hi=2200) for q in range(3)], rec(O + 'breath-3', -8, .6, 1.1, .9, 1.25, hi=1400, up=.4, down=.1), *[y for q, (n, g) in enumerate(((38, -2), (50, -4), (57, -6), (62, -7), (63, -11))) for y in (song(n, 1.9, g, 1.8, q), organ(n, 1.9, g - 1, 1.8))], thump(49, .7, -4, 1.8), top=2600)]
    S['toll'] = [mix(-23, organ(n, .5, 0, 0, .3), rec(I + 'impactBell_heavy_001', -7, .42, 0, 1.2, hi=1200, down=.7), air(.5, [240, 700, 260], -6, 0, 1., .12, 150 + i), thump(73.4, .25, -3), top=2800) for i, n in enumerate((50, 57))]
    S['hush'] = [mix(-25, (pitch_down(song(n, 1.5, 0, 0, 160 + n)[0], .55), 0.), air(1.4, [600, 300, 140], -8, .1, 1., .2, 155 + i), rec(O + 'breath-3', -12, .6, .5, 1., .1, hi=1200, up=.2, down=.6), top=2200) for i, n in enumerate((62, 57, 69))]
    # Gear. Take har én variant for metall, lær og smykker, så haugen av funn ikke låter likt
    METAL = [I + 'impactMetal_medium_000', I + 'impactMetal_medium_002']
    S['take'] = [mix(-30, rec(R + 'metalPot1', -4, .8, 0, .4, hi=2200, down=.2), rec(R + 'cloth2', 0, .9, .03, hi=1800), top=3000), mix(-30, rec(R + 'dropLeather', 0, .9, 0, hi=1700), rec(R + 'beltHandle1', -7, .8, .05, .4, hi=2200), top=2800), mix(-31, rec(I + 'impactMetal_light_000', -5, .7, 0, .4, hi=2600, down=.2), rec(R + 'handleSmallLeather', 0, .9, .02, hi=1800), top=3200)]
    S['equip'] = [mix(-28, rec(R + 'clothBelt', -2, p, 0, .7, hi=1300), rec(R + 'beltHandle1', -4, .75 * p, .14, .5, hi=1300), rec(R + 'metalLatch', -8, .7 * p, .34, hi=1600), rec(PUNCH[i], -6, .7, .35, hi=900), top=2200) for i, p in enumerate((.9, .8))]
    S['sell'] = [mix(-28, rec(R + c, 0, p, 0, hi=1700), rec(R + 'handleCoins2', -5, .6, .14, hi=1600), rec(I + 'impactWood_light_001', -6, .7, .02, hi=1500), top=2600) for c, p in (('handleCoins', .72), ('handleCoins', .65))]
    S['upgrade'] = [mix(-22, *[y for q in range(3) for y in (rec(METAL[q % 2], -4 + 2 * q, .62, .42 * q, .9, hi=1900, down=.6), rec(HARD[q], -5 + 2 * q, .7, .42 * q, hi=900))], rec(O + 'campfire-2', -9, .8, .1, 1.4, .9, hi=2600, up=.05, down=.6), glow(.668, -7, .86, 1.6, .03, 200), glow(1, -8, .94, 1.6, .03, 201), top=3000)]
    S['enchant'] = [mix(-25, *[glow(p, -1 - .6 * q, .16 * q, 1.7, .06, q + 210) for q, p in enumerate((.5, .749, 1, 1.189))], air(1.5, [260, 520, 1100, 500], -5, 0, .8, .6, 215), rec(O + 'breath-3', -13, .6, .2, 1., 1.25, hi=1300, up=.3, down=.5), thump(62, .3, -8, .64), top=2800)]
    S['gem'] = [mix(-28, rec(R + 'metalClick', -6, .7, 0, hi=2200), rec(I + 'impactGlass_light_002', -9, .6, .02, .5, hi=2400, down=.3), glow(1.335, -3, .06, 1.1, .02, 216), glow(.891, -6, .1, 1.1, .02, 217), top=3200)]
    # Det som faller: én tone, to toner, og så hele koret. Legend er sterkest og lengst, så den høres gjennom kamp
    S['rare'] = [mix(-28, rec(R + 'metalPot1', -8, .8, 0, .4, hi=2000, down=.2), glow(1, 0, .04, 1.3, .02, 220), glow(1.498, -5, .1, 1.1, .02, 221), top=3000)]
    S['epic'] = [mix(-25, rec(METAL[0], -8, .55, 0, .8, hi=1500, down=.5), *[glow(p, -q, .05 + .13 * q, 1.7, .03, q + 222) for q, p in enumerate((.668, 1, 1.335))], air(.8, [300, 900, 500], -9, 0, .9, .3, 225), thump(62, .3, -8), top=3000)]
    S['legend'] = [mix(-19, rec(K + 'cinematic-drum-big', -2, .7, 0, 1.6, hi=700), rec(I + 'impactBell_heavy_001', -4, .5, .05, hi=1400, down=.8), *[song(n, 2.2 - .1 * q, -3 - q, .12 + .13 * q, 230 + q) for q, n in enumerate((50, 57, 62, 66, 69))], *[glow(p, -8 - q, .1 + .13 * q, 2.6, .05, q + 235) for q, p in enumerate((.668, 1, 1.335))], thump(49, .7, -5), top=3000)]
    # The Named Dead: noe stort som vet hva det heter. Unnamed er når den faller og vennene mister kraften
    S['named'] = [mix(-21, rec(O + 'roar-3', 0, p, 0, hi=1000, up=.06, down=.7), rec(I + 'impactBell_heavy_000', -6, .34, .05, hi=1000, down=.8), song(38, 1.4, -5, .1, 240 + i), song(39, 1.2, -10, .15, 242 + i), thump(48, .7, -4, .05), top=2300) for i, p in enumerate((.62, .55))]
    S['unnamed'] = [mix(-22, (pitch_down(song(50, 1.6, 0, 0, 244)[0], .5), 0.), rec(K + 'impact-deep-soft', -2, .7, 0, hi=700), air(1.6, [900, 320, 130], -5, .05, 1.1, .12, 245), *[glow(p, -8, .5 + .12 * q, 1.5, .1, q + 246) for q, p in enumerate((.668, 1))], top=2300)]
    # The Grave Robber. Jingle er tre skritt med en tung sekk, og spilles om igjen mens tyven er i nærheten
    S['jingle'] = [mix(-31, *[y for q in range(3) for y in (rec(R + ('handleCoins', 'handleCoins2')[(q + i) % 2], -q % 2 * 3, r.uniform(.62, .78), .17 * q, .22, .02, hi=1400), rec(R + 'dropLeather', -7, r.uniform(.8, 1.), .17 * q, .2, hi=1100))], top=2000) for i in range(3) for r in [np.random.default_rng(250 + i)]]
    S['sack'] = [mix(-21, rec(R + 'cloth1', 0, .6, 0, hi=2000), rec(PUNCH[1], -3, .7, 0, hi=1100), *[rec(R + ('handleCoins', 'handleCoins2')[q % 2], -2 - 1.5 * q, .75 - .05 * q, .06 + .16 * q, hi=2600) for q in range(5)], rec(R + 'metalPot1', -8, .7, .3, .5, hi=1800, down=.2), glow(1, -8, .15, 1.4, .04, 253), glow(1.335, -9, .28, 1.4, .04, 254), thump(72, .25, -4), top=3400)]
    S['portal'] = [mix(-25, rec(K + 'reverse-whoosh-medium-soft', -2, .7, 0, hi=1500), air(1.6, [180, 420, 900, 380], 0, 0, .9, .4, 255), glow(.5, -4, .3, 1.7, .2, 256), glow(.53, -6, .3, 1.7, .2, 257), glow(.749, -8, .45, 1.5, .2, 258), thump(52, .5, -6, .58), top=2400)]
    return S

def far():
    """Fjerne lyder i tårnet. Spillet trekker en tilfeldig av dem nå og da."""
    x = [rec(O + 'chain-1', 0, .45, hi=1500), rec(R + 'creak2', 0, .45, hi=900), rec(O + 'clang-3', 0, .5, hi=700), rec(O + 'zombie-2', 0, .5, hi=650, up=.2, down=.6), rec(O + 'thunder-1', 0, .8, hi=300, up=.3, down=1.), rec(F + 'gate-2', 0, .5, 0, 2.2, .1, hi=600, up=.1, down=.6), rec(I + 'impactBell_heavy_001', 0, .3, hi=700, down=.8), rec(F + 'owl-2', 0, .5, 0, 1., .2, hi=500, up=.1, down=.4)]
    return [mix(-30, q, top=1600) for q in x]
def cells():
    """Fjerne lyder i The Endless Cells: lenker, gitter, noen som banker i veggen, noen som stønner."""
    x = [[rec(O + 'chain-1', 0, .48, hi=1400)], [rec(I + 'impactMetal_heavy_000', 0, .42, hi=800, down=.4), rec(R + 'creak1', -4, .5, 0, hi=800, up=.1)], [rec(I + 'impactWood_heavy_000', -q % 2 * 2, .7, t, hi=600) for q, t in enumerate((0, .34, .62, 1.3, 1.62))],
         [rec(O + 'zombie-3', 0, .55, hi=600, up=.2, down=.6)], [rec(F + 'gasp-2', 0, .6, 0, .9, hi=700, up=.1, down=.4)], [rec(R + 'handleCoins2', 0, .6, hi=1300, up=.05), rec(HARD[0], -3, .5, .3, hi=500), rec(HARD[1], -4, .5, .9, hi=500)]]
    return [mix(-30, *q, top=1600) for q in x]
def drip(): return [mix(-34, rec(f'{F}drip-{i}', 0, p, cut=.4, hi=2400), top=3000) for i, p in ((1, .8), (2, .75), (3, .8), (2, .95), (4, .7))]
def ring(x, n):
    """Gjør x (stereo) til en ring på n prøver: slutten tones over i starten."""
    k = x.shape[-1] - n; o = x[..., :n].copy(); w = np.linspace(0, np.pi / 2, k); o[..., :k] = x[..., :k] * np.sin(w) + x[..., n:] * np.cos(w); return o
def bed(n_, p, lo, hi, lufs, sec):
    a = read(src(n_)); m = a.size; k = int(1.5 * RATE); body = np.arange(m); r = np.random.default_rng(3); o = []
    for q in range(2):
        L = np.zeros(int((sec + 4) * RATE)); at = -r.integers(0, m // 2)
        while at < L.size:
            y = fade(pitch(a, p * r.uniform(.96, 1.04)), 1.5, 1.5); i = max(0, -at); e = min(y.size, L.size - at); L[at + i:at + e] += y[i:e]; at += y.size - k
        o.append(L)
    return level(ring(band(np.array(o), lo, hi), int(sec * RATE)), lufs, 3)
def door():
    """Lyset i en åpen dør: et teppe av tre rolige toner som svever, og et svakt pust. Går i ring."""
    n = 16; t = T(n + 3); r = np.random.default_rng(12); x = np.zeros(t.size)
    for f, a, q in ((146.8, .5, 3), (220, 1, 2), (293.7, .7, 5), (440, .28, 4)):
        for s in (-1, 1): x += a * np.sin(2 * np.pi * (f + s * .21) * t + r.uniform(0, 6)) * (.65 + .35 * np.sin(2 * np.pi * q * t / n + r.uniform(0, 6)))
    b = band(r.normal(size=t.size), 260, 900) * (.6 + .4 * np.sin(2 * np.pi * 3 * t / n)); return level(ring(level(x, -20, 3) + level(b, -29, 3), int(n * RATE)), -37, 3)
def ambience():
    wind = bed(O + 'wind-4', .6, 70, 480, -40, 30); return [bed(O + 'campfire-1', 1, 60, 2600, -38, 30) + .4 * wind, wind]

ORDER, BLOCK, SHIFT = 16, 4096, 14
def pack(a):
    """Pakker 16-bits prøver uten tap. Hver prøve gjettes ut fra de 16 foran, og bare bommen lagres (Rice-koder), slik FLAC gjør det."""
    head, codes = [], []; m = -(-a.shape[1] // BLOCK)
    for x in a.astype(np.int64):
        x = np.pad(x, (0, m * BLOCK - x.size)); X = x.reshape(m, BLOCK)
        r = np.fft.irfft(abs(np.fft.rfft(X * np.hanning(BLOCK), 2 * BLOCK)) ** 2)[:, :ORDER + 1]; r[:, 0] = r[:, 0] * (1 + 1e-9) + 1
        c = np.round(np.linalg.solve(r[:, abs(np.arange(ORDER)[:, None] - np.arange(ORDER))], r[:, 1:, None])[:, :, 0] * 2 ** SHIFT).astype(np.int64)
        guess = sum(np.r_[np.zeros(i + 1, np.int64), x[:-i - 1]] * np.repeat(c[:, i], BLOCK) for i in range(ORDER))
        e = (x - (guess + (1 << SHIFT - 1) >> SHIFT)).reshape(m, BLOCK); u = np.where(e < 0, -2 * e - 1, 2 * e)
        k = np.argmin([(u >> q).sum(1) + q * BLOCK for q in range(20)], 0); head.append((k, c)); codes.append((u, np.repeat(k[:, None], BLOCK, 1)))
    u, k = (np.array(q).transpose(1, 0, 2).reshape(-1) for q in zip(*codes)); top = u >> k; end = np.cumsum(top + 1 + k); bits = np.zeros(int(end[-1]), np.uint8); bits[end - k - 1] = 1
    for q in range(int(k.max())): w = k > q; bits[end[w] - q - 1] = u[w] >> q & 1
    return b''.join(struct.pack('<B16i', k[i], *c[i]) for i in range(m) for k, c in head) + np.packbits(bits).tobytes()
def write(path, groups):
    """sound.bin: TWS2, antall klipp, og for hvert klipp navn, kanaler, lengde, antall byte og pakkede 16-bits prøver."""
    clips = [(n, a) for n, l in groups.items() for a in l]
    with open(path, 'wb') as f:
        f.write(b'TWS2' + struct.pack('<H', len(clips)))
        for n, a in clips:
            a = np.atleast_2d(a); assert abs(a).max() < 1, f'{n} klipper'; r = np.random.default_rng(1); q = np.round(a * 32767 + r.uniform(-.5, .5, a.shape) + r.uniform(-.5, .5, a.shape)).clip(-32767, 32767); z = pack(q)
            f.write(struct.pack('<B', len(n)) + n.encode() + struct.pack('<BII', a.shape[0], a.shape[1], len(z)) + z)
    print(path, os.path.getsize(path) // 1024, 'kB,', len(clips), 'klipp')

if __name__ == '__main__':
    G = {**sfx(), 'far': far(), 'far_cells': cells(), 'drip': drip(), 'ambience': ambience(), 'door': [door()], **music.tracks()}
    write(os.path.join(HERE, '..', '..', 'unreal', 'Content', 'Tower', 'sound.bin'), G)
