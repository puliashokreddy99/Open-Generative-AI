// Golden Hour Pup. A golden retriever puppy sits in a meadow at sunset, back-lit, head tilted toward the camera.
// One still image: the body is built from overlapping ellipsoids covered in strand fur (thin ribbons that
// face the camera), the meadow from grass blades, and the depth of field is a scatter-as-gather pass.
// Usage: dog W H > image.rgb   (raw RGB24)
#include "bench.hpp"

enum Mat{GROUND,GRASS,DRY,FUR,STRAND,EYE,RIM,NOSE,TONGUE,MOUTH,TREE,MOTE,PAD};

// ---------------- scene constants ----------------
const V EYEPOS(.47f,.27f,1.26f);
const V SUNDIR=unit(V(-.93f,.27f,-.26f));
const V SUNCOL=V(1.f,.66f,.36f)*3.1f;
std::array<V,2> eyeC;V gaze;float eyeR=.0098f;

uint32_t seed=1;
float rnd(){seed=hashInt(seed+0x9e3779b9u);return (seed>>8)*(1.f/16777216.f);}
V rndDir(){float z=rnd()*2-1,a=rnd()*tau,r=sqrtf(1-z*z);return V(r*cosf(a),z,r*sinf(a));}

// ---------------- fur ----------------
struct Ell{V p,a,b,c;};            // centre and three orthogonal semi-axes (b is the pole)
struct Coat{V col;float len,width,density,flow,lift;V dir;float tipLight=1.15f;};
inline Ell ell(const Basis&B,V p,V r){return {B.at(p),B.x*r.x,B.y*r.y,B.z*r.z};}

void strand(Press&s,V root,V n,V dir,float L,float w,V col,V tipCol){
  V mid=root+dir*(L*.5f);
  V d2=unit(dir+V(0,-.35f,0));
  V tip=mid+d2*(L*.5f);
  V e=unit(EYEPOS-mid);
  V side=cross(dir,e);float sl=len(side);if(sl<1e-4f)return;side=side*(w/sl);
  V side2=side*.55f;
  s.squad(root-side,root+side,mid+side2,mid-side2,n,n,n,n,Ink(col,STRAND));
  s.stri(mid-side2,mid+side2,tip,n,n,n,Ink(tipCol,STRAND));
}
void furry(Press&s,Ell e,Coat c,bool body=true,int seg=28,int rings=18){
  if(body)s.oval(e.p,e.a,e.b,e.c,Ink(c.col,FUR),seg,rings);
  float A=len(e.a),B=len(e.b),C=len(e.c);
  float area=4*pi*powf((powf(A*B,1.6f)+powf(A*C,1.6f)+powf(B*C,1.6f))/3,1/1.6f);
  int N=int(area*c.density);
  V ua=e.a/A,ub=e.b/B,uc=e.c/C;
  for(int i=0;i<N;i++){
    float z=rnd()*2-1,t=rnd()*tau,r=sqrtf(1-z*z);
    float cx=r*cosf(t),cz=r*sinf(t);
    V p=e.p+e.a*cx+e.b*z+e.c*cz;
    V n=unit(ua*(cx/A)+ub*(z/B)+uc*(cz/C));
    V toEye=unit(EYEPOS-p);float vd=dot(n,toEye);
    if(vd<-.3f)continue;
    if(vd>.5f&&rnd()>.28f)continue;
    V d=unit(n*c.lift*.8f+c.dir*c.flow+rndDir()*.16f);
    float k=dot(d,n);if(k<.2f)d=unit(d+n*(.2f-k)*1.4f);
    float L=c.len*(.55f+.7f*rnd());
    float tone=.82f+.3f*rnd();
    strand(s,p-n*.0015f,n,d,L,c.width*(.7f+.6f*rnd()),c.col*tone,c.col*tone*c.tipLight);
  }
}

