"""Lay the style portraits out as a PDF portfolio: python3 tools/book.py -> arjun-art-styles.pdf"""
import os
from PIL import Image
from reportlab.lib.pagesizes import A4
from reportlab.pdfgen import canvas
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.colors import HexColor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PAGES = os.path.join(ROOT, 'pages')
JPG = os.path.join(ROOT, 'build', 'jpg'); os.makedirs(JPG, exist_ok=True)
pdfmetrics.registerFont(TTFont('Sans', '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'))
pdfmetrics.registerFont(TTFont('SansB', '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'))
pdfmetrics.registerFont(TTFont('Serif', '/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf'))

STYLES = [
 ('Anime and film', [
  ('anime', 'Anime cel shading', "The spec's own art style. Two-tone cel shading with a cool shadow tint and ink outlines, against a softly painted evening playground."),
  ('cinema', 'Cinematic golden hour', 'A photographic 3D render. Soft wrapped sunlight and warm light glowing through the skin. Shallow focus and bloom, as at the end of a school day.'),
  ('noir', 'Film noir', 'Black and white with one hard light through venetian blinds. Deep shadow, film grain and a heavy vignette.'),
  ('neon', 'Neon night', 'Cyan and magenta signs light him from either side, with city lights out of focus behind.'),
 ]),
 ('Painting', [
  ('watercolour', 'Watercolour', 'Flat washes of pigment whose edges wander where the water carried them. Darker wet edges, paper grain and a loose sky wash.'),
  ('oil', 'Oil painting', 'Paint smoothed into brush-sized patches, with raised brush texture on canvas. The warm figure stands against a dark umber ground.'),
  ('pointillism', 'Pointillism', 'Sixty thousand dots of saturated colour. Stand back and they mix in the eye.'),
 ]),
 ('Drawing', [
  ('graphite', 'Graphite pencil', 'Contour lines with layered cross-hatching: one, two, three, four directions as the tone darkens. Paper grain breaks up each stroke.'),
  ('charcoal', 'Charcoal and white chalk', 'Smudged charcoal shadows and white chalk highlights on warm toned paper.'),
  ('chalkboard', 'Chalkboard', 'Drawn in chalk on the classroom board, with his name, class and roll number above.'),
 ]),
 ('World traditions', [
  ('sumie', 'Ink wash (sumi-e inspired)', 'Three dilutions of ink on rice paper, brushed outlines, and a red seal.'),
  ('ukiyoe', 'Woodblock print (ukiyo-e inspired)', 'Flat areas of traditional colour: indigo, vermilion, olive and pale ochre. Bold key lines, a graded sky, stylised wave crests and a title cartouche.'),
 ]),
 ('Print', [
  ('woodcut', 'Woodcut / linocut', 'Black ink on cream paper. The tone comes from carved lines that thicken in shadow and follow the form, with a carved sunburst behind.'),
  ('popart', 'Pop-art screen print', 'Bold flat colour, Ben-Day dots in the shadows, thick black outlines and a caption box.'),
  ('riso', 'Risograph', 'Two spot inks, fluorescent pink and blue, printed as halftones at different angles. Slightly misregistered and grainy, as from the machine.'),
 ]),
 ('Comics', [
  ('manga', 'Manga panel', 'Black and white with screentone dots, solid black hair with a white shine, focus lines and a speech bubble.'),
 ]),
 ('Paper and puppetry', [
  ('papercut', 'Paper cut-out', 'Layers of coloured paper, each throwing a soft shadow on the one beneath. Cut-paper hills behind.'),
  ('puppet', 'Shadow puppet', 'A leather silhouette against a glowing cloth screen. His features and a lace of punched holes are cut out to let the lamp through, and rods hang down to the puppeteer.'),
 ]),
 ('Sculpture', [
  ('clay', 'Clay / plasticine', 'Modelled in coloured clay with fingerprints and tool marks, under soft studio light.'),
  ('bronze', 'Bronze bust', 'Cast bronze with warm highlights and a touch of green patina in the hollows.'),
  ('marble', 'Marble statue', 'White veined marble with light soaking softly into the stone.'),
 ]),
 ('Craft and textile', [
  ('crossstitch', 'Cross-stitch embroidery', 'Eighteen thread colours stitched cell by cell on linen, inside a red running-stitch border.'),
  ('stainedglass', 'Stained glass', 'Coloured glass cut along his outlines and held in lead. Larger panes of sky and gold behind.'),
  ('mosaic', 'Mosaic', 'Hand-cut tiles set in dark grout, inside a terracotta border.'),
 ]),
 ('Digital and street', [
  ('pixelart', 'Pixel art', '96 × 120 pixels, a 20-colour palette and a one-pixel outline, as in a retro game.'),
  ('lowpoly', 'Low-poly', 'Flat-shaded triangles, finer around the face.'),
  ('stencil', 'Street-art stencil', 'Three spray-painted layers on a brick wall, with overspray and drips.'),
 ]),
 ('Science', [
  ('blueprint', 'Blueprint', 'A technical drawing in white on blueprint blue, with dimension lines, callouts and a title block for ARJUN_027.'),
  ('thermal', 'Thermal camera', 'False colour by warmth: his face is hottest and his hair coolest. A temperature readout and scale sit at the side.'),
 ]),
 ('Surrealism', [
  ('doubleexposure', 'Double exposure', 'His silhouette holds an evening over the school playground: sunset, trees and the school building. Birds fly off the edge.'),
 ]),
]

