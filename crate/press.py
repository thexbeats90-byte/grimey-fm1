# SPDX-License-Identifier: MPL-2.0
"""Presses grimey-fm1's records: twelve two-bar pieces of our own, played by recorded instruments (CC0: VSCO 2 CE, VCSL),
in a room, on tape, without bass; and four single instruments. Writes crate.h (linear prediction, 3 or 4 bits a sample) and WAVs to hear.
press.py BANK.pkl crate.h WAVDIR     (BANK.pkl: inst.py SAMPLES_DIR BANK.pkl)"""
import sys, pickle, numpy as np
from scipy.signal import resample_poly, butter, sosfilt, fftconvolve
from scipy.io import wavfile
SR, OUT, BLK = 44100, 22050, 512
bank = pickle.load(open(sys.argv[1], "rb"))
rng = np.random.default_rng(1973)

def note(inst, m, dur, vel, att=0.004, rel=0.35, skip=0.0):
    L = bank[inst]
    s = min(L, key=lambda l: abs(l[0] - m) + (0.4 if l[0] < m - 5 else 0))
    x = s[2][int(skip * SR):]
    r = 2 ** ((m - s[0]) / 12)
    n = int(min((dur + rel * 3) * SR, (len(x) - 2) / r))
    y = np.interp(np.arange(n) * r, np.arange(len(x)), x)
    y /= np.sqrt(np.mean(y[: int(0.6 * SR)] ** 2)) + 1e-9
    a = int(att * SR); y[:a] *= np.sin(np.linspace(0, np.pi / 2, a)) ** 2
    d = int(dur * SR)
    if n > d: y[d:] *= np.exp(-np.arange(n - d) / (rel * SR))
    y[-200:] *= np.linspace(1, 0, 200)
    if vel < 0.95:                                         # softer is darker
        y = sosfilt(butter(1, 1800 + 9000 * vel, fs=SR, output="sos"), y)
    return y * vel

# inst: gain, attack, release, skip, looseness (s), strum (s)
HOW = {"knight": (1.0, .003, .30, 0, .010, .011), "upright": (1.0, .003, .28, 0, .012, .008), "harpsi": (.62, .002, .22, 0, .008, .016),
       "glock": (.42, .002, 1.2, 0, .012, 0), "violins": (.60, .10, .35, .12, .02, 0), "violas": (.66, .10, .35, .12, .02, 0),
       "celli": (.60, .08, .35, .10, .02, 0), "trem": (.55, .12, .30, .1, .02, 0), "violin": (.55, .06, .25, .15, .02, 0),
       "pizz": (.75, .002, .3, 0, .010, 0), "flute": (.62, .03, .16, .04, .018, 0), "fluteexp": (.62, .03, .2, .04, .018, 0),
       "oboe": (.45, .03, .14, .04, .018, 0), "clarinet": (.55, .04, .16, .05, .018, 0), "trumpet": (.5, .02, .14, .03, .02, 0),
       "horn": (.55, .05, .2, .05, .02, 0), "sax": (.55, .03, .14, .03, .025, 0), "vibes": (.75, .002, .9, 0, .010, .02),
       "bowed": (.5, .2, .8, .3, .02, 0), "psaltery": (.36, .08, .4, .1, .02, 0), "harp": (.95, .002, .9, 0, .010, .03), "organ": (.42, .03, .1, .05, .012, 0)}

