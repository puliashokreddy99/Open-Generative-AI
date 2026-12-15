// Sound for Impact, synthesised from the film's event track.
// Dusk wind and a creaking windmill; the electrophonic hiss and crackle of a bright fireball (heard at the
// same moment it is seen); pops as it breaks up; then silence at the flash, because air sound from 3.6 km
// away would take ten seconds to come. The ground wave arrives first: a deep rumble with rattling metal.
// The blast front snaps the poles one by one as it comes up the road, roars, and hits.
// Usage: sound events.csv out.wav
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <vector>
#include <string>
#include <algorithm>
#include "clock.hpp"
using namespace std;
constexpr int SR=48000;constexpr float PI=3.14159265f;using clk::DUR;
const int N=int(SR*DUR);
vector<float> L(N),R(N);
uint32_t st=12345;
float rnd(){st^=st<<13;st^=st>>17;st^=st<<5;return (st>>8)*(1.f/16777216.f);}
float wn(){return rnd()*2-1;}
float sat(float x){return max(0.f,min(1.f,x));}
float ease(float a,float b,float t){float u=sat((t-a)/(b-a));return u*u*(3-2*u);}
void put(int i,float v,float pan){if(i<0||i>=N)return;L[i]+=v*sqrtf(.5f*(1-pan));R[i]+=v*sqrtf(.5f*(1+pan));}
struct LP{float y=0,a;LP(float fc){a=1-expf(-2*PI*fc/SR);}float operator()(float x){return y+=a*(x-y);}};
struct BP{
  float b0,b2,a1,a2,x1=0,x2=0,y1=0,y2=0;
  BP(float f,float q){float w=2*PI*f/SR,al=sinf(w)/(2*q),a0=1+al;b0=al/a0;b2=-al/a0;a1=-2*cosf(w)/a0;a2=(1-al)/a0;}
  float operator()(float x){float y=b0*x+b2*x2-a1*y1-a2*y2;x2=x1;x1=x;y2=y1;y1=y;return y;}
};
void tick(float t,float f,float dec,float amp,float pan,float drop=0){
  int i0=int(t*SR);float ph=0;
  for(int i=0;i<int(SR*dec*6);i++){float u=i/float(SR);ph+=2*PI*f*(1-drop*sat(u/dec))/SR;put(i0+i,amp*sinf(ph)*expf(-u/dec)*min(1.f,u*4000),pan);}
}
void burst(float t,float f,float q,float dur,float amp,float pan,float attack=.002f){
  BP b(f,q);int i0=int(t*SR);
  for(int i=0;i<int(SR*dur*5);i++){float u=i/float(SR);put(i0+i,amp*b(wn())*min(1.f,u/attack)*expf(-u/dur),pan);}
}
void creak(float t,float len,float f0,float amp,float pan){
  int i0=int(t*SR);float ph=0;
  for(int i=0;i<int(SR*len);i++){float u=i/float(SR);float f=f0*(1+.15f*sinf(u*21))+25*wn();ph+=2*PI*f/SR;
    put(i0+i,amp*powf(.5f+.5f*sinf(ph),7.f)*sinf(PI*u/len),pan);}
}
void crack(float t,float amp,float pan){            // a wooden pole snapping
  burst(t,2400,.8f,.012f,amp*1.6f,pan,.0003f);
  burst(t+.004f,700,.9f,.05f,amp,pan,.001f);
  tick(t,95,.07f,amp*.7f,pan,.4f);
  for(int k=0;k<10;k++)burst(t+.02f+.25f*rnd(),1200+2600*rnd(),2.f,.01f,amp*.35f*rnd(),pan+.2f*wn(),.0005f);
}
int main(int argc,char**argv){
  using namespace clk;
  if(argc<3)return 2;
  FILE*f=fopen(argv[1],"r");char line[256];
  vector<pair<float,string>> ev;vector<pair<float,int>> poles;vector<float> fireT,fireI;
  while(fgets(line,sizeof line,f)){
    float t,a=0,b=0,c=0;char name[64];
    int n=sscanf(line,"%f,%63[^,\n],%f,%f,%f",&t,name,&a,&b,&c);
    if(n<2)continue;string s=name;
    if(s=="pole")poles.push_back({t,int(a)});
    else if(s=="fire"){fireT.push_back(t);fireI.push_back(a);}
    else ev.push_back({t,s});
  }
  fclose(f);
  auto fire=[&](float t){
    if(fireT.empty()||t<fireT.front()||t>fireT.back())return 0.f;
    size_t i=upper_bound(fireT.begin(),fireT.end(),t)-fireT.begin();if(i==0)return fireI[0];if(i>=fireT.size())return fireI.back();
    float u=(t-fireT[i-1])/(fireT[i]-fireT[i-1]);return fireI[i-1]+(fireI[i]-fireI[i-1])*u;};
  // ---------------- beds ----------------
  {
    LP wa(380),wb(380),wc(90),rum1(45),rum2(45),rum3(120),roarL(900),roarR(900),roarLo(160);
    LP hpHiss(2500);
    for(int i=0;i<N;i++){
      float t=i/float(SR);
      // wind: soft low noise in slow gusts; it drops away for the silent flash
      float gust=.55f+.45f*sinf(t*.9f+1.6f*sinf(t*.31f));
      float hush=1-.85f*ease(T_IMPACT,T_IMPACT+.05f,t)*(1-ease(T_IMPACT+.3f,T_QUAKE,t));
      float wind=(wa(wn())*1.2f+wc(wn())*1.4f)*gust*hush*(1-ease(T_SHOCK,T_SHOCK+.05f,t));
      L[i]+=wind*1.3f;R[i]+=wb(wn())*1.5f*gust*hush*(1-ease(T_SHOCK,T_SHOCK+.05f,t))+wind*.1f;
      // electrophonic hiss: the fireball's radio emission sets loose things fizzing, heard with the light
      float I=fire(t);
      float h=wn();h-=hpHiss(h);   // high-passed white noise
      float fz=sat(I/3.f)*(.5f+.5f*powf(rnd(),8.f)*4);
      put(i,h*fz*.14f,.3f+.2f*sinf(t*3));
      // ground wave: a deep rumble from the quake, building until the air arrives
      float q=ease(T_QUAKE,T_QUAKE+.5f,t)*(1-.5f*ease(T_QUAKE+1.2f,T_QUAKE+2.5f,t))+.6f*ease(T_SHOCK-1.6f,T_SHOCK,t);
      q*=1-ease(T_SHOCK+.3f,DUR,t)*.6f;
      float r=rum2(rum1(wn()))*9.f+rum3(wn())*.9f*(.5f+.5f*sinf(t*13));
      put(i,r*q*.55f,0);
      // the front's roar grows as it comes up the road, then we are inside it
      float ro=powf(ease(T_SHOCK-2.2f,T_SHOCK,t),2.f)*(t<T_SHOCK?1.f:1-.35f*ease(T_SHOCK,DUR,t));
      float lo=roarLo(wn())*2.2f;
      L[i]+=(roarL(wn())+lo)*ro*.5f;R[i]+=(roarR(wn())+lo)*ro*.5f;
    }
  }
  // the windmill: a slow creak at dusk, faster and frantic once the ground starts shaking
  for(float t=.4f;t<T_SHOCK-.15f;){
    float sp=t<T_QUAKE?1.f:1+3*ease(T_QUAKE,T_SHOCK-.5f,t);
    creak(t,.28f/sp+.06f,300+60*rnd()+80*(sp-1),.05f+.02f*(sp-1),-.55f);
    t+=1.7f/sp*(.85f+.3f*rnd());
  }
  // electrophonic crackle, denser as the fireball brightens
  for(int k=0;k<9000;k++){float t=T_ENTRY+(T_IMPACT-T_ENTRY)*rnd();float I=fire(t);
    if(rnd()<sat(I/2.5f)*.25f)tick(t,2500+6000*rnd(),.0015f+.002f*rnd(),.06f+.12f*rnd(),.4f*wn());}
  // ---------------- events ----------------
  for(auto&[t,n]:ev){
    if(n=="frag"){
      for(int k=0;k<3;k++){float d=.06f*k+.03f*rnd();burst(t+d,1800,.6f,.03f,.35f,.4f,.0005f);tick(t+d,160,.05f,.2f,.3f,.3f);}
      for(int k=0;k<140;k++)tick(t+.6f*powf(rnd(),1.5f),3000+5000*rnd(),.002f,.1f*rnd(),.5f*wn());
    }
    else if(n=="impact"){
      // the flash itself makes no sound here: only a last electrophonic snap, then the hush
      burst(t,5000,.5f,.02f,.45f,.3f,.0003f);
    }
    else if(n=="quake"){
      tick(t,38,.6f,.9f,0,.2f);tick(t+.05f,55,.4f,.6f,0,.3f);
      // things rattling: windmill tower, fence wire, stones
      for(int k=0;k<420;k++){float d=3.2f*powf(rnd(),.8f);float g=.5f*(1-d/3.4f);
        if(rnd()<.5f)tick(t+d,700+2400*rnd(),.004f,.12f*g,-.55f+.15f*wn(),.2f);
        else burst(t+d,2000+3000*rnd(),3.f,.008f,.18f*g,.5f*wn(),.0005f);}
    }
    else if(n=="mill"){
      // the windmill tower buckles: metal groan and clatter
      int i0=int(t*SR);float ph=0;
      for(int i=0;i<int(SR*.5f);i++){float u=i/float(SR);ph+=2*PI*(180-120*u)/SR;float s=sinf(ph)+.5f*sinf(ph*2.7f)+.3f*sinf(ph*4.1f);put(i0+i,s*.18f*sinf(PI*u/.5f),-.6f);}
      for(int k=0;k<20;k++)tick(t+.4f*rnd(),900+2500*rnd(),.03f,.12f,-.6f+.2f*wn(),.1f);
    }
    else if(n=="shock"){
      // the air arrives: a hammer blow, then the sky is noise
      tick(t,48,.7f,2.2f,0,.5f);tick(t,90,.25f,1.1f,0,.6f);
      burst(t,300,.4f,.35f,2.f,-.1f,.001f);burst(t,1500,.4f,.2f,1.f,.1f,.0008f);
      burst(t+.02f,4000,.5f,.12f,.5f,0,.0005f);
      for(int k=0;k<300;k++){float d=.5f*powf(rnd(),.7f)+.05f;tick(t+d,1200+4000*rnd(),.003f,.2f*rnd(),wn(),.2f);}
    }
  }
  // poles snap as the front passes; the nearest are loudest. Wire twangs follow.
  for(auto [t,i]:poles){
    float z=25+48*i,g=40.f/(z+30.f);
    crack(t,.9f*g,.35f);
    int i0=int(t*SR);float ph=0;
    for(int j=0;j<int(SR*.35f);j++){float u=j/float(SR);ph+=2*PI*(420-240*u)/SR;put(i0+j,sinf(ph)*expf(-u/.08f)*.15f*g,.45f);}
  }
  // fade in, fade out with the picture, normalise to -1.5 dBFS
  float peak=0;
  for(int i=0;i<N;i++){float t=i/float(SR);float g=min(1.f,t/.4f)*min(1.f,(DUR-t)/.6f);L[i]*=g;R[i]*=g;peak=max(peak,max(fabsf(L[i]),fabsf(R[i])));}
  float norm=.84f/peak;
  FILE*o=fopen(argv[2],"wb");
  auto w32=[&](uint32_t v){fwrite(&v,4,1,o);};auto w16=[&](uint16_t v){fwrite(&v,2,1,o);};
  fwrite("RIFF",1,4,o);w32(36+N*4);fwrite("WAVEfmt ",1,8,o);w32(16);w16(1);w16(2);w32(SR);w32(SR*4);w16(4);w16(16);
  fwrite("data",1,4,o);w32(N*4);
  for(int i=0;i<N;i++){int16_t a=int16_t(max(-1.f,min(1.f,L[i]*norm))*32767),b=int16_t(max(-1.f,min(1.f,R[i]*norm))*32767);fwrite(&a,2,1,o);fwrite(&b,2,1,o);}
  fclose(o);
  fprintf(stderr,"peak before normalise %.3f\n",peak);
}
