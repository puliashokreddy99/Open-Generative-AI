// Impact. Dusk over a desert valley: a road, a line of telephone poles, a windmill pump. A point of light
// high in the sky becomes a fireball, throws the poles' shadows round as it falls, breaks apart and strikes
// the plain 3.6 km away. The ground shakes first; then the blast front, a wall of dust, runs across the
// plain, knocks the poles down one after another, spins the windmill wild, and reaches the camera.
// Look: one locked-off wide shot. Triangle-rasterised terrain lit by a moving point source with a
// directional shadow map; smoke, plume and dust are depth-tested soft sprites (after #362 "Rotor curtain").
// Usage: film W H FIRST COUNT > rgb24 frames;  film events > cue csv;  film path > fireball screen track
#include "bench.hpp"
#include "clock.hpp"
using namespace clk;

enum Mat{SAND,ROCK,ROAD,MOUNT,WOOD,IRON,BLADE,SCRUB,EMIT};

// ---------------- world ----------------
const V IMPACT(-350.f,0,3600.f);
float hill(float x,float z){return 6.f*expf(-(x*x+z*z)/(70.f*70.f));}
float ground(float x,float z){
  float h=2.2f*fbm(x*.004f,z*.004f,4)+.5f*noise(x*.03f,z*.03f)+hill(x,z);
  float road=expf(-sq((x+14.f)/9.f));
  h=mix(h,hill(x,z)+.4f*fbm(x*.002f,z*.002f,2),road*.85f);
  // the crater rim after impact is too far to matter; mountains handled separately
  return h;
}
const V EYE0(0,hill(0,0)+2.1f,0);

// ---------------- the fireball ----------------
// The entry point is chosen on screen (near the top-right corner) and placed 26 km out along that ray.
V FSTART,FDIR;float FSPEED;
const V AIM(-120.f,330.f,3600.f);
const float HFOV=34.f*pi/180;
void setPath(){
  Lens l(1920,1080,1);l.view(EYE0,AIM,2*len(AIM-EYE0)*tanf(HFOV));
  Camera c=l.cam;V ray=c.b.z+(c.b.x*(1760-959.5f)+c.b.y*(539.5f-60))*(1.f/c.focal(1920));
  FSTART=EYE0+unit(ray)*26000.f;
  FDIR=unit(IMPACT-FSTART);FSPEED=len(IMPACT-FSTART)/(T_IMPACT-T_ENTRY);
}
V fireAt(float t){return IMPACT-FDIR*(FSPEED*(T_IMPACT-t));}
// three pieces after the break-up, drifting apart and landing close together
V pieceAt(int k,float t){
  if(t<T_FRAG||k==0)return fireAt(t);
  float a=(t-T_FRAG)/(T_IMPACT-T_FRAG);
  V side=k==1?V(-.6f,.3f,.2f):V(.5f,-.2f,-.3f);
  return fireAt(t)+side*(220.f*a*(1-a)*4*(k==1?1.f:.8f))+FDIR*(k==1?-380.f:-650.f)*a;
}
float fireI(float t){   // brightness of the head
  if(t<T_ENTRY||t>=T_IMPACT)return 0;
  float u=(t-T_ENTRY)/(T_IMPACT-T_ENTRY);
  float b=.02f+3.2f*powf(u,2.6f);
  float flick=1+.15f*sinf(t*71)+.1f*sinf(t*113+1);
  float flare=1+2.5f*expf(-sq((t-T_FRAG)/.05f))+1.6f*expf(-sq((t-4.95f)/.04f));
  return b*flick*flare;
}
float flashI(float t){
  float a=t-T_IMPACT;if(a<0)return 0;
  return 60.f*expf(-a/.18f)+6.f*expf(-a/1.2f)+.9f*expf(-a/5.f);
}
V fireCol(float t){return mix(V(.75f,.95f,1.f),V(1.f,.8f,.55f),ease(3.f,5.3f,t));}

// ---------------- the blast front ----------------
float frontR(float t){float a=t-T_IMPACT;if(a<=0)return 0;return len(IMPACT-EYE0)*powf(a/(T_SHOCK-T_IMPACT),.75f);}
float hitTime(V p){float d=len(V(p.x-IMPACT.x,0,p.z-IMPACT.z));return T_IMPACT+(T_SHOCK-T_IMPACT)*powf(d/len(IMPACT-EYE0),1/.75f);}

