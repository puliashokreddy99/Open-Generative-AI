# Golden Hour Pup

An original still: a golden retriever puppy sitting in a meadow at sunset, back-lit, head tilted toward the camera.

![Golden Hour Pup](golden-hour-pup.jpg)

Rendered with the same C++ triangle rasteriser as the films in `films/` (`src/lens.hpp`, `src/bench.hpp`).

- **Puppy:** about 40 overlapping ellipsoids covered in strand fur, roughly 100k thin ribbons that face the camera. Strands are culled where they would be hidden and kept densely along silhouettes, so the back light glows through the outline.
- **Meadow:** grass blades placed only inside the camera's view, with a clearing where the puppy sits, plus a distant tree line with sky gaps and floating seeds.
- **Lens:** a scatter-as-gather depth of field focused on the eyes (420 taps), sun flare veil, bloom and a warm grade.

```bash
clang++ -std=c++20 -O3 -ffast-math src/dog.cpp -o build/dog
./build/dog 2400 1600 | ffmpeg -f rawvideo -pix_fmt rgb24 -s 2400x1600 -i - golden-hour-pup.png
```
