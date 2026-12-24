#include "../Source/TimelineMath.h"
#include <cassert>
#include <cmath>
#include <iostream>
int main(){
 zi::ItemTime h{1.0,0.5,4.0},t;double sample=0;
 assert(!zi::sourceSample(h,.99,48000,sample));
 assert(zi::sourceSample(h,1.25,48000,sample)&&std::abs(sample-36000)<.1);
 assert(!zi::sourceSample(h,5.0,48000,sample));
 assert(!zi::splitItemTime(h,t,1.0));
 assert(zi::splitItemTime(h,t,3.0));
 assert(h.duration==2.0&&t.start==3.0&&t.offset==2.5&&t.duration==2.0);
 assert(zi::stepVelocity(0)==0&&zi::stepVelocity(1)<zi::stepVelocity(2));
 std::cout<<"Timeline offsets, split continuity, and step accent passed\n";
}