// ---------------- scene ----------------
const V WMILL(30.f,0,85.f);
void terrain(Press&s){
  // near ground, mid plain, far plain (coarse), mountains
  s.patch(140,170,Ink(rgb(0x9c8064),SAND),[](float u,float v){float x=mix(-420.f,420.f,u),z=mix(-30.f,900.f,v*v);return V(x,ground(x,z),z);});
  s.patch(120,90,Ink(rgb(0x9c8064),SAND),[](float u,float v){float x=mix(-7000.f,7000.f,u),z=mix(880.f,11000.f,v*v);return V(x,ground(x,z)-.5f,z);});
  s.patch(150,40,Ink(rgb(0x3a3140),MOUNT),[](float u,float v){
    float x=mix(-60000.f,60000.f,u),z=mix(10500.f,30000.f,v);
    float ridge=1-abs(noise(x*.00018f,3.1f));
    float h=(250+1300*sq(ridge)*(.6f+.4f*fbm(x*.0005f,z*.0003f,4)))*ease(10500,15000,z)+400*fbm(x*.001f,z*.001f,3)*ease(10500,13000,z);
    return V(x,h-20,z);});
  // road
  s.patch(2,220,Ink(rgb(0x2b2a2c),ROAD),[](float u,float v){float x=mix(-18.f,-10.f,u),z=mix(-30.f,9000.f,v*v);return V(x,ground(x,z)+.06f,z);});
  // scrub and rocks scattered near
  for(int i=0;i<900;i++){
    float x=mix(-380.f,380.f,randf(i*3+1)),z=mix(8.f,700.f,sq(randf(i*3+2)));
    if(abs(x+14)<10)continue;
    float y=ground(x,z),r=.35f+.7f*randf(i*7);
    if(randf(i*11)<.75f)s.ball(V(x,y+r*.45f,z),V(r,r*.6f,r),Ink(rgb(0x4b5034)*(0.7f+.5f*randf(i)),SCRUB),8,5);
    else s.ball(V(x,y+r*.2f,z),V(r*.8f,r*.5f,r*.7f),Ink(rgb(0x6e6058),ROCK),6,4,false);
  }
}
// poles along the road; each is thrown over by the front as it passes
struct PoleState{V base,top;Basis b;};
PoleState pole(int i,float t){
  float z=25.f+48.f*i,x=-21.f;V base(x,ground(x,z)-.1f,z);
  float h=hitTime(base);float a=t-h;
  V away=unit(V(base.x-IMPACT.x,0,base.z-IMPACT.z));V axis=unit(cross(Y,away));
  float lean=a<0?0:min(1.45f,1.45f*sq(min(1.f,a/.55f)))+.04f*sinf(a*30)*expf(-a*3);
  Basis b=Basis{base}.turn(axis,-lean);
  return {base,b.at(0,8.f,0),b};
}
const int NPOLES=60;
void poles(Press&s,float t){
  Ink wood(rgb(0x4a3a2c),WOOD),wire(rgb(0x202020),IRON);
  vector<PoleState> P;for(int i=0;i<NPOLES;i++)P.push_back(pole(i,t));
  for(int i=0;i<NPOLES;i++){
    auto&p=P[i];
    s.tube(p.base,p.top,.14f,.11f,wood,6,true);
    s.beam(p.b.at(-1.1f,7.4f,0),p.b.at(1.1f,7.4f,0),.12f,.1f,wood);
    if(i+1<NPOLES){
      auto&q=P[i+1];
      for(float k:{-.9f,0.f,.9f}){
        V a=p.b.at(k,7.55f,0),b=q.b.at(k,7.55f,0);
        // wires sag, and whip once the front has passed the nearer pole
        float hit=hitTime(q.base),w=t>hit?1.2f*sinf((t-hit)*18)*expf(-(t-hit)*2):0;
        V mid=(a+b)*.5f+V(w,-1.2f+w*.3f,0);
        if(len(a-b)>60)continue;   // snapped
        s.cord(a,mix(a,mid,.66f),mix(b,mid,.66f),b,.025f,.025f,wire,10,4);
      }
    }
  }
}
float rotorAngle(float t){
  float h=hitTime(WMILL);
  float a=t*1.1f+.6f*sinf(t*.7f);
  if(t>T_QUAKE)a+=.8f*(t-T_QUAKE);
  if(t>h)a+=28*(t-h)-20*(1-expf(-(t-h)));
  return a;
}
void windmill(Press&s,float t){
  Ink iron(rgb(0x3a3936),IRON),blade(rgb(0x8c8a84),BLADE);
  float h=hitTime(WMILL),a=t-h;
  V base=WMILL+V(0,ground(WMILL.x,WMILL.z),0);
  float quake=t>T_QUAKE?.012f*sinf(t*41)*expf(-(t-T_QUAKE)*.8f):0;
  float lean=a<0?quake:.22f*min(1.f,a/.3f)+.05f*sinf(a*22)*expf(-a*2);
  V away=unit(V(base.x-IMPACT.x,0,base.z-IMPACT.z));
  Basis B=Basis{base}.turn(unit(cross(Y,away)),-lean).yaw(.35f);
  for(int i=0;i<4;i++){
    float sx=i&1?1:-1,sz=i&2?1:-1;
    s.rod(B.at(sx*2.3f,0,sz*2.3f),B.at(sx*.45f,10.f,sz*.45f),.11f,iron,5,false);
  }
  for(float y:{2.5f,5.f,7.5f}){
    float w=mix(2.3f,.45f,y/10);
    V c[4]={B.at(-w,y,-w),B.at(w,y,-w),B.at(w,y,w),B.at(-w,y,w)};
    for(int i=0;i<4;i++)s.rod(c[i],c[(i+1)%4],.05f,iron,4,false);
  }
  s.box(B,V(0,10.2f,0),V(1.3f,.25f,1.3f),iron);
  // head, tail vane, rotor
  Basis H=B.shift(V(0,10.8f,0)).yaw(-.9f+(a>0?.6f*sinf(a*9)*expf(-a):0));
  s.box(H,V(0,0,0),V(.5f,.5f,1.4f),iron);
  s.beam(H.at(0,0,-.6f),H.at(0,.3f,-3.2f),.12f,.12f,iron);
  s.quad(H.at(0,-.6f,-2.f),H.at(0,1.f,-2.1f),H.at(0,1.2f,-3.8f),H.at(0,-.4f,-3.8f),Ink(rgb(0x7a7770),BLADE));
  Basis R=H.shift(V(0,0,.9f));float ra=rotorAngle(t);
  for(int k=0;k<16;k++){
    float an=ra+k*tau/16;V d=R.dir(V(cosf(an),sinf(an),0)),side=R.dir(V(-sinf(an),cosf(an),0));
    V p0=R.p+d*.35f,p1=R.p+d*1.9f;
    s.quad(p0-side*.08f,p1-side*.2f+R.z*.12f,p1+side*.2f-R.z*.12f,p0+side*.08f,blade);
  }
  s.rod(R.p,R.p+R.z*.25f,.18f,iron,8,true);
}

