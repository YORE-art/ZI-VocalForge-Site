#include "../Source/Core.h"
#include "../Source/BasicFx.h"
#include <cassert>
#include <iostream>
int main(){
 zi::Script p;std::string e;float l[4]{1,.5f,-.5f,0},r[4]{-.25f,0,.25f,.75f};
 assert(p.compile("gain_db -6.020599913\n",48000,e));p.process(l,r,4);
 assert(std::abs(l[0]-.5f)<.00001f);assert(std::abs(r[0]+.125f)<.00001f);
 assert(!p.compile("exec evil",48000,e));assert(p.count==1);
 assert(!p.compile("gain_db nan",48000,e));assert(!p.compile("lowpass_hz 45000",48000,e));
 assert(p.compile("lowpass_hz 2500\nhighpass_hz 80\nsoftclip 2",48000,e));
 for(int i=0;i<1000;++i)p.process(l,r,4);
 for(float x:l)assert(std::isfinite(x));for(float x:r)assert(std::isfinite(x));
 zi::MidiTake<2> t;uint8_t msg[]{0x90,60,100};assert(t.append(48000,msg,3));assert(t.events[0].bytes[1]==60);assert(t.append(96000,msg,3));assert(!t.append(100000,msg,3)&&t.overflow);
 assert(zi::midiTicks(48000,48000,120)==1920.);t.clear();assert(t.count==0&&!t.overflow);
 zi::BasicFx f;f.prepare(48000);float a[128],b[128];for(int i=0;i<128;++i){a[i]=.6f;b[i]=-.3f;}f.process(a,b,128);assert(a[0]==.6f&&b[0]==-.3f);f.eqOn=true;f.update();f.process(a,b,128);assert(std::abs(a[127]-.6f)<1e-5);f.compOn=true;f.threshold=-30;f.ratio=4;f.attack=.1;for(int j=0;j<20;++j){for(int i=0;i<128;++i){a[i]=.6f;b[i]=-.3f;}f.process(a,b,128);}assert(std::abs(a[127])<.3f&&std::abs(a[127]+2*b[127])<1e-5);
 assert(zi::patternStep(0,6000)==0&&zi::patternStep(6000,6000)==1&&zi::patternStep(96000,6000)==0);
 std::cout<<"ZI Studio portable core tests passed\n";
}