R = lambda x: x                                            # (beat, beats, notes, velocity)
REC = [
 ("CELESTE", 88, 11, [("knight", [(0, 2.6, [47, 54, 61, 62], .7), (2.5, 1.4, [54, 59, 62], .45), (4, 2.4, [46, 52, 58, 61], .7), (6.5, 1.4, [52, 58, 64], .45)]),
   ("glock", [(.5, 1, [78], .8), (1, 1, [74], .7), (1.5, 1, [73], .7), (3, 1, [71], .8), (4.5, 1, [76], .8), (5, 1, [73], .7), (6, 1.5, [70], .8), (7.5, .5, [66], .5)]),
   ("violas", [(0, 3.9, [54, 62], .5), (4, 3.9, [52, 61], .5)])]),
 ("GIALLO", 96, 2, [("harpsi", [(i * .5, .55, [n], .85 if i % 4 == 0 else .6) for i, n in enumerate([62, 65, 69, 74, 61, 65, 69, 73, 60, 65, 69, 72, 59, 62, 68, 71])]),
   ("violins", [(0, 3.8, [77], .5), (4, 1.9, [76], .55), (6, 1.9, [74], .5)]), ("celli", [(0, 1.9, [50], .5), (2, 1.9, [49], .5), (4, 1.9, [48], .5), (6, 1.9, [47], .55)])]),
 ("GALLOWS", 92, 7, [("upright", [(0, .6, [55, 58, 62, 67], .95), (.75, .5, [55, 58, 62], .6), (1.5, 1.6, [66], .6), (2.5, 1.2, [54, 60, 63, 66], .9), (4, .6, [55, 58, 62, 67], .95), (4.75, .5, [55, 58, 62], .6), (5.5, .5, [70], .6), (6, .5, [69], .6), (6.5, 1.4, [56, 62, 65, 68], .9)]),
   ("pizz", [(0, .5, [55], .6), (2.5, .5, [54], .6), (4, .5, [55], .6), (6.5, .5, [56], .6)]), ("trem", [(2.4, 1.5, [78], .3), (6.4, 1.5, [77], .35)])]),
 ("WIDOW", 84, 0, [("violas", [(0, 3.8, [48, 55, 63], .7), (4, 1.9, [53, 56, 62], .7), (6, 1.9, [55, 59, 65], .65)]), ("celli", [(0, 3.8, [48], .5), (4, 1.9, [53], .5), (6, 1.9, [50], .5)]),
   ("violin", [(0, 1.4, [79], .7), (1.5, .45, [80], .6), (2, 1.8, [79], .65), (4, .9, [77], .7), (5, .9, [75], .6), (6, 1.9, [74], .7)]), ("harp", [(0, 2, [60, 67, 72], .5), (4, 2, [60, 65, 68], .5), (6, 2, [59, 62, 67], .4)])]),
 ("FOG", 90, 4, [("vibes", [(0, 3, [55, 59, 62, 66], .7), (2.5, 1.5, [59, 64], .4), (4, 3, [54, 57, 60, 64], .7), (6.5, 1.5, [57, 63], .4)]),
   ("flute", [(.5, .5, [71], .6), (1, 1.4, [74], .8), (2.5, .45, [73], .6), (3, .9, [71], .7), (4.5, .5, [69], .6), (5, 1.4, [72], .8), (6.5, .45, [71], .6), (7, .9, [66], .7)]), ("violas", [(0, 3.9, [52, 59], .4), (4, 3.9, [54, 60], .4)])]),
 ("CHAPEL", 80, 9, [("organ", [(0, 1.95, [57, 60, 64, 69], .7), (2, 1.95, [56, 59, 65, 68], .7), (4, 1.95, [55, 58, 64, 67], .7), (6, 1.9, [54, 57, 60, 66], .7)]),
   ("horn", [(0, 1.8, [57], .5), (2, 1.8, [56], .5), (4, 1.8, [55], .5), (6, 1.8, [54], .5)]), ("glock", [(1, 1, [76], .5), (3, 1, [77], .5), (5, 1, [76], .5), (7, 1, [72], .5)])]),
 ("NOIR", 92, 5, [("knight", [(0, 1.8, [53, 60, 63, 67], .6), (1.75, 1, [56, 63], .4), (4, 1.8, [53, 58, 61, 64], .6), (5.75, 1, [55, 61], .4)]),
   ("trumpet", [(0, 1.3, [72], .8), (1.5, .4, [75], .6), (2, 1.6, [74], .75), (4, .7, [73], .8), (4.75, .4, [72], .6), (5.25, .4, [70], .6), (5.75, 1.9, [67], .8)]), ("celli", [(0, 3.8, [53, 60], .4), (4, 3.8, [52, 58], .4)])]),
 ("HARP", 94, 1, [("harp", [(i * .5, 1.6, [n], .8 if i % 8 == 0 else .55) for i, n in enumerate([49, 56, 61, 64, 68, 75, 73, 68, 48, 54, 60, 63, 69, 72, 66, 63])]),
   ("bowed", [(0, 3.9, [76], .5), (4, 3.9, [75], .5)]), ("violas", [(0, 3.9, [56, 64], .35), (4, 3.9, [54, 63], .35)])]),
 ("GLASS", 86, 6, [("psaltery", [(0, 1.4, [78], .7), (1.5, .5, [81], .6), (2, 1.8, [80], .7), (4, 1.4, [79], .7), (5.5, .5, [78], .6), (6, 1.8, [73], .7)]),
   ("celli", [(0, 3.9, [54, 61], .6), (4, 3.9, [55, 61], .6)]), ("upright", [(0, 3, [57, 61, 66], .5), (4, 3, [58, 61, 67], .5), (3, 1, [85], .3), (7, 1, [85], .3)])]),
 ("REEDS", 94, 3, [("clarinet", [(0, .7, [63], .8), (.75, .22, [66], .6), (1, .9, [65], .7), (2, .45, [63], .7), (2.5, 1.3, [62], .75), (4, .7, [63], .8), (4.75, .22, [66], .6), (5, .9, [68], .7), (6, 1.8, [69], .75)]),
   ("oboe", [(0, 1.9, [70], .4), (2.5, 1.3, [68], .45), (4, 1.9, [70], .4), (6, 1.8, [72], .45)]), ("pizz", [(i, .5, [n], .8) for i, n in enumerate([51, 58, 50, 56, 51, 58, 54, 57])]), ("violas", [(0, 3.9, [51, 58], .35), (4, 3.9, [51, 57], .35)])]),
 ("SAX", 86, 10, [("sax", [(0, .4, [65], .6), (.5, 1.3, [68], .8), (2, .4, [65], .6), (2.5, 1.3, [61], .8), (4, .4, [63], .6), (4.5, 1.3, [66], .8), (6, .4, [64], .7), (6.5, 1.3, [60], .8)]),
   ("vibes", [(0, 3, [58, 61, 65, 72], .6), (4, 3, [57, 60, 63, 66], .6), (2.75, 1, [61, 68], .35), (6.75, 1, [60, 66], .35)]), ("violins", [(0, 3.9, [73], .35), (4, 3.9, [72], .35)])]),
 ("TREMOR", 90, 8, [("trem", [(0, 3.9, [56, 63], .6), (4, 3.9, [57, 63], .65), (0, 3.9, [71], .4), (4, 3.9, [72], .45)]),
   ("knight", [(0, 1, [68, 80], .8), (1.5, .8, [79], .6), (2.5, 1.2, [75], .7), (4, 1, [69, 81], .8), (5.5, .8, [80], .6), (6.5, 1.2, [75], .7)]), ("celli", [(0, 3.8, [56], .5), (4, 3.8, [57], .5)])]),
]
LEADS = [("FLUTE", "fluteexp", 72, .03, .04), ("TRUMPET", "trumpet", 70, .015, .03), ("VIOLIN", "violin", 72, .05, .15), ("CELESTE", "glock", 79, .002, 0)]

