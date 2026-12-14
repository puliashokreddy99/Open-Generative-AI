// The Last Ferry. Night, rain, harbour fog. A low camera on the wet quay looks past a rain puddle at the
// last ferry pulling away. Someone arrives too late and steps into the puddle; the ripples and the fog take
// the ferry's lights away. He turns to go. Two short blasts. As the water stills, the lights come back:
// red and green together, the ferry has turned round.
// Look: C++ 3D Styles #503 "Wet streets at night" carried to a quay. The puddle reflects a second render of
// the mirrored scene, sampled through the water's slope; wet stone smears it into streaks.
// Usage: film W H FIRST COUNT > rgb24 frames;  film events > cue csv
#include "bench.hpp"
#include "clock.hpp"
using namespace clk;

enum Mat{GROUND,EDGE,WALL,WATER,IRON,HULL,CABIN,LEATHER,SOLE,CLOTH,DROP,EMIT};

// ---------------- world ----------------
const V LAMP(-2.75f,4.15f,4.8f);
const V LAMPC=V(1.f,.58f,.26f)*14.f;
const float QUAY=6.f,SEA=-1.1f;

float eyeAt(float t,int k){float u=ease(0,DUR,t);return k==0?mix(-.2f,.05f,u):mix(.15f,.125f,u);}
V eyePos(float t){return V(.0f,eyeAt(t,1),eyeAt(t,0));}

// ---------------- the ferry ----------------
struct Ship{V p;float yaw;};
Ship ship(float t){
  V p0(-5.f,SEA,40.f);
  float v0=6.5f,R=4.f,v1=7.f;
  if(t<TURN0) return {p0+V(.14f*t,0,v0*t),0};
  V s=p0+V(.14f*TURN0,0,v0*TURN0);
  float u=ease(TURN0,TURN1,t),a=pi*u;
  V c=s+V(R,0,0);
  V p=c+V(-R*cosf(a),0,R*sinf(a))+V(0,0,v0*.35f*(t-TURN0)*(1-u));
  if(t<TURN1) return {p,a};
  V e=c+V(R,0,0);
  // straight back toward the quay: heading at the camera, so both sidelights show
  V dir=unit(V(0,0,0)-V(e.x,0,e.z));
  float hd=atan2f(dir.x,dir.z);
  float k=ease(TURN1,TURN1+.6f,t);
  return {e+dir*(v1*(t-TURN1)),mix(pi,hd+tau*(hd<0),k)};
}
struct Glow{V p,c;float r;};
vector<Glow> glows;
// Navigation lights show only over their arcs; masthead 225 degrees ahead, sidelights 112.5 each side, stern 135 astern.
float arc(float b,float a0,float a1){float s=.06f;return ease(a0-s,a0+s,b)*(1-ease(a1-s,a1+s,b));}
void ferry(Press&s,float t,V eye){
  Ship sh=ship(t);
  Basis B=Basis{sh.p}.yaw(sh.yaw);
  V toEye=B.inv(eye);float bearing=atan2f(toEye.x,toEye.z);   // 0 dead ahead, +pi/2 port side
  float ab=abs(bearing);
  float mast=arc(ab,-1,1.9635f),stern=arc(ab,1.9635f,4),port=arc(bearing,-.07f,1.9635f),star=arc(-bearing,-.07f,1.9635f);
  Ink hull(rgb(0x1a1d22),HULL),cab(rgb(0xb9b6ad),CABIN);
  // hull, two decks, bridge, funnel, mast
  s.box(B,V(0,1.3f,0),V(9.f,2.6f,32.f),hull);
  s.box(B,V(0,3.5f,-1.f),V(8.2f,1.8f,24.f),cab);
  s.box(B,V(0,5.3f,1.5f),V(7.f,1.8f,15.f),cab);
  s.box(B,V(0,6.8f,6.f),V(5.f,1.4f,4.f),cab);
  s.box(B,V(0,7.6f,-3.f),V(1.6f,2.8f,2.4f),Ink(rgb(0x2a2f35),HULL));
  s.rod(B.at(0,7.4f,7.f),B.at(0,11.2f,7.f),.09f,Ink(rgb(0x30333a),IRON));
  // lit windows: rows along both sides, across the stern and the bridge front
  auto win=[&](V a,V u,int n,float gap,float w,float h,V col){
    for(int i=0;i<n;i++){
      float on=randf(i*13+int(a.y*31)+int(a.z*7))<.86f?1.f:.15f;
      V c=B.at(a+u*(i*gap));
      s.block(c,B.dir(u)*(w*.5f),B.y*(h*.5f),B.dir(unit(cross(u,Y)))*.04f,Ink(col*on,EMIT));
    }
  };
  V warm=V(1.f,.78f,.5f)*7.f,cool=V(.85f,.9f,1.f)*6.f;
  for(int k:{-1,1}){
    win(V(k*4.13f,3.6f,-12.f),V(0,0,1),14,1.75f,1.1f,.75f,warm);
    win(V(k*3.53f,5.4f,-5.5f),V(0,0,1),8,1.7f,1.1f,.7f,warm);
  }
  win(V(-3.3f,3.6f,-13.03f),V(1,0,0),5,1.6f,1.f,.75f,warm);
  win(V(-2.f,6.85f,8.03f),V(1,0,0),5,1.f,.7f,.5f,cool);
  win(V(-2.6f,5.4f,-6.03f),V(1,0,0),4,1.75f,1.f,.7f,warm);
  // a string of small deck lamps along the upper rail
  for(int k:{-1,1})for(int i=0;i<9;i++){
    V q=B.at(k*3.55f,6.35f,-5.5f+i*1.8f);s.ball(q,V(.09f),Ink(V(1.f,.85f,.6f)*9.f,EMIT),6,4);
  }
  // navigation and deck lights
  auto lamp=[&](V lp,V c,float vis,float r){
    if(vis<=.001f)return;
    V w=B.at(lp);s.ball(w,V(r),Ink(c*vis,EMIT),10,6);glows.push_back({w,c*vis,r});
  };
  lamp(V(0,11.4f,7.f),V(1.f,.97f,.9f)*40.f,mast,.26f);
  lamp(V(0,3.f,-16.1f),V(1.f,.97f,.9f)*14.f,stern,.16f);
  lamp(V(4.6f,6.2f,5.f),V(1.f,.08f,.05f)*70.f,port,.3f);
  lamp(V(-4.6f,6.2f,5.f),V(.05f,1.f,.35f)*60.f,star,.3f);
  lamp(V(0,4.9f,-12.5f),V(1.f,.85f,.6f)*10.f,1,.25f);
}

