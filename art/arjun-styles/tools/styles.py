"""Arjun (ARJUN_027) in many kinds of art.

Reads the layers the C++ portrait renderer wrote to build/pass/ (colour, light, normal, depth, ink lines,
mask, the playground behind him, and seven lit renders) and makes one finished image per style in pages/.
Usage: python3 tools/styles.py [style ...]
"""
import math, sys, os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
P = os.path.join(ROOT, 'build', 'pass')
OUT = os.path.join(ROOT, 'pages')
os.makedirs(OUT, exist_ok=True)
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
SERIF = '/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf'
MONO = '/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf'

def load(name):
    return np.asarray(Image.open(os.path.join(P, name + '.png')).convert('RGB')).astype(np.float32) / 255

def img(a):
    a = np.clip(a, 0, 1)
    if a.ndim == 2:
        return Image.fromarray((a * 255 + .5).astype(np.uint8), 'L')
    return Image.fromarray((a * 255 + .5).astype(np.uint8), 'RGB')

def arr(im):
    return np.asarray(im).astype(np.float32) / 255

def blur(a, r):
    return arr(img(a).filter(ImageFilter.GaussianBlur(r)))

def boxblur(a, r):
    return arr(img(a).filter(ImageFilter.BoxBlur(r)))

def grow(a, n):  # dilate a 0..1 mask
    return arr(img(a).filter(ImageFilter.MaxFilter(n | 1)))

def shrink(a, n):
    return arr(img(a).filter(ImageFilter.MinFilter(n | 1)))

def lum(c):
    return c[..., 0] * .3 + c[..., 1] * .59 + c[..., 2] * .11

