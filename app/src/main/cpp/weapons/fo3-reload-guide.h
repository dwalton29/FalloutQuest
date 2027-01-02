#pragma once
#include "fo3-reload-policy.h"

namespace fo3weapon {
// A read-only description of the current interaction, after inventory transfers.
// Never advance a tutorial counter. Regrips, interruptions and restored saves
// can enter any of these states.
enum class ReloadTarget { None, Pouch, Socket, Slide, Pull, Pour };
struct ReloadHint {
  const char* text="";
  ReloadTarget target=ReloadTarget::None;
};
struct ReloadView {
  bool broken=false, empty=false, spare=false, needsAction=false;
  bool button=false, playing=false, supporting=false, leftBusy=false;
  bool carton=false, individual=false, pistol=false, charging=false;
  bool carrying=false, aligned=false;
  AmmoGrip grip=AmmoGrip::Free;
};
inline ReloadHint NextReloadHint(const ReloadView& v){
  using T=ReloadTarget;
  if(v.playing)return {};
  if(v.broken)return {"Weapon broken"};
  if(v.button){
    if(!v.empty&&!v.needsAction)return {};
    return v.spare||(v.needsAction&&!v.empty)?ReloadHint{"Press B to reload"}:ReloadHint{"Out of ammo"};
  }
  if(v.charging)return {"Pull straight back",T::Pull};
  if(v.grip==AmmoGrip::Seated)return {"Pull the magazine clear",T::Socket};
  if(v.grip==AmmoGrip::Removed)return {"Release the left grip"};
  if(v.carrying||v.grip==AmmoGrip::Spare){
    if(v.carton)return {v.aligned?"Hold to pour":"Tilt the carton over the opening",T::Pour};
    if(v.aligned)return {"Release left grip to load",T::Socket};
    return {v.individual?"Move the round to the opening":"Move ammo to the glowing slot",T::Socket};
  }
  if(!v.needsAction&&!v.empty)return {};
  if(v.empty&&!v.spare)return {"Out of ammo"};
  if(v.supporting||v.leftBusy)return {"Free your left hand"};
  if(v.needsAction&&!v.empty)
    return {v.pistol?"Grip the slide with your left hand":"Grip the bolt with your left hand",T::Slide};
  if(v.carton||v.needsAction||v.individual)
    return {v.carton?"Left grip at waist for BBs":"Left grip at waist for ammo",T::Pouch};
  return {v.pistol?"Press B to eject the magazine":"Press B or pull out the magazine",T::Socket};
}
} // namespace fo3weapon