// ---------------- the late passenger's feet ----------------
struct Plant{float t;V p;float yaw;};
const Plant RP[]={{1.85f,V(1.75f,0,1.95f),-.95f},{R1,V(1.12f,0,2.3f),-.7f},{R2,V(.47f,0,2.66f),-.1f}};
const Plant LP[]={{2.3f,V(1.5f,0,2.2f),-.85f},{L1,V(.88f,0,2.46f),-.42f},{L2,V(.73f,0,2.7f),.05f}};
const float SWING=.46f,HEELOFF=.2f;
struct FootPose{Basis b;V ankle;};
Basis pivot(Basis B,V q,float pitch){Basis R=B.pitch(pitch);R.p=B.at(q)-R.dir(q);return R;}
FootPose footAt(const Plant*P,int n,float t,bool right){
  int i=0;while(i+1<n&&t>=P[i+1].t-SWING)i++;
  Basis B;
  const Plant&a=P[i];
  if(i+1<n&&t>=P[i+1].t-SWING){
    const Plant&b=P[i+1];
    float u=(t-(b.t-SWING))/SWING,su=curve(u);
    V p=mix(a.p,b.p,su)+Y*(.085f*sinf(pi*u)*(1-.3f*u));
    float pitch=mix(.55f,-.3f,curve(u*1.1f));
    B=pivot(Basis{p}.yaw(mix(a.yaw,b.yaw,su)),V(0,.03f,.05f),pitch);
  }else{
    float yaw=a.yaw;V p=a.p;
    float land=t-a.t,pitch=0;
    if(i>0&&land<.14f)pitch=-.3f*(1-curve(land/.14f));
    Basis F=Basis{p}.yaw(yaw);
    if(pitch<0)B=pivot(F,V(0,0,-.075f),pitch);
    else{
      float hoff=i+1<n?ease(P[i+1].t-SWING-HEELOFF,P[i+1].t-SWING,t)*.55f:0;
      // late performance: the right foot swivels away on its ball, stops at the horn, comes back; then tiptoe
      float swivel=0,heel=hoff;
      if(i==n-1){
        if(right){
          float away=ease(AWAY0,AWAY1,t)*(1-ease(BACK0,BACK1,t));
          float freeze=ease(HORN1,HORN1+.06f,t);
          float a1=ease(AWAY0,AWAY1,min(t,HORN1+.02f));
          away=t<HORN1?ease(AWAY0,AWAY1,t):a1*(1-ease(BACK0,BACK1,t));
          (void)freeze;
          swivel=.75f*away;heel=max(heel,.32f*away);
        }
        heel=max(heel,.28f*ease(TOE0,TOE1,t));
      }
      F=Basis{p}.yaw(yaw+swivel);
      B=pivot(F,V(0,0,.17f),heel);
    }
  }
  return {B,B.at(0,.095f,0)};
}
void shoe(Press&s,Basis b){
  Ink lea(rgb(0x2b1b13),LEATHER),sole(rgb(0x121011),SOLE);
  s.cushion(b.shift(V(0,.012f,.075f)),V(.092f,.024f,.29f),.011f,sole,2);
  s.oval(b.at(0,.045f,.07f),b.x*.049f,b.y*.04f,b.z*.15f,lea,20,10);
  s.oval(b.at(0,.042f,-.028f),b.x*.043f,b.y*.04f,b.z*.05f,lea,16,8);
  s.oval(b.at(0,.04f,.16f),b.x*.046f,b.y*.03f,b.z*.07f,lea,16,8);
  s.oval(b.at(0,.085f,.04f),b.x*.04f,b.y*.03f,b.z*.07f,lea,16,8);   // instep and laces
}
void legs(Press&s,float t){
  FootPose R=footAt(RP,3,t,true),L=footAt(LP,3,t,false);
  shoe(s,R.b);shoe(s,L.b);
  V mid=(R.ankle+L.ankle)*.5f;
  float stand=ease(L2,L2+.5f,t);
  V hip=mid+V(0,.8f+.03f*stand,-.06f);
  Ink cloth(rgb(0x23262d),CLOTH);
  for(auto F:{R,L}){
    V A=F.ankle,d=A-hip;float D=min(len(d),.885f);V u=unit(d);
    float a=.44f,b=.45f,along=(a*a-b*b+D*D)/(2*D),h=sqrtf(max(0.f,a*a-along*along));
    V fwd=F.b.z;fwd=unit(fwd-u*dot(fwd,u));
    V knee=hip+u*along+fwd*h;
    s.tube(A-F.b.y*.02f+F.b.z*.01f,knee,.06f,.068f,cloth,18,false);
    s.tube(knee,hip,.07f,.085f,cloth,18,false);
    s.ball(knee,V(.069f),cloth,14,8);
    // a slightly flared hem over the shoe
    s.tube(A-F.b.y*.03f+F.b.z*.012f,A+F.b.y*.03f,.066f,.061f,cloth,18,true);
  }
}