// ---------------- the puppy ----------------
const V GOLD=rgb(0xc98a45),CREAM=rgb(0xe6bf86),DEEP=rgb(0xa8692e),EAR=rgb(0xb06f33);
Basis dogB,headB;
void puppy(Press&s){
  dogB=Basis{V(0,0,0)}.yaw(.79f);
  const Basis&D=dogB;
  V back=D.dir(V(0,-.25f,-1)),down=-Y;
  Coat body{GOLD,.034f,.00042f,90000,.9f,.55f,unit(back+down*1.4f)};
  Coat fluff{mix(GOLD,CREAM,.6f),.044f,.00042f,90000,.8f,.6f,unit(down*1.6f+back*.3f)};
  Coat leg{GOLD,.016f,.00038f,90000,1.f,.45f,down};
  // haunches, thighs, torso, chest, bib, neck
  furry(s,ell(D,V(0,.105f,-.1f),V(.118f,.1f,.11f)),body);
  for(int k:{-1,1}){
    Basis t=D.shift(V(k*.088f,.085f,-.04f)).pitch(-.25f);
    furry(s,ell(t,V(),V(.048f,.072f,.105f)),body);
  }
  {Basis t=D.shift(V(0,.19f,-.03f)).pitch(-.38f);furry(s,ell(t,V(),V(.1f,.125f,.088f)),body);}
  {Basis t=D.shift(V(0,.255f,.04f)).pitch(-.3f);furry(s,ell(t,V(),V(.086f,.09f,.075f)),body);}
  {Basis t=D.shift(V(0,.225f,.088f)).pitch(-.15f);furry(s,ell(t,V(),V(.072f,.085f,.045f)),fluff);}
  {Basis t=D.shift(V(0,.315f,.065f)).pitch(-.45f);furry(s,ell(t,V(),V(.066f,.07f,.064f)),body);}
  // front legs and paws
  for(int k:{-1,1}){
    Basis u=D.shift(V(k*.052f,.165f,.098f)).pitch(.12f);
    furry(s,ell(u,V(),V(.03f,.072f,.036f)),leg);
    Basis lo=D.shift(V(k*.054f,.075f,.118f)).pitch(.05f);
    furry(s,ell(lo,V(),V(.025f,.06f,.027f)),leg);
    Basis pw=D.shift(V(k*.055f,.021f,.142f));
    furry(s,ell(pw,V(),V(.031f,.021f,.042f)),Coat{mix(GOLD,CREAM,.22f),.009f,.00036f,90000,.6f,.6f,D.z});
    // hind paws, poking forward from under the thighs
    Basis hp=D.shift(V(k*.112f,.019f,.03f)).yaw(k*.12f);
    furry(s,ell(hp,V(),V(.028f,.019f,.05f)),Coat{mix(GOLD,CREAM,.2f),.009f,.00036f,90000,.6f,.6f,D.z});
  }
  // tail: a plume that curls round the hind leg on the camera side, lying in the grass
  V tp[]={D.at(.02f,.05f,-.19f),D.at(-.1f,.04f,-.2f),D.at(-.17f,.03f,-.1f),D.at(-.19f,.025f,.02f)};
  for(int i=0;i<12;i++){
    float t=i/11.f;V p=bez(tp[0],tp[1],tp[2],tp[3],t),q=bez(tp[0],tp[1],tp[2],tp[3],min(1.f,t+.05f));
    V ax=unit(q-p+V(0,1e-4f,0));V sd=unit(cross(Y,ax));V up=cross(ax,sd);
    float r=.03f*(1-.55f*t);
    Ell e{p,sd*r,ax*(r*1.6f),up*r};
    furry(s,e,Coat{mix(GOLD,CREAM,.4f*t),.05f,.0004f,70000,1.f,.6f,unit(ax*.6f+down*.5f)});
  }
  // ---------------- head ----------------
  headB=D.shift(V(0,.405f,.105f)).yaw(-.4f).roll(.19f).pitch(.06f);
  const Basis&H=headB;
  V hback=H.dir(V(0,-.3f,-1));
  Coat skull{GOLD,.02f,.0004f,110000,.9f,.5f,unit(hback)};
  Coat cheek{GOLD,.03f,.0004f,100000,.9f,.5f,unit(hback+down)};
  Coat face{mix(GOLD,CREAM,.35f),.006f,.00034f,120000,.9f,.45f,unit(hback)};
  furry(s,ell(H,V(0,.005f,-.005f),V(.078f,.073f,.08f)),skull);
  for(int k:{-1,1}){
    furry(s,ell(H.roll(k*.3f),V(k*.045f,-.03f,.03f),V(.04f,.04f,.045f)),cheek);   // cheeks
    furry(s,ell(H,V(k*.032f,.034f,.056f),V(.02f,.009f,.016f)),skull);             // brows
  }
  // muzzle, chops, lower jaw (mouth a little open), tongue. Tilt the axes only, never the positions.
  auto tilt=[&](V at,float a,V r){Basis t=H.pitch(a);return Ell{H.at(at),t.x*r.x,t.y*r.y,t.z*r.z};};
  furry(s,ell(H,V(0,-.004f,.068f),V(.036f,.034f,.04f)),face);                    // the stop
  furry(s,tilt(V(0,-.028f,.09f),-.12f,V(.035f,.029f,.052f)),face);
  for(int k:{-1,1})furry(s,tilt(V(k*.0145f,-.05f,.11f),-.1f,V(.019f,.016f,.025f)),Coat{mix(GOLD,CREAM,.3f),.006f,.00034f,120000,.9f,.45f,unit(down+hback*.3f)});
  {Ell m=tilt(V(0,-.064f,.1f),.2f,V(.017f,.0085f,.026f));s.oval(m.p,m.a,m.b,m.c,Ink(rgb(0x2a0c0c),MOUTH),24,12);}
  furry(s,tilt(V(0,-.075f,.088f),.25f,V(.022f,.012f,.032f)),Coat{mix(GOLD,CREAM,.4f),.008f,.00034f,110000,.9f,.45f,down});
  {Ell t=tilt(V(0,-.071f,.121f),.62f,V(.0155f,.0042f,.024f));s.oval(t.p,t.a,t.b,t.c,Ink(rgb(0xd9636a),TONGUE),24,12);}
  // nose
  {Ell n=tilt(V(0,-.011f,.14f),-.15f,V(.016f,.0115f,.011f));s.oval(n.p,n.a,n.b,n.c,Ink(rgb(0x171314),NOSE),28,14);}
  // eyes: dark rim then a glossy eyeball
  for(int k:{-1,1}){
    V c=H.at(k*.037f,.017f,.066f);
    s.oval(c-H.z*.002f,H.x*.0128f,H.y*.0112f,H.z*.01f,Ink(rgb(0x120c0a),RIM),24,12);
    V ec=c+H.z*.0006f;eyeC[(k+1)/2]=ec;
    s.ball(ec,V(eyeR),Ink(rgb(0x2b170c),EYE),28,16);
  }
  gaze=unit(EYEPOS-(eyeC[0]+eyeC[1])*.5f);
  // ears: long flat drops hanging beside the head, slightly flared
  for(int k:{-1,1}){
    Basis e=H.shift(V(k*.072f,.005f,-.012f)).roll(k*.22f).yaw(k*.25f);
    Ell ear{e.at(0,-.035f,0),e.x*.014f,e.y*.062f,e.z*.038f};
    furry(s,ear,Coat{EAR,.026f,.0004f,110000,1.f,.4f,down,1.3f});
  }
}

