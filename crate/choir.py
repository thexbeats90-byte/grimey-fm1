# SPDX-License-Identifier: MPL-2.0
"""Adds the voices of MuseScore_General (SOUNDS.md; MIT) to the bank. choir.py FONT.sf2 BANK.pkl OUT.pkl"""
import sys, re, struct, pickle, numpy as np
from scipy.signal import resample_poly
b = open(sys.argv[1], "rb").read(); i = b.index(b"shdr", len(b) // 2); n = struct.unpack("<I", b[i + 4:i + 8])[0] // 46; d = b.index(b"smpl") + 8
B = pickle.load(open(sys.argv[2], "rb")); H = {}
for k in range(n):
    q = b[i + 8 + k * 46:]; nm = q[:20].split(b"\0")[0].decode("latin1"); a, e, ls, le, sr, key = struct.unpack("<IIIIIB", q[20:41])
    m = re.match(r"(Ahh Choir|Ohh Voices|Solo Vox) ([A-G]#?)(\d)(-[LR])?$", nm)
    if m: H.setdefault((m[1], key), []).append((np.frombuffer(b[d + 2 * a:d + 2 * e], "<i2").astype("f4") / 32768, ls - a, le - a, sr))
for name, out in (("Ahh Choir", "ahh"), ("Ohh Voices", "ooh"), ("Solo Vox", "vox")):
    L = []
    for (nm, key), xs in sorted(H.items()):
        if nm != name: continue
        x, ls, le, sr = xs[0]; k = min(len(z[0]) for z in xs); x = np.mean([z[0][:k] for z in xs], 0)
        while len(x) < 5 * sr:                             # held: its loop, crossfaded
            f = min(1200, (le - ls) // 3); x = x[:le].copy(); c = x[ls:le].copy(); w = np.linspace(0, 1, f); x[-f:] = x[-f:] * (1 - w) + x[ls - f:ls] * w if ls > f else x[-f:]; x = np.append(x, c); le = len(x)
        L.append([float(key), key, resample_poly(x, 44100, sr).astype("f4") if sr != 44100 else x.astype("f4"), "%s %d" % (name, key)])
    B[out] = L; print(out, [(l[1], round(len(l[2]) / 44100, 1)) for l in L])
pickle.dump(B, open(sys.argv[3], "wb"))