// ---------------- soft sprites: smoke, plume, dust ----------------
struct Puff{V p;float r,alpha;V albedo,emit;float lit;};
vector<Puff> puffs;
void smokeTrail(float t){
  if(t<T_ENTRY)return;
  for(int k=0;k<3;k++){
    float t0=k==0?T_ENTRY:T_FRAG;
    for(float ts=t0;ts<min(t,T_IMPACT);ts+=.0085f){
      float age=t-ts;V p=pieceAt(k,ts)+V(25,8,0)*age;
      float alt=p.y;
      float thick=ease(T_ENTRY,4.5f,ts)*(k?.6f:1.f);
      Puff q;q.p=p+V(noise(ts*40,k*3.f),noise(ts*37,5.f),noise(ts*31,9.f))*(6+8*age);
      q.r=(14.f+alt*.0008f)+9.f*age;
      q.alpha=.5f*thick*expf(-age/3.5f);
      q.albedo=V(.5f,.48f,.47f);q.lit=.3f;
      q.emit=fireCol(ts)*V(1,.6f,.35f)*(1.4f*expf(-age/.22f))*thick;
      puffs.push_back(q);
    }
  }
}
void plume(float t){
  float a=t-T_IMPACT;if(a<0)return;
  // the impact fireball: a fast hemisphere of white-hot gas cooling to orange and dark red
  float Rf=520.f*(1-expf(-a*3.f));
  for(int i=0;i<520;i++){
    V d=V(randf(i*3)*2-1,randf(i*3+1),randf(i*3+2)*2-1);if(len(d)>1)d=unit(d);
    V p=IMPACT+d*Rf+V(0,90.f*a*randf(i+9),0);
    float heat=expf(-a/(.6f+.6f*randf(i)))*(1-.4f*d.y);
    float core=1-len(d);
    Puff q{p,(70.f+70.f*randf(i*7))*(.4f+.6f*sat(a*3)),.6f,V(.2f,.17f,.15f),
           mix(V(.9f,.18f,.03f),V(1.f,.85f,.6f),sat(heat*1.3f+core*.5f-.3f))*(2.6f*heat*(.5f+core)+.06f),.08f};
    puffs.push_back(q);
  }
  // the column and the rolling cap
  float H=2300.f*(1-expf(-a/2.6f)),cap=260.f+170.f*a;
  for(int i=0;i<700;i++){
    float u=randf(i*5+1),ang=randf(i*5+2)*tau;
    V p;float r;
    if(i<380){                       // column: thicker at the bottom, swirling
      float y=u*H*.92f;float rad=(140.f+.15f*y)*(.4f+.6f*randf(i*5+3));
      p=IMPACT+V(cosf(ang+y*.002f+a*.5f)*rad,y,sinf(ang+y*.002f+a*.5f)*rad);r=120.f+.05f*y;
    }else{                           // cap: a torus rolling outward and down
      float tor=randf(i*5+4)*tau;float rr=cap*.45f;
      V c=V(cosf(ang),0,sinf(ang))*cap;
      p=IMPACT+V(0,H,0)+c+V(cosf(ang),0,sinf(ang))*(rr*cosf(tor+a*1.2f))+V(0,rr*.8f*sinf(tor+a*1.2f),0);
      r=150.f+40.f*a;
    }
    float glow=expf(-(p.y-IMPACT.y)/500.f)*(.9f*expf(-a/1.2f)+.1f);
    Puff q{p,r*(.7f+.6f*randf(i*13)),.6f*ease(0,.6f,a*(1.f+u)),V(.2f,.17f,.15f),V(1.f,.4f,.1f)*glow,.12f};
    puffs.push_back(q);
  }
  // ejecta: glowing debris thrown on long arcs
  for(int i=0;i<140;i++){
    float ang=randf(i*7+1)*tau,el=.5f+.9f*randf(i*7+2),v=500.f+700.f*randf(i*7+3);
    float aa=min(a,2.6f);
    V p=IMPACT+V(cosf(ang)*cosf(el)*v*aa,sinf(el)*v*aa-130.f*aa*aa,sinf(ang)*cosf(el)*v*aa);
    if(p.y<0)continue;
    float heat=expf(-a/1.f);
    puffs.push_back({p,22.f,.9f*heat,V(0),V(1.f,.6f,.25f)*7.f*heat,0});
  }
}
void blastFront(float t,const Camera&cam){
  float R=frontR(t);if(R<=0)return;
  float a=t-T_IMPACT;
  V E=EYE0,D=E-IMPACT;D.y=0;
  float c=len2(D)-R*R;
  V fwd=unit(V(cam.b.z.x,0,cam.b.z.z));
  // sample the wall by screen direction, so it is evenly covered however near it is
  for(int i=0;i<900;i++){
    float th=(randf(i*3+1)-.5f)*1.45f;
    V dir=rotate(fwd,Y,th);
    float bb=dot(dir,D),disc=bb*bb-c;
    if(c<=0||disc<0||bb>0)continue;
    float sNear=-bb-sqrtf(disc);
    if(sNear<3)continue;
    for(int k=0;k<3;k++){
      float layer=(k+randf(i*7+k))/3.f;
      float wall=(45.f+95.f*sat(a/1.6f))*(1-.35f*sat(R/3600));
      float back=(k==2?.06f:.0f)*R;   // a taller, thinner haze rolls behind the face
      V p=E+dir*(sNear+back+randf(i*5+k)*12);
      p.y=ground(p.x,p.z)+wall*layer*(k==2?1.6f:1.f);
      float r=max(18.f+40.f*layer,sNear*.035f)*(k==2?1.7f:1.f);
      Puff f{p,r,k==2?.3f:.5f,V(.45f,.36f,.27f),V(1.f,.45f,.15f)*(.03f*expf(-a/2.f)),.35f};
      puffs.push_back(f);
    }
  }
}