// ---------------- the meadow ----------------
Camera CAM;int CW,CH;
bool inView(V p,float m){V q=CAM.screen(p,CW,CH);return q.z>.05f&&q.x>-m*CW&&q.x<(1+m)*CW&&q.y>-m*CH&&q.y<(1+m)*CH;}
void meadow(Press&s){
  s.patch(80,80,Ink(rgb(0x5c6c27),GROUND),[](float u,float v){
    float x=mix(-60.f,60.f,u),z=mix(-80.f,4.f,v);return V(x,.0f,z);
  });
  seed=777;
  for(int i=0;i<1400000;i++){
    float x=mix(-6.f,3.f,rnd()),z=mix(-9.f,1.2f,rnd());
    V p(x,0,z);V to=p-EYEPOS;to.y=0;
    if(!inView(p,.04f)&&!inView(p+Y*.14f,.04f))continue;           // only blades inside the view
    float dd=len(to);
    if(rnd()>1.3f/sq(max(1.f,dd)))continue;
    // a clearing round the puppy so it sits low in the grass, not buried
    V q=dogB.inv(p);float clear=sq(q.x/.2f)+sq((q.z+.03f)/.22f);
    float hmax=clear<1?.035f:.13f*(.6f+.4f*noise(x*2,z*2));
    float h=hmax*(.35f+.75f*rnd());
    bool dry=rnd()<.18f;
    V col=dry?mix(rgb(0xc6a35c),rgb(0x9c7d3e),rnd()):mix(rgb(0x6f8a2a),rgb(0x3f5b1c),rnd());
    col*=.85f+.3f*noise(x*.9f,z*.9f);
    float a=rnd()*tau;V lean=V(cosf(a),0,sinf(a))*(.15f+.45f*rnd());
    V e=unit(EYEPOS-p);V side=unit(cross(Y,e));side=rotate(side,Y,(rnd()-.5f)*1.2f);
    float w=.0028f*(.7f+.6f*rnd());
    V base=p,prev=base;V pw=side*w;
    for(int k=1;k<=3;k++){
      float t=k/3.f;V pt=base+Y*(h*t)+lean*(h*t*t);
      V cw=side*(w*(1-t*.92f));
      V n=unit(cross(pt-prev,side));if(dot(n,e)<0)n=-n;n=unit(n+Y*.6f);
      if(k<3)s.squad(prev-pw,prev+pw,pt+cw,pt-cw,n,n,n,n,Ink(col,dry?DRY:GRASS));
      else s.stri(prev-pw,prev+pw,pt,n,n,n,Ink(col,dry?DRY:GRASS));
      prev=pt;pw=cw;
    }
  }
  // a tree line far behind, and a few floating seeds in the light
  seed=31;
  for(int i=0;i<70;i++){
    float x=mix(-55.f,30.f,rnd()),z=-40-14*rnd(),r=2.5f+2.5f*rnd();
    s.oval(V(x,r*.55f+1.5f*rnd(),z),X*r,Y*r*(1.1f+.4f*rnd()),Z*r,Ink(rgb(0x26331a),TREE),14,8);
  }
  for(int i=0;i<60;i++){
    V p=V(mix(-2.5f,1.2f,rnd()),mix(.05f,1.f,rnd()),mix(-6.f,-.4f,rnd()));
    s.ball(p,V(.004f+.004f*rnd()),Ink(V(1),MOTE),8,5);
  }
}

