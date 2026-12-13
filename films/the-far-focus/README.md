# The Far Focus

*20.5 s · 1920×1080 · 24 fps · stereo · all picture and sound generated in C++*

It's night in a courtyard. A copper spout drips into an oval fountain. A paper boat carrying a tea light drifts across the water.

An oval pool has a peculiar rule. Ripples that start at one focus bounce off the rim and all arrive together at the other focus. The film teaches this once, in passing: the first drip's rings gather under a ginkgo leaf and toss it into the air. Meanwhile the boat keeps drifting toward the spot the leaf has just left. A second, fatter drop swells on the spout and falls. Its direct ring only rocks the boat. Then the echo from the rim closes in from every side, and as the water heaves under the boat the flame gutters out. For a moment the gathered light in the water outshines the candle. Then comes a cut to black, and one more drip is heard.

## Shots (one edit clock, `src/clock.hpp`)

| Frames | Shot | Beat |
|---|---|---|
| 0–131 | High wide | Drip 1 strikes the left focus (f30). Its echo gathers under the leaf (f109–121). |
| 132–289 | Low, behind the boat | A larger drop swells on the spout and falls (f262). |
| 290–461 | Close on the boat | The direct ring rocks the boat (~f317). The echo converges and the flame goes out (f347). Smoke rises. |
| 462–491 | Black | Drip 3 falls on the soundtrack (f477). |

## Build

Needs clang++ (C++20), FFmpeg with libx264 and ffprobe.

    bash tools/make.sh preview 30,121,347 1280   # PNG proofs in build/
    bash tools/make.sh film 1920                 # build/the-far-focus.mp4 with sound

- `src/film.cpp`: scene, wave tank, caustics, floating bodies, flame, smoke and cameras. `film events` writes the per-frame event track.
- `src/sound.cpp`: synthesises drips, lapping, the hull, flame flutter and the gutter, the courtyard and reverb from that event track.
- `src/lens.hpp`, `src/bench.hpp`: rasteriser and helpers from C++ 3D Styles #98 "Ripple caustics" (MIT, petergpt and contributors).

The flame goes out when the simulated strain on the boat crosses `clk::SNUFF`. That is the same event that drives the gutter sound. Change the drips or the boat's path and the picture and sound move together.

## Look

Adapted from C++ 3D Styles #98, *Ripple caustics*: a damped wave equation with a reflecting elliptical rim, and parallel rays bent through the wave slopes onto the floor. The study took place by day and ended with a rubber duck tipping over. This film moves it to night under a single overhead lamp. It adds the candle as a second, moving light source: it shines through the paper, reflects off the ripples and lights the water near it. The ending is quieter.

## Review status

- Done: technical checks on the delivered encode (492 frames, 24 fps, AAC stereo, peak −2.6 dBFS). Stills checked at both cuts, frame by frame through the flame-out (f343–350), on the first frame and the last frame, plus a spectrogram of the mix.
- **Not done:** the independent picture and sound review the skill requires, by GPT-6.3-Astra with the Video Tool plugin. That model was not available in the session that made this film. Nobody has watched the full film in motion or listened to the mix yet. Treat this cut as unapproved until that review gives an explicit KEEP.
