// Arjun (ARJUN_027) portrait, three-quarter front, chest up, sketchbook in hand.
// Reuses the figure, face and props built to the spec for "The Sketchbook" film.
// Usage: portrait MODE W H > frame.rgb   (RGB24 on stdout)
//   lit styles:   anime cinema noir neon clay bronze marble
//   layers:       albedo light normal depth lines mask scene
#define main film_main
#include "../../../films/the-sketchbook/src/film.cpp"
#undef main
#include <string>

using namespace as;

// the one pose every style shares
struct Sitter{Pose P;V eye,aim;float span;};
Sitter sitter(){
 Sitter S;
 Pose P=walk(BOY,.31f,false);
 // stand him square: no walking twist, weight even
 P.pelvis=Basis{V(P.pelvis.p.x,BOY.hip*P.scale-.01f,BOY.lane)};
 P.chest=P.pelvis.roll(-.03f);
 V neck=P.chest.at(0,.455f,0);
 P.head=Basis{neck,P.chest.x,P.chest.y,P.chest.z}.yaw(-.12f).roll(-.04f).pitch(.03f).shift({.01f,.127f,0});
 P.open=1;P.hide=0;P.neck=0;
 P.lid=.14f;P.smile=.2f;P.blush=0;P.brow=.08f;
 V head=P.head.p;
 float a=.68f; // camera forty degrees round to his right
 S.eye=head+V(cosf(a)*1.55f,-.04f,sinf(a)*1.55f);
 S.aim=head+V(0,-.19f,0);S.span=.64f;
 P.gaze=S.eye+V(0,.02f,0);
 S.P=P;return S;
}

