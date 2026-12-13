// One edit clock shared by picture and sound (24 fps frames).
#pragma once
struct Drip{float grow,release,r;};
namespace clk{
constexpr int CUT1=132,CUT2=290,BLACK=462,END=492;
constexpr float FALL=7;                 // frames from release to the water
constexpr Drip drips[3]={{0,23,.05f},{40,255,.075f},{272,470,.07f}};
constexpr float ARRIVE=342;             // the boat settles over the far focus
constexpr float LEAF_HOP=109;           // first echo gathers under the leaf
constexpr float IMPULSE=.012f;          // strike strength for a 0.06 drop
constexpr float SNUFF=.9f;              // boat strain that puts the flame out
}
