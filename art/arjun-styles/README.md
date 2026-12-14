# Arjun in 30 Art Styles

`arjun-art-styles.pdf` is a 31-page portfolio: a cover with a contact sheet, then one page per style.
Every page shows Arjun (ARJUN_027, see `../../films/the-sketchbook/spec/arjun.cpp`) in the same pose:
three-quarter front, school costume, sketchbook and orange pencil in hand.

## The 30 styles

| Group | Styles |
|---|---|
| Anime and film | Anime cel shading, cinematic golden hour, film noir, neon night |
| Painting | Watercolour, oil painting, pointillism |
| Drawing | Graphite pencil, charcoal and white chalk, chalkboard |
| World traditions | Ink wash (sumi-e inspired), woodblock print (ukiyo-e inspired) |
| Print | Woodcut / linocut, pop-art screen print, risograph |
| Comics | Manga panel |
| Paper and puppetry | Paper cut-out, shadow puppet |
| Sculpture | Clay, bronze bust, marble statue |
| Craft and textile | Cross-stitch, stained glass, mosaic |
| Digital and street | Pixel art, low-poly, street-art stencil |
| Science | Blueprint, thermal camera |
| Surrealism | Double exposure |

## How it is made

1. `src/portrait.cpp` poses one 3D Arjun, the same model as in *The Sketchbook*. It renders that pose in
   two ways:
   - The 7 lit styles: anime, cinema, noir, neon, clay, bronze, marble.
   - The layers the other styles start from: colour, light, normals, depth, ink lines, mask and background.
2. `tools/styles.py` makes the other 23 styles from those layers with numpy and Pillow.
3. `tools/book.py` lays out the PDF with ReportLab.

```
clang++ -std=c++20 -O3 -ffast-math src/portrait.cpp -o build/portrait
mkdir -p build/pass
for m in albedo light normal depth lines mask scene anime cinema noir neon clay bronze marble; do
  python3 tools/grab.py $m 1200 1500 build/pass/$m.png; done
python3 tools/styles.py
python3 tools/book.py
```

The styles are imitations of each medium, made in code. They are not scans of real paintings, prints or
objects. No existing artwork was traced or copied.
