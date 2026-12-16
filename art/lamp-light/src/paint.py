"""Lamp Light: a painted anime-style portrait drawn entirely in code (pycairo + numpy).
Every shape below is a curve written by hand; no image model, no photo, no traced artwork.
Usage: python3 src/paint.py out.png [width]"""
import sys, math, random
import cairo, numpy as np
from PIL import Image, ImageFilter

OUT = sys.argv[1] if len(sys.argv) > 1 else 'build/lamp-light.png'
W, H = 1920, 1080
rng = random.Random(7)

def hexc(h, a=1.0):
    h = h.lstrip('#'); return (int(h[0:2], 16)/255, int(h[2:4], 16)/255, int(h[4:6], 16)/255, a)

# ---------- curve helpers ----------
def smooth(ctx, pts, closed=True, tension=1.0):
    """Catmull-Rom spline through pts, as cubic beziers."""
    n = len(pts)
    P = (lambda i: pts[i % n]) if closed else (lambda i: pts[max(0, min(n-1, i))])
    ctx.move_to(*pts[0])
    for i in range(n if closed else n-1):
        p0, p1, p2, p3 = P(i-1), P(i), P(i+1), P(i+2)
        c1 = (p1[0] + (p2[0]-p0[0])/6*tension, p1[1] + (p2[1]-p0[1])/6*tension)
        c2 = (p2[0] - (p3[0]-p1[0])/6*tension, p2[1] - (p3[1]-p1[1])/6*tension)
        ctx.curve_to(*c1, *c2, *p2)
    if closed: ctx.close_path()

def bez(p0, p1, p2, p3, t):
    u = 1-t
    return (u**3*p0[0]+3*u*u*t*p1[0]+3*u*t*t*p2[0]+t**3*p3[0], u**3*p0[1]+3*u*u*t*p1[1]+3*u*t*t*p2[1]+t**3*p3[1])

def ribbon(ctx, p0, p1, p2, p3, w0, w1, steps=40, wfn=None):
    """A tapered stroke along a cubic: width w0 at the root to w1 at the tip."""
    L, R = [], []
    for i in range(steps+1):
        t = i/steps
        a = bez(p0, p1, p2, p3, max(0, t-.01)); b = bez(p0, p1, p2, p3, min(1, t+.01))
        dx, dy = b[0]-a[0], b[1]-a[1]; d = math.hypot(dx, dy) or 1
        nx, ny = -dy/d, dx/d
        w = (wfn(t) if wfn else w0 + (w1-w0)*t) * .5
        c = bez(p0, p1, p2, p3, t)
        L.append((c[0]+nx*w, c[1]+ny*w)); R.append((c[0]-nx*w, c[1]-ny*w))
    ctx.move_to(*L[0])
    for p in L[1:]: ctx.line_to(*p)
    for p in reversed(R): ctx.line_to(*p)
    ctx.close_path()

def ink(ctx, p0, p1, p2, p3, w, col=(0.05, .05, .12, 1), taper=(.15, .15)):
    a, b = taper
    ribbon(ctx, p0, p1, p2, p3, 0, 0, wfn=lambda t: w*min(1, t/a if a else 1, (1-t)/b if b else 1))
    ctx.set_source_rgba(*col); ctx.fill()

def lin(x0, y0, x1, y1, stops):
    g = cairo.LinearGradient(x0, y0, x1, y1)
    for o, c in stops: g.add_color_stop_rgba(o, *c)
    return g

def rad(x, y, r, stops, r0=0):
    g = cairo.RadialGradient(x, y, r0, x, y, r)
    for o, c in stops: g.add_color_stop_rgba(o, *c)
    return g

def surf():
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H); return s, cairo.Context(s)

def to_np(s):
    a = np.ndarray((H, W, 4), np.uint8, s.get_data()).astype(np.float32)/255
    rgb = a[..., [2, 1, 0]]; al = a[..., 3:4]
    return rgb, al   # premultiplied rgb

def blur(rgb, r):
    im = Image.fromarray((np.clip(rgb, 0, 1)*255).astype(np.uint8)); return np.asarray(im.filter(ImageFilter.GaussianBlur(r))).astype(np.float32)/255

def _box(x, r, axis):
    """Box filter of radius r along an axis, via cumulative sums (edges clamped)."""
    pad = [(0, 0)]*x.ndim; pad[axis] = (r+1, r)
    xp = np.pad(x, pad, mode='edge'); cs = np.cumsum(xp, axis=axis)
    n = x.shape[axis]
    hi = np.take(cs, range(2*r+1, 2*r+1+n), axis=axis); lo = np.take(cs, range(0, n), axis=axis)
    return (hi-lo)/(2*r+1)

