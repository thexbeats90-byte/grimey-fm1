# SPDX-License-Identifier: MPL-2.0
"""Presses grimey-fm1's records: bars of real recordings (picks.py, SOUNDS.md), looped, without bass, on tape; and a few single
instruments. Writes crate.h (codec.py) and WAVs of what the FM-1 will play.
press.py BANK.pkl RAW_DIR crate.h WAVDIR BYTES     (BANK.pkl: inst.py, then choir.py; BYTES: how big the crate may be)"""
import os, sys, pickle, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import codec as K
from scipy.signal import resample_poly, butter, sosfilt, fftconvolve
from scipy.io import wavfile
SR, OUT = 44100, 22050
bank = pickle.load(open(sys.argv[1], "rb"))
rng = np.random.default_rng(1973)

def note(inst, m, dur, vel, att=0.004, rel=0.35, skip=0.0, dig=0):    # dig: from a note recorded higher, slowed down to m
    L = bank[{'fuzz': 'jazzgtr'}.get(inst, inst)]
    s = min(L, key=lambda l: abs(l[0] - m - dig) + (0.4 if l[0] < m - 5 else 0))
    x = s[2][int(skip * SR):]
    r = 2 ** ((m - s[0]) / 12)
    n = int(min((dur + rel * 3) * SR, (len(x) - 2) / r))
    y = np.interp(np.arange(n) * r, np.arange(len(x)), x)
    y /= np.sqrt(np.mean(y[: int(0.6 * SR)] ** 2)) + 1e-9
    a = int(att * SR); y[:a] *= np.sin(np.linspace(0, np.pi / 2, a)) ** 2
    d = int(dur * SR)
    if n > d: y[d:] *= np.exp(-np.arange(n - d) / (rel * SR))
    y[-200:] *= np.linspace(1, 0, 200)
    y = amp(inst, y)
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
       "bowed": (.5, .2, .8, .3, .02, 0), "psaltery": (.36, .08, .4, .1, .02, 0), "harp": (.95, .002, .9, 0, .010, .03), "organ": (.42, .03, .1, .05, .012, 0),
       "guitar": (.8, .002, .3, 0, .012, .014), "twang": (.85, .002, .5, 0, .014, .02), "jazzgtr": (.85, .002, .35, 0, .014, .018), "nylon": (.9, .002, .4, 0, .012, .02),
       "fuzz": (.5, .004, .12, 0, .016, 0), "rhodes": (.85, .002, .3, 0, .012, .009), "wurli": (.8, .002, .25, 0, .012, .009), "pianet": (.75, .002, .2, 0, .012, .008),
       "harmonica": (.5, .04, .15, .04, .02, 0), "tubular": (.42, .002, 1.6, 0, .014, 0), "chimes": (.7, .002, .8, 0, .010, 0), "zither": (.6, .002, .6, 0, .014, .02),
       "zithertrem": (.6, .05, .4, .05, .02, 0), "recorder": (.42, .04, .14, .05, .02, 0), "folkharp": (.7, .002, .8, 0, .012, .035), "renorgan": (.42, .04, .12, .05, .012, 0),
       "trombone": (.5, .03, .16, .03, .02, 0), "bassoon": (.5, .03, .14, .04, .02, 0), "vpizz": (.6, .002, .3, 0, .012, 0), "mutehorn": (.5, .02, .16, .03, .018, .004),
       "vtrem": (.5, .12, .3, .1, .02, 0), "marimba": (.9, .002, .5, 0, .012, 0)}
def amp(inst, y):                                          # what the electric ones were played through
    t = np.arange(len(y)) / SR
    if inst == "fuzz":
        y = np.tanh(9 * y / (np.abs(y).max() + 1e-9) + .25) - np.tanh(.25); y = sosfilt(butter(2, [260, 3400], "band", fs=SR, output="sos"), y); return y / (np.sqrt(np.mean(y ** 2)) + 1e-9)
    if inst in ("twang", "guitar"): y = y * (1 - .28 * (1 + np.sin(2 * np.pi * 5.6 * t)))
    if inst in ("rhodes", "wurli"): y = np.tanh(1.1 * y) * (1 - .17 * (1 + np.sin(2 * np.pi * 4.7 * t)))
    return y