// ---------------- splash ----------------
void splash(Press&s,float t){
  for(auto [t0,c,n,sc]:{std::tuple{SPLASH,V(.47f,0,2.78f),36,1.f},std::tuple{L2,V(.73f,0,2.8f),12,.45f}}){
    float a=t-t0;if(a<0||a>.6f)continue;
    for(int i=0;i<n;i++){
      float ang=randf(i*7+3)*tau,sp=(.6f+1.2f*randf(i*5+1))*sc,up=(1.1f+1.4f*randf(i*11+2))*sc;
      V p=c+V(cosf(ang)*sp*a*.5f+cosf(ang)*.08f,up*a-4.9f*a*a,sinf(ang)*sp*a*.5f+sinf(ang)*.05f);
      if(p.y<0)continue;
      float r=.0025f+.0035f*randf(i*3+9);
      V vel=V(cosf(ang)*sp*.5f,up-9.8f*a,sinf(ang)*sp*.5f);
      V ax=unit(vel+V(0,1e-3f,0)),bx=orthogonal(ax),cx=cross(ax,bx);
      s.oval(p,bx*r,ax*(r+len(vel)*.012f),cx*r,Ink(V(1),DROP),8,5);
    }
  }
}

// ---------------- the quay ----------------
void quay(Press&s){
  s.patch(48,48,Ink(rgb(0x3b3d40),GROUND),[](float u,float v){return V(mix(-9.f,9.f,u),0,mix(-1.5f,QUAY,v));});
  for(int i=-14;i<14;i++)s.box(V(i*.7f+.35f,-.005f,QUAY-.22f),V(.68f,.02f,.42f),Ink(rgb(0x55575a),EDGE));
  s.quad(V(-12,0,QUAY),V(12,0,QUAY),V(12,SEA,QUAY),V(-12,SEA,QUAY),Ink(rgb(0x202326),WALL));
  s.patch(4,4,Ink(rgb(0x0b0e12),WATER),[](float u,float v){return V(mix(-400.f,400.f,u),SEA,mix(QUAY,700.f,v));});
  // a bollard on the edge
  s.lathe(Basis{V(1.25f,0,QUAY-.32f)},Ink(rgb(0x1d1f22),IRON),{{0,.16f},{.05f,.15f},{.28f,.11f},{.34f,.16f},{.4f,.16f},{.43f,.1f},{.44f,0}},28);
}