def blurf(x, r):
    """Approximate gaussian blur: three box passes per axis."""
    k = max(1, int(round(r*.6)))
    for _ in range(3):
        x = _box(x, k, 0); x = _box(x, k, 1)
    return x

# =====================================================================
# 1. Background: a palace courtyard at dusk, lamps and fire, thrown out of focus
# =====================================================================
def background():
    s, c = surf()
    c.set_source(lin(0, 0, 0, H, [(0, hexc('#1c1a2c')), (.45, hexc('#5a3a4e')), (.7, hexc('#c0606a')), (1, hexc('#e08a6a'))])); c.paint()
    # far sky glow, left, low
    c.set_source(rad(300, 760, 700, [(0, hexc('#ff9a7a', .8)), (1, hexc('#ff9a7a', 0))])); c.paint()
    # stone arcade: columns and arches, warm-lit from the fires
    stone = hexc('#5b3a2a'); dark = hexc('#2a1c1c')
    for x0, w, top in [(-120, 180, 60), (380, 150, 80), (1480, 220, 40), (1830, 200, 70)]:
        c.rectangle(x0, top, w, H); c.set_source(lin(x0, 0, x0+w, 0, [(0, dark), (.5, stone), (1, dark)])); c.fill()
    # arches between columns (only their soffits show)
    for cx, r, y in [(240, 230, 380), (1000, 520, 330), (1640, 150, 330)]:
        c.new_path(); c.arc(cx, y, r+60, math.pi, 2*math.pi); c.arc_negative(cx, y, r, 2*math.pi, math.pi); c.close_path()
        c.set_source(lin(0, y-r-60, 0, y, [(0, hexc('#3c2620')), (1, hexc('#7a4a32'))])); c.fill()
    # lintel / roof beam across the top
    c.rectangle(0, 0, W, 90); c.set_source(lin(0, 0, 0, 90, [(0, hexc('#120c10')), (1, hexc('#3a2420'))])); c.fill()
    # carved bands on columns
    for x0, w in [(1480, 220), (380, 150)]:
        for y in range(150, H, 120):
            c.rectangle(x0, y, w, 14); c.set_source_rgba(*hexc('#8a5a3a', .7)); c.fill()
    # fires and lamps (bright cores; bloom later spreads them)
    for x, y, r, col in [(1560, 640, 70, '#ffb050'), (1700, 420, 60, '#ff9a40'), (1600, 880, 90, '#ffa040'),
                         (150, 640, 55, '#ffb060'), (470, 520, 35, '#ffc070'), (1850, 760, 80, '#ff8a30')]:
        c.set_source(rad(x, y, r*3, [(0, hexc(col, .9)), (.3, hexc(col, .5)), (1, hexc(col, 0))])); c.paint()
        for k in range(6):   # tongues of flame
            c.new_path(); ox = (k-2.5)*r*.25; hh = r*(1.2+rng.random()*1.2)
            smooth(c, [(x+ox-r*.25, y+r*.4), (x+ox+r*.3*rng.uniform(-1, 1), y-hh*.5), (x+ox+rng.uniform(-.3, .3)*r, y-hh), (x+ox+r*.25, y+r*.4)])
            c.set_source_rgba(1, .85, .5, .55); c.fill()
    s.flush(); rgb, _ = to_np(s)
    rgb = blurf(rgb, 14)
    # bokeh discs: out-of-focus lamps and sparks, hard-edged with a brighter rim, as a real lens draws them
    b, bc = surf()
    for i in range(70):
        x = rng.choice([rng.uniform(1350, W), rng.uniform(0, 620)]); y = rng.uniform(150, H)
        r = rng.uniform(8, 38); col = rng.choice(['#ffb060', '#ff9050', '#ffd090', '#ff7a5a'])
        a = rng.uniform(.15, .45)
        bc.new_path(); bc.arc(x, y, r, 0, 2*math.pi)
        bc.set_source(rad(x, y, r, [(0, hexc(col, a*.6)), (.85, hexc(col, a*.8)), (1, hexc(col, a))])); bc.fill()
    b.flush(); brgb, ba = to_np(b)
    rgb = rgb*(1-ba*.6) + blurf(brgb, 1.5)*1.0
    return rgb

