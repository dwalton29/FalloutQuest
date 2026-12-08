#include <functional>
#pragma once
#include <array>
#include <cstdint>
#include <cmath>
#include <string>
#include <unordered_map>
#include <vector>
namespace fo3weapon {
enum class Family { Unarmed, Melee, Pistol, EnergyPistol, Rifle, EnergyRifle, Heavy, Thrown };
struct Definition {
  uint32_t soundLevel=UINT32_MAX;
  uint32_t animation=0,ammo=0,projectile=0,firstPerson=0,flags2=0,skill=0;
  uint32_t fire3D=0,fire2D=0,dry=0,equip=0,unequip=0,criticalEffect=0;
  uint8_t flags=0,grip=255,reload=255,attackAnimation=255,ammoUse=0,pellets=0,clip=0;
  uint16_t damage=0,criticalDamage=0;
  uint8_t vatsChance=0;
  float vatsAP=0,limbDamageMult=1;
  float animationMult=1,attackMult=1,minSpread=0,spread=0,minRange=0,maxRange=0;
  float rate=0,shotsPerSecond=0,reloadTime=0,delayMin=0,delayMax=0;
  float rumbleLeft=0,rumbleRight=0,rumbleDuration=0,degradationOverride=0,criticalMult=0;
  std::string embeddedNode;
  bool valid=false;
  bool Automatic() const {return flags&2;}
  bool HandGrenade() const {return valid && animation==10 && projectile;}
  bool Firearm() const {return valid&&animation>=3&&animation<=9&&ammo&&clip&&ammoUse&&pellets;}
  bool LongGun() const {return animation>=5&&animation<=9;}
  bool TwoHandMelee() const {return valid&&animation==2;}
  bool Physical() const {return Firearm()||TwoHandMelee();}
  bool BackHolster() const {return LongGun()||TwoHandMelee();}
  bool CartonReload() const {return Firearm()&&animation==5&&reload==4&&attackAnimation==32;}
  Family Classification() const {
    switch(animation){case 0:return Family::Unarmed;case 1:case 2:return Family::Melee;
    case 3:return Family::Pistol;case 4:return Family::EnergyPistol;case 5:case 6:return Family::Rifle;
    case 7:return Family::EnergyRifle;case 8:case 9:return Family::Heavy;default:return Family::Thrown;}
  }
};
struct Projectile {
  uint16_t flags=0,type=0;
  float gravity=0,speed=0,range=0,flashDuration=0,impactForce=0;
  uint32_t explosion=0;
  std::string model,flashModel;
  float detonationTime=0;
  bool TimedGrenade() const {return type==2 && (flags&2) && explosion && std::isfinite(detonationTime) && detonationTime>0;}
  bool DirectFire() const {return (type==1||type==4)&&!explosion&&range>0;}
  bool ImpactMissile() const {return type==1 && flags==2 && explosion && speed>0 && range>0;}
  bool Hitscan() const {return (flags&1)!=0;}
};
struct BodyPart {
  std::string name,node,target;
  uint8_t type=0,flags=0,healthPercent=0,chance=0;
  float damageMult=1;
};
struct VatsSettings {
  // Retail EXE GMST defaults. Fallout3.esm overrides AP costs and burst times.
  float pistolAP=1,rifleAP=1,launcherAP=1,restoreRate=1;
  float maxChance=95,maxDistance=5000,hitMult=1,skillFactor=1,distanceFactor=2,spreadMult=1;
  float burst=.43f,longBurst=.75f,playbackDelay=3;
  int targetAngle=15;
};
struct Definitions {
  struct Actor {
    uint32_t flags=0,templateId=0;uint16_t templates=0,level=1,minLevel=1,maxLevel=0;
    int32_t health=0;uint8_t endurance=0,perception=0,agility=0;bool creature=false;
    int16_t creatureDamage=0;
    uint8_t creatureReach=0;
    std::array<uint8_t,14> skills{};
  };
  // FO3 CSSD, not the shorter/different FNV combat-style layout.
  struct CombatStyle {
    float waitMin=0,waitMax=0,fireMin=0,fireMax=0,rangeMin=0,rangeMax=0,radius=0,delayMin=0,delayMax=0;
    float pauseMin=0,pauseMax=0,coverRadius=0,coverChance=0;
    uint8_t dodgeChance=0,leftRightChance=0;
    std::array<float,8> manoeuvreTimers{};bool manoeuvresValid=false;
    uint8_t meleeAttackChance=0;float meleeHoldMin=0,meleeHoldMax=0,recoilAttackBonus=0,unarmedAttackBonus=0;
    bool meleeValid=false;std::array<float,21> advanced{};bool advancedValid=false;
    uint32_t restrictions=0;uint16_t flags=0;bool valid=false;
  };
  std::unordered_map<uint32_t,Actor> actors;
  std::unordered_map<uint32_t,std::vector<BodyPart>> bodyParts;
  uint32_t humanoidBodyParts=0;
  VatsSettings vats;
  struct LevelledActorEntry {uint16_t level=0,count=0;uint32_t actor=0;};
  struct LevelledActor {uint8_t chanceNone=0,flags=0;uint32_t chanceGlobal=0;bool valid=false;std::vector<LevelledActorEntry> entries;};
  std::unordered_map<uint32_t,LevelledActor> levelledActors;
  // A source exists only if every authored list entry resolves to identical
  // statistics. This is not a random spawn/appearance/inventory selection.
  std::unordered_map<uint32_t,uint32_t> invariantStatistics;
  std::unordered_map<uint32_t,CombatStyle> styles;
  uint32_t defaultCombatStyle=0; // Resolve original DefaultCombatstyle EDID.
  std::unordered_map<uint32_t,std::unordered_map<uint32_t,int32_t>> relations;
  std::unordered_map<uint32_t,float> armourDR;
  std::unordered_map<uint32_t,Projectile> projectiles;
  std::unordered_map<uint32_t,std::string> models;
  float damageGun=0,damageEnergy=0,damageLauncher=0;
  float skillBase=0,skillMult=0,conditionBase=0,conditionMult=0;
  float meleeConditionBase=.5f,meleeConditionMult=.5f;
  float unarmedBase=0,unarmedMult=0;
  float npcHealthLevel=0,npcHealthEndurance=0;
  float detectionDistance=0,drMax=85;
};
struct WorldPose {
  uint32_t cell=0,world=0;
  std::array<float,3> position{},velocity{},angularVelocity{};
  std::array<float,4> rotation{0,0,0,1};
};
// Additional immutable records must not change the legacy catalog fingerprint.
bool Relevant(const std::string& type);
bool DecodeWeapon(const std::vector<uint8_t>& payload,Definition& out);
void Decode(Definitions& out,const std::string& type,uint32_t id,const std::vector<uint8_t>& payload);
void FinalizeStatistics(Definitions& out);
using ActorSelector=std::function<uint32_t(uint32_t)>;
const Definitions::Actor* ActorStatistics(const Definitions&,uint32_t base,const ActorSelector& select={});
bool ValidPose(const WorldPose& pose);
}
