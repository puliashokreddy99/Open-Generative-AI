#!/bin/bash
# bash tools/make.sh [width]  -> the-last-ferry.mp4 (1920 by default) with sound
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
clang++ -std=c++20 -O3 -ffast-math src/film.cpp -o build/film
clang++ -std=c++20 -O3 src/sound.cpp -o build/sound
W=${1:-1920}; H=$((W*9/16))
END=$(grep -o 'END=[0-9]*' src/clock.hpp | cut -d= -f2)
./build/film events > build/events.csv
./build/sound build/events.csv build/mix.wav
N=4; per=$(( (END+N-1)/N )); pids=()
for i in $(seq 0 $((N-1))); do
  s=$((i*per)); c=$per; [ $((s+c)) -gt $END ] && c=$((END-s))
  ( ./build/film $W $H $s $c | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s ${W}x${H} -framerate 24 -i - \
      -c:v libx264 -preset slow -crf 14 -tune film -pix_fmt yuv420p -g 24 build/part$i.mp4 ) & pids+=($!)
done
for p in "${pids[@]}"; do wait $p; done
printf "file 'part%d.mp4'\n" $(seq 0 $((N-1))) > build/parts.txt
ffmpeg -loglevel error -y -f concat -safe 0 -i build/parts.txt -i build/mix.wav -map 0:v -map 1:a \
  -c:v libx264 -preset slow -crf 19 -tune film -pix_fmt yuv420p -c:a aac -b:a 192k -shortest -movflags +faststart the-last-ferry.mp4
echo the-last-ferry.mp4
