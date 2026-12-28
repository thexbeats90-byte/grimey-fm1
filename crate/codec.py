# SPDX-License-Identifier: MPL-2.0
"""The crate's codec: a lapped transform (MDCT, 512 lines) that goes round with the record, steps set by what the ear
masks, and a range coder with fixed tables. Every frame stands alone: a record can be read from anywhere, or backwards."""
import numpy as np
SR, N = 22050, 512
def _bands():
    e = [0]
    while e[-1] < N: e.append(min(N, max(e[-1] + 8, int(e[-1] * 1.22))))
    if e[-1] - e[-2] < 24: del e[-2]
    return e
BAND = _bands(); NB = len(BAND) - 1
_n = np.arange(2 * N); W = np.sin(np.pi / 2 * np.sin(np.pi * (_n + .5) / (2 * N)) ** 2)
C = np.sqrt(2 / N) * np.cos(np.pi / N * (_n[:, None] + .5 + N / 2) * (np.arange(N)[None] + .5))
def _bark(f): return 13 * np.arctan(.00076 * f) + 3.5 * np.arctan((f / 7500) ** 2)
_c = _bark(np.array([(BAND[i] + BAND[i + 1]) / 2 * SR / 2 / N for i in range(NB)])); _d = _c[None] - _c[:, None]
SPREAD = 10 ** np.where(_d > 0, -1.2 * _d, 2.5 * _d); WIDE = np.diff(BAND)
FLOOR = (32768 * 10 ** (-84 / 20)) ** 2                    # noise a line below which nobody hears it
def frames(x):                                             # frame i: samples (i-1)N .. (i+1)N, round the loop
    y = np.concatenate([x[-N:], x]); return np.stack([y[i:i + 2 * N] for i in range(0, len(x), N)])
def analyse(x):
    f = frames(x); X = (f * W) @ C
    e = np.array([(X[:, BAND[i]:BAND[i + 1]] ** 2).sum(1) for i in range(NB)]).T + 1e-3
    m = e @ SPREAD * 10 ** -1.6 / WIDE
    s = (f.reshape(len(f), 16, -1) ** 2).mean(2) + 30.0     # an attack in the frame: what comes before it masks nothing
    before = np.minimum.accumulate(s, 1); jump = (before[:, :-1] / np.maximum.accumulate(s[:, ::-1], 1)[:, ::-1][:, 1:]).min(1)
    return X, m * np.clip(jump * 30, .02, 1)[:, None] ** .6
def steps(m, nm):                                          # the step of each band in quarters of an octave, never far from its neighbour
    q = np.clip(np.round(2 * np.log2(12 * np.maximum(m * nm, FLOOR))), 0, 63).astype(int)
    for i in range(1, NB): q[:, i] = np.clip(q[:, i], q[:, i - 1] - 15, q[:, i - 1] + 15)
    return q
def quant(X, q):
    st = 2 ** (np.repeat(q, WIDE, 1) / 4); return (np.sign(X) * np.floor(np.abs(X) / st + .36)).astype(int), st
CTX = [0, 1, 2, 3, 4, 5, 6, 6, 7, 7, 8, 8, 8, 9, 9, 9, 9, 9, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 11]; NC = 12
def contexts(a):
    p = np.pad(a, ((0, 0), (2, 0))); return np.array(CTX)[np.minimum(2 * p[:, 1:-1] + p[:, :-2], 28)]
def symbols(q, Q):                                         # band steps: 0..30 the change + 15, 31 a silent band
    a = np.abs(Q); z = np.array([a[:, BAND[i]:BAND[i + 1]].max(1) == 0 for i in range(NB)]).T; D = np.zeros_like(q)
    for f in range(len(q)):
        last = 24
        for i in range(NB):
            if z[f, i]: D[f, i] = 31
            else:
                d = q[f, i] - last
                if abs(d) > 15: return None, f, i           # (steps() rules it out but after silent bands)
                D[f, i] = d + 15; last = q[f, i]
    return D, z, contexts(a)
