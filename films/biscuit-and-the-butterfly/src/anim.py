"""Biscuit and the Butterfly: a 10 second 2D cartoon.

A golden puppy trots into a meadow, spots a butterfly, play-bows, jumps for it and misses. The butterfly
lands on his nose, he goes cross-eyed, sneezes it away, and wags happily.

Usage:  python3 anim.py video  | ffmpeg -f rawvideo -pix_fmt bgra -s 1920x1080 -r 30 -i - ...
        python3 anim.py frames 30,120,200 out_dir      -> PNG stills
        python3 anim.py events                          -> sound cue CSV on stdout
Every part of the dog is drawn from a pose computed from the clock; the ears use a small spring.
"""
import math, sys, os
import cairo

W, H, FPS, DUR = 1920, 1080, 30, 10.0
N = int(FPS * DUR)
GROUND = 880
STAND_Y = GROUND - 132
ZOOM, CAM_X = 1.6, 760

# ---------------- palette ----------------
def hexc(h):
    return tuple(int(h[i:i + 2], 16) / 255 for i in (0, 2, 4))
FUR, FUR_D, CREAM = hexc('e7a04e'), hexc('b8722f'), hexc('fde3b8')
EAR, OUT, NOSE = hexc('9a5a26'), hexc('3a2214'), hexc('2a1a14')
COLLAR, TAG, TONGUE, MOUTH = hexc('e2394f'), hexc('ffd23f'), hexc('ff7f8f'), hexc('7a2a2a')
LW = 5.0

# ---------------- easing ----------------
def clamp(v, a=0.0, b=1.0): return max(a, min(b, v))
def smooth(u): u = clamp(u); return u * u * (3 - 2 * u)
def ease(a, b, t): return smooth((t - a) / (b - a))
def lerp(a, b, u): return a + (b - a) * u
def window(a, b, c, d, t): return ease(a, b, t) * (1 - ease(c, d, t))
def rot(p, a):
    c, s = math.cos(a), math.sin(a)
    return (p[0] * c + p[1] * s, -p[0] * s + p[1] * c)  # y-down screen, positive a turns counter-clockwise
def add(a, b): return (a[0] + b[0], a[1] + b[1])
def sub(a, b): return (a[0] - b[0], a[1] - b[1])
def mul(a, k): return (a[0] * k, a[1] * k)

# ---------------- the clock ----------------
STOP = 2.4            # arrives
BOW0, BOW1 = 3.2, 4.15
CROUCH, TAKEOFF, LAND = 4.2, 4.45, 5.25
CHOMP = 4.86
HUH0, HUH1 = 5.55, 6.35
NOSE_LAND = 6.95
INHALE0, SNEEZE = 7.3, 7.9
HAPPY = 8.35
FADE0 = 9.45

V_TROT = 800 / 1.9    # px/s, constant until 1.4 s then a linear stop at STOP
def travel(t):
    if t < 1.4: return V_TROT * t
    u = min(t, STOP) - 1.4
    return V_TROT * 1.4 + V_TROT * (u - u * u / 2 / (STOP - 1.4))
def speed(t):
    if t < 1.4: return V_TROT
    return V_TROT * max(0.0, 1 - (t - 1.4) / (STOP - 1.4))
X0 = -100

# ---------------- the dog's pose ----------------
class Pose: pass

def jump_height(t):
    if TAKEOFF <= t <= LAND:
        u = (t - TAKEOFF) / (LAND - TAKEOFF)
        return 165 * 4 * u * (1 - u)
    return 0.0