# =====================================================================
# 2. The figure
# =====================================================================
SKIN = hexc('#4a6fb8'); SKIN_SH = hexc('#2b3f7e'); SKIN_DEEP = hexc('#1d2a5c'); SKIN_HI = hexc('#7d9ee0')
RIM = hexc('#ffb48a'); LINE = hexc('#0c0f24'); HAIR = hexc('#10142e'); HAIR_HI = hexc('#3a4f9a')
GOLD = hexc('#d9a640'); GOLD_SH = hexc('#7a5418'); GOLD_HI = hexc('#fff0b0')

# head geometry (pixels). The head turns a little to the viewer's left; light comes from the right.
FACE = [(925, 300), (926, 380), (936, 455), (962, 532), (1012, 598), (1058, 636), (1088, 644), (1122, 634),
        (1180, 598), (1232, 532), (1256, 450), (1263, 375), (1262, 300), (1240, 215), (1100, 175), (955, 215)]
EYE_L = (1003, 415); EYE_R = (1170, 415)

def body(c):
    # shoulders and chest
    c.new_path()
    smooth(c, [(985, 570), (975, 700), (880, 765), (680, 805), (520, 885), (450, 1080), (1780, 1080), (1730, 900),
               (1530, 805), (1310, 765), (1222, 700), (1215, 570)], closed=True)
    c.set_source(lin(450, 0, 1780, 0, [(0, SKIN_DEEP), (.4, SKIN_SH), (.62, SKIN), (.9, SKIN), (1, SKIN_SH)])); c.fill_preserve()
    c.save(); c.clip()
    # neck shadow cast by the jaw
    c.new_path(); smooth(c, [(970, 560), (1090, 690), (1225, 600), (1235, 720), (1100, 775), (965, 720)])
    c.set_source_rgba(*SKIN_DEEP[:3], .85); c.fill()
    # sternocleidomastoid and collarbone hints in cel shadow
    c.new_path(); smooth(c, [(995, 690), (1050, 765), (1040, 805), (965, 772)]); c.set_source_rgba(*SKIN_SH[:3], .9); c.fill()
    c.new_path(); smooth(c, [(760, 830), (960, 805), (1060, 818), (960, 838), (780, 860)]); c.set_source_rgba(*SKIN_SH[:3], .8); c.fill()
    c.new_path(); smooth(c, [(1150, 818), (1330, 805), (1500, 830), (1330, 842), (1160, 835)]); c.set_source_rgba(*SKIN_SH[:3], .7); c.fill()
    # pectoral shadow
    c.new_path(); smooth(c, [(560, 1080), (640, 960), (900, 935), (1070, 975), (1090, 1080)]); c.set_source_rgba(*SKIN_SH[:3], .6); c.fill()
    # warm rim light on the right shoulder and neck
    c.new_path(); smooth(c, [(1218, 660), (1225, 700), (1310, 763), (1530, 803), (1735, 905), (1785, 1080), (1768, 1080), (1720, 918),
                           (1528, 815), (1305, 773), (1214, 708), (1210, 660)])
    c.set_source_rgba(*RIM[:3], .7); c.fill()
    # cool sky fill on the left shoulder edge
    c.new_path(); smooth(c, [(452, 1080), (520, 880), (680, 800), (900, 765), (895, 778), (690, 822), (545, 900), (480, 1080)])
    c.set_source_rgba(.75, .55, .75, .7); c.fill()
    c.restore()
    c.new_path()
    smooth(c, [(985, 570), (975, 700), (880, 765), (680, 805), (520, 885), (450, 1080), (1780, 1080), (1730, 900),
               (1530, 805), (1310, 765), (1222, 700), (1215, 570)], closed=True)
    c.set_source_rgba(*LINE[:3], .9); c.set_line_width(2.2); c.stroke()
    # yellow silk (pitambar) over the right shoulder, gold-bordered
    c.new_path(); smooth(c, [(1430, 795), (1620, 840), (1770, 960), (1800, 1080), (1470, 1080), (1510, 960)])
    c.set_source(lin(1400, 800, 1700, 1080, [(0, hexc('#f0b030')), (.6, hexc('#c07818')), (1, hexc('#7a4010'))])); c.fill_preserve()
    c.set_source_rgba(*LINE); c.set_line_width(2); c.stroke()
    for k in range(4):
        ink(c, (1480+k*60, 835+k*22), (1510+k*60, 900), (1500+k*65, 980), (1490+k*65, 1080), 6, hexc('#7a4010', .6))
    c.new_path(); smooth(c, [(1430, 795), (1620, 840), (1770, 960), (1760, 968), (1612, 855), (1428, 811)])
    c.set_source_rgba(*GOLD); c.fill()