def fix(q, Q, X):                                          # a jump over silent bands: nearer, at the cost of a few bits
    while 1:
        D, z, c = symbols(q, Q)
        if D is not None: return q, Q, D, z, c
        f, i = z, c; last = 24
        for j in range(i):
            if np.abs(Q[f, BAND[j]:BAND[j + 1]]).max(): last = q[f, j]
        q[f, i] = np.clip(q[f, i], last - 15, last + 15); Q[f:f + 1] = quant(X[f:f + 1], q[f:f + 1])[0]
def count(D, z, c, Q):
    a = np.minimum(np.abs(Q), 15); keep = ~np.repeat(z, WIDE, 1)
    hs = np.bincount(D.reshape(-1), minlength=32); hc = np.bincount((c * 16 + a)[keep], minlength=NC * 16).reshape(NC, 16)
    return hs, hc, int((a[keep] > 0).sum()), np.abs(Q)[np.abs(Q) >= 15]
def table(h):                                              # counts to frequencies out of 4096, none zero
    f = np.maximum(1, np.floor(h / max(1, h.sum()) * 4096)).astype(int); f[f.argmax()] += 4096 - f.sum(); return f
def size(cs):                                              # bits, by entropy
    hs = sum(c[0] for c in cs); hc = sum(c[1] for c in cs); H = lambda h: -(h * np.log2(np.maximum(table(h), 1) / 4096)).sum()
    return H(hs) + sum(H(h) for h in hc) + sum(c[2] for c in cs) + sum((2 * np.floor(np.log2(c[3] - 14)) + 1).sum() for c in cs)
class Enc:
    def __init__(s): s.low = 0; s.rng = 0xFFFFFFFF; s.n = 0
    def put(s, cum, f, bits):
        r = s.rng >> bits; s.low += cum * r; s.rng = f * r
        while s.rng < 1 << 24: s.low <<= 8; s.rng <<= 8; s.n += 1
    def done(s):
        for k in range(32, -1, -8):                         # as few bytes as still name the range
            v = (s.low + (1 << k) - 1) >> k << k
            if v < s.low + s.rng: break
        b = v.to_bytes(4 + s.n + 1, "big"); assert b[0] == 0; return b[1:].rstrip(b"\0")
def encode(D, z, c, Q, ts, tc):
    cs = np.concatenate([[0], np.cumsum(ts)]).tolist(); cc = [np.concatenate([[0], np.cumsum(t)]).tolist() for t in tc]; out = []
    D, z, c, Q = D.tolist(), z.tolist(), c.tolist(), Q.tolist()
    for f in range(len(D)):
        e = Enc()
        for i in range(NB):
            d = D[f][i]; e.put(cs[d], cs[d + 1] - cs[d], 12)
            if z[f][i]: continue
            for k in range(BAND[i], BAND[i + 1]):
                q = Q[f][k]; a = -q if q < 0 else q; t = cc[c[f][k]]; m = min(a, 15); e.put(t[m], t[m + 1] - t[m], 12)
                if m == 15:
                    v = a - 14; n = v.bit_length() - 1
                    for _ in range(n): e.put(0, 1, 1)
                    for j in range(n, -1, -1): e.put(v >> j & 1, 1, 1)
                if a: e.put(q < 0, 1, 1)
        out.append(e.done())
    return out
def decode(Q, st):                                         # as the FM-1 will
    y = np.round(((Q * st) @ C.T) * W); F = len(y); o = np.stack([y[b, N:] + y[(b + 1) % F, :N] for b in range(F)])
    return np.clip(o.reshape(-1), -32768, 32767)
def nmr(x, y, nm=1.0):                                     # noise against the mask, dB: the mean and the worst twentieth
    X = (frames(x) * W) @ C; E = (frames(y - x) * W) @ C; m = np.maximum(analyse(x)[1], FLOOR)
    r = 10 * np.log10(np.array([(E[:, BAND[i]:BAND[i + 1]] ** 2).mean(1) for i in range(NB)]).T / m + 1e-9); return r.mean(), np.percentile(r, 95)
