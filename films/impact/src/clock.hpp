#pragma once
// One edit clock for picture and sound, in seconds. 24 fps, 10 s, one locked-off shot.
namespace clk{
constexpr int FPS=24,END=240;
constexpr float DUR=END/float(FPS);
constexpr float T_ENTRY=.9f;     // first glint, high up and far away
constexpr float T_FRAG=4.55f;    // it breaks apart
constexpr float T_IMPACT=5.5f;   // strikes the plain, 3.6 km out
constexpr float T_QUAKE=6.1f;    // the ground wave arrives first
constexpr float T_SHOCK=9.5f;    // the blast front reaches the camera
}
