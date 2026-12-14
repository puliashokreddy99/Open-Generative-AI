// One edit clock for picture and sound. 24 fps, 240 frames = 10 s, three shots.
#pragma once
namespace clk{
constexpr int END=240;
// Shot A: their shadows on the wall, walking together.  Shot B: the wide reveal from behind.  Shot C: the wall again.
constexpr int CUT1=86, CUT2=166;
// He watches her walk.
constexpr float WATCH0=40, WATCH1=56;
// She looks back over her left shoulder; he is caught and looks up at the gulmohar.
// The wide reveal holds, then the lens zooms in on the two of them.
constexpr float ZOOM0=96, ZOOM1=120;
constexpr float LOOK_HEAD0=106, LOOK_HEAD1=115, LOOK_BACK0=124, LOOK_BACK1=133;
constexpr float CAUGHT=114, AWAY0=115, AWAY1=121, RETURN0=150, RETURN1=162;
// She sees the wall: their shadows walk together. She ducks her head and hugs her books.
constexpr float WALL0=135, WALL1=143, WALL_BACK0=154, WALL_BACK1=163, SHY0=145, SHY1=160;
// On the wall her shadow drifts back until its head rests on his shadow's shoulder; his shadow bows to it.
constexpr float LEAN0=172, LEAN1=200, BOW0=198, BOW1=214;
constexpr float FADE0=222;
}
