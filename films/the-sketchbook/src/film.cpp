// The Sketchbook. On the school playground in warm evening sun, Arjun (ARJUN_027, see ../spec/arjun.cpp)
// walks behind Meera, sketching her in his sketchbook. She looks back and catches him; embarrassed, he
// snaps the book shut, hides it behind his back and rubs the back of his neck.
// Look: cel-shaded figures with ink outlines, painted-anime light and sky.
// Usage: film W H FIRST COUNT -> RGB24 frames on stdout;  film events -> CSV for the sound program;
//        film facetest YAW -> a 640x640 head rehearsal.
#include "bench.hpp"
#include "clock.hpp"

namespace as{
using namespace clk;

// ---------------- walking ----------------
struct Walker{float S,lane,start,hip,ankle;};
const Walker GIRL{.47f,0.f,0.f,.70f,.075f},BOY{.53f,.48f,-2.1f,.76f,.08f};
float speedGirl(float f){return 1.f-.12f*window(LOOK_HEAD0,LOOK_HEAD1,LOOK_BACK0,LOOK_BACK1,f);}
float speedBoy(float f){return 1.f-.1f*window(SNAP0,SHY1,PEEK1,PEEK1+30,f)-.05f*window(LOOK_HEAD0,LOOK_HEAD1,LOOK_BACK0,LOOK_BACK1,f);}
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
 F.pitch=u>=SW?-.55f*ease(.8f,1.f,u)+.22f*bell((u-SW)/.03f):-.35f*sq(1-u/SW)+.2f*ease(.2f,SW,u);
 float rise=F.pitch<0?.11f*sinf(-F.pitch):.0f;
 F.ankle=V(x0+x,w.ankle+lift+rise,w.lane+(k?1:-1)*.075f);
 return F;
}
struct Pose{
 Basis pelvis,chest,head;V gaze;
 float lid,smile,blush,brow,scale,phase,d;
 Foot feet[2];
 // his props and hands
 float open=1,hide=0,neck=0,sketch=0;
};
Pose walk(const Walker&w,float d,bool girl){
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
V headPt(float th,float ph){
 V d(cosf(ph)*cosf(th),sinf(ph),cosf(ph)*sinf(th));
 V p(.128f*d.x,.14f*d.y,.122f*d.z);
 if(d.y<0){float t=powf(-d.y,1.3f);p.z*=1-.24f*t;p.x*=1-.04f*t;p.y*=1-.06f*t;}
 float cheek=expf(-sq(ph+.33f)/.06f-sq(abs(th)-.58f)/.1f)*cosf(th*.5f);
 float chin=expf(-sq(ph+.78f)/.03f-sq(th)/.06f);
 return p+d*(.009f*cheek+.006f*chin);
}
// his oval face with a firmer jaw: the lower face is a little narrower and longer
V headPtBoy(float th,float ph){
 V p=headPt(th,ph);
 if(ph<0){float t=powf(-ph/1.5707f,1.2f);p.z*=1-.07f*t;p.y*=1+.05f*t;}
 return p;
}
enum{GROUND,CHALK,BUILDING,TRIM,GLASS,LEAF,BARK,POST,
     SKIN,EYEW,IRIS,LASH,HAIR,MOUTH,SHIRT,NAVY,SOCK,LOAFER,SNEAKER,SOLE,BAG,STRAP,CHECK,GOLD,FRAME,BOOK,BINDI,PAGE,COVER,PENCIL,RIBBON,MOTE};
inline bool figure(int m){return m>=SKIN&&m<=RIBBON;}
// ARJUN_027 palette (spec section 11); Meera as on her sheet
constexpr unsigned SKIN_MEERA=0xd9a27c,SKIN_ARJUN=0xeba779,HAIR_ARJUN=0x211f1e,HAIR_MEERA=0x141114;
constexpr unsigned SHIRT_ARJUN=0xede3df,PANTS_ARJUN=0x202940,TIE_ARJUN=0x202940,BAG_ARJUN=0x625b42,ACCENT=0x687c94,EYES_ARJUN=0x492c19;
Ink I(unsigned c,int m){return Ink(c,m);}

struct Character{Basis head;float blush,scale;bool girl;};
Character cast[2];
Basis pageBasis;float pageOpen=1;

void face(Press&s,const Pose&P,bool girl){
 float k=P.scale;Basis h=P.head;
 auto HP=[&](float th,float ph){return girl?headPt(th,ph):headPtBoy(th,ph);};
 auto H=[&](float x,float y,float z){return h.at(x*k,y*k,z*k);};
 Ink skin=I(girl?SKIN_MEERA:SKIN_ARJUN,SKIN),hair=I(girl?HAIR_MEERA:HAIR_ARJUN,HAIR);
 auto S=[&](float th,float ph,float out=0){V q=HP(th,ph);V n=unit(V(q.x/sq(.128f),q.y/sq(.14f),q.z/sq(.122f)));q+=n*out;return H(q.x,q.y,q.z);};
 s.patch(72,48,skin,[&](float u,float v){V q=HP(u*tau+pi,mix(-1.5707f,1.5707f,v));return H(q.x,q.y,q.z);},true);
 // a straight, medium nose
 { V q=HP(0,-.2f);
   if(girl)s.oval(H(q.x-.004f,q.y,0),h.x*(.012f*k),h.y*(.011f*k),h.z*(.01f*k),skin,14,10);
   else{s.oval(H(q.x-.006f,q.y+.012f,0),h.x*(.012f*k),h.y*(.026f*k),h.z*(.0085f*k),skin,14,10);s.oval(H(q.x-.003f,q.y-.006f,0),h.x*(.012f*k),h.y*(.01f*k),h.z*(.012f*k),skin,14,10);}
 }
 for(int j:{-1,1})s.oval(H(-.012f,-.015f,.122f*j),h.x*(.024f*k),h.y*(.034f*k),h.z*(.012f*k),skin,16,10);
 // eyes: his almond-shaped and dark brown, hers rounder
 float ew=girl?.027f:.026f,eh=girl?.034f:.024f;
 for(int j:{-1,1}){
   V ep=HP(.4f*j,.04f);Basis e=Basis{H(ep.x-.015f,ep.y,ep.z*.97f),h.x,h.y,h.z}.yaw(-j*.42f);
   if(!girl)e=e.pitch(j*.08f); // the outer corner lifts a little
   V rx=e.x*(.018f*k),ry=e.y*(eh*k),rz=e.z*(ew*k);
   s.oval(e.p,rx,ry,rz,I(0xfbf8f2,EYEW),24,16);
   V q=e.inv(P.gaze);float az=clamp(atan2f(q.z,q.x),-.75f,.75f),el=clamp(atan2f(q.y,sqrtf(q.x*q.x+q.z*q.z)),-.5f,.5f);
   V loc=V(cosf(el)*cosf(az),sinf(el),cosf(el)*sinf(az));
   V c=e.at(loc.x*.018f*k*.96f,loc.y*eh*k*.62f,loc.z*ew*k*.62f);
   V n=unit(e.dir(V(loc.x/.018f,loc.y/eh,loc.z/ew)));V u=unit(e.y-n*dot(e.y,n)),w=cross(n,u);
   float ir=(girl?.02f:.0175f)*k;
   s.oval(c+n*(.001f*k),n*(.004f*k),u*(ir*1.08f),w*ir,I(girl?0x3a2214:EYES_ARJUN,IRIS),20,12);
   float phiMax=mix(.55f,2.75f,P.lid);
   auto lidPt=[&](float th,float ph){return e.at(sinf(ph)*cosf(th)*.0205f*k,cosf(ph)*eh*1.1f*k,sinf(ph)*sinf(th)*ew*1.1f*k);};
   s.patch(16,8,skin,[&](float u,float v){return lidPt(mix(-1.65f,1.65f,u),v*phiMax);});
   s.sweep(16,5,I(0x1a120e,LASH),[&](float t){float th=mix(-1.35f,1.35f,t);return lidPt(th,phiMax)+e.x*(.0015f*k)+(girl?e.y*(.004f*k*bell((th*j-1.35f)/.3f)):e.y*(.0015f*k*bell((th*j-1.3f)/.35f)));},
     [&](float t){return V((girl?.0044f:.0034f)*k*(.6f+.4f*sinf(pi*t)));});
   float low=mix(.32f,.8f,P.smile*.85f);
   s.patch(16,4,skin,[&](float u,float v){return lidPt(mix(-1.5f,1.5f,u),pi-v*low);});
   // brows: his thick and dark; P.brow lifts them, and lifts the inner end more (worry, embarrassment)
   s.sweep(10,5,hair,[&](float t){return S(mix(.17f,.68f,t)*j,.4f+P.brow*(.1f-.04f*t)+.06f*sinf(pi*t)-.05f*t,.003f);},
     [&](float t){return V((girl?.0048f:.0088f)*k*(1-.35f*t));});
 }
 // mouth: a soft crease whose corners lift with the smile
 s.sweep(14,5,I(0xa8544e,MOUTH),[&](float t){float th=mix(-.21f,.21f,t)*(girl?1:.92f);return S(th,-.5f+P.smile*.085f*sq(th/.21f),.0008f);},
   [&](float t){return V((girl?.0032f:.0026f)*k*(.7f+.3f*sinf(pi*t)));});
 // hair cap
 auto capAt=[&](float th,float ph,float out){float lump=1.07f+.012f*sinf(th*9+ph*5)+out;
   return H(-.005f+.13f*lump*sinf(ph)*cosf(th),.01f+.14f*lump*cosf(ph),.125f*lump*sinf(ph)*sinf(th));};
 s.patch(40,14,hair,[&](float u,float v){
   float th=u*tau,front=.5f+.5f*cosf(th);
   float phm=mix(girl?2.05f:1.95f,girl?.62f:.6f,pow4(front));
   return capAt(th,v*phm,0);
 },true);
 if(girl){
   s.sweep(14,5,skin,[&](float t){return capAt(0,mix(.6f,.05f,t),.004f);},[&](float){return V(.0028f*k);});
   for(int j:{-1,1})for(int i=0;i<5;i++){
     s.sweep(14,5,hair,[&](float t){return capAt(j*mix(.04f,.95f+.32f*i,t),mix(.1f,.6f+.3f*i,t),.006f);},[&](float t){return V(.005f*k*sinf(pi*sat(t*1.05f)));});}
   s.oval(S(0,.47f,.0015f),h.x*(.0035f*k),h.y*(.0085f*k),h.z*(.0085f*k),I(0x8a1020,BINDI),12,8);
   { V q=headPt(0,-.2f);s.ball(H(q.x+.002f,q.y-.004f,-.011f),V(.0032f*k),I(0xe8b84a,GOLD),8,6); }
   for(int j:{-1,1}){V e=H(-.012f,-.052f,.124f*j);
     for(int p=0;p<5;p++){float a=tau*p/5;s.ball(e+h.x*(.008f*k*cosf(a))+h.y*(.008f*k*sinf(a)),V(.0055f*k),I(0xe8b84a,GOLD),8,6);}
     s.ball(e,V(.004f*k),I(0xc23a2a,GOLD),8,6);s.ball(e-h.y*(.022f*k),V(.0065f*k),I(0xe8b84a,GOLD),10,8);}
 }else{
   // ARJUN_027 hair: natural black, thick and wavy, medium length, high volume, messy layered, middle-parted.
   // Each lock is a flat tapering ribbon laid over the cap, with a wave along it and a flick at the tip.
   auto lock=[&](float th0,float ph0,float th1,float ph1,float w,float lift,float flick,int seed){
     V o=unit(capAt(th0,ph0,0)-h.p);
     s.sweep(16,8,hair,[&](float t){
       float th=mix(th0,th1,t),ph=mix(ph0,ph1,t);
       float vol=lift*sinf(pi*min(1.f,t*.9f+.1f));
       V p=capAt(th,ph,.02f+vol);
       V out=unit(p-h.p);
       V side=unit(cross(out,capAt(th1,ph1,0)-capAt(th0,ph0,0)));
       return p+side*(.006f*k*sinf(t*7.f+seed)*t)+out*(flick*k*powf(t,3.f));
     },[&](float t){float r=w*k*powf(sat(1-t),.65f)*(.6f+.4f*sinf(pi*min(1.f,t*2.2f+.2f)));return V(r,r*.38f,0);},o);
   };
   int n=0;
   // back and sides: layered from the crown down to the nape and over the ears
   for(int i=0;i<26;i++){
     float th=mix(.95f,tau-.95f,(i+.5f)/26)+.08f*signedf(i*7);
     float len=mix(1.62f,1.86f,randf(i*3));
     lock(th,.12f+.12f*randf(i*5),th+.18f*signedf(i*11),len,.05f,.025f+.02f*randf(i*13),.012f*randf(i*17),n++);
   }
   // a second, shorter layer over the first for volume
   for(int i=0;i<16;i++){
     float th=mix(1.1f,tau-1.1f,(i+.5f)/16)+.1f*signedf(i*19);
     lock(th,.1f,th+.25f*signedf(i*23),mix(1.2f,1.45f,randf(i*29)),.048f,.045f,.02f,n++);
   }
   // the middle parting: two curtains of fringe falling from the part to each side of the forehead
   for(int j:{-1,1})for(int i=0;i<6;i++){
     float t=i/5.f;
     lock(j*(.05f+.12f*t),.12f+.1f*t,j*mix(.42f,1.05f,t),mix(.92f,1.3f,t)+.05f*signedf(i*31+j),.05f,.035f,.006f+.012f*t,n++);
   }
   // the parting itself: a thin line of scalp from the hairline back to the crown
   s.sweep(12,5,I(SKIN_ARJUN,SKIN),[&](float t){return capAt(0,mix(.62f,.12f,t),.012f);},[&](float t){return V(.0022f*k*(1-.5f*t));});
   // side locks in front of the ears
   for(int j:{-1,1})for(int i=0;i<3;i++)
     lock(j*(1.0f+.15f*i),.3f,j*(1.12f+.18f*i),1.62f+.08f*i,.042f,.03f,.012f,n++);
   // messy tufts on the crown
   for(int i=0;i<7;i++){float th=tau*randf(i*41);lock(th,.05f,th+.4f*signedf(i*43),.55f+.2f*randf(i*47),.04f,.05f,.02f,n++);}
   // round black thin-frame glasses
   Ink fr=I(0x16130f,FRAME);
   V inner[2];
   for(int j:{-1,1}){
     V ep=HP(.4f*j,.035f);V nrm=unit(h.dir(V(1,0,-.38f*j)));
     V c=H(ep.x+.024f,ep.y,ep.z*.99f);
     V u=unit(h.y-nrm*dot(h.y,nrm)),w=cross(nrm,u);
     s.tor(c,u,w,.033f*k,.0021f*k,fr,40,6);
     inner[j>0]=c-h.z*(j*.034f*k);
     V outer=c+h.z*(j*.032f*k)-h.x*(.004f*k);
     s.cord(outer,outer-h.x*(.03f*k)+h.z*(.012f*j*k),H(-.04f,.015f,.13f*j),H(-.07f,-.01f,.128f*j),.0022f*k,.0022f*k,fr,12,5);
   }
   s.cord(inner[0],mix(inner[0],inner[1],.3f)+h.y*(.008f*k),mix(inner[0],inner[1],.7f)+h.y*(.008f*k),inner[1],.0025f*k,.0025f*k,fr,10,5);
 }
}

V ik(V a,V t,float l1,float l2,V pole){
 V d=t-a;float D=min(len(d),.999f*(l1+l2));V u=unit(d);
 float x=(l1*l1-l2*l2+D*D)/(2*D),y=sqrtf(max(0.f,l1*l1-x*x));
 V m=unit(pole-u*dot(pole,u));return a+u*x+m*y;
}

// a simple hand: palm, fingers together, thumb; 'curl' closes the fingers round a pencil or an edge
void handAt(Press&s,V wrist,V fore,V palm,Ink skin,float k,float curl,float side){
 V x=unit(fore),n=unit(palm-x*dot(palm,x)),z=cross(x,n)*side;
 Basis b{wrist+x*(.03f*k),x,n,z};
 s.oval(b.p,b.x*(.034f*k),b.y*(.013f*k),b.z*(.03f*k),skin,16,10);
 V tip=b.at(.035f*k*(1-.5f*curl),-.02f*k*curl,0);
 s.oval(mix(b.at(.025f*k,0,0),tip,.5f),unit(tip-b.at(.02f*k,0,0))*(.026f*k),b.y*(.012f*k),b.z*(.027f*k),skin,14,10);
 s.oval(b.at(.008f*k,-.01f*k,-.03f*k),b.x*(.022f*k),b.y*(.01f*k),b.z*(.011f*k),skin,12,8);
}

void body(Press&s,const Pose&P,bool girl,float f){
 float k=P.scale;
 Ink skin=I(girl?SKIN_MEERA:SKIN_ARJUN,SKIN),white=I(girl?0xf3f2ee:SHIRT_ARJUN,SHIRT),check=I(0xa9bde4,CHECK),navy=I(girl?0x1e2a5c:PANTS_ARJUN,NAVY);
 Ink olive=I(girl?0x6e6c3c:BAG_ARJUN,BAG),oliveDark=I(girl?0x4f4e2a:0x4a4431,STRAP);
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
     Ink sh=I(0x15131a,LOAFER);
     s.oval(fb.at(.055f,-.035f,0),fb.x*.105f,fb.y*.04f,fb.z*.046f,sh,24,12);
     s.tor(fb.at(.045f,-.012f,0),fb.y*.3f+fb.x*.95f,fb.z,.046f,.006f,sh,20,5);
   }else{
     s.tube(hip,knee,.07f,.06f,navy,16);s.ball(knee,V(.06f),navy,14,10);
     s.tube(knee,F.ankle+V(0,-.015f,0),.06f,.056f,navy,16,false);
     s.oval(fb.at(.06f,-.03f,0),fb.x*.12f,fb.y*.05f,fb.z*.054f,I(0xf2f0ea,SNEAKER),24,12);
     s.oval(fb.at(.06f,-.062f,0),fb.x*.127f,fb.y*.016f,fb.z*.057f,I(0xd9d7d0,SOLE),24,8);
   }
 }
 Basis pv=P.pelvis,ch=P.chest;
 Basis ribs=Basis{P.pelvis.p,ch.x,ch.y,ch.z}.shift({0,.24f*k,0});
 if(girl){
   float spread=P.feet[1].ankle.x-P.feet[0].ankle.x;
   Basis sk=pv.shift({0,.1f,0}).roll(-.05f-.04f*sinf(2*pi*P.phase)).pitch(.03f*spread);
   s.patch(72,16,navy,[&](float u,float v){
     float th=u*tau,pl=.013f*abs(sinf(th*14));
     float r=mix(.125f,.225f+.02f*cosf(th),v)+pl*v,y=mix(.0f,-.4f,v);
     V q=sk.at(r*cosf(th)*1.08f,y,r*sinf(th));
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
   s.oval(ribs.at(.075f,.1f,0),ch.x*.035f,ch.y*.055f,ch.z*.045f,check,20,12);
   for(int j:{-1,1})s.oval(ribs.at(.07f,.13f,.032f*j),ch.x*.025f,ch.y*.008f,ch.z*.032f,check,14,8);
 }else{
   s.oval(pv.at(0,0,0),pv.x*.112f*k,pv.y*.1f*k,pv.z*.14f*k,navy,24,14);
   s.tor(pv.at(0,.08f*k,0),pv.x,pv.z,.127f*k,.013f,I(0x151515,STRAP),36,6);
   // lean teenage torso, moderately broad shoulders
   s.oval(P.pelvis.at(0,.12f*k,0),ch.x*(.095f*k),ch.y*(.13f*k),ch.z*(.12f*k),white,28,16);
   s.oval(ribs.p,ch.x*(.105f*k),ch.y*(.16f*k),ch.z*(.158f*k),white,32,18);
   Ink tie=I(TIE_ARJUN,NAVY);
   s.oval(ribs.at(.106f*k,.118f*k,0),ch.x*.014f,ch.y*.018f,ch.z*.016f,tie,12,8);
   s.patch(2,14,tie,[&](float u,float v){
     float y=mix(.1f,-.2f,v)*k,w=mix(.012f,.026f,v)*(u*2-1);
     float front=max(.105f*k*sqrtf(sat(1-sq(y/(.16f*k)))),.095f*k*sqrtf(sat(1-sq((y+.12f*k)/(.13f*k)))));
     return ribs.at(front+.007f,y-(v>.97f?.012f*(1-abs(u*2-1)):0),w);
   });
   // pocket, and the school badge in the accent blue
   s.oval(ribs.at(.1f,.03f,-.065f),ch.x*.008f,ch.y*.032f,ch.z*.032f,white,14,8);
   s.oval(ribs.at(.106f,.035f,-.065f),ch.x*.004f,ch.y*.013f,ch.z*.013f,I(ACCENT,NAVY),14,8);
 }
 V neckBase=ribs.at(0,.12f*k,0),neckTop=P.head.at(-.01f*k,-.1f*k,0);
 s.tube(neckBase,neckTop,.04f*k,.037f*k,skin,14,false);
 s.tor(neckBase+ch.y*(.005f),ch.x,ch.z,.05f*k,.014f*k,girl?check:white,28,8);
 Basis book=Basis{ribs.at(.19f,-.03f,0),ch.x,ch.y,ch.z}.roll(.08f);
 if(girl){
   s.box(book,V(-.014f,0,0),V(.026f,.25f,.19f),I(0x2f5fa8,BOOK));
   s.box(book,V(.014f,-.01f,.008f),V(.024f,.24f,.18f),I(0xe08a2e,BOOK));
 }
 // his sketchbook: held open on the left forearm while he draws, then shut and hidden behind his back
 Basis sb;V pencilTip;
 if(!girl){
   float a=.62f;
   Basis front{ribs.at(.27f*k,-.03f*k,-.04f*k),unit(ch.x*cosf(a)+ch.y*sinf(a)),unit(-ch.x*sinf(a)+ch.y*cosf(a)),ch.z};
   Basis back=Basis{pv.at(-.2f*k,.03f*k,-.06f*k),-ch.y,ch.x*-1.f,ch.z}.yaw(.1f);
   back={back.p,unit(back.x),unit(back.y),unit(cross(back.x,back.y))};
   float t=curve(P.hide);
   V side=pv.at(.05f*k,.12f*k,-.42f*k);
   V p=bez(front.p,mix(front.p,side,.8f),mix(back.p,side,.8f),back.p,t);
   V bx=unit(mix(front.x,back.x,t)),by=unit(mix(front.y,back.y,t)-bx*dot(mix(front.y,back.y,t),bx));
   sb={p,bx,by,cross(bx,by)};
   float close=1-P.open;
   Ink cover=I(0x9a3b2c,COVER),page=I(0xf6f1e6,PAGE);
   // left half: fixed; right half turns about the spine (sb.x) to close over it
   V L=sb.at(0,0,-.075f);
   s.block(L-sb.y*.004f,sb.x*.105f,sb.y*.0025f,sb.z*.076f,cover);
   s.block(L+sb.y*.002f,sb.x*.1f,sb.y*.004f,sb.z*.072f,page);
   V rz=rotate(sb.z,sb.x,-close*pi*.985f),ry=rotate(sb.y,sb.x,-close*pi*.985f);
   V R=sb.p+rz*.075f+sb.y*(.006f*close);
   s.block(R-ry*.004f,sb.x*.105f,ry*.0025f,rz*.076f,cover);
   s.block(R+ry*.002f,sb.x*.1f,ry*.004f,rz*.072f,page);
   s.rod(sb.at(-.1f,-.002f,0),sb.at(.1f,-.002f,0),.006f,I(0x222222,FRAME),8);
   pageBasis=Basis{R+ry*.0065f,sb.x,ry,rz};pageOpen=P.open;
   pencilTip=pageBasis.at(.02f+.018f*sinf(f*.9f),0,.01f+.012f*cosf(f*1.3f));
 }
 // arms
 for(int j=0;j<2;j++){
   float sg=j?1:-1;
   V sh=ribs.at(-.005f,.1f*k,sg*(girl?.14f:.16f)*k);
   V hand,pole;
   if(girl){hand=book.at(.0f,-.02f+.02f*sg,sg*.11f);pole=-ch.x*.2f-ch.y*.8f+ch.z*(sg*.9f);}
   else if(j==0){ // left: under the book while drawing, then carrying it behind his back
     hand=sb.at(-.02f,-.02f,-.05f);pole=mix(-ch.x*.3f-ch.y*.6f-ch.z*.8f,-ch.y*.3f-ch.z*.9f+ch.x*.3f,P.hide);
   }else{ // right: the pencil on the page, then up to the back of his neck
     V draw=pencilTip+pageBasis.y*.03f-pageBasis.x*.04f,rest=pv.at(.05f,-.03f,.2f*k),neck=P.head.at(-.1f*k,-.1f*k,.035f*k);
     hand=mix(mix(draw,rest,ease(0,.5f,P.hide)*(1-P.neck)),neck,P.neck);
     pole=mix(-ch.x*.5f-ch.y*.5f+ch.z*.8f,ch.y*.55f+ch.z*.75f+ch.x*.35f,P.neck);
   }
   V el=ik(sh,hand,.2f*k,.19f*k,pole);
   Ink sleeve=girl?check:white;
   s.ball(sh,V(.05f*k),sleeve,16,10);
   V cuff=mix(sh,el,.6f);
   s.tube(sh,cuff,.049f*k,.046f*k,sleeve,14);
   s.tube(cuff,el,.032f*k,.03f*k,skin,12,false);s.ball(el,V(.03f*k),skin,12,8);
   V wrist=mix(el,hand,.9f);
   s.tube(el,wrist,.029f*k,.023f*k,skin,12,false);
   if(girl){
     Basis hb{hand,ch.x,ch.y,ch.z*sg};
     s.oval(hb.at(0,0,.008f),hb.x*.03f,hb.y*.036f,hb.z*.014f,skin,16,10);
     s.oval(hb.at(.03f,-.004f,-.012f),hb.x*.012f,hb.y*.034f,hb.z*.022f,skin,14,10);
     s.oval(hb.at(-.028f,.006f,-.008f),hb.x*.01f,hb.y*.022f,hb.z*.016f,skin,12,8);
   }else{
     V fore=unit(hand-el);
     if(j==0){
       handAt(s,wrist,fore,sb.y,skin,k,.5f,-1);
       // black analog wristwatch on the left wrist
       V a=mix(el,wrist,.86f);s.tor(a,fore,orthogonal(fore),.027f*k,.008f*k,I(0x111111,FRAME),18,6);
       s.oval(a+orthogonal(fore)*(.033f*k),orthogonal(fore)*(.004f*k),fore*(.012f*k),cross(fore,orthogonal(fore))*(.012f*k),I(0x111111,FRAME),12,6);
     }else{
       V palm=P.neck>.5f?unit(P.head.p-hand):-ch.y;
       handAt(s,wrist,fore,palm,skin,k,P.neck>.5f?.3f:.75f,1);
       // the orange pencil
       V g=wrist+fore*(.05f*k);V dir=unit(mix(unit(pencilTip-g),unit(fore+ch.y*.6f),max(P.hide,P.neck)));
       s.tube(g-dir*.05f,g+dir*.1f,.0045f,.0045f,I(0xe8821e,PENCIL),8);
       s.tube(g+dir*.1f,g+dir*.118f,.0045f,.0008f,I(0xe8cfa6,PENCIL),8,false);
     }
   }
 }
 // backpacks
 {
   Basis bag=Basis{ribs.p,ch.x,ch.y,ch.z}.shift({-.2f*k,-.03f,0});
   V size=girl?V(.12f,.3f,.26f):V(.14f,.34f,.29f);
   s.cushion(bag,size,.035f,olive);
   s.cushion(bag.shift({-.07f*k,-.07f,0}),V(.06f,.14f,size.z*.8f),.02f,olive);
   s.cushion(bag.shift({.0f,size.y*.36f,0}),V(size.x*1.04f,.08f,size.z*1.02f),.025f,oliveDark);
   for(int j:{-1,1}){
     V a=ribs.at(-.12f,.13f,.085f*j),b=ribs.at(-.02f,.2f*k,.11f*j),c=ribs.at(.12f*k,.12f,.1f*j),d=ribs.at(.11f*k,-.05f,.125f*j);
     s.cord(a,b,c,d,.012f,.012f,oliveDark,20,6);
     s.cord(d,ribs.at(.06f,-.13f,.15f*j),ribs.at(-.08f,-.15f,.15f*j),ribs.at(-.16f,-.12f,.12f*j),.011f,.011f,oliveDark,12,6);
   }
 }
 if(girl){
   Basis h=P.head;Ink hair=I(HAIR_MEERA,HAIR),ribbon=I(0xf6f6f8,RIBBON);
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
}

// ---------------- performance ----------------
Pose girlPose(float f){
 Pose P=walk(GIRL,travelled(speedGirl,f),true);
 float look=window(LOOK_HEAD0,LOOK_HEAD1,LOOK_BACK0,LOOK_BACK1,f);
 float amused=ease(MEET+4,MEET+30,f);
 // over her right shoulder, towards him
 P.chest=P.chest.yaw(-.42f*window(LOOK_HEAD0+2,LOOK_HEAD1+4,LOOK_BACK0,LOOK_BACK1-2,f));
 V neck=P.chest.at(0,.425f,0);
 float after=ease(LOOK_BACK1,LOOK_BACK1+30,f);
 Basis h=Basis{neck,P.chest.x,P.chest.y,P.chest.z}.yaw(-1.15f*look).roll(-.06f+.04f*look-.16f*after).pitch(-.06f*amused*look+.07f*after);
 P.head=h.shift({.01f,.12f,0});
 Pose B=walk(BOY,travelled(speedBoy,f),false);
 V boyFace=B.pelvis.at(.1f,.72f,0);
 V ahead=P.head.at(2,-.15f-.25f*after,0);
 float eyes=window(LOOK_HEAD0-3,LOOK_HEAD1,LOOK_BACK0,LOOK_BACK1-4,f)+window(STEAL0,STEAL1,STEAL1+2,STEAL2,f)*.8f;
 P.gaze=mix(ahead,boyFace,sat(eyes));
 float blink=bell((f-40)/1.6f)+bell((f-LOOK_BACK1-5)/1.8f);
 P.lid=clamp(.1f+.25f*after+blink,0.f,1.f);
 P.smile=.15f+.55f*amused+.25f*after;
 P.blush=.35f*amused+.45f*after;
 P.brow=.25f*look*(1-amused)+.1f;
 return P;
}
Pose boyPose(float f){
 Pose P=walk(BOY,travelled(speedBoy,f),false);
 Pose G=walk(GIRL,travelled(speedGirl,f),true);
 // drawing: head down to the page, with two quick looks up at her
 float up=window(GLANCE1,GLANCE1+5,GLANCE1+14,GLANCE1+20,f)+window(GLANCE2,GLANCE2+5,GLANCE2+12,GLANCE2+18,f)+ease(MEET-5,MEET,f)*(1-ease(SHY0,SHY0+8,f));
 float shock=window(MEET,MEET+2,SNAP0,SNAP1+4,f);
 float shy=ease(SHY0,SHY1,f),peek=window(PEEK0,PEEK1,PEEK1+40,PEEK1+60,f);
 P.open=1-ease(SNAP0,SNAP1,f);P.hide=ease(HIDE0,HIDE1,f);P.neck=ease(NECK0,NECK1,f)*(1-ease(220,236,f));
 float draw=1-ease(MEET-6,MEET,f);
 P.chest=P.chest.roll(-.06f*draw).yaw(.1f*shy);
 V neck=P.chest.at(0,.455f,0);
 Basis h=Basis{neck,P.chest.x,P.chest.y,P.chest.z}
   .yaw(-.12f*up+.42f*shy*(1-.6f*peek))
   .roll(-.42f*draw*(1-up)+.03f*shock-.3f*shy*(1-.5f*peek))
   .pitch(.14f*shy-.08f*P.neck);
 P.head=h.shift({.01f,.127f,0});
 V her=G.head.p,page=pageBasis.at(.02f,0,.02f),away=P.head.at(1.2f,-.9f,-.8f);
 P.gaze=mix(page,her,sat(up));
 P.gaze=mix(P.gaze,away,shy*(1-peek));P.gaze=mix(P.gaze,her,peek);
 P.lid=clamp(.12f+.3f*draw*(1-up)-.12f*shock+.35f*shy*(1-.5f*peek)+bell((f-50)/1.6f)+bell((f-150)/1.7f),0.f,1.f);
 P.smile=.05f+.45f*ease(SHY0+10,SHY1+10,f)+.25f*peek;
 P.blush=ease(SHY0-4,SHY1,f);
 P.brow=1.1f*shock+.65f*shy;
 return P;
}

// ---------------- the playground ----------------
void playground(Press&s,float cx){
 float x0=floorf(cx/2)*2-30,x1=x0+70;
 s.patch(30,16,I(0xd8a774,GROUND),[&](float u,float v){return V(mix(x0,x1,u),0,mix(14.f,-12.f,v));});
 // running-track lines in chalk
 for(float z:{-1.3f,2.1f})s.patch(30,1,I(0xf4ecdc,CHALK),[&](float u,float v){return V(mix(x0,x1,u),.003f,z+.06f*v);});
 // the school: a long block with rows of windows, a parapet and a water tank
 s.box(V((x0+x1)/2,4.f,-21.f),V(x1-x0+20,8.f,6.f),I(0xf1e3c4,BUILDING));
 s.box(V((x0+x1)/2,8.15f,-21.f),V(x1-x0+20,.3f,6.3f),I(0xc98f62,TRIM));
 s.box(V((x0+x1)/2,.35f,-17.9f),V(x1-x0+20,.7f,.2f),I(0xc98f62,TRIM));
 for(float x=floorf(x0/24)*24;x<x1;x+=24){s.tube(V(x+6,8.3f,-21),V(x+6,9.6f,-21),.9f,.9f,I(0x5d6e80,TRIM),14);}
 // trees between the ground and the school
 for(float x=floorf(x0/4.5f)*4.5f;x<x1;x+=4.5f){
   int id=int(floorf(x/4.5f));V base(x+1.5f*randf(id*3),0,-12.5f-2.f*randf(id*5));
   s.tube(base,base+V(0,2.6f,0),.18f,.13f,I(0x4a3628,BARK),10);
   for(int c=0;c<9;c++){
     float a=tau*randf(id*31+c),r=1.1f*sqrtf(randf(id*17+c));
     V p=base+V(cosf(a)*r,3.2f+.9f*randf(id*7+c),sinf(a)*r*.7f);float sz=.85f+.5f*randf(id*13+c);
     s.oval(p,X*sz,Y*sz*.75f,Z*sz,I(randf(id*43+c)<.5f?0x5f8f3e:0x4e7c35,LEAF),16,10);
   }
 }
 // goalposts
 for(float x=floorf(x0/36)*36+20;x<x1;x+=36){
   Ink w=I(0xf2f2ee,POST);
   s.rod(V(x,0,-6.5f),V(x,2.3f,-6.5f),.05f,w,10);s.rod(V(x,0,-9.5f),V(x,2.3f,-9.5f),.05f,w,10);
   s.rod(V(x,2.3f,-6.45f),V(x,2.3f,-9.55f),.05f,w,10);
 }
}
// dust motes catching the sun
void motes(Press&s,float f,float cx,V eye){
 for(int i=0;i<60;i++){
   float t=f/24.f+randf(i*3)*10;
   V p(cx-6+fmodf(randf(i*5)*14+t*.12f,14.f),.4f+2.2f*fract(randf(i*7)+t*.03f),mix(-2.f,3.f,randf(i*11)));
   p+=V(.1f*sinf(t*1.3f+i),.05f*sinf(t*1.7f+i*2),.1f*cosf(t*1.1f+i));
   if(len(p-eye)<1.6f)continue;
   s.ball(p,V(.006f),I(0xfff0c8,MOTE),6,4);
 }
}

// ---------------- cameras ----------------
struct Frame3{V eye,aim;float span,focus;};
Frame3 shot(float f){
 Pose G=walk(GIRL,travelled(speedGirl,f),true),B=walk(BOY,travelled(speedBoy,f),false);
 float gx=G.pelvis.p.x,bx=B.pelvis.p.x;
 Frame3 c;
 if(f<CUT1){ // A: both, three-quarter front, from ahead and to the side; a slow drift in
   float m=ease(0,CUT1,f);
   c.eye=V(gx+mix(2.9f,2.6f,m),1.32f,mix(3.5f,3.2f,m));c.aim=V(mix(gx,bx,.55f),1.02f,.2f);c.span=mix(3.4f,3.1f,m);
   c.focus=len(V(bx,1.3f,BOY.lane)-c.eye);
 }else if(f<CUT2){ // B: Arjun, three-quarter front, medium
   float m=ease(CUT1,CUT2,f);
   V head=V(bx+.1f,1.45f,BOY.lane);
   c.eye=head+V(2.05f,-.06f,1.35f);c.aim=head+V(.05f,-.2f-.03f*m,-.05f);c.span=mix(1.5f,1.36f,m);
   c.focus=len(head-c.eye);
 }else{ // C: Meera, three-quarter front, medium, Arjun soft behind her
   float m=ease(CUT2,END,f);
   V head=V(gx+.1f,1.27f,GIRL.lane);
   c.eye=head+V(2.f,-.02f,1.15f);c.aim=head+V(-.12f,-.2f,-.12f);c.span=mix(1.45f,1.35f,m);
   c.focus=len(head-c.eye);
 }
 return c;
}

// ---------------- ink lines ----------------
// Anime line work on the figures: silhouettes against anything further away, creases, and borders
// between materials (eyes, brows, tie, cloth), found in the supersampled buffers and drawn over the frame.
void inkLines(Lens&l,const Press&s,V ink,float strength){
 auto&r=l.r;int W=r.w,Hh=r.h,S=l.s;
 vector<float> e(W*Hh,0.f);
 auto mat=[&](int id){return id<0?-1:s.tris[id].ink.mat;};
 const int D=2;
 for(int y=0;y+D<Hh;y++)for(int x=0;x+D<W;x++){
   int i=y*W+x,ida=r.ids[i];
   int ma=mat(ida);
   for(int o=0;o<2;o++){
     int j=o?i+D*W:i+D;int idb=r.ids[j],mb=mat(idb);
     bool fa=ma>=0&&figure(ma),fb=mb>=0&&figure(mb);
     if(!fa&&!fb)continue;
     float da=ida<0?1e4f:1/r.z[i],db=idb<0?1e4f:1/r.z[j];
     float rel=fabsf(da-db)/min(da,db);
     float v=0;int near=da<db?i:j;
     if(rel>.05f)v=1;
     else if(fa&&fb&&ma!=mb)v=.85f;
     else if(fa&&fb){V na=unit(r.normal[i]),nb=unit(r.normal[j]);if(dot(na,nb)<.3f)v=.7f;}
     if(v>0){e[near]=max(e[near],v);}
   }
 }
 for(int y=0;y<l.h;y++)for(int x=0;x<l.w;x++){
   float c=0;for(int a=0;a<S;a++)for(int b=0;b<S;b++)c+=e[(y*S+a)*W+x*S+b];
   c/=S*S;if(c>0)l.f.at(x,y)=mix(l.f.at(x,y),ink,sat(c*1.6f)*strength);
 }
}

V lightDir(){return unit(V(.38f,.36f,.86f));}

void take(int f,int w,int h){
 Pose G=girlPose(f),B=boyPose(f);
 Lens l(w,h);Press s;
 float gx=G.pelvis.p.x;
 Frame3 c=shot(f);
 playground(s,gx);motes(s,f,gx-1,c.eye);
 body(s,B,false,f);B=boyPose(f);face(s,B,false);   // his book sets the page that his gaze reads
 body(s,G,true,f);face(s,G,true);
 cast[0]={G.head,G.blush,G.scale,true};cast[1]={B.head,B.blush,B.scale,false};
 l.view(c.eye,c.aim,c.span,0);
 V sun=lightDir();
 l.light(sun,V(gx-1.f,.8f,.2f),7.5f,4096,.01f);
 l.sun.resolution=std::max(1200,int(w*2.2f));
 V sunCol=V(1.f,.8f,.6f)*1.18f,shadeTint=V(.56f,.5f,.7f);
 auto sky=[&](V v){
   float t=sat(v.y*1.9f+.03f);
   V col=mix(V(1.f,.8f,.55f),V(.98f,.62f,.58f),ease(0,.35f,t));col=mix(col,V(.48f,.55f,.86f),ease(.3f,1.f,t));
   // painted clouds: soft bands lit warm from below
   float az=atan2f(v.z,v.x),el=v.y;
   float cl=noise(az*3.1f,el*9.f)+.55f*noise(az*7.3f,el*21.f)+.25f*noise(az*15.f,el*40.f);
   float band=bell((el-.2f)/.12f);
   float m=ease(.25f,.38f,cl*band+.1f*band);
   V cloud=mix(V(1.f,.72f,.6f),V(1.f,.9f,.78f),ease(-.2f,.6f,noise(az*9,el*30)));
   return mix(col,cloud*1.02f,m*.85f);
 };
 auto toon=[&](float x){return ease(.03f,.11f,x);};
 V eye=c.eye;
 auto shader=[&](Sample a)->V{
   V n=a.n,p=a.p,c=a.base;
   float nl=a.nl,sh=a.sh;
   float lit=toon(nl)*sh;
   V shade=c*shadeTint,full=c*sunCol;
   V out=mix(shade,full,lit);
   float rim=sat(1-a.nv);
   switch(a.m){
    case SKIN:{
      V col=c;
      for(auto&ch:cast){
        V q=ch.head.inv(p)/ch.scale;if(len2(q)>.05f)continue;
        float bl=0;
        for(int j:{-1,1})bl+=bell(len(q-headPt(.58f*j,-.3f))/.034f);
        bl+=.4f*bell(len(q-headPt(0,-.2f))/.016f);
        // the anime blush: a pink flush with fine diagonal hatching across each cheek
        float hatch=(fract((q.y*1.f+q.z*.6f)*160.f)<.3f?1.f:0.f)*sat(bl*1.4f-.25f);
        col=mix(col,V(.95f,.48f,.48f),sat(bl)*ch.blush*.6f);
        col=mix(col,V(.78f,.28f,.3f),hatch*ch.blush*.55f);
        if(!ch.girl){
          // faint teenage moustache, and the odd small blemish
          float mo=bell(len(V(q.x-.118f,q.y+.052f,q.z*.55f))/.016f)*ease(-.006f,.006f,q.x-.105f);
          col=mix(col,V(.42f,.28f,.22f),.18f*sat(mo));
          for(int b=0;b<6;b++){V spot=headPt(signedf(b*3)*.7f,.15f+.25f*randf(b*7)-.3f*(b%2));col=mix(col,c*V(.86f,.66f,.62f),.35f*bell(len(q-spot)/.004f));}
        }
      }
      V sk=col*V(.74f,.55f,.6f),lt=col*V(1.02f,.92f,.84f);
      out=mix(sk,lt,ease(.0f,.12f,nl)*mix(.15f,1.f,sh))+V(1,.75f,.55f)*.12f*pow4(rim)*sh;
      break;
    }
    case EYEW:{float top=sat((n.y+.2f)*2.f);out=c*mix(1.f,.82f,top)*V(.98f,.96f,.97f);break;}
    case IRIS:{
      // dark brown iris, darker at the top, with two catch-lights
      V e=c*mix(1.25f,.55f,sat(n.y*2+.5f));
      float cl=powf(sat(dot(a.ref,unit(V(.3f,.6f,.7f)))),60),cl2=powf(sat(dot(a.ref,unit(V(.2f,-.2f,.9f)))),120);
      out=e+V(1)*(ease(.25f,.4f,cl)*1.2f+ease(.3f,.5f,cl2)*.6f);break;
    }
    case HAIR:{
      // black with warm brown highlights: a shine band facing the sun, and warm strands
      float band=ease(.55f,.7f,powf(sat(dot(a.ref,sun)),2))*sh;
      V base=mix(c*V(.7f,.7f,.85f),c*1.25f+V(.02f,.012f,.006f),lit);
      out=base+V(.36f,.2f,.1f)*band*.75f+V(.3f,.2f,.15f)*.2f*pow4(rim);
      break;
    }
    case MOUTH: case LASH: out=c*.9f;break;
    case PAGE:{
      // his drawing of her: a head, the parting, two braids with bows, and the line of a shoulder
      V q=pageBasis.inv(p);float x=q.x,z=q.z,d=1;
      auto seg=[&](float ax,float az,float bx,float bz){float vx=bx-ax,vz=bz-az,t=sat(((x-ax)*vx+(z-az)*vz)/(vx*vx+vz*vz));return sqrtf(sq(x-ax-vx*t)+sq(z-az-vz*t));};
      if(pageOpen>.5f){
        d=min(d,abs(sqrtf(sq(x-.03f)+sq((z-.0f)*1.1f))-.022f));
        d=min(d,seg(.052f,0,.03f,0));
        for(int j:{-1,1}){d=min(d,seg(.025f,.02f*j,-.02f,.026f*j));d=min(d,seg(-.02f,.026f*j,-.05f,.022f*j));d=min(d,abs(sqrtf(sq(x+.012f)+sq(z-.03f*j))-.005f));}
        d=min(d,seg(.0f,-.05f,-.06f,-.06f));d=min(d,seg(.0f,.05f,-.06f,.06f));
      }
      float line=1-ease(.0006f,.0014f,d);
      out=mix(out,V(.35f,.33f,.36f),line*.85f);break;
    }
    case PENCIL: case COVER: case BOOK: case GOLD: case BINDI: case FRAME: break;
    case SHIRT: case CHECK:{
      if(a.m==CHECK){V q=p*90.f;float g=(fract(q.x+q.z)<.18f?.84f:1.f)*(fract(q.y)<.18f?.84f:1.f);out=out*g;}
      out+=V(1,.8f,.6f)*.06f*pow4(rim)*sh;break;
    }
    case MOTE: return V(1.6f,1.35f,1.f);
    case GROUND:{
      float g=.9f+.06f*noise(p.x*2.f,p.z*2.f)+.05f*noise(p.x*9,p.z*9)+.03f*signedf(int(p.x*200),int(p.z*200));
      out=mix(c*V(.62f,.52f,.66f),c*sunCol*1.02f,ease(.0f,.08f,nl)*sh)*g;break;
    }
    case LEAF:{
      float g=.85f+.15f*noise(p.x*5+p.z*2,p.y*5);
      out=mix(c*V(.5f,.55f,.7f),c*sunCol*1.15f,ease(-.1f,.25f,nl)*mix(.4f,1.f,sh))*g;break;
    }
    case BUILDING:{
      // rows of classroom windows, drawn on the wall
      float wx=fract(p.x/3.f),wy=fract((p.y-.9f)/2.6f);
      bool win=p.y>.9f&&p.y<7.6f&&wx>.18f&&wx<.82f&&wy>.2f&&wy<.75f&&n.z>.5f;
      V col=win?V(.38f,.48f,.62f)*mix(1.f,1.5f,ease(.4f,.75f,wy)):c;
      out=mix(col*shadeTint*1.1f,col*sunCol,ease(.0f,.12f,nl)*sh);
      if(win&&wy>.68f)out=out*.8f;
      break;
    }
    default: out=mix(c*shadeTint*1.1f,c*sunCol,ease(.0f,.12f,nl)*sh);
   }
   float hz=1-expf(-len(p-eye)/45.f);
   return mix(out,sky(unit(V(p.x-eye.x,max(.02f,p.y-eye.y+.3f),p.z-eye.z)))*.95f,hz);
 };
 auto safe=[&](Sample a)->V{V c=shader(a);return std::isfinite(c.x+c.y+c.z)?c:V(.8f,.6f,.5f);};
 l.shoot(s,safe,sky,0.f);
 inkLines(l,s,V(.16f,.09f,.08f),.9f);
 bool wideShot=f<CUT1;
 l.lensblur(c.focus,wideShot?3.5f:7.f,wideShot?1.2f:.35f,9);
 l.f.halo(.1f,.85f,.02f);
 float fade=ease(END,FADE0,f)*ease(0,5,f);
 l.print(.38f,.006f,.86f,1.f*fade);
}
}// as

int main(int argc,char**argv){
 using namespace as;
 if(argc==2&&std::string(argv[1])=="events"){
   std::printf("frame,g_d,b_d,gL,gR,bL,bR,g_blush,look,away,cam_x\n");
   for(int f=0;f<clk::END;f++){
     Pose G=girlPose(f),B=boyPose(f);
     float look=window(clk::LOOK_HEAD0,clk::LOOK_HEAD1,clk::LOOK_BACK0,clk::LOOK_BACK1,f);
     float shy=ease(clk::SHY0,clk::SHY1,f);
     std::printf("%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.3f\n",f,G.d,B.d,G.feet[0].u,G.feet[1].u,B.feet[0].u,B.feet[1].u,B.blush,look,shy,G.pelvis.p.x);
   }
   return 0;
 }
 if(argc==3&&std::string(argv[1])=="facetest"){
   // his head at three angles: front, three-quarter, profile (YAW rotates all three)
   float yaw=atof(argv[2]);int w=960,h=360;
   Lens l(w,h);Press s;
   for(int g=0;g<3;g++){
     Pose P=boyPose(150);
     P.head=Basis{V(0,1.3f,(g-1)*.42f)}.yaw(yaw+g*.75f);P.gaze=P.head.at(2,0,0);P.lid=.15f;P.smile=.3f;P.blush=g==2?0.f:.8f;P.brow=.2f;
     cast[g?1:0]={P.head,P.blush,P.scale,false};
     face(s,P,false);
   }
   l.view(V(2.4f,1.3f,0),V(0,1.3f,0),1.35f,0);
   V sun=lightDir();l.light(sun,V(0,1.3f,0),2,1600,.002f);
   l.shoot(s,[&](Sample a)->V{V c=a.base;float lit=ease(.03f,.11f,a.nl)*a.sh;return mix(c*V(.6f,.55f,.7f),c*1.1f,lit);},[](V){return V(.62f,.66f,.72f);},0.f);
   inkLines(l,s,V(.16f,.09f,.08f),.9f);
   l.print(0,0,.9f,1);return 0;
 }
 if(argc!=5)return 2;
 int w=atoi(argv[1]),h=atoi(argv[2]),f=atoi(argv[3]),n=atoi(argv[4]);
 for(int i=f;i<f+n;i++)take(i,w,h);
}
