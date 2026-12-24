#pragma once
#include "Dsp.h"
#include <atomic>
namespace vf {
// No audio retained: 20 ms summaries of the actual pre-master detector,
// including both detector paths and their adaptive relief. Threshold search
// replays those summaries through the existing attack/release ballistics.
struct CalibrationResult{
 double rms=-120,peak=-120,active=0,threshold=0,offset=0,meanGR=0,peakGR=0,currentGR=0;
 bool valid=false,clipped=false,limited=false;
};
class CalibrationAnalyzer{
 struct Frame{double energy=0,classic=0,adaptive=0,relief=0,release=0,gr=0;};
 std::array<Frame,400> frames{};Frame current{};
 Params base{};int count=0,samples=0,frameSize=960;double rate=48000,rawPeak=0,peak=0;
 public:
 void start(double sr,const Params& q){rate=sr;base=baseEffective(q);frameSize=std::max(1,int(std::round(sr*.02)));count=samples=0;current={};rawPeak=peak=0;}
 int progress()const{return count/4;}
 bool complete()const{return count>=400;}
 void push(const Engine& e){
  if(complete())return;
  const auto& m=e.stages[3];auto x=e.preMaster;
  current.energy+=.5*(x.l*x.l+x.r*x.r);
  current.classic+=db(m.env);current.adaptive+=m.adaptiveLevel;current.relief+=e.masterRelief;
  current.release+=lerp(std::max(10.,base[38]*.45),base[38]*1.65,smoothstep(-13.,-2.,db(std::sqrt(2*m.slow))-m.rmsLevel));
  current.gr+=std::max(0.,-m.gdb);
  peak=std::max({peak,std::abs(x.l),std::abs(x.r)});rawPeak=std::max(rawPeak,e.inPeak);
  if(++samples==frameSize){for(auto* d:{&current.energy,&current.classic,&current.adaptive,&current.relief,&current.release,&current.gr})*d/=frameSize;frames[count++]=current;current={};samples=0;}
 }
 CalibrationResult result()const{
  CalibrationResult r;if(!complete())return r;r.clipped=rawPeak>=.999;r.peak=db(peak);
  if(base[57]>.5||base[36]<=1.02||base[40]<1||base[71]<1||base[41]>.5||base[88]>.5)return r;
  std::array<double,400> sorted{};for(int i=0;i<400;++i)sorted[i]=db(std::sqrt(frames[i].energy));
  std::sort(sorted.begin(),sorted.end());double gate=std::max(-66.,sorted[359]-18.);
  double en=0;int active=0;for(auto& f:frames)if(db(std::sqrt(f.energy))>=gate){en+=f.energy;++active;r.currentGR+=f.gr;}
  r.active=active*.02;if(active<75||sorted[359]<-62.||r.clipped)return r;
  r.rms=db(std::sqrt(en/active));r.currentGR/=active;
  auto predict=[&](double threshold){
   double c=0,a=0,sum=0;std::array<double,400> values{};int n=0;
   double slope=1-1/base[36],k=base[7],attack=std::exp(-20./base[37]),release=std::exp(-20./base[38]);
   for(auto& f:frames){
    double ct=slope*soft(f.classic-threshold,k),at=std::max(0.,slope*soft(f.adaptive-threshold,k)-f.relief);
    if(contour(base)){auto p=base;p[35]=threshold;ct=at=std::max(0.,-gain(p,3,f.classic));}
    c=ct+(c-ct)*(ct>c?attack:release);a=at+(a-at)*(at>a?attack:std::exp(-20./std::max(1.,contour(base)?base[contourBase(3)+2]:f.release)));
    double gr=contour(base)?(.65*c+.35*a):lerp(c,a,base[74]);
    if(db(std::sqrt(f.energy))>=gate){sum+=gr;values[n++]=gr;}
   }
   std::sort(values.begin(),values.begin()+n);
   return std::array<double,2>{sum/n,values[(n-1)*95/100]};
  };
  // Target ~1 dB mean and at most ~3 dB at the 95th percentile of
  // active frames. If the threshold bounds prevent that, report limitation.
  double lo=specs[35].min,hi=specs[35].max;
  for(int i=0;i<16;++i){double mid=(lo+hi)*.5;auto g=predict(mid);if(g[0]>1.||g[1]>3.)lo=mid;else hi=mid;}
  r.threshold=std::clamp(std::round(hi*10.)/10.,specs[35].min,specs[35].max);
  r.offset=r.threshold-base[35];auto g=predict(r.threshold);r.meanGR=g[0];r.peakGR=g[1];r.limited=r.meanGR<.4||r.meanGR>1.1||r.peakGR>3.1;r.valid=true;return r;
 }
};
struct CalibrationExchange {
 enum {Idle,Running,Ready,Insufficient,Waiting};
 std::atomic<int> command{0},state{Idle},progress{0};
 std::array<std::atomic<float>,8> data{};
 std::atomic<bool> clipped{false},limited{false};
 void publish(const CalibrationResult& r){
  const double v[]={r.rms,r.peak,r.active,r.threshold,r.offset,r.meanGR,r.peakGR,r.currentGR};
  for(int i=0;i<8;++i)data[i].store(float(v[i]),std::memory_order_relaxed);
  clipped.store(r.clipped);limited.store(r.limited);state.store(r.valid?Ready:Insufficient);
 }
 CalibrationResult read()const{
  CalibrationResult r;double* v[]={&r.rms,&r.peak,&r.active,&r.threshold,&r.offset,&r.meanGR,&r.peakGR,&r.currentGR};
  for(int i=0;i<8;++i)*v[i]=data[i].load(std::memory_order_relaxed);
  r.clipped=clipped.load();r.limited=limited.load();r.valid=state.load()==Ready;return r;
 }
};
// On-demand band measurement. The raw split-band detectors are read before
// any upward/downward gain; no equalization, audio storage or live AGC.
struct BandResult {std::array<double,6> rms{},shift{};std::array<bool,6> apply{};bool valid=false;};
class BandAnalyzer {
 struct Frame {std::array<double,6> energy{},detector{};double total=0;};
 std::array<Frame,400> frames{};Frame current{};Params base{};
 int count=0,samples=0,size=960;double rawPeak=0;
 public:
 void start(double sr,const Params& q){base=q;size=std::max(1,int(std::round(sr*.02)));count=samples=0;current={};rawPeak=0;}
 bool complete()const{return count>=400;}int progress()const{return count/4;}
 void push(const Engine& e){if(complete())return;rawPeak=std::max(rawPeak,e.inPeak);
  for(int b:{0,1,2,4,5}){if(b>=4&&base[92]<.5)continue;const auto& st=e.stages[b];
   current.energy[b]+=st.rms;current.total+=st.rms;
   current.detector[b]+=lerp(db(st.env),st.adaptiveLevel,base[74]);}
  if(++samples==size){current.total/=size;for(int b:{0,1,2,4,5}){current.energy[b]/=size;current.detector[b]/=size;}frames[count++]=current;current={};samples=0;}}
 BandResult result()const{BandResult r;r.rms.fill(-120);if(!complete()||rawPeak>=.999||base[41]>.5||base[88]>.5||base[71]<1||base[4]<1)return r;
  std::array<double,400> sorted{};for(int j=0;j<count;++j)sorted[j]=db(std::sqrt(frames[j].total));std::sort(sorted.begin(),sorted.end());double gate=std::max(-65.,sorted[359]-20.);if(sorted[359]<-60)return r;
  for(int b:{0,1,2,4,5}){if(b>=4&&base[92]<.5)continue;
   int n=0;double sum=0;for(auto& f:frames)if(db(std::sqrt(f.total))>=gate){sum+=f.energy[b];sorted[n++]=f.detector[b];}
   if(n<75)continue;r.rms[b]=db(std::sqrt(sum/n));int i=bandBase(b);
   if(r.rms[b]<-55||base[bandCurve(b)]>.5||base[i+3]<=1.05)continue;
   std::sort(sorted.begin(),sorted.begin()+n);
   // Target nominal 2 dB downward gain at the upper-quartile active detector
   // level, not equal band volumes. Shift both thresholds as a pair.
   const double slope=1-1/base[i+3];double level=sorted[(n-1)*3/4];
   double lo=-72,hi=0;for(int k=0;k<16;++k){double t=(lo+hi)*.5;double gr=slope*soft(level-t,base[7]);if(contour(base)){auto q=base;q[i+2]=t;gr=std::max(0.,-gain(q,b,level));}if(gr>2.)lo=t;else hi=t;}
   double delta=std::clamp(hi-base[i+2],-12.,12.);
   delta=contour(base)?std::clamp(delta,-72.-base[i+2],-base[i+2]):std::clamp(delta,std::max(-72.-base[i],-72.-base[i+2]),std::min(-base[i],-base[i+2]));
   r.shift[b]=std::round(delta*10)/10;r.apply[b]=true;r.valid=true;
  }return r;
 }
};
struct BandExchange {
 std::atomic<int> command{0},state{0},progress{0}; // idle/running/ready/invalid
 std::array<std::atomic<float>,6> rms{},shift{};std::array<std::atomic<bool>,6> apply{};
 void publish(const BandResult& r){for(int i=0;i<6;++i){rms[i].store(float(r.rms[i]));shift[i].store(float(r.shift[i]));apply[i].store(r.apply[i]);}state.store(r.valid?2:3);}
 BandResult read()const{BandResult r;for(int i=0;i<6;++i){r.rms[i]=rms[i].load();r.shift[i]=shift[i].load();r.apply[i]=apply[i].load();}r.valid=state.load()==2;return r;}
};

}