// ---------------- light ----------------
struct Light{V p,c;};
Light keyLight(float t){
  float fl=flashI(t);
  if(t>=T_IMPACT)return {IMPACT+V(0,380,0),mix(V(1.f,.55f,.22f),V(1.f,.95f,.85f),sat(fl/20))*(fl+.15f)};
  return {fireAt(t),fireCol(t)*fireI(t)*.6f};
}
V skyC(V v,float t){
  float e=v.y;
  V hor=V(.62f,.33f,.24f),mid=V(.18f,.13f,.24f),top=V(.03f,.04f,.1f);
  V c=e<.06f?mix(hor,mid,sat(e/.06f)):mix(mid,top,sat((e-.06f)/.5f));
  // last of the sunset, off to the right
  c+=V(.5f,.22f,.08f)*powf(sat(dot(v,unit(V(.9f,.02f,.4f)))),12.f);
  // stars
  if(e>.08f){uint32_t k=uint32_t(int(v.x*1400+5000))*73856093u^uint32_t(int(v.y*1400+5000))*19349663u^uint32_t(int(v.z*1400+5000))*83492791u;
    float s=randf(int(k));if(s>.9965f)c+=V(.5f,.55f,.6f)*(s-.9965f)*300*sat(e*3);}
  // scattered light around the fireball or the impact
  Light L=keyLight(t);V d=unit(L.p-EYE0);float k=sat(dot(v,d));
  c+=L.c*(.02f*powf(k,30.f)+.05f*powf(k,300.f)+.01f*k*k);
  if(t>T_IMPACT)c+=V(1.f,.6f,.3f)*flashI(t)*.012f*(.4f+.6f*powf(sat(dot(v,unit(IMPACT-EYE0))),6.f))*sat(1-e*2);
  return c;
}

