#!/bin/bash
# bash tools/preview.sh 30,90,200 [width]  -> build/proof-NNN.png and build/sheet.png
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
clang++ -std=c++20 -O3 -ffast-math src/film.cpp -o build/film
W=${2:-960}; H=$((W*9/16))
for f in ${1//,/ }; do
  ./build/film $W $H $f 1 | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s ${W}x${H} -i - -frames:v 1 build/proof-$(printf %03d $f).png &
done
wait
