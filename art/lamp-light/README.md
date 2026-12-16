# Lamp Light

`lamp-light.png` (1920×1080) is a test portrait made entirely in code. It tries out the look of a cinematic anime
still: a blue-skinned young man with a tilak, a peacock feather, gold jhumkas and pearl malas, against out-of-focus
palace lamps at dusk.

    python3 src/paint.py lamp-light.png

It needs Python 3 with pycairo, numpy and Pillow, and takes about 3 seconds.

## How the style is built

| Ingredient | In code |
|---|---|
| Ink linework of varying weight | tapered ribbons along cubic curves (`ink`, `ribbon`) |
| Hard cel shadows | shadow shapes clipped to the face and body |
| Warm rim light against cool skin | orange shapes along the lit edges of the jaw, neck, shoulder and hair |
| Anime eyes | almond opening, heavy flicked lash line, layered iris, catch lights, lamp reflection |
| Wavy locks with a blue sheen | thick S-curved ribbons, each with a sheen band; an "angel ring" across the crown |
| Shallow depth of field | the background is painted sharp, then blurred; bokeh discs with brighter rims |
| Film finish | light wrap, two-radius bloom, colour grade, vignette, brush-grain texture, film grain, letterbox |

## Limits

Every shape here is a curve placed by hand in code; there is no image model. This gets the palette, lighting and
finish of the style. It does not reach the anatomical subtlety or painted detail of a digital painting or an
image-model render. In particular the hair is simpler, the face is flatter, and nothing is rendered strand by strand.