def face(c):
    c.new_path(); smooth(c, FACE); c.set_source(lin(930, 0, 1260, 0, [(0, SKIN_SH), (.35, SKIN), (1, SKIN)])); c.fill_preserve()
    c.save(); c.clip()
    # big cel shadow on the far (left) side of the face, following the cheekbone and jaw
    c.new_path(); smooth(c, [(900, 250), (985, 300), (1010, 360), (980, 440), (1000, 500), (1040, 560), (1075, 620), (1080, 700), (900, 700)])
    c.set_source(lin(900, 0, 1080, 0, [(0, SKIN_DEEP), (1, SKIN_SH)])); c.fill()
    # soft cheek warmth (a painted blush, faint and lilac on blue skin)
    c.set_source(rad(1180, 505, 70, [(0, (.7, .5, .8, .18)), (1, (.7, .5, .8, 0))])); c.paint()
    c.set_source(rad(1010, 505, 55, [(0, (.6, .4, .7, .12)), (1, (.6, .4, .7, 0))])); c.paint()
    # cheekbone plane highlight
    c.new_path(); smooth(c, [(1170, 455), (1228, 440), (1240, 470), (1200, 500), (1160, 480)]); c.set_source_rgba(*SKIN_HI[:3], .35); c.fill()
    # under-brow / eye socket shade
    for ex, ey, w in [(EYE_L[0], EYE_L[1], 64), (EYE_R[0], EYE_R[1], 72)]:
        c.set_source(rad(ex, ey-18, w, [(0, (*SKIN_SH[:3], .55)), (1, (*SKIN_SH[:3], 0))])); c.paint()
    # nose: shadow side of the bridge and under the tip
    c.new_path(); smooth(c, [(1068, 420), (1060, 470), (1048, 515), (1060, 540), (1095, 548), (1078, 520), (1076, 470)])
    c.set_source_rgba(*SKIN_SH[:3], .95); c.fill()
    c.new_path(); smooth(c, [(1052, 548), (1085, 560), (1120, 548), (1090, 565)]); c.set_source_rgba(*SKIN_DEEP[:3], .8); c.fill()
    # nose ridge highlight
    ink(c, (1085, 430), (1088, 470), (1092, 505), (1098, 528), 5, (*SKIN_HI[:3], .7))
    # under-lip and chin shading
    c.new_path(); smooth(c, [(1050, 600), (1085, 598), (1125, 600), (1095, 612)]); c.set_source_rgba(*SKIN_SH[:3], .8); c.fill()
    # warm rim along the right cheek and jaw (lamps behind, right)
    c.new_path(); smooth(c, [(1262, 300), (1263, 375), (1256, 450), (1232, 532), (1205, 570), (1200, 562), (1222, 525), (1247, 448), (1254, 375), (1253, 300)])
    c.set_source_rgba(*RIM[:3], .8); c.fill()
    c.restore()
    # contour line: thin, broken where the rim light is brightest
    c.new_path(); smooth(c, FACE); c.set_source_rgba(*LINE[:3], .85); c.set_line_width(2.4); c.stroke()

def ear(c):
    # the right ear (lit side), and a gold bell earring (jhumka)
    c.new_path(); smooth(c, [(1258, 395), (1290, 380), (1300, 430), (1285, 480), (1255, 490)])
    c.set_source(lin(1255, 0, 1300, 0, [(0, SKIN_SH), (1, SKIN)])); c.fill_preserve(); c.set_source_rgba(*LINE); c.set_line_width(2); c.stroke()
    jhumka(c, 1278, 495, 1.0)
    jhumka(c, 935, 498, .85, far=True)

def jhumka(c, x, y, s, far=False):
    ink(c, (x, y), (x, y+8*s), (x, y+12*s), (x, y+20*s), 3*s, GOLD)
    c.new_path(); smooth(c, [(x, y+18*s), (x+15*s, y+30*s), (x+24*s, y+55*s), (x, y+60*s), (x-24*s, y+55*s), (x-15*s, y+30*s)])
    c.set_source(lin(x-24*s, 0, x+24*s, 0, [(0, GOLD_SH), (.55, GOLD), (.75, GOLD_HI), (1, GOLD)] if not far else [(0, GOLD_SH), (1, GOLD)]))
    c.fill_preserve(); c.set_source_rgba(*LINE[:3], .8); c.set_line_width(1.6); c.stroke()
    for k in range(7):
        c.new_path(); c.arc(x-20*s+k*6.7*s, y+62*s, 3*s, 0, 2*math.pi); c.set_source_rgba(*GOLD); c.fill()

