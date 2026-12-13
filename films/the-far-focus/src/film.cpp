// The Far Focus. A drip falls at one focus of an oval fountain; the echo gathers at the other,
// where a paper boat carrying a tea light has drifted to rest.
// Usage: film W H FIRST COUNT   -> packed RGB24 frames on stdout
//        film events            -> per-frame CSV of the shared edit clock for the sound program
// Built on the ripple-tank renderer of C++ 3D Styles #98 (lens.hpp, bench.hpp, MIT).
#include "bench.hpp"
#include "clock.hpp"

namespace ff{
constexpr float A=3.78f,B=2.859f,C=2.473f,delta=.028f;
template<int Xn,int Yn> struct Field{
 static constexpr int Nx=Xn,Ny=Yn;
 float pitch;vector<float> val;
 Field(float dx=delta):pitch(dx),val(Nx*Ny){}
 float& at(int i,int j){return val[j*Nx+i];}
 float x(int i)const{return (i-Nx/2)*pitch;}
 float z(int j)const{return (j-Ny/2)*pitch;}
 float read(float x,float z)const{
   float u=clamp(x/pitch+Nx/2,0.f,Nx-1.01f),v=clamp(z/pitch+Ny/2,0.f,Ny-1.01f);
   int i=u,j=v;const float *t=val.data()+j*Nx+i;
   return mix(mix(*t,t[1],u-i),mix(t[Nx],t[Nx+1],u-i),v-j);
 }
};
using Wave=Field<282,216>;
using Floor=Field<564,432>;

// ---------- the drips: one spout over the left focus ----------
constexpr float TIP=1.32f;
struct DropState{bool on=false;V p;float r=0,stretch=1;};
inline DropState drop(int k,float t){
 const Drip&d=clk::drips[k];DropState s;
 if(t<d.grow)return s;
 if(t<d.release){
   float g=step(d.grow,d.release,t);
   s.r=d.r*sqrtf(.08f+.92f*g);
   s.stretch=1+.45f*g*g+.04f*sinf(t*.9f)*g;
   s.p=V(-C,TIP-s.r*s.stretch*.92f,0);s.on=true;return s;
 }
 float a=t-d.release;
 if(a>=clk::FALL)return s;
 float g=2*(TIP-d.r)/(clk::FALL*clk::FALL);
 s.r=d.r;s.stretch=1.25f-.1f*a/clk::FALL;
 s.p=V(-C,TIP-d.r-.5f*g*a*a,0);s.on=true;return s;
}

// ---------- where things float ----------
inline V boatAt(float f){
 float s=step(0,clk::ARRIVE,f);float u=1-sq(1-s);u=mix(s,u,.75f);
 return bez(V(1.0f,0,1.72f),V(2.15f,0,1.78f),V(2.62f,0,.82f),V(C,0,0),u);
}
inline float boatYaw(float f){return .95f-.75f*step(0,clk::ARRIVE,f)+.05f*sinf(f*.031f);}
inline V leafAt(float f){
 float s=ease(clk::LEAF_HOP+2,clk::LEAF_HOP+200,f);
 return mix(V(C+.02f,0,.02f),V(3.02f,0,-1.12f),s)+V(.03f*sinf(f*.04f),0,.02f*cosf(f*.05f));
}

struct Body{float bob=0,v=0,acc=0,rx=0,rz=0,vx=0,vz=0;};

struct Tank{
 Wave level,prior,gx,gz;
 Floor light{.5f*delta},tmp{.5f*delta};
 int frame=-1;Body boat,leaf;
 float strain=0,peakStrain=0;int out=-1;
 float rim=0;
 vector<int> dry;
 Tank(){
   for(int i=1;i<Wave::Nx-1;i++)for(int j=1;j<Wave::Ny-1;j++)
     if(sq(level.x(i)/A)+sq(level.z(j)/B)>1)dry.push_back(i+j*Wave::Nx);
 }
 void float_(Body&b,V p,float yaw,float lx,float lz,float gain){
   V ax=xz(yaw),az=V(-ax.z,0,ax.x);
   auto h=[&](V q){return level.read(q.x,q.z);};
   float c=.4f*h(p)+.15f*(h(p+ax*lx)+h(p-ax*lx)+h(p+az*lz)+h(p-az*lz));
   float tx=h(p+ax*lx)-h(p-ax*lx),tz=h(p+az*lz)-h(p-az*lz);
   float old=b.v;
   b.v=.8f*b.v+.17f*(c*gain-b.bob);b.bob+=b.v;b.acc=b.v-old;
   b.vx=.84f*b.vx+.12f*(tx*6.5f-b.rx);b.rx+=b.vx;
   b.vz=.84f*b.vz+.12f*(tz*7.5f-b.rz);b.rz+=b.vz;
 }
 void simulate(int f){
  while(frame<f){
   frame++;
   constexpr int n=Wave::Nx;
   for(int k=0;k<5;k++){
    auto *q=level.val.data(),*v=prior.val.data();
    for(int j=1;j<Wave::Ny-1;j++)for(int i=1;i<n-1;i++){
      int a=i+j*n;
      float lap=q[a-1]+q[a+1]+q[a-n]+q[a+n]-4*q[a];
      v[a]=q[a]+.9986f*(q[a]-v[a])+.42f*lap;
    }
    for(int a:dry){for(int d:{1,-1,n,-n})v[a+d]+=.42f*q[a+d];v[a]=0;}
    float t=frame+k*.2f;
    for(int d=0;d<3;d++){
      float hit=clk::drips[d].release+clk::FALL,a=t-hit;
      if(a<0||a>=2.4f)continue;
      // A falling drop punches a crater, then the rebound lifts a short column: two pulses of opposite sign.
      float amp=clk::IMPULSE*cube(clk::drips[d].r/.06f)*(a<1?-1.f:.55f)*sinf(pi*fract(a));
      for(int j=Wave::Ny/2-15;j<=Wave::Ny/2+15;j++)for(int i=0;i<n;i++){
        float r2=sq(level.x(i)+C)+sq(level.z(j));
        if(r2<.16f)v[i+j*n]+=amp*expf(-r2/.011f);
      }
    }
    // The hopping leaf slaps back down.
    float s=t-clk::LEAF_HOP-11;
    if(s>0&&s<1.2f)for(int j=0;j<Wave::Ny;j++)for(int i=0;i<n;i++){
      V p=leafAt(t);float r2=sq(level.x(i)-p.x)+sq(level.z(j)-p.z);
      if(r2<.05f)v[i+j*n]-=.0016f*sinf(pi*s/1.2f)*expf(-r2/.006f);
    }
    prior.val.swap(level.val);
   }
   float_(boat,boatAt(frame),boatYaw(frame),.27f,.15f,1.35f);
   float_(leaf,leafAt(frame),.4f,.12f,.12f,1.6f);
   strain=.6f*strain+.4f*(abs(boat.acc)*55+abs(boat.vx)*6+abs(boat.vz)*6);
   if(frame>clk::CUT2&&out<0&&strain>clk::SNUFF)out=frame;
   peakStrain=max(peakStrain,strain);
   rim=0;for(int i=0;i<64;i++){float a=i*tau/64;rim+=abs(level.read(A*.96f*cosf(a),B*.96f*sinf(a)));}
  }
  for(int i=1;i<Wave::Nx-1;i++)for(int j=1;j<Wave::Ny-1;j++){
    gx.at(i,j)=(level.at(i+1,j)-level.at(i-1,j))/(2*delta);
    gz.at(i,j)=(level.at(i,j+1)-level.at(i,j-1))/(2*delta);
  }
 }
 void focus(){
   std::fill(light.val.begin(),light.val.end(),0);
   for(int j=0;j<Floor::Ny*2;j++)for(int i=0;i<Floor::Nx*2;i++){
     float x=(i-Floor::Nx)*delta*.25f,z=(j-Floor::Ny)*delta*.25f;
     float a=gx.read(x,z),b=gz.read(x,z);
     float d=.843f/sqrtf(1+.82f*(a*a+b*b));
     float u=(x+a*d)*2/delta+Floor::Nx/2,v=(z+b*d)*2/delta+Floor::Ny/2;
     int X=floorf(u),Y=floorf(v);u-=X;v-=Y;
     if(X<0||Y<0||X>=Floor::Nx-1||Y>=Floor::Ny-1)continue;
     light.at(X,Y)+=.25f*(1-u)*(1-v);light.at(X+1,Y)+=.25f*u*(1-v);
     light.at(X,Y+1)+=.25f*(1-u)*v;light.at(X+1,Y+1)+=.25f*u*v;
   }
   for(int j=1;j<Floor::Ny-1;j++)for(int i=1;i<Floor::Nx-1;i++)tmp.at(i,j)=(light.at(i-1,j)+2*light.at(i,j)+light.at(i+1,j))*.25f;
   for(int j=1;j<Floor::Ny-1;j++)for(int i=1;i<Floor::Nx-1;i++)light.at(i,j)=(tmp.at(i,j-1)+2*tmp.at(i,j)+tmp.at(i,j+1))*.25f;
 }
};

// ---------- flame ----------
inline float flicker(float f){return .86f+.1f*noise(f*.37f,3.1f)+.05f*noise(f*1.3f,7.7f);}
inline float flameLife(const Tank&t,float f){
 if(t.out<0||f<t.out)return 1;
 return sat(1-(f-t.out)/3.5f);
}
inline float ember(const Tank&t,float f){
 if(t.out<0||f<t.out)return 0;
 return expf(-(f-t.out)/26.f)*(.75f+.25f*noise(f*.6f,1.3f));
}

enum{FLAG,STONE,WATER,COPPER,PAPER,TIN,WAX,FLAME,WICK,LEAF,DROPLET,BRASS};
Ink flag(0x3a3833,FLAG),stone(0xb7ad98,STONE),copperI(0xb06a3c,COPPER),brassI(0xb48a45,BRASS),
    paper(0xf3e9d2,PAPER),tin(0xb9bcc0,TIN),wax(0xf7f1e4,WAX),flameI(0xffffff,FLAME),wick(0x1a1410,WICK),
    leafI(0xe6b02c,LEAF),dropI(0xd0ecf2,DROPLET);

// A folded paper boat: flat bottom, flared sides, raised folded ends. Local x is the bow.
void boatModel(Press&s,Basis b){
 auto P=[&](float x,float y,float z){return b.at(x,y,z);};
 const float L0=.22f,W0=.11f,L1=.3f,W1=.15f,H=.12f,E=.46f,EH=.26f;
 s.quad(P(-L0,-.035f,-W0),P(L0,-.035f,-W0),P(L0,-.035f,W0),P(-L0,-.035f,W0),paper);
 for(int k:{-1,1}){
   // Long side, bowed slightly by the fold.
   s.patch(10,3,paper,[&](float u,float v){
     float x=mix(-1.f,1.f,u),bulge=.012f*sinf(pi*u)*sinf(pi*v);
     float L=mix(L0,L1,v),W=mix(W0,W1,v)+bulge;
     return P(x*L,mix(-.035f,H,v)+.012f*sq(x)*v,k*W);
   },false,false,true);
   // Folded end panels rise to a point at bow and stern.
   s.patch(4,4,paper,[&](float u,float v){
     float z=mix(-1.f,1.f,u);
     V a=P(k*L0,-.035f,z*W0),tip=P(k*E,EH,0);
     V top=mix(P(k*L1,H,z*W1),tip,(1-abs(z))*.85f);
     return mix(a,top,v);
   },false,false,true);
 }
 // Gunwale folds: the doubled paper along the top edge.
 for(int k:{-1,1})s.patch(10,1,paper,[&](float u,float v){
   float x=mix(-1.f,1.f,u);
   return P(x*L1,H+.012f*sq(x),k*(W1-.024f*v))+b.y*(-.022f*v);
 },false,false,true);
}

void tealight(Press&s,Basis b,const Tank&t,float f){
 Basis c=b.shift({0,-.035f,0});
 s.lathe(c,tin,{{0,0},{0,.07f},{.004f,.074f},{.05f,.076f},{.053f,.07f},{.053f,.0f}},40,false);
 s.lathe(c,wax,{{.0f,.0f},{.046f,.068f},{.047f,.0f}},40,false);
 Basis w=c.shift({0,.047f,0});
 s.rod(w.at(0,0,0),w.at(.003f,.026f,0),.0045f,wick,6);
}

// Teardrop flame leaning against the boat's motion.
struct FlameState{V base;Basis b;float life,size;};
FlameState flameOf(const Tank&t,Basis boat,float f){
 FlameState F;F.life=flameLife(t,f)*flicker(f);
 V top=boat.at(.003f,.016f,0);
 V lean=boat.y*1.f-boat.x*(t.boat.vz*1.4f)+boat.z*(t.boat.vx*1.6f);
 lean+=V(.05f*noise(f*.23f,1),0,.05f*noise(f*.21f,9));
 lean.y=max(.45f,lean.y)*(1+t.boat.acc*-30);
 Basis k{top};k.y=unit(lean);k.x=unit(cross(k.y,Z));k.z=cross(k.x,k.y);
 F.b=k;F.base=top;F.size=flameLife(t,f)*(1-.25f*sat(t.strain/clk::SNUFF));
 return F;
}
void flameModel(Press&s,const FlameState&F){
 if(F.size<.05f)return;
 float h=.085f*F.size,r=.019f*sqrtf(F.size);
 s.lathe(F.b,flameI,{{0,0},{h*.06f,r*.7f},{h*.22f,r},{h*.45f,r*.9f},{h*.7f,r*.55f},{h*.9f,r*.18f},{h,0}},24);
}

void leafModel(Press&s,Basis b){
 // Ginkgo fan: a cupped wedge with a notch, on a short stalk.
 s.patch(26,8,leafI,[&](float u,float v){
   float a=mix(-1.05f,1.05f,u),notch=.06f*bell(a/.09f);
   float r=mix(.035f,.21f-notch+.012f*sinf(a*9),v);
   return b.at(r*cosf(a)*.95f,.022f*sq(v)+.012f*sq(a),r*sinf(a));
 },false,false,false);
 s.rod(b.at(.035f,0,0),b.at(-.13f,.03f,.01f),.006f,leafI,5);
}

void spout(Press&s){
 // Copper pipe rising beside the coping and arching over the left focus.
 V base(-A-.42f,-.45f,0),up(-A-.42f,1.4f,0),tip(-C,TIP+.08f,0);
 s.rod(base,up-V(0,.2f,0),.045f,copperI,14);
 s.cord(up-V(0,.21f,0),up+V(0,.25f,0),V(-C-.3f,TIP+.42f,0),tip+V(0,.08f,0),.045f,.036f,copperI,36,14);
 s.rod(tip+V(0,.09f,0),tip,.036f,copperI,14);
 s.tor(tip+V(0,.012f,0),X,Z,.034f,.011f,brassI,24,8);
 s.tor(up-V(0,.6f,0),X,Z,.052f,.014f,brassI,24,8);
}

void basin(Press&s){
 // Courtyard flags, a pale stone coping round the oval, and the water sheet.
 s.patch(24,20,flag,[](float u,float v){return V(30*u-15,-.42f,24-36*v);});
 s.patch(150,1,Ink(0x38b9bb,WATER),[](float t,float v){return V(cosf(t*tau)*(A+.02f)*v,0,sinf(t*tau)*(B+.02f)*v);},true);
 auto rim=[&](float d,float y,float r,float h,Ink ink){
   s.patch(200,10,ink,[&](float t,float v){
     V p={A*cosf(t*tau),y,B*sinf(t*tau)},n=unit(V(B*cosf(t*tau),0,A*sinf(t*tau)));
     float a=v*tau;return p+n*(d+r*cosf(a))+Y*(h*sinf(a));
   },true,true);
 };
 rim(.2f,.06f,.2f,.11f,stone);
 s.patch(200,1,stone,[&](float t,float v){
   V n=unit(V(B*cosf(t*tau),0,A*sinf(t*tau)));
   return V(A*cosf(t*tau),mix(.06f,-.43f,v),B*sinf(t*tau))+n*.4f;
 },true);
 s.patch(200,1,stone,[&](float t,float v){
   V n=unit(V(B*cosf(t*tau),0,A*sinf(t*tau)));
   return V(A*cosf(t*tau),mix(-.2f,.06f,v),B*sinf(t*tau))+n*.0f;
 },true);
}

struct Shot{V eye,aim;float span,roll,focusBias,aperture;};
Shot camera(float f){
 Shot s{};
 if(f<clk::CUT1){
   float m=ease(0,clk::CUT1,f);
   s.aim=V(.15f+.25f*m,0,.25f);s.eye=s.aim+V(-.4f+.3f*m,7.9f-.5f*m,7.1f-.4f*m);s.span=10.f-.7f*m;s.roll=-.03f;s.aperture=8;
 }else if(f<clk::CUT2){
   float m=ease(clk::CUT1,clk::CUT2,f);
   V b=boatAt(f);
   s.aim=mix(V(-.9f,.32f,-.2f),V(-.5f,.28f,-.15f),m);
   s.eye=V(5.9f-.3f*m,2.05f-.1f*m,3.9f-.25f*m);s.span=6.9f-.5f*m;s.roll=-.01f;s.aperture=9;
 }else{
   float m=ease(clk::CUT2,clk::BLACK,f);
   V b=boatAt(f);
   s.aim=b+V(-.25f,.12f,-.05f);
   s.eye=b+V(2.35f-.4f*m,1.18f-.12f*m,1.55f-.25f*m);s.span=2.75f-.45f*m;s.roll=-.015f;s.aperture=13;
 }
 return s;
}

inline float lampPool(V p){return .3f+.7f*bell(len(V(p.x-.3f,0,p.z+.2f))/5.6f);}

void smoke(Lens&l,const Tank&t,V wick,float f){
 if(t.out<0||f<t.out)return;
 float focal=l.cam.focal(l.w);
 for(int i=0;i<160;i++){
   float e=t.out+i*.4f;if(e>f)break;
   float age=f-e,strength=expf(-(e-t.out)/22.f)*(1-sat(age/95.f));
   if(strength<.01f)continue;
   V p=wick+V(0,.009f*age+.0001f*age*age,0)+V(.0013f*age*sinf(age*.11f+e*.05f),0,.0011f*age*cosf(age*.09f))+V(-.0006f*age,0,0);
   V q=l.cam.screen(p,l.w,l.h);if(q.z<.2f)continue;
   float rad=max(1.f,(.004f+.0011f*age)*focal/q.z),op=.2f*strength*min(1.f,1.5f/rad*6);
   int R=int(rad*2.2f)+1;
   for(int y=int(q.y)-R;y<=int(q.y)+R;y++)for(int x=int(q.x)-R;x<=int(q.x)+R;x++){
     if(x<0||y<0||x>=l.w||y>=l.h)continue;
     float d2=(sq(x-q.x)+sq(y-q.y))/sq(rad);if(d2>4.5f)continue;
     float a=op*expf(-d2)*(.7f+.6f*noise(x*.08f+e,y*.08f-age*.2f));
     V &c=l.f.at(x,y);c=mix(c,V(.42f,.44f,.47f)*lampPool(p)*1.1f,sat(a));
   }
 }
}

Tank& bath(){static Tank t;return t;}

void take(int f,int w,int h){
 Tank&T=bath();
 T.simulate(f);
 Lens l(w,h);
 if(f>=clk::BLACK){l.print(0,0,1,0);return;}
 T.focus();
 Press s;basin(s);spout(s);
 for(int k=0;k<3;k++){auto d=drop(k,f);if(d.on)s.oval(d.p,X*d.r,Y*d.r*d.stretch,Z*d.r,dropI,18,12);}
 // Splash crowns and the little rebound column after each strike.
 for(int k=0;k<3;k++){
   float hit=clk::drips[k].release+clk::FALL,a=f-hit,sc=clk::drips[k].r/.06f;
   if(a<0||a>22)continue;
   for(int i=0;i<26;i++){
     float u=(a-1.5f*randf(i+17*k))/(9.f+5*randf(i+31));if(u<=0||u>=1)continue;
     float ang=tau*randf(i+97*k),d=(.05f+u*(.1f+.16f*randf(i+3)))*sc;
     V p=V(-C,4*u*(1-u)*(.08f+.14f*randf(i+59))*sc,0)+xz(ang)*d;float r=(.006f+.01f*randf(i+71))*sc;
     s.ball(p,V(r,r*1.3f,r),dropI,10,6);
   }
   float col=sat(a/4)*sat((12-a)/6),ht=.17f*sc*col;
   if(ht>.01f){s.oval(V(-C,ht*.5f,0),X*.018f*sc,Y*ht*.5f,Z*.018f*sc,dropI,12,8);}
   if(a>5&&a<13){float b=(a-5)/8;s.ball(V(-C,ht+.03f+.2f*sc*b*(1-b),0),V(.016f*sc),dropI,12,8);}
 }
 V bp=boatAt(f);float yaw=boatYaw(f);
 Basis boat=Basis{bp+V(0,.02f+.6f*clamp(T.boat.bob,-.1f,.1f),0)}.yaw(yaw).roll(clamp(T.boat.rx,-.5f,.5f)).pitch(clamp(-T.boat.rz,-.5f,.5f));
 boatModel(s,boat);tealight(s,boat,T,f);
 FlameState F=flameOf(T,boat.shift({0,-.035f,0}).shift({0,.047f,0}),f);
 flameModel(s,F);
 V flamePos=F.b.at(0,.035f*max(F.size,.2f),0);float I=F.life*F.size;
 V wickPos=boat.at(.003f,.04f,0);
 V lp=leafAt(f);
 Basis leaf=Basis{lp+V(0,.012f+clamp(T.leaf.bob,-.1f,.12f),0)}.yaw(.4f+.6f*ease(clk::LEAF_HOP,clk::LEAF_HOP+120,f)).roll(T.leaf.rx).pitch(-T.leaf.rz);
 // The convergence throws the leaf: a short hop and a half turn.
 float hop=f-clk::LEAF_HOP;
 if(hop>0&&hop<12){float u=hop/12;leaf=Basis{leaf.p+V(.04f*u,.16f*4*u*(1-u),-.03f*u)}.yaw(.4f+.9f*u).roll(1.1f*sinf(pi*u)).pitch(.4f*sinf(pi*u));}
 leafModel(s,leaf);

 Shot sh=camera(f);
 l.view(sh.eye,sh.aim,sh.span,sh.roll);
 V lampDir=unit(V(-.16f,1,.12f));
 l.light(lampDir,V(.3f,0,0),f<clk::CUT2?11.f:5.f,1800,.02f);
 V warm(1.f,.56f,.2f);
 float ember_=ember(T,f);
 auto candle=[&](V p,V n,bool translucent){
   if(I<.01f)return V(0.f);
   V d=flamePos-p;float d2=len2(d);V u=d/sqrtf(d2);
   float facing=translucent?.55f+.45f*abs(dot(n,u)):sat(dot(n,u)*.85f+.15f);
   return warm*(I*facing*.022f/(d2+.004f));
 };
 auto shader=[&](Sample a)->V{
   V n=a.n,p=a.p,r=a.ref,c=a.base;
   float pool=lampPool(p);
   float key=(.06f+.75f*sat(a.nl)*a.sh)*pool,occ=1-.4f*a.ao;
   V lamp=V(1,.88f,.68f);
   if(a.m==WATER){
     float y=T.level.read(p.x,p.z);p+=a.eye*(y/max(.15f,a.eye.y));
     float dx=T.gx.read(p.x,p.z),dz=T.gz.read(p.x,p.z);
     V q=boat.inv(p);float hull=max(abs(q.x)/.36f,abs(q.z)/.19f);
     float meniscus=bell((hull-1.f)/.12f)*.5f;
     V N=unit(V(-dx,1,-dz));
     V refl=reflect(-a.eye,N);
     float u=p.x-(a.eye.x+dx)*.126f,v=p.z-(a.eye.z+dz)*.126f;
     float caust=T.light.read(u,v);
     float edge=sq(p.x/A)+sq(p.z/B);
     V base=mix(rgb(0x031418),rgb(0x07343b),.3f+.45f*ease(1.08f,.42f,edge))*pool;
     base+=V(.03f,.07f,.07f)*min(1.4f,caust)*pool;
     base+=V(1.05f,.58f,.17f)*(1-expf(-max(0.f,caust-.96f)*.75f))*pool*1.15f;
     float shade=bell((q.x)/.42f)*bell(q.z/.27f);
     base*=1-.5f*shade*(1-a.sh*.5f);
     base*=.82f+.18f*a.sh;
     base+=V(.16f,.13f,.09f)*ease(.8f,1.f,edge)*pool;
     float fres=.02f+.98f*powf(1-sat(dot(N,a.eye)),5);
     V sky=V(.012f,.02f,.035f)+V(.05f,.045f,.035f)*bell((refl.y-.9f)/.25f);
     base=base*(1-fres)+sky*fres;
     base+=lamp*(1.4f*pow16(pow16(sat(dot(refl,lampDir))))+.05f*pow8(sat(dot(refl,lampDir))));
     base+=V(.8f,.8f,.75f)*meniscus*.05f*pool;
     if(I>.01f){
       V d=flamePos-p;float d2=len2(d);V fu=d/sqrtf(d2);
       base+=warm*(I*.05f/(d2+.03f));
       base+=V(1.4f,.9f,.45f)*I*powf(sat(dot(refl,fu)),900.f)*3.2f;
       V glow=boat.at(0,.06f,0)-p;
       base+=warm*I*.18f*powf(sat(dot(refl,unit(glow))),40.f)*fres*6;
     }
     if(ember_>0){V d=wickPos-p;base+=V(1,.25f,.05f)*ember_*.004f/(len2(d)+.01f);}
     return base;
   }
   if(a.m==FLAG){
     float x=p.x*.62f+.3f*noise(p.z*.4f,1),z=p.z*.62f+.3f*noise(p.x*.4f,5);
     float gap=min({fract(x),1-fract(x),fract(z+.5f*floorf(x)),1-fract(z+.5f*floorf(x))});
     float tone=.85f+.25f*noise(floorf(x)*3.1f,floorf(z+.5f*floorf(x))*1.7f)+.08f*noise(p.x*9,p.z*9);
     return c*tone*key*(gap<.025f?.45f:1.f)*occ;
   }
   if(a.m==STONE){
     float g=.9f+.12f*noise(p.x*14,p.z*14+p.y*20)+.05f*noise(p.x*60,p.z*60);
     V wet=c*(.95f-.35f*ease(.08f,-.2f,p.y));
     return wet*g*(key+.05f)*occ+lamp*.06f*pow8(sat(dot(r,lampDir)))*pool+candle(p,n,false)*c;
   }
   if(a.m==COPPER||a.m==BRASS){
     float env=.15f+.5f*bell((r.y-.35f)*3)+.2f*sat(r.y);
     return (c*(.18f+.6f*key)*env+lamp*pool*1.2f*pow16(sat(dot(r,lampDir)))+c*candle(p,n,false)*3)*occ;
   }
   if(a.m==PAPER){
     V q=boat.inv(p);
     float fibre=.94f+.06f*noise(q.x*180,q.z*180+q.y*170);
     float crease=1-.18f*bell((abs(q.x)-.26f)/.006f)-.12f*bell((q.y-.13f)/.005f);
     V lit=c*(.3f+.6f*sat(a.nl)*a.sh)*pool;
     V glow=candle(p,n,true)*V(1.f,1.25f,1.9f);
     V ember2=ember_>0?V(1,.3f,.08f)*ember_*.0012f/(len2(wickPos-p)+.003f):V(0.f);
     return (lit+glow+ember2+c*.012f)*fibre*crease*occ;
   }
   if(a.m==TIN){
     float env=.2f+.5f*bell((r.y-.3f)*4);
     return c*(.1f+.4f*key)*env+candle(p,n,false)*2.5f+lamp*pool*pow16(sat(dot(r,lampDir)));
   }
   if(a.m==WAX){
     V d=flamePos-p;
     return c*(.1f+.45f*key)+warm*I*.35f*bell(len(d)/.05f)+V(1,.62f,.3f)*I*.12f;
   }
   if(a.m==FLAME){
     V q=F.b.inv(p);float hh=.085f*max(.05f,F.size),t=sat(q.y/hh);
     V col=mix(V(1.6f,1.25f,.75f),V(1.3f,.55f,.14f),ease(.35f,1.f,t));
     col=mix(V(.25f,.35f,1.1f),col,ease(.0f,.25f,t));
     float core=pow4(sat(a.nv));
     return (col*(.7f+.8f*core))*F.life*2.2f;
   }
   if(a.m==WICK){
     float e=ember_*bell((p.y-wickPos.y-.02f)/.012f);
     return c*.2f+V(1.6f,.45f,.08f)*e*2+V(.6f,.5f,.4f)*I*.3f;
   }
   if(a.m==LEAF){
     V q=leaf.inv(p);float ang=atan2f(q.z,q.x);
     float vein=.88f+.12f*sinf(ang*44+sinf(len(q)*30));
     float brown=ease(.16f,.21f,len(V(q.x,0,q.z)));
     V col=mix(c,rgb(0x9a6a1c),.6f*brown)*vein;
     return col*(.08f+.8f*sat(a.nl)*a.sh)*pool*occ+candle(p,n,false)*col+lamp*.25f*pow8(sat(dot(r,lampDir)))*pool;
   }
   if(a.m==DROPLET){
     return c*.08f+lamp*(1.6f*pow16(sat(dot(r,lampDir)))+.15f)*pool+V(.08f,.1f,.12f)*sat(r.y)+candle(p,n,false)*2;
   }
   return c*key;
 };
 l.shoot(s,shader,[&](V v){return V(.006f,.01f,.02f)+V(.03f,.025f,.02f)*sat(v.y);},.3f);
 l.lensblur(l.cam.focus,sh.aperture,f<clk::CUT2?1.2f:.4f,9);
 smoke(l,T,wickPos+V(0,.02f,0),f);
 l.f.halo(.16f,.75f,.012f);
 l.f.halo(.07f,.5f,.04f);
 float fade=ease(clk::BLACK,clk::BLACK-10,f)*ease(0,6,f);
 l.print(.6f,.012f,.8f,1.18f*fade);
}
}// ff

int main(int argc,char**argv){
 if(argc==2&&std::string(argv[1])=="events"){
   auto&T=ff::bath();
   std::printf("frame,boat_bob,boat_acc,boat_rx,boat_rz,strain,rim,leaf_bob,flame,ember,out\n");
   for(int f=0;f<clk::END;f++){
     T.simulate(f);
     std::printf("%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.4f,%.4f,%d\n",f,T.boat.bob,T.boat.acc,T.boat.rx,T.boat.rz,T.strain,T.rim,T.leaf.bob,
       ff::flameLife(T,f)*ff::flicker(f),ff::ember(T,f),T.out);
   }
   std::fprintf(stderr,"peak strain %.4f out %d\n",T.peakStrain,T.out);
   return 0;
 }
 if(argc!=5)return 2;
 int w=atoi(argv[1]),h=atoi(argv[2]),f=atoi(argv[3]),n=atoi(argv[4]);
 for(int i=f;i<f+n;i++)ff::take(i,w,h);
}
