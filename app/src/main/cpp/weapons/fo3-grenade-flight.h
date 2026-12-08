#pragma once
#include "player/fo3-vr-body.h"

namespace fo3weapon {
// Grip release can arrive a few frames after the fastest part of a swing.
struct ThrowSampleWindow {
  struct Sample {double end=0;fo3vr::V velocity{};};
  std::array<Sample,16> samples{};
  size_t next=0;
  void Add(double now,float dt,fo3vr::V displacement) {
    if(dt<.001f || dt>.12f || !fo3vr::Finite(displacement)) return;
    samples[next]={now,displacement*(1/dt)};
    next=(next+1)%samples.size();
  }
  fo3vr::V Release(double now,float limit) const {
    fo3vr::V best{};
    float fastest=0;
    for(const auto& sample:samples){
      const double age=now-sample.end;
      if(age<0 || age>=.10) continue;
      const float speed=fo3vr::Length(sample.velocity)*float(1-.5*age/.10);
      if(speed>fastest){fastest=speed;best=fo3vr::Unit(sample.velocity)*speed;}
    }
    // Preserve gentle drops. Give deliberate throws more reach within the PROJ speed.
    const float gain=1+std::clamp((fastest-.45f)/2.f,0.f,1.f);
    return fastest>0?best*(std::min(limit,fastest*gain)/fastest):fo3vr::V{};
  }
};

struct GrenadeFlight {
  fo3vr::V position{},velocity{},angular{};
  fo3vr::R rotation=fo3vr::Identity();
  float remaining=0;
  bool resting=false;
};

// Advance to the earlier of this frame or the fuse expiry, including while resting.
template<class Trace>
bool AdvanceGrenade(GrenadeFlight& f,float dt,float gravity,Trace&& trace) {
  using fo3vr::V;
  for (float left=std::min(dt,f.remaining);left>0 && !f.resting;) {
    const float step=std::min(left,.012f);left-=step;
    const float spin=fo3vr::Length(f.angular);
    if (spin>.0001f) f.rotation=fo3vr::Multiply(fo3vr::Axis(f.angular,spin*step),f.rotation);
    f.velocity.y-=gravity*9.80665f*step;
    const V delta=f.velocity*step;
    const float length=fo3vr::Length(delta);
    if (length<.00001f) continue;
    const V ray=delta*(1/length);
    float distance=0;
    V normal{};
    if (!trace(f.position,ray,length+.025f,distance,normal)) {f.position=f.position+delta;continue;}
    normal=fo3vr::Unit(normal);
    if (fo3vr::Dot(ray,normal)>0) normal=normal*-1;
    f.position=f.position+ray*distance+normal*.026f;
    const V perpendicular=normal*fo3vr::Dot(f.velocity,normal);
    f.velocity=(f.velocity-perpendicular)*.70f-perpendicular*.35f;
    f.angular=f.angular*.65f;
    f.resting=normal.y>.65f && fo3vr::Length(f.velocity)<.30f;
  }
  f.remaining-=dt;
  return f.remaining<=0;
}
}
