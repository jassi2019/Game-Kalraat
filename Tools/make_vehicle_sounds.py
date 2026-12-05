"""Gaadiyon ki awaaz (khud banayi, koi copyright nahi): bike engine loop, bail-gaadi (lakdi ki charmarahat + ghungroo + khur).
Loop seamless hain; Unreal mein raftaar ke saath pitch badhti hai. -> Saved/Audio/A_Bike_Engine.wav, A_Cart_Loop.wav
"""
import os, wave, numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); OUT = os.path.join(ROOT, "Saved", "Audio"); os.makedirs(OUT, exist_ok=True)
SR = 44100; rng = np.random.default_rng(9)
def save(name, x, g=0.8):
    x = x / (np.abs(x).max() + 1e-9) * g
    with wave.open(os.path.join(OUT, name + ".wav"), "wb") as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x * 32767).astype("<i2").tobytes())
    print(name, round(len(x) / SR, 2), "s")
def bp(x, lo, hi):
    f = np.fft.rfftfreq(len(x), 1 / SR); f = np.maximum(f, 1); return np.fft.irfft(np.fft.rfft(x) * (1 / (1 + (lo / f) ** 4)) * (1 / (1 + (f / hi) ** 4)), len(x))
# --- bike: 2-stroke jaisi thak-thak. Firing ~ 28 Hz idle; loop length = poore cycles taaki jod na sune ---
F0 = 28.0; S = 3.0; n = int(S * SR); t = np.arange(n) / SR
ph = (t * F0) % 1.0
pulse = np.exp(-ph * 9.0) * (1 + 0.15 * np.sin(2 * np.pi * 3 * t / S))                       # har firing par jhatka
noise = rng.normal(size=n)
x = bp(pulse * (0.6 + 0.4 * noise), 40, 1800) * 1.0 + 0.35 * bp(np.sin(2 * np.pi * F0 * 2 * t) * pulse, 50, 600) + 0.08 * bp(noise, 1500, 6000) * (0.5 + 0.5 * pulse)
save("A_Bike_Engine", x, 0.85)
# --- bail-gaadi: pahiyon ki charmarahat (~1.6 Hz), ghungroo, khur ki tak-tak ---
S = 5.0; n = int(S * SR); t = np.arange(n) / SR; x = np.zeros(n)
for k in range(int(S * 1.6)):                                                                 # charmarahat
    i0 = int((k / 1.6 + rng.uniform(-0.03, 0.03)) * SR) % n; m = int(0.28 * SR); tt = np.arange(m) / SR
    f = 180 + 60 * np.sin(2 * np.pi * 7 * tt); s = np.sign(np.sin(2 * np.pi * np.cumsum(f) / SR)) * np.exp(-tt * 9) * (0.4 + 0.6 * rng.random(m))
    s = bp(np.concatenate([s, np.zeros(2048)]), 150, 2500)[:m]; e = min(m, n - i0); x[i0:i0 + e] += 0.5 * s[:e]
for k in range(int(S * 2.4)):                                                                 # ghungroo (har kadam)
    i0 = int((k / 2.4 + rng.uniform(-0.04, 0.04)) * SR) % n; m = int(0.35 * SR); tt = np.arange(m) / SR
    s = sum(np.sin(2 * np.pi * fr * tt + rng.uniform(0, 6)) for fr in (3150, 4420, 5310, 6870)) * np.exp(-tt * 14) * 0.25
    e = min(m, n - i0); x[i0:i0 + e] += s[:e]
for k in range(int(S * 2.4)):                                                                 # khur (mitti par dabi tak)
    i0 = int((k / 2.4 + 0.2) * SR) % n; m = int(0.09 * SR); tt = np.arange(m) / SR
    s = bp(np.concatenate([rng.normal(size=m) * np.exp(-tt * 45), np.zeros(2048)]), 60, 700)[:m]; e = min(m, n - i0); x[i0:i0 + e] += 0.8 * s[:e]
save("A_Cart_Loop", x, 0.75)