// ---------------- post: sprites, head glow ----------------
void drawPuffs(Lens&l,float t,V lp,V lc){
  auto&cam=l.cam;int w=l.w,h=l.h;
  std::sort(puffs.begin(),puffs.end(),[&](const Puff&a,const Puff&b){return cam.b.inv(a.p).z>cam.b.inv(b.p).z;});
  float focal=cam.focal(w);
  V amb=V(.03f,.03f,.05f);
  for(auto&q:puffs){
    V s=cam.screen(q.p,w,h);if(s.z<1)continue;
    float pr=q.r*focal/s.z;if(pr<.7f){pr=.7f;}
    int R=int(pr*2)+1;
    if(s.x+R<0||s.y+R<0||s.x-R>=w||s.y-R>=h)continue;
    // light reaching this puff from the fireball or flash, plus the dusk sky
    V toL=lp-q.p;float dl=len(toL);
    V light=amb+lc*(q.lit*1.2e7f/(dl*dl+4e6f));
    V col=q.albedo*light+q.emit;
    float seed=randf(int(q.p.x*3),int(q.p.z*3))*50;
    float fade=1-ease(T_SHOCK+.3f,DUR,t)*0;
    for(int y=max(0,int(s.y)-R);y<min(h,int(s.y)+R);y++)for(int x=max(0,int(s.x)-R);x<min(w,int(s.x)+R);x++){
      float dx=(x-s.x)/pr,dy=(y-s.y)/pr,d2=dx*dx+dy*dy;if(d2>4)continue;
      float a=q.alpha*expf(-d2*1.6f)*(.55f+.45f*noise(dx*2.3f+seed,dy*2.3f+seed*.7f))*fade;
      float zs=l.depth[y*w+x];
      a*=sat((zs-s.z)/(q.r*1.5f)+.5f);
      if(a<.002f)continue;
      V&c=l.f.at(x,y);c=c*(1-a)+col*a;
    }
  }
}
void headGlow(Lens&l,float t){
  if(t<T_ENTRY||t>=T_IMPACT)return;
  int w=l.w,h=l.h;
  for(int k=0;k<(t<T_FRAG?1:3);k++){
    float I=fireI(t)*(k?.45f:1.f);
    V p=pieceAt(k,t);V s=l.cam.screen(p,w,h);if(s.z<1)continue;
    V c=fireCol(t);
    // the luminous train behind the head
    V back=l.cam.screen(pieceAt(k,max(T_ENTRY,t-.28f)),w,h);
    float len_=sqrtf(sq(back.x-s.x)+sq(back.y-s.y))+1;
    int n=int(len_);
    for(int i=0;i<n;i++){
      float u=i/(float)n;float px=mix(s.x,back.x,u),py=mix(s.y,back.y,u);
      float wdt=(1.5f+3.f*I)*(1-u)*w/1920.f+.6f;
      int R=int(wdt*2)+1;
      for(int y=int(py)-R;y<=int(py)+R;y++)for(int x=int(px)-R;x<=int(px)+R;x++){
        if(x<0||y<0||x>=w||y>=h)continue;
        float d=sqrtf(sq(x-px)+sq(y-py));
        l.f.at(x,y)+=c*V(1,.85f,.7f)*(I*.12f*expf(-sq(d/wdt))*(1-u)*(1-u))/max(1.f,len_*.02f);
      }
    }
    // head and halo
    float R=(6.f+22.f*sqrtf(I))*w/1920.f;
    int r=int(R*12);
    for(int y=max(0,int(s.y)-r);y<min(h,int(s.y)+r);y++)for(int x=max(0,int(s.x)-r);x<min(w,int(s.x)+r);x++){
      float d=sqrtf(sq(x-s.x)+sq(y-s.y));
      float win=sq(sat(1-d/r));
      l.f.at(x,y)+=c*I*(3.f*expf(-sq(d/(R*.18f)))+.35f*expf(-d/(R*.6f))+.05f*expf(-d/(R*2.5f)))*win;
    }
  }
}