def pose(t):
    P = Pose()
    d = travel(t)
    x = X0 + d + 40 * ease(TAKEOFF, LAND, t)
    sp = speed(t) / V_TROT
    gait = d / 150.0
    y = STAND_Y + 5 * math.cos(4 * math.pi * gait) * sp
    tilt, sx, sy = 0.0, 1.0, 1.0
    head_a, head_off = 0.0, (0.0, 0.0)
    # play bow, with a little bottom wiggle
    bow = window(BOW0, BOW0 + .3, BOW1 - .25, BOW1, t)
    tilt += -0.27 * bow + 0.05 * bow * math.sin(2 * math.pi * 5 * t)
    y += 22 * bow
    head_a += 0.38 * bow
    # crouch, flight and landing
    crouch = window(CROUCH, TAKEOFF - .05, TAKEOFF - .05, TAKEOFF + .02, t)
    y += 24 * crouch; sy *= 1 - .1 * crouch; sx *= 1 + .07 * crouch; tilt += .12 * crouch
    air = TAKEOFF <= t <= LAND
    if air:
        u = (t - TAKEOFF) / (LAND - TAKEOFF)
        y -= jump_height(t)
        tilt += lerp(.38, -.28, smooth(u))
        st = math.sin(math.pi * u)
        sy *= 1 + .1 * (1 - st) * (u < .5); sx *= 1 - .06 * (1 - st) * (u < .5)
        head_a += .25 * window(TAKEOFF, CHOMP - .15, CHOMP + .05, CHOMP + .3, t)
    land = window(LAND, LAND + .05, LAND + .1, LAND + .35, t)
    y += 18 * land; sy *= 1 - .13 * land; sx *= 1 + .08 * land
    # confused: head tilt
    huh = window(HUH0, HUH0 + .2, HUH1, HUH1 + .3, t)
    head_a += -.22 * huh
    # watching the butterfly come down onto the nose: head up a little
    head_a += .12 * window(6.3, 6.8, 7.2, 7.4, t)
    # inhale then sneeze
    inh = window(INHALE0, SNEEZE - .08, SNEEZE - .08, SNEEZE, t)
    head_a += .32 * inh; sy *= 1 + .05 * inh; sx *= 1 - .03 * inh
    tilt += .06 * inh
    sn = window(SNEEZE - .04, SNEEZE + .03, SNEEZE + .12, SNEEZE + .45, t)
    head_a += -.42 * sn; sy *= 1 - .12 * sn; sx *= 1 + .07 * sn; y += 14 * sn
    head_off = add(head_off, (16 * sn - 8 * inh, 10 * sn))
    # happy hops at the end
    hop = 0.0
    if t > HAPPY + .3:
        k = (t - HAPPY - .3) / .42
        if k < 2:
            hop = 46 * math.sin(math.pi * (k % 1))
            sy *= 1 + .05 * math.sin(math.pi * (k % 1))
    y -= hop
    P.x, P.y, P.tilt, P.sx, P.sy = x, y, tilt, sx, sy
    P.head_a, P.head_off = head_a, head_off
    P.jump = jump_height(t) + hop
    C = (x, y)
    def body(lx, ly): return add(C, rot((lx * sx, ly * sy), tilt))
    P.body = body
    shoulder, hip = body(72, 14), body(-74, 16)
    P.anchors = {'FN': add(shoulder, (8, 0)), 'FF': add(shoulder, (-12, -4)),
                 'HN': add(hip, (6, 0)), 'HF': add(hip, (-14, -4))}
    rest = {'FN': 6, 'FF': -14, 'HN': 4, 'HF': -16}
    offs = {'FN': 0.0, 'HF': 0.0, 'FF': .5, 'HN': .5}
    P.feet, P.contact = {}, {}
    for k, a in P.anchors.items():
        u = (gait + offs[k]) % 1.0
        if u < .5: rel, lift = 37.5 - 75 * (u / .5), 0.0
        else:
            v = (u - .5) / .5
            rel, lift = -37.5 + 75 * smooth(v), 26 * math.sin(math.pi * v)
        rx = (shoulder if k[0] == 'F' else hip)[0] + rest[k]
        foot = (rx + rel * sp, GROUND - lift * sp)
        if k[0] == 'F' and bow > 0:
            foot = (lerp(foot[0], rx + 34 + (k == 'FN') * 8, bow), GROUND)
        if air or hop > 0:
            u = (t - TAKEOFF) / (LAND - TAKEOFF) if air else .5
            if k[0] == 'F':
                lr = lerp_pt((44, 62), (14, 48), smooth(u * 2)) if u < .5 else lerp_pt((14, 48), (30, 92), smooth(u * 2 - 1))
            else:
                lr = lerp_pt((-58, 56), (-10, 48), smooth(u * 2)) if u < .5 else lerp_pt((-10, 48), (-6, 86), smooth(u * 2 - 1))
            if hop > 0 and not air:
                lr = (6 if k[0] == 'F' else -4, 104 - hop * .5)
            lr = (lr[0] - (12 if k[1] == 'F' else 0), lr[1])
            air_foot = add(a, rot(lr, tilt * .5))
            g = 1.0 if air else clamp(hop / 12)
            foot = (lerp(foot[0], air_foot[0], g), min(GROUND, lerp(foot[1], air_foot[1], g)))
        P.feet[k] = foot
        P.contact[k] = u
    # the head
    neck = body(96, -36)
    P.neck = neck
    P.hang = tilt + head_a
    P.head = add(add(body(112, -74), head_off), rot((0, 0), 0))
    P.head = add(neck, rot((22, -46), tilt + head_a * .6))
    P.head = add(P.head, head_off)
    # face
    P.mouth = .9 * window(4.55, 4.7, CHOMP - .03, CHOMP, t) + .55 * inh + .25 * window(HAPPY, HAPPY + .2, 20, 21, t)
    P.tongue = window(HAPPY, HAPPY + .25, 20, 21, t)
    P.blink = 0.0
    for b in (1.2, 3.0, 6.05):
        P.blink = max(P.blink, window(b, b + .05, b + .07, b + .14, t))
    P.squint = max(window(SNEEZE - .25, SNEEZE - .1, SNEEZE + .15, SNEEZE + .35, t), 0)
    P.happy_eyes = window(HAPPY + .1, HAPPY + .25, 20, 21, t)
    P.cross = window(NOSE_LAND - .1, NOSE_LAND + .08, INHALE0 + .2, SNEEZE - .25, t)
    P.brow = .7 * window(2.2, 2.45, 2.9, 3.2, t) + window(HUH0, HUH0 + .15, HUH1, HUH1 + .3, t) * .6 + P.cross * .5
    P.wag_amp = .22 + .3 * window(BOW0, BOW0 + .2, BOW1, BOW1 + .2, t) + .42 * ease(HAPPY, HAPPY + .2, t) + .2 * window(2.3, 2.5, 3.0, 3.3, t)
    P.wag_f = 2.2 + 3.2 * window(BOW0, BOW0 + .2, BOW1, BOW1 + .2, t) + 3.4 * ease(HAPPY, HAPPY + .2, t)
    P.ear_perk = .9 * window(2.2, 2.4, 2.9, 3.2, t) + .6 * P.cross + .5 * window(HUH0, HUH0 + .2, HUH1, HUH1 + .3, t)
    return P

