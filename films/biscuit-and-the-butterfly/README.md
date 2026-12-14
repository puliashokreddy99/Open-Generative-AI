# Biscuit and the Butterfly

A 10 second 2D cartoon (1920×1080, 30 fps, with sound).

![poster](poster.jpg)

Biscuit, a golden puppy, trots into a meadow and spots a butterfly. He play-bows, jumps for it, CHOMPs and misses. He looks around, confused. The butterfly lands on his nose, he goes cross-eyed, "ah... ah... ACHOO!" sneezes it away, then wags, hops and sends up hearts.

| Time | Beat |
|---|---|
| 0–2.4 s | trots in (diagonal-pair trot, feet don't slide), stops |
| 2.2–4.2 s | spots the butterfly, eyes track it, play bow with a bottom wiggle |
| 4.2–5.6 s | crouch, jump, CHOMP, land with squash |
| 5.6–6.4 s | head tilt and "?" |
| 6.2–7.9 s | butterfly lands on his nose, cross-eyed, inhale |
| 7.9 s | ACHOO, the butterfly is blown away |
| 8.4–10 s | tongue out, happy eyes, wagging, two hops, hearts |

## How it's made

Everything is drawn in code with [pycairo](https://pycairo.readthedocs.io); no images or AI generation are used.

- `src/anim.py` computes the dog's pose from the clock each frame: body squash and tilt, four legs, head angle, eyes, brows, mouth, tongue and tail wag. It then draws him in outlined cartoon shapes. The ears hang on a small spring, so they flop when he jumps and lands.
- `src/sound.py` synthesises the soundtrack with numpy: a Karplus-Strong plucked tune over C–G–Am–F, plus footfalls, a boing, a chomp, a thump, a question blip, a chime, the "ah... ACHOO" and sparkles. All are cued from `anim.py events`.

```bash
pip install pycairo numpy
python3 src/anim.py events > build/events.csv
python3 src/sound.py build/events.csv build/mix.wav
python3 src/anim.py video | ffmpeg -f rawvideo -pix_fmt bgra -s 1920x1080 -r 30 -i - -i build/mix.wav \
  -map 0:v -map 1:a -c:v libx264 -crf 18 -pix_fmt yuv420p -c:a aac -shortest biscuit-and-the-butterfly.mp4
python3 src/anim.py frames 72,146,212 build/stills     # PNG stills of chosen frames
```