int main(int argc,char**argv){
 if(argc!=4)return 2;
 std::string mode=argv[1];int w=atoi(argv[2]),h=atoi(argv[3]);
 Sitter S=sitter();Pose P=S.P;
 Lens l(w,h);Press s;
 bool scene=mode=="anime"||mode=="cinema"||mode=="scene";
 if(scene){playground(s,P.pelvis.p.x+3.f);}
 if(mode!="scene"){body(s,P,false,0);face(s,P,false);}
 cast[0]={Basis{V(1e4f)},0,1,true};cast[1]={P.head,P.blush,P.scale,false};
 l.view(S.eye,S.aim,S.span,0);
 V head=P.head.p,eye=S.eye;
 float focus=len(head-eye);
 V key=lightDir();
 if(mode=="noir")key=unit(V(.95f,.5f,-.05f));         // hard light from in front of him, to his left
 if(mode=="neon")key=unit(V(-.6f,.25f,.75f));          // a cyan sign behind him to his right
 if(mode=="clay"||mode=="bronze"||mode=="marble")key=unit(V(.55f,.6f,.58f));
 l.light(key,head-V(0,.25f,0),scene?9.f:1.6f,4096,scene?.01f:.003f);
 l.sun.resolution=std::max(1200,int(w*2.2f));

 auto skin=[&](V c,V p){ // the same blush/moustache treatment as the film, for the lit styles
   V q=P.head.inv(p)/P.scale;if(len2(q)>.05f)return c;
   float mo=bell(len(V(q.x-.118f,q.y+.052f,q.z*.55f))/.016f)*ease(-.006f,.006f,q.x-.105f);
   return mix(c,V(.42f,.28f,.22f),.18f*sat(mo));
 };
 V sunCol=V(1.f,.8f,.6f)*1.18f,shadeTint=V(.56f,.5f,.7f);
 auto toon=[&](float x){return ease(.03f,.11f,x);};

 auto out=[&](auto shader,auto sky,bool lines,V ink,float blur,float keep){
   auto safe=[&](Sample a)->V{V c=shader(a);return std::isfinite(c.x+c.y+c.z)?c:V(.5f);};
   l.shoot(s,safe,sky,0.f);
   if(lines)inkLines(l,s,ink,.9f);
   if(blur>0)l.lensblur(focus,blur,keep,10);
 };

 if(mode=="albedo"){out([&](Sample a){return a.m==SKIN?skin(a.base,a.p):a.base;},[](V){return V(0);},false,O,0,0);l.f.output();return 0;}
 if(mode=="light"){out([&](Sample a){float v=sat(a.nl)*a.sh;return V(v,v,v);},[](V){return V(1);},false,O,0,0);l.f.output();return 0;}
 if(mode=="normal"){out([&](Sample a){V n=l.cam.b.inv(a.n+l.cam.b.p);return n*.5f+.5f;},[](V){return V(.5f,.5f,0);},false,O,0,0);l.f.output();return 0;}
 if(mode=="depth"){out([&](Sample a){float d=sat((len(a.p-eye)-focus+.35f)/.9f);return V(d);},[](V){return V(1);},false,O,0,0);l.f.output();return 0;}
 if(mode=="mask"){out([&](Sample){return V(1);},[](V){return V(0);},false,O,0,0);l.f.output();return 0;}
 if(mode=="lines"){out([&](Sample){return V(1);},[](V){return V(1);},true,V(0),0,0);l.f.output();return 0;}

 if(mode=="anime"||mode=="scene"){
   auto sky=[&](V v){float t=sat(v.y*1.9f+.03f);V col=mix(V(1.f,.8f,.55f),V(.98f,.62f,.58f),ease(0,.35f,t));return mix(col,V(.48f,.55f,.86f),ease(.3f,1.f,t));};
   out([&](Sample a)->V{
     V c=a.base;float lit=toon(a.nl)*a.sh;V o=mix(c*shadeTint,c*sunCol,lit);
     if(a.m==SKIN){c=skin(c,a.p);o=mix(c*V(.74f,.55f,.6f),c*V(1.02f,.92f,.84f),ease(0,.12f,a.nl)*mix(.15f,1.f,a.sh))+V(1,.75f,.55f)*.12f*pow4(sat(1-a.nv))*a.sh;}
     if(a.m==HAIR){float band=ease(.55f,.7f,powf(sat(dot(a.ref,key)),2))*a.sh;o=mix(c*V(.7f,.7f,.85f),c*1.25f,lit)+V(.36f,.2f,.1f)*band*.75f;}
     if(a.m==IRIS){V e=c*mix(1.25f,.55f,sat(a.n.y*2+.5f));float cl=powf(sat(dot(a.ref,unit(V(.3f,.6f,.7f)))),60);o=e+V(1)*ease(.25f,.4f,cl)*1.2f;}
     if(a.m==EYEW)o=c*.97f;
     if(a.m==GROUND){o=mix(c*V(.62f,.52f,.66f),c*sunCol,ease(0,.08f,a.nl)*a.sh);}
     if(a.m==BUILDING){o=mix(c*shadeTint*1.1f,c*sunCol,ease(0,.12f,a.nl)*a.sh);}
     float hz=1-expf(-len(a.p-eye)/45.f);return mix(o,V(1.f,.78f,.62f),hz);
   },sky,mode=="anime",V(.16f,.09f,.08f),mode=="anime"?9.f:6.f,.25f);
   l.print(.3f,.004f,.88f,1.f);return 0;
 }
 if(mode=="cinema"){
   // golden-hour photographic: soft wrapped light, warm scatter in the skin, shallow focus
   auto sky=[&](V v){float t=sat(v.y*1.9f+.03f);return mix(V(1.f,.74f,.48f),V(.55f,.6f,.85f),sqrtf(t));};
   out([&](Sample a)->V{
     V c=a.base;if(a.m==SKIN)c=skin(c,a.p);
     float wrap=sat((a.nl+.3f)/1.3f)*mix(.3f,1.f,a.sh);
     V amb=V(.42f,.46f,.62f)*(.45f+.2f*a.n.y);
     V o=c*(sunCol*1.05f*wrap+amb*(1-.4f*a.ao));
     if(a.m==SKIN)o+=V(.35f,.08f,.04f)*bell((a.nl-.05f)/.25f)*.5f*a.sh;
     float spec=powf(sat(dot(a.ref,key)),a.m==FRAME||a.m==IRIS?120.f:30.f)*a.sh;
     o+=sunCol*spec*(a.m==SKIN?.12f:a.m==HAIR?.3f:a.m==IRIS||a.m==FRAME?1.2f:.05f);
     o+=V(1,.7f,.45f)*.3f*pow4(sat(1-a.nv))*a.sh;
     float hz=1-expf(-len(a.p-eye)/40.f);return mix(o,V(1.f,.8f,.62f),hz);
   },sky,false,O,14.f,.2f);
   l.f.halo(.14f,.8f,.02f);l.print(.5f,.01f,.84f,1.f);return 0;
 }
 if(mode=="noir"){
   // black and white, one hard key through venetian blinds, deep shadow
   out([&](Sample a)->V{
     float g=lum(a.base);if(a.m==SKIN)g=.62f;if(a.m==SHIRT)g=.85f;if(a.m==HAIR)g=.08f;if(a.m==EYEW)g=.85f;
     V lp=a.p-head;float blind=fract((dot(lp,unit(V(0,1,.25f)))+.0f)*8.5f)<.72f?1.f:.12f;
     float lit=sat(a.nl)*a.sh*blind;
     float spec=powf(sat(dot(a.ref,key)),40)*a.sh*blind;
     return V(g*(.05f+1.35f*lit)+.25f*spec);
   },[&](V v){return V(.06f+.05f*sat(v.y));},false,O,0,0);
   // the wall behind catches the blind pattern
   l.print(.75f,.03f,.8f,1.f);return 0;
 }
 if(mode=="neon"){
   V cyan=V(.2f,.95f,1.f),mag=V(1.f,.2f,.75f);V fill=unit(V(.8f,.1f,-.6f));
   out([&](Sample a)->V{
     V c=a.base;if(a.m==SKIN)c=skin(c,a.p);
     float k1=sat(a.nl)*a.sh,k2=sat(dot(a.n,fill));
     V o=c*(cyan*1.5f*k1+mag*1.1f*k2+V(.05f,.04f,.12f));
     o+=cyan*.7f*powf(sat(dot(a.ref,key)),30)*a.sh+mag*.5f*powf(sat(dot(a.ref,fill)),30);
     o+=mix(mag,cyan,.5f+.5f*a.n.x)*.35f*pow4(sat(1-a.nv));
     return o;
   },[&](V v){ // city lights out of focus
     float b=0;for(int i=0;i<40;i++){V d=unit(V(-1.f,(randf(i*3)-.3f)*.5f,(randf(i*5)-.5f)*1.4f));b+=bell(len(v-d)/.03f)*(.4f+randf(i*7));}
     V col=mix(V(.03f,.02f,.08f),V(.12f,.04f,.2f),sat(v.y+.3f));
     return col+mix(mag,cyan,.5f+.5f*sinf(v.z*20))*b*.6f;},false,O,0,0);
   l.f.halo(.3f,.6f,.03f);l.print(.6f,.012f,.82f,1.f);return 0;
 }
 if(mode=="clay"||mode=="bronze"||mode=="marble"){
   bool clay=mode=="clay",bronze=mode=="bronze";
   auto sky=[&](V v){return clay?mix(V(.85f,.8f,.74f),V(.7f,.74f,.8f),sat(v.y+.3f)):bronze?V(.1f,.1f,.11f)+V(.06f)*sat(v.y+.5f):mix(V(.22f,.24f,.28f),V(.4f,.42f,.46f),sat(v.y+.4f));};
   out([&](Sample a)->V{
     V n=a.n,p=a.p;
     // fingerprints and tool marks in the clay; chisel grain in the stone
     if(clay){V q=p*120.f;n=unit(n+V(noise(q.y,q.z),noise(q.z,q.x),noise(q.x,q.y))*.06f);}
     float nl=sat(dot(n,key))*a.sh,fill=sat(dot(n,unit(V(.3f,.2f,-.9f))))*.25f,occ=1-.6f*a.ao;
     V ref=reflect(-a.eye,n);
     if(clay){
       V c=a.base;if(a.m==SKIN)c=V(.85f,.58f,.42f);if(a.m==EYEW)c=V(.95f);
       c=mix(c,V(lum(c)),.15f)*1.05f;
       return c*(V(1.f,.95f,.88f)*nl*1.05f+V(.55f,.58f,.66f)*(.45f+fill)*occ)+V(1)*.06f*powf(sat(dot(ref,key)),12)*a.sh;
     }
     if(bronze){
       V c=V(.55f,.36f,.18f);float patina=sat(noise(p.x*30,p.y*30)*.5f+.2f)*(1-sat(n.y*2));
       c=mix(c,V(.25f,.4f,.33f),patina*.35f);
       float spec=powf(sat(dot(ref,key)),30)*a.sh,env=sat(ref.y*.5f+.5f);
       return c*(.12f+.9f*nl)*occ+V(1.f,.8f,.55f)*spec*1.3f+c*env*.35f;
     }
     float vein=powf(1-abs(noise(p.x*14+3*noise(p.y*9,p.z*9),p.y*14+p.z*6)),12);
     V c=mix(V(.93f,.92f,.9f),V(.55f,.56f,.6f),vein*.7f);
     float sss=sat((dot(n,key)+.4f)/1.4f);
     return c*(V(1.f,.98f,.95f)*mix(sss,nl,.5f)*1.f+V(.45f,.47f,.52f)*.5f*occ)+V(1)*.08f*powf(sat(dot(ref,key)),40)*a.sh;
   },sky,false,O,0,0);
   l.print(.45f,.006f,.86f,1.f);return 0;
 }
 return 3;
}