def head_frame(P):
    a = P.tilt + P.head_a
    return lambda lx, ly: add(P.head, rot((lx, ly), a)), a

def nose_pos(P):
    hf, a = head_frame(P)
    return hf(100, 6)

# ---------------- the butterfly ----------------
def bezier(p, u):
    while len(p) > 1:
        p = [lerp(p[i][0], p[i + 1][0], u) for i in range(len(p) - 1)], [lerp(p[i][1], p[i + 1][1], u) for i in range(len(p) - 1)]
        p = list(zip(*p))
    return p[0]

def butterfly(t, P):
    """Returns (pos, flap angle 0..1 open, heading tilt)."""
    flap = abs(math.sin(t * 2 * math.pi * 6.5))
    jitter = (14 * math.sin(t * 3.1) + 6 * math.sin(t * 7.7), 12 * math.sin(t * 4.3 + 1) + 5 * math.sin(t * 9.1))
    hover = (960 + 50 * math.cos(t * 2.4), 560 + 34 * math.sin(t * 3.3))
    if t < 1.5:
        pos = (2200, 260)
    elif t < 3.0:
        pos = bezier([(2100, 260), (1500, 180), (1150, 650), hover], smooth((t - 1.5) / 1.5))
    elif t < 4.55:
        pos = hover
    elif t < 4.82:
        pos = bezier([hover, (930, 470), add(P.head, (60, -40))], smooth((t - 4.55) / .27) * .6)
    elif t < 5.4:
        start = bezier([hover, (930, 470), (900, 470)], .6)
        pos = bezier([start, (1000, 300), (1060, 260)], smooth((t - 4.82) / .58))
    elif t < 6.2:
        pos = (1060 + 70 * math.sin((t - 5.4) * 2.6), 260 + 30 * math.sin((t - 5.4) * 4))
    elif t < NOSE_LAND:
        n = add(nose_pos(P), (0, -20))
        start = (1060 + 70 * math.sin(.8 * 2.6), 260 + 30 * math.sin(.8 * 4))
        u = smooth((t - 6.2) / (NOSE_LAND - 6.2))
        pos = bezier([start, (1120, 420), (n[0] + 60, n[1] - 90), n], u)
        jitter = mul(jitter, 1 - u)
    elif t < SNEEZE:
        pos = add(nose_pos(P), (0, -20)); jitter = (0, 0)
        flap = .5 + .5 * math.cos((t - NOSE_LAND) * 2 * math.pi * 1.1)
    else:
        u = t - SNEEZE
        n0 = add(nose_pos(pose(SNEEZE)), (0, -20))
        pos = add(n0, (260 * (1 - math.exp(-u * 4)) + 220 * u, -300 * (1 - math.exp(-u * 3)) - 60 * u))
        jitter = mul(jitter, clamp(u))
        flap = abs(math.sin(t * 2 * math.pi * 9))
        return add(pos, jitter), flap, -.6 * math.exp(-u * 3) * math.sin(u * 30)
    return add(pos, jitter), flap, .15 * math.sin(t * 5)

# ---------------- drawing helpers ----------------
def fill_stroke(cr, fill, lw=LW, out=OUT):
    cr.set_source_rgb(*fill); cr.fill_preserve()
    cr.set_source_rgb(*out); cr.set_line_width(lw); cr.stroke()

def ellipse(cr, c, rx, ry, a=0.0):
    cr.save(); cr.translate(*c); cr.rotate(-a); cr.scale(rx, ry)
    cr.arc(0, 0, 1, 0, 2 * math.pi); cr.restore()

def limb(cr, a, b, w, col):
    cr.set_line_cap(cairo.LINE_CAP_ROUND)
    cr.set_source_rgb(*OUT); cr.set_line_width(w + 2 * LW)
    cr.move_to(*a); cr.line_to(*b); cr.stroke()
    cr.set_source_rgb(*col); cr.set_line_width(w)
    cr.move_to(*a); cr.line_to(*b); cr.stroke()

def paw(cr, p, col, a=0.0):
    ellipse(cr, add(p, (6, -4)), 21, 13, a); fill_stroke(cr, col)
    cr.set_source_rgb(*OUT); cr.set_line_width(2.5)
    for dx in (3, 11):
        q = add(p, (dx, -9)); cr.move_to(*q); cr.line_to(q[0], q[1] + 6); cr.stroke()

