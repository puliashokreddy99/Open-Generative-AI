// The Sketchbook: footsteps, evening air and a small music-box theme, all synthesised from the picture's events.
// Usage: sound events.csv out.wav
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include <algorithm>
#include "clock.hpp"
using std::vector;
constexpr int SR=48000;constexpr float PI=3.14159265f;
struct Rng{uint32_t s;explicit Rng(uint32_t v):s(v|1){}float u(){s^=s<<13;s^=s>>17;s^=s<<5;return (s>>8)*(1.f/16777216.f);}float n(){return u()*2-1;}};
struct Biquad{float b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
 static Biquad make(const char*t,float f,float q){Biquad b;float w=2*PI*f/SR,c=cosf(w),s=sinf(w),al=s/(2*q),a0=1+al;
  if(!strcmp(t,"lp")){b.b0=(1-c)/2;b.b1=1-c;b.b2=(1-c)/2;}else if(!strcmp(t,"hp")){b.b0=(1+c)/2;b.b1=-(1+c);b.b2=(1+c)/2;}else{b.b0=al;b.b1=0;b.b2=-al;}
  b.a1=-2*c;b.a2=1-al;b.b0/=a0;b.b1/=a0;b.b2/=a0;b.a1/=a0;b.a2/=a0;return b;}
 float operator()(float x){float y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;return y;}};

int N;vector<float> L,R,send;
void put(int i,float v,float pan,float wet){if(i<0||i>=N)return;float a=(pan+1)*PI/4;L[i]+=v*cosf(a);R[i]+=v*sinf(a);send[i]+=v*wet;}

// Her loafers: a firm heel tick on asphalt with a short grit tail. His trainers: a soft rubber pat and scuff.
void step(float t,bool girl,float amp,float pan,uint32_t seed){
 Rng r(seed);int s0=t*SR;
 Biquad bp=Biquad::make("bp",girl?2600+400*r.u():900+200*r.u(),girl?2.2f:1.2f),lp=Biquad::make("lp",girl?240:160,.8f),grit=Biquad::make("hp",3500,.7f);
 for(int k=0;k<int(.12f*SR);k++){
   float tt=k/float(SR),n=r.n();
   float tick=bp(n)*expf(-tt/(girl?.007f:.014f));
   float thump=lp(n)*expf(-tt/.02f)*(girl?1.6f:2.4f);
   float sc=grit(n)*expf(-tt/.03f)*(tt>.01f?1:0)*.25f;
   put(s0+k,amp*(tick*(girl?1.f:.55f)+thump+sc),pan,.18f);
 }
}
// A plucked tine: fundamental, its inharmonic overtone and a short metallic attack.
void tine(float t,float f,float amp,float pan){
 int s0=t*SR;float p1=0,p2=0,p3=0;
 for(int k=0;k<int(2.2f*SR);k++){
   float tt=k/float(SR);
   p1+=2*PI*f/SR;p2+=2*PI*f*2.76f/SR;p3+=2*PI*f*5.4f/SR;
   float v=sinf(p1)*expf(-tt/.75f)+.32f*sinf(p2)*expf(-tt/.16f)+.12f*sinf(p3)*expf(-tt/.035f);
   put(s0+k,amp*v*(1-expf(-tt/.0015f)),pan,.5f);
 }
}
float midi(int n){return 440.f*powf(2.f,(n-69)/12.f);}

