#!/usr/bin/env python3
"""Makes the sample packs from the original recordings.
usage: pack.py <Salamander Samples folder> <VCSL "Grand Piano, Steinway B/Sus" folder> <output folder> [yamaha|steinway]"""
import io, json, os, sys, zipfile
from concurrent.futures import ProcessPoolExecutor
import numpy as np, soundfile as sf
from scipy.signal import stft, istft
SAL, STW, OUT = sys.argv[1:4]
NN = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']
name = lambda k: f'{NN[k % 12]}{k // 12 - 1}'
seconds = lambda k: float(np.interp(k, [21, 48, 72, 96, 108], [13, 11, 8, 4.5, 3]))      # low strings ring longest
level = lambda x, sr: float(np.sqrt((x[:int(sr * .3)] ** 2).mean()))
LAYERS = [3, 7, 10, 12, 13, 14, 16]

def deknock(x, sr, clamp=2.0):
    """The Steinway's hammer knock is noise between the partials that comes before the tone. The partials are as loud later on and
    the knock is not, so each frequency's level from 90 to 220 ms, plus clamp dB, is a ceiling for the first 80 to 120 ms."""
    N, H = 2048, 128; y = np.vstack([np.zeros((N, 2)), x]); o = np.zeros_like(y)
    for c in (0, 1):
        f, t, Z = stft(y[:, c], sr, nperseg=N, noverlap=N - H); M = np.abs(Z); t = t - N / sr; ref = (t > .09) & (t < .22)
        top = np.sqrt((M[:, ref] ** 2).mean(1)) * 10 ** (clamp / 20)
        g = np.minimum(1, top[:, None] / (M + 1e-12)); w = np.clip((.12 - t) / .04, 0, 1)[None, :]
        r = istft(Z * (g * w + 1 - w), sr, nperseg=N, noverlap=N - H)[1][:len(y)]; o[:len(r), c] = r
    return o[N:]

def flac(x, sr, key):
    """16 bits with dither, at full level; the gain that undoes this goes in the list."""
    n = min(len(x), int(seconds(key) * sr)); x = x[:n].copy(); k = min(n // 2, int(.8 * sr))
    x[-k:] *= (.5 + .5 * np.cos(np.pi * np.arange(k) / k))[:, None]
    pk = np.abs(x).max() / .97; r = np.random.default_rng(key); q = np.round(x / pk * 32767 + r.random(x.shape) - r.random(x.shape))
    b = io.BytesIO(); sf.write(b, np.clip(q, -32768, 32767).astype('int16'), sr, format='FLAC', subtype='PCM_16', compression_level=1.0); return b.getvalue(), pk

def start(x, sr, trim, ease=.0008):
    e = np.abs(x).max(1); on = max(0, int(np.argmax(e > e.max() * trim)) - int(.001 * sr)); x = x[on:].copy()
    k = int(ease * sr); x[:k] *= (.5 - .5 * np.cos(np.pi * np.arange(k) / k))[:, None]; return x

def yamaha(key):
    L = {}
    for v in range(1, 17):
        x, sr = sf.read(f'{SAL}/{name(key)}v{v}.flac', always_2d=True); x = start(x, sr, .002); L[v] = (level(x, sr), x if v in LAYERS else None)
    out = []
    for v in LAYERS: b, pk = flac(L[v][1], sr, key); out.append((f'{key}_{v}.flac', b, dict(key=key, layer=v, gain=pk)))
    return out, [L[v][0] for v in range(1, 17)]

def steinway(key):
    out = []
    for v in (2, 3, 4):
        x, sr = sf.read(f'{STW}/JHPiano_Sus_Close_{name(key)}_vl{v}_rr1.wav', always_2d=True); x = start(deknock(start(x[:sr * 15], sr, .0005), sr), sr, 0, .004)
        b, pk = flac(x, sr, key); out.append((f'{key}_{v}.flac', b, dict(key=key, layer=v, gain=pk)))
    return out, None

def pack(which, fn, keys):
    files, levels = [], {}
    with ProcessPoolExecutor() as p, zipfile.ZipFile(f'{OUT}/{which}.piano', 'w', zipfile.ZIP_STORED) as z:
        for key, (out, lv) in zip(keys, p.map(fn, keys)):
            for f, b, info in out: z.writestr(f, b); files.append(dict(file=f, **info))
            if lv: levels[str(key)] = lv
        z.writestr('list.json', json.dumps(dict(files=files, levels=levels)))
    print(which, len(files), 'files', os.path.getsize(f'{OUT}/{which}.piano') >> 20, 'MB')

if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True); what = sys.argv[4:] or ['yamaha', 'steinway']
    if 'yamaha' in what: pack('yamaha', yamaha, range(21, 109, 3))
    if 'steinway' in what: pack('steinway', steinway, [k for k in range(22, 105, 2) if os.path.exists(f'{STW}/JHPiano_Sus_Close_{name(k)}_vl4_rr1.wav')])
