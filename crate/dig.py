# SPDX-License-Identifier: MPL-2.0
"""Digs in recordings (SOUNDS.md) for bars that loop: starts on a strong attack, attacks on the beat, a dark harmony that
moves, an even level, and few notes: it must leave room. dig.py RAW_DIR OUT.json [NAMES]: the best places of each, for picks.py to choose from. Also the chop itself."""
import sys, os, json, glob, subprocess, numpy as np
from scipy.signal import butter, sosfilt, sosfiltfilt
SR = 44100; HOP = 1024; WIN = 8192
NAMES = "C C# D D# E F F# G G# A A# B".split()
SHAPE = {"m": (0, 3, 7), "dim": (0, 3, 6), "M": (0, 4, 7), "m7": (0, 3, 7, 10), "hd": (0, 3, 6, 10), "D7": (0, 4, 7, 10)}
TEMPL = [(NAMES[r] + q, [(r + i) % 12 for i in s], q) for q, s in SHAPE.items() for r in range(12)]
def load(p):
    b = subprocess.run(["ffmpeg", "-v", "error", "-i", p, "-f", "f32le", "-ac", "2", "-ar", str(SR), "-"], capture_output=True, check=True).stdout
    return np.frombuffer(b, "<f4").reshape(-1, 2)
def features(x):                                           # by hop: chroma, attack, level
    n = (len(x) - WIN) // HOP; w = np.hanning(WIN); f = np.arange(WIN // 2 + 1) * SR / WIN; ok = (f > 110) & (f < 2600)
    m = 69 + 12 * np.log2(np.maximum(f, 1) / 440); F = np.empty((n, WIN // 2 + 1), "f4")
    for i in range(n): F[i] = np.abs(np.fft.rfft(x[i * HOP:i * HOP + WIN] * w))
    F2 = F[:, ok] ** 2; c = np.arange(-50, 50, 2); d = (m[ok][None] - c[:, None] / 100 + .5) % 1 - .5         # how far from 440 it is tuned
    P = F2.mean(0); t = c[np.argmax((np.exp(-(d / .12) ** 2) * np.where((f[ok] > 400), P, 0)).sum(1))]
    pc = np.round(m[ok] - t / 100).astype(int) % 12; C = np.stack([np.sqrt(F2)[:, pc == k].sum(1) for k in range(12)], 1)
    ws = np.hanning(1024); G = np.stack([np.abs(np.fft.rfft(x[i * HOP + WIN // 2 - 512:i * HOP + WIN // 2 + 512] * ws)) for i in range(n)]); G = np.log1p(G * 30)
    on = np.maximum(0, np.diff(G, axis=0, prepend=G[:1])).sum(1); rms = np.sqrt([np.mean(x[i * HOP + WIN // 2 - 1024:i * HOP + WIN // 2 + 1024] ** 2) for i in range(n)])
    return C, on, rms, float(t)
def chord(c):                                              # the chord that fits best, how well, and which kind
    c = c / (np.linalg.norm(c) + 1e-9); b = max(((c[t].sum() / len(t) ** .5) - (.03 if len(t) > 3 else 0), n, q, t) for n, t, q in TEMPL); return b
def drums(y):                                              # dB of what is struck and has no pitch, above 1 kHz, against what rings
    from scipy.ndimage import median_filter
    F = np.abs(np.stack([np.fft.rfft(y[i:i + 2048] * np.hanning(2048)) for i in range(0, len(y) - 2048, 512)])); F = F[:, 46:400]; h = median_filter(F, (17, 1)); q = median_filter(F, (1, 17))
    m = q ** 2 / (h ** 2 + q ** 2 + 1e-12); return float(10 * np.log10((F ** 2 * m ** 2).sum() / (F ** 2 * (1 - m) ** 2).sum()))
SLOW = 2 ** (float(os.environ.get("SLOW", 0)) / 12)          # SLOW=5: for bars that press.py will slow down by five semitones
def dig(p):
    x = load(p).mean(1); C, on, rms, tune = features(x); n = len(on); T = lambda i: (i * HOP + WIN // 2) / SR
    loc = np.array([on[max(0, i - 40):i + 40].mean() for i in range(n)]) + 1e-6; pk = [i for i in range(8, n - 330) if on[i] == on[max(0, i - 5):i + 6].max() and on[i] > 1.25 * loc[i]]
    hit = np.cumsum([on[i] == on[max(0, i - 4):i + 5].max() and on[i] > 1.35 * loc[i] for i in range(n)]);      # how many notes start
    big = np.percentile(rms, 90); r = []; o3 = np.maximum(np.maximum(on, np.roll(on, 1)), np.roll(on, -1)) / loc
    for s in pk:
        for bars, lo, hi in ((2, 4.8 / SLOW, 7.2 / SLOW),):
            for e in [i for i in pk if lo <= (i - s) * HOP / SR <= hi]:
                L = e - s; g = [o3[int(round(s + L * k / 8))] for k in range(1, 8)]; rr = rms[s:e]
                hs = [C[s + L * k // (2 * bars): s + L * (k + 1) // (2 * bars)].mean(0) for k in range(2 * bars)]; ch = [chord(h) for h in hs]
                dark = sum({"m": 1, "m7": 1, "dim": 1.1, "hd": 1.1, "M": .35, "D7": .2}[q[2]] for q in ch) / len(ch); clear = np.mean([q[0] for q in ch])
                move = len({q[1] for q in ch}); u = hs[0] / np.linalg.norm(hs[0]); v = C[e:e + 12].mean(0); seam = float(u @ v / np.linalg.norm(v))
                even = 20 * np.log10((np.percentile(rr, 90) + 1e-6) / (np.percentile(rr, 15) + 1e-6)); loud = 20 * np.log10(rr.mean() / big + 1e-6)
                dens = float(hit[e] - hit[s]) / ((e - s) * HOP / SR) / SLOW
                sc = 1.6 * dark + 1.2 * clear + .25 * min(move, 3) + 1.0 * seam + .12 * np.log(np.mean(g)) - .8 * max(0, dens - 1.1) + .3 * np.log(o3[s]) - .05 * max(0, even - 8) - .05 * max(0, -9 - loud)
                r.append((float(sc), bars, s, e, [q[1] for q in ch], [round(float(z), 2) for z in (dark, clear, seam, dens, o3[s], even, loud)]))
    r.sort(key=lambda a: -a[0]); out = []
    for bars in (2,):
        k = 0; got = []
        for a in r:
            if a[1] == bars and k < 5 and all(abs(a[2] - b) > 260 for b in got): out.append(dict(score=round(a[0], 2), bars=bars, start=round(T(a[2]), 3), end=round(T(a[3]), 3), har=a[4], why=a[5], tune=tune)); got.append(a[2]); k += 1; out[-1]["drums"] = round(drums(x[int(T(a[2]) * SR): int(T(a[3]) * SR)]), 1)
    return os.path.basename(p).split(".")[0], out
def refine(x, t):                                          # the very start of the attack near t
    i = int(t * SR); a = max(0, i - 2600); y = np.abs(sosfilt(butter(2, 300, "high", fs=SR, output="sos"), x[max(0, a - 4000): i + 2600]))[min(a, 4000):]
    e = np.convolve(y, np.ones(256) / 256, "same"); d = e[440:] - e[:-440]; k = a + 440 + int(np.argmax(d)); return max(0, k - 330)
def pads(x, sr):                                           # where the sixteen chops of a record start: on the attack nearest to each eighth
    n = len(x); y = np.concatenate([x[-4096:], x, x[:4096]]); y = sosfilt(butter(2, 300, "high", fs=sr, output="sos"), y); h = 64; w = np.hanning(512)
    G = np.log1p(np.abs(np.stack([np.fft.rfft(y[4096 + i * h - 256: 4096 + i * h + 256] * w) for i in range(-8, n // h + 8)])) * 8); on = np.maximum(0, G[6:] - G[:-6]).sum(1)[:n // h + 4]
    P = [0]; q = n / 16 / h; m = np.median(on)
    for k in range(1, 16):
        a = max(int((k - .36) * q), P[-1] // h + int(.5 * q)); b = int((k + .36) * q); z = on[a:b]; j = int(np.argmax(z)); P.append((a + j) * h if z[j] > 1.6 * m else int(round(k * q)) * h)
    return P
def chop(x, start, end, tune=0, xf=.03):                   # mono, whose end runs into its start
    s, e = refine(x, start), refine(x, end); y = x[s:e].copy(); n = int(xf * SR); w = np.sin(np.linspace(0, np.pi / 2, n)) ** 2; y[-n:] = y[-n:] * (1 - w) + x[s - n:s] * w if s > n else y[-n:] * (1 - w)
    r = 2 ** (-tune / 1200); m = int(len(y) / r); return np.interp(np.arange(m) * r, np.arange(len(y) + 1), np.append(y, y[0]))
if __name__ == "__main__":
    from multiprocessing import Pool
    F = sorted(glob.glob(sys.argv[1] + "/*")); F = [f for f in F if len(sys.argv) < 4 or any(k == os.path.basename(f).split(".")[0] for k in sys.argv[3:])]
    with Pool(4) as p:
        d = dict(p.imap_unordered(dig, F))
    json.dump(d, open(sys.argv[2], "w"), indent=1)
    for k in sorted(d):
        for c in d[k]: print("%-11s %d bar %7.2f-%7.2f  %.2f %s %s tune %+d drums %+.0f" % (k, c["bars"], c["start"], c["end"], c["score"], " ".join(c["har"]), c["why"], c["tune"], c["drums"]))
