# The Sketchbook

A 10-second film made in C++ with the Code to Video (C++) skill. Arjun is built to the locked
character spec in `spec/arjun.cpp` (ARJUN_027). The film plays the scene that file configures:

```
setScene("School", "Embarrassed", "Walking behind heroine", "Three-quarter front",
         "School playground", "Warm evening sunlight")
```

The spec compiles with `clang++ -std=c++17 -Wall spec/arjun.cpp`, and the scene passes its checks.

## Story

On the school playground in warm evening sun, Arjun walks a couple of metres behind Meera, sketching
her as he goes.

| Shot | Frames | What happens |
|---|---|---|
| A | 0–99 | Both of them, three-quarter front. He draws and twice looks up at her. She looks back over her shoulder. |
| B | 100–195 | Arjun, three-quarter front, medium shot. Their eyes meet and he snaps the sketchbook shut. He swings it behind his back and rubs the back of his neck. He blushes, looks down and away with a sheepish smile, then peeks back up. |
| C | 196–239 | Meera walks on, blushing and smiling to herself, and steals one more look with her eyes. |

## How the spec is followed

| Spec | In the film |
|---|---|
| Art style: 2D anime | Cel shading with two tones and a cool shadow tint, ink outlines on the figures, a painted sky and background, and a hatched anime blush |
| Oval face, defined jawline | `headPtBoy`: the lower face is narrower and a little longer |
| Natural warm brown skin #EBA779 | Skin base colour; faint moustache and a few subtle blemishes in the skin shader |
| Dark brown almond eyes #492C19 | Narrower eye shape with a lifted outer corner; iris colour; two catch-lights |
| Thick dark eyebrows | Thicker brow sweeps, which lift at the inner end when he is embarrassed |
| Round black thin-frame glasses | Thin torus rims, a bridge and arms to the ears |
| Hair: black, thick, wavy, medium length, high volume, messy, layered, middle-parted, warm brown highlights | About 60 tapered, wavy locks in layers; a two-curtain fringe from a visible centre parting; warm shine band |
| School costume | White short-sleeved shirt #EDE3DF, navy trousers and tie #202940, white sneakers, school badge (accent #687C94), black belt, black analog watch |
| Props | Sketchbook, orange pencil, olive-brown backpack #625B42 |
| Lean teenage physique, moderately broad shoulders | Slimmer torso, wider shoulder line |

Meera is as on her own character sheet.

## Making it

```
bash tools/make.sh preview 40,112,176 960   # proof frames in build/
bash tools/make.sh film 1920                # build/the-sketchbook.mp4 with sound
./build/film facetest -0.2 | ffmpeg -f rawvideo -pix_fmt rgb24 -s 960x360 -i - face.png   # his head at three angles
```

## Limits

- The figures are 3D models shaded to look 2D. This is not hand-drawn anime.
  - The hands are simple mitten shapes.
  - The hair is ribbons, not drawn strands.
- Things that are too small to see at this size:
  - the subtle acne
  - the drawing on the sketchbook page
- The independent review the skill asks for was not available.
  - The film was checked from still frames, contact sheets and a face test.
  - The sound was checked only by its levels.
