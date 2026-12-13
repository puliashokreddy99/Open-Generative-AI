// The Far Focus: all sound synthesised from the picture's own events.
// Usage: sound events.csv out.wav   (events.csv comes from `film events`)
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include "clock.hpp"
using std::vector;
constexpr int SR=48000;
constexpr float PI=3.14159265f;

struct Rng{uint32_t s;explicit Rng(uint32_t v):s(v){}
 float u(){s^=s<<13;s^=s>>17;s^=s<<5;return (s>>8)*(1.f/16777216.f);}
 float n(){return u()*2-1;}};

struct Biquad{
 float b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
 static Biquad make(const char*type,float f,float q){
   Biquad b;float w=2*PI*f/SR,c=cosf(w),s=sinf(w),al=s/(2*q),a0;
   if(!strcmp(type,"lp")){b.b0=(1-c)/2;b.b1=1-c;b.b2=(1-c)/2;a0=1+al;b.a1=-2*c;b.a2=1-al;}
   else if(!strcmp(type,"hp")){b.b0=(1+c)/2;b.b1=-(1+c);b.b2=(1+c)/2;a0=1+al;b.a1=-2*c;b.a2=1-al;}
   else {b.b0=al;b.b1=0;b.b2=-al;a0=1+al;b.a1=-2*c;b.a2=1-al;}
   b.b0/=a0;b.b1/=a0;b.b2/=a0;b.a1/=a0;b.a2/=a0;return b;
 }
 float operator()(float x){float y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;return y;}
};

// Edit clock and events from the picture.
struct Ev{float bob,acc,rx,rz,strain,rim,leaf,flame,ember;int out;};
vector<Ev> ev;
Ev at(float t){ // t in seconds
 float f=t*24;int i=std::clamp(int(f),0,int(ev.size())-2);float u=std::clamp(f-i,0.f,1.f);
 Ev a=ev[i],b=ev[i+1],r=a;
 auto L=[&](float x,float y){return x+(y-x)*u;};
 r.bob=L(a.bob,b.bob);r.acc=L(a.acc,b.acc);r.rx=L(a.rx,b.rx);r.rz=L(a.rz,b.rz);r.strain=L(a.strain,b.strain);
 r.rim=L(a.rim,b.rim);r.leaf=L(a.leaf,b.leaf);r.flame=L(a.flame,b.flame);r.ember=L(a.ember,b.ember);return r;
}
int shotOf(float t){float f=t*24;return f<clk::CUT1?0:f<clk::CUT2?1:2;}

// Stems: dry stereo buses plus a send to the courtyard reverb.
int N;
vector<float> L,R,send;
void put(int i,float v,float pan,float wet){
 if(i<0||i>=N)return;
 float a=(pan+1)*PI/4;L[i]+=v*cosf(a);R[i]+=v*sinf(a);send[i]+=v*wet;
}

// A drop into still water: a click of impact, then the ringing bubble whose pitch rises as it closes.
void plink(float t0,float f0,float amp,float pan,float wet,uint32_t seed,bool heavy){
 Rng r(seed);int s0=t0*SR;
 Biquad hp=Biquad::make("hp",1800,.7f);
 for(int k=0;k<int(.006f*SR);k++)put(s0+k,amp*.35f*hp(r.n())*expf(-k/(.0012f*SR)),pan,wet);
 float ph=0;int delay=int((.004f+.004f*r.u())*SR);
 for(int k=0;k<int(.16f*SR);k++){
   float t=k/float(SR),f=f0*(1+2.6f*t+9*t*t);
   ph+=2*PI*f/SR;
   float env=(1-expf(-t/.0015f))*expf(-t/(heavy?.05f:.034f));
   put(s0+delay+k,amp*env*sinf(ph),pan,wet);
 }
 // A second, smaller bubble pinched off by the rebound column.
 float ph2=0,f2=f0*(1.55f+.2f*r.u());int d2=delay+int(.07f*SR);
 for(int k=0;k<int(.08f*SR);k++){float t=k/float(SR);ph2+=2*PI*f2*(1+1.8f*t)/SR;put(s0+d2+k,amp*.3f*sinf(ph2)*(1-expf(-t/.001f))*expf(-t/.018f),pan,wet);}
 if(heavy){ // the weight of a fat drop: a short low plop
   float ph3=0;for(int k=0;k<int(.12f*SR);k++){float t=k/float(SR);ph3+=2*PI*(140+260*t)/SR;put(s0+k,amp*.45f*sinf(ph3)*(1-expf(-t/.002f))*expf(-t/.03f),pan,wet*.7f);}
 }
}

