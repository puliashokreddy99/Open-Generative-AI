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
 Pose P{};P.d=d;P.scale=girl?1.f:1.08f;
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
enum{ROAD,LINE,WALL,CAP,BARK,BLOSSOM,POLE,HOUSE,ROOF,SKIN,EYEW,IRIS,LASH,HAIR,MOUTH,SHIRT,NAVY,GREY,RIBBON,SOCK,LOAFER,SNEAKER,SOLE,BAG,STRAP,PETAL,GRASS,CHECK,GOLD,FRAME,BOOK,BINDI};
constexpr unsigned SKIN_MEERA=0xd9a27c,SKIN_ARJUN=0xc68c62,HAIR_BLACK=0x141114;
struct Look{V skin,hair,shirt,lower;};
Ink I(unsigned c,int m){return Ink(c,m);}

struct Character{Basis head;float blush,scale;};
Character cast[2];

void face(Press&s,const Pose&P,bool girl){
 float k=P.scale;Basis h=P.head;
 auto H=[&](float x,float y,float z){return h.at(x*k,y*k,z*k);};
 Ink skin=I(girl?SKIN_MEERA:SKIN_ARJUN,SKIN),hair=I(HAIR_BLACK,HAIR);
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
   s.oval(c+n*(.001f*k),n*(.004f*k),u*(ir*1.08f),w*ir,I(girl?0x3a2214:0x33200f,IRIS),20,12);
   // upper lid over a slightly larger shell
   float phiMax=mix(.55f,2.75f,P.lid);
   auto lidPt=[&](float th,float ph){return e.at(sinf(ph)*cosf(th)*.0205f*k,cosf(ph)*eh*1.1f*k,sinf(ph)*sinf(th)*ew*1.1f*k);};
   s.patch(16,8,skin,[&](float u,float v){return lidPt(mix(-1.65f,1.65f,u),v*phiMax);});
   s.sweep(16,5,I(0x1a120e,LASH),[&](float t){float th=mix(-1.35f,1.35f,t);return lidPt(th,phiMax)+e.x*(.0015f*k)+(girl?e.y*(.004f*k*bell((th*j-1.35f)/.3f)):O);},
     [&](float t){return V((girl?.0044f:.0026f)*k*(.6f+.4f*sinf(pi*t)));});
   float low=mix(.32f,.8f,P.smile*.85f);
   s.patch(16,4,skin,[&](float u,float v){return lidPt(mix(-1.5f,1.5f,u),pi-v*low);});
   // brow
   s.sweep(10,5,hair,[&](float t){return S(mix(.17f,.68f,t)*j,.4f+P.brow*.1f+.06f*sinf(pi*t)-.05f*t,.003f);},
     [&](float t){return V((girl?.0048f:.0068f)*k*(1-.4f*t));});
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
 auto cap=[&](float th,float ph,float out){float lump=1.07f+.012f*sinf(th*9+ph*5)+out;
   return H(-.005f+.13f*lump*sinf(ph)*cosf(th),.01f+.14f*lump*cosf(ph),.125f*lump*sinf(ph)*sinf(th));};
 if(girl){
   // centre parting from the hairline to the crown, hair swept smoothly to each side
   s.sweep(14,5,skin,[&](float t){return cap(0,mix(.6f,.05f,t),.004f);},[&](float){return V(.0028f*k);});
   for(int j:{-1,1})for(int i=0;i<5;i++){
     s.sweep(14,5,hair,[&](float t){return cap(j*mix(.04f,.95f+.32f*i,t),mix(.1f,.6f+.3f*i,t),.006f);},[&](float t){return V(.005f*k*sinf(pi*sat(t*1.05f)));});}
   // bindi, nose stud
   s.oval(S(0,.47f,.0015f),h.x*(.0035f*k),h.y*(.0085f*k),h.z*(.0085f*k),I(0x8a1020,BINDI),12,8);
   { V q=headPt(0,-.2f);s.ball(H(q.x+.002f,q.y-.004f,-.011f),V(.0032f*k),I(0xe8b84a,GOLD),8,6); }
   // gold drops below each ear: a small flower and a pendant
   for(int j:{-1,1}){V e=H(-.012f,-.052f,.124f*j);
     for(int p=0;p<5;p++){float a=tau*p/5;s.ball(e+h.x*(.008f*k*cosf(a))+h.y*(.008f*k*sinf(a)),V(.0055f*k),I(0xe8b84a,GOLD),8,6);}
     s.ball(e,V(.004f*k),I(0xc23a2a,GOLD),8,6);s.ball(e-h.y*(.022f*k),V(.0065f*k),I(0xe8b84a,GOLD),10,8);}
 }else{
   // a mop of loose black curls over the crown, temples and nape
   for(int i=0;i<240;i++){
     float th=tau*randf(i*3+11),ph=mix(.05f,1.9f,sqrtf(randf(i*7+5)));
     if(cosf(th)>.3f&&ph>.62f)continue;
     if(abs(sinf(th))>.8f&&ph>1.45f)continue;
     V p=cap(th,ph,.008f+.02f*randf(i*13));float r=(.016f+.011f*randf(i*17))*k;
     s.oval(p,h.x*r,h.y*(r*.85f),h.z*r,hair,12,8);
   }
   // curls tumbling onto the forehead
   for(int i=0;i<8;i++){
     float th=mix(-.62f,.62f,i/7.f)+.05f*signedf(i);
     V a=cap(th,.25f,.05f),b=S(th*1.05f,.5f-.06f*randf(i+40),.02f);
     V m=mix(a,b,.55f)+h.x*(.035f*k)+h.z*(.012f*k*signedf(i*5));
     s.cord(a,m,b+h.y*(.03f*k)+h.x*(.02f*k),b,.022f*k,.008f*k,hair,12,7);
     s.tor(b+h.x*(.004f*k),h.x,h.z,.008f*k,.004f*k,hair,10,5);
   }
   // round black spectacles resting on the nose and ears
   Ink fr=I(0x16130f,FRAME);
   V inner[2],outer[2];
   for(int j:{-1,1}){
     V ep=headPt(.4f*j,.035f);V n=unit(h.dir(V(1,0,-.38f*j)));
     V c=H(ep.x+.024f,ep.y,ep.z*.99f);
     V u=unit(h.y-n*dot(h.y,n)),w=cross(n,u);
     s.tor(c,u,w,.032f*k,.0042f*k,fr,40,8);
     inner[j>0]=c-h.z*(j*.033f*k);outer[j>0]=c+h.z*(j*.031f*k)-h.x*(.004f*k);
     s.cord(outer[j>0],outer[j>0]-h.x*(.03f*k)+h.z*(.012f*j*k),H(-.04f,.015f,.13f*j),H(-.07f,-.01f,.128f*j),.003f*k,.003f*k,fr,12,5);
   }
   V mid=H(headPt(0,.06f).x+.016f,.06f,0);
   (void)mid;s.cord(inner[0],mix(inner[0],inner[1],.3f)+h.y*(.008f*k),mix(inner[0],inner[1],.7f)+h.y*(.008f*k),inner[1],.0035f*k,.0035f*k,fr,10,5);
 }
}

