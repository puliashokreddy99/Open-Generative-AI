#!/bin/bash
# bash tools/make.sh preview 30,120,347 [width]   -> PNG proofs in build/
# bash tools/make.sh film [width]                  -> build/arjun-and-meera.mp4 with sound
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
clang++ -std=c++20 -O3 -ffast-math src/film.cpp -o build/film
W=${3:-1280}; [ "$1" = film ] && W=${2:-1920}
H=$((W*9/16))
if [ "$1" = preview ]; then
  for f in ${2//,/ }; do
    ./build/film $W $H $f 1 | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s ${W}x${H} -i - -frames:v 1 build/proof-$(printf %03d $f).png
    echo build/proof-$(printf %03d $f).png
  done
  exit 0
fi
END=$(grep -o 'END=[0-9]*' src/clock.hpp | cut -d= -f2)
clang++ -std=c++20 -O3 src/sound.cpp -o build/sound
./build/film events > build/events.csv
./build/sound build/events.csv build/mix.wav
# Render in four interleaved-free chunks in parallel; each chunk replays the simulation from frame 0.
N=4; per=$(( (END+N-1)/N )); pids=()
for i in $(seq 0 $((N-1))); do
  s=$((i*per)); c=$per; [ $((s+c)) -gt $END ] && c=$((END-s))
  ( ./build/film $W $H $s $c | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s ${W}x${H} -framerate 24 -i - \
      -c:v libx264 -preset slow -crf 16 -tune film -pix_fmt yuv420p -g 24 build/part$i.mp4 ) & pids+=($!)
done
for p in "${pids[@]}"; do wait $p; done
printf "file 'part%d.mp4'\n" $(seq 0 $((N-1))) > build/parts.txt
ffmpeg -loglevel error -y -f concat -safe 0 -i build/parts.txt -i build/mix.wav -map 0:v -map 1:a -c:v copy \
  -c:a aac -b:a 192k -movflags +faststart -metadata title="Arjun and Meera" -shortest build/arjun-and-meera.mp4
ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,r_frame_rate,duration -of compact build/arjun-and-meera.mp4