// ---------------- puddle and ripples ----------------
float puddle(float x,float z){
  float e=sq((x+.25f)/1.75f)+sq((z-3.35f)/1.2f);
  e+=.22f*fbm(x*1.6f,z*1.6f,3)+.08f*noise(x*7,z*7);
  e-=.25f*expf(-sq((x-.5f)/.35f)-sq((z-2.75f)/.25f));   // reach under the stopping feet
  return 1-ease(.78f,.98f,e);
}
void rings(float x,float z,float t,float&dx,float&dz){
  // the step into the puddle: a strong ring train, and a smaller one from the other foot
  for(auto [t0,cx,cz,amp]:{std::tuple{SPLASH,.47f,2.8f,1.f},std::tuple{L2,.73f,2.82f,.4f}}){
    float a=t-t0;if(a<0)continue;
    float tx=x-cx,tz=z-cz,r=sqrtf(tx*tx+tz*tz)+1e-4f;
    float front=.05f+.85f*a-.12f*a*a*(a<3.5f);
    float d=r-front;if(d>.05f||d<-.9f)continue;
    float env=amp*expf(-a*.6f)*ease(0,.05f,a)*expf(-sq((d+.1f+.08f*a)/(.12f+.08f*a)));
    float k=55.f/(1+.5f*a);
    float slope=.08f*env*sinf(k*d)/(1+1.2f*r);
    dx+=tx/r*slope;dz+=tz/r*slope;
  }
  // rain: drops land on a jittered grid, each throws one small ring
  for(int k=0;k<2;k++){
    float sc=k?3.1f:2.2f,fx=x*sc+1.7f*k,fz=z*sc+.4f*k;
    int cx=floorf(fx),cz=floorf(fz);
    float u=fx-cx-.5f+.3f*(randf(cx,cz+118)-.5f),v=fz-cz-.5f+.3f*(randf(cx+162,cz)-.5f);
    float ph=fract(.9f*t+randf(cx-712,cz+381));
    if(ph>.8f)continue;
    float l=sqrtf(u*u+v*v)+1e-6f,f=l-.45f*ph;
    if(f>.08f||f<-.13f)continue;
    float s=.012f*(1-ease(.1f,.8f,ph))*ease(0,.04f,ph)*expf(-sq((f+.02f)*16))*sinf(f*95)/l;
    dx+=s*u;dz+=s*v;
  }
}

// ---------------- light, fog, sky ----------------
float fogT(float d){return expf(-(.026f*d+.14f*max(0.f,d-50.f)));}
V fogC(V v,V eye){
  V toL=unit(LAMP-eye);float c=sat(dot(v,toL));
  V base=V(.02f,.024f,.031f)+V(.006f,.008f,.012f)*sat(v.y*3+.3f);
  return base+V(1.f,.6f,.3f)*(.05f*powf(c,2.f)+.06f*powf(c,16.f));
}
V lampAt(V p,V n,float sh){
  V d=LAMP-p;float d2=len2(d);V l=d/sqrtf(d2);
  return LAMPC*(sat(dot(n,l))*sh/d2);
}