int main(int argc,char**argv){
 if(argc!=3)return 2;
 FILE*fp=fopen(argv[1],"r");if(!fp)return 3;char line[512];fgets(line,sizeof line,fp);
 struct E{float gd,bd,u[4],blush,look,away;};vector<E> ev;
 while(fgets(line,sizeof line,fp)){E e;int f;float cx;if(sscanf(line,"%d,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f",&f,&e.gd,&e.bd,&e.u[0],&e.u[1],&e.u[2],&e.u[3],&e.blush,&e.look,&e.away,&cx)==11)ev.push_back(e);}
 fclose(fp);
 float dur=clk::END/24.f;N=int(dur*SR);L.assign(N,0);R.assign(N,0);send.assign(N,0);
 const float SW=.38f;

 // Footsteps land where the picture plants each foot (swing phase ends at SW).
 int count=0;
 for(size_t f=1;f<ev.size();f++)for(int k=0;k<4;k++){
   float a=ev[f-1].u[k],b=ev[f].u[k];
   bool cross=(a<SW&&b>=SW)||(a>b&&b>=SW);
   if(!cross)continue;
   float frac=a<SW&&b>=SW?(SW-a)/(b-a):0;
   float t=(f-1+frac)/24.f;bool girl=k<2;
   step(t,girl,girl?.5f:.3f,girl?.25f:-.35f,1000+count++*17);
 }

 // Evening air: leaves in a light breeze, and a few sparrows across the lane.
 {
   Rng r(4);Biquad lp=Biquad::make("lp",900,.6f),hp=Biquad::make("hp",250,.6f);float g=0;
   for(int i=0;i<N;i++){float t=i/float(SR);g+=.00002f*((.5f+.5f*sinf(t*.7f)*sinf(t*.23f+1))-g);
     float gate=std::min(1.f,t/.4f)*std::clamp((dur-t)/.5f,0.f,1.f);
     put(i,hp(lp(r.n()))*(.025f+.05f*g)*gate,.1f*sinf(t*.3f),.4f);}
   float birds[]={.4f,.55f,2.1f,5.6f,5.75f,8.3f};
   for(float bt:birds){Rng q(int(bt*100));float ph=0,f0=3600+900*q.u(),pan=q.n()*.8f;
     for(int k=0;k<int(.09f*SR);k++){float tt=k/float(SR);ph+=2*PI*(f0+1800*sinf(PI*tt/.09f))/SR;put(int(bt*SR)+k,.018f*sinf(ph)*sinf(PI*tt/.09f),pan,.8f);}}
 }

 // The theme. A walking figure in C major on her step rhythm; it stops when she looks back,
 // a held breath and two heartbeats while they look at each other, then a rising answer as she blushes.
 {
   struct Nt{float t;int n;float a;};
   vector<Nt> notes={
     // walking and sketching
     {.35f,72,.15f},{.82f,76,.12f},{1.29f,79,.13f},{1.76f,76,.11f},{2.23f,74,.12f},{2.7f,72,.1f},{3.17f,74,.11f},
     // caught: one high glint as their eyes meet
     {clk::MEET/24.f,91,.06f},
     // the sheepish 'oops', falling
     {5.3f,79,.12f},{5.55f,77,.11f},{5.8f,76,.11f},{6.15f,74,.12f},
     // he peeks back up at her
     {clk::PEEK0/24.f,72,.12f},{clk::PEEK0/24.f+.2f,76,.12f},{clk::PEEK0/24.f+.4f,79,.13f},
     // her smile, and the close
     {8.3f,84,.13f},{8.62f,88,.11f},
     {9.05f,76,.11f},{9.05f,72,.1f},{9.05f,64,.09f},{9.3f,84,.09f},
   };
   for(auto&nt:notes)tine(nt.t,midi(nt.n),nt.a*.75f,(nt.n-74)/30.f);
   // heartbeat under the look
   Biquad lp=Biquad::make("lp",90,.9f);Rng r(9);
   for(float hb:{clk::MEET/24.f+.05f,clk::MEET/24.f+.37f,clk::MEET/24.f+.72f}){float ph=0;for(int k=0;k<int(.16f*SR);k++){float tt=k/float(SR);ph+=2*PI*(58-14*tt)/SR;put(int(hb*SR)+k,.14f*sinf(ph)*expf(-tt/.05f)*(1-expf(-tt/.004f)),0,.1f);}}
   // a soft pad under the blush
   float p1=0,p2=0,p3=0;
   for(int i=int(5.2f*SR);i<N;i++){float t=i/float(SR);p1+=2*PI*midi(60)/SR;p2+=2*PI*midi(64)/SR;p3+=2*PI*midi(67)/SR;
     float env=std::clamp((t-5.2f)/1.2f,0.f,1.f)*std::clamp((dur-t)/1.2f,0.f,1.f);
     put(i,(sinf(p1)+.8f*sinf(p2)+.7f*sinf(p3))*.012f*env*(.8f+.2f*sinf(t*3.3f)),0,.6f);}
 }

 // The sketchbook snapping shut: a papery clap with a soft board knock under it.
 {
   Rng r(77);Biquad bp=Biquad::make("bp",1700,1.1f),lp=Biquad::make("lp",220,.8f);int s0=int(clk::SNAP1/24.f*SR);
   for(int k=0;k<int(.09f*SR);k++){float tt=k/float(SR),n=r.n();put(s0+k,.55f*bp(n)*expf(-tt/.012f)+.9f*lp(n)*expf(-tt/.025f),-.3f,.25f);}
 }
 // Small outdoor reverb.
 {
   int cl[]={1117,1188,1277,1356},cr[]={1139,1211,1300,1379},al[]={225,556},ar[]={248,579};
   auto verb=[&](int*c,int*a,vector<float>&dst){vector<vector<float>> cb(4),ab(2);vector<int> ci(4,0),ai(2,0);vector<float> lp(4,0);
     for(int k=0;k<4;k++)cb[k].assign(c[k],0);for(int k=0;k<2;k++)ab[k].assign(a[k],0);
     for(int i=0;i<N;i++){float x=send[i]*.05f,y=0;
       for(int k=0;k<4;k++){auto&b=cb[k];float o=b[ci[k]];lp[k]=o*.6f+lp[k]*.4f;b[ci[k]]=x+lp[k]*.72f;ci[k]=(ci[k]+1)%b.size();y+=o;}
       for(int k=0;k<2;k++){auto&b=ab[k];float o=b[ai[k]];float v=y+o*.5f;b[ai[k]]=v;ai[k]=(ai[k]+1)%b.size();y=o-v*.5f;}
       dst[i]+=y;}};
   verb(cl,al,L);verb(cr,ar,R);
 }
 Biquad hl=Biquad::make("hp",40,.7f),hr=Biquad::make("hp",40,.7f);float peak=1e-6f;
 for(int i=0;i<N;i++){L[i]=hl(L[i]);R[i]=hr(R[i]);peak=std::max({peak,std::abs(L[i]),std::abs(R[i])});}
 float g=.79f/peak;
 for(int i=0;i<N;i++){float t=i/float(SR),fo=std::clamp((dur-t)/.7f,0.f,1.f);fo*=fo;L[i]*=fo;R[i]*=fo;}
 FILE*o=fopen(argv[2],"wb");auto w32=[&](uint32_t v){fwrite(&v,4,1,o);};auto w16=[&](uint16_t v){fwrite(&v,2,1,o);};
 fwrite("RIFF",1,4,o);w32(36+N*4);fwrite("WAVEfmt ",1,8,o);w32(16);w16(1);w16(2);w32(SR);w32(SR*4);w16(4);w16(16);fwrite("data",1,4,o);w32(N*4);
 for(int i=0;i<N;i++){int16_t a=std::lrint(std::clamp(L[i]*g,-1.f,1.f)*32767),b=std::lrint(std::clamp(R[i]*g,-1.f,1.f)*32767);fwrite(&a,2,1,o);fwrite(&b,2,1,o);}
 fclose(o);fprintf(stderr,"sound: %.2fs, %d footsteps, gain %.2f\n",dur,count,g);
}