// ---------------- depth of field: scatter-as-gather ----------------
void dof(Lens&l,float focus,float K,float maxR){
  int w=l.w,h=l.h;
  vector<float> coc(w*h);
  for(int i=0;i<w*h;i++){float d=l.depth[i];coc[i]=min(maxR,K*abs(1-focus/d));}
  const int T=420;vector<V> taps(T);
  for(int k=0;k<T;k++)taps[k]=xy(k*2.39996f)*sqrtf((k+.5f)/T);
  Frame out(w,h);
  #pragma omp parallel for schedule(dynamic,8)
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
    int j=y*w+x;float rc=coc[j],dc=l.depth[j];
    float R=maxR;  // gather from the whole possible circle
    V sum=l.f.pix[j]/max(1.f,sq(rc));float wt=1/max(1.f,sq(rc));
    float rot=randf(x,y)*tau;float cs=cosf(rot),sn=sinf(rot);
    for(int k=1;k<T;k++){
      float ox=(taps[k].x*cs-taps[k].y*sn)*R,oy=(taps[k].x*sn+taps[k].y*cs)*R;
      int a=x+int(lrintf(ox)),b=y+int(lrintf(oy));
      if(a<0||b<0||a>=w||b>=h)continue;
      int i=b*w+a;float r=coc[i];
      if(l.depth[i]>dc+.02f)r=min(r,rc);   // what is behind cannot spill over what is in front
      float dist=sqrtf(ox*ox+oy*oy);
      if(dist>r+.5f)continue;
      float g=sat(r+.5f-dist)/max(1.f,sq(r));
      sum+=l.f.pix[i]*g;wt+=g;
    }
    out.pix[j]=sum/wt;
  }
  l.f.pix.swap(out.pix);
}

