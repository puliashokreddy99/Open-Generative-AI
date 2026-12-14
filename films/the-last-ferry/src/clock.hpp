#pragma once
// One edit clock for picture and sound, in seconds. 24 fps, 12 s, one shot.
namespace clk{
constexpr int FPS=24,END=288;
constexpr float DUR=END/float(FPS);
constexpr float DEPART_HORN=.35f;           // one prolonged blast as she clears the quay
// the late passenger's last steps (right foot lands in the puddle)
constexpr float R1=2.70f,L1=3.15f,R2=3.62f,L2=4.08f;
constexpr float SPLASH=R2;
// the ferry slips into the fog bank and turns inside it
constexpr float TURN0=6.9f,TURN1=8.4f;
// he gives up and starts to turn away; two short blasts stop him (two short = altering course to port)
constexpr float AWAY0=6.85f,AWAY1=7.55f;
constexpr float HORN1=7.70f,HORN2=8.22f,BLAST=.34f;
constexpr float BACK0=8.75f,BACK1=9.35f;
constexpr float TOE0=9.9f,TOE1=10.45f;
constexpr float FADE0=11.2f;
}