def ir():                                                  # a small dark hall: a few walls, then a tail that dulls
    n = int(1.9 * SR); t = np.arange(n) / SR; h = np.zeros(n)
    for d, g in ((.011, .5), (.017, -.42), (.023, .36), (.031, .3), (.043, -.25), (.059, .2)): h[int(d * SR)] += g
    for lo, hi, rt in ((120, 500, 1.7), (500, 1800, 1.35), (1800, 6000, .7)):
        h += sosfilt(butter(2, [lo, hi], "band", fs=SR, output="sos"), rng.normal(size=n)) * np.exp(-6.9 * t / rt) * .055 * np.minimum(1, t / .02)
    return h
H = ir()
def tape(x, bpm):                                          # wow that returns in a loop, a round top, the old top end
    n = len(x); t = np.arange(n)
    w = 2 * np.pi * t / n
    x = np.interp((t + 9 * np.sin(2 * w) + 1.6 * np.sin(23 * w)) % n, np.arange(n + 1), np.append(x, x[0]))
    x = x / (np.sqrt(np.mean(x ** 2)) + 1e-9) * .2
    x = np.tanh(1.5 * x + .06) - np.tanh(.06)
    xx = np.concatenate([x, x])
    xx = sosfilt(butter(3, 135, "high", fs=SR, output="sos"), xx)          # no bass: that is yours to add
    xx = sosfilt(butter(2, 7800, fs=SR, output="sos"), xx)
    return xx[n:]
