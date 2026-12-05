"""Mahaul ki awaazein khud banata hai (kisi ki copyright nahi): jharna, nadi, samundar, jungle, gaon.
Sab seamless loop hain (frequency-domain mein bana shor apne aap gol ghoomta hai). -> Saved/Audio/*.wav
"""
import os, wave, numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); OUT = os.path.join(ROOT, "Saved", "Audio"); os.makedirs(OUT, exist_ok=True)
SR = 44100; rng = np.random.default_rng(3)
def noise(sec, shape):
    """shape(f) -> har frequency ki taaqat. Loopable shor."""
    n = int(sec * SR); f = np.fft.rfftfreq(n, 1 / SR); spec = (rng.normal(size=f.size) + 1j * rng.normal(size=f.size)) * shape(np.maximum(f, 1.0)); spec[0] = 0
    x = np.fft.irfft(spec, n); return x / (np.abs(x).max() + 1e-9)
def band(lo, hi, tilt=0.0): return lambda f: (1 / (1 + (lo / f) ** 4)) * (1 / (1 + (f / hi) ** 4)) * f ** tilt
def lfo(sec, comps):
    """dheere-dheere badalta envelope, loop ke hisaab se poore chakkar."""
    t = np.arange(int(sec * SR)) / SR; e = np.zeros_like(t)
    for cycles, amp in comps: e += amp * np.sin(2 * np.pi * cycles * t / sec + rng.uniform(0, 6.28))
    return e
def save(name, x, gain=0.8):
    x = x / (np.abs(x).max() + 1e-9) * gain
    with wave.open(os.path.join(OUT, name + ".wav"), "wb") as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x * 32767).astype("<i2").tobytes())
    print(name, round(len(x) / SR, 1), "s")
def chirp(t0, dur, f0, f1, sec, vib=0.0, amp=1.0, harm=0.0):
    n = int(sec * SR); out = np.zeros(n); i0 = int(t0 * SR); m = int(dur * SR); t = np.arange(m) / SR
    f = f0 + (f1 - f0) * (t / dur) + vib * np.sin(2 * np.pi * 28 * t); ph = 2 * np.pi * np.cumsum(f) / SR
    s = (np.sin(ph) + harm * np.sin(2 * ph)) * np.sin(np.pi * t / dur) ** 2 * amp; out[i0:i0 + m] = s[:max(0, min(m, n - i0))]; return out
# 1) Jharna: bhaari, lagatar garaj + upar ki sarsarahat
S = 14; x = noise(S, band(90, 5500, -0.35)) * (1 + 0.10 * lfo(S, [(3, 1), (7, 0.6)])) + 0.5 * noise(S, band(40, 260, -0.2)); save("A_Jharna", x, 0.9)
# 2) Nadi: halki kalkal
S = 16; x = noise(S, band(350, 3800, -0.2)) * (1 + 0.35 * lfo(S, [(5, 1), (11, 0.7), (23, 0.4)])) + 0.6 * noise(S, band(900, 6000, 0)) * np.clip(lfo(S, [(13, 1), (29, 0.8)]), 0, None); save("A_Nadi", x, 0.7)
# 3) Samundar: lehren aati-jati (har ~7 s)
S = 28; sw = np.clip(0.5 + 0.5 * np.sin(2 * np.pi * 4 * np.arange(S * SR) / (S * SR)) + 0.25 * lfo(S, [(3, 1), (9, 0.5)]), 0.05, None) ** 2.2
x = noise(S, band(80, 1800, -0.5)) * (0.25 + sw) + 0.6 * noise(S, band(1500, 8000, -0.3)) * sw ** 1.5; save("A_Samundar", x, 0.85)
# 4) Jungle (din): halki hawa + patton ki sarsarahat + chidiyan + keede
S = 40; x = 0.35 * noise(S, band(60, 500, -0.6)) * (1 + 0.5 * lfo(S, [(2, 1), (5, 0.6)])) + 0.18 * noise(S, band(2500, 9000, -0.2)) * (0.5 + 0.5 * np.clip(lfo(S, [(3, 1), (7, 0.5)]), -1, 1))
x += 0.035 * noise(S, band(5200, 6800, 0)) * (1 + 0.6 * np.sin(2 * np.pi * 38 * np.arange(S * SR) / SR))
t = 1.0
while t < S - 3:
    kind = rng.integers(0, 4); a = rng.uniform(0.05, 0.16)
    if kind == 0:                                  # do-teen sur wali seeti
        for k in range(rng.integers(2, 5)): x += chirp(t + k * 0.22, 0.16, rng.uniform(2600, 3400), rng.uniform(3600, 4600), S, 0, a)
    elif kind == 1:                                # tez chahchahahat
        for k in range(rng.integers(5, 12)): x += chirp(t + k * 0.09, 0.06, rng.uniform(4200, 5600), rng.uniform(3600, 5000), S, 0, a * 0.8)
    elif kind == 2: x += chirp(t, 0.5, rng.uniform(1500, 1900), rng.uniform(1100, 1400), S, 60, a, 0.4) + chirp(t + 0.6, 0.5, 1700, 1200, S, 60, a * 0.8, 0.4)   # koyal jaisi kook
    else:
        for k in range(3): x += chirp(t + k * 0.35, 0.25, 2200, 2900, S, 120, a * 0.7)
    t += rng.uniform(1.2, 4.5)
