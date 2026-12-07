#pragma once
#include <algorithm>
#include "fo3-weapon-holsters.h"
#include "fo3-weapon-assets.h"
#include "rendering/mesh/fo3-static-nif.h"
#include "fo3-weapon-interaction.h"
#include "fo3-reload-policy.h"

namespace fo3weapon {
// Authored anchors in NIF coordinates. Conversion to metres belongs to the
// runtime boundary; neither model origin nor controller origin is a grip.
enum class ReloadFamily { DetachablePistol, DetachableRifle, Cylinder, Tube, InternalMagazine, Carton, EnergyCell, Heavy, RequiresAudit };
struct Asset {
  fo3anim::Skeleton nodes,firstPerson;
  fo3anim::Clip reloadAnimation;
  std::vector<fo3anim::Transform> aimLocals;
  fo3anim::Matrix cartonPour=fo3anim::Identity();
  bool hasCartonGrip=false;
  fo3anim::Matrix magazineInLeft=fo3anim::Identity();
  bool hasMagazineGrip=false;
  std::vector<int> blocks;
  fo3anim::Matrix handToWeapon=fo3anim::Identity();
  std::array<float,3> muzzle{},muzzleForward{},clip{},slide{},support{};
  fo3anim::Matrix weaponToLeft=fo3anim::Identity();
  std::array<std::string,3> reloadSounds{};
  int muzzleNode=-1,clipNode=-1,slideNode=-1,cartonNode=-1;
  bool valid=false,hasSupport=false,individualAmmo=false;
  bool Decode(const std::vector<uint8_t>& model,
              const std::vector<uint8_t>& skeleton,
              const std::vector<uint8_t>& aim,bool melee=false,
              const std::vector<uint8_t>& grip={}) {
    *this={};
    fo3anim::Skeleton fp;fo3anim::Clip a;fo3anim::Pose p;
    ModelNodes authored;
    if(!DecodeModelNodes(model,authored,!melee)||
       !fo3anim::DecodeSkeleton(skeleton,fp)||!fo3anim::DecodeClip(aim,a)||
       !fo3anim::Sample(fp,a,.1,p))return false;
    if(!grip.empty()){
      fo3anim::Clip overlay;fo3anim::Pose fingers;
      if(fo3anim::DecodeClip(grip,overlay)&&fo3anim::Sample(fp,overlay,.1,fingers))
        fo3anim::OverlayPriority(fp,p,overlay,fingers);
    }
    nodes=std::move(authored.hierarchy);blocks=std::move(authored.blockBones);
    const int hand=fo3anim::FindBone(fp,"Bip01 R Hand"),weapon=fo3anim::FindBone(fp,"Weapon");
    muzzleNode=authored.muzzle;
    fo3anim::Matrix inverse;
    if(hand<0||weapon<0||(!melee&&muzzleNode<0)||!fo3anim::Inverse(p.global[hand],inverse))return false;
    handToWeapon=fo3anim::Multiply(inverse,p.global[weapon]);
    if(muzzleNode>=0){
      muzzle=fo3anim::Point(nodes.bindGlobal[muzzleNode],{});
      muzzleForward=fo3anim::Point(nodes.bindGlobal[muzzleNode],{0,1,0},true);
    }
    cartonNode=fo3anim::FindBone(nodes,"##BBCarton");
    for(const char* node:{"##Clip","##Magazine","##G3Clip","##SRClip","##CSDrum","##MicroFusionCell",
                          "##PLRBattery","##MinigunAmmo","##RRSpike","##NifRound"}){
      clipNode=fo3anim::FindBone(nodes,node);
      if(clipNode>=0)break;
    }
    const int internalPort=fo3anim::FindBone(nodes,"##BreachSlide");
    individualAmmo=fo3anim::FindBone(nodes,"##NifRound")>=0||internalPort>=0||fo3anim::FindBone(nodes,"##RRSpike")>=0;
    slideNode=fo3anim::FindBone(nodes,"##Slide");
    if(slideNode<0)slideNode=fo3anim::FindBone(nodes,"##Bolt");
    if(clipNode>=0)clip=fo3anim::Point(nodes.bindGlobal[clipNode],{});
    if(slideNode>=0)slide=fo3anim::Point(nodes.bindGlobal[slideNode],{});
    const int left=fo3anim::FindBone(fp,"Bip01 L Hand");
    if(left>=0&&fo3anim::Inverse(p.global[weapon],inverse)) {
      weaponToLeft=fo3anim::Multiply(inverse,p.global[left]);
      // Metacarpal origins give a palm centre, not a wrist through the barrel.
      std::array<float,3> palm{};int count=0;
      for(const char* n:{"Bip01 L Hand01","Bip01 L Hand02","Bip01 L Hand03","Bip01 L Hand04"}) {
        const int i=fo3anim::FindBone(fp,n);if(i<0)continue;
        auto q=fo3anim::Point(p.global[i],{});for(int c=0;c<3;c++)palm[c]+=q[c];++count;
      }
      if(count){for(float&v:palm)v/=count;support=fo3anim::Point(inverse,palm);hasSupport=true;}
    }
    if(clipNode<0)clip=internalPort>=0?fo3anim::Point(nodes.bindGlobal[internalPort],{}):support;
    aimLocals=std::move(p.local);firstPerson=std::move(fp);valid=true;return true;
  }
  bool Reload(const std::vector<uint8_t>& bytes) {
    fo3anim::Clip animation;if(!fo3anim::DecodeClip(bytes,animation))return false;
    reloadAnimation=animation;hasMagazineGrip=hasCartonGrip=false;reloadSounds={};
    size_t i=0;float contact=-1;
    for(const auto&key:animation.textKeys)if(key.text.compare(0,7,"Sound: ")==0&&i<reloadSounds.size()){
      if(i==1)contact=key.time;
      reloadSounds[i++]=key.text.substr(7);
    }
    int prop=clipNode;
    if(cartonNode>=0){
      // The middle of the authored visible carton interval is the held pour.
      for(const auto& track:animation.properties){
        if(track.kind!=fo3anim::PropertyKind::Visibility||track.bone!=nodes.bones[cartonNode].name)continue;
        const auto first=std::find_if(track.values.keys.begin(),track.values.keys.end(),
                                     [](const auto& key){return key.value[0]>0;});
        if(first==track.values.keys.end())continue;
        const auto end=std::find_if(first,track.values.keys.end(),[](const auto& key){return key.value[0]==0;});
        if(end==track.values.keys.end())continue;
        contact=(first->time+end->time)*.5f;prop=cartonNode;break;
      }
    }
    const int left=fo3anim::FindBone(firstPerson,"Bip01 L Hand"),weapon=fo3anim::FindBone(firstPerson,"Weapon");
    fo3anim::Pose hands,model;fo3anim::Matrix inverse;
    if(std::isfinite(animation.frequency)&&animation.frequency>0&&contact>=animation.start&&left>=0&&weapon>=0&&prop>=0&&
       fo3anim::Sample(firstPerson,animation,(contact-animation.start)/animation.frequency,hands)&&
       fo3anim::Sample(nodes,animation,(contact-animation.start)/animation.frequency,model)&&
       fo3anim::Inverse(hands.global[left],inverse)){
      magazineInLeft=fo3anim::Multiply(fo3anim::Multiply(inverse,hands.global[weapon]),model.delta[size_t(prop)]);
      if(prop==cartonNode){hasCartonGrip=true;cartonPour=model.global[size_t(prop)];}
      else hasMagazineGrip=true;
    }
    return hasCartonGrip||i==3;
  }
  ReloadFamily ReloadInteraction(const Definition&d)const {
    if(d.CartonReload()&&hasCartonGrip)return ReloadFamily::Carton;
    if(d.animation==4||d.animation==7)return ReloadFamily::EnergyCell;
    if(d.animation>=8)return ReloadFamily::Heavy;
    // Reload A plus authored detachable component and charging-action node.
    // Other A/E/etc animations alone do not prove a magazine/cylinder family.
    if(d.reload==0&&clipNode>=0&&slideNode>=0){
      if(d.animation==3)return ReloadFamily::DetachablePistol;
      if(d.animation==6)return ReloadFamily::DetachableRifle;
    }
    return ReloadFamily::RequiresAudit;
  }
  float ReloadClipSeconds()const {
    const auto& c=reloadAnimation;
    if(c.tracks.empty()||!(c.frequency>0)||!(c.stop>c.start))return 0;
    const float seconds=(c.stop-c.start)/c.frequency;
    return std::isfinite(seconds)?seconds:0.f;
  }
  bool Descendant(uint32_t block,int parent)const {
    if(parent<0||block>=blocks.size())return false;
    for(int i=blocks[block];i>=0;i=nodes.bones[i].parent)if(i==parent)return true;
    return false;
  }
};
// VR access policy, documented centrally in body space (Y up, Z rear).
// Hip follows the authored right thigh origin; shoulder follows solved clavicle.
// Hip/Back access volumes are shared with loose-item shoulder stowing.
// Access and presentation are deliberately separate VR adaptations. Keep the
// generous thigh access volume where the hand expects it, but render a holstered
// sidearm slightly outward/up/forward so the authored model is visible beside
// the player's body instead of being buried in the thigh mesh.
inline V HipDisplay(const Zone& hip){return hip.center+fo3vr::Rotate(hip.body,{.045f,.055f,-.055f});}

inline V BackDisplay(const Zone& back){return back.center+fo3vr::Rotate(back.body,{0,-.10f,.03f});}
inline Zone Pouch(V pelvis,const R&body){return {pelvis+fo3vr::Rotate(body,{-.22f,-.06f,.015f}),body,{.18f,.18f,.18f}};}
}
