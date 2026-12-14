// One edit clock for picture and sound. 24 fps, 240 frames = 10 s, three shots.
#pragma once
namespace clk{
constexpr int END=240;
// A: both of them, three-quarter front, he sketches as he walks.  B: Arjun, three-quarter front, medium.  C: Meera.
constexpr int CUT1=100, CUT2=196;
// He glances up from the page at her, twice.
constexpr float GLANCE1=30, GLANCE2=64;
// She looks back over her right shoulder and catches him; he looks up at the same moment.
constexpr float LOOK_HEAD0=84, LOOK_HEAD1=96, LOOK_BACK0=140, LOOK_BACK1=152;
constexpr float MEET=103;
// He snaps the book shut, swings it behind his back, puts his free hand to the back of his neck.
constexpr float SNAP0=107, SNAP1=111, HIDE0=110, HIDE1=124, NECK0=116, NECK1=130;
// Embarrassed: head down and away, blush, a sheepish smile; then a peek back up at her.
constexpr float SHY0=110, SHY1=136, PEEK0=168, PEEK1=180;
// She walks on smiling, and steals one more look with her eyes.
constexpr float STEAL0=214, STEAL1=222, STEAL2=230;
constexpr float FADE0=226;
}
