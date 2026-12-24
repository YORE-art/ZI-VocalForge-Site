#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

namespace zi {
constexpr double pi = 3.14159265358979323846;
struct ScriptOp {
 enum Type { Gain, Lowpass, Highpass, Softclip } type=Gain;
 float amount=1.0f; float state[2]{};
};
struct Script {
 std::array<ScriptOp, 32> ops{}; size_t count=0;
 // Restricted editable DSP operations. No arbitrary file/network/native calls.
 bool compile(const std::string& code, double sampleRate, std::string& error) {
  Script tmp; std::istringstream input(code); std::string line; int lineNo=0;
  if (!std::isfinite(sampleRate) || sampleRate<8000) { error="Invalid sample rate"; return false; }
  while (std::getline(input,line)) {
   ++lineNo; auto p=line.find('#'); if(p!=std::string::npos) line.resize(p);
   std::istringstream row(line); std::string command, extra; double value;
   if (!(row>>command)) continue;
   if(tmp.count==tmp.ops.size() || !(row>>value) || (row>>extra) || !std::isfinite(value)) {error="Invalid operation at line "+std::to_string(lineNo);return false;}
   ScriptOp op;
   if(command=="gain_db" && value>=-60 && value<=12) {op.type=ScriptOp::Gain;op.amount=float(std::pow(10.,value/20.));}
   else if((command=="lowpass_hz"||command=="highpass_hz") && value>=20 && value<=sampleRate*.45) {op.type=command=="lowpass_hz"?ScriptOp::Lowpass:ScriptOp::Highpass;op.amount=float(1.-std::exp(-2.*pi*value/sampleRate));}
   else if(command=="softclip" && value>=1 && value<=8) {op.type=ScriptOp::Softclip;op.amount=float(value);}
   else {error="Unknown operation or out-of-range value at line "+std::to_string(lineNo);return false;}
   tmp.ops[tmp.count++]=op;
  }
  *this=tmp;error.clear();return true;
 }
 void reset() {for(auto& o:ops)o.state[0]=o.state[1]=0;}
 void process(float* left, float* right, int frames) noexcept {
  float* ch[]{left,right};
  for(size_t i=0;i<count;++i) {
   auto& o=ops[i]; for(int c=0;c<2;++c) for(int n=0;n<frames;++n) {
    auto x=ch[c][n];
    switch(o.type) {
     case ScriptOp::Gain: x*=o.amount;break;
     case ScriptOp::Lowpass: case ScriptOp::Highpass:
      o.state[c]+=o.amount*(x-o.state[c]);x=o.type==ScriptOp::Lowpass?o.state[c]:x-o.state[c];break;
     case ScriptOp::Softclip: x=std::tanh(x*o.amount)/std::tanh(o.amount);break;
    }
    ch[c][n]=std::isfinite(x)?x:0.f;
   }
  }
 }
};
struct MidiEvent { int64_t frame=0; std::array<uint8_t,3> bytes{}; uint8_t size=0; };
template<size_t Capacity> struct MidiTake {
 std::array<MidiEvent,Capacity> events{};size_t count=0;bool overflow=false;
 bool append(int64_t at,const uint8_t* data,int n) noexcept {
  if(n<1||n>3||!data)return false;
  if(count==Capacity){overflow=true;return false;}
  auto& e=events[count++];e.frame=std::max<int64_t>(0,at);e.size=uint8_t(n);
  for(int i=0;i<n;++i)e.bytes[size_t(i)]=data[i];return true;
 }
 void clear() noexcept {count=0;overflow=false;}
};
inline int patternStep(int64_t frame,int64_t framesPerStep,int length=16) noexcept {return framesPerStep>0&&length>0&&frame>=0?int((frame/framesPerStep)%length):-1;}
inline double midiTicks(int64_t frame,double rate,double bpm,int ppq=960) {return rate>0?double(frame)*bpm*ppq/(60.0*rate):0.;}
inline float stereoPeak(const float* l,const float* r,int n) noexcept {float p=0;for(int i=0;i<n;++i)p=std::max(p,std::max(std::abs(l[i]),std::abs(r[i])));return p;}
}
