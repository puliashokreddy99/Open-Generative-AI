# The Last Ferry

*12 s · 1920×1080 · 24 fps · stereo · all picture and sound generated in C++*

> The last ferry just left, its lights fade in a puddle, then they come back.

It's night on a wet quay in harbour fog, filmed from a camera a hand's height above the stones.

- **The ferry leaves.** It pulls away, and its lit windows hang upside down in a rain puddle. One long blast of its horn.
- **He arrives too late.** Hurried footsteps come in from the left, and the last one lands in the puddle. The rings run out across the water and break the reflected windows into fragments. Meanwhile the ferry slides into the fog bank, until there is nothing left in the sky or in the water.
- **He turns to go.** His right shoe swivels away on the wet grit.
- **Two short blasts.** At sea, that means *I am altering my course to port*. The shoe stops.
- **The lights come back.** As the puddle stills, the lights return, first faint, then growing: a white masthead light with **red and green together**. You see both sidelights only when a ship is heading straight at you, so the ferry has turned round. His heels lift off the stones.

## One shot, one clock (`src/clock.hpp`)

| Time | Beat |
|---|---|
| 0–2.5 s | ferry pulling away (stern light, two rows of windows), departure horn at 0.35 s |
| 2.7–4.1 s | four steps in; the right foot lands in the puddle at 3.62 s |
| 4.3–6.5 s | splash rings cross the reflection; the ferry fades into the fog bank |
| 6.85–7.55 s | his right foot swivels away |
| 7.70 / 8.22 s | two short blasts; the turn finishes unseen in the fog |
| 8.6–12 s | masthead, red and green return in the sky and as streaks in the wet stone; tiptoe at 9.9 s; fade out from 11.2 s |

## Build

Needs clang++ (C++20), FFmpeg with libx264.

    bash tools/make.sh 1920          # the-last-ferry.mp4 with sound
    bash tools/preview.sh 30,92,268  # PNG proofs in build/

- `src/film.cpp`: the quay, puddle, ferry with its navigation lights, feet, splash, fog, rain and lens. `film events` writes the cue track and the ferry's distance per frame.
- `src/sound.cpp`: synthesises the soundtrack from that cue track.
  - Picture-driven: footsteps, the splash, the shoe turning on wet grit, the ferry's diesel (its distance comes from the picture) and the horn, low-passed by distance, with echoes off the far shore.
  - Background: rain on stone and in the puddle, and harbour lapping.
  - Score: a low pad that enters only when the lights come back.
- `src/lens.hpp`, `src/bench.hpp`: the triangle rasteriser shared with the other films in `films/`.

## Look

The puddle technique is adapted from C++ 3D Styles #503, *Wet streets at night*.

- **Mirror pass.** Each frame renders the scene twice: once as normal, and once with everything above the quay mirrored below it.
- **Ripples.** The puddle samples the mirror image through the water's slope, so splash rings and raindrops bend the reflection.
- **Wet stone.** Outside the puddle, the stone smears each reflection into a column of light reaching toward the camera.
- **Fog.** A fog bank beyond 50 m swallows the ferry; the same fog decides when its lights come back.

## Review status

- **Done:** technical checks on the delivered encode.
  - Format: 288 frames, 24 fps, 12.0 s, AAC stereo, peak −1.6 dBFS.
  - Pictures: contact sheets of the whole film and of the splash passage (frames 80–97), plus full-resolution stills at frames 92 and 264.
  - Sound: loudness measured in half-second windows through the mix.
- **Not done:** the independent picture and sound review the skill requires, by GPT-6.3-Astra with the Video Tool plugin. That model was not available in this session. Nobody has watched the film in motion or listened to the mix, so treat this cut as unapproved.
- **Known weaknesses:**
  - The person is only trouser legs and shoes, in silhouette. The shoes are simple and would not survive a close-up.
  - The ferry is built from boxes; fog and blur hide most of that.