// ---------------- one frame ----------------
V shake(float t){
  float q=t>T_QUAKE?.0025f*expf(-(t-T_QUAKE)*.9f)*ease(T_QUAKE,T_QUAKE+.1f,t):0;
  float b=t>T_SHOCK?.03f*ease(T_SHOCK,T_SHOCK+.05f,t):0;
  float k=q+b;
  return V(k*noise(t*37,1),k*noise(t*41,7),0);
}
void frame(int f,int w,int h){
  float t=f/float(FPS);
  puffs.clear();
  Press s;terrain(s);poles(s,t);windmill(s,t);
  Lens l(w,h,2);
  V sk=shake(t);
  V aim=AIM+V(sk.x,sk.y,0)*len(AIM-EYE0);
  l.view(EYE0,aim,2*len(AIM-EYE0)*tanf(HFOV));
  Light L=keyLight(t);
  V ldir=unit(L.p-V(0,0,250));
  l.light(ldir,V(0,0,260),760.f,4096,.06f);
  float fl=flashI(t);
  auto shader=[&](Sample a)->V{
    V p=a.p,n=a.n,c=a.base;
    V toL=L.p-p;float dl=len(toL);V ld=toL/dl;
    // intensity falls off gently with distance (the sources are kilometres away)
    float fall=1.4e7f/(dl*dl+1.0e7f);
    V direct=L.c*(sat(dot(n,ld))*a.sh*fall);
    V amb=V(.045f,.04f,.07f)*(.6f+.4f*n.y)*(1-.5f*a.ao)+V(.06f,.03f,.02f)*sat(n.y)*0.f;
    amb+=V(1.f,.5f,.2f)*fl*.004f*(.5f+.5f*n.y);   // sky lit by the flash
    if(a.m==SAND){float g=.85f+.25f*noise(p.x*.6f,p.z*.6f)+.1f*noise(p.x*5,p.z*5);c*=g;}
    if(a.m==MOUNT)c*=.8f+.3f*fbm(p.x*.002f,p.y*.003f,3);
    V col=c*(direct+amb);
    if(a.m==IRON||a.m==BLADE)col+=L.c*.15f*powf(sat(dot(a.ref,ld)),20.f)*a.sh*fall;
    // haze
    float hz=1-expf(-a.d/26000.f);
    V haze=skyC(unit(unit(p-EYE0)*V(1,0,1)+V(0,.03f,0)),t)*.75f;
    return mix(col,haze,hz);
  };
  l.shoot(s,shader,[&](V v){return skyC(v,t);},.6f);
  smokeTrail(t);plume(t);blastFront(t,l.cam);
  drawPuffs(l,t,L.p,L.c);
  headGlow(l,t);
  if(t>T_SHOCK-.25f){
    float u=ease(T_SHOCK-.25f,T_SHOCK+.02f,t);
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
      float fx=x/float(w)*5,fy=y/float(w)*5;
      float n=fbm(fx+t*9.f,fy+t*1.5f,4)*.5f+.5f;
      float d=u*(.72f+.28f*n);
      V dust=V(.5f,.33f,.18f)*(.25f+.35f*n)*(.4f+.6f*flashI(t)*.4f+.3f);
      V&c=l.f.at(x,y);c=mix(c,dust,min(.97f,d));
    }
    // grit streaking past the lens
    for(int i=0;i<350;i++){
      float px=fract(randf(i*3)+t*(1.5f+2*randf(i*3+1)))*w,py=randf(i*3+2)*h;
      float L=40+80*randf(i);
      for(int k=0;k<int(L);k++){int x=int(px)-k,y=int(py+k*.15f);if(x>=0&&x<w&&y>=0&&y<h)l.f.at(x,y)+=V(.08f,.06f,.04f)*u*(1-k/L);}
    }
  }
  l.f.halo(.25f,.9f,.01f);
  l.f.halo(.12f,.6f,.05f);
  // auto exposure that lags the flash, then the dust takes the light at the end
  float expo=2.3f/(1+.06f*flashI(t-.12f));
  float dark=ease(T_SHOCK+.08f,DUR,t);
  for(auto&c:l.f.pix){c=mix(c,V(lum(c))*V(.55f,.42f,.3f),dark*.7f);c*=1-.85f*dark;}
  l.print(.6f,.012f,.8f,expo*ease(0,.35f,t));
}