def master(x):
    env = np.sqrt(np.maximum(sosfilt(butter(1, 5, fs=SR, output="sos"), np.concatenate([x, x]) ** 2), 1e-9))[len(x):]
    x = x * (env / env.max() + .12) ** -.28                                # a little glue
    return x / np.abs(x).max() * .93
def record(bpm, parts):
    beat = 60 / bpm; n = int(round(beat * 8 * OUT / 16)) * 16 * 2          # whole slices at OUT
    dry = np.zeros(3 * n)
    for inst, ev in parts:
        g, att, rel, skip, loose, strum = HOW[inst]
        for b, d, ns, v in ev:
            t0 = b * beat + (rng.normal() * loose if b else abs(rng.normal()) * .004)
            for k, m in enumerate(ns):
                y = note(inst, m, d * beat, v * (1 - .05 * k), att, rel, skip) * g / max(1, len(ns)) ** .5
                for turn in (0, 1):                                        # twice round: the tails run into the start
                    p = max(0, int((t0 + strum * k) * SR)) + turn * n
                    e = min(len(dry), p + len(y)); dry[p:e] += y[: e - p]
    wet = fftconvolve(dry, H)[: len(dry)]
    x = (dry + .55 * wet)[n: 2 * n]
    return master(tape(x, bpm))

ORD = 10
FINE = {"GIALLO", "WIDOW", "NOIR", "GLASS", "TRUMPET", "CELESTE."}      # the bright ones: 4 bits a sample, the others 3
def lpc(x, lam):                                           # Q12, by the covariance method, as if noise lay lam under the sound
    A = np.stack([x[ORD - 1 - k: len(x) - 1 - k] for k in range(ORD)], 1).astype(float); y = x[ORD:].astype(float)
    G = A.T @ A
    while 1:
        c = np.linalg.solve(G + np.eye(ORD) * (np.trace(G) / ORD * lam + 1), A.T @ y)
        if np.abs(c).max() < 7.99: break
        lam *= 3
    c = np.round(c * 4096).astype(int)
    return c, float(np.sqrt(np.mean((y - A @ (c / 4096)) ** 2) + lam * np.mean(x.astype(float) ** 2) * np.sum((c / 4096) ** 2)))
