# SPDX-License-Identifier: MPL-2.0
"""Takes the drums, the bass and the voice out of a stretch of a recording: what KUIELab's MDX-Net (github.com/kuielab/mdx-net, MIT) calls "other".
clean.py MODEL.onnx IN OUT.wav FROM TO     seconds; OUT is as long as TO, silent outside the stretch, so that picks.py's times are the recording's.
MODEL: kuielab_a_other.onnx (not part of this repository); it needs onnxruntime."""
import sys, os, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dig
HOP, DF, DT, NF = 1024, 2048, 512, 6144
def other(net, x, over=4):                                 # x: n by 2 at 44100
    w = .5 - .5 * np.cos(2 * np.pi * np.arange(NF) / NF); seg = HOP * (DT - 1); trim = NF // 2; gen = seg - NF; step = gen // over; n = len(x)
    X = np.concatenate([np.zeros((trim + gen, 2)), x, np.zeros((seg + gen, 2))]); Y = np.zeros_like(X); W = np.zeros(len(X)); win = np.hanning(gen + 2)[1:-1]
    for s in range(0, n + gen, step):
        c = np.pad(X[s:s + seg], ((NF // 2, NF // 2), (0, 0)), mode="reflect"); F = np.fft.rfft(np.stack([c[i * HOP:i * HOP + NF] for i in range(DT)]) * w[None, :, None], axis=1)[:, :DF]
        O = net.run(None, {"input": np.stack([F[:, :, 0].real, F[:, :, 0].imag, F[:, :, 1].real, F[:, :, 1].imag]).transpose(0, 2, 1)[None].astype("f4")})[0][0]
        G = np.zeros((DT, NF // 2 + 1, 2), complex); G[:, :DF, 0] = (O[0] + 1j * O[1]).T; G[:, :DF, 1] = (O[2] + 1j * O[3]).T
        t = np.fft.irfft(G, NF, axis=1) * w[None, :, None]; y = np.zeros((seg + NF, 2)); z = np.zeros(seg + NF)
        for i in range(DT): y[i * HOP:i * HOP + NF] += t[i]; z[i * HOP:i * HOP + NF] += w ** 2
        y = (y / np.maximum(z, 1e-6)[:, None])[NF // 2:NF // 2 + seg]; Y[s + trim:s + trim + gen] += y[trim:trim + gen] * win[:, None]; W[s + trim:s + trim + gen] += win
    return (Y / np.maximum(W, 1e-6)[:, None])[trim + gen:trim + gen + n]
if __name__ == "__main__":
    import onnxruntime as ort
    from scipy.io import wavfile
    o = ort.SessionOptions(); o.intra_op_num_threads = 1; a, b = float(sys.argv[4]), float(sys.argv[5])
    x = dig.load(sys.argv[2])[:int(b * dig.SR)]; i = int(max(0, a) * dig.SR); y = np.zeros_like(x); y[i:] = other(ort.InferenceSession(sys.argv[1], o), x[i:]); wavfile.write(sys.argv[3], dig.SR, y.astype("f4"))
