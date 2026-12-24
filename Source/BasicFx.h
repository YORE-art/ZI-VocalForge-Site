#pragma once
#include "Core.h"
namespace zi {
struct Biquad {
 double b0=1,b1=0,b2=0,a1=0,a2=0,z1[2]{},z2[2]{};
 void setPeak(double sr,double f,double q,double db) noexcept {
  f=std::clamp(f,20.,sr*.45);q=std::clamp(q,.1,10.);db=std::clamp(db,-18.,18.);
  double A=std::pow(10.,db/40.),w=2*pi*f/sr,alpha=std::sin(w)/(2*q),c=std::cos(w);
  double a0=1+alpha/A;b0=(1+alpha*A)/a0;b1=-2*c/a0;b2=(1-alpha*A)/a0;a1=-2*c/a0;a2=(1-alpha/A)/a0;
 }
 float process(float x,int c) noexcept {double y=b0*x+z1[c];z1[c]=b1*x-a1*y+z2[c];z2[c]=b2*x-a2*y;return std::isfinite(y)?float(y):0;}
 void reset() noexcept {for(auto& x:z1)x=0;for(auto& x:z2)x=0;}
};
struct BasicFx {
 Biquad bands[3]; double sr=48000,env=0;float low=0,mid=0,high=0,threshold=-18,ratio=3,attack=10,release=100,makeup=0;
 bool eqOn=false,compOn=false;
 void prepare(double rate) {sr=std::max(8000.,rate);env=0;for(auto& b:bands)b.reset();update();}
 void update() noexcept {bands[0].setPeak(sr,120,.7,low);bands[1].setPeak(sr,1200,.8,mid);bands[2].setPeak(sr,6000,.7,high);}
 void process(float* l,float* r,int n) noexcept {
  const double a=std::exp(-1./(sr*std::max(.1f,attack)*.001)),rel=std::exp(-1./(sr*std::max(5.f,release)*.001)),mg=std::pow(10.,makeup/20.);
  for(int i=0;i<n;++i){
   if(eqOn)for(auto& b:bands){l[i]=b.process(l[i],0);r[i]=b.process(r[i],1);}
   if(compOn){double p=std::max(std::abs(l[i]),std::abs(r[i]));double coeff=p>env?a:rel;env=coeff*env+(1-coeff)*p;double db=20.*std::log10(std::max(env,1e-12));double reduction=std::max(0.,db-threshold)*(1.-1./std::max(1.f,ratio));float g=float(mg*std::pow(10.,-reduction/20.));l[i]*=g;r[i]*=g;}
  }
 }
};
}
