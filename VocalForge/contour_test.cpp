#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Dsp.h"
#include "Calibration.h"
#include <cassert>
#include <iostream>
#include <memory>
int main(){
 auto p=vf::contourPreset();assert(p[1]==200&&p[2]==3000&&p[155]==20&&p[5]==0&&p[92]==0);
 assert(p[131]==5&&p[137]==6.4&&p[143]==6.9&&p[149]==0);
 assert(p[132]==10&&p[138]==3.31&&p[144]==2.18&&p[150]==3.20&&p[151]==60.16);
 assert(p[13]==137.48&&p[22]==85.53&&p[31]==85.53&&p[38]==85.53);
 for(int b=0;b<4;++b){assert(p[vf::contourBase(b)+4]==2&&p[vf::contourBase(b)+5]==3);
 for(double db=-80;db<18;db+=.1){double y=db+vf::gain(p,b,db),z=db+.1+vf::gain(p,b,db+.1);assert(z>=y-1e-8&&std::isfinite(y));}}
 auto a=p;a[62]=6;a[73]=33;auto s=vf::activeSource(a);assert(s[4]==33&&s[35]==0&&s[155]==20);
 a[1]=100;a[35]=-30;a[5]=12;assert(vf::activeSource(a)==s);
 auto applied=vf::applySimple(a);assert(applied[4]==33&&applied[130]==1&&applied[92]==0);
 for(double sr:{44100.,48000.,96000.,192000.}){
  auto e=std::make_unique<vf::Engine>();e->set(p,true);e->prepare(sr);
  assert(e->latency()==2*std::lround(sr*.002));
  double peak=0;for(int n=0;n<int(sr*.75);++n){double t=n/sr;double x=.14*std::sin(2*vf::pi*130*t)+.18*std::sin(2*vf::pi*500*t)+.06*std::sin(2*vf::pi*4300*t);if(n==int(sr*.25))x=.98;auto y=e->run({x,x});assert(std::isfinite(y.l)&&std::isfinite(y.r));peak=std::max(peak,std::abs(y.l));}
  assert(peak<=1.00001);
  auto q=p;q[63]=0;e->set(q,true);assert(e->latency()==0);
  q[63]=1;q[65]=3;e->set(q,true);assert(e->latency()==2*std::lround(sr*.002)+32);
  std::cout<<sr<<" Hz: 4 ms timing, live mode, 8x and finite hot peaks "<<peak<<" passed\n";
 }
 // New Advanced options must act on the signal, not just the UI.
 auto render=[&](Params q){auto f=std::make_unique<vf::Engine>();f->set(q,true);f->prepare(48000);std::array<double,3> metrics{};for(int n=0;n<24000;++n){double t=n/48000.;double l=.45*std::sin(2*vf::pi*130*t)+.32*std::sin(2*vf::pi*500*t)+.15*std::sin(2*vf::pi*4300*t);auto y=f->run({l,.65*l+.1*std::sin(2*vf::pi*710*t)});assert(std::isfinite(y.l)&&std::isfinite(y.r));if(n>12000){metrics[0]+=y.l*y.l;metrics[1]+=y.r*y.r;metrics[2]+=(y.l-y.r)*(y.l-y.r);}}return metrics;};
 auto base=render(p);
 for(int id:{157,158,162,166,170,174,163,167,171,175,161,165,169,173,160}){
  auto q=p;q[id]=id==160?0:((id==161||id==165||id==169||id==173)?2:1-q[id]);
  // Mid saturation is disabled at the factory. Enable saturation for A/B check.
  auto baseline=p;if(id==167){baseline[23]=q[23]=100;}
  if(id==163||id==167||id==171||id==175){int b=(id-163)/4;if(b==3){baseline[39]=q[39]=100;}else{baseline[vf::bandBase(b)+6]=q[vf::bandBase(b)+6]=100;}baseline[vf::contourBase(b)+3]=q[vf::contourBase(b)+3]=-12;}
  auto a1=render(baseline),b1=render(q);double delta=0;for(int j=0;j<3;++j)delta+=std::abs(a1[j]-b1[j]);assert(delta>1e-5);
 }
 {auto q=p;q[164]=1;assert(vf::gain(q,0,-36)==vf::gain(p,0,-36));q[vf::contourNode(0,2)+1]=-8;assert(std::abs(vf::gain(q,0,-36)-vf::gain(p,0,-36)+8)<1e-10);assert(render(q)!=base);}
 {auto q=p;q[173]=2;assert(render(q)[0]==0);q[173]=3;assert(render(q)!=base);q[173]=1;assert(render(q)!=base);}
 {auto q=p;q[160]=0;assert(render(q)[2]<1e-12);}
 for(double sr:{44100.,48000.,96000.}){
  auto q=p;q[159]=1;q[155]=0;q[71]=0;auto f=std::make_unique<vf::Engine>();f->set(q,true);f->prepare(sr);int expected=2*std::lround(sr*.002)+vf::LinearSplit::delay;
  assert(f->latency()==expected);for(int n=0;n<expected+600;++n){auto y=f->run({n==0?.5:0,n==0?.25:0});assert(std::abs(y.l-(n==expected?.5:0))<1e-9);assert(std::abs(y.r-(n==expected?.25:0))<1e-9);}
  q[64]=5;q[37]=3;f->set(q,false);assert(f->latency()==expected);f->set(q,true);assert(f->latency()==std::lround(sr*.005)+std::lround(sr*.003)+vf::LinearSplit::delay);
  q[159]=0;f->set(q,false);assert(f->latency()==std::lround(sr*.005)+std::lround(sr*.003)+vf::LinearSplit::delay);f->set(q,true);assert(f->latency()==std::lround(sr*.005)+std::lround(sr*.003));
 }
 std::cout<<"Advanced switches, editable curves, stereo width, FIR impulse and deferred PDC passed\n";
 // Calibration measures the actual signal after the three-band mix.
 auto e=std::make_unique<vf::Engine>();e->set(s,true);e->prepare(48000);vf::CalibrationAnalyzer c;c.start(48000,s);
 for(int n=0;!c.complete();++n){double t=n/48000.;e->run({.03*std::sin(2*vf::pi*500*t),.03*std::sin(2*vf::pi*500*t)});c.push(*e);}
 auto r=c.result();assert(r.valid&&r.meanGR<1.1);std::cout<<"Contour master calibration "<<r.threshold<<" dB, estimated "<<r.meanGR<<" dB GR\n";
}
