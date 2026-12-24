#pragma once
#include <algorithm>
#include <cmath>
namespace zi {
struct ItemTime { double start=0, offset=0, duration=0; };
inline bool sourceSample(const ItemTime& item,double outputSec,double sourceRate,double& sample) {
 const double local=outputSec-item.start;if(local<0||local>=item.duration)return false;
 sample=(item.offset+local)*sourceRate;return std::isfinite(sample)&&sample>=0;
}
inline bool splitItemTime(ItemTime& head,ItemTime& tail,double timelineCursor) {
 const double cut=timelineCursor-head.start;if(cut<=.01||cut>=head.duration-.01)return false;
 tail=head;tail.start+=cut;tail.offset+=cut;tail.duration-=cut;head.duration=cut;return true;
}
inline float stepVelocity(int step) {return step==2?1.f:step==1?.55f:0.f;}
}
