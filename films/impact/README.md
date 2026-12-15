# Impact

*10 s · 1920×1080 · 24 fps · stereo · all picture and sound generated in C++*

> An asteroid falling from the sky.

Dusk on a desert road. A windmill, a line of telegraph poles, mountains on the horizon, the first stars. The camera stands on a low rise 3.6 km from where the asteroid will land, and it never cuts.

- **Entry.** A point of light appears high in the right of the sky and grows into a fireball with a smoking train. It throws long, swinging shadows from the poles. You hear it at once, as a fizz and crackle: electrophonic sound, from the fireball's radio emission, which travels at the speed of light.
- **Break-up.** Just before it lands it flares and splits into fragments.
- **Impact.** A white flash and silence. Sound through the air takes about ten seconds to cover 3.6 km.
- **Ground wave.** It travels faster than sound in air, so the earth arrives first. A deep rumble starts and the windmill rattles and spins up. A dome of fire rises and turns into a dark mushroom column with a glowing base.
- **Blast front.** A wall of dust comes up the road. The poles snap one after another, nearest last, and the windmill buckles. Then the wall hits the camera, and the film ends in roaring, darkening dust.

## One shot, one clock (`src/clock.hpp`)

| Time | Beat |
|---|---|
| 0–0.9 s | quiet dusk, wind, windmill creaking |
| 0.9–5.5 s | fireball entry, brightening, with electrophonic hiss and crackle |
| 4.55 s | fragmentation pops |
| 5.5 s | impact flash (silent) |
| 6.1 s | ground wave: rumble and rattle |
| 6.1–9.5 s | fire dome, mushroom column; the dust front advances and snaps the poles |
| 9.5–10 s | the front reaches the camera: boom, engulfing dust, fade to black |

## Build

Needs clang++ (C++20), FFmpeg with libx264.

    bash tools/make.sh 1920              # impact.mp4 with sound
    bash tools/preview.sh 120,134,200 640   # PNG proofs in build/

- `src/film.cpp`:
  - the terrain, road, poles, wires, windmill, sky and stars
  - the fireball and its fragments
  - the plume, the blast front and the dust
  - `film events` writes the cue track: pole snap times and the fireball's brightness per frame.
- `src/sound.cpp`: synthesises the soundtrack from that cue track.
- `src/lens.hpp`, `src/bench.hpp`: the triangle rasteriser shared with the other films in `films/`.

## Review status

- **Done:** technical checks on the delivered encode. Checks: frame count, duration and audio by ffprobe and volumedetect; contact sheets of the whole film and of the final second; loudness measured through the mix in half-second windows.
- **Not done:** the independent picture and sound review the skill requires, by GPT-6.3-Astra with the Video Tool plugin. That model was not available in this session. Nobody has watched the film in motion or listened to the mix, so treat this cut as unapproved.
- **Known weaknesses:**
  - Smoke, the fire dome and dust are soft sprites. They read as clouds rather than turbulent fluid, and the dome is a soft blob without fine structure.
  - The scale is cinematic, not exact. The blast front is faster than any real one at this range, so the film can end on it.
  - The grit streaks in the last second are a screen effect, not particles in the scene.