save("A_Jungle", x, 0.6)
# 5) Gaon: khuli hawa + door ki chidiya + lakdi ki charmarahat
S = 32; x = 0.5 * noise(S, band(50, 420, -0.7)) * (1 + 0.6 * lfo(S, [(2, 1), (3, 0.7)])) + 0.1 * noise(S, band(1800, 7000, -0.3))
t = 2.0
while t < S - 3:
    if rng.random() < 0.6:
        for k in range(rng.integers(2, 6)): x += chirp(t + k * 0.13, 0.08, rng.uniform(3800, 5200), rng.uniform(3200, 4400), S, 0, 0.05)
    else: x += chirp(t, 0.35, 190, 140, S, 8, 0.10, 0.6)
    t += rng.uniform(2.5, 6.0)
save("A_Gaon", x, 0.5)

# 6) Raat (horror): jheengur, neechi gunj, door ka ullu, karahti hawa
S = 48; t = np.arange(S * SR) / SR
x = 0.30 * noise(S, band(40, 300, -0.8)) * (1 + 0.7 * lfo(S, [(2, 1), (3, 0.6)]))                                   # karahti hawa
x += 0.16 * (np.sin(2 * np.pi * 55 * t) + 0.7 * np.sin(2 * np.pi * 55.6 * t) + 0.4 * np.sin(2 * np.pi * 82.4 * t)) * (0.6 + 0.4 * np.sin(2 * np.pi * 3 * t / S))   # neechi bechain gunj
cr = np.sin(2 * np.pi * 4300 * t) * (np.sin(2 * np.pi * 34 * t) > 0.2) * (np.sin(2 * np.pi * 2.2 * t) > 0.1); x += 0.045 * cr                                   # jheengur 1
cr2 = np.sin(2 * np.pi * 5100 * t) * (np.sin(2 * np.pi * 27 * t) > 0.3) * (np.sin(2 * np.pi * 1.3 * t + 1) > 0.4); x += 0.03 * cr2                              # jheengur 2
for t0 in (9.0, 27.5, 39.0):                                                                                           # ullu: hoo ... hoo-hoo
    for dt, d in ((0, 0.55), (0.95, 0.3), (1.35, 0.5)): x += chirp(t0 + dt, d, 360, 330, S, 4, 0.12, 0.3)
x += chirp(18.0, 2.6, 240, 150, S, 14, 0.05, 0.5)                                                                       # door ki ajeeb karah
save("A_Raat", x, 0.6)
# 7) Daldal: mendhak, bulbule, bhinbhinahat
S = 30; t = np.arange(S * SR) / SR
x = 0.22 * noise(S, band(60, 400, -0.6)) + 0.03 * np.sin(2 * np.pi * 620 * t) * (0.5 + 0.5 * np.sin(2 * np.pi * 180 * t))
tt = 0.8
while tt < S - 2:
    k = rng.integers(0, 3)
    if k == 0:                                         # mendhak ki tarr-tarr
        f = rng.uniform(280, 420)
        for j in range(rng.integers(3, 8)): x += chirp(tt + j * 0.11, 0.07, f, f * 0.85, S, 0, 0.14, 0.8)
    elif k == 1: x += chirp(tt, 0.12, rng.uniform(140, 220), rng.uniform(420, 600), S, 0, 0.10)       # bulbula
    else: x += chirp(tt, 0.5, 130, 105, S, 6, 0.10, 0.9)                                               # gehri gurr
    tt += rng.uniform(0.5, 2.4)
save("A_Daldal", x, 0.6)