def tapered(cr, pts, w0, w1):
    """A closed ribbon along a polyline, width tapering from w0 to w1."""
    left, right = [], []
    n = len(pts)
    for i, p in enumerate(pts):
        q0, q1 = pts[max(0, i - 1)], pts[min(n - 1, i + 1)]
        dx, dy = q1[0] - q0[0], q1[1] - q0[1]; l = math.hypot(dx, dy) or 1
        nx, ny = -dy / l, dx / l
        w = lerp(w0, w1, i / (n - 1)) / 2
        left.append((p[0] + nx * w, p[1] + ny * w)); right.append((p[0] - nx * w, p[1] - ny * w))
    cr.move_to(*left[0])
    for p in left[1:]: cr.line_to(*p)
    tip = pts[-1]; cr.curve_to(left[-1][0], left[-1][1], tip[0] + (tip[0] - pts[-2][0]) * .8, tip[1] + (tip[1] - pts[-2][1]) * .8, *right[-1])
    for p in reversed(right): cr.line_to(*p)
    cr.close_path()

# ---------------- background ----------------
def make_background():
    bg = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
    cr = cairo.Context(bg)
    g = cairo.LinearGradient(0, 0, 0, GROUND)
    g.add_color_stop_rgb(0, *hexc('6fc0ef')); g.add_color_stop_rgb(1, *hexc('dff3ff'))
    cr.set_source(g); cr.paint()
    # sun
    rg = cairo.RadialGradient(260, 190, 40, 260, 190, 260)
    rg.add_color_stop_rgba(0, 1, .97, .75, .9); rg.add_color_stop_rgba(1, 1, .97, .75, 0)
    cr.set_source(rg); cr.paint()
    cr.arc(260, 190, 70, 0, 2 * math.pi); cr.set_source_rgb(*hexc('fff1a8')); cr.fill()
    # hills
    def hill(base, amp, freq, ph, col):
        cr.move_to(0, H)
        for x in range(0, W + 21, 20):
            cr.line_to(x, base - amp * (math.sin(x * freq + ph) * .6 + math.sin(x * freq * 2.3 + ph * 2) * .4))
        cr.line_to(W, H); cr.close_path(); cr.set_source_rgb(*col); cr.fill()
    hill(700, 60, .0035, 1.0, hexc('b9e1a0'))
    hill(780, 45, .0052, 2.5, hexc('94cf78'))
    # tree on the right
    cr.set_source_rgb(*hexc('8a5a3a')); cr.move_to(1650, GROUND - 40)
    cr.curve_to(1670, 700, 1660, 560, 1690, 470); cr.line_to(1730, 470)
    cr.curve_to(1720, 560, 1730, 700, 1760, GROUND - 40); cr.close_path(); cr.fill_preserve()
    cr.set_source_rgb(*OUT); cr.set_line_width(4); cr.stroke()
    for (x, y, r, c) in [(1600, 430, 110, '5fae4f'), (1820, 420, 120, '5fae4f'), (1700, 330, 140, '6fbe5c'),
                         (1590, 330, 90, '6fbe5c'), (1830, 300, 100, '78c865'), (1710, 470, 100, '5fae4f')]:
        cr.arc(x, y, r, 0, 2 * math.pi); cr.set_source_rgb(*hexc(c)); cr.fill_preserve()
        cr.set_source_rgb(*hexc('3f7f37')); cr.set_line_width(4); cr.stroke()
    for (x, y) in [(1640, 300), (1760, 380), (1830, 260), (1680, 430)]:
        cr.arc(x, y, 12, 0, 2 * math.pi); cr.set_source_rgb(*hexc('e2394f')); cr.fill()
    # ground
    cr.rectangle(0, GROUND - 30, W, H); cr.set_source_rgb(*hexc('6fbf55')); cr.fill()
    g = cairo.LinearGradient(0, GROUND - 30, 0, H)
    g.add_color_stop_rgba(0, 1, 1, 1, .12); g.add_color_stop_rgba(1, 0, .2, 0, .15)
    cr.rectangle(0, GROUND - 30, W, H); cr.set_source(g); cr.fill()
    import random
    rnd = random.Random(4)
    for i in range(170):
        x, y = rnd.uniform(0, W), rnd.uniform(GROUND - 20, H)
        cr.set_source_rgb(*hexc(rnd.choice(['4fa043', '5aad48', '87cf6a']))); cr.set_line_width(4)
        cr.set_line_cap(cairo.LINE_CAP_ROUND)
        for dx in (-8, 0, 8):
            cr.move_to(x + dx * .4, y); cr.curve_to(x + dx * .5, y - 10, x + dx, y - 16, x + dx * 1.5, y - 20); cr.stroke()
    for i in range(38):
        x, y = rnd.uniform(0, W), rnd.uniform(GROUND - 10, H - 20)
        col = rnd.choice(['ffffff', 'ffd23f', 'ff9fb8'])
        for k in range(5):
            a = k * 2 * math.pi / 5
            cr.arc(x + 9 * math.cos(a), y + 9 * math.sin(a), 6, 0, 2 * math.pi)
            cr.set_source_rgb(*hexc(col)); cr.fill()
        cr.arc(x, y, 5, 0, 2 * math.pi); cr.set_source_rgb(*hexc('f5a623')); cr.fill()
    return bg

