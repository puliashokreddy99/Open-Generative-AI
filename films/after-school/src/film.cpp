// After School. A schoolgirl walks home along a lane under cherry blossom; a boy from her class
// walks a few steps behind. She glances back, he pretends to look at the trees, she blushes.
// Sculpted satin figures (after C++ 3D Styles #502) under low golden-hour sun.
// Usage: film W H FIRST COUNT -> RGB24 frames on stdout;  film events -> CSV for the sound program.
#include "bench.hpp"
#include "clock.hpp"

namespace as{
using namespace clk;

// ---------------- walking ----------------
struct Walker{float S,lane,start,hip,ankle;};
const Walker GIRL{.47f,0.f,0.f,.70f,.075f},BOY{.53f,-.32f,-2.45f,.76f,.08f};
float speedGirl(float f){return 1.f+.24f*ease(HURRY0,HURRY1,f)-.1f*window(LOOK_HEAD0,LOOK_HEAD1,LOOK_BACK0,LOOK_BACK1,f);}
float speedBoy(float f){return 1.f-.05f*window(AWAY0,AWAY1,RETURN0,RETURN1,f)+.12f*ease(HURRY0+20,HURRY1+30,f);}
template<class F> float travelled(F v,float f){float d=0;for(float t=0;t<f;t+=.25f)d+=v(t)*.25f/24;return d;}
constexpr float SW=.38f;
struct Foot{V ankle;float pitch,u;};
Foot foot(const Walker&w,float d,int k,float x0){
 float L=2*w.S,off=k?.5f:0,p=d/L+off,n=floorf(p),u=p-n;
 float s=u<SW?curve(u/SW):1;
 float c=L*(SW-.72f-off);
 Foot F;F.u=u;
 float x=L*(n+s)+c;
 float lift=u<SW?.075f*sinf(pi*u/SW)*(1-.3f*u/SW):0;
 float heel=u>=SW?.55f*ease(.8f,1.f,u):.45f*sq(1-u/SW)*(u<.12f?1:0)+(.25f*ease(.25f,SW,u)*(u<SW?1:0))*-1;
 // toe-off raises the heel, the strike lands with the toe up
 F.pitch=u>=SW?-.55f*ease(.8f,1.f,u)+.22f*bell((u-SW)/.03f):-.35f*sq(1-u/SW)+.2f*ease(.2f,SW,u);
 (void)heel;
 float rise=F.pitch<0?.11f*sinf(-F.pitch):.0f;
 F.ankle=V(x0+x,w.ankle+lift+rise,w.lane+(k?1:-1)*.075f);
 return F;
}

struct Pose{
 Basis pelvis,chest,head;V gaze;
 float lid,smile,blush,brow,scale,phase,d;
 Foot feet[2];
};
Pose walk(const Walker&w,float d,float f,bool girl){
 Pose P{};P.d=d;P.scale=girl?1.f:1.06f;
 float L=2*w.S,ph=d/L;P.phase=ph;
 float x0=w.start+d;
 for(int k=0;k<2;k++)P.feet[k]=foot(w,d,k,w.start);
 float bob=.022f*(.5f+.5f*cosf(4*pi*(ph-SW)));
 float sway=.016f*sinf(2*pi*(ph-SW+.25f));
 P.pelvis=Basis{V(x0,w.hip*P.scale-bob,w.lane+sway)}.yaw(.09f*sinf(2*pi*(ph-SW+.25f)));
 P.chest=P.pelvis.yaw(-.15f*sinf(2*pi*(ph-SW+.25f)));
 return P;
}

// ---------------- the head ----------------
// One continuous head surface: an egg that narrows into the jaw, with soft fullness over the cheeks.
// Every facial feature is placed on this same surface by (azimuth, elevation).
V headPt(float th,float ph){
 V d(cosf(ph)*cosf(th),sinf(ph),cosf(ph)*sinf(th));
 V p(.128f*d.x,.14f*d.y,.122f*d.z);
 if(d.y<0){float t=powf(-d.y,1.3f);p.z*=1-.24f*t;p.x*=1-.04f*t;p.y*=1-.06f*t;}
 float cheek=expf(-sq(ph+.33f)/.06f-sq(abs(th)-.58f)/.1f)*cosf(th*.5f);
 float chin=expf(-sq(ph+.78f)/.03f-sq(th)/.06f);
 return p+d*(.009f*cheek+.006f*chin);
}
enum{ROAD,LINE,WALL,CAP,BARK,BLOSSOM,POLE,HOUSE,ROOF,SKIN,EYEW,IRIS,LASH,HAIR,MOUTH,SHIRT,NAVY,GREY,RIBBON,SOCK,LOAFER,SNEAKER,SOLE,BAG,STRAP,PETAL,GRASS};
struct Look{V skin,hair,shirt,lower;};
Ink I(unsigned c,int m){return Ink(c,m);}

struct Character{Basis head;float blush,scale;};
Character cast[2];

void face(Press&s,const Pose&P,bool girl){
 float k=P.scale;Basis h=P.head;
 auto H=[&](float x,float y,float z){return h.at(x*k,y*k,z*k);};
 Ink skin=I(girl?0xf5d2bd:0xe9c0a2,SKIN),hair=I(girl?0x2a1a14:0x1c1612,HAIR);
 auto S=[&](float th,float ph,float out=0){V q=headPt(th,ph);V n=unit(V(q.x/sq(.128f),q.y/sq(.14f),q.z/sq(.122f)));q+=n*out;return H(q.x,q.y,q.z);};
 s.patch(72,48,skin,[&](float u,float v){V q=headPt(u*tau+pi,mix(-1.5707f,1.5707f,v));return H(q.x,q.y,q.z);},true);
 { V q=headPt(0,-.2f);s.oval(H(q.x-.004f,q.y,0),h.x*(.012f*k),h.y*(.011f*k),h.z*(.01f*k),skin,14,10); }
 for(int j:{-1,1})s.oval(H(-.012f,-.015f,.122f*j),h.x*(.024f*k),h.y*(.034f*k),h.z*(.012f*k),skin,16,10);
 // eyes: white, an iris that aims at the gaze target, a lid that closes from above, a cheek that pushes from below
 float ew=girl?.027f:.024f,eh=girl?.034f:.029f;
 for(int j:{-1,1}){
   V ep=headPt(.4f*j,.04f);Basis e=Basis{H(ep.x-.015f,ep.y,ep.z*.97f),h.x,h.y,h.z}.yaw(-j*.42f);
   V rx=e.x*(.018f*k),ry=e.y*(eh*k),rz=e.z*(ew*k);
   s.oval(e.p,rx,ry,rz,I(0xfbf8f2,EYEW),24,16);
   V q=e.inv(P.gaze);float az=clamp(atan2f(q.z,q.x),-.75f,.75f),el=clamp(atan2f(q.y,sqrtf(q.x*q.x+q.z*q.z)),-.5f,.5f);
   V loc=V(cosf(el)*cosf(az),sinf(el),cosf(el)*sinf(az));
   V c=e.at(loc.x*.018f*k*.96f,loc.y*eh*k*.62f,loc.z*ew*k*.62f);
   V n=unit(e.dir(V(loc.x/.018f,loc.y/eh,loc.z/ew)));V u=unit(e.y-n*dot(e.y,n)),w=cross(n,u);
   float ir=(girl?.02f:.017f)*k;
   s.oval(c+n*(.001f*k),n*(.004f*k),u*(ir*1.08f),w*ir,I(girl?0x4a2a1a:0x2e2018,IRIS),20,12);
   // upper lid over a slightly larger shell
   float phiMax=mix(.55f,2.75f,P.lid);
   auto lidPt=[&](float th,float ph){return e.at(sinf(ph)*cosf(th)*.0205f*k,cosf(ph)*eh*1.1f*k,sinf(ph)*sinf(th)*ew*1.1f*k);};
   s.patch(16,8,skin,[&](float u,float v){return lidPt(mix(-1.65f,1.65f,u),v*phiMax);});
   s.sweep(16,5,I(0x1a120e,LASH),[&](float t){float th=mix(-1.35f,1.35f,t);return lidPt(th,phiMax)+e.x*(.0015f*k)+(girl?e.y*(.004f*k*bell((th*j-1.35f)/.3f)):O);},
     [&](float t){return V((girl?.0034f:.0024f)*k*(.6f+.4f*sinf(pi*t)));});
   float low=mix(.32f,.8f,P.smile*.85f);
   s.patch(16,4,skin,[&](float u,float v){return lidPt(mix(-1.5f,1.5f,u),pi-v*low);});
   // brow
   s.sweep(10,5,hair,[&](float t){return S(mix(.17f,.68f,t)*j,.4f+P.brow*.1f+.06f*sinf(pi*t)-.05f*t,.003f);},
     [&](float t){return V(.0052f*k*(1-.45f*t));});
 }
 // mouth: a soft crease whose corners lift with the smile
 s.sweep(14,5,I(0xa8544e,MOUTH),[&](float t){float th=mix(-.21f,.21f,t);return S(th,-.5f+P.smile*.085f*sq(th/.21f),.0008f);},
   [&](float t){return V(.0032f*k*(.7f+.3f*sinf(pi*t)));});
 // hair cap: covers top, sides and back, leaves the face open
 s.patch(40,14,hair,[&](float u,float v){
   float th=u*tau,front=.5f+.5f*cosf(th);
   float phm=mix(girl?2.05f:1.85f,girl?.62f:.55f,pow4(front)*1.f);
   phm=mix(phm,1.55f,bell(sinf(th)*1.0f)*.0f);
   float ph=v*phm;
   float lump=1.07f+.012f*sinf(th*9+ph*5);
   return H(-.005f+.13f*lump*sinf(ph)*cosf(th),.01f+.14f*lump*cosf(ph),.125f*lump*sinf(ph)*sinf(th));
 },true);
 if(girl){
   for(int i=0;i<7;i++){ // bangs falling over the forehead
     float z=mix(-.085f,.085f,i/6.f),y=.1f;
     float th=z/.11f*.85f;(void)y;V a=S(th*.8f,.95f,.012f),b=S(th,.36f+.06f*sinf(i*2.3f),.01f);
     s.cord(a,mix(a,b,.33f)+h.x*(.025f*k),mix(a,b,.66f)+h.x*(.018f*k),b,.017f*k,.006f*k,hair,10,8);
   }
   for(int j:{-1,1}){V a=H(.03f,.03f,.12f*j),b=H(.06f,-.09f,.115f*j);s.cord(a,a-h.y*(.04f*k)+h.x*(.02f*k),b+h.y*(.04f*k),b,.016f*k,.007f*k,hair,10,8);}
 }else{
   for(int i=0;i<9;i++){
     float th=-.7f+1.4f*i/8,z=sinf(th)*.11f;V a=H(.07f,.13f,z),b=H(.128f,.06f+.01f*sinf(i*3.1f),z*1.05f);
     s.cord(a,a+h.x*(.03f*k),b+h.y*(.02f*k),b,.02f*k,.007f*k,hair,10,8);
   }
   for(int i=0;i<6;i++){float th=tau*i/6+.3f;s.oval(H(-.02f+.05f*cosf(th),.15f,.06f*sinf(th)),h.x*(.04f*k),h.y*(.022f*k),h.z*(.04f*k),hair,14,8);}
 }
}

V ik(V a,V t,float l1,float l2,V pole){
 V d=t-a;float D=min(len(d),.999f*(l1+l2));V u=unit(d);
 float x=(l1*l1-l2*l2+D*D)/(2*D),y=sqrtf(max(0.f,l1*l1-x*x));
 V m=unit(pole-u*dot(pole,u));return a+u*x+m*y;
}

void body(Press&s,const Pose&P,bool girl,float f){
 float k=P.scale;
 Ink skin=I(girl?0xf5d2bd:0xe9c0a2,SKIN),shirt=I(0xf6f4ee,SHIRT),lower=girl?I(0x1f2a4a,NAVY):I(0x4a4d55,GREY);
 // legs
 for(int j=0;j<2;j++){
   float sg=j?1:-1;const Foot&F=P.feet[j];
   V hip=P.pelvis.at(0,-.02f*k,sg*.075f*k);
   V knee=ik(hip,F.ankle,.34f*k,.33f*k,P.pelvis.x*1.f+P.pelvis.z*(sg*.12f));
   if(girl){
     s.tube(hip,knee,.058f,.046f,skin,16);s.ball(knee,V(.046f),skin,14,10);
     s.tube(knee,F.ankle,.045f,.03f,skin,16);
     V sk=mix(knee,F.ankle,.18f);s.tube(sk,F.ankle+V(0,-.01f,0),.047f,.034f,I(0x1d2440,SOCK),16,false);
     s.tor(sk,unit(F.ankle-knee),orthogonal(unit(F.ankle-knee)),.047f,.006f,I(0x1d2440,SOCK),20,6);
   }else{
     s.tube(hip,knee,.072f,.06f,lower,16);s.ball(knee,V(.06f),lower,14,10);
     s.tube(knee,F.ankle+V(0,-.015f,0),.06f,.056f,lower,16,false);
   }
   Basis fb=Basis{F.ankle}.roll(F.pitch);
   if(girl){
     s.oval(fb.at(.055f,-.035f,0),fb.x*.105f,fb.y*.04f,fb.z*.045f,I(0x4a2a1c,LOAFER),24,12);
   }else{
     s.oval(fb.at(.06f,-.03f,0),fb.x*.12f,fb.y*.048f,fb.z*.052f,I(0x2b3140,SNEAKER),24,12);
     s.oval(fb.at(.06f,-.06f,0),fb.x*.125f,fb.y*.018f,fb.z*.055f,I(0xf2f0ea,SOLE),24,8);
   }
 }
 // pelvis, skirt or trousers
 Basis pv=P.pelvis;
 if(girl){
   float spread=P.feet[1].ankle.x-P.feet[0].ankle.x;
   Basis sk=pv.shift({0,.1f,0}).roll(-.06f-.04f*sinf(2*pi*P.phase))
     .pitch(.03f*spread);
   s.patch(64,6,lower,[&](float u,float v){
     float th=u*tau,pl=.012f*abs(sinf(th*12));
     float r=mix(.125f,.215f+.02f*cosf(th),v)+pl*v,y=mix(.0f,-.27f,v);
     return sk.at(r*cosf(th)*1.08f,y,r*sinf(th));
   },true);
   s.oval(pv.at(0,.12f,0),pv.x*.115f,pv.y*.06f,pv.z*.13f,lower,24,12);
 }else{
   s.oval(pv.at(0,0,0),pv.x*.115f*k,pv.y*.1f*k,pv.z*.145f*k,lower,24,14);
   s.tor(pv.at(0,.08f*k,0),pv.x,pv.z,.13f*k,.012f,I(0x1a1a1a,BAG),36,6);
 }
 // torso
 Basis ch=P.chest.shift({0,.0f,0});
 Basis ribs=Basis{P.pelvis.p,ch.x,ch.y,ch.z}.shift({0,.24f*k,0});
 s.oval(P.pelvis.at(0,.12f*k,0),ch.x*(.1f*k),ch.y*(.13f*k),ch.z*(.125f*k),shirt,28,16);
 s.oval(ribs.p,ch.x*(.112f*k),ch.y*(.16f*k),ch.z*((girl?.14f:.155f)*k),shirt,32,18);
 V neckBase=ribs.at(0,.12f*k,0),neckTop=P.head.at(-.01f*k,-.1f*k,0);
 s.tube(neckBase,neckTop,.04f*k,.037f*k,skin,14,false);
 s.tor(neckBase+ch.y*(.005f),ch.x,ch.z,.05f*k,.014f*k,shirt,28,8);
 if(girl){ // red ribbon bow
   Ink rb=I(0xc8323c,RIBBON);V c=ribs.at(.105f,.1f,0);
   for(int j:{-1,1})s.oval(c+ch.z*(.03f*j),ch.x*.012f,ch.y*.022f,ch.z*.03f,rb,14,8);
   s.oval(c,ch.x*.014f,ch.y*.015f,ch.z*.013f,rb,10,8);
   for(int j:{-1,1})s.cord(c,c-ch.y*.03f+ch.z*(.01f*j),c-ch.y*.06f+ch.z*(.02f*j),c-ch.y*.085f+ch.z*(.024f*j)+ch.x*.008f,.009f,.012f,rb,8,6);
 }
 // arms
 for(int j=0;j<2;j++){
   float sg=j?1:-1;
   V sh=ribs.at(-.005f,.1f*k,sg*.15f*k);
   V hand,pole;
   if(girl){hand=ribs.at(.125f,.02f+.02f*P.lid*0,sg*.088f);pole=-ch.x*.3f-ch.y*.8f+ch.z*(sg*.9f);}
   else{hand=P.pelvis.at(.035f,-.04f*k,sg*.155f*k);pole=-ch.x*.7f+ch.z*(sg*.8f);}
   V el=ik(sh,hand,.2f*k,.19f*k,pole);
   s.ball(sh,V(.052f*k),shirt,16,10);
   V cuff=mix(sh,el,.62f);
   s.tube(sh,cuff,.05f*k,.046f*k,shirt,14);
   s.tube(cuff,el,.034f*k,.032f*k,skin,12,false);s.ball(el,V(.032f*k),skin,12,8);
   s.tube(el,hand,.031f*k,.024f*k,skin,12,false);
   if(girl){ // a hand closed round the strap: palm, curled fingers, thumb on top
     V fw=unit(hand-el),up=ch.y;
     Basis hb{hand,fw,unit(up-fw*dot(up,fw)),O};hb.z=cross(hb.x,hb.y);
     s.oval(hb.at(.02f,0,0),hb.x*.035f,hb.y*.03f,hb.z*.022f,skin,16,10);
     s.oval(hb.at(.035f,-.004f,sg*-.012f),hb.x*.022f,hb.y*.032f,hb.z*.02f,skin,14,10);
     s.oval(hb.at(.03f,.022f,sg*.012f),hb.x*.024f,hb.y*.01f,hb.z*.011f,skin,12,8);
   }
 }
 // bags
 if(girl){
   Basis bag=Basis{ribs.p,ch.x,ch.y,ch.z}.shift({-.2f,-.02f,0});
   s.cushion(bag,V(.13f,.3f,.27f),.03f,I(0x5a3324,BAG));
   s.cushion(bag.shift({.0f,.1f,0}),V(.135f,.1f,.275f),.025f,I(0x4a2a1e,BAG));
   for(int j:{-1,1}){
     V a=ribs.at(-.12f,.13f,.085f*j),b=ribs.at(-.02f,.2f,.11f*j),c=ribs.at(.13f,.12f,.095f*j),d=ribs.at(.122f,-.06f,.1f*j);
     s.cord(a,b,c,d,.011f,.011f,I(0x3a2218,STRAP),20,6);
     s.cord(d,ribs.at(.08f,-.14f,.13f*j),ribs.at(-.08f,-.16f,.14f*j),ribs.at(-.16f,-.12f,.12f*j),.01f,.01f,I(0x3a2218,STRAP),12,6);
   }
 }else{
   V a=ribs.at(-.1f,.12f,-.1f),b=ribs.at(.05f,.19f,-.1f),c=ribs.at(.15f,.02f,.03f),d=P.pelvis.at(.02f,.02f,.17f);
   s.cord(a,b,c,d,.014f,.014f,I(0x2a2a2e,STRAP),24,6);
   s.cord(a,ribs.at(-.15f,0,-.05f),P.pelvis.at(-.12f,.05f,.12f),P.pelvis.at(-.05f,0,.2f),.014f,.014f,I(0x2a2a2e,STRAP),18,6);
   Basis bag=Basis{P.pelvis.at(-.03f,-.04f,.22f),P.pelvis.x,P.pelvis.y,P.pelvis.z}.pitch(.1f);
   s.cushion(bag,V(.28f,.21f,.07f),.025f,I(0x23304a,BAG));
 }
 // her ponytail: anchored at the crown, trailing behind the turn and bouncing with the step
 if(girl){
   Basis h=P.head;Ink hair=I(0x2a1a14,HAIR);
   V p=h.at(-.115f,.07f,0);s.tor(p,h.x,h.y,.026f,.012f,I(0xc8323c,RIBBON),16,6);
   V dir=unit(-h.x*.55f-Y*.8f);
   float swing=.25f*sinf(2*pi*(P.phase*2)-1.2f);
   for(int i=0;i<7;i++){
     float t=i/6.f;
     V side=unit(cross(Y,dir));
     V nd=unit(dir-Y*.05f+side*(swing*(.3f+t)*.5f));
     V q=p+nd*(.055f);
     float r=.034f*(1-.55f*t)+.006f;
     s.oval(mix(p,q,.5f),nd*.04f,cross(nd,side)*r,side*r*1.1f,hair,14,10);
     p=q;dir=unit(nd-Y*.25f+(-h.x)*.05f);
   }
 }
 (void)f;
}

float headTurnGirl(float f){return -1.25f*window(LOOK_HEAD0,LOOK_HEAD1,LOOK_BACK0,LOOK_BACK1,f);}

Pose girlPose(float f){
 float d=travelled(speedGirl,f);
 Pose P=walk(GIRL,d,f,true);
 float look=window(LOOK_HEAD0,LOOK_HEAD1,LOOK_BACK0,LOOK_BACK1,f);
 float shy=ease(LOOK_BACK0+4,LOOK_BACK1+20,f);
 P.chest=P.chest.yaw(-.4f*window(LOOK_HEAD0+3,LOOK_HEAD1+4,LOOK_BACK0,LOOK_BACK1-2,f)+.08f*shy);
 V neck=P.chest.at(0,.425f,0);
 Basis h=Basis{neck,P.chest.x,P.chest.y,P.chest.z}.yaw(headTurnGirl(f)*.95f).roll(-.08f-.24f*shy+.06f*look+.1f*ease(200,236,f)).pitch(.12f*shy+.05f*look);
 P.head=h.shift({.01f,.12f,0});
 Pose B=walk(BOY,travelled(speedBoy,f),f,false);
 V boyFace=B.pelvis.at(.1f,.7f,0);
 V ahead=P.head.at(2,-.15f-.3f*shy,0);
 float eyes=window(LOOK_EYES,LOOK_HEAD0+3,LOOK_BACK0+2,LOOK_BACK1-3,f);
 P.gaze=mix(ahead,boyFace,eyes);
 if(f>200)P.gaze=mix(P.gaze,P.head.at(2,.6f,.3f),ease(200,220,f));
 float blink=bell((f-44)/1.6f)+bell((f-LOOK_BACK1-6)/1.8f);
 P.lid=clamp(.12f+.5f*shy*(1-ease(200,220,f)*.5f)+blink,0.f,1.f);
 P.smile=.15f+.85f*ease(LOOK_BACK1-2,LOOK_BACK1+30,f);
 P.blush=ease(BLUSH0,BLUSH1,f);
 P.brow=.3f*look-.3f*shy;
 return P;
}
Pose boyPose(float f){
 float d=travelled(speedBoy,f);
 Pose P=walk(BOY,d,f,false);
 Pose G=walk(GIRL,travelled(speedGirl,f),f,true);
 float away=window(AWAY0,AWAY1,RETURN0,RETURN1,f);
 float caught=bell((f-CAUGHT-2)/3.f);
 P.chest=P.chest.yaw(.12f*away);
 V neck=P.chest.at(0,.455f,0);
 Basis h=Basis{neck,P.chest.x,P.chest.y,P.chest.z}.yaw(.55f*away).roll(-.1f+.42f*away+.05f*caught).pitch(-.05f*away);
 P.head=h.shift({.01f,.127f,0});
 V her=G.pelvis.at(.05f,.62f,0),tree=V(G.pelvis.p.x+1.5f,3.4f,-2.8f);
 P.gaze=mix(her,tree,ease(AWAY0-1,AWAY0+4,f)*(1-ease(RETURN0,RETURN1,f)));
 P.lid=clamp(.1f-.1f*caught+bell((f-130)/1.7f)+.25f*ease(RETURN1,RETURN1+20,f),0.f,1.f);
 P.smile=.05f+.6f*ease(SMILE_HIM,SMILE_HIM+30,f);
 P.blush=.6f*ease(AWAY0,AWAY1+30,f);
 P.brow=.9f*caught+.4f*away;
 return P;
}

// ---------------- the lane ----------------
void lane(Press&s,float cx){
 float x0=floorf(cx/2)*2-26,x1=x0+60;
 s.patch(30,8,I(0x55524f,ROAD),[&](float u,float v){return V(mix(x0,x1,u),0,mix(4.5f,-1.3f,v));});
 s.patch(30,1,I(0xe8e4da,LINE),[&](float u,float v){return V(mix(x0,x1,u),.004f,mix(-.95f,-1.07f,v));});
 s.patch(30,1,I(0x6f8a4a,GRASS),[&](float u,float v){return V(mix(x0,x1,u),0,mix(-1.3f,-1.45f,v));});
 // block wall with a coping, cherry trees behind
 s.box(V((x0+x1)/2,.7f,-1.58f),V(x1-x0,1.4f,.16f),I(0xc9c4bb,WALL));
 s.box(V((x0+x1)/2,1.44f,-1.58f),V(x1-x0,.08f,.22f),I(0x8f897f,CAP));
 for(float x=floorf(x0/5.2f)*5.2f;x<x1;x+=5.2f){
   int id=int(floorf(x/5.2f));
   float tx=x+1.3f*randf(id*7+1);
   V base(tx,0,-2.55f);
   s.tube(base,base+V(.1f,2.3f,0),.17f,.12f,I(0x3d2e26,BARK),10);
   for(int b=0;b<4;b++){
     float a=tau*randf(id*13+b);V p=base+V(.1f,1.9f+.25f*b,0),q=p+V(cosf(a)*1.1f,.9f+.3f*randf(id+b),sinf(a)*.8f);
     s.tube(p,q,.08f,.035f,I(0x3d2e26,BARK),7);
   }
   for(int c=0;c<16;c++){
     float a=tau*randf(id*31+c),r=1.4f*sqrtf(randf(id*17+c));
     V p=base+V(cosf(a)*r,2.8f+.9f*randf(id*5+c)-.25f*r,sinf(a)*r*.8f);
     float sz=.55f+.4f*randf(id*3+c);
     s.oval(p,X*sz,Y*sz*.72f,Z*sz,I(0xf4c6cf,BLOSSOM),14,9);
   }
 }
 for(float x=floorf(x0/17)*17+6;x<x1&&false;x+=17){
   s.tube(V(x,0,-1.25f),V(x,8,-1.25f),.15f,.12f,I(0x8d8a84,POLE),12);
   s.box(V(x,7.2f,-1.25f),V(.1f,.1f,1.4f),I(0x8d8a84,POLE));
 }
 for(float x=floorf(x0/9)*9;x<x1;x+=9){
   float w=6+2*randf(int(x)),h=4+1.5f*randf(int(x)+5);
   s.box(V(x,h/2,-8.5f),V(w,h,5),I(0xe6ded2,HOUSE));
   s.block(V(x,h+.9f,-8.5f),X*(w*.55f),Y*.9f,Z*3.f,I(0x4c5566,ROOF));
 }
}

// falling petals, a slow drift with the breeze
void petals(Press&s,float f,float cx){
 for(int i=0;i<90;i++){
   float t=f/24.f+randf(i*3)*20;
   float x=fmodf(randf(i*5)*12+t*.45f,12.f)-6+cx,y=3.2f-fmodf(t*.32f+randf(i*7)*3.2f,3.2f);
   float z=mix(-2.3f,.9f,randf(i*11))+.2f*sinf(t*1.3f+i);
   Basis b=Basis{V(x+.15f*sinf(t*2+i),y,z)}.yaw(t*2.1f+i).roll(sinf(t*3.1f+i)*1.2f).pitch(t*1.7f);
   s.oval(b.p,b.x*.016f,b.y*.003f,b.z*.012f,I(0xf7d3da,PETAL),8,4);
 }
}

struct Frame3{V eye,aim;float span;};
Frame3 shot(float f,V girl){
 float m=ease(70,236,f);
 Frame3 c;
 c.eye=girl+V(mix(3.0f,2.0f,m),mix(1.08f,1.14f,m),mix(2.35f,1.55f,m));
 c.aim=girl+V(mix(-1.05f,-.35f,m),mix(.8f,1.02f,m),mix(-.15f,0.f,m));
 c.span=mix(3.9f,2.25f,m);
 return c;
}

void take(int f,int w,int h){
 Pose G=girlPose(f),B=boyPose(f);
 Lens l(w,h);Press s;
 float gx=G.pelvis.p.x;
 lane(s,gx);petals(s,f,gx);
 body(s,G,true,f);face(s,G,true);
 body(s,B,false,f);face(s,B,false);
 cast[0]={G.head,G.blush,G.scale};cast[1]={B.head,B.blush,B.scale};
 Frame3 c=shot(f,V(gx,0,0));
 l.view(c.eye,c.aim,c.span,0);
 V sun=unit(V(.5f,.36f,.78f));
 l.light(sun,V(gx-1.2f,.6f,-.4f),9,2000,.012f);
 V sunCol=V(1.f,.8f,.58f)*1.2f,skyCol=V(.5f,.62f,.85f);
 auto shader=[&](Sample a)->V{
   V n=a.n,p=a.p,c=a.base;
   float nl=sat(a.nl),sh=a.sh,occ=1-.45f*a.ao;
   V amb=skyCol*(.28f+.18f*n.y)+V(.3f,.22f,.16f)*.18f*sat(-n.y+.3f);
   V diff=c*(sunCol*nl*sh+amb*occ);
   float spec=powf(sat(dot(a.ref,sun)),40)*sh;
   float rim=pow4(1-sat(a.nv));
   switch(a.m){
    case SKIN:{
      // a satin skin: wrapped light, warm scatter at the terminator, the blush on the cheek and ear
      float wrap=sat((dot(n,sun)+.35f)/1.35f);
      V col=c;
      for(auto&ch:cast){
        V q=ch.head.inv(p)/ch.scale;if(len2(q)>.05f)continue;
        float bl=0;
        for(int j:{-1,1})bl+=bell(len(q-headPt(.58f*j,-.3f))/.03f);
        bl+=.5f*bell(len(q-headPt(0,-.2f))/.016f);
        for(int j:{-1,1})bl+=.7f*bell(len(V(q.x+.012f,q.y+.015f,abs(q.z)-.122f))/.03f);
        col=mix(col,V(.98f,.5f,.52f),sat(bl)*ch.blush*.72f+sat(bl)*.12f);
      }
      V lit=col*(sunCol*wrap*mix(.35f,1.f,sh)+amb*occ)+V(.35f,.08f,.04f)*bell((dot(n,sun)-.05f)/.25f)*sh*.5f;
      return lit+sunCol*(.08f*spec+.06f*powf(sat(dot(a.ref,sun)),12)*sh)+V(1,.85f,.75f)*rim*.06f;
    }
    case EYEW: return c*(.45f+.4f*nl*sh+.2f*n.y)+sunCol*1.5f*powf(sat(dot(a.ref,sun)),180);
    case IRIS: return c*(.35f+.6f*nl*sh)+V(1,.97f,.9f)*(2.2f*powf(sat(dot(a.ref,sun)),220)+.5f*powf(sat(dot(a.ref,unit(V(-.2f,1,.3f)))),90));
    case HAIR:{float sheen=powf(sat(dot(a.ref,sun)),24)*sh;return diff+V(.75f,.55f,.4f)*sheen*.35f+V(.5f,.6f,.8f)*rim*.08f;}
    case MOUTH: case LASH: return diff*.8f;
    case SHIRT: case RIBBON: case NAVY: case GREY: case SOCK: return diff*(1.f+.08f*noise(p.x*300,p.y*300))+sunCol*.04f*spec+V(1,.9f,.8f)*rim*.05f;
    case LOAFER: case SNEAKER: case BAG: case STRAP: return diff+sunCol*.25f*spec;
    case SOLE: return diff;
    case ROAD:{
      float g=.85f+.12f*noise(p.x*7,p.z*7)+.06f*noise(p.x*40,p.z*40)+.04f*signedf(int(p.x*300),int(p.z*300));
      return diff*g*1.05f;
    }
    case LINE: return diff*(.9f+.1f*noise(p.x*20,p.z*20));
    case WALL:{
      float bx=fract((p.x+.2f*floorf(p.y/.2f))/.4f),by=fract(p.y/.2f);
      float mortar=(bx<.025f||by<.05f)?.8f:1.f;
      return diff*mortar*(.92f+.1f*noise(p.x*9,p.y*9));
    }
    case BLOSSOM:{
      float g=.75f+.25f*noise(p.x*6+p.z*3,p.y*6)+.15f*noise(p.x*25,p.y*25);
      V tr=V(1.f,.75f,.78f)*.35f*sat(-dot(n,sun)+.4f);
      return (c*g)*(sunCol*sat(dot(n,sun)*.5f+.5f)*mix(.7f,1.f,sh)+amb*1.3f)+tr+V(.08f,.04f,.05f);
    }
    case PETAL: return c*(sunCol*.8f+amb)+V(.3f,.12f,.12f);
    case HOUSE: case ROOF: case POLE: case CAP: case BARK: case GRASS: return diff;
   }
   return diff;
 };
 auto safe=[&](Sample a)->V{V c=shader(a);return std::isfinite(c.x+c.y+c.z)?c:V(.95f,.78f,.8f);};
 l.shoot(s,safe,[&](V v){float t=sat(v.y*2.2f+.05f);return mix(V(1.f,.83f,.7f),V(.42f,.6f,.9f),sqrtf(t));},.3f);
 l.lensblur(l.cam.focus,7.5f,.5f,8);
 l.f.halo(.12f,.85f,.02f);
 float fade=ease(END,FADE0,f)*ease(0,5,f);
 l.print(.42f,.01f,.84f,1.02f*fade);
}
}// as