def eye(c, cx, cy, w, flip=False, far=False):
    """An anime eye: almond opening, heavy upper lash line, layered iris, two catch lights."""
    sgn = -1 if flip else 1
    h = w*.42
    top = [(cx-w*.5*sgn, cy+h*.15), (cx-w*.15*sgn, cy-h*.52), (cx+w*.3*sgn, cy-h*.5), (cx+w*.52*sgn, cy-h*.05)]
    bot = [(cx+w*.52*sgn, cy-h*.05), (cx+w*.25*sgn, cy+h*.42), (cx-w*.2*sgn, cy+h*.42), (cx-w*.5*sgn, cy+h*.15)]
    c.new_path(); c.move_to(*top[0]); c.curve_to(*top[1], *top[2], *top[3]); c.curve_to(*bot[1], *bot[2], *bot[3]); c.close_path()
    c.set_source_rgba(.85, .86, .95, 1); c.fill_preserve(); c.save(); c.clip()
    # upper-lid shadow on the white
    c.rectangle(cx-w, cy-h, 2*w, h*.55); c.set_source_rgba(.45, .5, .75, .8); c.fill()
    ir = h*.62; ix = cx + w*.04*sgn; iy = cy+h*.02
    c.new_path(); c.arc(ix, iy, ir, 0, 2*math.pi)
    c.set_source(rad(ix, iy+ir*.3, ir, [(0, hexc('#9fc8ff')), (.55, hexc('#3d6fd0')), (1, hexc('#152a6a'))])); c.fill()
    c.new_path(); c.arc(ix, iy, ir*.42, 0, 2*math.pi); c.set_source_rgba(*hexc('#0a1030')); c.fill()
    # warm reflected lamp in the lower iris
    c.new_path(); c.arc(ix+ir*.25*sgn, iy+ir*.45, ir*.38, 0, 2*math.pi); c.set_source_rgba(1, .7, .45, .45); c.fill()
    c.rectangle(cx-w, cy-h, 2*w, h*.62); c.set_source_rgba(.05, .06, .2, .45); c.fill()
    c.restore()
    # catch lights
    c.new_path(); c.arc(ix-ir*.3*sgn, iy-ir*.32, ir*.2, 0, 2*math.pi); c.set_source_rgba(1, 1, 1, .95); c.fill()
    c.new_path(); c.arc(ix+ir*.38*sgn, iy+ir*.35, ir*.08, 0, 2*math.pi); c.set_source_rgba(1, 1, 1, .8); c.fill()
    # heavy upper lash line, flicked at the outer corner
    tt = [(cx-w*.56*sgn, cy+h*.2), (cx-w*.16*sgn, cy-h*.62), (cx+w*.32*sgn, cy-h*.6), (cx+w*.62*sgn, cy-h*.02)]
    ink(c, tt[0], tt[1], tt[2], tt[3], 7.5 if not far else 6.5, LINE, taper=(.08, .25))
    ink(c, (cx+w*.48*sgn, cy-h*.12), (cx+w*.58*sgn, cy-h*.22), (cx+w*.66*sgn, cy-h*.2), (cx+w*.72*sgn, cy-h*.32), 4, LINE)
    # double-lid crease
    ink(c, (cx-w*.35*sgn, cy-h*.78), (cx-w*.05*sgn, cy-h*1.12), (cx+w*.3*sgn, cy-h*1.05), (cx+w*.55*sgn, cy-h*.55), 2.2, (*LINE[:3], .7))
    # lower lash line, thin and broken
    ink(c, (cx+w*.5*sgn, cy+h*.05), (cx+w*.3*sgn, cy+h*.45), (cx-w*.05*sgn, cy+h*.5), (cx-w*.3*sgn, cy+h*.35), 2.2, (*LINE[:3], .75), taper=(.3, .4))