def clouds(cr, t):
    for (x0, y, s, v) in [(300, 150, 1.0, 18), (900, 110, .8, 12), (1450, 190, 1.15, 15), (2100, 140, .9, 20)]:
        x = (x0 - v * t + 300) % (W + 600) - 300
        cr.set_source_rgba(1, 1, 1, .95)
        for dx, dy, r in [(-60, 10, 42), (-10, -12, 56), (50, 4, 46), (95, 18, 32), (10, 24, 40)]:
            cr.arc(x + dx * s, y + dy * s, r * s, 0, 2 * math.pi); cr.fill()

# ---------------- drawing the dog ----------------
class Ear:
    def __init__(self): self.a, self.v = 0.0, 0.0
    def step(self, target, acc, dt):
        for _ in range(4):
            h = dt / 4
            f = -110 * (self.a - target) - 9 * self.v + acc * .0016
            self.v += f * h; self.a += self.v * h

def draw_ear(cr, P, hf, ha, anchor, swing, col, length=78, width=40):
    a = ha - math.pi / 2 - .35 + swing   # hanging down and back
    base = hf(*anchor)
    d = (math.cos(a), -math.sin(a)); nrm = (-d[1], d[0])
    tip = add(base, mul(d, length))
    cr.move_to(*add(base, mul(nrm, width * .35)))
    cr.curve_to(*add(add(base, mul(d, length * .4)), mul(nrm, width * .75)),
                *add(add(base, mul(d, length * .95)), mul(nrm, width * .55)), *tip)
    cr.curve_to(*add(add(base, mul(d, length * 1.05)), mul(nrm, -width * .5)),
                *add(add(base, mul(d, length * .4)), mul(nrm, -width * .65)), *add(base, mul(nrm, -width * .35)))
    cr.close_path(); fill_stroke(cr, col)

def draw_eye(cr, c, rx, ry, look, P, near):
    if P.happy_eyes > .5:
        cr.set_source_rgb(*OUT); cr.set_line_width(5.5); cr.set_line_cap(cairo.LINE_CAP_ROUND)
        cr.move_to(c[0] - rx * .9, c[1] + 3); cr.curve_to(c[0] - rx * .5, c[1] - ry * .9, c[0] + rx * .5, c[1] - ry * .9, c[0] + rx * .9, c[1] + 3)
        cr.stroke(); return
    shut = max(P.blink, P.squint)
    if shut > .85:
        cr.set_source_rgb(*OUT); cr.set_line_width(5); cr.set_line_cap(cairo.LINE_CAP_ROUND)
        if P.squint > .85:   # tight >< squeeze
            s = 1 if near else -1
            cr.move_to(c[0] - rx, c[1] - ry * .5); cr.line_to(c[0] + rx * .6, c[1]); cr.line_to(c[0] - rx, c[1] + ry * .5)
        else:
            cr.move_to(c[0] - rx, c[1]); cr.curve_to(c[0] - rx * .4, c[1] + ry * .5, c[0] + rx * .4, c[1] + ry * .5, c[0] + rx, c[1])
        cr.stroke(); return
    k = 1 - shut
    ellipse(cr, c, rx, ry * k); fill_stroke(cr, (1, 1, 1), 4)
    cr.save(); ellipse(cr, c, rx, ry * k); cr.clip()
    p = add(c, look)
    ellipse(cr, p, rx * .62, ry * .62); cr.set_source_rgb(*NOSE); cr.fill()
    ellipse(cr, add(p, (-rx * .2, -ry * .25)), rx * .22, ry * .2); cr.set_source_rgb(1, 1, 1); cr.fill()
    cr.restore()

