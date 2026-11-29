#!/usr/bin/env python3
"""Turn character-sheet images into a short vertical reel (free: Pillow + ffmpeg, no AI, no GPU).

Cuts each sheet into its panels and animates them: slow camera push-ins, quick crossfades,
a shake on angry/crying beats, labels, film grain, and a whoosh sound on every cut.

  python sheet2reel.py --portrait portrait.png --expressions expr.png --emotions emo.png \
      --turnaround turn.png --duration 10 --out reel.mp4

Any subset of sheets works. Grids default to the layouts charsheet.py makes
(expressions 3x2, emotions 3x1, turnaround 3x1); override with --expressions-grid 3x2 etc.
"""
from __future__ import annotations

import argparse
import math
import subprocess
import sys
import tempfile
import wave
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

W, H, FPS = 1080, 1920, 30
BG_TOP, BG_BOTTOM = (120, 122, 126), (78, 80, 84)
FONT_BOLD = "/usr/share/fonts/opentype/inter/Inter-Bold.otf"
FONT_REG = "/usr/share/fonts/opentype/inter/Inter-Medium.otf"
DEFAULT_LABELS = {
    "expressions": ["NEUTRAL", "SUSPICIOUS", "SMILE", "ANGRY", "THINKING", "SURPRISED"],
    "emotions": ["SAD", "CRYING", "STRESSED"],
    "turnaround": ["FRONT", "SIDE", "BACK"],
}
SHAKE_WORDS = ("ANGRY", "CRYING", "SURPRISED")


def font(path, size):
    try:
        return ImageFont.truetype(path, size)
    except OSError:
        return ImageFont.load_default()


def ease(t):  # smooth in-out
    return t * t * (3 - 2 * t)


def find_cut(gray: np.ndarray, axis: int, expected: int, window: int = 110) -> int:
    """Locate a divider line near `expected`: the column/row whose mean differs most from its neighbours."""
    prof = gray.mean(axis=axis)
    lo, hi = max(6, expected - window), min(len(prof) - 6, expected + window)
    best, best_v = expected, 0.0
    for i in range(lo, hi):
        v = abs(prof[i] - (prof[i - 5] + prof[i + 5]) / 2)
        if v > best_v:
            best, best_v = i, v
    return best if best_v > 6 else expected


