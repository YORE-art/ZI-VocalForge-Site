#include "Dsp.h"
#include "Calibration.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>
#include <memory>
int main(){
 auto e=std::make_unique<vf::Engine>(); auto p=defaults();assert(p[35]==-29.5&&p[71]==100);
 for(double sr:{44100.,48000.,96000.,192000.}){
  e->prepare(sr);
  for(int n=0;n<4;++n){p[63]=1;p[64]=3;p[65]=n;e->set(p,true);assert(e->latency()==std::lround(sr*.003)+(n?32:0));
   for(int i=0;i<2500;++i){auto o=e->run({.2*std::sin(i*.042),.1*std::sin(i*.042)});assert(std::isfinite(o.l)&&std::isfinite(o.r));}
  }p[63]=0;e->set(p,false);assert(e->latency()>0);e->set(p,true);assert(e->latency()==0);
  std::cout<<sr<<" Hz: 1/2/4/8x, PDC, deferred mode switching and finite output passed\n";
 }
 p=defaults();p[71]=0;p[3]=p[5]=0;e->prepare(48000);e->set(p,true);
 double sum=0;for(int i=0;i<24000;++i){double x=.2*std::sin(i*2*vf::pi*1000/48000);auto o=e->run({x,x});if(i>12000)sum+=o.l*o.l;}assert(std::abs(std::sqrt(sum/11999)-.2/std::sqrt(2.))<.002);
 std::cout<<"Amount zero retains phase-matched unity dynamics response\n";
 // The independent Simple bank must not read any Advanced sound controls.
 for(int style=0;style<4;++style){
  auto a=defaults();a[62]=6;a[91]=style;a[73]=70;a[90]=-3;a[77]=1;a[89]=3;
  auto b=a;for(int i=1;i<=61;++i)b[i]=specs[i].min;b[74]=0;b[84]=0;b[85]=0;b[86]=1;b[88]=2;
  assert(vf::activeSource(a)==vf::activeSource(b));
  auto applied=vf::applySimple(a);assert(applied[62]==0&&applied[90]==a[90]&&applied[91]==a[91]&&applied[73]==a[73]);
  auto actual=vf::effective(vf::activeSource(a)), manual=vf::effective(vf::activeSource(applied));
  for(int i=1;i<=61;++i)assert(actual[i]==manual[i]);
  a[73]=0;auto off=vf::effective(vf::activeSource(a));a[73]=50;auto mid=vf::effective(vf::activeSource(a));a[73]=100;auto high=vf::effective(vf::activeSource(a));
  for(int band=0;band<4;++band)for(int db=-72;db<=0;++db)assert(std::abs(vf::gain(off,band,db))<1e-10);
  assert(vf::gain(high,1,-10)<vf::gain(mid,1,-10)&&vf::gain(mid,1,-10)<-1.);
 }
 assert(std::abs(vf::outputRecommendation(.5,0)-3.0205999)<.001);
 assert(vf::outputRecommendation(1.5,0)<-6);
 std::cout<<"Independent Simple bank, neutral zero, stronger curve, exact Apply and static output recommendation passed\n";
 // Regression: Apply to Advanced retains makeup; Amount zero must
 // bypass this compensation as well as the dynamics. No hidden limiter.
 {
  auto v=defaults();v[62]=6;v[91]=1;v[73]=70;v[90]=-2;
  auto p=vf::applySimple(v);assert(p[75]==0);p[75]=3;
  auto engine=std::make_unique<vf::Engine>();engine->prepare(48000);
  engine->set(vf::activeSource(p),true);
  for(int n=0;n<96000;++n){double x=.035*std::sin(n*.0654498469);engine->run({x,x});}
  p[62]=7;p[71]=0;p[73]=0;p[77]=0;p[5]=12;p[3]=0;p[87]=-6;p[66]=1;p[67]=6;
  engine->set(vf::activeSource(p),true);
  double peak=0;for(int n=0;n<19200;++n){double x=.5*std::sin(n*.130899694);auto y=engine->run({x,-x*.4});if(n>=14400)peak=std::max(peak,std::abs(y.l));}
  assert(std::abs(peak-.5*vf::amp(12))<.03);
  std::cout<<"After Apply to Advanced: neutral peak "<<peak<<" with retained makeup "<<p[75]<<" dB\n";
 }
 // Three-tone surrogate: preserve bass weight relative to a 500 Hz
 // component, rather than measuring loudness alone. Not a listening test.
 for(int topology=0;topology<2;++topology)for(int profile=0;profile<2;++profile){
  auto q=defaults();q[62]=6;q[91]=profile;q[93]=topology;q[73]=100;
  auto f=std::make_unique<vf::Engine>();f->set(vf::activeSource(q),true);f->prepare(48000);
  double re[3]{},im[3]{},peak=0;const double hz[]={160,500,3500};
  for(int n=0;n<96000;++n){double t=n/48000.,a=.8+.2*std::sin(t*2*vf::pi*3);
   double x=a*(.07*std::sin(t*2*vf::pi*160)+.085*std::sin(t*2*vf::pi*500)+.025*std::sin(t*2*vf::pi*3500));
   auto y=f->run({x,x});if(n>=48000){for(int j=0;j<3;++j){re[j]+=y.l*std::cos(t*2*vf::pi*hz[j]);im[j]+=y.l*std::sin(t*2*vf::pi*hz[j]);}peak=std::max(peak,std::abs(y.l));}}
  double body=vf::db(std::hypot(re[0],im[0]))-vf::db(std::hypot(re[1],im[1]));
  double high=vf::db(std::hypot(re[2],im[2]))-vf::db(std::hypot(re[1],im[1]));
  assert(body>(topology?-.3:-1.5)&&high>(topology?-9:-7.1)&&peak<.25);
  std::cout<<"Density balance "<<topology<<" / "<<profile<<": body/mid "<<body<<", high/mid "<<high<<" dB\n";
 }
 // Optional sound modules are off, and LOW upward compression is unity.
 for(int topology=0;topology<2;++topology)for(int profile=0;profile<4;++profile){
  auto q=defaults();assert(q[5]==0&&q[9]==1&&q[84]==0&&q[85]==0);
  q[62]=6;q[93]=topology;q[91]=profile;q[73]=100;
  auto s=vf::activeSource(q);assert(s[9]==1);
  for(int id:{14,23,32,39,75,76,84,85,86,100,114})assert(s[id]==0);
  // Offsets independently follow each topology and become ordinary
  // thresholds when applied to Advanced.
  q[vf::simpleBandOffset(topology,1)]=6;
  auto t=vf::activeSource(q);assert(std::abs(t[19]-s[19]-6)<1e-10);
  auto m=vf::applySimple(q);assert(m[19]==t[19]&&m[vf::simpleBandOffset(topology,1)]==6);
  q[93]=1-topology;auto z=vf::activeSource(q);q[vf::simpleBandOffset(topology,1)]=0;assert(z==vf::activeSource(q));
 }
 for(int topology=0;topology<2;++topology){
  auto q=defaults();q[62]=6;q[93]=topology;q[73]=85;
  auto ss=vf::activeSource(q);auto e=std::make_unique<vf::Engine>();e->set(ss,true);e->prepare(48000);
  vf::BandAnalyzer a;a.start(48000,ss);
  for(int n=0;!a.complete();++n){double t=n/48000.,x=t<1?0:.1*std::sin(2*vf::pi*160*t)+.06*std::sin(2*vf::pi*500*t)+.02*std::sin(2*vf::pi*3600*t);e->run({x,x});a.push(*e);}
  auto r=a.result();assert(r.valid&&r.apply[1]&&r.apply[topology?5:2]);assert(r.rms[1]>-45);
  for(int b:{0,1,2,4,5})if(r.apply[b]){assert(std::abs(r.shift[b])<=12.01);q[vf::simpleBandOffset(topology,b)]=r.shift[b];}
  auto t=vf::activeSource(q);assert(t[5]==ss[5]&&t[35]==ss[35]&&t[84]==0&&t[85]==0);
  std::cout<<"Band detection "<<topology<<" mid RMS "<<r.rms[1]<<" shift "<<r.shift[1]<<" dB\n";
  a.start(48000,ss);e->prepare(48000);while(!a.complete()){e->run({0,0});a.push(*e);}assert(!a.result().valid);
 }
 // Five-band split sums flat with processing disabled; no extra lookahead.
 for(double sr:{44100.,48000.,96000.}){
   auto v=defaults();v[62]=6;v[93]=1;v[73]=0;v[90]=0;
   auto f=std::make_unique<vf::Engine>();f->set(vf::activeSource(v),true);f->prepare(sr);
   assert(f->latency()==0);
   for(double hz:{40.,88.,180.,350.,700.,2500.,4000.,6500.,12000.}){
     double a=0,b=0;for(int n=0;n<int(sr*.5);++n){double x=.2*std::sin(n*2*vf::pi*hz/sr);auto y=f->run({x,x});if(n>=int(sr*.25)){a+=x*x;b+=y.l*y.l;}}
     assert(std::abs(10*std::log10(b/a))<.10);
   }
   v[63]=1;v[64]=3;v[65]=1;f->set(vf::activeSource(v),true);assert(f->latency()==std::lround(sr*.003)+32);
   v[93]=0;f->set(vf::activeSource(v),false);assert(f->latency()==std::lround(sr*.003)+32);
   std::cout<<"Five-band neutral magnitude and unchanged PDC passed at "<<sr<<" Hz\n";
 }
 {
   auto v=defaults();v[92]=0;v[93]=1;v[62]=6;v[73]=65;
   auto simple=vf::activeSource(v);assert(simple[92]==1);
   auto different=v;different[92]=1;different[94]=-10;different[111]=10;
   assert(vf::activeSource(different)==simple);
   v[62]=0;assert(vf::activeSource(v)[92]==0);v[62]=6;
   auto applied=vf::applySimple(v);assert(applied[92]==1&&applied[93]==1&&applied[62]==0);
   auto advanced=vf::effective(vf::activeSource(applied));auto before=vf::effective(simple);
   for(int i=94;i<=paramCount;++i)assert(advanced[i]==before[i]);
   for(int style=0;style<4;++style){v[91]=style;v[73]=100;
    auto f=std::make_unique<vf::Engine>();f->set(vf::activeSource(v),true);f->prepare(48000);
    for(int n=0;n<24000;++n){if(n==12000){v[93]=0;f->set(vf::activeSource(v),false);}auto y=f->run({.25*std::sin(n*.025)+.1*std::sin(n*.51),.2*std::sin(n*.025)});assert(std::isfinite(y.l)&&std::abs(y.l)<4);}
    v[93]=1;
   }
   // The independent Body and Presence Solo channels pass their own tones.
   for(auto test: {std::pair<int,double>{4,180.}, {5,4000.}}){
    auto f=std::make_unique<vf::Engine>();auto q=defaults();q[92]=1;q[41]=test.first;q[3]=q[5]=0;q[71]=0;f->set(q,true);f->prepare(48000);
    auto power=[&](double hz){double s=0;for(int n=0;n<24000;++n){double x=.2*std::sin(n*2*vf::pi*hz/48000);auto y=f->run({x,x});if(n>=12000)s+=y.l*y.l;}return s;};
    assert(power(test.second)>10*power(test.first==4?4000.:180.));
   }
   std::cout<<"Independent topology, Apply handoff, five-band Solo and mode-switch stress passed\n";
 }
 // The five-band calibration observes the combined signal before Master.
 {
   auto v=defaults();v[62]=6;v[93]=1;v[73]=100;
   auto f=std::make_unique<vf::Engine>();auto q=vf::activeSource(v);f->set(q,true);f->prepare(48000);
   vf::CalibrationAnalyzer a;a.start(48000,q);
   for(int n=0;!a.complete();++n){double t=n/48000.;double x=t<1?0:.08*std::sin(2*vf::pi*260*t)+.03*std::sin(2*vf::pi*1250*t);f->run({x,x});a.push(*f);}
   auto r=a.result();assert(r.valid&&r.meanGR<1.1&&r.peakGR<3.1);
   std::cout<<"Five-band pre-Master calibration passed: "<<r.threshold<<" dBFS\n";
 }
 // Macro profiles must change transfer curves instead of wet/dry.
 for(int style=1;style<=4;++style){
  p=defaults();p[72]=style;p[73]=0;auto off=vf::effective(p);
  assert(off[4]==100&&off[40]==100&&off[71]==100);
  for(int b=0;b<4;++b)for(int x=-72;x<=0;++x)assert(std::abs(vf::gain(off,b,x))<1e-10);
  p[73]=50;auto mid=vf::effective(p);p[73]=100;auto full=vf::effective(p);
  assert(full[35]<mid[35]&&full[36]>mid[36]&&full[6]>mid[6]);
  assert(full[4]==mid[4]&&full[40]==mid[40]);
  assert(full[1]==88&&full[2]==2500&&full[5]==p[5]);
  assert(vf::gain(full,1,-10)<vf::gain(mid,1,-10));
  p[72]=0;assert(vf::effective(p)==p);
  p[72]=style;e->prepare(48000);
  for(int i=0;i<24000;++i){if(i%240==0){p[73]=(i/240)%101;e->set(p,true);}auto o=e->run({.25*std::sin(i*.1),.2*std::sin(i*.1)});assert(std::isfinite(o.l)&&std::isfinite(o.r));assert(e->latency()==0);}
 }
 std::cout<<"Four Dynamic Macro profiles, neutral zero, actual curve motion and latency passed\n";

 // Algorithm A/B: same latency, neutral amplitude, meaningful quiet protection.
 auto levelGain=[&](int alg,double inputDb){
   auto v=defaults();v[72]=1;v[73]=100;v[74]=alg;v[3]=v[5]=0;
   e->set(v,true);e->prepare(48000);
   double input=0,output=0;
   for(int n=0;n<48000;++n){double x=vf::amp(inputDb)*std::sin(n*2*vf::pi*1000/48000);auto y=e->run({x,x});if(n>=24000){input+=x*x;output+=y.l*y.l;}}
   return 10*std::log10(output/input);
 };
 double classic=levelGain(0,-50),adaptive=levelGain(1,-50);
 assert(classic-adaptive>2&&adaptive>=-1&&adaptive<4);
 assert(std::abs(levelGain(1,-60))<.5);
 std::cout<<"Quiet protection: Classic "<<classic<<" dB, Adaptive "<<adaptive<<" dB at -50 dBFS\n";
 for(int alg=0;alg<=1;++alg){
  p=defaults();p[72]=4;p[73]=0;p[74]=alg;p[3]=p[5]=0;e->set(p,true);e->prepare(48000);
  for(double hz:{30.,88.,200.,1000.,2500.,5000.,10000.,18000.,21000.}){
   double si=0,so=0;for(int n=0;n<24000;++n){double x=.2*std::sin(n*2*vf::pi*hz/48000);auto y=e->run({x,x});if(n>=12000){si+=x*x;so+=y.l*y.l;}}
   assert(std::abs(10*std::log10(so/si))<.05);
  }
  for(int n=0;n<48000;++n)e->run({.2,.2});auto a=e->run({.2,.2});
  p[5]=-12;e->set(p,true);auto b=e->run({.2,.2});
  assert(std::abs(20*std::log10(std::abs(b.l/a.l)))<.03);
  for(int n=0;n<48000;++n)b=e->run({.2,.2});
  assert(std::abs(20*std::log10(std::abs(b.l/a.l))+12)<.02);
  p[63]=1;p[64]=3;p[65]=3;e->set(p,true);int lat=e->latency();p[74]=1-alg;e->set(p,false);assert(e->latency()==lat);
  for(int n=0;n<24000;++n){if(n%240==0){p[1]=30+(n/240)%95*4;p[2]=600+(n/240)%90*100;p[66]=(n/240)%2;p[67]=((n/240)%13)-6;p[72]=1+(n/240)%4;p[73]=(n/240)%101;e->set(p,false);}auto y=e->run({.3*std::sin(n*.1),.2*std::sin(n*.17)});assert(std::isfinite(y.l)&&std::isfinite(y.r)&&std::abs(y.l)<4&&std::abs(y.r)<4);}
 }
 std::cout<<"Both algorithms: flat neutral response, output ramp, latency-neutral switching and automation stress passed\n";
 // The exact DSP handoff must preserve the rendered signal in both engines.
 for(int alg=0;alg<=1;++alg)for(int profile=1;profile<=4;++profile){
  auto src=defaults();src[72]=profile;src[73]=63;src[74]=alg;
  auto manual=vf::commitMacro(src);assert(manual[72]==0&&manual[76]==1);
  assert(std::abs(vf::macroMakeup(src)-vf::macroMakeup(manual))<1e-12);
  auto a=std::make_unique<vf::Engine>(),b=std::make_unique<vf::Engine>();
  a->set(src,true);b->set(src,true);a->prepare(48000);b->prepare(48000);
  for(int n=0;n<24000;++n){if(n==12000)b->set(manual,true);
   double x=(.02+.18*std::pow(std::sin(n*.0004),2))*(std::sin(n*.12)+.2*std::sin(n*.73));
   auto ya=a->run({x,x}),yb=b->run({x,x});assert(std::abs(ya.l-yb.l)<1e-12);
  }
  // Host-parameter quantisation: bounded small differences after handoff.
  for(int j=1;j<=paramCount;++j){auto sp=specs[j];if(sp.step>0)manual[j]=std::clamp(sp.min+std::round((manual[j]-sp.min)/sp.step)*sp.step,sp.min,sp.max);}
  b->set(manual,true);double err=0,power=0;
  for(int n=0;n<24000;++n){double x=.14*std::sin(n*.12);auto ya=a->run({x,x}),yb=b->run({x,x});if(n>12000){err+=(ya.l-yb.l)*(ya.l-yb.l);power+=ya.l*ya.l;}}
  assert(std::sqrt(err/power)<.04);
 }
 std::cout<<"Macro to Manual exact DSP handoff and bounded parameter quantisation passed\n";
 // Calibration sees actual processed pre-master audio, not the raw input.
 for(double sr:{44100.,48000.,96000.})for(double level:{-32.,-21.,-12.}){
  auto v=defaults();v[72]=1;v[73]=100;
  auto eng=std::make_unique<vf::Engine>();eng->set(v,true);eng->prepare(sr);vf::CalibrationAnalyzer analyzer;analyzer.start(sr,v);
  for(int n=0;!analyzer.complete();++n){double t=n/sr;double x=t<1.?0.:vf::amp(level)*std::sin(2*vf::pi*500*t);eng->run({x,x});analyzer.push(*eng);}
  auto r=analyzer.result();assert(r.valid&&r.meanGR<1.1&&r.peakGR<3.1);
  auto noCal=vf::effective(v);v[77]=1;v[89]=r.offset;auto cal=vf::effective(v);
  for(int i=1;i<=76;++i)if(i!=35)assert(noCal[i]==cal[i]);
  assert(std::abs(cal[35]-r.threshold)<.001);
  auto committed=vf::effective(vf::commitMacro(v));for(int i=1;i<=76;++i)if(i!=72)assert(std::abs(cal[i]-committed[i])<1e-10);
  eng->set(v,true);double gr=0;for(int n=0;n<int(sr*2);++n){double x=vf::amp(level)*std::sin(2*vf::pi*500*n/sr);eng->run({x,x});if(n>=sr)gr+=-eng->stages[3].gdb/sr;}
  assert(gr<1.4&&std::abs(gr-r.meanGR)<.5);
  std::cout<<"Master calibration at "<<sr<<" Hz input "<<level<<": threshold "<<r.threshold<<", predicted "<<r.meanGR<<", measured "<<gr<<" dB GR\n";
 }
 {auto v=defaults();auto eng=std::make_unique<vf::Engine>();eng->set(v,true);eng->prepare(48000);vf::CalibrationAnalyzer a;a.start(48000,v);while(!a.complete()){eng->run({0,0});a.push(*eng);}assert(!a.result().valid);}
 // The retired Ceiling and tone parameters must never alter samples.
 for(int studio=0;studio<=1;++studio){
  auto v=defaults();v[72]=1;v[73]=0;v[3]=0;v[5]=12;v[63]=studio;v[65]=studio?1:0;
  auto legacy=v;legacy[66]=1;legacy[67]=6;legacy[68]=-6;legacy[69]=6;legacy[70]=-6;legacy[87]=-6;
  auto a=std::make_unique<vf::Engine>(),b=std::make_unique<vf::Engine>();a->set(v,true);b->set(legacy,true);a->prepare(48000);b->prepare(48000);
  double peak=0;for(int n=0;n<48000;++n){double x=.5*std::sin(n*2*vf::pi*1000/48000);auto y=a->run({x,-x*.4}),z=b->run({x,-x*.4});
   assert(y.l==z.l&&y.r==z.r&&std::isfinite(y.l)&&std::isfinite(y.r));if(n>24000)peak=std::max(peak,std::abs(y.l));}
  assert(peak>1.8&&peak<2.1);assert(a->latency()==(studio?176:0));
  std::cout<<"Retired ceiling and tone params bit-identical; overload passes through at "<<vf::db(peak)<<" dBFS, PDC "<<a->latency()<<" samples\n";
 }
 for(double sr:{44100.,48000.,96000.})for(int studio=0;studio<=1;++studio)for(int style=0;style<=4;++style){
  auto v=defaults();v[72]=style;v[73]=100;v[63]=studio;v[64]=3;v[65]=studio?1:0;
  v[77]=1;v[3]=10;v[89]=-3;v[5]=12;
  e->set(v,true);e->prepare(sr);assert(e->latency()==(studio?std::lround(sr*.003)+32:0));
  for(int n=0;n<int(sr*.6);++n){double x=.025*std::sin(n*.07)+.006*std::sin(n*.7);if(n==int(sr*.3))x=.95;
   auto y=e->run({x,-.4*x});double peak=std::max(std::abs(y.l),std::abs(y.r));assert(std::isfinite(peak)&&peak<100);}
 }
 std::cout<<"Hot transient stress finite at all rates/styles/modes; no hard output bound\n";
 // Focused de-harsh: a prominent 3.65/7.1k tone is attenuated much more
 // than a low-mid vowel-like tone. Zero amount is transparent.
 for(double sr:{44100.,48000.,96000.}){
  auto response=[&](double hz,double strength){
   vf::DeHarsh d;d.prepare(sr);double in=0,out=0;
   for(int n=0;n<int(sr*.7);++n){double x=.2*std::sin(n*2*vf::pi*hz/sr);auto y=d.run({x,x},strength);if(n>sr*.4){in+=x*x;out+=y.l*y.l;}}
   return 10*std::log10(out/in);
  };
  auto low=response(500,1),mid=response(3650,1),high=response(7100,1);
  assert(low>-.2&&mid<-2&&high<-2&&std::abs(response(7100,0))<.001);
  std::cout<<sr<<" Hz: de-harsh 500/3650/7100 Hz "<<low<<" / "<<mid<<" / "<<high<<" dB\n";
 }
 // Neutral macro delta is phase- and delay-matched in both modes.
 for(int studio=0;studio<=1;++studio){auto v=defaults();v[72]=1;v[73]=0;v[3]=v[5]=0;v[63]=studio;v[65]=studio?1:0;v[88]=2;
  e->set(v,true);e->prepare(48000);double residual=0;
  for(int n=0;n<48000;++n){double x=.1*std::sin(n*.17)+.02*std::sin(n*.7);auto y=e->run({x,x});if(n>24000)residual=std::max(residual,std::abs(y.l));}
  assert(residual<1e-5);
 }
 // Audition mode and auto match do not increase PDC; bounded match.
 auto v=defaults();v[72]=2;v[73]=100;v[86]=1;e->set(v,true);e->prepare(48000);
 for(int n=0;n<96000;++n){if(n==32000){v[88]=1;e->set(v,false);}if(n==64000){v[88]=2;e->set(v,false);}
  auto y=e->run({.18*std::sin(n*.17),.1*std::sin(n*.17)});assert(std::isfinite(y.l)&&std::abs(e->matching)<=6&&e->latency()==0);}
 std::cout<<"Phase-matched delta, bounded gain match and audition PDC passed\n";
}