from picks import REC
import dig, glob
LEADS = [("FLUTE", "fluteexp", 72, .03, .04), ("TRUMPET", "trumpet", 70, .015, .03), ("VIOLIN", "violin", 72, .05, .15), ("CELESTE", "glock", 79, .002, 0),
         ("GUITAR", "twang", 69, .002, 0), ("RHODES", "rhodes", 71, .002, 0), ("PIANO", "knight", 65, .002, 0), ("HARP", "harp", 67, .002, 0), ("CHOIR", "ahh", 66, .02, .08), ("OOH", "ooh", 66, .02, .05)]

def ir():                                                  # a small dark hall: a few walls, then a tail that dulls
    n = int(1.9 * SR); t = np.arange(n) / SR; h = np.zeros(n)
    for d, g in ((.011, .5), (.017, -.42), (.023, .36), (.031, .3), (.043, -.25), (.059, .2)): h[int(d * SR)] += g
    for lo, hi, rt in ((120, 500, 1.7), (500, 1800, 1.35), (1800, 6000, .7)):
        h += sosfilt(butter(2, [lo, hi], "band", fs=SR, output="sos"), rng.normal(size=n)) * np.exp(-6.9 * t / rt) * .055 * np.minimum(1, t / .02)
    return h
H = ir()
def tape(x, how):                                          # wow that returns in a loop, a round top, the old top end
    n = len(x); t = np.arange(n)
    w = 2 * np.pi * t / n
    x = np.interp((t + 9 * np.sin(2 * w) + 1.6 * np.sin(23 * w)) % n, np.arange(n + 1), np.append(x, x[0]))
    x = x / (np.sqrt(np.mean(x ** 2)) + 1e-9) * .2
    x = np.tanh(how['drive'] * x + .06) - np.tanh(.06)
    xx = np.concatenate([x, x])
    xx = sosfilt(butter(3, how["lo"], "high", fs=SR, output="sos"), xx)          # no bass: that is yours to add
    xx = sosfilt(butter(2, how['hi'], fs=SR, output="sos"), xx)
    return xx[n:]
def master(x):
    env = np.sqrt(np.maximum(sosfilt(butter(1, 5, fs=SR, output="sos"), np.concatenate([x, x]) ** 2), 1e-9))[len(x):]
    x = x * (env / env.max() + .12) ** -.28                                # a little glue
    x = x / np.abs(x).max(); g = min(2.2, .24 / np.sqrt(np.mean(x ** 2))) if np.sqrt(np.mean(x ** 2)) < .24 else 1          # all about as loud: the quiet ones into a soft limiter
    x = x * g; a = np.abs(x); return np.sign(x) * np.where(a < .6, a, .6 + .33 * np.tanh((a - .6) / .33)) if g > 1 else x * .93
def side(x, how, bpm, bars, har):                          # voices behind it, on its own chords, if picks.py asks
    if not how["choir"]: return x
    inst, top, g = how["choir"]; n = len(x); y = np.zeros(2 * n); h = n // len(har)
    for k in range(2 * len(har)):
        ns = sorted(sorted((q + 12 * o for q in har[k % len(har)] for o in range(3, 8)), key=lambda m: abs(m - top))[:3])
        for m in ns:
            v = note(inst, m, h / SR * .96, .8, .09, .25, .05, 2) / 3 ** .5; e = min(len(y), k * h + len(v)); y[k * h:e] += v[: e - k * h]
    y = np.concatenate([y, y]); y = (y + .6 * fftconvolve(y, H)[: len(y)])[2 * n: 3 * n]; return x + y * g * np.sqrt(np.mean(x ** 2) / np.mean(y ** 2))
