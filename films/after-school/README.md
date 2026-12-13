# After School

*10 s · 1920×1080 · 24 fps · stereo · all picture and sound generated in C++*

A schoolgirl walks home along a lane under cherry blossom. A boy from her class walks a few steps behind. She glances back over her shoulder and catches him watching. He snaps his eyes up to the blossom and pretends to study the trees. She turns forward, looks down and smiles. Her cheeks go pink and she quickens her step. Behind her, he looks back at her and smiles too.

## Beats (one edit clock, `src/clock.hpp`, one travelling shot)

| Frames | Beat |
|---|---|
| 0–55 | Both walk. She holds her backpack straps. He has his hands in his pockets. |
| 56–100 | Her eyes lead, then her head and shoulders turn back. Eye contact at f80. |
| 83–150 | He is caught. His brows lift, then his head turns up to the blossom. |
| 100–160 | She turns forward. Lids lower, smile, blush. She walks faster. |
| 150–239 | He looks back at her and smiles. The camera pushes in on her. Fade. |

## Build

Needs clang++ (C++20), FFmpeg with libx264 and ffprobe.

    bash tools/make.sh preview 90,150 1280    # PNG proofs in build/
    bash tools/make.sh film 1920              # build/after-school.mp4 with sound
    ./build/film facetest -0.7                # head rehearsal at a given yaw (RGB 640x640 on stdout)

- `src/film.cpp`: the lane, the two sculpted figures, the walk (planted feet, two-bone legs and arms), faces, petals and camera.
- `src/sound.cpp`: footsteps placed where the picture plants each foot (loafers vs trainers), breeze, sparrows and a music-box theme. The theme stops for the look, has two heartbeats under the eye contact and rises with the blush.
- `src/lens.hpp`, `src/bench.hpp`: rasteriser and helpers from C++ 3D Styles (MIT, petergpt and contributors).

## Look

Sculpted satin figures after C++ 3D Styles #502, *Minimalist character animation*, lit by low golden-hour sun. Each head is one continuous surface. The eyes, lids, lashes, brows and mouth sit on that surface, so the far eye disappears behind the nose in profile. The blush is shaded on the cheek and ear in head space.

## Review status

- Done: face rehearsal at front, three-quarter and profile. A gait contact sheet. Stills checked at the glance, the blush and the end. A spectrogram of the mix. The encode is 240 frames at 24 fps with AAC stereo.
- Known limits: the hands are simple mitten shapes. The small dark specks on the wall are the shadows of falling petals.
- **Not done:** the independent picture and sound review the skill requires, by GPT-6.3-Astra with the Video Tool plugin. That model was not available in this session. Nobody has watched the film in motion or listened to the mix. Treat this cut as unapproved.