int main(int argc,char**argv){
 using namespace as;
 if(argc==2&&std::string(argv[1])=="events"){
   std::printf("frame,g_d,b_d,gL,gR,bL,bR,g_blush,look,away,cam_x\n");
   for(int f=0;f<clk::END;f++){
     Pose G=girlPose(f),B=boyPose(f);
     float look=window(clk::LOOK_HEAD0,clk::LOOK_HEAD1,clk::LOOK_BACK0,clk::LOOK_BACK1,f);
     float away=window(clk::AWAY0,clk::AWAY1,clk::RETURN0,clk::RETURN1,f);
     std::printf("%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.3f\n",f,G.d,B.d,G.feet[0].u,G.feet[1].u,B.feet[0].u,B.feet[1].u,G.blush,look,away,G.pelvis.p.x);
   }
   return 0;
 }
 if(argc==3&&std::string(argv[1])=="facetest"){
   float yaw=atof(argv[2]);int w=640,h=640;
   Lens l(w,h);Press s;
   for(int g=0;g<2;g++){
     Pose P=g?boyPose(140):girlPose(150);
     P.head=Basis{V(0,1.3f,g?.19f:-.19f)}.yaw(yaw);P.gaze=P.head.at(2,0,0);
     cast[g]={P.head,g?0.f:1.f,P.scale};
     face(s,P,!g);
   }
   l.view(V(1.6f,1.33f,0),V(0,1.3f,0),.85f,0);
   V sun=unit(V(.5f,.36f,.78f));l.light(sun,V(0,1.3f,0),1,800,.002f);
   l.shoot(s,[&](Sample a)->V{V c=a.base;if(a.m==SKIN){for(auto&ch:cast){V q=ch.head.inv(a.p)/ch.scale;if(len2(q)>.05f)continue;float bl=0;for(int j:{-1,1})bl+=bell(len(q-headPt(.58f*j,-.3f))/.03f);c=mix(c,V(.98f,.5f,.52f),sat(bl)*ch.blush*.72f);}}
     return c*(.35f+.75f*sat(a.nl)*a.sh)+V(1)*.15f*powf(sat(dot(a.ref,sun)),60);},[](V){return V(.5f,.55f,.6f);},.3f);
   l.print(0,0,.9f,1);return 0;
 }
 if(argc!=5)return 2;
 int w=atoi(argv[1]),h=atoi(argv[2]),f=atoi(argv[3]),n=atoi(argv[4]);
 for(int i=f;i<f+n;i++)take(i,w,h);
}
