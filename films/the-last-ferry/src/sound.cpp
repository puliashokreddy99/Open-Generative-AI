// Sound for The Last Ferry, synthesised from the film's event track.
// Rain on stone and in the puddle, harbour lapping, the ferry's diesel and horn (distance-filtered, with a
// fogbound echo off the far shore), hurried steps, the splash, a shoe turning on wet grit, and a low pad
// that rises only when the lights come back.
// Usage: sound events.csv out.wav
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <algorithm>
using namespace std;
constexpr int SR=48000;constexpr float DUR=12.f,PI=3.14159265f;
const int N=int(SR*DUR);
vector<float> L(N),R(N);
uint32_t st=12345;
float rnd(){st^=st<<13;st^=st>>17;st^=st<<5;return (st>>8)*(1.f/16777216.f);}
float wn(){return rnd()*2-1;}
float sat(float x){return max(0.f,min(1.f,x));}
void put(int i,float v,float pan){if(i<0||i>=N)return;L[i]+=v*sqrtf(.5f*(1-pan));R[i]+=v*sqrtf(.5f*(1+pan));}
struct LP{float y=0,a;LP(float fc){a=1-expf(-2*PI*fc/SR);}float operator()(float x){return y+=a*(x-y);}};
struct BP{ // RBJ band-pass
  float b0,b1,b2,a1,a2,x1=0,x2=0,y1=0,y2=0;
  BP(float f,float q){float w=2*PI*f/SR,al=sinf(w)/(2*q),a0=1+al;b0=al/a0;b1=0;b2=-al/a0;a1=-2*cosf(w)/a0;a2=(1-al)/a0;}
  float operator()(float x){float y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2;x2=x1;x1=x;y2=y1;y1=y;return y;}
};
// ---------------- one-shots ----------------
void tick(float t,float f,float dec,float amp,float pan,float drop=0){
  int i0=int(t*SR);float ph=0;
  for(int i=0;i<int(SR*dec*6);i++){float u=i/float(SR);float fr=f*(1-drop*sat(u/dec));ph+=2*PI*fr/SR;put(i0+i,amp*sinf(ph)*expf(-u/dec)*min(1.f,u*4000),pan);}
}
void burst(float t,float f,float q,float dur,float amp,float pan,float attack=.002f){
  BP b(f,q);int i0=int(t*SR);
  for(int i=0;i<int(SR*dur*5);i++){float u=i/float(SR);put(i0+i,amp*b(wn())*min(1.f,u/attack)*expf(-u/dur),pan);}
}
void step(float t,float amp,float pan){
  burst(t,3000,1.4f,.008f,amp*1.2f,pan,.0005f);           // heel click
  tick(t,110,.03f,amp*.6f,pan,.3f);                         // body of the step
  burst(t+.012f,1400,.8f,.05f,amp*.7f,pan);                 // wet slap
  for(int k=0;k<4;k++)tick(t+.03f+.08f*rnd(),1800+2500*rnd(),.012f,amp*.12f,pan+.2f*wn(),.3f);
}
void splash(float t,float amp,float pan){
  burst(t,700,.6f,.09f,amp*1.4f,pan,.003f);
  burst(t+.01f,2600,.7f,.16f,amp*.9f,pan,.004f);
  tick(t,190,.08f,amp*.8f,pan,.5f);
  for(int k=0;k<26;k++){float d=.05f+.55f*powf(rnd(),.7f);tick(t+d,900+3000*rnd(),.02f+.03f*rnd(),amp*.25f*(1-d),pan+.5f*wn(),.4f);}
}
void scuff(float t,float dur,float amp,float pan){
  BP b(1800,.7f);LP l(3000);int i0=int(t*SR);
  for(int i=0;i<int(SR*dur);i++){float u=i/float(SR)/dur;float env=sinf(PI*u)*(.6f+.4f*sinf(u*37+3*sinf(u*11)));
    float grit=rnd()<.004f?wn()*4:0;put(i0+i,amp*env*(l(b(wn()))+grit*.05f),pan);}
}
void creak(float t,float amp,float pan){
  int i0=int(t*SR);float ph=0;
  for(int i=0;i<int(SR*.25f);i++){float u=i/float(SR);float f=260+40*sinf(u*30)+30*wn();ph+=2*PI*f/SR;
    float pulse=powf(.5f+.5f*sinf(ph),6.f);put(i0+i,amp*pulse*sinf(PI*u/.25f)*.5f,pan);}
}
// ---------------- the ferry ----------------
struct ShipKey{float t,d,x;};
vector<ShipKey> keys;
ShipKey shipAt(float t){
  if(keys.empty())return {t,1000,0};
  for(size_t i=1;i<keys.size();i++)if(keys[i].t>=t){auto a=keys[i-1],b=keys[i];float u=(t-a.t)/max(1e-4f,b.t-a.t);return {t,a.d+(b.d-a.d)*u,a.x+(b.x-a.x)*u};}
  return keys.back();
}
float fogGain(float d){return expf(-(.012f*d+.035f*max(0.f,d-50.f)));}  // sound carries further than light
void horn(float t,float dur,float amp){
  // a two-tone marine horn, rich in harmonics, filtered by distance, with a long echo off the far shore
  for(auto [delay,g,lpf]:{std::tuple{0.f,1.f,1.f},std::tuple{.95f,.28f,.6f},std::tuple{1.85f,.12f,.4f}}){
    int i0=int((t+delay)*SR);
    ShipKey k=shipAt(t);float dist=k.d,gain=amp*g*60.f/(dist+20.f);   // horns carry through fog; distance shows in the filter
    LP lp1(1600*lpf*(40.f/(dist+20.f))+250),lp2(1600*lpf*(40.f/(dist+20.f))+250);
    float p1=0,p2=0;
    for(int i=0;i<int(SR*(dur+.6f));i++){
      float u=i/float(SR);
      float env=sat(u/.09f)*(u<dur?1.f:expf(-(u-dur)/.12f));
      float vib=1+.003f*sinf(u*29);
      p1+=2*PI*112*vib/SR;p2+=2*PI*141*vib/SR;
      float s=0;for(int h=1;h<9;h++)s+=(sinf(p1*h)+.8f*sinf(p2*h))/h;
      float v=lp2(lp1(s))*gain*env;
      float pan=max(-.6f,min(.6f,-k.x/max(10.f,dist)*3));
      put(i0+i,v,pan+.15f*(delay>0?(delay>1?-1:1):0));
    }
  }
}
int main(int argc,char**argv){
  if(argc<3)return 2;
  FILE*f=fopen(argv[1],"r");char line[256];
  vector<pair<float,string>> ev;
  while(fgets(line,sizeof line,f)){
    float t;char name[64];float d=0,x=0;
    int n=sscanf(line,"%f,%63[^,\n],%f,%f",&t,name,&d,&x);
    if(n>=2){if(string(name)=="ship")keys.push_back({t,d,x});else ev.push_back({t,name});}
  }
  fclose(f);
  // ---------------- beds ----------------
  {
    LP lpA(5000),lpB(5000),hpA(900),hpB(900),lap(260),lap2(260);
    BP engA(48,2.f),engB(96,2.f);float ph=0;
    for(int i=0;i<N;i++){
      float t=i/float(SR);
      // rain: high hiss, slightly different per side
      float a=wn(),b=wn();float ra=lpA(a)-hpA(lpA.y),rb=lpB(b)-hpB(lpB.y);
      L[i]+=ra*.13f;R[i]+=rb*.13f;
      // harbour lapping against the quay wall, slow and uneven
      float m=.5f+.5f*sinf(t*2.1f+1.3f*sinf(t*.7f));
      float w=lap2(lap(wn()))*m*m*2.2f;L[i]+=w;R[i]+=w*.8f;
      // the ferry's diesel: a low pulsing thrum, fading with distance, returning at the end
      ShipKey k=shipAt(t);
      float g=fogGain(k.d)*40.f/(k.d+12.f);
      ph+=2*PI*7.2f/SR;
      float pulse=.6f+.4f*powf(.5f+.5f*sinf(ph),3.f);
      float e=(engA(wn())*3.f+engB(wn())*1.5f)*pulse*g*.9f;
      float pan=max(-.5f,min(.5f,-k.x/max(10.f,k.d)*3));
      put(i,e,pan);
    }
  }
  // drops: fine ticks everywhere, fatter plinks in the puddle in front of us
  for(int k=0;k<int(55*DUR);k++)tick(DUR*rnd(),2500+4500*rnd(),.004f+.004f*rnd(),.025f+.03f*rnd(),wn()*.9f,.2f);
  for(int k=0;k<int(7*DUR);k++)tick(DUR*rnd(),700+1100*rnd(),.02f+.02f*rnd(),.05f+.05f*rnd(),wn()*.4f,.35f);
  // ---------------- events ----------------
  for(auto&[t,n]:ev){
    if(n=="horn_long")horn(t,2.1f,.55f);
    else if(n=="horn")horn(t,.34f,1.f);
    else if(n=="step_far")step(t,.18f+.1f*(t-1.4f),-.75f);
    else if(n=="step")step(t,.42f,-.45f);
    else if(n=="splash")splash(t,.7f,-.25f);
    else if(n=="step_small"){step(t,.25f,-.3f);burst(t+.01f,1500,.7f,.06f,.25f,-.3f);}
    else if(n=="scuff")scuff(t,.62f,.22f,-.25f);
    else if(n=="scuff_back")scuff(t,.5f,.18f,-.25f);
    else if(n=="toe"){creak(t,.08f,-.3f);creak(t+.12f,.06f,-.35f);}
  }
  // ---------------- a low pad when the lights come back ----------------
  {
    float fr[]={73.42f,110.f,146.83f,220.f,277.18f};float ph[5]={0};
    for(int i=int(8.6f*SR);i<N;i++){
      float t=i/float(SR),env=sat((t-8.6f)/2.2f);env*=env;
      float s=0;for(int k=0;k<5;k++){ph[k]+=2*PI*fr[k]*(1+.0015f*sinf(t*.8f+k))/SR;s+=sinf(ph[k])*(k<2?1.f:.5f);}
      put(i,s*env*.06f,0);
    }
  }
  // fade out with the picture, normalise to -1.5 dBFS
  float peak=0;
  for(int i=0;i<N;i++){float t=i/float(SR);float g=min(1.f,t/.4f)*min(1.f,(DUR-t)/.8f);L[i]*=g;R[i]*=g;peak=max(peak,max(fabsf(L[i]),fabsf(R[i])));}
  float norm=.84f/peak;
  FILE*o=fopen(argv[2],"wb");
  auto w32=[&](uint32_t v){fwrite(&v,4,1,o);};auto w16=[&](uint16_t v){fwrite(&v,2,1,o);};
  fwrite("RIFF",1,4,o);w32(36+N*4);fwrite("WAVEfmt ",1,8,o);w32(16);w16(1);w16(2);w32(SR);w32(SR*4);w16(4);w16(16);
  fwrite("data",1,4,o);w32(N*4);
  for(int i=0;i<N;i++){int16_t a=int16_t(max(-1.f,min(1.f,L[i]*norm))*32767),b=int16_t(max(-1.f,min(1.f,R[i]*norm))*32767);fwrite(&a,2,1,o);fwrite(&b,2,1,o);}
  fclose(o);
  fprintf(stderr,"peak before normalise %.3f\n",peak);
}
