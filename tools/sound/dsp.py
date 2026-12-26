"""Felles lydverktøy: lese opptak, dempe, legge på klang og måle styrke slik øret hører den. Trenger numpy, scipy og ffmpeg."""
import functools, os, subprocess
import numpy as np
from scipy.signal import fftconvolve
HERE = os.path.dirname(os.path.abspath(__file__)); RATE = 32000

@functools.lru_cache(None)
def read(path, ch=1):
    """Lyden som tall fra -1 til 1, én rad per kanal."""
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', path, '-ac', str(ch), '-ar', str(RATE), '-f', 'f32le', '-'], capture_output=True, check=True).stdout
    a = np.frombuffer(raw, np.float32).reshape(-1, ch).T.astype(np.float64); return a[0] if ch == 1 else a
def db(x): return 10 ** (x / 20)
def spectrum(a, gain):
    """Ganger spekteret med gain(frekvens). Uten faseforskyvning og uten at slutten slår tilbake til starten."""
    n = a.shape[-1]; N = n + 4096; f = np.fft.rfftfreq(N, 1 / RATE) + 1e-9
    return np.fft.irfft(np.fft.rfft(a, N) * gain(f), N)[..., :n]
def band(a, lo=30, hi=14000): return spectrum(a, lambda f: 1 / np.sqrt((1 + (lo / f) ** 4) * (1 + (f / hi) ** 4)))
def bell(a, f0, gain, width=1.): return spectrum(a, lambda f: db(gain * np.exp(-(np.log2(f / f0) / width) ** 2)))
def pitch(a, k): return np.interp(np.arange(0, a.size - 1, k), np.arange(a.size), a) if k != 1 else a
def fade(a, up=.002, down=.02):
    a = a.copy(); u = min(a.shape[-1], int(up * RATE)); d = min(a.shape[-1], int(down * RATE))
    if u: a[..., :u] *= np.sin(np.linspace(0, np.pi / 2, u)) ** 2
    if d: a[..., -d:] *= np.cos(np.linspace(0, np.pi / 2, d)) ** 2
    return a
def ear(a):
    """K-vekting (ITU-R BS.1770): slik øret veier dype og lyse toner."""
    f = np.fft.rfftfreq(a.shape[-1], 1 / RATE); s = 2j * np.pi * f; w0, w1 = 2 * np.pi * 38.1, 2 * np.pi * 1682
    hp = s * s / (s * s + s * w0 / .5 + w0 * w0); sh = (db(4) * s * s + db(2) * 1.41 * w1 * s + w1 * w1) / (s * s + 1.41 * w1 * s + w1 * w1)
    return np.fft.irfft(np.fft.rfft(a) * hp * sh, a.shape[-1])
def loud(a, win=.1):
    """Høyeste styrke (LUFS) i et vindu på win sekunder. Stereo legges sammen."""
    p = np.atleast_2d(ear(a)) ** 2; w = min(p.shape[-1], int(win * RATE)); c = np.cumsum(np.pad(p.sum(0), (1, 0))); return -.691 + 10 * np.log10(max((c[w:] - c[:-w]).max() / w, 1e-12))
def level(a, lufs, win=.1): return a * db(lufs - loud(a, win))
def tame(a, drop=9):
    """Runder av de spisse toppene: ingenting stikker mer enn drop dB over den jevne styrken."""
    e = np.sqrt(np.convolve(a * a, np.ones(320) / 320, 'same').max()) * db(drop); return e * np.tanh(a / e)
def hall(sec, lo=140, hi=2600, seed=5, pre=.018):
    """To ulike haler, én til hvert øre: et steinrom som toner ut over sec sekunder. De lyse tonene dør først."""
    n = int(sec * 1.2 * RATE); t = np.arange(n) / RATE; r = np.random.default_rng(seed); o = []
    for _ in range(2):
        x = r.normal(size=n); a = band(x, lo, hi) * np.exp(-6.9 * t / sec) + .7 * band(x, 900, 5200) * np.exp(-6.9 * t / (sec * .4)); a *= np.minimum(1, t / .03) ** .5
        a = np.r_[np.zeros(int(pre * RATE)), a]; o.append(a / np.sqrt((a * a).sum()))
    return np.array(o)