// ---------------- depth of field ----------------
void dof(Lens&l,float focus,float K,float maxR){
  int w=l.w,h=l.h;vector<float> coc(w*h);
  for(int i=0;i<w*h;i++)coc[i]=min(maxR,K*abs(1-focus/l.depth[i]));
  const int T=160;vector<V> taps(T);for(int k=0;k<T;k++)taps[k]=xy(k*2.39996f)*sqrtf((k+.5f)/T);
  Frame out(w,h);
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
    int j=y*w+x;float rc=coc[j],dc=l.depth[j];
    V sum=l.f.pix[j]/max(1.f,sq(rc));float wt=1/max(1.f,sq(rc));
    float rot=randf(x,y)*tau,cs=cosf(rot),sn=sinf(rot);
    for(int k=1;k<T;k++){
      float ox=(taps[k].x*cs-taps[k].y*sn)*maxR,oy=(taps[k].x*sn+taps[k].y*cs)*maxR;
      int a=x+int(lrintf(ox)),b=y+int(lrintf(oy));if(a<0||b<0||a>=w||b>=h)continue;
      int i=b*w+a;float r=coc[i];if(l.depth[i]>dc+.05f)r=min(r,rc);
      float dist=sqrtf(ox*ox+oy*oy);if(dist>r+.5f)continue;
      float g=sat(r+.5f-dist)/max(1.f,sq(r));sum+=l.f.pix[i]*g;wt+=g;
    }
    out.pix[j]=sum/wt;
  }
  l.f.pix.swap(out.pix);
}
void addGlows(Lens&l,bool mirror){
  for(auto g:glows){
    V p=g.p;if(mirror)p.y=-p.y;
    V q=l.cam.screen(p,l.w,l.h);if(q.z<.2f)continue;
    float T=fogT(len(p-l.cam.b.p));
    float R=l.w*(.006f+.03f*(1-T));
    V c=g.c*(.004f*T)+g.c*(.004f*(1-T)*T);
    int r=int(R*4);
    for(int y=max(0,int(q.y)-r);y<min(l.h,int(q.y)+r);y++)for(int x=max(0,int(q.x)-r);x<min(l.w,int(q.x)+r);x++){
      float d=sqrtf(sq(x-q.x)+sq(y-q.y));
      // in the mirror pass, hide glows behind near geometry (legs, shoes)
      if(l.depth[y*l.w+x]<len(p-l.cam.b.p)*.5f&&d>2)continue;
      l.f.at(x,y)+=c*(expf(-d/R)+.6f*expf(-d/(R*.18f)));
    }
  }
}

// ---------------- rain ----------------
void rain(Lens&l,float t){
  for(int k=0;k<5200;k++){
    float z=mix(.35f,14.f,sq(randf(k*3+1))),x=(randf(k*3+2)-.5f)*2.2f*z*.5f;
    float v=7.5f+2.f*randf(k*5);
    float y=fract(randf(k*7)-t*v/4.f)*4.f-.4f;
    V p(x+eyePos(t).x,y,z+eyePos(t).z),e=p+V(-.25f,-v,0)*(.5f/24);
    V a=l.cam.screen(p,l.w,l.h),b=l.cam.screen(e,l.w,l.h);
    if(a.z<.3f)continue;
    V d=LAMP-p;float I=1.f/(len2(d)+1.f);
    V c=LAMPC*(.006f*I)+V(.004f,.005f,.007f);
    c*=fogT(len(p-eyePos(t)))*(.6f+.8f*randf(k));
    int n=int(max(abs(a.x-b.x),abs(a.y-b.y)))+1;
    for(int i=0;i<n;i++){
      float f=(i+.5f)/n;float px=mix(a.x,b.x,f),py=mix(a.y,b.y,f);
      int ix=int(px),iy=int(py);if(ix<0||iy<0||ix>=l.w||iy>=l.h)continue;
      if(l.depth[iy*l.w+ix]<len(p-eyePos(t)))continue;
      l.f.at(ix,iy)+=c*(1-sq(2*f-1));
    }
  }
}

