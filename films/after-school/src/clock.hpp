// One edit clock for picture and sound. 24 fps, 240 frames = 10 s, one travelling shot.
#pragma once
namespace clk{
constexpr int END=240;
// She looks back over her right shoulder.
constexpr float LOOK_EYES=56, LOOK_HEAD0=59, LOOK_HEAD1=72, LOOK_BACK0=100, LOOK_BACK1=115;
// He is caught watching, and pretends to study the blossom.
constexpr float CAUGHT=80, AWAY0=83, AWAY1=91, RETURN0=150, RETURN1=168;
// Her blush, her quickened step, his small smile.
constexpr float BLUSH0=102, BLUSH1=150, HURRY0=118, HURRY1=160, SMILE_HIM=170;
constexpr float FADE0=226;
}