def split(img: Image.Image, cols: int, rows: int, inset: int = 10):
    """Grid split at the detected divider lines, trimming the gutters."""
    w, h = img.size
    gray = np.asarray(img.convert("L"), dtype=np.float32)
    xs = [0] + [find_cut(gray, 0, c * w // cols) for c in range(1, cols)] + [w]
    ys = [0] + [find_cut(gray, 1, r * h // rows) for r in range(1, rows)] + [h]
    out = []
    for r in range(rows):
        for c in range(cols):
            out.append(img.crop((xs[c] + inset, ys[r] + inset, xs[c + 1] - inset, ys[r + 1] - inset)))
    return out


def background():
    grad = np.linspace(0, 1, H)[:, None, None]
    arr = (np.array(BG_TOP) * (1 - grad) + np.array(BG_BOTTOM) * grad).repeat(W, axis=1)
    bg = Image.fromarray(arr.astype(np.uint8), "RGB")
    # soft vignette
    yy, xx = np.mgrid[0:H, 0:W]
    d = np.sqrt(((xx - W / 2) / (W * 0.75)) ** 2 + ((yy - H / 2) / (H * 0.7)) ** 2)
    v = np.clip(1 - (d - 0.55) * 0.9, 0.6, 1)[..., None]
    return Image.fromarray((np.array(bg) * v).astype(np.uint8), "RGB")


class Shot:
    def __init__(self, img, label, kind, dur, section=""):
        self.img, self.label, self.kind, self.dur, self.section = img.convert("RGB"), label, kind, dur, section

    def frame(self, t, bg, fonts, grain_rng):
        """t in [0,1] across the shot."""
        canvas = bg.copy()
        if self.kind == "end":
            target_w = W - 80
        elif self.img.width / self.img.height > 0.85:  # square-ish panel
            target_w = W - 60
        else:  # tall panel
            target_w = None
        if target_w:
            scale = target_w / self.img.width
        else:
            scale = min((H - 420) / self.img.height, (W - 60) / self.img.width)
        punch = 0.06 * max(0.0, 1 - t / 0.18)  # quick settle right after the cut
        zoom = (1.0 + 0.07 * ease(t) + punch) if self.kind != "end" else 1.0 + 0.03 * ease(t)
        s = scale * zoom
        pw, ph = int(self.img.width * s), int(self.img.height * s)
        panel = self.img.resize((pw, ph), Image.LANCZOS)
        cx, cy = W // 2, H // 2 + 20
        dx = dy = 0
        if any(w in self.label for w in SHAKE_WORDS) and t < 0.35:
            amp = 14 * (1 - t / 0.35)
            dx, dy = amp * math.sin(t * 90), amp * math.cos(t * 70)
        x, y = int(cx - pw / 2 + dx), int(cy - ph / 2 + dy)
        # frame window: clip panel to a rounded card
        card_w, card_h = min(pw, W - 60), min(ph, H - 420)
        cx0, cy0 = (W - card_w) // 2, cy - card_h // 2
        shadow = Image.new("L", (W, H), 0)
        ImageDraw.Draw(shadow).rounded_rectangle([cx0, cy0 + 18, cx0 + card_w, cy0 + card_h + 18], 36, fill=150)
        canvas = Image.composite(Image.new("RGB", (W, H), (20, 20, 24)), canvas, shadow.filter(ImageFilter.GaussianBlur(28)))
        layer = canvas.copy()
        layer.paste(panel, (x, y))
        mask = Image.new("L", (W, H), 0)
        ImageDraw.Draw(mask).rounded_rectangle([cx0, cy0, cx0 + card_w, cy0 + card_h], 36, fill=255)
        canvas = Image.composite(layer, canvas, mask)

        d = ImageDraw.Draw(canvas)
        if self.section:
            d.text((W // 2, 120), self.section, font=fonts["small"], fill=(235, 235, 235), anchor="mm")
        if self.label:
            a = min(1, t * 5)
            col = tuple(int(255 * a + 90 * (1 - a)) for _ in range(3))
            d.text((W // 2, H - 150), self.label, font=fonts["big"], fill=col, anchor="mm")
        return canvas


def build_shots(a):
    shots = []
    if a.portrait:
        shots.append(Shot(Image.open(a.portrait), "", "portrait", 2.0, "MEET THE CHARACTER"))
    for key in ("expressions", "emotions", "turnaround"):
        path = getattr(a, key)
        if not path:
            continue
        cols, rows = map(int, getattr(a, f"{key}_grid").lower().split("x"))
        panels = split(Image.open(path), cols, rows)
        labels = DEFAULT_LABELS.get(key, [])
        per = {"expressions": 0.6, "emotions": 0.7, "turnaround": 0.5}[key]
        for i, p in enumerate(panels):
            shots.append(Shot(p, labels[i] if i < len(labels) else "", key, per, key.upper()))
    end_src = a.expressions or a.turnaround or a.portrait
    if end_src:
        shots.append(Shot(Image.open(end_src), a.title, "end", 0.9, ""))
    if not shots:
        sys.exit("give at least one sheet image")
    total = sum(s.dur for s in shots)
    for s in shots:  # scale to requested duration
        s.dur *= a.duration / total
    return shots


def whooshes(cut_times, duration, sr=44100):
    n = int(duration * sr)
    audio = np.zeros(n)
    rng = np.random.default_rng(3)
    for ct in cut_times:
        L = int(0.35 * sr)
        start = max(0, int((ct - 0.12) * sr))
        noise = rng.standard_normal(L)
        # sweep-filtered noise via moving average of shrinking width
        env = np.sin(np.linspace(0, np.pi, L)) ** 2
        k = 24
        smooth = np.convolve(noise, np.ones(k) / k, mode="same")
        seg = smooth * env * 0.5
        end = min(n, start + L)
        audio[start:end] += seg[: end - start]
    # soft low pulse on the beat of each cut
    t = np.arange(n) / sr
    for ct in cut_times:
        m = (t >= ct) & (t < ct + 0.25)
        audio[m] += 0.25 * np.sin(2 * np.pi * 55 * (t[m] - ct)) * np.exp(-(t[m] - ct) * 14)
    audio /= max(1e-6, np.abs(audio).max()) / 0.7
    return (audio * 32767).astype(np.int16), sr


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--portrait")
    ap.add_argument("--expressions")
    ap.add_argument("--expressions-grid", default="3x2")
    ap.add_argument("--emotions")
    ap.add_argument("--emotions-grid", default="3x1")
    ap.add_argument("--turnaround")
    ap.add_argument("--turnaround-grid", default="3x1")
    ap.add_argument("--title", default="CHARACTER SHEET")
    ap.add_argument("--duration", type=float, default=10.0)
    ap.add_argument("--fade", type=float, default=0.0, help="crossfade seconds between shots (0 = hard cuts with a punch-in)")
    ap.add_argument("--no-audio", action="store_true")
    ap.add_argument("--out", default="reel.mp4")
    a = ap.parse_args()

    shots = build_shots(a)
    bg = background()
    fonts = {"big": font(FONT_BOLD, 76), "small": font(FONT_REG, 40)}
    rng = np.random.default_rng(1)
    starts, acc = [], 0.0
    for s in shots:
        starts.append(acc)
        acc += s.dur
    n_frames = int(round(a.duration * FPS))

    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        cmd = ["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}",
               "-r", str(FPS), "-i", "-"]
        if not a.no_audio:
            pcm, sr = whooshes(starts[1:], a.duration)
            wav = tmp / "a.wav"
            with wave.open(str(wav), "wb") as wf:
                wf.setnchannels(1); wf.setsampwidth(2); wf.setframerate(sr); wf.writeframes(pcm.tobytes())
            cmd += ["-i", str(wav), "-c:a", "aac", "-b:a", "160k", "-shortest"]
        cmd += ["-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "18", "-preset", "medium", "-movflags", "+faststart", a.out]
        proc = subprocess.Popen(cmd, stdin=subprocess.PIPE)
        grain = [(rng.standard_normal((H // 2, W // 2)) * 6).astype(np.int16) for _ in range(4)]
        for f in range(n_frames):
            t = f / FPS
            i = max(j for j, st in enumerate(starts) if st <= t + 1e-9)
            s = shots[i]
            img = s.frame(min(1, (t - starts[i]) / s.dur), bg, fonts, rng)
            if i > 0 and t - starts[i] < a.fade:  # crossfade from previous shot
                prev = shots[i - 1].frame(1.0, bg, fonts, rng)
                img = Image.blend(prev, img, (t - starts[i]) / a.fade)
            arr = np.asarray(img, dtype=np.int16)
            g = np.repeat(np.repeat(grain[f % 4], 2, 0), 2, 1)[..., None]
            arr = np.clip(arr + g, 0, 255).astype(np.uint8)
            proc.stdin.write(arr.tobytes())
        proc.stdin.close()
        if proc.wait() != 0:
            sys.exit("ffmpeg failed")
    print(a.out)


if __name__ == "__main__":
    main()