def pack(x, BITS):                                               # every block with every candidate at once, in a closed loop; the best stays
    x = np.concatenate([x, np.zeros((-len(x)) % BLK)]); x = np.round(x * 32767).astype(np.int64)
    X = x.reshape(-1, BLK); lim = 1 << BITS - 1; C, D = [], []
    for blk in X:
        cs, ds = [], []
        for lam in (1e-7, 1e-6, 1e-5, 1e-4, 1e-3):
            c, r = lpc(blk, lam)
            for g in (.35, .5, .7, 1, 1.5, 2.3, 3.6, 6): cs.append(c); ds.append(max(1, min(65535, int(r * g * 8 / (1 << BITS) + .5))))
        C.append(cs); D.append(ds)
    C, D = np.array(C, np.int64), np.array(D, np.int64); nb, nc = D.shape
    out = np.zeros((nb, nc, BLK), np.int64); q = np.zeros((nb, nc, BLK), np.int64); out[:, :, :ORD] = X[:, None, :ORD]
    for i in range(ORD, BLK):
        p = (C * out[:, :, i - ORD:i][:, :, ::-1]).sum(2) + 2048 >> 12
        k = np.clip((X[:, None, i] - p) // D, -lim, lim - 1)       # levels at (k + 1/2) steps
        q[:, :, i] = k; out[:, :, i] = np.clip(p + ((2 * k + 1) * D >> 1), -32768, 32767)
    err = ((out - X[:, None, :]) ** 2).sum(2); j = err.argmin(1); data = bytearray()
    for b in range(nb):
        w = np.concatenate([[D[b, j[b]]], C[b, j[b]] & 0xFFFF, X[b, :ORD] & 0xFFFF]).astype("<u2").tobytes(); v = 0
        for i, k in enumerate(q[b, j[b], ORD:]): v |= (int(k) & (1 << BITS) - 1) << i * BITS
        d = w + v.to_bytes(((BLK - ORD) * BITS + 7) // 8, "little"); data += d + bytes(-len(d) % 4)
    e = err[np.arange(nb), j]; worst = 10 * np.log10((e.max() / BLK + 1) / 32768 ** 2)
    return data, 10 * np.log10(np.sum(x.astype(float) ** 2) / (e.sum() + 1)), out[np.arange(nb), j].reshape(-1) / 32768, worst

def job(k):
    global rng
    if k < len(REC):
        name, bpm, root, parts = REC[k]; rng = np.random.default_rng(100 + k)
        x = resample_poly(record(bpm, parts), 1, 2); x = x / np.abs(x).max() * .95
        pcs = []
        for b in range(8):                                 # the pitch classes that sound in each beat
            m = 0
            for inst, ev in parts:
                for t, d, ns, v in ev:
                    if t < b + 1 and t + d > b + .1 and v >= .35:
                        for q in ns: m |= 1 << q % 12
            pcs.append(m)
        n = len(x) // 16; en = [float(np.sqrt(np.mean(x[i * n:i * n + n // 2] ** 2))) for i in range(16)]
        rise = [en[i] - .6 * float(np.sqrt(np.mean(x[(i * n - n // 2) % len(x):][: n // 2] ** 2))) for i in range(16)]
        stab = [int(i) for i in np.argsort(rise)[::-1][:4]]
        meta = (name, bpm, root, pcs, stab, len(x))
    else:
        name, inst, m, att, skip = LEADS[k - len(REC)]
        y = note(inst, m, 1.0, .9, att, .18, skip)[: int(1.36 * SR)]; y[-3000:] *= np.linspace(1, 0, 3000)
        y = sosfilt(butter(2, 9000, fs=SR, output="sos"), y); x = resample_poly(y, 1, 2); x = x / np.abs(x).max() * .95
        meta = (name, m, len(x))
    bits = 4 if meta[0] + ("." if k >= len(REC) else "") in FINE | {"TRUMPET."} else 3
    d, snr, dec, worst = pack(x, bits)
    wavfile.write("%s/%02d-%s.wav" % (sys.argv[3], k + 1, name.lower()), OUT, (dec * 32767).astype(np.int16))
    return meta, bytes(d), (snr, worst), bits
if __name__ == "__main__":
    from multiprocessing import Pool
    with Pool(4) as p: res = p.map(job, range(len(REC) + len(LEADS)), chunksize=1)
    f = open(sys.argv[2], "w"); off = 0; blob = b""; rows = []
    for meta, d, snr, bits in res:
        print("%-8s %5.2f s %6d B  %.1f dB, worst block at %.0f dBFS" % (meta[0], meta[-1] / OUT, len(d), *snr), meta[1:-1]); rows.append((meta, off, bits)); off += len(d); blob += d
    f.write("/* SPDX-License-Identifier: MPL-2.0 */\n/* made by crate/press.py: our own pieces, played by CC0 recordings (VSCO 2 CE, VCSL). Linear prediction at 22050 Hz in blocks\n * of 512 samples: a step, 10 coefficients (Q12), the first 10 samples (16 bits each), then 3 or 4 bits a sample. In decimal: fm1-base looks for\n * hardware addresses in hexadecimal, and sound is none. */\n")
    f.write("#pragma once\n#include <stdint.h>\n#define NREC %d\n#define NINST %d\ntypedef struct { const char *name; uint32_t off, len; uint8_t bits, bpm, root, stab[4]; uint16_t pcs[8]; } rec_t;\n" % (len(REC), len(LEADS)))
    f.write("static const rec_t REC[NREC] = {\n" + "".join('    {"%s", %d, %d, %d, %d, %d, {%s}, {%s}},\n' % (m[0], o, m[5], b, m[1], m[2], ", ".join(map(str, m[4])), ", ".join("0x%03X" % q for q in m[3])) for m, o, b in rows[: len(REC)]) + "};\n")
    f.write("typedef struct { const char *name; uint32_t off, len; uint8_t bits, note; } inst_t;\nstatic const inst_t INST[NINST] = {\n" + "".join('    {"%s", %d, %d, %d, %d},\n' % (m[0], o, m[2], b, m[1]) for m, o, b in rows[len(REC):]) + "};\n")
    w = np.frombuffer(blob, "<u4"); f.write("static const uint32_t CRATE[%d] = {\n" % len(w))
    for i in range(0, len(w), 12): f.write(",".join("%d" % v for v in w[i:i + 12]) + ",\n")
    f.write("};\n"); print("total", len(blob))