int main(int argc,char**argv){
  std::string m=argc>1?argv[1]:"";
  setPath();
  if(m=="events"){
    printf("%.3f,entry\n%.3f,frag\n%.3f,impact\n%.3f,quake\n%.3f,shock\n",T_ENTRY,T_FRAG,T_IMPACT,T_QUAKE,T_SHOCK);
    printf("%.3f,mill\n",hitTime(WMILL));
    for(int i=0;i<NPOLES;i++){float h=hitTime(pole(i,0).base);if(h<DUR)printf("%.3f,pole,%d\n",h,i);}
    for(int f=0;f<=END;f++){float t=f/float(FPS);printf("%.3f,fire,%.3f,%.1f,%.3f\n",t,fireI(t),len(fireAt(t)-EYE0),flashI(t));}
    return 0;
  }
  if(m=="path"){
    Lens l(1920,1080,1);l.view(EYE0,AIM,2*len(AIM-EYE0)*tanf(HFOV));
    for(float t=T_ENTRY;t<=T_IMPACT;t+=.5f){V s=l.cam.screen(fireAt(t),1920,1080);printf("t=%.1f x=%.0f y=%.0f dist=%.0f alt=%.0f\n",t,s.x,s.y,len(fireAt(t)-EYE0),fireAt(t).y);}
    V s=l.cam.screen(IMPACT,1920,1080);printf("impact x=%.0f y=%.0f\n",s.x,s.y);
    s=l.cam.screen(WMILL+V(0,8,0),1920,1080);printf("mill x=%.0f y=%.0f\n",s.x,s.y);
    return 0;
  }
  int W=atoi(argv[1]),H=atoi(argv[2]),first=atoi(argv[3]),count=atoi(argv[4]);
  for(int f=first;f<first+count;f++)frame(f,W,H);
}