// ---------------- render ----------------
V sky(V v){
  float s=sat(dot(v,SUNDIR));
  V top=V(.3f,.45f,.75f),hor=V(1.f,.74f,.46f);
  V c=mix(hor,top,powf(sat(v.y*1.6f),.7f));
  c+=V(1.f,.7f,.38f)*(.5f*powf(s,6.f)+1.6f*powf(s,60.f))+V(1.f,.9f,.7f)*20*powf(s,3000.f);
  return c;
}
int main(int argc,char**argv){
  int W=argc>2?atoi(argv[1]):1200,Hh=argc>2?atoi(argv[2]):800;
  Lens l(W,Hh,2);
  Press s;
  dogB=Basis{V(0,0,0)}.yaw(.79f);
  V aim=dogB.at(0,.27f,.04f)+V(-.13f,0,.05f);
  l.view(EYEPOS,aim,.98f);CAM=l.cam;CW=W;CH=Hh;
  seed=1;puppy(s);meadow(s);
  fprintf(stderr,"%zu triangles\n",s.tris.size());
  l.light(SUNDIR,V(0,.2f,0),2.6f,4096,.004f);
  float focus=len(EYEPOS-(eyeC[0]+eyeC[1])*.5f);
  V eyeMid=(eyeC[0]+eyeC[1])*.5f;
  auto amb=[&](V n){
    V skyc=V(.42f,.52f,.72f)*.62f,ground=V(.36f,.34f,.16f)*.45f;
    return mix(ground,skyc,.5f+.5f*n.y);
  };
  V fillDir=unit(EYEPOS-V(0,.3f,0)+V(.3f,.9f,0));   // soft open-sky light from behind the camera
  auto shader=[&](Sample a)->V{
    V n=a.n,p=a.p,c=a.base,e=a.eye;
    float sh=a.sh,occ=1-.55f*a.ao;
    float back=sat(dot(-e,SUNDIR));
    V col;
    if(a.m==FUR||a.m==STRAND){
      bool st=a.m==STRAND;
      float wrap=sat((a.nl+.35f)/1.35f);
      float g=.88f+.24f*noise3(p*180.f)+.1f*noise3(p*600.f);
      V base=c*g*(.9f+.16f*sat(-n.y+.3f));
      V key=SUNCOL*wrap*sh;
      V fill=amb(n)*occ+V(1.f,.93f,.82f)*.6f*sat(dot(n,fillDir))*occ;
      col=base*(key+fill);
      // light passing through back-lit hair: strongest at silhouettes and in loose strands
      float rim=st?.55f+.45f*sq(1-a.nv):powf(1-a.nv,3.f);
      col+=base*SUNCOL*V(1.f,.85f,.62f)*(rim*(.25f+.75f*back*back)*sh*(st?.62f:.4f));
      // sheen
      V hv=unit(SUNDIR+e);col+=SUNCOL*.05f*powf(sat(dot(n,hv)),20.f)*sh;
    }else if(a.m==EYE){
      int k=len2(p-eyeC[0])<len2(p-eyeC[1])?0:1;
      V d=unit(p-eyeC[k]);float ca=dot(d,gaze);
      V iris=mix(rgb(0x8a4f22),rgb(0x3a1d0c),ease(.78f,.95f,ca));
      col=ca>.965f?V(.012f):ca<.62f?V(.05f,.035f,.03f):iris*(.16f+.14f*noise3(p*4000.f));
      col*=occ;
      V r=a.ref;float fres=.04f+.96f*powf(1-sat(a.nv),5);
      V env=mix(V(.05f,.05f,.04f),V(.6f,.62f,.7f),sat(r.y*1.5f+.2f));
      col+=env*fres*.6f+env*.05f;
      col+=V(1.f,.95f,.9f)*2.2f*powf(sat(dot(r,fillDir)),300.f);
      col+=SUNCOL*.3f*powf(sat(dot(r,SUNDIR)),400.f)*sh;
    }else if(a.m==NOSE){
      float bump=noise3(p*1800.f);
      col=c*(1+.4f*bump)*(SUNCOL*sat(a.nl)*sh*.3f+amb(n)+V(.4f)*sat(dot(n,fillDir)));
      V r=a.ref;
      col+=V(.7f,.72f,.8f)*.35f*powf(sat(dot(r,fillDir)),30.f)*(.7f+.3f*bump);
      col+=V(.9f)*.5f*powf(sat(dot(r,fillDir)),200.f);
      col+=SUNCOL*.2f*powf(sat(dot(r,SUNDIR)),60.f)*sh;
    }else if(a.m==TONGUE){
      col=c*(SUNCOL*sat(a.nl)*sh*.6f+amb(n)+V(.9f,.85f,.8f)*.5f*sat(dot(n,fillDir)))*occ;
      col+=V(.8f)*.3f*powf(sat(dot(a.ref,fillDir)),60.f);
    }else if(a.m==MOUTH||a.m==RIM){
      col=c*(amb(n)+V(.3f)*sat(dot(n,fillDir)))*occ+V(.5f)*.15f*powf(sat(dot(a.ref,fillDir)),40.f);
    }else if(a.m==GRASS||a.m==DRY){
      float tr=back*back;
      col=c*(SUNCOL*(sat(a.nl)*.6f+.25f)*sh*.55f+amb(n)*occ);
      col+=c*V(1.f,.95f,.5f)*SUNCOL*.55f*tr*sh*(a.m==DRY?.7f:1.f);
    }else if(a.m==GROUND){
      float g=.7f+.3f*noise(p.x*3,p.z*3)+.15f*noise(p.x*20,p.z*20);
      col=c*g*(SUNCOL*sat(a.nl)*sh*.35f+amb(n)*occ*.8f+SUNCOL*V(1,.95f,.5f)*.3f*back*back*sh);
    }else if(a.m==TREE){
      float hzT=.2f+.2f*ease(38,56,a.d);
      float holes=noise3(p*1.6f)+.5f*noise3(p*4.1f);
      col=c*(amb(n)*.7f+SUNCOL*.12f*sat(a.nl));
      col=mix(col,V(1.f,.74f,.46f)*.8f,hzT);
      if(holes>.74f)col=sky(unit(p-EYEPOS))*.95f;          // sky through gaps in the leaves
    }else if(a.m==MOTE){
      col=V(1.f,.8f,.5f)*(1.2f+2.5f*back);
    }else col=c;
    // aerial haze, warm toward the sun
    float hz=1-expf(-a.d/90);
    V haze=mix(V(.95f,.8f,.62f),V(1.2f,.85f,.55f),powf(back,4.f));
    return a.m==TREE?col:mix(col,haze,hz*.6f);
  };
  l.shoot(s,shader,sky,.22f);
  dof(l,focus,30.f*W/2400,40.f*W/2400);
  // veil of sun flare from the left
  V sp=l.cam.screen(EYEPOS+SUNDIR*100,W,Hh);
  for(int y=0;y<Hh;y++)for(int x=0;x<W;x++){
    float d=sqrtf(sq(x-sp.x)+sq(y-sp.y))/W;
    l.f.at(x,y)+=V(1.f,.62f,.3f)*(.22f*expf(-d*2.2f)+.15f*expf(-d*7));
  }
  l.f.halo(.22f,.8f,.01f);
  l.f.halo(.08f,.55f,.05f);
  // gentle golden grade
  for(auto&c:l.f.pix){float L=lum(c);c=mix(V(L),c,1.08f)*V(1.03f,1.f,.93f);}
  l.print(.5f,.008f,.82f,1.05f);
}