def draw_dog(cr, P, t, ears, butterfly_pos):
    # shadow
    s = 1 / (1 + P.jump / 260)
    ellipse(cr, (P.x + 10, GROUND + 4), 150 * s, 16 * s); cr.set_source_rgba(0, .25, 0, .25 * s); cr.fill()
    # far legs
    for k in ('FF', 'HF'):
        limb(cr, P.anchors[k], P.feet[k], 34, FUR_D); paw(cr, P.feet[k], FUR_D)
    # tail
    base = P.body(-112, -26)
    wag = P.wag_amp * math.sin(2 * math.pi * P.wag_f * t)
    a0 = P.tilt + math.radians(130) + wag
    pts, p, a = [], base, a0
    for i in range(9):
        pts.append(p); p = add(p, (math.cos(a) * 11, -math.sin(a) * 11)); a -= .07 + .15 * wag
    tapered(cr, pts, 26, 12); fill_stroke(cr, FUR)
    # body and belly
    ellipse(cr, (P.x, P.y), 122 * P.sx, 68 * P.sy, P.tilt); fill_stroke(cr, FUR)
    cr.save(); ellipse(cr, (P.x, P.y), 122 * P.sx - 3, 68 * P.sy - 3, P.tilt); cr.clip()
    ellipse(cr, P.body(18, 58), 92 * P.sx, 34 * P.sy, P.tilt); cr.set_source_rgb(*CREAM); cr.fill()
    cr.restore()
    # near legs
    for k in ('HN', 'FN'):
        limb(cr, P.anchors[k], P.feet[k], 36, FUR); paw(cr, P.feet[k], CREAM)
    ellipse(cr, P.body(62, 12), 30 * P.sx, 34 * P.sy, P.tilt); cr.set_source_rgb(*FUR); cr.fill()
    # cover the near leg tops with a thigh and a shoulder so they join the body
    ellipse(cr, P.body(-70, 10), 50 * P.sx, 46 * P.sy, P.tilt + .2); cr.set_source_rgb(*FUR); cr.fill()
    cr.set_source_rgb(*OUT); cr.set_line_width(LW)
    cr.save(); cr.translate(*P.body(-70, 10)); cr.rotate(-P.tilt - .2); cr.scale(50 * P.sx, 46 * P.sy)
    cr.arc(0, 0, 1, math.radians(200), math.radians(340)); cr.restore(); cr.stroke()
    # head
    hf, ha = head_frame(P)
    draw_ear(cr, P, hf, ha, (12, -46), ears[1].a * .7 - .25 * P.ear_perk, EAR, 64, 34)        # far ear
    ellipse(cr, P.neck, 46, 50, P.tilt); cr.set_source_rgb(*FUR); cr.fill()
    # collar
    c0, c1 = P.body(70, -66), P.body(104, 0)
    cr.set_line_cap(cairo.LINE_CAP_ROUND)
    limb(cr, c0, c1, 14, COLLAR)
    tag = add(lerp_pt(c0, c1, .8), (6, 16))
    cr.arc(*tag, 10, 0, 2 * math.pi); fill_stroke(cr, TAG, 3.5)
    # skull, cheeks and muzzle
    ellipse(cr, hf(0, 0), 70, 64, ha); fill_stroke(cr, FUR)
    ellipse(cr, hf(58, 22), 50, 33, ha - .05); fill_stroke(cr, CREAM)
    # mouth
    m = P.mouth
    if m > .05:
        cr.move_to(*hf(48, 40))
        cr.curve_to(*hf(58, 40 + 40 * m), *hf(88, 40 + 40 * m), *hf(98, 34))
        cr.close_path(); fill_stroke(cr, MOUTH, 4)
        if P.tongue > .05 or m > .3:
            cr.save(); cr.move_to(*hf(48, 40)); cr.curve_to(*hf(58, 40 + 40 * m), *hf(88, 40 + 40 * m), *hf(98, 34)); cr.close_path(); cr.clip()
            ellipse(cr, hf(70, 40 + 30 * m), 20, 13, ha); cr.set_source_rgb(*TONGUE); cr.fill(); cr.restore()
    if P.tongue > .05:
        tl = 30 * P.tongue
        cr.move_to(*hf(60, 44)); cr.curve_to(*hf(58, 44 + tl), *hf(84, 44 + tl), *hf(82, 42))
        cr.close_path(); fill_stroke(cr, TONGUE, 4)
        cr.set_source_rgb(*hexc('d95466')); cr.set_line_width(3)
        cr.move_to(*hf(71, 46)); cr.line_to(*hf(71, 40 + tl * .7)); cr.stroke()
    # smile line
    cr.set_source_rgb(*OUT); cr.set_line_width(4.5); cr.set_line_cap(cairo.LINE_CAP_ROUND)
    cr.move_to(*hf(98, 16)); cr.line_to(*hf(98, 30))
    cr.move_to(*hf(98, 30)); cr.curve_to(*hf(92, 40), *hf(80, 40), *hf(74, 32)); cr.stroke()
    # nose
    ellipse(cr, hf(100, 8), 17, 12, ha); fill_stroke(cr, NOSE, 4)
    ellipse(cr, hf(96, 3), 6, 3.5, ha); cr.set_source_rgba(1, 1, 1, .7); cr.fill()
    # eyes: pupils follow the butterfly, or cross toward the nose
    eye_n, eye_f = hf(26, -14), hf(56, -18)
    def look(e, r):
        d = sub(butterfly_pos, e); l = math.hypot(*d) or 1
        return mul(d, r / l)
    ln, lf = look(eye_n, 6), look(eye_f, 5)
    cn, cf = rot((8, 7), ha), rot((-8, 7), ha)
    ln = (lerp(ln[0], cn[0], P.cross), lerp(ln[1], cn[1], P.cross))
    lf = (lerp(lf[0], cf[0], P.cross), lerp(lf[1], cf[1], P.cross))
    draw_eye(cr, eye_f, 12, 16, lf, P, False)
    draw_eye(cr, eye_n, 15, 19, ln, P, True)
    # brows
    cr.set_source_rgb(*hexc('9a5a26')); cr.set_line_width(6); cr.set_line_cap(cairo.LINE_CAP_ROUND)
    b = 8 * P.brow
    cr.move_to(*hf(14, -38 - b)); cr.curve_to(*hf(20, -44 - b), *hf(32, -44 - b), *hf(38, -40 - b * .6)); cr.stroke()
    cr.move_to(*hf(48, -42 - b * .7)); cr.curve_to(*hf(54, -46 - b), *hf(62, -46 - b), *hf(66, -42 - b * .5)); cr.stroke()
    # cheek blush
    ellipse(cr, hf(36, 18), 12, 7, ha); cr.set_source_rgba(1, .45, .5, .35); cr.fill()
    # near ear, over the head
    draw_ear(cr, P, hf, ha, (-26, -40), ears[0].a - .5 * P.ear_perk, EAR, 84, 44)
    # top tuft
    cr.move_to(*hf(-6, -58)); cr.curve_to(*hf(0, -84), *hf(16, -78), *hf(12, -62))
    cr.curve_to(*hf(22, -80), *hf(34, -72), *hf(28, -58)); fill_stroke(cr, FUR, 4)

