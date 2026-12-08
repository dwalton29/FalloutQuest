#pragma once
#include <array>
#include "fo3-furniture.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
namespace fo3npc {
// Spatial policy for VR, not Bethesda package or animation semantics.
struct DialoguePolicy {
  static constexpr float TalkRange=3.f,LeaveRange=5.f;
  static constexpr float PanelForward=.25f,PanelBelowHead=.28f;
  static constexpr float BodyThreshold=.55f,BodySpeed=1.15f,HeadLimit=.6f,HeadSpeed=1.8f;
  static constexpr float BlendSeconds=.3f,AnchorTime=.14f;
  static constexpr const char* SpeakingIdle="LooseTalkToPlayerLHCasualB100";
  static constexpr const char* ConversationIdle="LooseListenToPlayerRelaxedB";
};
enum class Activity { Idle, Package, Dialogue, Combat, Dying, Dead, Unconscious };
enum class Animation { Idle, TurnLeft, TurnRight, Conversation, Walk, Speaking, Aim, Attack, Reload, Hit, Death, Run, StepLeft, StepRight, StepBack, AimUp, AimDown, CrouchIdle, CrouchWalk, Count };
enum class CombatAction { Acquire, Pursue, Aim, Attack, Reload, Flee, Search, Reposition, Cover, Wait };
enum class Procedure { None, Executing, Waiting, Completed, Blocked, InvalidTarget, RouteFailed, Unsupported, Interrupted };
// Standalone steering policy, not recovered Bethesda engine constants.
struct MovementPolicy {
  static constexpr float TurnSpeed=3.f,Acceleration=4.f,Braking=3.f;
  static constexpr float StandingTurn=2.1f,CrowdRadius=70.f,CrowdHeight=90.f,CrowdBodyClearance=35.f;
};
inline float Angle(float a){return std::atan2(std::sin(a),std::cos(a));}
struct CombatSearch {
  bool active=false,investigating=false;
  std::array<float,3> origin{};
  double lookUntil=-1,nextCheck=0;
  float heading=0;
  std::size_t nextDirection=0,checkedCount=0;
  std::array<std::array<float,3>,8> checked{};
};
struct RuntimeState {
  fo3furniture::State furniture;
  uint32_t sandboxLastTarget=0,sandboxCycles=0;
  double sandboxNext=0;
  double roamWaitUntil=0;
  double crowdBlockedSince=-1,sandboxBlockedUntil=0,portalOnlyUntil=0;
  float crowdProgressDistance=0;
  std::array<float,3> crowdDestination{};
  uint32_t sandboxBlockedTarget=0;
  double locomotionTime=0;
  // Local-only roaming memory: original PACK schedules and saved progress are untouched.
  std::array<float,3> lastRoamDestination{};
  bool hasLastRoamDestination=false;
  uint32_t scriptLookTarget=0,scriptSpeechToken=0;
  bool scriptLookRotateBody=false;
  uint32_t reference=0,package=0,combatTarget=0,navigationDoor=0,combatWeaponForm=0;
  // One active XTEL approach. No player scene transition is ever queued.
  uint32_t xtelDoor=0,xtelCell=0;
  bool offScene=false;
  Activity activity=Activity::Idle,suspended=Activity::Idle;
  Animation animation=Animation::Idle;
  std::array<float,3> position{},destination{};
  float crouchHeadHeight=0;
  bool packageSneak=false,packageWeaponDrawn=false,teammateSneak=false;
  bool PackageWeaponReady() const {
    return activity==Activity::Package&&packageWeaponDrawn&&!dialogue&&!furniture.Active();
  }
  int passingSide=0;
  double passingUntil=0;
  float aimPitch=0;
  float yaw=0,authoredYaw=0,returnYaw=0,speed=0,headYaw=0,suspendedSpeed=0;
  double authoredMotionUntil=0;
  uint32_t packageEndIdle=0,packagePoseIdle=0;
  double packageEndIdleUntil=-1,scriptIdleUntil=-1;
  bool OwnsAuthoredMotion(double now)const{return Alive()&&activity!=Activity::Combat&&now<authoredMotionUntil;}
  bool dialogue=false,speaking=false,packageKnown=false;
  uint32_t suspendedPackage=0;
  float suspendedPackageWait=0;
  CombatAction action=CombatAction::Acquire;
  CombatAction combatMovement=CombatAction::Acquire;
  CombatSearch search;
  uint8_t tacticalRouteKind=0; // 1 escape, 2 cover, 3 firing-position route.
  std::array<float,3> coverPoint{}, firingPoint{};
  bool hasCoverPoint=false, hasFiringPoint=false;
  double coverUntil=-1;
  double nextManoeuvre=0,manoeuvreUntil=0,nextMeleeDecision=0;
  uint64_t equippedWeapon=0,actionSerial=0;
  std::array<float,3> lastThreat{},pathDestinationGame{};
  bool silentInitialReload=false;
  double nextDoorQuery=0,nextDoorProbe=0,nextThink=0,nextPath=0,nextAttack=0,reloadUntil=0,lastSeen=0,deathAt=0,actionUntil=0;
  double nextStagger=0;
  double actionStart=0,lastActionTime=0,pendingHit=0,hitUntil=0; // Nonlethal authored IDLE reaction gate.
  bool pendingAttack=false;
  uint32_t hitSequence=0; // Per-actor original hit IDLE A/B/C rotation, transient.
  uint32_t fireSequence=0,tacticSequence=0;
  double nextTactic=0,fleeUntil=0,burstUntil=0,burstWaitUntil=0;
  bool moraleFlee=false;
  Procedure procedure=Procedure::None;
  double blockedSince=-1,nextPackageEvaluation=0;
  uint64_t packageRevision=UINT64_MAX;
  int packageMinute=-1;
  uint32_t evaluatedPackage=0,evaluationOwnerPackage=0;
  uint32_t evaluatedXtelDoor=0,evaluatedXtelCell=0;
  uint32_t evaluatedCell=0,evaluatedWorld=0;
  const void* evaluatedGraph=nullptr;
  const void* evaluatedPlayer=nullptr;
  std::array<float,3> evaluatedAnchor{};
  float evaluatedRadius=0;
  // Ephemeral route backoff, owned per actor and per package. A failed
  // priority entry must let other authored entries run until its next retry.
  std::unordered_map<uint32_t,double> packageRetryAfter;
  void Relocate(const std::array<float,3>& point,float facing,bool resident){
    furniture.Clear();position=destination=point;yaw=returnYaw=facing;speed=0;offScene=!resident;
    navigationDoor=xtelDoor=xtelCell=0;blockedSince=crowdBlockedSince=-1;
    hasLastRoamDestination=false;packageRetryAfter.clear();
    nextPath=nextDoorQuery=nextDoorProbe=nextPackageEvaluation=0;packageRevision=UINT64_MAX;
    procedure=Procedure::Interrupted;tacticalRouteKind=0;hasCoverPoint=hasFiringPoint=false;coverUntil=-1;search={};
  }
  bool Alive() const {return activity!=Activity::Dying&&activity!=Activity::Dead&&activity!=Activity::Unconscious;}
  bool CanTalk() const {return Alive()&&activity!=Activity::Combat&&!search.investigating;}
  void BeginCombat(uint32_t target){
    if(!Alive())return;
    if(activity!=Activity::Combat){if(!dialogue){suspended=activity;suspendedPackage=package;}dialogue=false;speaking=false;}
    furniture.RequestExit();aimPitch=0;combatTarget=target;activity=Activity::Combat;speed=0;animation=Animation::Aim;action=CombatAction::Acquire;
    combatMovement=CombatAction::Acquire;tacticalRouteKind=0;hasCoverPoint=hasFiringPoint=false;coverUntil=-1;nextManoeuvre=manoeuvreUntil=nextMeleeDecision=0;crowdBlockedSince=-1;moraleFlee=false;fleeUntil=nextTactic=burstUntil=burstWaitUntil=0;
  }
  void EndCombat(){if(activity!=Activity::Combat)return;aimPitch=0;combatTarget=0;activity=suspended;package=suspendedPackage;speed=0;animation=Animation::Idle;reloadUntil=0;combatMovement=CombatAction::Acquire;tacticalRouteKind=0;hasCoverPoint=hasFiringPoint=false;coverUntil=-1;nextManoeuvre=manoeuvreUntil=nextMeleeDecision=0;crowdBlockedSince=-1;moraleFlee=false;fleeUntil=nextTactic=burstUntil=burstWaitUntil=0;blockedSince=-1;procedure=Procedure::Interrupted;nextPackageEvaluation=0;}
  void Die(double now){if(activity==Activity::Dying||activity==Activity::Dead)return;furniture.Clear();dialogue=speaking=false;combatTarget=0;activity=Activity::Dying;speed=0;animation=Animation::Death;deathAt=now;++actionSerial;}
  void BeginDialogue(){if(dialogue||!CanTalk())return;suspended=activity;suspendedPackage=package;suspendedSpeed=speed;returnYaw=yaw;dialogue=true;activity=Activity::Dialogue;speed=0;}
  void EndDialogue(){if(!dialogue)return;dialogue=false;speaking=false;if(activity!=Activity::Combat){activity=suspended;package=suspendedPackage;speed=suspendedSpeed;}animation=Animation::Idle;blockedSince=-1;procedure=Procedure::Interrupted;nextPackageEvaluation=0;}
  void Face(float desired,float dt,bool scriptedLook=false,bool rotateBody=false){
    const bool tracking=dialogue||scriptedLook;
    if(speed>.01f||(!dialogue&&scriptedLook&&!rotateBody)){
      const float look=tracking?std::clamp(Angle(desired-yaw),-DialoguePolicy::HeadLimit,DialoguePolicy::HeadLimit):0;
      headYaw+=std::clamp(look-headYaw,-DialoguePolicy::HeadSpeed*dt,DialoguePolicy::HeadSpeed*dt);
      return; // Navigation owns the body during locomotion or head-only tracking.
    }
    const bool bodyTracks=dialogue||(scriptedLook&&rotateBody);
    const float error=Angle((bodyTracks?desired:returnYaw)-yaw);
    const bool turn=!furniture.Active()&&(bodyTracks?std::fabs(error)>DialoguePolicy::BodyThreshold:std::fabs(error)>.01f);
    if(turn)yaw=Angle(yaw+std::clamp(error,-DialoguePolicy::BodySpeed*dt,DialoguePolicy::BodySpeed*dt));
    const float look=tracking?std::clamp(Angle(desired-yaw),-DialoguePolicy::HeadLimit,DialoguePolicy::HeadLimit):0;
    headYaw+=std::clamp(look-headYaw,-DialoguePolicy::HeadSpeed*dt,DialoguePolicy::HeadSpeed*dt);
    animation=bodyTracks&&turn?(error>0?Animation::TurnLeft:Animation::TurnRight):dialogue?(speaking?Animation::Speaking:Animation::Conversation):Animation::Idle;
  }
};
// Vanilla GetCurrentAIProcedure values for actions the resident runtime can
// observe directly. An unknown action must not satisfy numeric conditions.
inline int ObservedAIProcedure(const RuntimeState& actor,bool linkedDialogue,uint8_t packageType=0xff){
  if(actor.offScene||!actor.Alive())return -1;
  if(actor.activity==Activity::Dialogue||linkedDialogue)return 4;
  if(actor.activity==Activity::Combat){
    if(actor.moraleFlee)return 16;
    if(actor.search.active)return 36;
    return 13;
  }
  if(actor.furniture.phase==fo3furniture::Phase::Loop){
    const auto* slot=actor.furniture.Selected();
    if(slot)return slot->idleMarker?46:slot->sleep?8:48;
  }
  if(actor.procedure==Procedure::Waiting)return 3;
  if(actor.procedure==Procedure::Completed)return 17;
  if(actor.procedure==Procedure::Blocked)return 49;
  if(actor.activity==Activity::Package&&actor.packageKnown){
    if(actor.xtelDoor)return 0;
    if(actor.procedure==Procedure::Executing){
      switch(packageType){
        case 1:return 11;  // Follow
        case 2:return 12;  // Escort
        case 5:return 7;   // Wander
        case 6:return 0;   // Travel
        case 10:return 34; // Flee outside combat
        case 12:return 45; // Sandbox
        case 13:return 41; // Patrol
        case 14:return 44; // Guard
        case 15:return 19; // Approach dialogue target
      }
    }
  }
  if(actor.activity==Activity::Idle&&actor.procedure==Procedure::None)return 24;
  return -1;
}
inline bool Interrupted(bool loading,bool resident,bool alive,bool combat,float distance){return loading||!resident||!alive||combat||!std::isfinite(distance)||distance>DialoguePolicy::LeaveRange;}
}