def features(c):
    eye(c, *EYE_L, 98, flip=False, far=True)
    eye(c, *EYE_R, 110, flip=True)
    # eyebrows: thick, tapered, slightly arched - calm and amused
    ink(c, (938, 365), (965, 338), (1010, 335), (1052, 352), 13, LINE, taper=(.35, .05))
    ink(c, (1112, 352), (1150, 330), (1210, 330), (1250, 358), 14, LINE, taper=(.05, .4))
    # nose: one confident line on the shadow side and the nostril
    ink(c, (1068, 430), (1064, 470), (1052, 505), (1050, 528), 2.8, (*LINE[:3], .75), taper=(.4, .2))
    ink(c, (1060, 545), (1072, 553), (1086, 553), (1098, 546), 3, (*LINE[:3], .8))
    # mouth: a closed, knowing smile, the near corner lifted more
    ink(c, (1028, 583), (1060, 594), (1105, 594), (1146, 574), 4, hexc('#1a1030'), taper=(.2, .15))
    ink(c, (1142, 578), (1148, 573), (1152, 568), (1154, 562), 2.5, (*LINE[:3], .7))
    # lips: a dusky violet fill and a lower-lip sheen
    c.new_path(); smooth(c, [(1040, 590), (1085, 597), (1135, 584), (1110, 606), (1070, 608)])
    c.set_source_rgba(.42, .3, .58, .55); c.fill()
    ink(c, (1070, 603), (1085, 606), (1100, 605), (1112, 601), 3, (.75, .65, .9, .5))
    # tilak: the white U from brow to hairline, and the line within
    c.new_path(); smooth(c, [(1065, 330), (1063, 260), (1072, 255), (1078, 320), (1095, 335), (1112, 320), (1118, 255), (1127, 260), (1125, 330), (1095, 356)])
    c.set_source_rgba(.97, .94, .86, 1); c.fill_preserve(); c.set_source_rgba(*LINE[:3], .5); c.set_line_width(1.3); c.stroke()
    ink(c, (1095, 340), (1095, 320), (1095, 300), (1095, 272), 5, hexc('#e8443a'), taper=(.2, .2))

# ---------------- hair ----------------
def wave(c, root, tip, out, w, curl=.0, col=HAIR, rim=0.0, sheen=.8):
    """One thick wavy lock. 'out' bows its middle sideways; 'curl' flicks the tip back up and out."""
    (x0, y0), (x3, y3) = root, tip
    p1 = (x0 + (x3-x0)*.3 + out[0], y0 + (y3-y0)*.3 + out[1])
    p2 = (x0 + (x3-x0)*.75 - out[0]*.5 + curl*(x3-x0)*.4, y0 + (y3-y0)*.75 - out[1]*.5 + curl*abs(x3-x0)*.3 + curl*40)
    wf = lambda t: w*min(1, .15+t*5)*(.55+.45*math.sin(math.pi*min(1, t*1.4)))*(1-t)**.9
    ribbon(c, root, p1, p2, tip, 0, 0, steps=50, wfn=wf)
    c.set_source(lin(x0, y0, x3, y3, [(0, hexc('#1b2450')), (.5, col), (1, hexc('#070818'))])); c.fill_preserve()
    c.set_source_rgba(*LINE[:3], .95); c.set_line_width(1.5); c.stroke()
    if sheen:
        ribbon(c, bez(root, p1, p2, tip, .12), p1, p2, bez(root, p1, p2, tip, .62), 0, 0, steps=30, wfn=lambda t: w*.16*math.sin(math.pi*t))
        c.set_source_rgba(*HAIR_HI[:3], sheen); c.fill()
    if rim:
        ribbon(c, bez(root, p1, p2, tip, .2), (p1[0]+w*.3, p1[1]), (p2[0]+w*.3, p2[1]), bez(root, p1, p2, tip, .9), 0, 0, steps=30,
               wfn=lambda t: w*.1*math.sin(math.pi*t))
        c.set_source_rgba(*RIM[:3], rim); c.fill()

def hair_back(c):
    # a big soft mass behind the head and neck so no gaps show between the locks
    c.new_path(); smooth(c, [(860, 280), (930, 140), (1090, 95), (1260, 125), (1360, 250), (1390, 430), (1360, 560), (1290, 600),
                           (1240, 420), (960, 420), (900, 600), (830, 560), (805, 420)])
    c.set_source(lin(0, 100, 0, 700, [(0, HAIR), (1, hexc('#05060f'))])); c.fill()
    r2 = random.Random(11)
    # left side (shadow): locks sweep down and out, tips flick outward
    for i in range(11):
        ry = 190 + i*38; rx = 930 - i*8
        wave(c, (rx+40, ry), (rx-110-r2.uniform(0, 90), ry+230+r2.uniform(0, 150)), (-r2.uniform(30, 70), 10), r2.uniform(70, 110),
             curl=r2.uniform(.2, .6), sheen=.35)
    # right side (rim-lit)
    for i in range(11):
        ry = 190 + i*38; rx = 1255 + i*8
        wave(c, (rx-40, ry), (rx+110+r2.uniform(0, 100), ry+230+r2.uniform(0, 150)), (r2.uniform(30, 70), 10), r2.uniform(70, 110),
             curl=r2.uniform(.2, .6), rim=.75, sheen=.5)

