"""Janwaron ki awaazon ke loop banata hai -> Saved/Audio/V_*.wav
Har loop lambi khamoshi + beech-beech mein awaaz hai, taaki janwar lagatar na chillaye. Har prajati ke 2-3 roop (alag samay).
Sher / Bhediya / Kauwa: khud banayi (synth) awaaz. Haathi: Wikimedia Commons ki CC0 recording (Saved/AudioDL/credits.json).
"""
import os, wave, numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); OUT = os.path.join(ROOT, "Saved", "Audio"); SR = 44100; rng = np.random.default_rng(11)
def save(name, x, gain=0.85):
    x = x / (np.abs(x).max() + 1e-9) * gain
    with wave.open(os.path.join(OUT, name + ".wav"), "wb") as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x * 32767).astype("<i2").tobytes())
def bp(x, lo, hi):
    f = np.fft.rfftfreq(len(x), 1 / SR); f = np.maximum(f, 1); return np.fft.irfft(np.fft.rfft(x) * (1 / (1 + (lo / f) ** 4)) * (1 / (1 + (f / hi) ** 4)), len(x))
def env(n, a, r): t = np.arange(n) / n; return np.minimum(t / a, 1) * np.minimum((1 - t) / r, 1)
def roar(dur=2.6):
    n = int(dur * SR); t = np.arange(n) / SR; f0 = 95 - 30 * t / dur + 6 * np.sin(2 * np.pi * 5 * t); ph = 2 * np.pi * np.cumsum(f0) / SR
    src = np.sign(np.sin(ph)) * 0.6 + np.sin(ph) + 0.8 * rng.normal(size=n) * (0.5 + 0.5 * np.sin(ph * 0.5) ** 2)       # khurdura gala
    y = bp(src, 60, 300) * 1.4 + bp(src, 380, 900) + 0.5 * bp(src, 1100, 2400); return y * env(n, 0.12, 0.45) * (1 + 0.25 * np.sin(2 * np.pi * 23 * t))
def howl(dur=4.2):
    n = int(dur * SR); t = np.arange(n) / SR; u = t / dur
    f0 = 330 + 260 * np.minimum(u / 0.25, 1) - 110 * np.clip((u - 0.7) / 0.3, 0, 1) + 7 * np.sin(2 * np.pi * 5.5 * t); ph = 2 * np.pi * np.cumsum(f0) / SR
    y = np.sin(ph) + 0.45 * np.sin(2 * ph) + 0.2 * np.sin(3 * ph) + 0.05 * rng.normal(size=n); return bp(y, 250, 2600) * env(n, 0.15, 0.3)
def caw(dur=0.34):
    n = int(dur * SR); t = np.arange(n) / SR; f0 = 620 - 160 * t / dur; ph = 2 * np.pi * np.cumsum(f0) / SR
    y = np.sign(np.sin(ph)) * (0.6 + 0.4 * np.sign(np.sin(2 * np.pi * 70 * t))) + 0.7 * rng.normal(size=n); return bp(y, 700, 3200) * env(n, 0.08, 0.3)
def timeline(sec, events):
    x = np.zeros(int(sec * SR))
    for t0, s, g in events:
        i = int(t0 * SR); m = min(len(s), len(x) - i); x[i:i + m] += s[:m] * g
    return x
for v in range(3):                                   # Sher: 50-70 s mein 1-2 dahaad
    S = [52, 66, 58][v]; ev = [(rng.uniform(6, S * 0.4), roar(rng.uniform(2.2, 3.0)), 1.0)]
    if v != 1: ev.append((rng.uniform(S * 0.55, S - 6), roar(rng.uniform(1.6, 2.2)), 0.7))
    save(f"V_Sher_{v + 1}", timeline(S, ev))
for v in range(3):                                   # Bhediya: lambi hoo-hoo, kabhi do baar
    S = [48, 61, 55][v]; t0 = rng.uniform(5, S * 0.45); ev = [(t0, howl(rng.uniform(3.6, 4.6)), 1.0)]
    if v != 0: ev.append((t0 + rng.uniform(6, 9), howl(rng.uniform(3.0, 3.8)), 0.8))
    save(f"V_Bhediya_{v + 1}", timeline(S, ev), 0.7)
for v in range(3):                                   # Kauwa: 3-4 kaanv ke jhund, 20-30 s ke antar par
    S = [27, 34, 23][v]; ev = []
    for g in range(2):
        t0 = rng.uniform(2, S / 2 - 4) + g * S / 2
        for k in range(rng.integers(2, 5)): ev.append((t0 + k * rng.uniform(0.42, 0.55), caw(rng.uniform(0.28, 0.38)), rng.uniform(0.7, 1.0)))
    save(f"V_Kauwa_{v + 1}", timeline(S, ev), 0.6)
# Haathi: asli recording (CC0)
try:
    import soundfile as sf
    d, sr = sf.read(os.path.join(ROOT, "Saved", "AudioDL", "Haathi.ogg")); d = d.mean(1) if d.ndim > 1 else d
    d = np.interp(np.arange(int(len(d) * SR / sr)) * sr / SR, np.arange(len(d)), d); print("haathi clip", round(len(d) / SR, 2), "s")
    for v in range(2):
        S = [64, 78][v]; save(f"V_Haathi_{v + 1}", timeline(S, [(rng.uniform(8, S - 12), d, 1.0)]))
except Exception as e: print("Haathi ERR", e)
print(sorted(f for f in os.listdir(OUT) if f.startswith("V_")))