def noise(h, w, cell, seed):
    rng = np.random.default_rng(seed)
    small = rng.random((h // cell + 3, w // cell + 3)).astype(np.float32)
    big = Image.fromarray((small * 255).astype(np.uint8), 'L').resize(((w // cell + 3) * cell, (h // cell + 3) * cell), Image.BICUBIC)
    return np.asarray(big).astype(np.float32)[:h, :w] / 255

def fbm(h, w, seed, cells=(160, 64, 24, 8, 3)):
    v = np.zeros((h, w), np.float32); a = 1; t = 0
    for i, c in enumerate(cells):
        v += a * noise(h, w, c, seed + i); t += a; a *= .55
    return v / t

def hexrgb(h):
    return np.array([int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)], np.float32)

def lerp(a, b, t):
    t = np.asarray(t, np.float32)
    if t.ndim == 2 and np.ndim(a) >= 1 and (np.ndim(a) == 3 or np.ndim(b) == 3 or np.shape(a) == (3,) or np.shape(b) == (3,)):
        t = t[..., None]
    return a + (b - a) * t

def smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)

A = load('albedo'); L = load('light')[..., 0]; N = load('normal'); D = load('depth')[..., 0]
E = 1 - load('lines')[..., 0]          # 1 where an ink line falls
M = load('mask')[..., 0]               # 1 on Arjun
H, W = M.shape
YY, XX = np.mgrid[0:H, 0:W].astype(np.float32)
SHADE = A * (.42 + .62 * L[..., None])  # plainly lit colour, the base most styles paint from
SKIN = hexrgb('#EBA779')
skinness = np.clip(1 - np.linalg.norm(A - SKIN, axis=2) / .22, 0, 1) * M
hairness = np.clip(1 - (np.linalg.norm(A - hexrgb('#211F1E'), axis=2) - .03) / .05, 0, 1) * M

def paper(base, seed=1, amt=.06):
    t = fbm(H, W, seed, (90, 30, 9, 3))
    return np.ones((H, W, 3), np.float32) * base * (1 - amt + amt * 2 * t)[..., None]

def font(path, size):
    return ImageFont.truetype(path, size)

def save(name, a):
    (a if isinstance(a, Image.Image) else img(a)).save(os.path.join(OUT, name + '.png'))

# ------------------------------------------------------------------ painting
def watercolour():
    p = paper(np.array([.99, .98, .95]), 3, .05)
    # pigment pools in a few flat washes; edges wander where the water carried it
    wy = (noise(H, W, 26, 201) - .5) * 14; wx = (noise(H, W, 26, 203) - .5) * 14
    yi = np.clip((YY + wy).astype(int), 0, H - 1); xi = np.clip((XX + wx).astype(int), 0, W - 1)
    lvl = np.where(L < .18, .62, np.where(L < .55, .8, 1.0))
    wash = (A * lvl[..., None])[yi, xi]
    m = M[yi, xi]
    wash = 1 - (1 - wash) * .8
    wash = lerp(wash, blur(wash, 4), .5)
    wet = np.clip((lum(blur(wash, 5)) - lum(wash)) * -4, 0, .3) + np.clip(np.abs(lum(wash) - lum(blur(wash, 3))) * 2.5, 0, .25)
    wash = wash * (1 - wet)[..., None]
    gran = fbm(H, W, 7, (10, 4, 2))
    wash = wash * (1 - .12 * (gran[..., None] - .5))
    bg = 1 - (1 - np.array([.62, .75, .92])) * (.6 * smooth(.25, .85, fbm(H, W, 5, (300, 100, 30))) * (1 - YY / H * .5))[..., None]
    halo = 1 - (1 - np.array([.98, .8, .55])) * (blur(grow(M, 31), 40) * .55)[..., None]
    out = p * bg * halo
    soft = smooth(.3, .6, blur(m, 2) * (.85 + .3 * fbm(H, W, 11, (30, 8))))
    out = lerp(out, wash * p, soft)
    out = out * (1 - .45 * blur(E, .6) * soft)[..., None]
    return out

def kuwahara(c, r):
    mean = []; var = []
    m = boxblur(c, r); m2 = boxblur(c * c, r)
    v = (m2 - m * m).sum(2)
    for dy, dx in ((-r, -r), (-r, r), (r, -r), (r, r)):
        mean.append(np.roll(m, (dy, dx), (0, 1))); var.append(np.roll(v, (dy, dx), (0, 1)))
    var = np.stack(var); mean = np.stack(mean)
    k = np.argmin(var, 0)
    return np.take_along_axis(mean, k[None, ..., None].repeat(3, -1), 0)[0]

def oil():
    c = A * (.18 + 1.0 * L[..., None]) + np.array([.08, .05, .02]) * M[..., None]
    bg = np.array([.17, .11, .07]) * (1 + .5 * fbm(H, W, 21, (200, 60, 20)))[..., None]
    bg = bg + np.array([.25, .14, .06]) * np.exp(-((XX - W * .7) ** 2 + (YY - H * .3) ** 2) / (2 * (W * .35) ** 2))[..., None]
    c = lerp(bg, c, blur(M, 1.5))
    c = kuwahara(c, 6); c = kuwahara(c, 3)
    # brush relief: stroke streaks across the form, lit from the upper left
    big = noise(2 * H, 2 * W, 3, 31)
    streak = arr(img(big).filter(ImageFilter.GaussianBlur(1)).rotate(35, resample=Image.BICUBIC))[H // 2:H // 2 + H, W // 2:W // 2 + W]
    height = lum(c) * 1.5 + streak * .6
    gy, gx = np.gradient(blur(height, 1.2))
    relief = np.clip(1 + (-gx - gy) * 6, .75, 1.3)
    canvas = 1 + .06 * (np.sin(XX * 1.3) * np.sin(YY * 1.3))
    return c * (relief * canvas)[..., None] * 1.05

def pointillism():
    rng = np.random.default_rng(5)
    base = blur(A * (.3 + .85 * L[..., None]), 2)
    hsv = arr(img(base).convert('HSV')); hsv[..., 1] = np.clip(hsv[..., 1] * 1.35, 0, 1)
    base = arr(Image.fromarray((hsv * 255).astype(np.uint8), 'HSV').convert('RGB'))
    bg = lerp(np.array([1., .85, .5]), np.array([.45, .7, .95]), np.clip(YY / H * 1.2, 0, 1))
    src = lerp(bg, base, M)
    canvas = img(lerp(np.array([.98, .96, .92]), blur(src, 6), .75)); d = ImageDraw.Draw(canvas)
    n = 60000
    xs = rng.integers(0, W, n); ys = rng.integers(0, H, n)
    for x, y in zip(xs, ys):
        col = src[y, x] + rng.normal(0, .035, 3)
        r = 4 if M[y, x] > .5 else 6
        d.ellipse([x - r, y - r, x + r, y + r], fill=tuple((np.clip(col, 0, 1) * 255).astype(int)))
    return arr(canvas)

# ------------------------------------------------------------------ drawing
def hatch(angle, freq, wob, seed):
    a = math.radians(angle)
    u = XX * math.cos(a) + YY * math.sin(a)
    return np.sin((u + wob * fbm(H, W, seed, (60, 20))) * freq) * .5 + .5

def graphite():
    p = paper(np.array([.97, .965, .95]), 9, .05)
    t = lum(SHADE) * 1.1
    t = lerp(1.0, t, M)
    ink = np.zeros((H, W), np.float32)
    for th, ang, f in ((.78, 40, .55), (.55, -45, .6), (.33, 80, .65), (.18, 15, .7)):
        h = hatch(ang, f, 12, int(ang) + 100)
        ink = np.maximum(ink, smooth(.55, .85, h) * smooth(th, th - .12, t) * .7)
    ink = np.maximum(ink, hairness * .55 * smooth(.3, .9, hatch(70, .9, 8, 3)))
    ink = np.maximum(ink, blur(grow(E, 3), .7) * .95)
    tooth = fbm(H, W, 13, (4, 2))
    ink = ink * (.75 + .5 * tooth)
    out = p * (1 - ink[..., None] * np.array([.78, .78, .76]))
    # loose construction lines and the artist's smudge
    smudge = blur(grow(M, 41), 30) * .06
    return out * (1 - smudge[..., None])

def charcoal():
    p = paper(np.array([.64, .58, .52]), 15, .08)
    tooth = fbm(H, W, 17, (5, 2))
    t = lerp(.62, lum(SHADE), M)
    dark = smooth(.55, .15, t) * M
    dark = blur(dark, 2) * (.6 + .6 * tooth)
    lines = blur(grow(E, 3), 1.2) * (.7 + .5 * tooth)
    chalk = smooth(.55, .9, L) * M * (1 - hairness) * (.5 + .7 * tooth)
    chalk = blur(chalk, 1)
    out = p * (1 - np.clip(dark * .9 + lines * .9, 0, .95))[..., None]
    out = lerp(out, np.array([.97, .96, .92]), np.clip(chalk * .85, 0, 1))
    strokes = smooth(.6, .8, hatch(60, .02, 60, 77)) * (1 - blur(grow(M, 61), 25)) * .12
    return out * (1 - strokes[..., None])

def sumie():
    p = paper(np.array([.95, .93, .88]), 19, .06)
    t = lum(SHADE)
    levels = np.where(t < .2, .95, np.where(t < .45, .55, np.where(t < .7, .22, 0))) * M
    wash = blur(levels, 2.5) * (.85 + .3 * fbm(H, W, 23, (30, 8)))
    brush = grow(E, 3) * (.6 + .6 * noise(H, W, 40, 29))
    brush = blur(np.clip(brush, 0, 1), .8)
    ink = np.clip(np.maximum(wash, brush), 0, 1)
    out = p * (1 - ink[..., None] * np.array([.9, .9, .88]))
    # a red seal
    im = img(out); d = ImageDraw.Draw(im)
    x0, y0, s = W - 190, H - 230, 120
    d.rectangle([x0, y0, x0 + s, y0 + s], fill=(178, 34, 34))
    d.rectangle([x0 + 10, y0 + 10, x0 + s - 10, y0 + s - 10], outline=(250, 230, 220), width=4)
    f = font(SERIF, 34)
    d.text((x0 + s / 2, y0 + s / 2 - 18), 'ARJUN', font=f, fill=(250, 230, 220), anchor='mm')
    d.text((x0 + s / 2, y0 + s / 2 + 22), '027', font=f, fill=(250, 230, 220), anchor='mm')
    return im

def chalkboard():
    board = np.array([.16, .24, .2]) * (1 + .25 * (fbm(H, W, 33, (200, 60, 15)) - .5))[..., None]
    smear = smooth(.55, .8, hatch(10, .012, 80, 35)) * .08
    board = board + smear[..., None]
    grain = noise(H, W, 2, 37)
    chalk = np.clip(grow(E, 5) * smooth(.15, .45, grain), 0, 1)
    fill = (smooth(.5, .8, hatch(35, .45, 10, 39)) * M * .6 * smooth(.2, .6, grain))
    col = lerp(np.array([.95, .95, .9]), SHADE * 1.15 + .1, .55)
    out = board + (col * fill[..., None])
    out = lerp(out, np.array([.96, .96, .93]), chalk * .9)
    im = img(out); d = ImageDraw.Draw(im)
    f = font(FONT, 46)
    d.text((70, 60), 'Arjun  ·  Class 10th', font=f, fill=(235, 235, 225))
    d.text((70, 120), 'Roll No. 27', font=font(FONT, 38), fill=(235, 220, 150))
    d.line([(70, 178), (520, 178)], fill=(235, 235, 225), width=4)
    # chalk breakup on the lettering
    a = arr(im); txt = np.zeros((H, W), np.float32); txt[40:200, 40:700] = 1
    a = lerp(a, board, txt * (smooth(.62, .45, grain) * (lum(a) > .5)))
    return a

# ------------------------------------------------------------------ print
def woodcut():
    cream = paper(np.array([.95, .91, .8]), 41, .05)
    t = lum(SHADE) * 1.15
    nx = N[..., 0] * 2 - 1
    phase = (YY + nx * 60 + D * 30) * .32
    line = np.abs(np.sin(phase)) ** .7
    ink = (line < (1 - t) * 1.1) * M
    ink = np.maximum(ink, hairness)
    ink = np.maximum(ink, grow(E, 5))
    # carved sunburst behind him
    ang = np.arctan2(YY - H * .32, XX - W * .5)
    rays = (np.sin(ang * 36) > .55) * (1 - grow(M, 25)) * smooth(0, 1, np.hypot(XX - W * .5, YY - H * .32) / (W * .6))
    ink = np.maximum(ink, rays * .95)
    ink = ink * (.82 + .3 * noise(H, W, 3, 43))
    return cream * (1 - np.clip(ink, 0, 1)[..., None] * np.array([.88, .9, .92]))

def halftone(v, cell, angle, sharp=1.0):
    a = math.radians(angle)
    u = (XX * math.cos(a) + YY * math.sin(a)) / cell
    w = (-XX * math.sin(a) + YY * math.cos(a)) / cell
    du = u - np.round(u); dw = w - np.round(w)
    r = np.sqrt(du * du + dw * dw)
    return smooth(np.sqrt(np.clip(v, 0, 1)) * .62 + .02, np.sqrt(np.clip(v, 0, 1)) * .62 - .04 * sharp, r)

def popart():
    bg = np.ones((H, W, 3)) * np.array([1., .86, .1])
    bg = lerp(bg, np.array([.95, .2, .25]), halftone(np.full((H, W), .35), 22, 45) * (1 - M))
    flat = A.copy()
    flat = np.where(skinness[..., None] > .3, np.array([1., .72, .55]), flat)
    flat = np.where((A.sum(2) > 2.3)[..., None] & (M[..., None] > .5), np.array([1., 1., 1.]), flat)
    shadow = (L < .25) * M
    dots = halftone(shadow * .55, 11, 15)
    shade = np.where(skinness[..., None] > .3, np.array([.95, .35, .35]), np.array([.2, .35, .9]))
    out = lerp(flat, shade, dots * shadow)
    out = lerp(bg, out, M)
    out = out * (1 - grow(E, 5))[..., None]
    # a bold caption box
    im = img(out); d = ImageDraw.Draw(im)
    d.rectangle([50, 50, 560, 170], fill=(255, 255, 255), outline=(0, 0, 0), width=8)
    d.text((305, 110), 'ARJUN!', font=font(FONT, 84), fill=(220, 30, 40), anchor='mm')
    return im

def riso():
    pinkI = np.array([1., .28, .55]); blueI = np.array([0., .47, .75])
    p = paper(np.array([.97, .95, .9]), 47, .04)
    t = lum(SHADE)
    warm = np.clip(1 - SHADE[..., 1] * 1.05 + .1, 0, 1) * M * .9
    cool = np.clip(1 - SHADE[..., 0] * 1.1 + .05, 0, 1) * M
    warm = np.maximum(warm, (1 - M) * smooth(.3, 1, YY / H) * .5)
    cool = np.maximum(cool, (1 - M) * .12)
    hw = halftone(warm, 8, 15); hc = halftone(cool, 8, 75)
    hw = np.roll(hw, (5, -4), (0, 1))
    grain = noise(H, W, 2, 49)
    hw = hw * (grain > .1); hc = hc * (grain > .12)
    out = p * (1 - hw[..., None] * (1 - pinkI)) * (1 - hc[..., None] * (1 - blueI))
    out = out * (1 - grow(E, 3)[..., None] * (1 - blueI) * .9)
    return out

def ukiyoe():
    p = paper(np.array([.93, .88, .76]), 51, .05)
    pal = {'skin': np.array([.92, .78, .62]), 'hair': np.array([.1, .09, .1]), 'navy': np.array([.17, .23, .42]),
           'white': np.array([.95, .93, .86]), 'bag': np.array([.45, .43, .28]), 'red': np.array([.75, .25, .18])}
    out = p.copy()
    lw = lum(A)
    reg = np.full((H, W), -1)
    out = np.where((M > .5)[..., None], pal['white'], out)
    out = np.where((lw < .3)[..., None] & (M > .5)[..., None], pal['navy'], out)
    out = np.where((hairness > .5)[..., None], pal['hair'], out)
    out = np.where((skinness > .35)[..., None], pal['skin'], out)
    bagness = (np.abs(A - hexrgb('#625B42')).sum(2) < .15) & (M > .5)
    out = np.where(bagness[..., None], pal['bag'], out)
    redness = (A[..., 0] > A[..., 1] + .2) & (skinness < .3) & (M > .5)
    out = np.where(redness[..., None], pal['red'], out)
    # one soft shadow tone, and the bokashi sky behind
    out = out * (1 - .18 * smooth(.3, .1, L) * M)[..., None]
    sky = lerp(np.array([.2, .3, .52]), np.array([.93, .88, .76]), smooth(0, .55, YY / H))
    out = lerp(out, sky * p / np.array([.93, .88, .76]), (1 - M) * .9)
    # stylised wave crests along the bottom
    wave = (np.sin(XX * .045 + np.sin(XX * .013) * 2) * 30 + H * .86 < YY) & (M < .5)
    out = np.where(wave[..., None], np.array([.2, .3, .52]), out)
    crest = (np.abs(np.sin(XX * .045 + np.sin(XX * .013) * 2) * 30 + H * .86 - YY) < 4) & (M < .5)
    out = np.where(crest[..., None], np.array([.95, .93, .86]), out)
    out = out * (1 - grow(E, 4) * .9)[..., None]
    im = img(out); d = ImageDraw.Draw(im)
    d.rectangle([W - 150, 60, W - 70, 520], fill=(236, 220, 190), outline=(40, 30, 30), width=4)
    f = font(SERIF, 44)
    for i, ch in enumerate('ARJUN'):
        d.text((W - 110, 110 + i * 82), ch, font=f, fill=(40, 30, 30), anchor='mm')
    return im

# ------------------------------------------------------------------ comics
def manga():
    out = np.ones((H, W), np.float32)
    ang = np.arctan2(YY - H * .3, XX - W * .55)
    rad = np.hypot(XX - W * .55, YY - H * .3)
    speed = (np.sin(ang * 140 + noise(H, W, 30, 53) * 4) > .93) * smooth(W * .35, W * .7, rad)
    out = out - speed * (1 - grow(M, 21))
    tone = halftone(np.full((H, W), .25), 7, 45)
    out = out - tone * .9 * ((L < .25) * M * (1 - hairness))
    navy = (lum(A) < .3) & (hairness < .5) & (M > .5)
    out = out - halftone(np.full((H, W), .6), 6, 45) * navy
    out = np.where(hairness > .5, 0, out)
    # hair shine left white
    shine = smooth(.6, .8, L) * hairness * (np.sin(XX * .12 + YY * .05) > .2)
    out = np.maximum(out, shine)
    out = out * (1 - grow(E, 3))
    out = np.clip(out, 0, 1)
    im = img(out).convert('RGB'); d = ImageDraw.Draw(im)
    d.ellipse([60, 70, 520, 330], fill=(255, 255, 255), outline=(0, 0, 0), width=6)
    d.polygon([(400, 300), (470, 420), (330, 315)], fill=(255, 255, 255), outline=(0, 0, 0))
    d.line([(400, 300), (470, 420), (330, 315)], fill=(0, 0, 0), width=6)
    d.rectangle([380, 292, 420, 316], fill=(255, 255, 255))
    d.text((290, 200), "...I'm just\nsketching!", font=font(FONT, 46), fill=(0, 0, 0), anchor='mm', align='center')
    return im

# ------------------------------------------------------------------ paper, puppetry
def papercut():
    bg = paper(np.array([.25, .55, .6]), 61, .05)
    hills = np.zeros((H, W), np.float32)
    for k, (yb, amp, col) in enumerate(((.72, 40, (.95, .78, .45)), (.8, 55, (.95, .55, .35)), (.9, 30, (.85, .35, .3)))):
        edge = H * yb + amp * np.sin(XX * .006 * (k + 1) + k)
        layer = (YY > edge).astype(np.float32)
        sh = np.roll(layer, (-10, 8), (0, 1)) * (1 - layer)
        bg = bg * (1 - .35 * blur(sh, 6))[..., None]
        bg = lerp(bg, np.array(col) * (.95 + .1 * fbm(H, W, 63 + k, (40, 10)))[..., None], layer)
    t = L
    lvl = np.where(t < .2, .72, np.where(t < .6, .88, 1.05))
    flat = A * lvl[..., None]
    flat = np.where(hairness[..., None] > .5, np.array([.12, .11, .12]), flat)
    q = img(blur(flat, 1)).quantize(14, method=Image.Quantize.MEDIANCUT).convert('RGB')
    flat = arr(q)
    fiber = 1 + .06 * (fbm(H, W, 67, (20, 6, 2)) - .5)
    flat = flat * fiber[..., None]
    # each paper layer throws a soft shadow onto the one beneath
    edges = (np.abs(flat - np.roll(flat, (6, -6), (0, 1))).sum(2) > .08).astype(np.float32) * M
    shade = blur(np.roll(M, (12, -10), (0, 1)), 8) * (1 - M)
    out = bg * (1 - .45 * shade)[..., None]
    out = lerp(out, flat, M)
    out = out * (1 - .25 * blur(edges * (np.roll(lum(flat), (6, -6), (0, 1)) > lum(flat)), 2.5))[..., None]
    return out

def puppet():
    cx, cy = W * .5, H * .4
    glow = np.exp(-((XX - cx) ** 2 + (YY - cy) ** 2) / (2 * (W * .45) ** 2))
    cloth = lerp(np.array([.35, .12, .03]), np.array([1., .78, .42]), glow)
    weave = 1 + .05 * np.sin(XX * 1.6) * np.sin(YY * 1.6)
    cloth = cloth * weave[..., None]
    sil = blur(M, 2.5)
    # cut-out detail lets light through: the ink lines, and a lace of punched holes
    holes = np.zeros((H, W), np.float32)
    inner = shrink(M, 13)
    for y in range(20, H, 34):
        for x in range(20 + (y // 34 % 2) * 17, W, 34):
            if inner[y, x] > .5 and hairness[y, x] < .5 and skinness[y, x] < .3:
                holes[max(0, y - 5):y + 6, max(0, x - 5):x + 6] = 1
    holes = blur(holes, 1.5) * (np.hypot((XX % 34) - 17, (YY % 34) - 17) >= 0)
    cut = np.clip(blur(E, 1.0) * 1.4 * shrink(M, 5) + holes * .9, 0, 1)
    leather = np.array([.08, .04, .02])
    light_through = lerp(np.array([.9, .45, .15]), np.array([1., .75, .35]), glow) * .8
    out = lerp(cloth, leather, sil)
    out = lerp(out, light_through, cut * sil)
    im = img(out); d = ImageDraw.Draw(im)
    for x0, y0 in ((W * .42, H * .82), (W * .83, H * .86)):
        d.line([(x0, y0), (x0 - 30, H)], fill=(25, 14, 6), width=9)
    return im

# ------------------------------------------------------------------ craft and textile
def crossstitch():
    cell = 12
    gw, gh = W // cell, H // cell
    small = img(lerp(np.array([1., 1., 1.]), A * (.3 + .8 * L[..., None]), M)).resize((gw, gh), Image.BOX)
    msmall = np.asarray(img(M).resize((gw, gh), Image.BOX)) / 255
    q = small.quantize(18, method=Image.Quantize.MEDIANCUT).convert('RGB')
    qa = np.asarray(q)
    linen = Image.new('RGB', (W, H), (236, 228, 208)); d = ImageDraw.Draw(linen)
    for x in range(0, W, cell): d.line([(x, 0), (x, H)], fill=(222, 212, 190), width=1)
    for y in range(0, H, cell): d.line([(0, y), (W, y)], fill=(222, 212, 190), width=1)
    for j in range(gh):
        for i in range(gw):
            if msmall[j, i] < .5: continue
            c = tuple(int(v) for v in qa[j, i]); dc = tuple(int(v * .72) for v in qa[j, i])
            x, y = i * cell, j * cell
            d.line([(x + 1, y + 1), (x + cell - 1, y + cell - 1)], fill=dc, width=6)
            d.line([(x + 1, y + cell - 1), (x + cell - 1, y + 1)], fill=c, width=6)
    # a stitched border
    for k in range(0, W, cell * 2):
        d.line([(k, 30), (k + cell, 30)], fill=(170, 40, 50), width=4); d.line([(k, H - 30), (k + cell, H - 30)], fill=(170, 40, 50), width=4)
    return linen

def voronoi(cell, seed):
    rng = np.random.default_rng(seed)
    gh, gw = H // cell + 2, W // cell + 2
    pts = (np.stack(np.mgrid[0:gh, 0:gw], -1) + rng.random((gh, gw, 2)) * .9 + .05) * cell
    gy = (YY // cell).astype(int); gx = (XX // cell).astype(int)
    best = np.full((H, W), 1e9, np.float32); idx = np.zeros((H, W), np.int64)
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            cy = np.clip(gy + dy, 0, gh - 1); cx = np.clip(gx + dx, 0, gw - 1)
            p = pts[cy, cx]
            dd = (p[..., 0] - YY) ** 2 + (p[..., 1] - XX) ** 2
            better = dd < best
            best = np.where(better, dd, best); idx = np.where(better, cy * gw + cx, idx)
    return idx

def cellmean(key, c):
    _, inv = np.unique(key.ravel(), return_inverse=True)
    n = np.bincount(inv)
    out = np.stack([np.bincount(inv, c[..., k].ravel()) / n for k in range(3)], -1)
    return out[inv].reshape(H, W, 3), inv.reshape(H, W)

def stainedglass():
    v = voronoi(46, 71)
    fine = voronoi(22, 73)
    key = np.where(M > .5, fine, v)
    region = (img(A).quantize(10, method=Image.Quantize.MEDIANCUT))
    reg = np.asarray(region).astype(np.int64)
    key = key * 16 + reg * (M > .5)
    bgc = lerp(np.array([.12, .3, .75]), np.array([.95, .65, .15]), smooth(.2, .9, YY / H)) * (.8 + .4 * noise(H, W, 46, 75))[..., None]
    src = lerp(bgc, np.clip(SHADE * 1.25, 0, 1), M)
    col, inv = cellmean(key, src)
    lead = (inv != np.roll(inv, 1, 0)) | (inv != np.roll(inv, 1, 1))
    lead = grow(lead.astype(np.float32), 5)
    glass = col * (.85 + .3 * fbm(H, W, 77, (30, 8, 3)))[..., None]
    glow = blur(glass, 8) * .25
    out = (glass + glow) * (1 - lead)[..., None] + np.array([.1, .1, .1]) * lead[..., None]
    return out

def mosaic():
    v = voronoi(22, 81)
    src = lerp(lerp(np.array([.8, .7, .5]), np.array([.62, .3, .2]), (np.abs(XX - W / 2) > W * .44) | (np.abs(YY - H / 2) > H * .45)), A * (.3 + .85 * L[..., None]), M)
    col, inv = cellmean(v, src)
    rng = np.random.default_rng(83)
    jit = rng.normal(0, .04, (inv.max() + 1, 3))[inv]
    col = col + jit
    grout = (inv != np.roll(inv, 1, 0)) | (inv != np.roll(inv, 1, 1))
    grout = grow(grout.astype(np.float32), 3)
    shine = .9 + .15 * (N[..., 1] if False else noise(H, W, 17, 85))
    return col * shine[..., None] * (1 - grout)[..., None] + np.array([.45, .42, .38]) * grout[..., None]

# ------------------------------------------------------------------ digital and street
def pixelart():
    gw, gh = 96, 120
    src = lerp(np.array([.45, .62, .9]), SHADE * 1.1, M)
    small = img(src).resize((gw, gh), Image.BOX)
    q = small.quantize(20, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE).convert('RGB')
    qa = arr(q)
    ms = arr(img(M).resize((gw, gh), Image.BOX)) > .5
    edge = ms & ~(np.roll(ms, 1, 0) & np.roll(ms, -1, 0) & np.roll(ms, 1, 1) & np.roll(ms, -1, 1))
    qa[edge] = np.array([.1, .08, .12])
    # pixel clouds
    for cx, cy, w in ((14, 14, 14), (70, 22, 18)):
        for dx in range(-w // 2, w // 2):
            for dy in range(-2, 3):
                if abs(dy) * 4 < w // 2 - abs(dx) // 2 and not ms[cy + dy, cx + dx]:
                    qa[cy + dy, cx + dx] = np.array([.96, .96, 1.])
    return img(qa).resize((W, H), Image.NEAREST)

def lowpoly():
    rng = np.random.default_rng(91)
    cell = 42
    gw, gh = W // cell + 2, H // cell + 2
    pts = np.stack(np.mgrid[0:gh, 0:gw], -1).astype(np.float32) * cell
    pts += rng.uniform(-.38, .38, pts.shape) * cell
    pts[0, :, 0] = 0; pts[:, 0, 1] = 0
    src = blur(lerp(lerp(np.array([.95, .75, .55]), np.array([.35, .45, .75]), YY[..., None] / H), SHADE * 1.1, M), 3)
    im = Image.new('RGB', (W, H)); d = ImageDraw.Draw(im)
    for j in range(gh - 1):
        for i in range(gw - 1):
            a, b, c, e = pts[j, i], pts[j, i + 1], pts[j + 1, i], pts[j + 1, i + 1]
            for tri in ((a, b, c), (b, e, c)) if (i + j) % 2 else ((a, b, e), (a, e, c)):
                cy, cx = np.mean([t[0] for t in tri]), np.mean([t[1] for t in tri])
                col = src[int(np.clip(cy, 0, H - 1)), int(np.clip(cx, 0, W - 1))]
                d.polygon([(t[1], t[0]) for t in tri], fill=tuple((np.clip(col, 0, 1) * 255).astype(int)))
    # the face keeps finer facets
    fine = Image.new('RGB', (W, H)); fd = ImageDraw.Draw(fine)
    cell2 = 16; gw2, gh2 = W // cell2 + 2, H // cell2 + 2
    p2 = np.stack(np.mgrid[0:gh2, 0:gw2], -1).astype(np.float32) * cell2 + rng.uniform(-.35, .35, (gh2, gw2, 2)) * cell2
    for j in range(gh2 - 1):
        for i in range(gw2 - 1):
            a, b, c, e = p2[j, i], p2[j, i + 1], p2[j + 1, i], p2[j + 1, i + 1]
            for tri in ((a, b, e), (a, e, c)):
                cy, cx = np.mean([t[0] for t in tri]), np.mean([t[1] for t in tri])
                col = src[int(np.clip(cy, 0, H - 1)), int(np.clip(cx, 0, W - 1))]
                fd.polygon([(t[1], t[0]) for t in tri], fill=tuple((np.clip(col, 0, 1) * 255).astype(int)))
    out = lerp(arr(im), arr(fine), grow(M, 3))
    return out * (1 - .7 * grow(E, 3) * (D < .6))[..., None]

def stencil():
    # a brick wall
    bh, bw = 56, 130
    row = (YY // bh).astype(int)
    bx = (XX + (row % 2) * bw / 2) % bw; by = YY % bh
    mortar = (bx < 6) | (by < 6)
    brickc = np.array([.55, .27, .2]) * (.8 + .4 * noise(H, W, 60, 101))[..., None]
    brickc = brickc * (.9 + .2 * np.random.default_rng(103).random((H // bh + 2, W // bw + 3))[row, ((XX + (row % 2) * bw / 2) // bw).astype(int)])[..., None]
    wall = np.where(mortar[..., None], np.array([.62, .6, .56]), brickc)
    wall = wall * (1 - .1 * fbm(H, W, 105, (100, 20, 4)))[..., None]
    t = lum(SHADE)
    lv = np.where(t < .28, 0, np.where(t < .55, 1, 2)) + (M < .5) * 9
    spray = noise(H, W, 2, 107)
    over = blur((lv < 9).astype(np.float32), 5) * (1 - M)
    out = wall.copy()
    paint = {0: np.array([.07, .07, .08]), 1: np.array([.95, .45, .2]), 2: np.array([.95, .9, .78])}
    for k, c in paint.items():
        m = (lv == k).astype(np.float32)
        m = np.clip(blur(m, .8) * (spray > .05), 0, 1)
        out = lerp(out, c, m)
    out = lerp(out, np.array([.07, .07, .08]), np.clip(over * .5 * (spray > .55), 0, 1))
    # drips from the darkest shapes
    rng = np.random.default_rng(109)
    for _ in range(14):
        ys, xs = np.nonzero((lv == 0) & (np.roll(lv, -1, 0) != 0))
        if len(xs) == 0: break
        k = rng.integers(len(xs)); x, y = xs[k], ys[k]; l = rng.integers(40, 160)
        out[y:y + l, x - 2:x + 2] = np.array([.07, .07, .08])
    return out

# ------------------------------------------------------------------ science
def blueprint():
    bg = np.ones((H, W, 3)) * np.array([.07, .27, .55])
    g1 = ((XX % 30) < 1.5) | ((YY % 30) < 1.5)
    g2 = ((XX % 150) < 2.5) | ((YY % 150) < 2.5)
    bg = lerp(bg, np.array([.3, .5, .78]), g1 * .35 + g2 * .4)
    lines = grow(E, 3)
    out = lerp(bg, np.array([.93, .96, 1.]), lines)
    im = img(out); d = ImageDraw.Draw(im)
    wc = (235, 242, 255); f = font(MONO, 26); fs = font(MONO, 22)
    def dim(a, b, label, off):
        d.line([a, b], fill=wc, width=2)
        for p, q in ((a, b), (b, a)):
            ang = math.atan2(q[1] - p[1], q[0] - p[0])
            for s in (-.4, .4):
                d.line([p, (p[0] + 18 * math.cos(ang + s), p[1] + 18 * math.sin(ang + s))], fill=wc, width=2)
        mx, my = (a[0] + b[0]) / 2 + off[0], (a[1] + b[1]) / 2 + off[1]
        d.text((mx, my), label, font=fs, fill=wc, anchor='mm')
    ys, xs = np.nonzero(M > .5)
    top = ys.min()
    dim((40, top), (40, H - 40), 'H 1:8', (30, 0))
    d.line([(560, 330), (760, 200)], fill=wc, width=2); d.text((770, 185), 'ROUND BLACK THIN-FRAME\nGLASSES  Ø 66', font=fs, fill=wc)
    d.line([(520, 150), (760, 90)], fill=wc, width=2); d.text((770, 70), 'HAIR: BLACK, WAVY,\nMIDDLE PART', font=fs, fill=wc)
    d.line([(820, 1180), (960, 1100)], fill=wc, width=2); d.text((900, 1060), 'SKETCHBOOK', font=fs, fill=wc)
    x0, y0 = W - 470, H - 210
    d.rectangle([x0, y0, W - 40, H - 40], outline=wc, width=3)
    for i, (k, v) in enumerate((('ID', 'ARJUN_027'), ('CLASS', '10TH  ROLL 27'), ('DRAWN', 'C++ / PY'), ('SHEET', '1 OF 1'))):
        d.text((x0 + 18, y0 + 18 + i * 38), f'{k:<6} {v}', font=f, fill=wc)
    return im

def thermal():
    heat = M * (.42 + .55 * skinness) - hairness * .15
    heat = blur(heat, 5) + .08 * blur(L, 4) * M + .06 * (1 - D) * M
    heat = np.clip(heat + .05 * noise(H, W, 9, 111), 0, 1)
    stops = np.array([[0, 0, .02], [.25, .05, .4], [.65, .1, .45], [.95, .35, .1], [1, .75, .1], [1, 1, .85]])
    x = heat * (len(stops) - 1); i = np.clip(x.astype(int), 0, len(stops) - 2); f = x - i
    out = stops[i] * (1 - f[..., None]) + stops[i + 1] * f[..., None]
    im = img(out); d = ImageDraw.Draw(im)
    wc = (240, 240, 240); f1 = font(MONO, 34)
    cy, cx = np.unravel_index(np.argmax(blur(skinness, 20)), skinness.shape)
    d.line([(cx - 40, cy), (cx + 40, cy)], fill=wc, width=3); d.line([(cx, cy - 40), (cx, cy + 40)], fill=wc, width=3)
    d.text((cx + 50, cy - 50), '36.4°C', font=f1, fill=wc)
    for k in range(10):
        c = tuple(int(v * 255) for v in stops[min(5, int(k / 9 * 5))])
        d.rectangle([W - 70, 100 + k * 50, W - 40, 150 + k * 50], fill=c)
    d.text((W - 80, 80), '38°', font=font(MONO, 26), fill=wc, anchor='rm'); d.text((W - 80, 610), '20°', font=font(MONO, 26), fill=wc, anchor='rm')
    return im

# ------------------------------------------------------------------ surreal
def doubleexposure():
    p = paper(np.array([.97, .95, .92]), 121, .03)
    # inside his silhouette: an evening over the school playground
    sky = lerp(np.array([1., .78, .45]), np.array([.85, .45, .55]), smooth(.55, .1, YY / H))
    sky = lerp(sky, np.array([.35, .3, .55]), smooth(.25, 0, YY / H))
    sun = np.exp(-((XX - W * .62) ** 2 + (YY - H * .5) ** 2) / (2 * 60 ** 2))
    sky = sky + np.array([1., .9, .6]) * sun[..., None] * .8
    trees = np.zeros((H, W), np.float32)
    rng = np.random.default_rng(127)
    for _ in range(22):
        cx, r = rng.uniform(0, W), rng.uniform(60, 130); cy = H * .62 - rng.uniform(0, 90)
        trees = np.maximum(trees, ((XX - cx) ** 2 + ((YY - cy) * 1.3) ** 2 < r * r).astype(np.float32))
        trees = np.maximum(trees, ((np.abs(XX - cx) < 10) & (YY > cy) & (YY < H * .74)).astype(np.float32))
    school = ((YY > H * .66) & (YY < H * .76)).astype(np.float32)
    ground = (YY > H * .74).astype(np.float32)
    scene = lerp(sky, np.array([.95, .82, .68]), school * .9)
    win = school * ((XX % 70) > 25) * ((YY % 40) > 18) * (YY > H * .675) * (YY < H * .745)
    scene = lerp(scene, np.array([.55, .55, .7]), win)
    scene = lerp(scene, np.array([.2, .24, .22]), trees)
    scene = lerp(scene, np.array([.85, .55, .38]), ground)
    feat = E * .85 + (1 - L) * .25 * (1 - hairness) + hairness * .55
    inside = scene * (1 - np.clip(feat, 0, .9))[..., None]
    soft = blur(M, 3) * smooth(H * .98, H * .7, YY)
    out = lerp(p, inside, soft)
    im = img(out); d = ImageDraw.Draw(im)
    for _ in range(9):
        x, y = rng.uniform(W * .6, W * .95), rng.uniform(H * .06, H * .3); s2 = rng.uniform(12, 26)
        d.line([(x - s2, y - s2 * .4), (x, y), (x + s2, y - s2 * .4)], fill=(40, 30, 40), width=4)
    return im

STYLES = {
    'watercolour': watercolour, 'oil': oil, 'pointillism': pointillism,
    'graphite': graphite, 'charcoal': charcoal, 'sumie': sumie, 'chalkboard': chalkboard,
    'woodcut': woodcut, 'popart': popart, 'riso': riso, 'ukiyoe': ukiyoe, 'manga': manga,
    'papercut': papercut, 'puppet': puppet,
    'crossstitch': crossstitch, 'stainedglass': stainedglass, 'mosaic': mosaic,
    'pixelart': pixelart, 'lowpoly': lowpoly, 'stencil': stencil,
    'blueprint': blueprint, 'thermal': thermal, 'doubleexposure': doubleexposure,
}

if __name__ == '__main__':
    names = sys.argv[1:] or list(STYLES)
    for n in names:
        save(n, STYLES[n]())
        print('pages/' + n + '.png')
    # the lit renders straight from C++
    if not sys.argv[1:]:
        for n in ('anime', 'cinema', 'noir', 'neon', 'clay', 'bronze', 'marble'):
            Image.open(os.path.join(P, n + '.png')).save(os.path.join(OUT, n + '.png'))