def hair_front(c):
    c.new_path(); smooth(c, [(900, 330), (895, 230), (960, 130), (1085, 95), (1220, 118), (1300, 200), (1305, 330), (1250, 250), (1100, 225), (955, 260)])
    c.set_source(lin(0, 95, 0, 330, [(0, hexc('#202a5a')), (1, HAIR)])); c.fill()
    c.new_path(); c.arc(1095, 330, 195, math.radians(212), math.radians(332)); c.arc_negative(1095, 330, 176, math.radians(328), math.radians(216)); c.close_path()
    c.set_source_rgba(*HAIR_HI[:3], .6); c.fill()
    for r, t, o, w, rm in [((1095, 100), (900, 235), (-30, -70), 120, 0), ((1100, 100), (1300, 230), (30, -70), 120, .5),
                           ((1095, 105), (940, 290), (-20, -40), 90, 0), ((1100, 105), (1265, 285), (20, -40), 90, .4)]:
        wave(c, r, t, o, w, curl=.2, rim=rm, sheen=.75)
    # bangs: heavy locks parted at the tilak, curling outward past the brows
    for r, t, o, w, cu in [((1060, 130), (955, 350), (-60, 30), 95, .3), ((1000, 140), (905, 330), (-50, 20), 90, .5),
                           ((960, 170), (875, 420), (-40, 30), 85, .6), ((1125, 130), (1210, 345), (60, 30), 95, .3),
                           ((1185, 140), (1275, 350), (50, 20), 90, .5), ((1235, 170), (1320, 430), (40, 30), 85, .6),
                           ((1080, 125), (1050, 255), (-25, 10), 50, .0), ((1110, 125), (1150, 250), (25, 10), 50, .0)]:
        wave(c, r, t, o, w, curl=cu, rim=.6 if r[0] > 1100 else 0, sheen=.7)
    # long side locks in front of the ears, framing the face
    for r, t, o, w, cu, rm in [((925, 300), (880, 610), (-35, 0), 70, .5, 0), ((945, 320), (950, 560), (-20, 0), 48, .2, 0),
                               ((1262, 300), (1320, 620), (40, 0), 72, .5, .8), ((1250, 330), (1250, 560), (20, 0), 46, .2, .5)]:
        wave(c, r, t, o, w, curl=cu, rim=rm, sheen=.6)
    # stray flyaway strands catching the rim light
    for i in range(18):
        x = rng.uniform(1260, 1420); y = rng.uniform(140, 620)
        ink(c, (x, y), (x+rng.uniform(10, 40), y+30), (x+rng.uniform(20, 60), y+70), (x+rng.uniform(30, 90), y+rng.uniform(80, 140)), 1.6, (*RIM[:3], .55))

def crown(c):
    # a gold band with a peacock feather standing out of it
    c.new_path(); smooth(c, [(1150, 160), (1240, 150), (1300, 185), (1290, 205), (1235, 175), (1155, 182)])
    c.set_source(lin(1150, 0, 1300, 0, [(0, GOLD_SH), (.5, GOLD), (.7, GOLD_HI), (1, GOLD_SH)])); c.fill_preserve()
    c.set_source_rgba(*LINE); c.set_line_width(1.6); c.stroke()
    for k in range(5):
        c.new_path(); c.arc(1168+k*28, 168+k*5, 5, 0, 2*math.pi); c.set_source_rgba(.85, .2, .25, 1); c.fill()
    # the feather: shaft, barbs, and the eye
    shaft = [(1225, 170), (1245, 120), (1280, 85), (1330, 50)]
    for i in range(70):
        t = i/70; px, py = bez(*shaft, t)
        for sgn in (-1, 1):
            ang = math.atan2(-(shaft[3][1]-shaft[0][1]), shaft[3][0]-shaft[0][0])
            L = 14 + 18*math.sin(math.pi*min(1, t*1.1))
            ex = px + math.cos(ang+sgn*1.2)*L; ey = py - math.sin(ang+sgn*1.2)*L
            ink(c, (px, py), (px*.6+ex*.4, py*.6+ey*.4+4), (px*.3+ex*.7, py*.3+ey*.7+6), (ex, ey+8), 2.2,
                (.15+.2*t, .45+.2*t, .35+.1*t, .75), taper=(.1, .5))
    ink(c, *shaft, 3.5, hexc('#e8d49a'))
    ex, ey = bez(*shaft, .9)
    for r, col in [(30, '#1a7a5a'), (24, '#c9a43a'), (18, '#2a9a8a'), (13, '#123a8a'), (7, '#0a1640')]:
        c.new_path(); c.save(); c.translate(ex, ey); c.rotate(-.9); c.scale(1, 1.35); c.arc(0, 0, r, 0, 2*math.pi); c.restore()
        c.set_source_rgba(*hexc(col)); c.fill()