int main(int argc,char**argv){
 if(argc!=3)return 2;
 FILE*fp=fopen(argv[1],"r");if(!fp)return 3;
 char line[512];fgets(line,sizeof line,fp);
 while(fgets(line,sizeof line,fp)){
   Ev e;int f;
   if(sscanf(line,"%d,%f,%f,%f,%f,%f,%f,%f,%f,%f,%d",&f,&e.bob,&e.acc,&e.rx,&e.rz,&e.strain,&e.rim,&e.leaf,&e.flame,&e.ember,&e.out)==11)ev.push_back(e);
 }
 fclose(fp);
 int out=ev.back().out;
 float dur=clk::END/24.f;N=int(dur*SR);
 L.assign(N,0);R.assign(N,0);send.assign(N,0);
 const float black=clk::BLACK/24.f;

 // --- drips: far in the wide, nearer in the second shot, and once more over black ---
 for(int d=0;d<3;d++){
   float t=(clk::drips[d].release+clk::FALL)/24.f;int sh=shotOf(t);
   float f0=d==0?1380:d==1?940:1120;
   float amp=d==0?.16f:d==1?.3f:.2f;
   float pan=sh==0?-.55f:sh==1?-.15f:-.05f;
   float wet=sh==0?.9f:sh==1?.6f:.55f;
   plink(t,f0,amp,pan,wet,11+d*7,d==1);
 }
 // The leaf is thrown and slaps back, shedding a few droplets.
 {
   Rng r(77);float t=(clk::LEAF_HOP+11)/24.f;
   Biquad bp=Biquad::make("bp",1500,1.1f);
   for(int k=0;k<int(.05f*SR);k++)put(int(t*SR)+k,.22f*bp(r.n())*expf(-k/(.008f*SR)),.5f,.8f);
   for(int i=0;i<4;i++)plink(t+.06f+.07f*i+.03f*r.u(),2600+900*r.u(),.035f,.45f+.1f*r.n(),.8f,200+i,false);
 }

 // --- water against the stone and under the hull: sparse micro-bubbles whose density follows the wave energy ---
 {
   Rng r(5);Biquad lp=Biquad::make("lp",700,.6f),lp2=Biquad::make("lp",500,.7f);
   float base=ev[0].rim;
   for(int i=0;i<N;i++){
     float t=i/float(SR);if(t>black)break;
     Ev e=at(t);int sh=shotOf(t);
     float energy=std::max(0.f,e.rim-base);
     float near=sh==2?.5f:sh==1?.8f:.6f;
     // a low swash bed
     put(i,lp(r.n())*energy*.018f*near,0,.6f);
     if(r.u()<energy*.0009f){
       float f=900+3200*r.u(),a=(.006f+.02f*r.u())*near;float ph=0;int s0=i;
       float pan=r.n()*.9f;
       for(int k=0;k<int(.02f*SR);k++){float tt=k/float(SR);ph+=2*PI*f*(1+4*tt)/SR;put(s0+k,a*sinf(ph)*expf(-tt/.006f),pan,.7f);}
     }
     // hull: water knocking the paper, louder close up
     float hull=std::min(1.f,std::abs(e.acc)*600+std::abs(e.bob)*4);
     float close=sh==2?1:sh==1?.35f:.15f;
     put(i,lp2(r.n())*hull*.03f*close,.1f,.3f);
   }
 }

 // --- the gathering echo under the boat: a hollow gulp as the water rises round the hull ---
 {
   int peak=0;float best=0;for(int f=clk::CUT2;f<clk::BLACK;f++)if(ev[f].strain>best){best=ev[f].strain;peak=f;}
   float t=(peak-2)/24.f;float ph=0;Rng r(31);Biquad bp=Biquad::make("bp",600,.9f);
   for(int k=0;k<int(.35f*SR);k++){
     float tt=k/float(SR),f=210+380*tt;ph+=2*PI*f/SR;
     float env=(1-expf(-tt/.01f))*expf(-tt/.09f);
     put(int(t*SR)+k,.2f*env*sinf(ph)+.12f*env*bp(r.n()),0,.35f);
   }
   // paper flexing under the heave: dry crackle grains
   Biquad hp=Biquad::make("hp",2500,.7f),cr=Biquad::make("lp",7000,.7f);
   for(int i=int((t-.3f)*SR);i<int((t+.6f)*SR);i++){
     float s=at(i/float(SR)).strain;
     if(r.u()<s*.0007f){float a=.04f*r.u()*std::min(1.f,s);for(int k=0;k<120;k++)put(i+k,a*cr(hp(r.n()))*expf(-k/25.f),.05f,.2f);}
   }
 }

 // --- the candle: a breathy flutter only audible close, then the gutter and a thin hiss from the wick ---
 {
   Rng r(9);Biquad lp=Biquad::make("lp",260,.7f),bp=Biquad::make("bp",900,.8f),hp=Biquad::make("hp",5000,.7f);
   float sm=0;
   for(int i=0;i<N;i++){
     float t=i/float(SR);if(t>black)break;
     Ev e=at(t);int sh=shotOf(t);
     float close=sh==2?1:sh==1?.12f:.05f;
     sm+=.0005f*(e.strain-sm);
     float flutter=e.flame*(.3f+2.2f*std::min(1.f,e.strain))*close;
     put(i,lp(r.n())*flutter*.08f,.02f,.15f);
   }
   if(out>0){
     float t=out/24.f;
     for(int k=0;k<int(.4f*SR);k++){
       float tt=k/float(SR),env=(1-expf(-tt/.004f))*expf(-tt/.07f);
       put(int(t*SR)+k,.2f*env*bp(r.n()),0,.25f);
     }
     for(int k=0;k<int(1.4f*SR);k++){
       float tt=k/float(SR);
       put(int((t+.05f)*SR)+k,.012f*hp(r.n())*expf(-tt/.45f)*(.6f+.4f*sinf(tt*23)),.02f,.2f);
     }
   }
 }

 // --- the courtyard at night: a low bed and one distant cricket, both gone at the cut to black ---
 {
   Rng r(3);Biquad lp=Biquad::make("lp",380,.6f),lpc=Biquad::make("lp",5200,.7f);
   float ph=0;
   for(int i=0;i<N;i++){
     float t=i/float(SR);
     float gate=std::clamp((black-t)/.04f,0.f,1.f)*std::min(1.f,t/.6f);
     put(i,lp(r.n())*.012f*gate,0,.2f);
     float cyc=fmodf(t+.37f,1.13f),pulse=0;
     for(int s=0;s<3;s++){float a=cyc-s*.045f;if(a>0&&a<.03f)pulse+=sinf(PI*a/.03f);}
     ph+=2*PI*4700/SR;
     float c=lpc(sinf(ph)*pulse)*.0045f*gate;
     put(i,c,.7f,.9f);
   }
 }

 // --- courtyard reverb: parallel combs and allpasses, slightly different per side ---
 {
   int cl[]={1557,1617,1491,1422,1277,1356},cr[]={1580,1640,1514,1445,1300,1379};
   int al[]={556,441,341},ar[]={579,464,364};
   auto verb=[&](int*c,int*a,vector<float>&dst){
     vector<vector<float>> cb(6),ab(3);vector<int> ci(6,0),ai(3,0);vector<float> lp(6,0);
     for(int k=0;k<6;k++)cb[k].assign(c[k]*2,0);for(int k=0;k<3;k++)ab[k].assign(a[k]*2,0);
     for(int i=0;i<N;i++){
       float x=send[i]*.06f,y=0;
       for(int k=0;k<6;k++){auto&b=cb[k];float o=b[ci[k]];lp[k]=o*.7f+lp[k]*.3f;b[ci[k]]=x+lp[k]*.8f;ci[k]=(ci[k]+1)%b.size();y+=o;}
       for(int k=0;k<3;k++){auto&b=ab[k];float o=b[ai[k]];float v=y+o*.5f;b[ai[k]]=v;ai[k]=(ai[k]+1)%b.size();y=o-v*.5f;}
       dst[i]+=y;
     }
   };
   verb(cl,al,L);verb(cr,ar,R);
 }

 // Gentle high-pass, then normalise to -3 dBFS peak.
 Biquad hl=Biquad::make("hp",35,.7f),hr=Biquad::make("hp",35,.7f);
 float peak=1e-6f;
 for(int i=0;i<N;i++){L[i]=hl(L[i]);R[i]=hr(R[i]);peak=std::max({peak,std::abs(L[i]),std::abs(R[i])});}
 float g=.708f/peak;
 FILE*o=fopen(argv[2],"wb");
 auto w32=[&](uint32_t v){fwrite(&v,4,1,o);};auto w16=[&](uint16_t v){fwrite(&v,2,1,o);};
 fwrite("RIFF",1,4,o);w32(36+N*4);fwrite("WAVEfmt ",1,8,o);w32(16);w16(1);w16(2);w32(SR);w32(SR*4);w16(4);w16(16);
 fwrite("data",1,4,o);w32(N*4);
 for(int i=0;i<N;i++){int16_t a=std::lrint(std::clamp(L[i]*g,-1.f,1.f)*32767),b=std::lrint(std::clamp(R[i]*g,-1.f,1.f)*32767);fwrite(&a,2,1,o);fwrite(&b,2,1,o);}
 fclose(o);
 fprintf(stderr,"sound: %.2fs, gain %.2f, flame out at frame %d\n",dur,g,out);
}