// ---------------- one frame ----------------
void frame(int f,int w,int h){
  float t=f/float(FPS);
  glows.clear();
  Press s;quay(s);V eye=eyePos(t);ferry(s,t,eye);legs(s,t);splash(s,t);
  V aim=eye+V(-.06f,-.07f,4.f);
  // the mirrored world for the puddle: everything above the quay, reflected in it
  Press m;
  for(auto F:s.tris){
    if(F.ink.mat==GROUND||F.ink.mat==EDGE||F.ink.mat==WALL||F.ink.mat==WATER)continue;
    if(max({F.p.y,F.q.y,F.r.y})<.001f)continue;
    auto fl=[](V v){return V(v.x,-v.y,v.z);};
    m.tris.push_back({fl(F.p),fl(F.r),fl(F.q),fl(F.n),fl(F.k),fl(F.l),F.ink,F.smooth});
  }
  V sunTarget(.6f,0,2.6f);V sun=unit(LAMP-sunTarget);
  Frame M(w,h);
  auto shade=[&](Sample a,bool mir)->V{
    V p=a.p,n=a.n,e=a.eye,r=a.ref;
    if(mir){p.y=-p.y;n.y=-n.y;e.y=-e.y;r.y=-r.y;}
    float T=fogT(a.d);V fog=fogC(-e,eye);
    if(a.m==EMIT)return a.base*T+fog*(1-T);
    float sh=a.sh,occ=1-.6f*a.ao;
    V amb=V(.012f,.015f,.02f)*(.6f+.4f*n.y)*occ;
    V c=a.base,col;
    if(a.m==LEATHER||a.m==SOLE){
      V L=unit(LAMP-p);V hv=unit(L+e);float d2=len2(LAMP-p);
      col=c*(lampAt(p,n,sh)+amb*3.f)+LAMPC*(.25f*powf(sat(dot(n,hv)),a.m==LEATHER?60.f:20.f)*sh/d2);
      col+=V(.03f,.035f,.045f)*powf(1-a.nv,4.f)*(a.m==LEATHER?1.f:.3f);   // wet rim from the sky
    }else if(a.m==CLOTH){
      float wet=ease(.25f,.08f,p.y);   // hems darkened by spray
      col=c*(1-.35f*wet)*(lampAt(p,n,sh)*.9f+amb*2.5f);
      col+=LAMPC*.0035f*powf(1-a.nv,3.f)*sh/len2(LAMP-p)*8.f;
    }else if(a.m==DROP){
      V L=unit(LAMP-p);col=LAMPC*(.02f+.5f*powf(sat(dot(r,L)),30.f))/len2(LAMP-p)+V(.012f,.014f,.018f);
    }else if(a.m==CABIN){
      col=c*(.035f+.4f*lampAt(p,n,sh).x);    // lit by its own deck lights
    }else if(a.m==IRON||a.m==HULL){
      V L=unit(LAMP-p);V hv=unit(L+e);
      col=c*(lampAt(p,n,sh)+amb*2.f)+LAMPC*(.08f*powf(sat(dot(n,hv)),40.f)*sh/len2(LAMP-p));
    }else col=c*(lampAt(p,n,sh)+amb);
    return col*T+fog*(1-T);
  };
  {
    Lens lm(w,h,2);
    lm.view(eye,aim,3.6f);
    lm.light(V(sun.x,-sun.y,sun.z),V(sunTarget.x,0,sunTarget.z),6.f,2400,.004f);
    lm.shoot(m,[&](Sample a){return shade(a,true);},[&](V v){return fogC(V(v.x,-v.y,v.z),eye);},.12f);
    addGlows(lm,true);
    M=lm.f;
  }
  Lens l(w,h,2);
  l.view(eye,aim,3.6f);
  l.light(sun,sunTarget,6.f,2400,.004f);
  auto main=[&](Sample a)->V{
    if(a.m!=GROUND&&a.m!=EDGE&&a.m!=WATER&&a.m!=WALL)return shade(a,false);
    V p=a.p;float T=fogT(a.d);V fog=fogC(-a.eye,eye);
    if(a.m==WATER||a.m==WALL)return (a.m==WALL?V(.01f):V(.006f,.008f,.011f))*T+fog*(1-T);
    // stone slabs, joints, grit
    float jx=p.x/.62f+.5f*floorf(p.z/.41f),jz=p.z/.41f;
    float joint=a.m==EDGE?0:max(1-ease(0,.035f,min(fract(jx),1-fract(jx))*.62f/.62f),1-ease(0,.05f,min(fract(jz),1-fract(jz))));
    float grit=randf(int(floorf(p.x*140)),int(floorf(p.z*140))),grain=noise(p.x*40,p.z*40);
    float slab=.85f+.3f*randf(int(floorf(jx)),int(floorf(jz)));
    V base=a.base*slab*(.75f+.25f*grain+.2f*grit)*(1-.55f*joint);
    float pool=a.m==EDGE?0:max(puddle(p.x,p.z),.6f*joint);
    // water slope: grit and stone relief outside the pool, ripples within
    float dx=(grain*.012f+(grit-.5f)*.02f)*(1-pool),dz=(noise(p.x*23+5,p.z*31)*.014f+(grit-.5f)*.03f)*(1-pool);
    float rdx=0,rdz=0;rings(p.x,p.z,t,rdx,rdz);dx+=rdx*pool;dz+=rdz*pool;
    V q=l.cam.screen(p,w,h);
    float mx=q.x+dx*w*1.6f,my=q.y-dz*w*1.4f;
    float rough=mix(.06f,.002f,pool);
    // wet stone smears each reflection into a column reaching toward the camera
    V spec=M.bilerp(mx,my)*.3f;
    for(int k=1;k<=10;k++){float u=k/10.f;spec+=M.bilerp(mx+(k%2?1:-1)*rough*w*.04f,my-u*u*rough*h*2.2f)*(.07f*(1.15f-u*.3f));}
    float F=.02f+.98f*powf(1-sat(a.nv),5.f);
    F*=mix(.35f+.25f*grit,1.f,pool);
    V diff=base*(lampAt(p,Y,a.sh)+V(.01f,.012f,.016f))*(1-.6f*pool)*(1-.5f*a.ao);
    // the lamp's own streak on the wet stone
    V L=unit(LAMP-p);V R=reflect(-a.eye,unit(V(-dx*4,1,-dz*4)));
    V glint=LAMPC*(.02f*powf(sat(dot(R,L)),mix(30.f,400.f,pool)))*a.sh/len2(LAMP-p);
    return (diff+spec*F+glint)*T+fog*(1-T);
  };
  l.shoot(s,main,[&](V v){return fogC(v,eye);},.1f);
  addGlows(l,false);
  float focus=len(V(.6f,.15f,2.65f)-eye);
  dof(l,focus,5.5f*w/1920,11.f*w/1920);
  rain(l,t);
  l.f.halo(.18f,.6f,.008f);
  l.f.halo(.1f,.3f,.035f);
  float fade=(1-ease(FADE0,DUR,t))*ease(0,.5f,t);
  for(auto&c:l.f.pix){float L=lum(c);c=mix(V(L),c,.9f)*V(.97f,1.f,1.06f);}
  l.print(.55f,.012f,.8f,2.2f*fade);
}

int main(int argc,char**argv){
  if(argc>1&&std::string(argv[1])=="events"){
    // cue list for the sound program: steps, splash, horns, turn
    printf("%.3f,horn_long\n",DEPART_HORN);
    for(float s:{1.45f,1.85f,2.3f})printf("%.3f,step_far\n",s);
    for(float s:{R1,L1})printf("%.3f,step\n",s);
    printf("%.3f,splash\n%.3f,step_small\n",SPLASH,L2);
    printf("%.3f,scuff\n%.3f,horn\n%.3f,horn\n%.3f,scuff_back\n%.3f,toe\n",AWAY0+.1f,HORN1,HORN2,BACK0+.1f,TOE0);
    printf("%.3f,turn0\n%.3f,turn1\n",TURN0,TURN1);
    for(int f=0;f<=END;f++){float t=f/float(FPS);Ship sh=ship(t);printf("%.3f,ship,%.2f,%.3f\n",t,len(sh.p-eyePos(t)),sh.p.x);}
    return 0;
  }
  int W=atoi(argv[1]),H=atoi(argv[2]),first=atoi(argv[3]),count=atoi(argv[4]);
  for(int f=first;f<first+count;f++)frame(f,W,H);
}
