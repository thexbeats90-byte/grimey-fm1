# SPDX-License-Identifier: MPL-2.0
"""The recorded instruments (VSCO 2 CE and VCSL, both CC0), each note's pitch measured, not taken from its file name."""
import re, sys, glob, os, numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly
SR = 44100
A, B = "VSCO-2-CE-dl/", "VCSL-dl/"
Z = B + "Chordophones/Zithers/"
FOLD = {
    "violins": A + "Strings/Violin Section/susVib", "trem": A + "Strings/Violin Section/Trem", "violas": A + "Strings/Viola Section/susvib",
    "celli": A + "Strings/Cello Section/susvib", "pizz": A + "Strings/Cello Section/pizzT", "violin": A + "Strings/Solo Violin/Arco Vib",
    "flute": A + "Woodwinds/Flute/susvib", "fluteexp": A + "Woodwinds/Flute/expvib", "oboe": A + "Woodwinds/Oboe/Vib",
    "clarinet": A + "Woodwinds/Clarinet/susLong", "trumpet": A + "Brass/Trumpet/harmonM-sus", "horn": A + "Brass/F Horn/sus",
    "upright": A + "Keys/Upright Nr1", "knight": Z + "Upright Piano, Knight/Sustains", "harpsi": Z + "Harpsichord, French/Sustains",
    "psaltery": Z + "Psaltery, Bowed and Plucked/LongBow", "vibes": B + "Idiophones/Struck Idiophones/Vibraphone/Soft Mallets",
    "bowed": B + "Idiophones/Struck Idiophones/Vibraphone/Bowed", "glock": B + "Idiophones/Struck Idiophones/Glockenspiel",
    "harp": B + "Chordophones/Composite Chordophones/Concert Harp", "organ": B + "Aerophones/Edge-blown Aerophones/Pipe Organ/Quiet",
    "sax": B + "Aerophones/Reed Aerophones/Tenor Saxophone/Vibrato", "fmpiano": B + "Electrophones/TX81Z/FM Piano"}
NN = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
def load(p):
    sr, x = wavfile.read(p)
    if x.dtype.kind == "i": x = x / float(np.iinfo(x.dtype).max)
    x = np.asarray(x, float)
    if x.ndim > 1: x = x.mean(1)
    if sr != SR: x = resample_poly(x, SR // np.gcd(SR, sr), sr // np.gcd(SR, sr))
    pk = np.abs(x).max()
    on = np.argmax(np.abs(x) > pk * 0.02)
    x = x[max(0, on - 220):]
    x[:100] *= np.linspace(0, 1, 100)
    return x
def pitch(x, pc):
    """the MIDI pitch near pitch class pc that explains the sound best: harmonic comb on a long spectrum"""
    n = min(len(x) - 2000, 3 * SR)
    s = x[2000:2000 + n] if n > 8000 else x
    N = 1 << 18
    X = np.abs(np.fft.rfft(s * np.hanning(len(s)), N))
    def at(f, w=0.012):
        a, b = int(f * (1 - w) * N / SR), int(f * (1 + w) * N / SR) + 2
        return (X[a:b].max(), a + X[a:b].argmax()) if b < len(X) else (0.0, a)
    best = None
    for m in range(24 + pc, 109, 12):
        f = 440 * 2 ** ((m - 69) / 12)
        if f > 4500: break
        h = [at(f * k)[0] for k in range(1, 9)]
        odd = [at(f * (k + .5), .006)[0] for k in range(0, 6)]
        sc = sum(np.sqrt(h)) - sum(np.sqrt(odd)) * 0.8 + (np.sqrt(h[0]) * 1.5)
        if best is None or sc > best[0]: best = (sc, m, f)
    _, m, f = best
    cs = []
    for k in (1, 2, 3):
        a, i = at(f * k, 0.03)
        cs.append((a, 1200 * np.log2(i * SR / N / (f * k))))
    a, c = max(cs)
    return m + c / 100
def names(folder):
    for p in sorted(glob.glob(folder + "/*.wav")):
        g = re.findall(r"_([A-G])(#?)(-?\d)(?=[_.])", p)
        if g: yield p, NN[g[-1][0]] + (g[-1][1] == "#"), int(g[-1][2])
def bank(root):
    out = {}
    for k, d in FOLD.items():
        L = []
        for p, pc, o in names(root + "/" + d):
            x = load(p)
            L.append([pitch(x, pc), pc + 12 * o, x, os.path.basename(p)])
        off = [round((l[0] - l[1]) / 12) for l in L]              # one octave offset for the whole folder
        o = max(set(off), key=off.count)
        for l, q in zip(L, off): l[0] += 12 * (o - q)
        out[k] = sorted(L, key=lambda l: l[0])
    return out
if __name__ == "__main__":
    import pickle
    b = bank(sys.argv[1])
    pickle.dump(b, open(sys.argv[2], "wb"))
    for k, L in b.items():
        print("%-9s %2d notes %5.1f..%5.1f  cents %s  len %.1f..%.1f s" % (k, len(L), L[0][0], L[-1][0],
            " ".join("%+d" % round(100 * (l[0] - round(l[0]))) for l in L), min(len(l[2]) for l in L) / SR, max(len(l[2]) for l in L) / SR))