def jpg(name):
    out = os.path.join(JPG, name + '.jpg')
    Image.open(os.path.join(PAGES, name + '.png')).convert('RGB').save(out, quality=88, optimize=True)
    return out

def main():
    path = os.path.join(ROOT, 'arjun-art-styles.pdf')
    W, H = A4
    c = canvas.Canvas(path, pagesize=A4)
    c.setTitle('Arjun (ARJUN_027) in 30 Art Styles'); c.setAuthor('Made with C++ and Python')
    ink = HexColor('#202940'); soft = HexColor('#687C94')
    flat = [s for _, g in STYLES for s in g]

    # cover: title, the character, a contact sheet of every style
    c.setFillColor(HexColor('#F7F2EA')); c.rect(0, 0, W, H, fill=1, stroke=0)
    c.setFillColor(ink); c.setFont('Serif', 30); c.drawString(40, H - 70, 'Arjun in 30 Art Styles')
    c.setFont('Sans', 11); c.setFillColor(soft)
    c.drawString(40, H - 92, 'ARJUN_027  ·  Age 16  ·  Class 10th  ·  Roll No. 27  ·  School costume  ·  three-quarter front')
    c.drawString(40, H - 108, 'Black wavy middle-parted hair, round black thin-frame glasses, warm brown skin,')
    c.drawString(40, H - 122, 'sketchbook and orange pencil.')
    cols, rows = 6, 5; m = 40; gap = 6
    tw = (W - 2 * m - (cols - 1) * gap) / cols; th = tw * 1.25
    top = H - 140
    for i, (name, title, _) in enumerate(flat):
        x = m + (i % cols) * (tw + gap); y = top - (i // cols + 1) * (th + 16)
        c.drawImage(jpg(name), x, y, tw, th)
        c.setFont('Sans', 6); c.setFillColor(ink); short = title.split(' (')[0].split(' /')[0]
        c.drawCentredString(x + tw / 2, y - 9, f'{i + 1}. {short}'[:24])
    c.setFont('Sans', 8); c.setFillColor(soft)
    c.drawString(40, 44, 'Rendered from one 3D model built to the character spec with a C++ renderer;')
    c.drawString(40, 32, 'each style made in C++ and Python. No images were traced or copied.')
    c.showPage()

    n = 0
    for group, items in STYLES:
        for name, title, text in items:
            n += 1
            c.setFillColor(HexColor('#FBF8F3')); c.rect(0, 0, W, H, fill=1, stroke=0)
            iw = W - 80; ih = iw * 1.25
            if ih > H - 190: ih = H - 190; iw = ih / 1.25
            x = (W - iw) / 2; y = H - 50 - ih
            c.setFillColor(HexColor('#E7E0D4')); c.rect(x - 4, y - 4, iw + 8, ih + 8, fill=1, stroke=0)
            c.drawImage(jpg(name), x, y, iw, ih)
            c.setFillColor(soft); c.setFont('SansB', 9); c.drawString(x, H - 36, f'{n:02d} / 30   ·   {group.upper()}')
            c.setFillColor(ink); c.setFont('Serif', 20); c.drawString(x, y - 34, title)
            c.setFont('Sans', 10.5); c.setFillColor(HexColor('#3a3a44'))
            words = text.split(); line = ''; yy = y - 54
            for w_ in words:
                t = (line + ' ' + w_).strip()
                if c.stringWidth(t, 'Sans', 10.5) > iw:
                    c.drawString(x, yy, line); yy -= 14; line = w_
                else: line = t
            if line: c.drawString(x, yy, line)
            c.setFont('Sans', 7.5); c.setFillColor(soft); c.drawRightString(W - 40, 24, 'Arjun · ARJUN_027')
            c.showPage()
    c.save()
    print(path, os.path.getsize(path) // 1024, 'KB')

main()