def lerp_pt(a, b, u): return (lerp(a[0], b[0], u), lerp(a[1], b[1], u))

def draw_butterfly(cr, pos, flap, tilt):
    cr.save(); cr.translate(*pos); cr.rotate(tilt)
    open_ = .18 + .82 * flap
    for side in (-1, 1):
        cr.save(); cr.scale(side * open_, 1)
        cr.move_to(0, -2); cr.curve_to(20, -46, 52, -34, 40, -6); cr.close_path(); fill_stroke(cr, hexc('ff8a2a'), 3)
        cr.move_to(0, 2); cr.curve_to(30, 10, 34, 36, 12, 30); cr.close_path(); fill_stroke(cr, hexc('9b5de5'), 3)
        cr.arc(28, -22, 6, 0, 2 * math.pi); cr.set_source_rgb(1, 1, 1); cr.fill()
        cr.restore()
    ellipse(cr, (0, 2), 4, 16); fill_stroke(cr, OUT, 1)
    cr.set_source_rgb(*OUT); cr.set_line_width(2)
    for s in (-1, 1):
        cr.move_to(0, -12); cr.curve_to(4 * s, -24, 10 * s, -28, 13 * s, -30); cr.stroke()
    cr.restore()

def comic_text(cr, text, pos, size, angle=0.0, scale=1.0, alpha=1.0, fill=(1, 1, 1)):
    cr.save(); cr.translate(*pos); cr.rotate(angle); cr.scale(scale, scale)
    cr.select_font_face('DejaVu Sans', cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
    cr.set_font_size(size); ext = cr.text_extents(text)
    cr.move_to(-ext.width / 2 - ext.x_bearing, ext.height / 2)
    cr.text_path(text); cr.set_line_join(cairo.LINE_JOIN_ROUND)
    cr.set_source_rgba(*OUT, alpha); cr.set_line_width(10); cr.stroke_preserve()
    cr.set_source_rgba(*fill, alpha); cr.fill()
    cr.restore()

def heart(cr, c, s, alpha):
    cr.save(); cr.translate(*c); cr.scale(s, s)
    cr.move_to(0, 10); cr.curve_to(-30, -12, -14, -34, 0, -18); cr.curve_to(14, -34, 30, -12, 0, 10)
    cr.close_path(); cr.set_source_rgba(*hexc('ff4f6d'), alpha); cr.fill_preserve()
    cr.set_source_rgba(*OUT, alpha); cr.set_line_width(3 / s * 1.2); cr.stroke(); cr.restore()

def effects(cr, P, t):
    hf, ha = head_frame(P)
    # attention lines when he first spots it
    a = window(2.2, 2.3, 2.6, 2.8, t)
    if a > 0:
        cr.set_source_rgba(*OUT, a); cr.set_line_width(5); cr.set_line_cap(cairo.LINE_CAP_ROUND)
        for ang in (-.5, 0, .5):
            p = hf(10, -96); d = (math.sin(ang), -math.cos(ang))
            cr.move_to(*add(p, mul(d, 10))); cr.line_to(*add(p, mul(d, 34))); cr.stroke()
    # chomp
    c = window(CHOMP - .02, CHOMP + .02, CHOMP + .18, CHOMP + .3, t)
    if c > 0: comic_text(cr, 'CHOMP!', add(hf(90, -20), (120, 10)), 54, -.15, .8 + .3 * c, c, hexc('ffd23f'))
    # question mark
    q = window(HUH0 + .05, HUH0 + .2, HUH1, HUH1 + .2, t)
    if q > 0: comic_text(cr, '?', add(hf(-10, -110), (0, -8 * math.sin(t * 6))), 96, .15 * math.sin(t * 3), .6 + .4 * q, q)
    # inhale "ah... ah..."
    i1 = window(INHALE0 + .05, INHALE0 + .15, SNEEZE - .05, SNEEZE, t)
    if i1 > 0:
        txt = 'ah...' if t < INHALE0 + .3 else 'ah... ah...'
        comic_text(cr, txt, add(hf(40, -120), (40, 0)), 44, -.08, 1, i1, hexc('fff4dc'))
    # sneeze burst
    s = window(SNEEZE, SNEEZE + .04, SNEEZE + .45, SNEEZE + .65, t)
    if s > 0:
        n = hf(118, 10)
        comic_text(cr, 'ACHOO!', add(n, (170, -120)), 86, -.12, .7 + .35 * ease(SNEEZE, SNEEZE + .12, t), s, hexc('8fe3ff'))
        cr.set_line_cap(cairo.LINE_CAP_ROUND)
        u = ease(SNEEZE, SNEEZE + .4, t)
        for k, ang in enumerate((-.55, -.25, .05, .35, .6)):
            d = (math.cos(ang), math.sin(ang))
            cr.set_source_rgba(*OUT, s); cr.set_line_width(6)
            cr.move_to(*add(n, mul(d, 30 + 60 * u))); cr.line_to(*add(n, mul(d, 70 + 90 * u))); cr.stroke()
        for k in range(6):
            ang = -.6 + .25 * k; d = (math.cos(ang), math.sin(ang))
            p = add(n, mul(d, 40 + 200 * u * (0.7 + .1 * k)))
            cr.arc(*p, 6 + 2 * (k % 3), 0, 2 * math.pi); cr.set_source_rgba(.75, .92, 1, s); cr.fill_preserve()
            cr.set_source_rgba(*OUT, s); cr.set_line_width(2.5); cr.stroke()
    # hearts at the end
    for k, t0 in enumerate((HAPPY + .2, HAPPY + .55, HAPPY + .9)):
        u = (t - t0) / 1.1
        if 0 < u < 1:
            p = add(hf(0, -100), (-30 + 50 * k + 18 * math.sin(u * 6 + k), -160 * u))
            heart(cr, p, .9 + .5 * smooth(u * 3), 1 - smooth((u - .6) / .4))
    # motion lines while trotting in
    if t < 1.9:
        cr.set_source_rgba(1, 1, 1, .8 * (1 - ease(1.2, 1.9, t))); cr.set_line_width(6); cr.set_line_cap(cairo.LINE_CAP_ROUND)
        for k, dy in enumerate((-40, 0, 40)):
            x = P.x - 170 - 20 * k
            cr.move_to(x, P.y + dy); cr.line_to(x - 60, P.y + dy); cr.stroke()

def render(frames=None, outdir=None):
    bg = make_background()
    surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
    ears = [Ear(), Ear()]
    prev_vy = 0.0; prev_head = None
    dt = 1 / FPS
    for f in range(N):
        t = f / FPS
        P = pose(t)
        hy = P.head[1]
        vy = 0.0 if prev_head is None else (hy - prev_head) / dt
        acc = (vy - prev_vy) / dt if prev_head is not None else 0.0
        prev_head, prev_vy = hy, vy
        ears[0].step(0.0, acc, dt); ears[1].step(0.0, acc, dt)
        if frames is not None and f not in frames: continue
        cr = cairo.Context(surf)
        cr.set_source_surface(bg); cr.paint()
        clouds(cr, t)
        bpos, flap, btilt = butterfly(t, P)
        cr.save()   # the camera: a 1.6x zoom anchored on the ground line, so feet stay on the grass
        cr.translate(CAM_X, GROUND); cr.scale(ZOOM, ZOOM); cr.translate(-CAM_X, -GROUND)
        draw_dog(cr, P, t, ears, bpos)
        draw_butterfly(cr, bpos, flap, btilt)
        effects(cr, P, t)
        cr.restore()
        fade = ease(FADE0, DUR, t) + (1 - ease(0, .35, t))
        if fade > 0:
            cr.set_source_rgba(1, .98, .92, min(1, fade)); cr.paint()
        if fade < 1 and t > FADE0:
            pass
        surf.flush()
        if frames is None:
            sys.stdout.buffer.write(bytes(surf.get_data()))
        else:
            surf.write_to_png(os.path.join(outdir, f'frame-{f:03d}.png'))

def events():
    """Sound cues: footfalls while trotting plus the story beats."""
    out = []
    last = {}
    for f in range(N):
        t = f / FPS; P = pose(t)
        for k, u in P.contact.items():
            if k in last and t < STOP and u < last[k] and speed(t) > 60:
                out.append((t, 'step', speed(t) / V_TROT))
            last[k] = u
    for t, name in [(2.22, 'spot'), (TAKEOFF, 'boing'), (CHOMP, 'chomp'), (LAND, 'land'), (HUH0 + .1, 'huh'),
                    (NOSE_LAND, 'perch'), (INHALE0, 'inhale'), (SNEEZE, 'sneeze'), (HAPPY + .2, 'happy'),
                    (HAPPY + .3, 'hop'), (HAPPY + .72, 'hop')]:
        out.append((t, name, 1.0))
    for t, n, v in sorted(out): print(f'{t:.4f},{n},{v:.3f}')

if __name__ == '__main__':
    mode = sys.argv[1] if len(sys.argv) > 1 else 'video'
    if mode == 'video': render()
    elif mode == 'frames':
        fr = set(int(x) for x in sys.argv[2].split(',')); os.makedirs(sys.argv[3], exist_ok=True)
        render(fr, sys.argv[3])
    elif mode == 'events': events()