def necklace(c):
    # a long pearl mala and a shorter one, each pearl with its own highlight
    for (a, b, sag, n, r) in [((1005, 700), (1195, 705), 250, 34, 9.5), ((985, 735), (1215, 740), 360, 44, 10.5)]:
        for i in range(n):
            t = i/(n-1); x = a[0] + (b[0]-a[0])*t; y = a[1] + (b[1]-a[1])*t + sag*4*t*(1-t)
            c.new_path(); c.arc(x, y, r, 0, 2*math.pi)
            c.set_source(rad(x+r*.35, y-r*.35, r*1.3, [(0, (1, .98, .94, 1)), (.5, (.86, .82, .86, 1)), (1, (.45, .42, .6, 1))])); c.fill_preserve()
            c.set_source_rgba(*LINE[:3], .6); c.set_line_width(1); c.stroke()
            c.new_path(); c.arc(x+r*.4, y-r*.3, r*.25, 0, 2*math.pi); c.set_source_rgba(1, .9, .75, .9); c.fill()
    # gold pendant at the centre of the long mala
    x, y = 1100, 1015
    c.new_path(); smooth(c, [(x, y-30), (x+28, y), (x, y+42), (x-28, y)]); c.set_source(lin(x-28, 0, x+28, 0, [(0, GOLD_SH), (.6, GOLD), (.8, GOLD_HI), (1, GOLD)])); c.fill_preserve()
    c.set_source_rgba(*LINE); c.set_line_width(1.6); c.stroke()
    c.new_path(); c.arc(x, y+3, 9, 0, 2*math.pi); c.set_source_rgba(.1, .55, .4, 1); c.fill()

def figure():
    s, c = surf()
    hair_back(c); body(c); necklace(c); face(c); ear(c); features(c); hair_front(c); crown(c)
    s.flush(); return to_np(s)

# =====================================================================
# 3. Composite and the "anime film" print: bloom, haze, grade, grain, letterbox
# =====================================================================
bg = background()
fg, fa = figure()
nz = np.random.default_rng(5).standard_normal((H//4, W//4, 1)).astype(np.float32)
nz = blurf(nz, 2)
nz = np.asarray(Image.fromarray(((nz[..., 0]*.25+.5).clip(0, 1)*255).astype(np.uint8)).resize((W, H), Image.BICUBIC)).astype(np.float32)[..., None]/255-.5
# streak the grain along one diagonal, like dry brush on a painted cel
k = 9; acc = np.zeros_like(nz)
for i in range(-k, k+1): acc += np.roll(np.roll(nz, i, 0), -i, 1)
nz = acc/(2*k+1)
fg = fg*(1+nz*.5)
img = bg*(1-fa) + fg
# light wrap: the background glow bleeds over the figure's edges
wrap = blurf(bg, 18) * np.clip(blurf(1-fa, 10) - (1-fa), 0, 1)
img += wrap*.55
# bloom from everything bright
bright = np.clip(img - .6, 0, None)
img += blurf(bright, 12)*.6 + blurf(bright, 45)*.5
# grade: lift blacks toward deep blue, warm the highlights
img = img*np.array([1.02, .98, 1.0]) + np.array([.02, .02, .05])*(1-img)
# vignette
yy, xx = np.mgrid[0:H, 0:W]; v = 1 - .35*(((xx-W*.55)/W)**2 + ((yy-H*.45)/H)**2)*2.2
img *= v[..., None]
# filmic shoulder, then grain
img = 1 - np.exp(-img*1.25)
img += (np.random.default_rng(3).standard_normal((H, W, 1))*.012)
img = np.clip(img, 0, 1)
# cinema letterbox, as in a film still
bar = 46; img[:bar] = 0; img[-bar:] = 0
out = Image.fromarray((img*255+.5).astype(np.uint8))
if len(sys.argv) > 2: out = out.resize((int(sys.argv[2]), int(int(sys.argv[2])*H/W)), Image.LANCZOS)
out.save(OUT)
print(OUT)