V ik(V a,V t,float l1,float l2,V pole){
 V d=t-a;float D=min(len(d),.999f*(l1+l2));V u=unit(d);
 float x=(l1*l1-l2*l2+D*D)/(2*D),y=sqrtf(max(0.f,l1*l1-x*x));
 V m=unit(pole-u*dot(pole,u));return a+u*x+m*y;
}

void body(Press&s,const Pose&P,bool girl,float f){
 float k=P.scale;
 Ink skin=I(girl?SKIN_MEERA:SKIN_ARJUN,SKIN),white=I(0xf3f2ee,SHIRT),check=I(0xa9bde4,CHECK),navy=I(girl?0x1e2a5c:0x1c2240,NAVY);
 Ink olive=I(0x6e6c3c,BAG),oliveDark=I(0x4f4e2a,STRAP);
 // legs
 V hips[2],knees[2],ankles[2];
 for(int j=0;j<2;j++){
   float sg=j?1:-1;const Foot&F=P.feet[j];
   V hip=P.pelvis.at(0,-.02f*k,sg*.075f*k);
   V knee=ik(hip,F.ankle,.34f*k,.33f*k,P.pelvis.x*1.f+P.pelvis.z*(sg*.12f));
   hips[j]=hip;knees[j]=knee;ankles[j]=F.ankle;
   Basis fb=Basis{F.ankle}.roll(F.pitch);
   if(girl){
     s.tube(hip,knee,.058f,.046f,skin,16);s.ball(knee,V(.046f),skin,14,10);
     s.tube(knee,F.ankle,.045f,.03f,skin,16);
     V sk=mix(knee,F.ankle,.5f);Ink sock=I(0xf4f3ef,SOCK);
     s.tube(sk,F.ankle+V(0,-.01f,0),.041f,.034f,sock,16,false);
     s.tor(sk,unit(F.ankle-knee),orthogonal(unit(F.ankle-knee)),.041f,.007f,sock,20,6);
     // black Mary Janes with a strap over the instep
     Ink sh=I(0x15131a,LOAFER);
     s.oval(fb.at(.055f,-.035f,0),fb.x*.105f,fb.y*.04f,fb.z*.046f,sh,24,12);
     s.tor(fb.at(.045f,-.012f,0),fb.y*.3f+fb.x*.95f,fb.z,.046f,.006f,sh,20,5);
   }else{
     s.tube(hip,knee,.072f,.06f,navy,16);s.ball(knee,V(.06f),navy,14,10);
     s.tube(knee,F.ankle+V(0,-.015f,0),.06f,.057f,navy,16,false);
     s.oval(fb.at(.06f,-.03f,0),fb.x*.12f,fb.y*.05f,fb.z*.054f,I(0xefeeea,SNEAKER),24,12);
     s.oval(fb.at(.06f,-.062f,0),fb.x*.127f,fb.y*.016f,fb.z*.057f,I(0xd9d7d0,SOLE),24,8);
     s.oval(fb.at(.1f,-.015f,0),fb.x*.035f,fb.y*.02f,fb.z*.03f,I(0xd9d7d0,SOLE),12,6);
   }
 }
 Basis pv=P.pelvis;
 Basis ch=P.chest;
 Basis ribs=Basis{P.pelvis.p,ch.x,ch.y,ch.z}.shift({0,.24f*k,0});
 if(girl){
   // navy pinafore: pleated skirt to below the knee, fitted bodice, light-blue check shirt beneath
   float spread=P.feet[1].ankle.x-P.feet[0].ankle.x;
   Basis sk=pv.shift({0,.1f,0}).roll(-.05f-.04f*sinf(2*pi*P.phase)).pitch(.03f*spread);
   s.patch(72,16,navy,[&](float u,float v){
     float th=u*tau,pl=.013f*abs(sinf(th*14));
     float r=mix(.125f,.225f+.02f*cosf(th),v)+pl*v,y=mix(.0f,-.4f,v);
     V q=sk.at(r*cosf(th)*1.08f,y,r*sinf(th));
     // the cloth is carried by whichever leg reaches it: find each leg at this height and keep the hem outside it
     for(int j=0;j<2;j++){
       V a=hips[j],b=knees[j],c=ankles[j];V leg;
       if(q.y>=b.y)leg=mix(a,b,sat((a.y-q.y)/max(.01f,a.y-b.y)));else leg=mix(b,c,sat((b.y-q.y)/max(.01f,b.y-c.y)));
       V axis=sk.p+sk.y*(y),dl=leg-axis,dq=q-axis;dl.y=0;dq.y=0;
       float ll=len(dl),lq=len(dq);if(lq<1e-4f||ll<1e-4f)continue;
       float cosd=dot(dl,dq)/(ll*lq),need=(ll+.085f)*sqrtf(sat((cosd-.2f)/.8f));
       if(need>lq){V push=dq*((need-lq)/lq);q+=push;}
     }
     return q;
   },true);
   s.oval(pv.at(0,.12f,0),pv.x*.112f,pv.y*.07f,pv.z*.128f,navy,24,12);
   s.oval(P.pelvis.at(0,.13f,0),ch.x*.1f,ch.y*.13f,ch.z*.125f,navy,28,16);
   s.oval(ribs.p,ch.x*.112f,ch.y*.16f,ch.z*.14f,navy,32,18);
   s.tor(pv.at(0,.17f,0),ch.x,ch.z,.122f,.012f,navy,36,6);
   // the shirt showing in the V of the bodice, and its collar
   s.oval(ribs.at(.075f,.1f,0),ch.x*.035f,ch.y*.055f,ch.z*.045f,check,20,12);
   for(int j:{-1,1})s.oval(ribs.at(.07f,.13f,.032f*j),ch.x*.025f,ch.y*.008f,ch.z*.032f,check,14,8);
 }else{
   s.oval(pv.at(0,0,0),pv.x*.115f*k,pv.y*.1f*k,pv.z*.145f*k,navy,24,14);
   s.tor(pv.at(0,.08f*k,0),pv.x,pv.z,.13f*k,.013f,I(0x151515,BAG),36,6);
   s.oval(P.pelvis.at(0,.12f*k,0),ch.x*(.1f*k),ch.y*(.13f*k),ch.z*(.125f*k),white,28,16);
   s.oval(ribs.p,ch.x*(.112f*k),ch.y*(.16f*k),ch.z*(.155f*k),white,32,18);
   // navy tie: knot at the collar, blade lying on the shirt
   Ink tie=I(0x1b2347,NAVY);
   s.oval(ribs.at(.112f*k,.118f*k,0),ch.x*.014f,ch.y*.018f,ch.z*.016f,tie,12,8);
   s.patch(2,14,tie,[&](float u,float v){
     float y=mix(.1f,-.2f,v)*k,w=mix(.012f,.026f,v)*(u*2-1)*(v>.95f?(1-u*0):1);
     float front=max(.112f*k*sqrtf(sat(1-sq(y/(.16f*k)))),.1f*k*sqrtf(sat(1-sq((y+.12f*k)/(.13f*k)))));
     return ribs.at(front+.007f,y-(v>.97f?.012f*(1-abs(u*2-1)):0),w);
   });
   // pocket and school badge on the left breast
   s.oval(ribs.at(.106f,.03f,-.065f),ch.x*.008f,ch.y*.032f,ch.z*.032f,white,14,8);
   s.oval(ribs.at(.112f,.035f,-.065f),ch.x*.004f,ch.y*.013f,ch.z*.013f,I(0x2c4a8a,NAVY),14,8);
 }
 V neckBase=ribs.at(0,.12f*k,0),neckTop=P.head.at(-.01f*k,-.1f*k,0);
 s.tube(neckBase,neckTop,.04f*k,.037f*k,skin,14,false);
 s.tor(neckBase+ch.y*(.005f),ch.x,ch.z,.05f*k,.014f*k,girl?check:white,28,8);
 // books she holds against her chest
 Basis book=Basis{ribs.at(.19f,-.03f,0),ch.x,ch.y,ch.z}.roll(.08f);
 if(girl){
   s.box(book,V(-.014f,0,0),V(.026f,.25f,.19f),I(0x2f5fa8,BOOK));
   s.box(book,V(.014f,-.01f,.008f),V(.024f,.24f,.18f),I(0xe08a2e,BOOK));
 }
 // arms
 for(int j=0;j<2;j++){
   float sg=j?1:-1;
   V sh=ribs.at(-.005f,.1f*k,sg*(girl?.14f:.15f)*k);
   V hand,pole;
   if(girl){hand=book.at(.0f,-.02f+.02f*sg,sg*.11f);pole=-ch.x*.2f-ch.y*.8f+ch.z*(sg*.9f);}
   else{hand=P.pelvis.at(.035f,-.04f*k,sg*.155f*k);pole=-ch.x*.7f+ch.z*(sg*.8f);}
   V el=ik(sh,hand,.2f*k,.19f*k,pole);
   Ink sleeve=girl?check:white;
   s.ball(sh,V(.052f*k),sleeve,16,10);
   V cuff=mix(sh,el,.6f);
   s.tube(sh,cuff,.05f*k,.047f*k,sleeve,14);
   s.tube(cuff,el,.034f*k,.032f*k,skin,12,false);s.ball(el,V(.032f*k),skin,12,8);
   s.tube(el,hand,.031f*k,.024f*k,skin,12,false);
   if(girl){ // palm flat on the book's edge, fingers wrapped over the front cover, thumb behind
     Basis hb{hand,ch.x,ch.y,ch.z*sg};
     s.oval(hb.at(0,0,.008f),hb.x*.03f,hb.y*.036f,hb.z*.014f,skin,16,10);
     s.oval(hb.at(.03f,-.004f,-.012f),hb.x*.012f,hb.y*.034f,hb.z*.022f,skin,14,10);
     s.oval(hb.at(-.028f,.006f,-.008f),hb.x*.01f,hb.y*.022f,hb.z*.016f,skin,12,8);
   }else if(j==0){ // his watch, just above the pocket
     V a=mix(el,hand,.86f);s.tor(a,unit(hand-el),orthogonal(unit(hand-el)),.029f*k,.009f*k,I(0x111111,FRAME),18,6);
   }
 }
 // olive backpacks
 {
   Basis bag=Basis{ribs.p,ch.x,ch.y,ch.z}.shift({-.2f*k,-.03f,0});
   V size=girl?V(.12f,.3f,.26f):V(.15f,.36f,.3f);
   s.cushion(bag,size,.035f,olive);
   s.cushion(bag.shift({-.07f*k,-.07f,0}),V(.06f,.14f,size.z*.8f),.02f,olive);
   s.cushion(bag.shift({.0f,size.y*.36f,0}),V(size.x*1.04f,.08f,size.z*1.02f),.025f,oliveDark);
   for(int j:{-1,1}){
     V a=ribs.at(-.12f,.13f,.085f*j),b=ribs.at(-.02f,.2f*k,.11f*j),c=ribs.at(.125f*k,.12f,.1f*j),d=ribs.at(.115f*k,-.05f,.125f*j);
     s.cord(a,b,c,d,.012f,.012f,oliveDark,20,6);
     s.cord(d,ribs.at(.06f,-.13f,.15f*j),ribs.at(-.08f,-.15f,.15f*j),ribs.at(-.16f,-.12f,.12f*j),.011f,.011f,oliveDark,12,6);
   }
 }
 // her two braids, from behind the ears over the front of the shoulders, each tied with a white bow
 if(girl){
   Basis h=P.head;Ink hair=I(HAIR_BLACK,HAIR),ribbon=I(0xf6f6f8,RIBBON);
   float swing=.012f*sinf(2*pi*(P.phase*2)-1.2f);
   for(int j:{-1,1}){
     V a=h.at(-.05f,-.06f,.105f*j),b=a-Y*.12f+ch.x*.03f+ch.z*(.03f*j);
     V c=ribs.at(.1f,.02f,.13f*j)+ch.x*swing,d=ribs.at(.125f,-.26f,.105f*j)+ch.x*(swing*2);
     V side=ch.z;int n=22;
     for(int i=0;i<n;i++){
       float t=(i+.5f)/n;V p=bez(a,b,c,d,t),q=bez(a,b,c,d,t+.01f);V tg=unit(q-p);
       V sd=unit(side-tg*dot(side,tg));
       float r=mix(.03f,.017f,t)*(t>.93f?1.3f:1);
       V o=sd*(r*.45f*((i%2)?1:-1));
       s.oval(p+o,tg*(r*1.25f),sd*(r*.75f),cross(tg,sd)*(r*.8f),hair,12,8);
     }
     float tb=.34f;V p=bez(a,b,c,d,tb),q=bez(a,b,c,d,tb+.01f);V tg=unit(q-p),sd=unit(side-tg*dot(side,tg)),fw=cross(sd,tg);
     V knot=p+fw*.028f;
     for(int l:{-1,1})s.oval(knot+sd*(.034f*l)+tg*-.004f,tg*.026f,sd*.036f,fw*.012f,ribbon,16,10);
     s.ball(knot,V(.014f),ribbon,12,8);
     for(int l:{-1,1})s.cord(knot,knot+tg*.02f+sd*(.008f*l),knot+tg*.04f+sd*(.016f*l),knot+tg*.06f+sd*(.02f*l)+fw*.004f,.008f,.011f,ribbon,8,5);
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
 s.box(V((x0+x1)/2,.7f,-1.58f),V(x1-x0,1.4f,.16f),I(0xe3cfa2,WALL));
 s.box(V((x0+x1)/2,1.44f,-1.58f),V(x1-x0,.08f,.22f),I(0xb98a5a,CAP));
 for(float x=floorf(x0/5.2f)*5.2f;x<x1;x+=5.2f){
   int id=int(floorf(x/5.2f));
   float tx=x+1.3f*randf(id*7+1);
   V base(tx,0,-2.55f);
   s.tube(base,base+V(.1f,2.3f,0),.17f,.12f,I(0x3d2e26,BARK),10);
   for(int b=0;b<4;b++){
     float a=tau*randf(id*13+b);V p=base+V(.1f,1.9f+.25f*b,0),q=p+V(cosf(a)*1.1f,.9f+.3f*randf(id+b),sinf(a)*.8f);
     s.tube(p,q,.08f,.035f,I(0x3d2e26,BARK),7);
   }
   for(int c=0;c<22;c++){
     float a=tau*randf(id*31+c),r=1.6f*sqrtf(randf(id*17+c));
     V p=base+V(cosf(a)*r,2.8f+.9f*randf(id*5+c)-.25f*r,sinf(a)*r*.8f);
     float sz=.45f+.4f*randf(id*3+c);
     unsigned col=randf(id*41+c)<.62f?(randf(id*43+c)<.5f?0xe8502a:0xf0702e):(randf(id*47+c)<.5f?0x5d8a35:0x46702c);
     s.oval(p,X*sz,Y*sz*.62f,Z*sz,I(col,BLOSSOM),14,9);
   }
 }
 for(float x=floorf(x0/17)*17+6;x<x1&&false;x+=17){
   s.tube(V(x,0,-1.25f),V(x,8,-1.25f),.15f,.12f,I(0x8d8a84,POLE),12);
   s.box(V(x,7.2f,-1.25f),V(.1f,.1f,1.4f),I(0x8d8a84,POLE));
 }
 for(float x=floorf(x0/9)*9;x<x1;x+=9){
   float w=6+2*randf(int(x)),h=4+1.5f*randf(int(x)+5);
   unsigned hc[]={0xf0dfa8,0xcfe2c3,0xf2d0c0,0xe9e2d4};s.box(V(x,h/2,-8.5f),V(w,h,5),I(hc[int(fabsf(x))%4],HOUSE));
   s.block(V(x,h+.9f,-8.5f),X*(w*.55f),Y*.9f,Z*3.f,I(0x4c5566,ROOF));
 }
}

// falling petals, a slow drift with the breeze
V keepClear[2],lensEye;
struct Frame3{V eye,aim;float span;};
Frame3 shot(float f,V girl);
void petals(Press&s,float f,float cx){
 for(int i=0;i<90;i++){
   float t=f/24.f+randf(i*3)*20;
   float x=fmodf(randf(i*5)*12+t*.45f,12.f)-6+cx,y=3.2f-fmodf(t*.32f+randf(i*7)*3.2f,3.2f);
   float z=mix(-2.3f,.9f,randf(i*11))+.2f*sinf(t*1.3f+i);
   {V q(x+.15f*sinf(t*2+i),y,z);bool block=false;for(int c=0;c<2;c++){V d=keepClear[c]-lensEye,e=q-lensEye;float t=clamp(dot(e,d)/len2(d),0.f,1.2f);if(len(e-d*t)<.3f)block=true;}if(block)continue;}
   Basis b=Basis{V(x+.15f*sinf(t*2+i),y,z)}.yaw(t*2.1f+i).roll(sinf(t*3.1f+i)*1.2f).pitch(t*1.7f);
   s.oval(b.p,b.x*.016f,b.y*.003f,b.z*.012f,I(randf(i*19)<.5f?0xe8502a:0xf3843a,PETAL),8,4);
 }
}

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
 keepClear[0]=G.head.p;keepClear[1]=B.head.p;lensEye=shot(f,V(G.pelvis.p.x,0,0)).eye;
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
        col=mix(col,V(.86f,.36f,.36f),sat(bl)*ch.blush*.75f+sat(bl)*.08f);
      }
      V lit=col*(sunCol*wrap*mix(.35f,1.f,sh)+amb*occ)+V(.35f,.08f,.04f)*bell((dot(n,sun)-.05f)/.25f)*sh*.5f;
      return lit+sunCol*(.08f*spec+.06f*powf(sat(dot(a.ref,sun)),12)*sh)+V(1,.85f,.75f)*rim*.06f;
    }
    case EYEW: return c*(.45f+.4f*nl*sh+.2f*n.y)+sunCol*1.5f*powf(sat(dot(a.ref,sun)),180);
    case IRIS: return c*(.35f+.6f*nl*sh)+V(1,.97f,.9f)*(2.2f*powf(sat(dot(a.ref,sun)),220)+.5f*powf(sat(dot(a.ref,unit(V(-.2f,1,.3f)))),90));
    case HAIR:{float sheen=powf(sat(dot(a.ref,sun)),24)*sh;return diff+V(.75f,.55f,.4f)*sheen*.35f+V(.5f,.6f,.8f)*rim*.08f;}
    case MOUTH: case LASH: return diff*.8f;
    case SHIRT: case RIBBON: case NAVY: case GREY: case SOCK: return diff*(1.f+.08f*noise(p.x*300,p.y*300))+sunCol*.04f*spec+V(1,.9f,.8f)*rim*.05f;
    case CHECK:{V q=p*90.f;float g=(fract(q.x+q.z)<.18f?.82f:1.f)*(fract(q.y)<.18f?.82f:1.f);return diff*g+V(1,.9f,.8f)*rim*.05f;}
    case GOLD: return c*(.35f+.5f*nl*sh)+V(1.f,.85f,.45f)*(1.6f*powf(sat(dot(a.ref,sun)),30)+.25f*sat(a.ref.y));
    case FRAME: return c*(.3f+.6f*nl*sh)+V(1,.95f,.85f)*(.9f*powf(sat(dot(a.ref,sun)),60)*sh+.08f*sat(a.ref.y));
    case BOOK: return diff*(.95f+.05f*noise(p.y*80,p.z*80))+sunCol*.05f*spec;
    case BINDI: return c*(.6f+.5f*nl)+V(1)*.3f*powf(sat(dot(a.ref,sun)),40);
    case LOAFER: return diff+sunCol*.6f*powf(sat(dot(a.ref,sun)),50)*sh+V(.2f,.22f,.28f)*rim*.3f;
    case SNEAKER: case BAG: case STRAP: return diff+sunCol*.25f*spec;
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
      V tr=c*.45f*sat(-dot(n,sun)+.4f);
      return (c*g)*(sunCol*sat(dot(n,sun)*.5f+.5f)*mix(.7f,1.f,sh)+amb*1.3f)+tr+V(.08f,.04f,.05f);
    }
    case PETAL: return c*(sunCol*.85f+amb)+c*.25f;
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
