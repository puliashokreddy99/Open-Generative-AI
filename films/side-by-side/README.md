# Side by Side

A 10-second film made in C++ with the Code to Video (C++) skill, starring Arjun and Meera from the
character sheets. This is the same story as `../arjun-and-meera`. It is told through shadows and
silhouettes rather than faces.

At sunset Meera walks home down the middle of a wide street. Arjun follows a couple of metres behind,
close to a long garden wall. The sun is about 3 degrees above the horizon and a little ahead of them.
Because she is further from the wall, her shadow lands further back along it than his. On the wall
the two of them walk side by side.

| Shot | Frames | What happens |
|---|---|---|
| A | 0–85 | The wall: two shadows walking together. His shadow turns towards hers. |
| B | 86–165 | The reveal from behind: they are actually metres apart. The lens zooms in. She looks back over her shoulder, he is caught and looks up at the gulmohar trees. She turns to the wall, sees the shadows, ducks her head and hugs her books. |
| C | 166–239 | The wall again: as she slows a little, her shadow's head comes to rest on his shadow's shoulder. His shadow bows its head. |

## Making it

```
bash tools/make.sh preview 20,120,214 960   # proof frames in build/
bash tools/make.sh film 1920                # build/side-by-side.mp4 with sound
```

- `src/clock.hpp` is the one edit clock that picture and sound both read.
- `src/film.cpp` contains the figures, street, sun, cameras and shading.
  - The shadow geometry is solved in closed form. A point at distance `d` from the wall throws
    its shadow `SUNR*d` back along the wall.
  - Her real lead is set so that her shadow leads his by `shadowLead(f)`. That lead is what
    changes in shot C.
- `src/sound.cpp` builds the soundtrack from the picture's events.
  - Footsteps are placed on the foot plants.
  - There is breeze, birds and a music-box theme.
  - Heartbeats come when she sees the wall.

## Limits

- The figures are the same toy-like ones as in the earlier film.
  - Here they are only seen from behind or as shadows, which hides most of that.
  - Her braids and bows are lost in her shadow.
- Petals throw small soft spots on the wall.
- The independent review the skill asks for was not available.
  - The film was checked from still frames and contact sheets.
  - The sound was checked only by its levels.
