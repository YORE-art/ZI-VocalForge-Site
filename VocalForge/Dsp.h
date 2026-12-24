#pragma once
#include "Params.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace vf {
constexpr double pi=3.14159265358979323846;
inline double amp(double x){return std::exp(x*.1151292546497023);}
inline double db(double x){return 8.685889638065037*std::log(std::max(x,1e-12));}
inline double soft(double x,double k){return k<=0?std::max(x,0.):x<=-k*.5?0:x>=k*.5?x:(x+k*.5)*(x+k*.5)/(2*k);}
// Stable stage IDs: 0 Low, 1 Mid, 2 High, 3 Master, 4 Body, 5 Presence.
inline constexpr int bandBase(int b){return b==4?94:b==5?108:8+b*9;}
inline constexpr int bandCurve(int b){return b==4?103:b==5?117:42+b*5;}
inline constexpr int soloForBand(int b){return b==4?4:b==5?5:b+1;}
inline constexpr int bandForSolo(int s){return s==4?4:s==5?5:s-1;}
// Original analytic contour: smooth gain below the limiting knee, progressively
// decreasing slope above the mid/master knee. The pictured preset supplies
// reference target values, not the proprietary interpolation implementation.
inline constexpr int contourBase(int b){return 131+6*b;}
inline constexpr int contourControl(int b){return 161+4*b;}
inline constexpr int contourNode(int b,int n){return 177+16*b+2*n;}
inline double nodeX(const Params& p,int b,int n){
 const double anchors[]={-72,-54,-36,-18,-6,0,6,12};
 if(n==0||n==7)return anchors[n];
 return std::clamp(p[contourNode(b,n)],(anchors[n-1]+anchors[n])*.5+.1,(anchors[n]+anchors[n+1])*.5-.1);
}
inline bool contour(const Params& p){return p[130]>.5&&p[92]<.5;}
inline double contourGain(const Params& p,int band,double x){
 const double knee=band==3?p[35]:p[bandBase(band)+2];
 const double d=x-knee;
 if(band==0||band==2){
  if(d>=0)return -d;
  const double u=std::exp(d*.05756462732485114);
  return 40*std::log10(1+(band==0?.48:.85)*(1-u));
 }
 if(d<=0)return 0;
 const double range=band==1?8.2:3.55;
 const double tau=band==1?8.2:7.0;
 return range*(-std::expm1(-d/tau))-d;
}
inline Params contourPreset(Params p=defaults()){
 p[1]=200;p[2]=3000;p[3]=0;p[4]=100;p[5]=0;p[6]=18;p[7]=0;p[71]=100;
 p[63]=1;p[64]=2;p[65]=0;p[74]=0;p[130]=1;p[155]=20;p[156]=0;
 p[92]=p[93]=0;p[72]=0;p[73]=100;p[91]=4;p[90]=0;
 for(int b=0;b<4;++b){int i=contourBase(b);for(int j=0;j<6;++j)p[i+j]=specs[i+j].def;p[bandCurve(b)]=0;}
 for(int b=0;b<3;++b){int i=bandBase(b);p[i]=-72;p[i+1]=1;p[i+2]=b==1?-3.9:0;p[i+3]=b==1?4:20;p[i+4]=2;p[i+5]=b==0?137.48:85.53;p[i+6]=b==1?0:100;p[i+7]=b==0?5.6:b==1?0:2.9;p[i+8]=b==0?0:b==1?138:100;}
 p[35]=0;p[36]=4;p[37]=2;p[38]=85.53;p[39]=20;p[40]=100;
 for(int i:{41,66,67,68,69,70,75,76,77,78,79,80,81,84,85,86,88,89})p[i]=0;
 p[82]=1;for(int i=122;i<=129;++i)p[i]=0;
 return p;
}
inline double gain(const Params& p,int band,double x){
 if(contour(p)&&band<4&&p[bandCurve(band)]<.5){
  double g=contourGain(p,band,x);if(p[contourControl(band)+3]<.5)return g;
  int i=0;while(i<6&&x>nodeX(p,band,i+1))++i;
  double a=nodeX(p,band,i),z=nodeX(p,band,i+1),t=std::clamp((x-a)/(z-a),0.,1.);
  return g+(1-t)*p[contourNode(band,i)+1]+t*p[contourNode(band,i+1)+1];
 }
 int base=bandBase(band),mode=bandCurve(band);
 if(p[mode]>.5){
   double g=0; const auto a=p[mode+1],b=p[mode+2],c=p[mode+3],d=p[mode+4];
   if(x>-72)g=x<-54?a*(x+72)/18:x<-36?a+(b-a)*(x+54)/18:x<-18?b+(c-b)*(x+36)/18:x<=0?c+(d-c)*(x+18)/18:d+std::clamp((d-c)/18,-1.,1.)*x;
   return std::clamp(g,-60.,p[6]);
 }
 double ut=band==3?-72:p[base],ur=band==3?1:p[base+1],dt=band==3?p[35]:p[base+2],dr=band==3?p[36]:p[base+3];
 return std::min(p[6],soft(ut-x,p[7])*(1-1/ur))*std::clamp((x+72)/18,0.,1.)-soft(x-dt,p[7])*(1-1/dr);
}
// Dynamic Macro: independent sound profiles, not a wet/dry multiplier.
// Thresholds are dBFS; ratios interpolate from unity. Keep input/output
// and engine quality independent; manual settings are retained in the host.
struct MacroBand {double up,ur,down,dr,sat,attack,release;};
struct MacroProfile {MacroBand bands[3]; double master,ratio,sat,limit,knee,makeup;};
inline constexpr MacroProfile profiles[]={
 {{{-36,1.35,-20,2.4,6,12,150},{-35,1.45,-23,2.4,4,15,155},{-42,1.15,-29,3.8,2,4,110}},-29.5,2,5,4,10,2.5},
 {{{-35,1.6,-23,3.2,8,7,110},{-32,2.0,-25,3.2,7,8,100},{-39,1.4,-27,4,4,3,95}},-30,2.5,7,5,7,3.5},
 {{{-40,1.15,-22,2.7,1,8,120},{-36,1.5,-21,2.2,2,13,125},{-39,1.3,-25,2.5,2,5,100}},-26,1.8,2,3,8,2},
 {{{-44,1.1,-19,1.6,1,18,180},{-42,1.2,-19,1.6,1,20,180},{-46,1.05,-24,2,0,8,140}},-23,1.4,1,1.5,12,1}
};
inline double lerp(double a,double b,double t){return a+(b-a)*t;}
inline double smoothstep(double lo,double hi,double x){double t=std::clamp((x-lo)/(hi-lo),0.,1.);return t*t*(3-2*t);}
inline double coeff(double ms,double sr){return std::exp(-1/(ms*.001*sr));}
// Static low-level protection, also applied to custom upward curves. No gate
// or suppression of the original audio: only reduce added gain.
inline double upwardGuard(double bandDb,double fullDb){return smoothstep(-66,-46,bandDb)*smoothstep(-65,-45,fullDb);}
inline double adaptiveCurve(const Params& p,int band,double x){
 const double g=gain(p,band,x);
 return g>0?g*smoothstep(-66,-46,x):g;
}
inline Params baseEffective(const Params& src){
 Params p=src;int style=std::clamp(int(src[72]),0,4);if(!style)return p;
 const auto& m=profiles[style-1];double t=std::pow(std::clamp(src[73]*.01,0.,1.),1.25);
 p[4]=p[40]=p[71]=100; p[6]=m.limit*t;p[7]=m.knee;
 for(int b=0;b<3;++b){int i=8+9*b;const auto& v=m.bands[b];
  p[42+5*b]=0;p[i]=lerp(-60,v.up,t);p[i+1]=lerp(1,v.ur,t);
  p[i+2]=lerp(-5,v.down,t);p[i+3]=lerp(1,v.dr,t);
  p[i+4]=v.attack;p[i+5]=v.release;p[i+6]=v.sat*t;p[i+7]=0;p[i+8]=100;
 }
 if(src[83]>.5){
   p[14]*=.7;p[23]*=.65;p[32]*=.15;
   p[27]=1+(p[27]-1)*.55;
   p[84]=std::clamp(src[84],0.,100.)*t;
   p[85]=std::clamp(src[85],0.,100.)*t;
 }
 p[57]=0;p[35]=lerp(-8,m.master,t);p[36]=lerp(1,1.5,t);
 p[37]=15;p[38]=120;p[39]=0;p[75]=m.makeup*t;p[76]=1;
 return p;
}
inline Params effective(const Params& src){
 auto p=baseEffective(src);if(src[77]<.5)return p;
 // Calibration changes only the Master threshold. Offset is not baked
 // into Macro-to-Manual, and is ignored in custom-curve or neutral mode.
 if(p[57]<.5&&p[36]>1.001)p[35]=std::clamp(p[35]+src[89],specs[35].min,specs[35].max);
 return p;
}
inline Params commitMacro(const Params& src){auto p=baseEffective(src);p[72]=0;return p;}
inline double macroMakeup(const Params& p){int style=std::clamp(int(p[72]),0,4);return style?profiles[style-1].makeup*std::pow(std::clamp(p[73]*.01,0.,1.),1.25):p[75];}
// Two parameter banks: Advanced is the original host bank, Simple is
// generated from an independent profile. Only quality and Master calibration
// are shared. The nonlinear knob mapping is exclusive to Simple.
inline constexpr int simpleBandOffset(bool five,int b){return five?125+(b>=4?b-1:b):122+b;}
inline Params activeSource(const Params& src){
 if(int(src[62])!=6){auto p=src;p[72]=0;if(p[92]<.5&&p[41]>3)p[41]=0;return p;}
 if(int(src[91])==4&&src[93]<.5){auto p=contourPreset();for(int i:{62,63,64,65,77,89,159})p[i]=src[i];p[4]=src[73];p[5]=src[90];p[73]=src[73];p[90]=src[90];for(int b=0;b<3;++b){p[bandBase(b)+2]=std::clamp(p[bandBase(b)+2]+src[122+b],-72.,0.);p[122+b]=src[122+b];}return p;}
 auto p=defaults();
 for(int i:{62,63,64,65,77,89})p[i]=src[i];
 p[5]=src[90];p[72]=std::min(3.,src[91])+1;p[92]=src[93];
 // Convert the UI amount to the legacy curve domain, so 50% is
 // approximately 71% of the full dynamics, rather than 42%.
 p[73]=100*std::pow(std::clamp(src[73]*.01,0.,1.),.40);
 auto result=commitMacro(p);
 const double strength=std::sqrt(std::clamp(src[73]*.01,0.,1.));
 // Density from peak control rather than lifting the entire mid band.
 // Scale every change to zero at zero intensity; keep Master unchanged.
 result[17]-=3.0*strength;
 result[18]=1+(result[18]-1)*.70;
 result[19]-=4.0*strength;
 result[20]+=0.55*strength;
 result[21]=12;result[22]=130;
 // A mildly stronger low-band curve; protect upper harmonics from
 // excessive attenuation rather than introducing a brightness EQ.
 result[8]+=2.0*strength;result[9]=1;
 result[10]-=2.0*strength;result[11]+=.15*strength;
 result[15]=0;
 result[28]+=2.0*strength;result[29]=1+(result[29]-1)*.85;
 result[84]=result[85]=0;
 result[14]=result[23]=result[32]=0;result[75]=result[76]=0;
 if(result[92]>.5){
   // Body has its own curve, independent from the boxiness-prone Mid.
   for(int j=0;j<9;++j){result[94+j]=result[17+j];result[108+j]=result[26+j];}
   result[94]+=5*strength;result[95]+=.35*strength;
   result[96]+=2*strength;result[97]=1+(result[97]-1)*.85;
   result[98]=18;result[99]=165;result[101]=0;
   result[17]-=2*strength;result[18]=1+(result[18]-1)*.65;
   result[19]-=2*strength;result[20]+=.20*strength;
   result[109]=1+(result[109]-1)*.65;
   result[110]+=1*strength;result[111]=1+(result[111]-1)*.90;
   result[112]=5;result[113]=100;result[114]=0;
 }
 // A user-triggered band analysis shifts both thresholds together; ratios,
 // timing, gain and crossovers stay untouched. Keep zero intensity neutral.
 if(strength>0){for(int b:{0,1,2,4,5}){if(b>=4&&result[92]<.5)continue;int i=bandBase(b);double d=src[simpleBandOffset(result[92]>.5,b)];result[i]=std::clamp(result[i]+d,-72.,0.);result[i+2]=std::clamp(result[i+2]+d,-72.,0.);}}
 return result;
}
inline Params applySimple(const Params& src){
 auto p=commitMacro(activeSource(src));p[62]=0;
 p[73]=src[73];p[90]=src[90];p[91]=src[91];p[93]=src[93];for(int i=122;i<=129;++i)p[i]=src[i];return p;
}
// Peak-based output adjustment is a static trim recommendation, never a limiter.
inline double outputRecommendation(double peak,double current){
 return std::clamp(current-3.-db(peak),specs[90].min,specs[90].max);
}
struct Stereo{double l=0,r=0; Stereo operator+(Stereo b)const{return {l+b.l,r+b.r};} Stereo operator*(double x)const{return {l*x,r*x};}};
inline Stereo mix(Stereo a,Stereo b,double t){return a*(1-t)+b*t;}
struct Biquad {
 double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
 void set(double a,double b,double c,double d,double e,double f){b0=a/d;b1=b/d;b2=c/d;a1=e/d;a2=f/d;}
 double run(double x){double y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;return y;}
};
struct Split{
 Biquad lo1,lo2,hi1,hi2;bool steep=true;
 void configure(double f,double sr,bool use24=true){steep=use24;double w=2*pi*std::min(f,.45*sr)/sr,c=std::cos(w),a=std::sin(w)*(steep?.7071067811865476:1.);
 lo1.set((1-c)/2,1-c,(1-c)/2,1+a,-2*c,1-a);lo2.set((1-c)/2,1-c,(1-c)/2,1+a,-2*c,1-a);
 hi1.set((1+c)/2,-1-c,(1+c)/2,1+a,-2*c,1-a);hi2.set((1+c)/2,-1-c,(1+c)/2,1+a,-2*c,1-a);}
 std::array<double,2> run(double x){return steep?std::array<double,2>{lo2.run(lo1.run(x)),hi2.run(hi1.run(x))}:std::array<double,2>{lo1.run(x),-hi1.run(x)};}
};
// Complementary symmetric FIR bands. The two filtered outputs and
// delayed input are differenced so recombination is a pure sample delay.
struct LinearSplit {
 static constexpr int taps=1025, delay=(taps-1)/2;
 std::array<double,taps> low{},high{},history{};int at=0;double last1=-1,last2=-1,lastRate=-1;
 void configure(double f1,double f2,double sr){
  if(f1==last1&&f2==last2&&sr==lastRate)return;last1=f1;last2=f2;lastRate=sr;
  auto kernel=[&](auto& h,double fc){double r=std::min(fc/sr,.45),sum=0;for(int n=0;n<taps;++n){int k=n-delay;double w=.42-.5*std::cos(2*pi*n/(taps-1))+.08*std::cos(4*pi*n/(taps-1));h[n]=w*(k==0?2*r:std::sin(2*pi*r*k)/(pi*k));sum+=h[n];}for(auto& x:h)x/=sum;};
  kernel(low,f1);kernel(high,f2);
 }
 void reset(){history.fill(0);at=0;}
 std::array<double,3> run(double x){history[at]=x;double l=0,h=0;int pos=at;for(int k=0;k<taps;++k){l+=low[k]*history[pos];h+=high[k]*history[pos];if(--pos<0)pos=taps-1;}double dry=history[(at+taps-delay)%taps];if(++at==taps)at=0;return {l,h-l,dry-h};}
};
// Every earlier band receives the all-pass sum of every later split.
 // The five bands sum to a magnitude-flat cascade of four LR4 all-passes.
 struct FiveSplit {
  Split split[4],comp[4][4];
  void configure(double sr){const double f[]={88,350,2500,6500};for(int i=0;i<4;++i){split[i].configure(f[i],sr);for(int j=0;j<i;++j)comp[j][i].configure(f[i],sr);}}
  std::array<double,5> run(double x){std::array<double,5> y{};for(int i=0;i<4;++i){auto s=split[i].run(x);y[i]=s[0];x=s[1];}
   y[4]=x;for(int j=0;j<4;++j)for(int i=j+1;i<4;++i){auto z=comp[j][i].run(y[j]);y[j]=z[0]+z[1];}return y;}
 };
