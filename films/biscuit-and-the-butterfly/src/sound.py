"""Sound for Biscuit and the Butterfly: a plucked ukulele-like tune plus cartoon effects on the story cues.
Usage: python3 anim.py events > events.csv ; python3 sound.py events.csv mix.wav"""
import sys, wave
import numpy as np

SR, DUR = 44100, 10.0
n = int(SR * DUR)
mix = np.zeros((n, 2))
rng = np.random.default_rng(7)

def put(sig, t, gain=1.0, pan=0.0):
    i = int(t * SR)
    if i >= n: return
    sig = sig[: n - i] * gain
    mix[i:i + len(sig), 0] += sig * (1 - pan) * .5 ** .5 * 1.2
    mix[i:i + len(sig), 1] += sig * (1 + pan) * .5 ** .5 * 1.2

def pluck(freq, dur=1.2, bright=.5):
    """Karplus-Strong string: a noise burst in a delay line, averaged as it loops."""
    N = int(SR / freq); buf = rng.uniform(-1, 1, N); m = int(SR * dur); out = np.empty(m)
    for i in range(m):
        j = i % N; out[i] = buf[j]
        buf[j] = .996 * (bright * buf[j] + (1 - bright) * .5 * (buf[j] + buf[(j + 1) % N]))
    out -= out.mean()
    return out * np.minimum(1, np.arange(m) / 40) * np.exp(-np.linspace(0, dur, m) * 2.2)

def tone(f0, f1, dur, shape='sine', vib=0.0):
    t = np.linspace(0, dur, int(SR * dur), endpoint=False)
    f = f0 * (f1 / f0) ** (t / dur) * (1 + vib * np.sin(2 * np.pi * 18 * t))
    ph = 2 * np.pi * np.cumsum(f) / SR
    s = np.sin(ph) if shape == 'sine' else np.sign(np.sin(ph)) * .4 + np.sin(ph) * .6
    env = np.minimum(1, t / .01) * np.exp(-t * 3 / dur)
    return s * env

def noise(dur, lo, hi, attack=.005, decay=8.0):
    m = int(SR * dur)
    x = rng.normal(0, 1, m)
    X = np.fft.rfft(x); fr = np.fft.rfftfreq(m, 1 / SR)
    X[(fr < lo) | (fr > hi)] = 0
    y = np.fft.irfft(X, m); y /= np.abs(y).max() + 1e-9
    t = np.arange(m) / SR
    return y * np.minimum(1, t / attack) * np.exp(-t * decay)

def sweep_noise(dur, f0, f1, q=.25, rise=False):
    """Noise through a moving band (crude formant), for inhales and the sneeze."""
    m = int(SR * dur); out = np.zeros(m); blk = 1024
    for s in range(0, m, blk):
        u = s / m; fc = f0 * (f1 / f0) ** u
        x = rng.normal(0, 1, blk * 2); X = np.fft.rfft(x); fr = np.fft.rfftfreq(blk * 2, 1 / SR)
        X *= np.exp(-((fr - fc) / (fc * q)) ** 2)
        y = np.fft.irfft(X, blk * 2)[:blk] * np.hanning(blk * 2)[:blk] * 2
        out[s:s + blk] += y[: m - s]
    out /= np.abs(out).max() + 1e-9
    t = np.arange(m) / SR
    env = (t / dur) ** 1.5 if rise else np.minimum(1, t / .015) * np.exp(-t * 6)
    return out * env

# ---------------- music: C G Am F, 120 bpm, then a happy lift ----------------
NOTE = {'C4': 261.63, 'D4': 293.66, 'E4': 329.63, 'F4': 349.23, 'G4': 392.0, 'A4': 440.0, 'B4': 493.88,
        'C5': 523.25, 'D5': 587.33, 'E5': 659.25, 'G3': 196.0, 'A3': 220.0, 'F3': 174.61, 'C3': 130.81}
chords = [('C3', ['C4', 'E4', 'G4']), ('G3', ['B4', 'D4', 'G4']), ('A3', ['A4', 'C5', 'E4']), ('F3', ['F4', 'A4', 'C5'])]
beat = .5
for bar in range(5):
    root, ch = chords[bar % 4]
    t0 = bar * 4 * beat
    if t0 > 9.6: break
    put(pluck(NOTE[root], 1.6, .3), t0, .35, -.1)
    for k, b in enumerate([0, 1, 1.5, 2, 3, 3.5]):
        if t0 + b * beat > 9.6: break
        put(pluck(NOTE[ch[k % 3]], .9, .6), t0 + b * beat, .16, .25 if k % 2 else -.25)
# a little melody that pauses for the jump and the sneeze
mel = [(0.0, 'E5'), (.5, 'G4'), (1.0, 'C5'), (1.5, 'E5'), (2.0, 'D5'), (2.5, 'B4'), (3.0, 'G4'),
       (6.0, 'A4'), (6.5, 'C5'), (7.0, 'E5'),
       (8.5, 'C5'), (8.75, 'E5'), (9.0, 'G4'), (9.25, 'C5')]
for t, nme in mel:
    put(pluck(NOTE[nme], .8, .7), t, .2, .1)

# ---------------- effects on the cues ----------------
seen = set()
for line in open(sys.argv[1]):
    t, name, v = line.strip().split(','); t, v = float(t), float(v)
    key = (round(t, 3), name)
    if key in seen: continue
    seen.add(key)
    if name == 'step':
        put(noise(.08, 150, 1800, .002, 40), t, .22 * v, -.3 + .6 * (t / 2.4))
    elif name == 'spot':
        put(tone(880, 1320, .18), t, .25); put(tone(1320, 1760, .15), t + .09, .2)
    elif name == 'boing':
        put(tone(220, 660, .45, vib=.06), t - .05, .5)
    elif name == 'chomp':
        put(noise(.05, 800, 6000, .001, 60), t, .7); put(noise(.04, 500, 4000, .001, 70), t + .07, .5)
    elif name == 'land':
        put(noise(.18, 60, 500, .002, 18), t, .8); put(tone(110, 70, .18), t, .5)
    elif name == 'huh':
        put(tone(500, 760, .22), t, .3); put(tone(560, 420, .25), t + .24, .25)
    elif name == 'perch':
        for k, f in enumerate([1568, 2093, 2637]):
            put(tone(f, f, .5), t + k * .06, .12)
    elif name == 'inhale':
        put(sweep_noise(.55, 700, 1500, .35, rise=True), t, .22)
        put(sweep_noise(.3, 900, 1700, .35, rise=True), t + .3, .25)
    elif name == 'sneeze':
        put(sweep_noise(.5, 3500, 900, .5), t, .9)
        put(tone(420, 260, .25, 'square'), t, .18)
    elif name == 'happy':
        for k, f in enumerate([1047, 1319, 1568, 2093]):
            put(tone(f, f * 1.01, .35), t + k * .07, .13)
    elif name == 'hop':
        put(tone(300, 520, .18), t, .25)

# fade and normalise
t = np.arange(n) / SR
mix *= np.clip((DUR - t) / .5, 0, 1)[:, None] * np.clip(t / .2, 0, 1)[:, None]
mix /= np.abs(mix).max() / .89
with wave.open(sys.argv[2], 'wb') as w:
    w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR)
    w.writeframes((mix * 32767).astype('<i2').tobytes())