def record(start, end, bars, how, har, raw):
    x = dig.load(raw).mean(1); x = dig.chop(x, start, end, how["tune"] + 100 * how["slow"]); n = int(round(len(x) / (2 * K.N))) * 2 * K.N
    x = np.interp(np.arange(n) * len(x) / n, np.arange(len(x) + 1), np.append(x, x[0]))          # whole frames
    if how["back"]: x = x[::-1].copy()
    if how["trem"]: x = x * (1 - .3 * (1 - np.cos(2 * np.pi * how["trem"] * np.arange(n) / n)))
    if how["room"]: w = fftconvolve(np.concatenate([x, x]), H)[n:2 * n]; x = x + how["room"] * w * np.sqrt(np.mean(x ** 2) / np.mean(w ** 2))
    x = side(x, how, 0, bars, har); return master(tape(x, how)), 240 * bars * SR / n

def job(k):                                                # a sound, analysed
    global rng
    if k < len(REC):
        name, file, start, end, bars, har, how = REC[k]; rng = np.random.default_rng(100 + sum(map(ord, name))); root = har[0][0]
        x, bpm = record(start, end, bars, how, har, glob.glob(sys.argv[2] + "/" + file + ".*")[0]); bpm = int(round(bpm))
        x = resample_poly(np.concatenate([x, x, x]), 1, 2)[len(x) // 2: len(x)]; x = x / np.abs(x).max() * .95
        pcs = [sum(1 << q for q in set(har[b // 2 % len(har)])) for b in range(8)]       # the harmony of each beat
        n = len(x) // 16; en = [float(np.sqrt(np.mean(x[i * n:i * n + n // 2] ** 2))) for i in range(16)]
        rise = [en[i] - .6 * float(np.sqrt(np.mean(x[(i * n - n // 2) % len(x):][: n // 2] ** 2))) for i in range(16)]
        stab = [int(i) for i in np.argsort(rise)[::-1][:4]]
        pk = np.array([np.sqrt(np.mean(c ** 2)) for c in np.array_split(x, 112)]); wave = np.clip(np.round(pk / pk.max() * 15), 1, 15).astype(int).tolist()
        meta = [name, bpm, root, pcs, stab, wave, len(x), [i // 16 for i in dig.pads(x, OUT)]]
    else:
        name, inst, m, att, skip = LEADS[k - len(REC)]
        y = note(inst, m, 1.0, .9, att, .18, skip)[: int(1.36 * SR) // 1024 * 1024 - 1024]; y[-3000:] *= np.linspace(1, 0, 3000)
        y = sosfilt(butter(2, 9000, fs=SR, output="sos"), y); y = np.append(y, np.zeros(1024 + (-len(y)) % 1024)); x = resample_poly(y, 1, 2); x = x / np.abs(x).max() * .95
        meta = [name, m]
    x = np.round(x * 32767); assert len(x) % K.N == 0
    return meta, x, *K.analyse(x)
def lay(a):                                                # its lines in steps
    X, m, nm = a; q = K.steps(m, nm); Q, _ = K.quant(X, q); return K.fix(q, Q, X)
def finish(a):
    (meta, x, X, m), (q, Q, D, z, c), ts, tc, path = a
    y = K.decode(Q, 2 ** (np.repeat(q, K.WIDE, 1) / 4)); wavfile.write(path, OUT, y.astype(np.int16)); return K.encode(D, z, c, Q, ts, tc), K.nmr(x, y), y
if __name__ == "__main__":
    from multiprocessing import Pool
    want = int(sys.argv[5]); nr = len(REC)
    with Pool(4) as p:
        S = p.map(job, range(nr + len(LEADS)), chunksize=1); lo, hi = -2.0, 2.0
        for _ in range(7):                                 # the same quality for all, as good as fits
            nm = 2 ** ((lo + hi) / 2); Q = p.map(lay, [(s[2], s[3], nm) for s in S], chunksize=1); cs = [K.count(q[2], q[3], q[4], q[1]) for q in Q]
            b = K.size(cs) / 8 + sum(len(s[2]) for s in S) * 2.6
            if b > want: lo = np.log2(nm)
            else: hi = np.log2(nm); best = (nm, Q, cs)
        nm, Q, cs = best; ts = K.table(sum(c[0] for c in cs)); tc = [K.table(sum(c[1] for c in cs)[k]) for k in range(K.NC)]
        R = p.map(finish, [(s, q, ts, tc, "%s/%02d-%s.wav" % (sys.argv[4], i + 1, s[0][0].lower().replace(" ", "-"))) for i, (s, q) in enumerate(zip(S, Q))], chunksize=1)
    blob = b""; idx = []; rows = []
    for (meta, x, _, _), (fr, r, y) in zip(S, R):
        rows.append((meta, len(blob), len(idx), len(x))); o = 0
        for f in fr: idx.append(o); o += len(f)
        assert o < 65536; blob += b"".join(fr)
        print("%-12s %5.2f s %6d B %4.1f kbps  noise %+.0f dB to the mask, worst %+.0f" % (meta[0], len(x) / OUT, o, o * 8 / (len(x) / OUT) / 1000, *r))
    blob += bytes(8 + (-len(blob)) % 4); f = open(sys.argv[3], "w"); J = lambda v: ", ".join(map(str, v))
    f.write("/* SPDX-License-Identifier: MPL-2.0 */\n/* made by crate/press.py: bars of public-domain recordings and a few instruments (crate/SOUNDS.md), at 22050 Hz in the codec of crate/codec.py.\n * In decimal: fm1-base looks for hardware addresses in hexadecimal, and sound is none. */\n")
    f.write("#pragma once\n#include <stdint.h>\n#define NREC %d\n#define NINST %d\n#define FN %d\n#define NBAND %d\n#define NCTX %d\n" % (nr, len(LEADS), K.N, K.NB, K.NC))
    f.write("typedef struct { const char *name; uint32_t off, len; uint16_t idx, nf; uint8_t bpm, root, stab[4]; uint16_t pcs[8], pad[16]; uint8_t wave[56]; } rec_t;   /* pad: where its sixteen chops start, in 16 samples; len: two bars, of which nf frames are kept (a bar that goes round); idx: its frames in FRAME; wave: 112 levels of 4 bits */\n")
    f.write("enum { " + ", ".join("R_" + r[0].replace(" ", "_") for r in REC) + " };\nstatic const rec_t REC[NREC] = {\n")
    for (n, bpm, root, pcs, stab, wv, l, pd), o, i, _ in rows[:nr]: f.write('    {"%s", %d, %d, %d, %d, %d, %d, {%s}, {%s},\n     {%s},\n     {%s}},\n' % (n, o, l, i, _ // K.N, bpm, root, J(stab), J(pcs), J(pd), J(a | b << 4 for a, b in zip(wv[::2], wv[1::2]))))
    f.write("};\ntypedef struct { const char *name; uint32_t off, len; uint16_t idx; uint8_t note; } inst_t;\nstatic const inst_t INST[NINST] = {\n" + "".join('    {"%s", %d, %d, %d, %d},\n' % (m[0], o, l, i, m[1]) for m, o, i, l in rows[nr:]) + "};\n")
    f.write("static const uint16_t BANDS[NBAND + 1] = {%s};\nstatic const uint8_t CTXQ[%d] = {%s};\n" % (J(K.BAND), len(K.CTX), J(K.CTX)))
    f.write("static const uint16_t STEPC[33] = {%s};\nstatic const uint16_t LINEC[NCTX][17] = {\n%s};\n" % (J([0] + np.cumsum(ts).tolist()), "".join("    {%s},\n" % J([0] + np.cumsum(t).tolist()) for t in tc)))
    for n, w, t in (("FRAME", idx, "uint16_t"), ("CRATE", np.frombuffer(blob, "<u4").tolist(), "uint32_t")):
        f.write("static const %s %s[%d] = {\n" % (t, n, len(w)) + "".join(",".join(map(str, w[i:i + 14])) + ",\n" for i in range(0, len(w), 14)) + "};\n")
    ref = np.concatenate([r[2] for r in R]).astype(np.int64); f.write("#define CRATE_SUM %d   /* what the frames add up to, to test the decoder */\n" % np.abs(ref).sum()); f.close(); print("nm %.2f, total %d + %d" % (nm, len(blob), 2 * len(idx)))