struct EQ{Biquad l,r;void configure(double f,double g,int type,double sr){
 double A=std::pow(10.,g/40),w=2*pi*std::min(f,.45*sr)/sr,c=std::cos(w),s=std::sin(w),t=std::sqrt(2*A)*s;
 double b0,b1,b2,d0,d1,d2;
 if(type==0){double a=s/1.6;b0=1+a*A;b1=-2*c;b2=1-a*A;d0=1+a/A;d1=-2*c;d2=1-a/A;}
 else if(type==1){b0=A*((A+1)-(A-1)*c+t);b1=2*A*((A-1)-(A+1)*c);b2=A*((A+1)-(A-1)*c-t);d0=(A+1)+(A-1)*c+t;d1=-2*((A-1)+(A+1)*c);d2=(A+1)+(A-1)*c-t;}
 else {b0=A*((A+1)+(A-1)*c+t);b1=-2*A*((A-1)+(A+1)*c);b2=A*((A+1)+(A-1)*c-t);d0=(A+1)-(A-1)*c+t;d1=2*((A-1)-(A+1)*c);d2=(A+1)-(A-1)*c-t;}
 l.set(b0,b1,b2,d0,d1,d2);r.set(b0,b1,b2,d0,d1,d2);}
 Stereo run(Stereo x){return {l.run(x.l),r.run(x.r)};}
};
// Two frequency-selective detectors with dynamically smoothed bell cuts.
// Dry signal remains untouched when strength is zero. No linear-phase delay.
struct DeHarsh {
 Biquad detector[2][2]; EQ cuts[2]; double sr=48000,fast=0,slow=0,full=0;
 double power[2]{},baseline[2]{-30,-30},reduction[2]{},applied[2]{};
 unsigned tick=0;
 void prepare(double rate){*this=DeHarsh{};sr=rate;fast=coeff(4,sr);slow=coeff(100,sr);
  for(int b=0;b<2;++b){double f=std::min(b?7100.:3650.,sr*.40),w=2*pi*f/sr,a=std::sin(w)/1.8;
   for(auto& d:detector[b])d.set(a,0,-a,1+a,-2*std::cos(w),1-a);
   cuts[b].configure(f,0,0,sr);}
 }
 Stereo run(Stereo x,double amount){
  double e=std::max(x.l*x.l,x.r*x.r);full=e+(full-e)*fast;double level=db(std::sqrt(full));
  for(int b=0;b<2;++b){double l=detector[b][0].run(x.l),r=detector[b][1].run(x.r),pow=std::max(l*l,r*r);
   power[b]=pow+(power[b]-pow)*fast;
   double ratio=db(std::sqrt(power[b]/std::max(full,1e-14)));
   double gate=smoothstep(-48,-24,level);
   if(level>-48)baseline[b]+=(std::clamp(ratio,-45.,0.)-baseline[b])*(1-slow)*.15;
   double absolute=smoothstep(b?-16.:-12.,b?-4.:-2.,ratio);
   double excess=smoothstep(3,14,ratio-baseline[b]);
   double target=amount*gate*std::max(absolute,.55*excess)*(b?4.:3.);
   double k=target>reduction[b]?fast:slow;reduction[b]=target+(reduction[b]-target)*k;
   if((tick&15)==0){applied[b]=reduction[b];cuts[b].configure(std::min(b?7100.:3650.,sr*.40),-applied[b],0,sr);}
  }
  ++tick;for(auto& filter:cuts)x=filter.run(x);return x;
 }
 double gr()const{return reduction[0]+reduction[1];}
};
template<int N> struct Ring{std::array<Stereo,N> v{}; Stereo run(Stereo x,uint64_t pos,int d){v[pos&(N-1)]=x;return v[(pos-d)&(N-1)];}};
struct FIR{int n=1,order=0;std::array<double,129> h{};
 void configure(int k){n=k;order=16*n;double sum=0;for(int i=0;i<=order;++i){double z=(i-order/2.)/n,w=.42-.5*std::cos(2*pi*i/order)+.08*std::cos(4*pi*i/order);h[i]=w*(std::abs(z)<1e-9?1:std::sin(pi*z)/(pi*z))/n;sum+=h[i];}for(int i=0;i<=order;++i)h[i]/=sum;}
};
// Both shapers have unity small-signal slope; adaptive coloration is
// symmetric (no intentional DC) and milder in the upper band.
inline double shape(double x,double d,double morph,int band){
 if(morph<=0)return std::atan(x*d)/d;
 double q=d*(band==0?.85:(band==1||band==4)?.72:(band==2||band==5)?.40:.55);
 q=std::max(1.,q);
 double modern=std::tanh(x*q)/q;
 return morph>=1?modern:lerp(std::atan(x*d)/d,modern,morph);
}
inline double contourSat(double x,double amount,double ceilDb){if(amount<=0)return x;double ceiling=amp(ceilDb),start=ceiling*(1-.5*std::clamp(amount*.01,0.,1.)),a=std::abs(x);if(a<=start)return x;double span=std::max(1e-9,ceiling-start);return std::copysign(start+span*std::tanh((a-start)/span),x);}
struct OS{std::array<double,64> in{};std::array<double,256> out{};
 double run(double x,double sat,uint64_t frame,const FIR& f,double morph,int band,bool ref=false,double ceiling=0,bool typeB=false){double w=sat*.01,d=1+9*w;auto sh=[&](double v){if(!ref)return shape(v,d,morph,band);if(!typeB||sat<=0)return contourSat(v,sat,ceiling);double c=amp(ceiling),start=c*(1-.5*std::clamp(w,0.,1.)),a=std::abs(v);if(a<=start)return v;double span=std::max(1e-9,c-start),z=(a-start)/span;return std::copysign(start+span*z/std::sqrt(1+z*z),v);};if(f.n==1)return ref?sh(x):x*(1-w)+w*sh(x);
 int p=frame&63;in[p]=x;double dec=0;
 for(int j=0;j<f.n;++j){double inter=0;int k=0;for(int h=j;h<=f.order;h+=f.n)inter+=f.h[h]*in[(p-k++)&63];int op=(frame*f.n+j)&255;out[op]=sh(inter*f.n);
 if(j==0)for(int h=0;h<=f.order;++h)dec+=f.h[h]*out[(op-h)&255];}
 return ref?(sat>0?dec:in[(p-16)&63]):in[(p-16)&63]*(1-w)+dec*w;}
};
struct Stage{
 Ring<32768> look; Ring<64> dryDelay; OS left,right;
 double env=0,gdb=0,level=-240; Stereo dry,out;
 double attack=0,release=0,classic=0,releaseAlt=0,sustainCoeff=0,altGain=0,mainGain=0,contourPeak=0,contourPower=0,rmsWindow=0;
 double rms=0,slow=0,peakHold=0,up=0,down=0,adaptiveLevel=-240,rmsLevel=-240;
 double rmsCoeff=0,slowCoeff=0,peakCoeff=0,upAttack=0,upRelease=0,fastRelease=0,slowRelease=0;
 void reset(){look.v.fill({});dryDelay.v.fill({});left.in.fill(0);left.out.fill(0);right.in.fill(0);right.out.fill(0);
  env=gdb=classic=rms=slow=peakHold=up=down=altGain=mainGain=contourPeak=contourPower=0;level=adaptiveLevel=rmsLevel=-240;dry=out={};}
 void configure(const Params&p,int b,double sr){int i=b==3?37:bandBase(b)+4;
  attack=coeff(p[i],sr);release=coeff(p[i+1],sr);
  if(contour(p)&&b<4){int j=contourBase(b);
   attack=coeff(p[i]*(.7+.15*p[j+4]),sr);release=coeff(p[i+1]*(.55+.15*p[j+5]),sr);
   releaseAlt=p[j+2]>0?coeff(p[j+2]*(.7+.15*p[j+4]),sr):0;
   sustainCoeff=p[j+1]>0?coeff(p[j+1],sr):0;rmsWindow=coeff(std::max(.1,p[j+1]),sr);
  }
  // RMS window is longer at bass frequencies to avoid audio-rate gain modulation.
  rmsCoeff=coeff(b==0?30:b==2?9:16,sr);slowCoeff=coeff(160,sr);peakCoeff=coeff(b==0?35:18,sr);
  upAttack=coeff(std::max(22.,p[i]*2.),sr);upRelease=coeff(std::max(12.,p[i]*.8),sr);
  fastRelease=coeff(std::max(10.,p[i+1]*.45),sr);slowRelease=coeff(p[i+1]*1.65,sr);
 }
 void detect(Stereo x,const Params&p,int b){
  double peak=std::max(std::abs(x.l),std::abs(x.r));
  if(contour(p)&&b<4){
   int j=contourBase(b);double pre=amp(p[j]);double detected=peak*pre;
   contourPeak=std::max(detected,contourPeak*sustainCoeff);env=contourPeak;if(p[contourControl(b)+1]>.5){double energy=.5*(x.l*x.l+x.r*x.r)*pre*pre;contourPower=energy+(contourPower-energy)*rmsWindow;env=std::sqrt(std::max(0.,contourPower));}
   double t=gain(p,b,db(env));mainGain=t+(mainGain-t)*(t<mainGain?attack:release);
   altGain=t+(altGain-t)*(t<altGain?attack:releaseAlt);
   classic=p[j+2]>0?.65*mainGain+.35*altGain:mainGain;
   double power=std::max(x.l*x.l,x.r*x.r);rms=power+(rms-power)*rmsCoeff;slow=power+(slow-power)*slowCoeff;
   rmsLevel=db(std::sqrt(2*rms));adaptiveLevel=db(env);peakHold=env;return;
  }
  env=peak+(env-peak)*(peak>env?attack:release);
  double t=gain(p,b,db(env));classic=t+(classic-t)*(t<classic?attack:release);
  double power=std::max(x.l*x.l,x.r*x.r);
  rms=power+(rms-power)*rmsCoeff;slow=power+(slow-power)*slowCoeff;
  peakHold=std::max(peak,peakHold*peakCoeff);
  rmsLevel=db(std::sqrt(2*rms)); // sine peak-equivalent calibration
  const double peakDb=db(peakHold);
  const double crest=std::max(0.,peakDb-rmsLevel);
  const double peakWeight=lerp(.20,.65,smoothstep(2.,14.,crest));
  adaptiveLevel=lerp(rmsLevel,peakDb,peakWeight);
 }
 void adaptiveGain(const Params&p,int b,double fullDb,double relief=0){
  if(contour(p)&&b<4){up=std::max(0.,classic);down=std::min(0.,classic);return;}
  // Separate gain directions: upward gain engages gently but retreats
  // quickly as louder material arrives. Downward release is program dependent.
  double u=std::max(0.,gain(p,b,rmsLevel))*upwardGuard(rmsLevel,fullDb);
  double d=std::min(0.,gain(p,b,adaptiveLevel));
  d=std::min(0.,d+relief);
  const double sustained=smoothstep(-13.,-2.,db(std::sqrt(2*slow))-rmsLevel);
  const double rc=lerp(fastRelease,slowRelease,sustained);
  up=u+(up-u)*(u>up?upAttack:upRelease);
  down=d+(down-d)*(d<down?attack:rc);
 }
 void render(Stereo x,const Params&p,int b,uint64_t frame,int delay,const FIR&f,double morph,double linkedDown=0){
  gdb=lerp(classic,up+down+linkedDown,morph);
  level=lerp(db(env),adaptiveLevel,morph);
  int i=bandBase(b)+6;double sat=b==3?p[39]:p[i],trim=b==3?0:p[i+1],width=b==3?1:p[i+2]*.01,g=amp(gdb+trim);
  auto d=look.run(x,frame,delay);dry=dryDelay.run(d,frame,f.n>1?16:0);
  if(contour(p)&&b<4){int j=contourBase(b),mode=int(p[contourControl(b)]);gdb=mode==0?classic:0;level=db(env);g=amp(gdb+p[j]+(b==3?p[156]:trim));bool typeB=p[contourControl(b)+2]>.5;double l=left.run(d.l*g,sat,frame,f,0,b,true,p[j+3],typeB),r=right.run(d.r*g,sat,frame,f,0,b,true,p[j+3],typeB);if(b==3)width=p[160]*.01;double m=(l+r)*.5,side=(l-r)*.5*width;out=mode==2?Stereo{}:mode==3?dry:Stereo{m+side,m-side};return;}
  if(p[83]>.5){
   const double crest=std::max(0.,db(peakHold)-rmsLevel);
   sat*= ((b==2||b==5)?.4:b==3?.55:1.)*(1-.45*smoothstep(8.,20.,crest));
  }
  double l=left.run(d.l*g,sat,frame,f,morph,b),r=right.run(d.r*g,sat,frame,f,morph,b),m=(l+r)*.5,s=(l-r)*.5*width;out={m+s,m-s};
 }
};
class Engine{
 Params p=defaults(),target=defaults(),source=defaults(); double makeup=0,makeupTarget=0,smoothing=.001; double sr=48000,ig=1,og=1,igDb=0,ogDb=0,morph=0,autoMakeup=0,slowGainCoeff=0; int64_t key=-1;int delay0=0,delay1=0,delay2=0,lat=0;uint64_t frame=0;FIR fir;
 Split a[2],b[2],c[2];Biquad lowcut[2];FiveSplit fiveSplit[2];bool five=false; Ring<65536> solo,outputDelay; Ring<65536> reference;LinearSplit linear[2];Ring<2048> linearLegacyDelay;bool linearActive=false;
 DeHarsh deharsh;
 double matchDry=0,matchWet=0,matchDb=0,dryMatchDb=0,audDry=0,audDelta=0;
 public: double inPeak=0,outPeak=0,harshGR=0,matching=0;
 Stereo preMaster{};double masterRelief=0; private:
 double fade=1,amount=1; double crossLo=88,crossHi=2500;bool refMode=false; double filterCoeff=0;public: std::array<Stage,6> stages;
 void prepare(double rate){sr=rate;deharsh.prepare(sr);matchDry=matchWet=matchDb=dryMatchDb=audDry=audDelta=0;smoothing=1-coeff(25,sr);slowGainCoeff=1-coeff(350,sr);filterCoeff=1-coeff(50,sr);autoMakeup=0;key=-1;frame=0;fade=1;amount=p[71]*.01; for(int i=0;i<2;++i){a[i]=Split{};b[i]=Split{};c[i]=Split{};lowcut[i]=Biquad{};fiveSplit[i]=FiveSplit{};fiveSplit[i].configure(sr);}set(source,true);}
 void set(const Params& q,bool allowLatency){bool changed=q!=source||key<0;source=q;target=effective(q);makeupTarget=macroMakeup(q);bool requestedFive=target[92]>.5;bool requestedRef=contour(target);bool topologyChange=key>=0&&(five!=requestedFive||refMode!=requestedRef);five=requestedFive;refMode=requestedRef;
 if(key<0){p=target;makeup=makeupTarget;igDb=p[3];ogDb=p[5];morph=p[74];crossLo=p[1];crossHi=p[2];}else{for(int i=1;i<=paramCount;++i){bool dyn=(i>=94&&i<=102&&i!=98&&i!=99)||(i>=108&&i<=116&&i!=112&&i!=113)||i==84||i==85||i==4||i==6||i==7||i==40||i==71||(i>=8&&i<=39&&i!=12&&i!=13&&i!=21&&i!=22&&i!=30&&i!=31&&i!=37&&i!=38);if(!dyn)p[i]=target[i];}}
 if(changed){for(int i=0;i<(five?6:4);++i)stages[i].configure(p,i,sr);if(key<0||refMode)configureFilters();}
 if(topologyChange){crossLo=p[1];crossHi=p[2];for(int i=0;i<2;++i){a[i]=Split{};b[i]=Split{};c[i]=Split{};lowcut[i]=Biquad{};fiveSplit[i]=FiveSplit{};fiveSplit[i].configure(sr);}configureFilters();for(auto& lf:linear)lf.reset();linearLegacyDelay.v.fill({});for(auto& stage:stages)stage.reset();deharsh.prepare(sr);solo.v.fill({});reference.v.fill({});outputDelay.v.fill({});frame=0;fade=0;autoMakeup=matchDry=matchWet=matchDb=dryMatchDb=0;}
 const bool wantLinear=requestedRef&&p[63]>.5&&p[159]>.5;
 const int64_t k=p[63]<.5?0:1+int64_t(std::round(p[64]*10))+128*int64_t(p[65])+(refMode?1024+1024*int64_t(std::round(p[37]*10)):0)+(wantLinear?(int64_t(1)<<30):0);
 if(key<0||(allowLatency&&k!=key)){fade=key<0?1:0;key=k;linearActive=wantLinear;int n=k?1<<int(p[65]):1;fir.configure(n);int total=k?std::min(32716,int(std::round(p[64]*sr*.001))):0;if(refMode){delay0=k?std::min(32767,total):0;delay1=k?std::min(32767,int(std::round(p[37]*sr*.001))):0;delay2=0;total=delay0+delay1;}else{delay2=total/3;delay0=(total-delay2)/2;delay1=total-delay2-delay0;}lat=total+(n>1?32:0)+(linearActive?LinearSplit::delay:0);for(auto& st:stages)st.reset();for(auto& f:linear)f.reset();linearLegacyDelay.v.fill({});configureFilters();solo.v.fill({});reference.v.fill({});outputDelay.v.fill({});frame=0;}

 }
 int latency()const{return lat;}
 void configureFilters(){
  double f1=std::min(crossLo,crossHi*.8),f2=std::max(f1*1.25,crossHi);
  for(int i=0;i<2;++i){a[i].configure(f1,sr,!refMode||p[157]>.5);b[i].configure(f2,sr,!refMode||p[158]>.5);c[i].configure(f2,sr,!refMode||p[158]>.5);if(linearActive)linear[i].configure(f1,f2,sr);
   double w=2*pi*std::max(1.,p[155])/sr,co=std::cos(w),al=std::sin(w)*.7071067811865476;
   lowcut[i].set((1+co)/2,-1-co,(1+co)/2,1+al,-2*co,1-al);
  }
 }
 Stereo run(Stereo x){
  for(int i=4;i<=40;++i){if(i==5||i==12||i==13||i==21||i==22||i==30||i==31||i==37||i==38)continue;p[i]+=(target[i]-p[i])*smoothing;}
  if(five)for(int i:{94,95,96,97,100,101,102,108,109,110,111,114,115,116})p[i]+=(target[i]-p[i])*smoothing;
  p[84]+=(target[84]-p[84])*smoothing;p[85]+=(target[85]-p[85])*smoothing;p[71]+=(target[71]-p[71])*smoothing;makeup+=(makeupTarget-makeup)*smoothing;amount+=(p[71]*.01-amount)*smoothing;
  morph+=(p[74]-morph)*smoothing;igDb+=(p[3]-igDb)*smoothing;ogDb+=(p[5]-ogDb)*smoothing;
  ig=amp(igDb);og=amp(ogDb);
  // Slowly move filter coefficients, updated every 16 samples only while changed.
  if((frame&15)==0){double k=1-std::pow(1-filterCoeff,16);bool changed=false;
   auto move=[&](double& v,double t){if(std::abs(v-t)>1e-6){v+=(t-v)*k;if(std::abs(v-t)<1e-6)v=t;changed=true;}};
   if(linearActive){if(crossLo!=p[1]||crossHi!=p[2]){crossLo=p[1];crossHi=p[2];configureFilters();}}else{move(crossLo,p[1]);move(crossHi,p[2]);if(changed)configureFilters();}
  }
  if(!std::isfinite(x.l))x.l=0;if(!std::isfinite(x.r))x.r=0;
  inPeak=std::max(std::abs(x.l),std::abs(x.r));
  double inputGain=ig;x=x*inputGain;if(refMode&&p[155]>0)x={lowcut[0].run(x.l),lowcut[1].run(x.r)};Stereo bnd[6]{};if(!five&&linearActive){auto l=linear[0].run(x.l),r=linear[1].run(x.r);for(int i=0;i<3;++i)bnd[i]={l[i],r[i]};}else if(!five){auto al=a[0].run(x.l),ar=a[1].run(x.r),bl=b[0].run(al[0]),br=b[1].run(ar[0]),cl=c[0].run(al[1]),cr=c[1].run(ar[1]);bnd[0]={bl[0]+bl[1],br[0]+br[1]};bnd[1]={cl[0],cr[0]};bnd[2]={cl[1],cr[1]};}
  if(five){if(linearActive)x=linearLegacyDelay.run(x,frame,LinearSplit::delay);auto l=fiveSplit[0].run(x.l),r=fiveSplit[1].run(x.r);const int map[]={0,4,1,5,2};for(int j=0;j<5;++j)bnd[map[j]]={l[j],r[j]};}
  const int order[]={0,1,2,4,5};const int count=five?5:3;
  Stereo drySum=bnd[0]+bnd[1]+bnd[2];if(five)drySum=drySum+bnd[4]+bnd[5];
  auto dryRef=reference.run(drySum*(1/std::max(inputGain,1e-9)),frame,delay0+delay1+(fir.n>1?32:0));
  double energy=0;for(int j=0;j<count;++j){int i=order[j];stages[i].detect(bnd[i],p,i);energy+=stages[i].rms;}
  double fullDb=db(std::sqrt(2*energy));double meanDown=0;
  for(int j=0;j<count;++j){int i=order[j];stages[i].adaptiveGain(p,i,fullDb);meanDown+=stages[i].down*stages[i].rms/std::max(energy,1e-15);}
  Stereo sum{};
  for(int j=0;j<count;++j){int i=order[j];
   // Energy-weighted shared reduction closes small differences between active
   // bands. Apply only while local attenuation is already active.
   double correction=std::clamp(.15*(meanDown-stages[i].down),-1.25,1.25)*smoothstep(0.,2.,-stages[i].down);
   if(p[83]>.5){
    // Only trim dominance relative to the combined spectrum, never raise
    // a weak high band. Keep low/mid body and original crossover settings.
    double share=stages[i].rms/std::max(energy,1e-15);
    double dominance=i==0?smoothstep(.35,.8,share):(i==2||i==5)?smoothstep(.30,.75,share):0.;
    correction-=p[85]*.01*amount*dominance*(i==0?1.5:2.);
   }
   stages[i].render(bnd[i],p,i,frame,delay0,fir,morph,correction);
   bnd[i]=refMode&&p[contourControl(i)]==2?Stereo{}:mix(stages[i].dry,stages[i].out,p[4]*.01*amount);sum=sum+bnd[i];
  }
  int listen=int(p[41]);if(!five&&listen>3)listen=0;auto audition=solo.run(bnd[listen?bandForSolo(listen):0],frame,delay1+(fir.n>1?16:0));
  if(!refMode||p[84]>0)sum=deharsh.run(sum,p[83]>.5?p[84]*.01*amount:0.);harshGR=refMode&&p[84]==0?0:deharsh.gr();
  stages[3].detect(sum,p,3);
  double relief=refMode?0:p[76]*std::min(3.,-.35*meanDown);preMaster=sum;masterRelief=relief;
  stages[3].adaptiveGain(p,3,fullDb,relief);stages[3].render(sum,p,3,frame,delay1,fir,morph);
  auto out=refMode&&p[contourControl(3)]==2?Stereo{}:mix(stages[3].dry,stages[3].out,p[40]*.01*amount);
  if(listen)out=audition;
  // Slow, bounded macro makeup estimate; no noise-floor chasing, no
  // claim of integrated LUFS normalization. Manual mode retains output trim.
  double desired=std::min(makeup,std::max(0.,-.45*(meanDown+stages[3].down)))*smoothstep(-58.,-38.,fullDb);
  autoMakeup+=(desired-autoMakeup)*slowGainCoeff;
  // Match dry and processed energy slowly; no added gain during silence.
  // Overall Amount must also bypass the retained macro makeup at zero.
  out=out*amp(lerp(makeup,autoMakeup,morph)*amount);
  double dryEnergy=.5*(dryRef.l*dryRef.l+dryRef.r*dryRef.r),wetEnergy=.5*(out.l*out.l+out.r*out.r);
  double mcoeff=slowGainCoeff;
  matchDry+=(dryEnergy-matchDry)*mcoeff;matchWet+=(wetEnergy-matchWet)*mcoeff;
  double delta=std::clamp(.5*db((matchDry+1e-12)/(matchWet+1e-12)),-6.,6.);
  double active=smoothstep(-60.,-42.,db(std::sqrt(matchDry)));
  matchDb+=((p[86]>.5&&!listen?delta*active:0.)-matchDb)*mcoeff;
  dryMatchDb+=((-delta*active+matchDb)-dryMatchDb)*mcoeff;
  out=out*amp(matchDb);matching=matchDb;
  audDry+=(double(p[88]==1&&!listen)-audDry)*smoothing;
  audDelta+=(double(p[88]==2&&!listen)-audDelta)*smoothing;
  out=mix(out,dryRef*amp(dryMatchDb),audDry);
  out=out+dryRef*(-audDelta);
  fade=std::min(1.,fade+1./(.005*sr));
  // Transparent delay preserves the existing Studio timing and dynamics
  // response. No output limiter, clipper or hidden gain reduction.
  out=out*(og*fade);
  if(delay2)out=outputDelay.run(out,frame,delay2);
  ++frame;outPeak=std::max(std::abs(out.l),std::abs(out.r));return out;
 }
};
}
