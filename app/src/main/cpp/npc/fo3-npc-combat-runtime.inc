#include "fo3-combat-animation.h"
#include "audio/fo3-animation-sounds.h"
#include "world/interaction/fo3-interaction-ray.h"
#include "rendering/performance-capture.h"
static void Q230ClearCombatPath(Q230ActorVisual& actor) {
  actor.aiPathGame.clear();actor.aiPathSurfaces.clear();actor.aiPathIndex=0;
  actor.runtime.navigationDoor=0;actor.runtime.blockedSince=-1;actor.runtime.nextPath=0;
}
static void Q230RetireSearch(Q230ActorVisual& actor) {
  if(!actor.runtime.search.active)return;
  actor.runtime.search={};actor.runtime.headYaw=0;
  Q230ClearCombatPath(actor);
  actor.lastFrame=UINT64_MAX;
}
static void Q230StopScriptCombat(Q230ActorVisual& actor,double now) {
  auto& state=actor.runtime;
  const bool fighting=state.activity==fo3npc::Activity::Combat;
  const bool investigating=state.search.investigating;
  if(state.combatTarget==fo3player::PlayerRef||investigating){
    actor.playerDetection.phase=fo3sneak::Phase::Normal;
    actor.playerDetection.detected=false;
    if(gPlayerSession)gPlayerSession->player.SetScriptActorDetectedPlayer(actor.source.refFormId,false);
  }
  Q230RetireSearch(actor);
  state.EndCombat();state.pendingAttack=false;
  if(fighting){state.packageEndIdle=0;state.packageEndIdleUntil=-1;}
  Q230ClearCombatPath(actor);
  state.nextThink=now+.25;
  if(fighting||investigating)Q240ResumePackageWait(actor,now);
}
// Resident actor simulation. Immutable assets are prepared in the scene worker.
// Nonresident actors retain canonical game-coordinate state and do not advance.
#ifndef FO3_NPC_COMBAT_HOST_TEST
static fo3anim::Matrix Q230PosedWeaponMatrix(const Q230ActorVisual& actor) {
  const int bone=fo3anim::FindBone(actor.skeleton,"Weapon");
  if(bone<0||size_t(bone)>=actor.pose.global.size()||actor.rigs.empty())return fo3anim::Identity();
  auto inverseBasis=fo3anim::Identity();
  inverseBasis[0]=FO3_UNITS_PER_METRE;inverseBasis[5]=inverseBasis[10]=0;
  inverseBasis[6]=FO3_UNITS_PER_METRE;inverseBasis[9]=-FO3_UNITS_PER_METRE;
  auto offset=fo3anim::Identity();offset[13]=-FLOOR_Y;offset[14]=-SCENE_FORWARD;
  return fo3anim::Multiply(fo3anim::Multiply(actor.dialogueRoot,
    fo3anim::Multiply(actor.rigs[0].scenePlacement,actor.pose.global[bone])),fo3anim::Multiply(inverseBasis,offset));
}
static fo3anim::Matrix Q230WeaponMatrix(Q230ActorVisual& actor) {
  Q230UpdateActor(actor);
  return Q230PosedWeaponMatrix(actor);
}
static void Q230RenderWeapon(Q230ActorVisual& actor,bool alpha) {
  if(!gPlayerSession)return;
  const auto& player=gPlayerSession->player;
  const auto state=player.Snapshot().actors.find(actor.source.refFormId);
  const bool alert=state!=player.Snapshot().actors.end()&&state->second.alert&&!state->second.dead;
  if(!alert&&actor.runtime.activity!=fo3npc::Activity::Combat&&!actor.runtime.PackageWeaponReady())return;
  const auto* owned=player.ActorWeapon(actor.source.refFormId);
  if(!owned||(!alert&&actor.runtime.equippedWeapon!=owned->id))return;
  const auto prepared=actor.combatWeapons.find(owned->formId);if(prepared==actor.combatWeapons.end())return;
  const auto transform=Q230PosedWeaponMatrix(actor);
  for(size_t index:prepared->second.gpu){auto& o=actor.objects[index];if(o.alphaBlend!=alpha)continue;
    std::copy(transform.begin(),transform.end(),o.q220DynamicTransform);
    PrepareFo3InteriorObjectLights(o,nullptr);glEnable(GL_DEPTH_TEST);glDepthMask(o.zBufferWriteQ1200?GL_TRUE:GL_FALSE);
    if(alpha){glEnable(GL_BLEND);glBlendFunc(Q1150BlendFactor(o.alphaSourceBlend,true),Q1150BlendFactor(o.alphaDestBlend,false));}
    DrawSceneObject(o);
  }
}
#endif
static bool Q230Target(uint32_t reference,std::array<float,3>& point,uint32_t& base) {
  FQ_PERF_SCOPE(Target);
  if(!gPlayerSession||gPlayerSession->player.ActorGhost(reference)||gPlayerSession->player.ActorHealth(reference)<=0)return false;
  if(reference==0x14){base=7;
#ifdef FO3_NPC_COMBAT_HOST_TEST
    point={gQ210Head[0],gQ210Head[1],gQ210Head[2]};return true;
#else
    // VR has no rendered player head. Aim at the original posed torso bone,
    // which is inside the same authored skin used by canonical shot collision.
    for(const auto& part:gQ211PlayerRigParts)for(size_t i=0;i<part.boneNames.size();++i){
      if(part.boneNames[i]!="bip01 spine2")continue;
      const auto mapped=std::find(part.skin.mapping.sources.begin(),part.skin.mapping.sources.end(),int(i));
      if(mapped==part.skin.mapping.sources.end())continue;
      const size_t slot=size_t(mapped-part.skin.mapping.sources.begin())+1;
      if(slot>=part.skin.palette.size())continue;
      const auto bind=Q211BindBonePoint(part.bones[i]);const std::array<float,3> pivot{bind.x,bind.y,bind.z};
      const auto posed=fqskin::Transform(part.skin.palette[slot].data(),pivot.data(),false);
      const auto world=Q211TransformPoint(gQ210PlayerRoot,{posed[0],posed[1],posed[2]});
      point={world.x,world.y,world.z};return true;
    }
    // Actual tracked headset pose is a truthful perception/aiming target even
    // when the optional posed torso mapping is unavailable. Projectile
    // damage still requires collision with the canonical skinned player body.
    static bool loggedFallback=false;
    if(std::isfinite(gQ210Head[0])&&std::isfinite(gQ210Head[1])&&
       std::isfinite(gQ210Head[2])&&gSceneReady){
      point={gQ210Head[0],gQ210Head[1],gQ210Head[2]};
      if(!loggedFallback){loggedFallback=true;
        Q6H_LOGI("NPC COMBAT PLAYER TARGET source=tracked-head reason=spine2-unavailable rigParts=%zu",
                 gQ211PlayerRigParts.size());}
      return true;
    }
    static bool loggedMissing=false;
    if(!loggedMissing){loggedMissing=true;
      Q6H_LOGI("NPC COMBAT PLAYER TARGET UNAVAILABLE reason=no-posed-torso-or-tracked-head rigParts=%zu",
               gQ211PlayerRigParts.size());}
    return false;
#endif
  }
  for(auto& target:gQ230NpcActors)if(target.source.refFormId==reference&&!target.runtime.offScene&&target.runtime.Alive()){
    Q230UpdateActor(target);base=target.source.baseFormId;
    if(Q230LiveBone(target,target.chestBone,point)||Q230LiveBone(target,target.headBone,point))return true;
    std::array<float,3> lo{},hi{};
    if(!Q230LiveBounds(target,lo,hi))return false;
    for(size_t axis=0;axis<3;++axis)point[axis]=(lo[axis]+hi[axis])*.5f;
    return std::all_of(point.begin(),point.end(),[](float value){return std::isfinite(value);});
  }
  return false;
}
static bool Q230AllyInLineOfFire(uint32_t shooter,uint32_t target,const std::array<float,3>& origin,
                               const std::array<float,3>& direction,float distance){
  for(auto& other:gQ230NpcActors){
    const auto ref=other.source.refFormId;
    if(ref==shooter||ref==target||other.runtime.offScene||!other.runtime.Alive())continue;
    if(!fo3npc::Friendly(fo3npc::Relationship(gPlayerSession->player,shooter,ref)))continue;
    std::array<float,3> lo{},hi{};
    float entry=0;
    if(Q230LiveBounds(other,lo,hi)&&fo3interaction::Box(origin,direction,lo,hi,distance,entry))
      return true;
  }
  return false;
}
static bool Q230Sight(Q230ActorVisual& actor,uint32_t target,const std::array<float,3>& point) {
  FQ_PERF_SCOPE(Sight);
  Q230UpdateActor(actor);std::array<float,3> eye{};
  if(!Q230LiveBone(actor,actor.headBone,eye)&&!Q230LiveBone(actor,actor.chestBone,eye)){
    std::array<float,3> lo{},hi{};
    if(!Q230LiveBounds(actor,lo,hi))return false;
    for(size_t axis=0;axis<3;++axis)eye[axis]=(lo[axis]+hi[axis])*.5f;
    eye[1]=lo[1]+(hi[1]-lo[1])*.85f;

  }
  const float dx=point[0]-eye[0],dy=point[1]-eye[1],dz=point[2]-eye[2],length=std::sqrt(dx*dx+dy*dy+dz*dz);
  return length>.01f&&!HasFo3InteractionOccluder(eye[0],eye[1],eye[2],dx/length,dy/length,dz/length,length,target);
}
#if !defined(FO3_NPC_COMBAT_HOST_TEST) || defined(FO3_NPC_DETECTION_HOST_TEST)
#include "fo3-sneak-observer-runtime.inc"
#endif
static void Q230PersistActor(Q230ActorVisual& actor) {
  FQ_PERF_SCOPE(Persistence);
  if(!gPlayerSession||!actor.stateRestored||actor.runtime.offScene)return;
  auto& p=gPlayerSession->player;fo3player::ActorState saved;
  saved.cell=gCurrentCellFormId;saved.world=gExteriorWorldspaceQ1890;
  if(actor.navigationGraph&&actor.aiPathIndex<actor.aiPathSurfaces.size()){
    const auto face=actor.aiPathSurfaces[actor.aiPathIndex];
    const auto cell=actor.navigationGraph->meshes[face.first]->cellFormId;if(cell)saved.cell=cell;
  }
  saved.position=Q240GamePosition(actor);saved.yaw=actor.runtime.yaw;
  saved.package=actor.aiPackage;saved.sequence=actor.aiSequence;
  const auto package=p.Definitions().pipboy.packages.find(actor.aiPackage);
  if(package!=p.Definitions().pipboy.packages.end()&&package->second.type==13&&actor.runtime.Alive())
    saved.packageWaitSeconds=(actor.runtime.activity==fo3npc::Activity::Combat||actor.runtime.search.investigating)?actor.runtime.suspendedPackageWait:
      (actor.aiPathGame.empty()?float(std::max(0.,actor.aiRepathAt-std::max(0.,actor.aiLastUpdate))):0);
  const auto old=p.Snapshot().actors.find(actor.source.refFormId);
  if(old!=p.Snapshot().actors.end()){
    saved.hostile=old->second.hostile;saved.alert=old->second.alert;saved.weaponLocked=old->second.weaponLocked;
  }
  saved.dead=(old!=p.Snapshot().actors.end()&&old->second.dead)||(p.ActorHealth(actor.source.refFormId)==0&&!p.ActorKnockedOut(actor.source.refFormId)&&!p.Essential(actor.source.refFormId));
  const auto* weapon=p.ActorWeapon(actor.source.refFormId);saved.equippedWeapon=weapon?weapon->id:0;
  p.UpdateActor(actor.source.refFormId,saved);
#ifndef FO3_NPC_COMBAT_HOST_TEST
  if(actor.ragdollStarted&&actor.corpsePose)p.SetCorpsePose(actor.source.refFormId,*actor.corpsePose);
#endif
}
static const fo3pipdata::PackageDefinition* Q230CurrentPackage(const Q230ActorVisual& actor) {
  const auto& packages=gPlayerSession->player.Definitions().pipboy.packages;
  const uint32_t id=actor.aiPackage?actor.aiPackage:actor.runtime.package;
  const auto found=packages.find(id);return found==packages.end()?nullptr:&found->second;
}
static const fo3pipdata::PackageDefinition* Q230PerceptionPackage(Q230ActorVisual& actor,uint32_t& id,std::array<float,3>& anchor,double now) {
  if(actor.runtime.dialogue||actor.runtime.activity==fo3npc::Activity::Combat){id=actor.aiPackage?actor.aiPackage:actor.runtime.package;return Q230CurrentPackage(actor);}
  float radius=0;
  return Q280EvaluatePackage(actor,now,id,anchor,radius);
}
static const fo3weapon::Definitions::CombatStyle* Q230Style(const Q230ActorVisual& actor) {
  const auto& c=gPlayerSession->player.Definitions();const auto* package=Q230CurrentPackage(actor);
  const auto& overrides=gPlayerSession->player.Snapshot().combatStyleOverrides;
  const auto override=overrides.find(actor.source.refFormId);
  uint32_t id=package?package->combatStyle:0;
  if(override!=overrides.end())id=override->second;
  if(!id){const auto* traits=gPlayerSession->player.ActorCategory(actor.source.refFormId,1);if(!traits)return nullptr;id=traits->combatStyle;}
  if(!id)id=c.weapons.defaultCombatStyle;
  const auto style=c.weapons.styles.find(id);return style==c.weapons.styles.end()||!style->second.valid?nullptr:&style->second;
}
// Only the supported actor-reference Follow/Escort families have a leader.
// The evidence is canonical damage hostility or a resident actor currently
// targeting that leader. Ordinary faction assistance does not bypass Defensive.
static bool Q230DefendsLeader(const Q230ActorVisual& actor,const fo3pipdata::PackageDefinition* package,uint32_t attacker) {
  if(!package||(package->type!=1&&package->type!=2)||!package->target.valid||package->target.type!=0)return false;
  const uint32_t leader=package->target.value;if(!leader||leader==actor.source.refFormId||attacker==leader)return false;
  std::array<float,3> position{};if(!Q240PackageActorTarget(actor,leader,position))return false;
  const auto& states=gPlayerSession->player.Snapshot().actors;const auto state=states.find(leader);
  if(state!=states.end()&&state->second.hostile==attacker)return true;
  for(const auto& threat:gQ230NpcActors)if(threat.source.refFormId==attacker&&threat.runtime.Alive()&&
      threat.runtime.activity==fo3npc::Activity::Combat&&threat.runtime.combatTarget==leader)return true;
  return false;
}
static bool Q230StyleAllowsWeapon(const fo3weapon::Definitions::CombatStyle* style,const fo3weapon::Definition& weapon){
  return !style||style->restrictions!=(weapon.Firearm()?1u:2u);
}
static bool Q230SelectWeapon(Q230ActorVisual& actor,float targetRange=NAN,bool audible=true) {
  FQ_PERF_SCOPE(WeaponChoice);
  auto& p=gPlayerSession->player;
  const auto* contents=p.ContainerContents(actor.source.refFormId);
  if(!contents&&!actor.source.creature)return false;
  const auto* style=Q230Style(actor);const auto* package=Q230CurrentPackage(actor);
  if(package&&!p.Snapshot().combatStyleOverrides.count(actor.source.refFormId)&&(!package->combatStyleValid||(package->combatStyle&&!style))){Q240AiLogOnce(actor.source.refFormId,actor.aiPackage,"unsupported package CSTY "+std::to_string(package->combatStyle));return false;}
  const auto* current=p.ActorWeapon(actor.source.refFormId);
  if(current&&current->id==actor.runtime.equippedWeapon&&
     (actor.runtime.pendingAttack||actor.runtime.reloadUntil>0||(actor.runtime.actionUntil>0&&actor.runtime.actionUntil>actor.aiLastUpdate))){
    const auto prepared=actor.combatWeapons.find(current->formId);
    if(prepared!=actor.combatWeapons.end()&&prepared->second.ready){
      if(Q230StyleAllowsWeapon(style,prepared->second.definition))return true;
      actor.runtime.pendingAttack=false;
      actor.runtime.reloadUntil=actor.runtime.actionUntil=0;
      actor.runtime.action=fo3npc::CombatAction::Acquire;
    }
  }
  bool bestInRange=false;
  float best=-1;uint64_t selected=0;uint32_t form=0;
  if(contents)for(const auto& s:*contents){const auto prepared=actor.combatWeapons.find(s.formId);
    if(prepared==actor.combatWeapons.end()||!prepared->second.ready||s.condition<=0)continue;
    const auto saved=p.Snapshot().actors.find(actor.source.refFormId);
    if(current&&saved!=p.Snapshot().actors.end()&&saved->second.weaponLocked&&s.id!=current->id)continue;
    const auto& d=prepared->second.definition;const bool ranged=d.Firearm();
    if(!Q230StyleAllowsWeapon(style,d))continue;
    if(ranged&&!s.loadedRounds){bool reserve=false;for(const auto& ammo:*contents)if(ammo.formId==d.ammo&&ammo.count>=d.ammoUse)reserve=true;if(!reserve)continue;}
    const auto& clip=prepared->second.clips[1];
    const float duration=(clip.stop-clip.start)/std::max(.01f,d.attackMult);
    const float rate=ranged?(d.Automatic()?d.rate:d.shotsPerSecond):(duration>0?1.f/duration:1.f);
    const bool inRange=!std::isfinite(targetRange)||targetRange<=d.maxRange*(ranged&&style?style->rangeMax:1.f);
    const float score=d.damage*s.condition*std::max(rate,.01f);
    if((inRange&&!bestInRange)||(inRange==bestInRange&&score>best)){best=score;bestInRange=inRange;selected=s.id;form=s.formId;}
  }
  if(!selected){
    if(!actor.source.creature&&style&&style->restrictions==2)return false;
    const auto& names=p.Definitions().pipboy.formNames;
    const auto fists=names.find("fists");
    if(fists==names.end())return false;
    const auto prepared=actor.combatWeapons.find(fists->second);
    if(prepared==actor.combatWeapons.end()||!prepared->second.ready)return false;
    form=fists->second;
  }
  const auto equipped=current?current->id:0;
  if(equipped==selected&&actor.runtime.equippedWeapon==selected&&actor.runtime.combatWeaponForm==form)return true;
  if(equipped!=selected&&!p.EquipActorWeapon(actor.source.refFormId,selected))return false;
  actor.runtime.combatWeaponForm=form;actor.runtime.equippedWeapon=selected;
  actor.runtime.reloadUntil=0;actor.runtime.pendingAttack=false;
  actor.runtime.nextMeleeDecision=actor.runtime.nextAttack=actor.runtime.burstUntil=actor.runtime.burstWaitUntil=actor.runtime.actionUntil=0;
  actor.runtime.action=fo3npc::CombatAction::Acquire;
  const auto& clips=actor.combatWeapons.at(form).clips;
  for(size_t i=0;i<4;++i)actor.animations[size_t(fo3npc::Animation::Aim)+i]=clips[i];
  actor.animations[size_t(fo3npc::Animation::AimUp)]=actor.combatWeapons.at(form).aimVariants[0];
  actor.animations[size_t(fo3npc::Animation::AimDown)]=actor.combatWeapons.at(form).aimVariants[1];
  actor.runtime.animation=fo3npc::Animation::Aim;++actor.runtime.actionSerial;actor.lastFrame=UINT64_MAX;
  if(audible&&equipped!=selected)Q230ActorSound(actor,actor.combatWeapons.at(form).definition.equip);
  Q6H_LOGI("NPC EQUIP actor=%08X weapon=%08X instance=%llu",actor.source.refFormId,form,(unsigned long long)selected);return true;
}
static void Q230ActionSounds(Q230ActorVisual& actor,double now) {
  const auto slot=size_t(fo3npc::WeaponAnimation(actor.runtime,now));if(slot>=actor.animations.size())return;
  const auto& clip=actor.animations[slot];
  const bool reload=slot==size_t(fo3npc::Animation::Reload);
  const float previous=reload?float(fo3npc::ReloadClipTime(actor.runtime,clip,actor.runtime.lastActionTime)*clip.frequency+clip.start):float(actor.runtime.lastActionTime-actor.runtime.actionStart);
  const float current=reload?float(fo3npc::ReloadClipTime(actor.runtime,clip,now)*clip.frequency+clip.start):float(now-actor.runtime.actionStart);
  for(const auto& key:actor.animations[slot].textKeys)if(key.time>previous&&key.time<=current&&key.text.rfind("Sound: ",0)==0)
    Q230ActorSound(actor,fo3animsound::Resolve(gPlayerSession->player.Definitions().pipboy,key.text));
  actor.runtime.lastActionTime=now;
}
// Weapon progress is independent of movement, perception and route decisions.
// Complete the canonical magazine transaction exactly once, even while pursuing
// an out-of-range/occluded target or while the body plays a hit reaction.
static bool Q230AdvanceReload(Q230ActorVisual& actor,double now){
  auto& s=actor.runtime;
  if(s.activity!=fo3npc::Activity::Combat||s.reloadUntil<=0)return false;
  const auto* owned=gPlayerSession->player.ActorWeapon(actor.source.refFormId);
  if(!owned||owned->id!=s.equippedWeapon){s.reloadUntil=0;return true;}
  const auto weapon=actor.combatWeapons.find(owned->formId);
  if(weapon!=actor.combatWeapons.end()&&!Q230StyleAllowsWeapon(Q230Style(actor),weapon->second.definition)){
    s.reloadUntil=0;
    s.action=fo3npc::CombatAction::Acquire;
    if(s.animation==fo3npc::Animation::Reload)s.animation=fo3npc::Animation::Aim;
    return false;
  }
  if(!s.silentInitialReload)Q230ActionSounds(actor,now);
  if(now>=s.reloadUntil){
    const auto instance=owned->id;const auto form=owned->formId;
    gPlayerSession->player.ReloadActorWeapon(actor.source.refFormId,instance);
    s.reloadUntil=0;
    if(s.animation==fo3npc::Animation::Reload)s.animation=fo3npc::Animation::Aim;
    ++s.actionSerial;actor.lastFrame=UINT64_MAX;
    Q6H_LOGI("NPC RELOAD END actor=%08X weapon=%08X",actor.source.refFormId,form);
  }
  return true;
}
static void Q230StartReload(Q230ActorVisual& actor,double now,bool silent=false){
  auto& s=actor.runtime;
  if(s.pendingAttack||s.reloadUntil>0)return;
  const auto* owned=gPlayerSession->player.ActorWeapon(actor.source.refFormId);
  if(!owned)return;
  const auto prepared=actor.combatWeapons.find(owned->formId);
  if(prepared==actor.combatWeapons.end())return;
  const auto& weapon=prepared->second;const auto& d=weapon.definition;
  if(!d.Firearm()||owned->loadedRounds>=d.ammoUse||d.reloadTime<=0)return;
  s.silentInitialReload=silent;
  s.reloadUntil=now+std::max(d.reloadTime,(weapon.clips[2].stop-weapon.clips[2].start)/
                           std::max(.01f,weapon.clips[2].frequency));
  s.actionStart=s.lastActionTime=now;s.action=fo3npc::CombatAction::Reload;
  if(!fo3npc::Locomotion(s.animation))s.animation=fo3npc::Animation::Reload;
  ++s.actionSerial;actor.lastFrame=UINT64_MAX;
  Q6H_LOGI("NPC RELOAD actor=%08X weapon=%08X seconds=%.3f",actor.source.refFormId,owned->formId,float(s.reloadUntil-now));
}
static bool Q230CombatRoute(Q230ActorVisual& actor,const std::array<float,3>& target,bool flee,double now) {
  if(!actor.navigationGraph||actor.navigationGraph->triangleCount==0||now<actor.runtime.nextPath)return false;
  if(actor.aiPathIndex<actor.aiPathGame.size()&&Q240PlanarDistance(actor.runtime.pathDestinationGame,target)<16.f)return false;
  actor.runtime.tacticalRouteKind=0;actor.runtime.nextDoorQuery=0;actor.runtime.navigationDoor=0;actor.runtime.pathDestinationGame=target;
  actor.runtime.nextPath=now+.75; // bounded resident replanning policy
  auto destination=target;const auto current=Q240GamePosition(actor);const auto& graph=*actor.navigationGraph;
  if(flee&&!Q240FleeDestination(graph,current,target,INFINITY,destination)){
    actor.aiPathGame.clear();actor.aiPathSurfaces.clear();actor.aiPathIndex=0;actor.runtime.speed=0;
    Q240AiLogOnce(actor.source.refFormId,actor.aiPackage,"no farther reachable flee endpoint");return false;
  }
  std::string failure;actor.aiPathIndex=0;
  if(!Q240ActorPath(actor,graph,current,destination,actor.aiPathGame,&failure,&actor.aiPathSurfaces)){
    Q240AiLogOnce(actor.source.refFormId,actor.aiPackage,"combat route: "+failure);return false;
  }
  Q6H_LOGI("NPC PATH actor=%08X target=%08X flee=%d waypoints=%zu",actor.source.refFormId,actor.runtime.combatTarget,flee,actor.aiPathGame.size());
  return true;
}
static fo3sneak::Point Q230GameThreat(const fo3sneak::Point& point){
  return {gSceneCenterXQ1730+point[0]*FO3_UNITS_PER_METRE,
          gSceneCenterYQ1730-(point[2]-SCENE_FORWARD)*FO3_UNITS_PER_METRE,
          gSceneFloorZQ1730+(point[1]-FLOOR_Y)*FO3_UNITS_PER_METRE};
}

static void Q230Search(Q230ActorVisual& actor,const fo3sneak::Point& evidence,bool investigating,float dt,double now){
  auto& state=actor.runtime;auto& search=state.search;
  const auto& settings=gPlayerSession->player.Definitions().sneakSettings;
  const auto setting=[&](const char* key){return fo3sneak::Setting(settings,key);};
  const auto origin=Q230GameThreat(evidence);
  const float buffer=setting("fCombatSearchBufferDistance");
  const auto distance=[](const auto& from,const auto& to){
    return std::hypot(Q240PlanarDistance(from,to),from[2]-to[2]);
  };
  const auto sameSearch=[&](const Q230ActorVisual& other){
    const auto& team=other.runtime.search;
    if(&other==&actor||!other.runtime.Alive()||other.runtime.offScene||!team.active||
       (team.investigating?fo3player::PlayerRef:other.runtime.combatTarget)!=
       (investigating?fo3player::PlayerRef:state.combatTarget)||distance(team.origin,origin)>buffer)return false;
    const auto relation=fo3npc::Relationship(gPlayerSession->player,actor.source.refFormId,other.source.refFormId);
    return relation==fo3npc::Reaction::Ally||relation==fo3npc::Reaction::Friend;
  };
  if(!search.active||search.investigating!=investigating||distance(search.origin,origin)>buffer){
    if(investigating&&!search.investigating)Q240SuspendPackageWait(actor,now);
    Q230ClearCombatPath(actor);
    search={};search.active=true;search.investigating=investigating;
    search.origin=origin;search.heading=state.yaw;
    if(std::none_of(gQ230NpcActors.begin(),gQ230NpcActors.end(),sameSearch))
      Q230CombatRoute(actor,origin,false,now);
    else search.lookUntil=now; // Another member is already checking the evidence itself.
  }
  state.action=fo3npc::CombatAction::Search;
  if(actor.aiPathIndex<actor.aiPathGame.size()){
    Q240AdvancePath(actor,dt,now);
    actor.lastFrame=UINT64_MAX;
    return;
  }

  const float lookTime=setting("fCombatSearchLookTime");
  if(search.lookUntil<0){
    const float wait=investigating&&search.nextDirection==0?
      std::max(lookTime,setting("fCombatSearchCheckInvestigateInitialTime")):lookTime;
    search.lookUntil=now+wait;
  }
  state.speed=0;state.animation=state.equippedWeapon?fo3npc::Animation::Aim:fo3npc::Animation::Idle;
  const float remaining=float(search.lookUntil-now);
  state.headYaw=remaining>0&&lookTime>0?
    fo3npc::DialoguePolicy::HeadLimit*std::sin(std::min(1.f,remaining/lookTime)*6.28318530718f):0;
  actor.lastFrame=UINT64_MAX;
  if(remaining>0||now<search.nextCheck||!actor.navigationGraph)return;

  // Probe around the evidence using original search distances. Only grounded,
  // connected NAVM endpoints are used. Two attempts per check bound Quest work.
  constexpr std::array<float,8> directions{0,1,-1,2,-2,3,-3,4};
  const float area=setting(gExteriorWorldspaceQ1890?"fCombatSearchExteriorMinRadius":"fCombatSearchInteriorMinRadius");
  const float maximum=std::min(area,setting(investigating?"fCombatSearchCheckInvestigateMaxDistance":"fCombatSearchCheckDestinationMaxDistance"));
  const float radius=std::clamp(setting("fCombatSearchCheckDestinationMidDistance"),
    std::min(maximum,setting("fCombatSearchCheckDestinationMinDistance")),maximum);
  if(radius<=0)return;
  const float spacing=setting("fCombatSearchLocationRemoveDistance");
  const auto current=Q240GamePosition(actor);
  for(unsigned attempt=0;attempt<2&&search.nextDirection<directions.size();++attempt){
    const float angle=search.heading+directions[search.nextDirection++]*.78539816339f;
    const fo3sneak::Point probe{search.origin[0]-std::sin(angle)*radius,
                               search.origin[1]+std::cos(angle)*radius,search.origin[2]};
    if(!Q240ActorPath(actor,*actor.navigationGraph,current,probe,actor.aiPathGame,nullptr,&actor.aiPathSurfaces))continue;
    const auto endpoint=actor.aiPathGame.back();
    const bool checked=std::any_of(search.checked.begin(),search.checked.begin()+search.checkedCount,
      [&](const auto& previous){return distance(previous,endpoint)<spacing;});
    const bool claimed=std::any_of(gQ230NpcActors.begin(),gQ230NpcActors.end(),[&](const auto& other){
      const auto& teamSearch=other.runtime.search;
      if(!sameSearch(other))return false;
      return std::any_of(teamSearch.checked.begin(),teamSearch.checked.begin()+teamSearch.checkedCount,
        [&](const auto& previous){return distance(previous,endpoint)<spacing;});
    });
    if(claimed||checked||distance(current,endpoint)<spacing||distance(search.origin,endpoint)>area||
       distance(endpoint,probe)>spacing){
      Q230ClearCombatPath(actor);
      continue;
    }
    search.checked[search.checkedCount++]=endpoint;
    actor.aiPathIndex=0;search.lookUntil=-1;
    Q6H_LOGI("NPC SEARCH actor=%08X target=%08X probe=%zu waypoints=%zu",actor.source.refFormId,
             state.combatTarget,search.nextDirection,actor.aiPathGame.size());
    break;
  }
  search.nextCheck=now+setting(investigating?"fCombatSearchCheckInvestigateTime":"fCombatSearchCheckDestinationTime");
}
// Bounded Quest tactical selection over reachable original NAVM surfaces.
// Cover is tested against live geometry; no cover markers or animations are
// fabricated. Endpoint scoring is a standalone policy, not Bethesda parity.
static bool Q230TacticalRoute(Q230ActorVisual& actor,const std::array<float,3>& threat,
                             float minimum,float maximum,bool escape,bool seekCover,double now,int direction=0){
  auto& state=actor.runtime;const uint8_t routeKind=escape?1:seekCover?2:3;
  if(!actor.navigationGraph||!actor.navigationGraph->triangleCount)return false;
  if((state.action==fo3npc::CombatAction::Flee||state.combatMovement==fo3npc::CombatAction::Cover||state.combatMovement==fo3npc::CombatAction::Reposition)&&actor.aiPathIndex<actor.aiPathGame.size()&&
     state.tacticalRouteKind==routeKind&&Q240PlanarDistance(state.pathDestinationGame,threat)<70.f)return true;
  if(now<state.nextPath)return false;
  actor.aiPathGame.clear();actor.aiPathSurfaces.clear();actor.aiPathIndex=0;
  state.nextPath=now+.75;
  const auto& graph=*actor.navigationGraph;const auto current=Q240GamePosition(actor);
  const auto start=Q240NearestNode(graph,current);if(!start.Valid())return false;
  const auto& catalog=gPlayerSession->player.Definitions();const auto* style=Q230Style(actor);
  const float search=seekCover&&style&&style->coverRadius>0?style->coverRadius:
    fo3npc::CombatSetting(catalog,"fCombatFleeMaxCoverDistance",0);
  const float before=Q240PlanarDistance(current,threat);
  std::vector<uint8_t> visited(graph.triangleCount,0);std::vector<Q240Node> connected{start};
  visited[Q240Flat(graph,start)]=1;
  std::vector<std::pair<float,std::array<float,3>>> candidates;
  for(size_t i=0;i<connected.size();++i){
    const auto node=connected[i];
    Q240Neighbors(graph,node,[&](Q240Node next){const size_t flat=Q240Flat(graph,next);std::array<float,3> portal{};
      if(flat<visited.size()&&!visited[flat]&&Q240Portal(graph,node,next,portal)){visited[flat]=1;connected.push_back(next);}
    });
    const auto point=Q240Centroid(graph,node);const float travel=Q240PlanarDistance(current,point);
    if(travel<70.f||(search>0&&travel>search))continue;
    const float separation=Q240PlanarDistance(point,threat);
    if(direction){
      const float tx=threat[0]-current[0],ty=threat[1]-current[1],px=point[0]-current[0],py=point[1]-current[1];
      const float side=std::abs(direction)==1?px*ty-py*tx:px*tx+py*ty;
      if(side*(direction>0?1.f:-1.f)<=0)continue;
    }
    if(escape&&separation<=before+16.f)continue;
    if(!escape&&(separation<minimum||separation>maximum))continue;
    // Occupancy is a strict exclusion, including another selected destination.
    bool occupied=false;
    for(const auto& other:gQ230NpcActors){
      if(other.source.refFormId==actor.source.refFormId||other.runtime.offScene||!other.runtime.Alive())continue;
      const auto at=Q240GamePosition(other);
      if(std::fabs(at[2]-point[2])<90.f&&Q240PlanarDistance(at,point)<70.f){occupied=true;break;}
      if(other.aiPathIndex<other.aiPathGame.size()&&std::fabs(other.aiPathGame.back()[2]-point[2])<90.f&&Q240PlanarDistance(other.aiPathGame.back(),point)<70.f){occupied=true;break;}
    }
    if(occupied)continue;
    float score=travel;
    // Revalidate the paired endpoint against current occupancy, range, visibility
    // and navigation before reusing it. Invalid points lose to a fresh route.
    if(!escape&&!direction&&((seekCover&&state.hasCoverPoint&&point==state.coverPoint)||
       (!seekCover&&state.combatMovement==fo3npc::CombatAction::Reposition&&
        state.hasFiringPoint&&point==state.firingPoint)))score=-1;
    if(escape)score+=std::max(0.f,minimum-separation)*4;
    // Source assistance/relations permit retreat towards real living allies.
    if(escape)for(const auto& ally:gQ230NpcActors){
      if(ally.source.refFormId==actor.source.refFormId||ally.runtime.offScene||!ally.runtime.Alive())continue;
      if(fo3npc::Relationship(gPlayerSession->player,actor.source.refFormId,ally.source.refFormId)!=fo3npc::Reaction::Ally)continue;
      const float d=Q240PlanarDistance(point,Q240GamePosition(ally));
      const float maximumAlly=fo3npc::CombatSetting(catalog,"fCombatFleeMaxAllyDistance");
      const float minimumAlly=fo3npc::CombatSetting(catalog,"fCombatFleeMinAllyDistance");
      if(maximumAlly>0&&d>=minimumAlly&&d<=maximumAlly)score-=std::min(travel,minimum)*.25f;
    }
    candidates.push_back({score,point});
  }
  std::sort(candidates.begin(),candidates.end(),[](const auto& a,const auto& b){return a.first<b.first;});
  // Bound expensive world rays to the best geometric candidates per replan.
  // This is a Quest work budget, not an original combat-style setting.
  candidates.resize(std::min(size_t(32),candidates.size()));
  const auto enemy=Q240ScenePosition(threat);std::array<float,3> chest{};
  const bool hasChest=Q230LiveBone(actor,actor.chestBone,chest);
  std::vector<float> heights;if(hasChest)heights.push_back(chest[1]-state.position[1]);
  std::array<float,3> head{};if(Q230LiveBone(actor,actor.headBone,head))heights.push_back(head[1]-state.position[1]);
#ifndef FO3_NPC_COMBAT_HOST_TEST
  const int pelvisBone=fo3anim::FindBone(actor.skeleton,"Bip01 Pelvis");std::array<float,3> pelvis{};
  if(pelvisBone>=0&&Q230LiveBone(actor,pelvisBone,pelvis))heights.push_back(pelvis[1]-state.position[1]);
#endif
  if(seekCover&&state.crouchHeadHeight>0)
    for(auto& height:heights)height=std::min(height,state.crouchHeadHeight);
  for(auto& candidate:candidates){
    const auto scene=Q240ScenePosition(candidate.second);
    bool cover=hasChest&&!heights.empty(),firingBlocked=!hasChest;
    for(size_t i=0;i<heights.size();++i){
      // threat already contains the real target chest/head height. Raise only
      // the candidate body point; never raise the enemy origin a second time.
      const float dx=scene[0]-enemy[0],dy=scene[1]+heights[i]-enemy[1],dz=scene[2]-enemy[2];
      const float length=std::sqrt(dx*dx+dy*dy+dz*dz);
      const bool hidden=length>.01f&&HasFo3InteractionOccluder(enemy[0],enemy[1],enemy[2],dx/length,dy/length,dz/length,length,actor.source.refFormId);
      cover=cover&&hidden;if(i==0&&hasChest)firingBlocked=hidden;
    }
    if((seekCover&&!cover)||(!escape&&!seekCover&&firingBlocked))candidate.first=INFINITY;
    if(escape&&cover)candidate.first-=std::min(Q240PlanarDistance(current,candidate.second),minimum)*.5f;
  }
  std::sort(candidates.begin(),candidates.end(),[](const auto& a,const auto& b){return a.first<b.first;});
  for(size_t i=0;i<std::min(size_t(12),candidates.size());++i){
    if(!std::isfinite(candidates[i].first))break;
    std::vector<std::array<float,3>> route;std::vector<std::pair<size_t,size_t>> surfaces;
    if(!Q240ActorPath(actor,graph,current,candidates[i].second,route,nullptr,&surfaces)||route.empty())continue;
    // Reject escapes that initially walk toward the threat, even when their
    // endpoint is farther away. Another reachable candidate may be safer.
    if(escape&&route.size()>1&&Q240PlanarDistance(route.front(),threat)+16.f<before)continue;
    actor.aiPathGame=std::move(route);actor.aiPathSurfaces=std::move(surfaces);actor.aiPathIndex=0;
    if(seekCover){
      if(!state.hasCoverPoint||state.coverPoint!=candidates[i].second)state.hasFiringPoint=false;
      state.coverPoint=candidates[i].second;state.hasCoverPoint=true;
    }else if(!escape&&!direction&&state.hasCoverPoint&&state.combatMovement==fo3npc::CombatAction::Reposition){
      state.firingPoint=candidates[i].second;state.hasFiringPoint=true;
    }
    state.tacticalRouteKind=routeKind;state.pathDestinationGame=threat;state.navigationDoor=0;state.blockedSince=-1;
    Q6H_LOGI("NPC TACTIC actor=%08X target=%08X escape=%d cover=%d waypoints=%zu",actor.source.refFormId,state.combatTarget,escape,seekCover,actor.aiPathGame.size());return true;
  }
  return false;
}
// Approximate the decomp's member/target combat-strength ratio from the
// currently engaged actors. Only observed enemies trigger a morale reassessment.
static float Q230CombatStrength(const fo3player::Player& player,uint32_t ref){
  const bool pc=ref==fo3player::PlayerRef;
  const auto* weapon=pc?player.EquippedWeapon():player.ActorWeapon(ref);
  float damage=player.ActorUnarmedDamage(ref);
  float attacksPerSecond=1;
  if(weapon){
    damage=pc?player.WeaponDamage(*weapon):player.ActorWeaponDamage(ref);
    const auto& definition=player.Definitions().items.at(weapon->formId).weapon;
    if(definition.Firearm()){
      const float rate=definition.Automatic()?definition.rate:definition.shotsPerSecond;
      if(rate>0)attacksPerSecond=rate;
    }
  }
  return std::max(0.f,player.ActorHealth(ref))*std::max(1.f,damage*attacksPerSecond);
}
static float Q230StrengthRatio(const Q230ActorVisual& actor,const fo3player::Player& player){
  const auto self=actor.source.refFormId,target=actor.runtime.combatTarget;
  float friendly=Q230CombatStrength(player,self),enemy=Q230CombatStrength(player,target);
  for(const auto& other:gQ230NpcActors){
    const auto ref=other.source.refFormId;
    if(ref==self||ref==target||other.runtime.offScene||other.runtime.activity!=fo3npc::Activity::Combat)continue;
    if(other.runtime.combatTarget==self)enemy+=Q230CombatStrength(player,ref);
    else if(other.runtime.combatTarget==target&&fo3npc::Relationship(player,self,ref)==fo3npc::Reaction::Ally)
      friendly+=Q230CombatStrength(player,ref);
  }
  return enemy>0?friendly/enemy:1.f;
}
static void Q230SimulateActor(Q230ActorVisual& actor,double now) {
  FQ_PERF_SCOPE(Simulation);
  if(!gPlayerSession||gPlayerSession->saveBlocked||actor.runtime.offScene||actor.rigs.empty()||IsFo3LoadingVisible())return;
  auto& p=gPlayerSession->player;const auto& c=p.Definitions();auto& s=actor.runtime;
  s.teammateSneak=p.FollowsPlayerSneak(actor.source.refFormId);
  const bool entering=!actor.stateRestored;
  if(entering){
    const auto saved=p.Snapshot().actors.find(actor.source.refFormId);
    const bool restored=saved!=p.Snapshot().actors.end();
    if(saved!=p.Snapshot().actors.end()){
      s.position=Q240ScenePosition(saved->second.position);s.yaw=s.returnYaw=saved->second.yaw;
      actor.aiPackage=s.package=saved->second.package;actor.aiSequence=saved->second.sequence;
      actor.aiRepathAt=now+saved->second.packageWaitSeconds;
      // Rebuild a route to the authored destination after restoration.
      const auto package=c.pipboy.packages.find(actor.aiPackage);
      if(package==c.pipboy.packages.end()||(package->second.type!=13&&package->second.type!=2&&package->second.type!=10))actor.aiSequence=0;
    }
    actor.stateRestored=true;actor.aiLastUpdate=now;p.PrepareActorInventory(actor.source.refFormId);Q230PersistActor(actor);actor.lastFrame=UINT64_MAX;
    const auto* packages=gPlayerSession->player.ActorCategory(actor.source.refFormId,16);
    Q6H_LOGI("NPC AI START actor=%08X base=%08X packages=%zu navTriangles=%zu health=%.1f restored=%d",
      actor.source.refFormId,actor.source.baseFormId,packages?packages->packages.size():0u,
      actor.navigationGraph?actor.navigationGraph->triangleCount:0u,p.ActorHealth(actor.source.refFormId),restored);
  }
  const float health=p.ActorHealth(actor.source.refFormId);
#ifndef FO3_NPC_COMBAT_HOST_TEST
  if(health>0&&actor.ragdollStarted){s.speed=0;return;}
#endif
  if(health<0){Q240AiLogOnce(actor.source.refFormId,actor.aiPackage,"actor statistics unresolved; AI suspended, not dead");return;}
  if(p.ActorKnockedOut(actor.source.refFormId)||(health>0&&p.ActorUnconscious(actor.source.refFormId))){
    if(s.activity!=fo3npc::Activity::Unconscious){
      if(s.dialogue)EndFo3Dialogue("actor unconscious");
      s.EndCombat();s.furniture.Clear();s.pendingAttack=false;s.speed=0;s.activity=fo3npc::Activity::Unconscious;
      s.animation=p.ActorKnockedOut(actor.source.refFormId)?fo3npc::Animation::Death:fo3npc::Animation::Idle;
      s.deathAt=now;s.combatTarget=0;actor.aiPathGame.clear();++s.actionSerial;actor.lastFrame=UINT64_MAX;
    }
    return;
  }
  if(health==0){
    if(s.activity!=fo3npc::Activity::Dying&&s.activity!=fo3npc::Activity::Dead){
      if(s.dialogue)EndFo3Dialogue("actor death");s.Die(now);actor.lastFrame=UINT64_MAX;
      actor.aiPathGame.clear();s.pendingAttack=false;s.reloadUntil=0;
      p.PrepareContainer(actor.source.refFormId);
      Q6H_LOGI("NPC DEATH actor=%08X essential=0",actor.source.refFormId);
    }
    if(s.activity==fo3npc::Activity::Dying&&now-s.deathAt>=std::max(.01f,actor.animations[size_t(fo3npc::Animation::Death)].stop)){
      s.activity=fo3npc::Activity::Dead;actor.lastFrame=UINT64_MAX;Q6H_LOGI("NPC CORPSE actor=%08X",actor.source.refFormId);
    }
    return;
  }
  if(s.activity==fo3npc::Activity::Dead||s.activity==fo3npc::Activity::Dying||s.activity==fo3npc::Activity::Unconscious){
    s.activity=fo3npc::Activity::Idle;s.animation=fo3npc::Animation::Idle;s.speed=0;
    s.procedure=fo3npc::Procedure::Interrupted;s.nextPackageEvaluation=0;++s.actionSerial;
    actor.aiLastUpdate=now;actor.lastFrame=UINT64_MAX;
  }
  const auto alert=p.Snapshot().actors.find(actor.source.refFormId);
  if((alert!=p.Snapshot().actors.end()&&alert->second.alert&&!p.ActorWeapon(actor.source.refFormId))||
     (s.PackageWeaponReady()&&!s.combatWeaponForm&&now>=s.nextThink))
    Q230SelectWeapon(actor,NAN,!entering);
  if(p.Restrained(actor.source.refFormId)){s.speed=0;s.animation=fo3npc::Animation::Idle;return;}
  const bool reloadAdvanced=Q230AdvanceReload(actor,now);
  // Preserve an authored short hit response before selecting the next combat action.
  if(now<s.hitUntil){s.speed=0;s.animation=fo3npc::Animation::Hit;return;}
  auto ai=fo3npc::AI(c.pipboy,actor.source.baseFormId,[&](uint32_t list){return p.ActorTemplate(actor.source.refFormId,list);});
  float scriptedAI=0;
  if(p.Snapshot().actorAIValues.count((uint64_t(actor.source.refFormId)<<32)|0u)&&p.ActorAIValue(actor.source.refFormId,0,scriptedAI))ai.aggression=uint8_t(scriptedAI);
  if(p.Snapshot().actorAIValues.count((uint64_t(actor.source.refFormId)<<32)|1u)&&p.ActorAIValue(actor.source.refFormId,1,scriptedAI))ai.confidence=uint8_t(scriptedAI);
  if(p.Snapshot().actorAIValues.count((uint64_t(actor.source.refFormId)<<32)|57u)&&p.ActorAIValue(actor.source.refFormId,57,scriptedAI))ai.assistance=uint8_t(scriptedAI);
  if(!ai.valid){Q240AiLogOnce(actor.source.refFormId,actor.aiPackage,"unsupported AIDT");return;}
  if(now>=s.nextThink){
    s.nextThink=now+.25;
    uint32_t policyId=0;std::array<float,3> policyAnchor{};
    const auto* policy=Q230PerceptionPackage(actor,policyId,policyAnchor,now);
    const bool defensive=fo3npc::Defensive(policy);
    uint32_t acquire=0;fo3sneak::Point selectedPoint=s.position;
    const auto saved=p.Snapshot().actors.find(actor.source.refFormId);
#if !defined(FO3_NPC_COMBAT_HOST_TEST) || defined(FO3_NPC_DETECTION_HOST_TEST)
    s.nextThink=now+std::max(.01f,fo3sneak::Setting(c.sneakSettings,"fDetectionTimerSetting"));
    const bool enemyPlayer=(saved!=p.Snapshot().actors.end()&&saved->second.hostile==0x14)||
        (defensive?Q230DefendsLeader(actor,policy,0x14):fo3npc::Acquires(ai,fo3npc::Relationship(p,actor.source.refFormId,0x14)));
    const auto before=actor.playerDetection.phase;
    Q230ObservePlayer(actor,enemyPlayer,now);
    const auto& sighting=actor.playerDetection;
    if(enemyPlayer&&sighting.detected&&before!=fo3sneak::Phase::Combat){
      // A witnessed acquisition shares only the observed point. Receivers run
      // their own hostility and detection checks before they can open fire.
      const float radius=fo3sneak::Setting(c.sneakSettings,"fCombatSearchSightRadius");
      for(auto& ally:gQ230NpcActors){
        if(&ally==&actor||ally.runtime.offScene||!ally.runtime.Alive()||ally.playerDetection.detected)continue;
        const auto& at=ally.runtime.position;
        if(std::hypot(at[0]-s.position[0],at[1]-s.position[1],at[2]-s.position[2])*FO3_UNITS_PER_METRE>radius)continue;
        auto helper=fo3npc::AI(c.pipboy,ally.source.baseFormId,[&](uint32_t list){return p.ActorTemplate(ally.source.refFormId,list);});
        float assistance=0;
        if(p.Snapshot().actorAIValues.count((uint64_t(ally.source.refFormId)<<32)|57u)&&
           p.ActorAIValue(ally.source.refFormId,57,assistance))helper.assistance=uint8_t(assistance);
        if(fo3npc::Assists(helper,fo3npc::Relationship(p,ally.source.refFormId,actor.source.refFormId)))
          ally.playerDetection.Notice(c.sneakSettings,sighting.seenAt,sighting.lastKnown);
      }
    }
#ifndef FO3_NPC_COMBAT_HOST_TEST
    if(before==fo3sneak::Phase::Combat&&sighting.phase==fo3sneak::Phase::Lost&&
       s.combatMovement!=fo3npc::CombatAction::Cover&&s.combatTarget==fo3player::PlayerRef)
      fo3worldscript::CombatVoice(actor.source.refFormId,s.combatTarget,"combattolost");
#endif
#endif
    fo3sneak::Point knownPoint{};uint32_t knownBase=0;
    const bool knownThreat=saved!=p.Snapshot().actors.end()&&saved->second.hostile&&
      Q230Target(saved->second.hostile,knownPoint,knownBase);
    if(knownThreat){
      acquire=saved->second.hostile;
      if(acquire!=s.combatTarget){
#if !defined(FO3_NPC_COMBAT_HOST_TEST) || defined(FO3_NPC_DETECTION_HOST_TEST)
        if(acquire==fo3player::PlayerRef){
          if(actor.playerDetection.phase!=fo3sneak::Phase::Normal)selectedPoint=actor.playerDetection.lastKnown;
        }else
#endif
        if(Q230Sight(actor,acquire,knownPoint))selectedPoint=knownPoint;
      }
    }
    // A searching actor may interrupt pursuit for a newly visible enemy.
    // Explicit hostility from scripts or damage keeps its existing priority.
    if(!acquire&&(s.activity!=fo3npc::Activity::Combat||s.search.active)){
      float nearest=ai.radiusEnabled?float(ai.radius):c.weapons.detectionDistance;
#if !defined(FO3_NPC_COMBAT_HOST_TEST) || defined(FO3_NPC_DETECTION_HOST_TEST)
      const float sightDistance=fo3sneak::Setting(c.sneakSettings,"fSneakMaxDistance")*
          (gExteriorWorldspaceQ1890?fo3sneak::Setting(c.sneakSettings,"fSneakExteriorDistanceMult"):1);
      nearest=ai.radiusEnabled?std::min(float(ai.radius),sightDistance):sightDistance;
#endif
      auto candidate=[&](uint32_t ref){
        if(ref==actor.source.refFormId)return;
        bool hostile=defensive?Q230DefendsLeader(actor,policy,ref):fo3npc::Acquires(ai,fo3npc::Relationship(p,actor.source.refFormId,ref));
        if(!defensive&&!hostile&&ref!=0x14){for(const auto& ally:gQ230NpcActors)if(ally.runtime.combatTarget==ref&&fo3npc::Assists(ai,fo3npc::Relationship(p,actor.source.refFormId,ally.source.refFormId)))hostile=true;}
        fo3sneak::Point point{};uint32_t base=0;
        if(!hostile||!Q230Target(ref,point,base))return;
        const float dx=point[0]-s.position[0],dy=point[1]-s.position[1],dz=point[2]-s.position[2];
        const float range=std::sqrt(dx*dx+dy*dy+dz*dz)*FO3_UNITS_PER_METRE;
        if(range>=nearest)return;
        bool perceived;
#if !defined(FO3_NPC_COMBAT_HOST_TEST) || defined(FO3_NPC_DETECTION_HOST_TEST)
        if(ref==0x14){
          perceived=actor.playerDetection.detected;
          if(perceived)point=actor.playerDetection.lastKnown;
        }else perceived=
          Q230InSightCone(actor,point,fo3sneak::Setting(c.sneakSettings,"fDetectionViewCone"))&&Q230Sight(actor,ref,point);
#else
        perceived=Q230Sight(actor,ref,point);
#endif
        if(perceived){nearest=range;acquire=ref;selectedPoint=point;}
      };
      candidate(0x14);for(const auto& other:gQ230NpcActors)candidate(other.source.refFormId);
    }
    if(acquire&&acquire!=s.combatTarget){
      if(!knownThreat&&policy&&s.activity!=fo3npc::Activity::Combat&&!s.dialogue&&!Q240AdoptPackage(actor,policyId,*policy,policyAnchor))return;
      if(s.dialogue)EndFo3Dialogue("combat threat");
      const bool starting=s.activity!=fo3npc::Activity::Combat;
      if(starting&&!s.search.investigating)Q240SuspendPackageWait(actor,now);
      Q230RetireSearch(actor);Q230ClearCombatPath(actor);
      s.BeginCombat(acquire);s.lastThreat=selectedPoint;s.lastSeen=now;
      s.pendingAttack=false;s.pendingHit=s.actionUntil=0;
#if !defined(FO3_NPC_COMBAT_HOST_TEST)
      if(starting&&!fo3worldscript::Event(actor.source.refFormId,"OnStartCombat",acquire,true))return;
      if(starting&&!entering)fo3worldscript::CombatVoice(actor.source.refFormId,acquire,"normaltocombat");
#else
      (void)starting;
#endif
      Q6H_LOGI("NPC COMBAT START actor=%08X target=%08X confidence=%u assets=%zu",
        actor.source.refFormId,acquire,unsigned(ai.confidence),actor.combatWeapons.size());
    }
  }
  if(s.activity!=fo3npc::Activity::Combat){
#if !defined(FO3_NPC_COMBAT_HOST_TEST) || defined(FO3_NPC_DETECTION_HOST_TEST)
    const auto& observer=actor.playerDetection;
    if(observer.hostile&&observer.phase==fo3sneak::Phase::Alert&&now<observer.expires&&
       !s.dialogue&&!s.furniture.Active()&&!s.OwnsAuthoredMotion(now)&&p.Health()>0){
      const float dt=actor.aiLastUpdate<0?0:std::clamp(float(now-actor.aiLastUpdate),0.f,.1f);
      actor.aiLastUpdate=now;
      Q230Search(actor,observer.lastKnown,true,dt,now);
    }else if(s.search.investigating){
      Q230RetireSearch(actor);Q240ResumePackageWait(actor,now);
      s.speed=0;s.animation=fo3npc::Animation::Idle;
    }
#endif
    return;
  }
  if(s.furniture.Active())return; // Original exit owns the pose before combat movement/fire.
  std::array<float,3> target{};uint32_t targetBase=0;
  const bool valid=Q230Target(s.combatTarget,target,targetBase);bool visible=valid&&Q230Sight(actor,s.combatTarget,target);
#if !defined(FO3_NPC_COMBAT_HOST_TEST) || defined(FO3_NPC_DETECTION_HOST_TEST)
  if(s.combatTarget==0x14){
    const auto& observer=actor.playerDetection;
    if(!visible&&valid&&observer.detected&&target!=observer.lastKnown&&Q230Sight(actor,0x14,observer.lastKnown)){
      target=observer.lastKnown;visible=true;
    }
    visible=visible&&observer.detected;
  }
#endif
  const auto& settings=c.sneakSettings;
  const double hiddenFor=now-s.lastSeen;
  bool searchExpired=hiddenFor>=fo3sneak::Setting(settings,"fCombatSearchTargetHiddenRemoveTime");
#if !defined(FO3_NPC_COMBAT_HOST_TEST) || defined(FO3_NPC_DETECTION_HOST_TEST)
  if(s.combatTarget==0x14){
    const auto& observer=actor.playerDetection;
    const bool hasEvidence=observer.phase!=fo3sneak::Phase::Normal&&now<observer.expires;
    if(!visible&&hasEvidence)s.lastThreat=observer.lastKnown;
    searchExpired=searchExpired&&!hasEvidence;
  }
#endif
  if(visible){
    s.lastThreat=target;s.lastSeen=now;Q230RetireSearch(actor);
  }else {target=s.lastThreat;s.aimPitch=0;}
  const bool coverGrace=s.combatMovement==fo3npc::CombatAction::Cover&&
    hiddenFor<fo3sneak::Setting(settings,"fCombatSearchTargetHiddenMaxTime");
  if(!valid||(!visible&&searchExpired&&!(s.moraleFlee&&now<s.fleeUntil)&&!coverGrace)){
    const auto old=s.combatTarget;Q230StopScriptCombat(actor,now);const auto package=c.pipboy.packages.find(actor.aiPackage);if(package==c.pipboy.packages.end()||(package->second.type!=13&&package->second.type!=2&&package->second.type!=10))actor.aiSequence=0;
    p.SetActorHostile(actor.source.refFormId,0);Q6H_LOGI("NPC COMBAT END actor=%08X target=%08X",actor.source.refFormId,old);return;
  }
  const float dt=actor.aiLastUpdate<0?0:std::clamp(float(now-actor.aiLastUpdate),0.f,.1f);actor.aiLastUpdate=now;
  const float targetRange=std::hypot(target[0]-s.position[0],target[2]-s.position[2])*FO3_UNITS_PER_METRE;
  const bool armed=ai.confidence!=0&&Q230SelectWeapon(actor,targetRange,!entering);
  if(armed&&!reloadAdvanced)Q230StartReload(actor,now,entering);
  if(now>=s.nextTactic){
    s.nextTactic=now+1;
    const auto damage=p.Snapshot().actorDamage.find(actor.source.refFormId);
    const float maximum=health+(damage==p.Snapshot().actorDamage.end()?0:damage->second);
    const float balance=visible&&ai.confidence>0&&ai.confidence<4?Q230StrengthRatio(actor,p):1.f;
    const bool wantsFlee=fo3npc::ShouldFlee(ai,c,health,maximum,armed,balance);
    if(wantsFlee&&!s.moraleFlee){
      s.moraleFlee=true;s.fleeUntil=now+fo3npc::CombatSetting(c,"fCombatFleeWaitTime");
      s.nextPath=0;actor.aiPathGame.clear();actor.aiPathSurfaces.clear();actor.aiPathIndex=0;
      Q6H_LOGI("NPC MORALE actor=%08X confidence=%u health=%.3f max=%.3f armed=%d flee=1",actor.source.refFormId,unsigned(ai.confidence),health,maximum,armed);
    }else if(!wantsFlee&&now>=s.fleeUntil)s.moraleFlee=false;
  }
  if(s.moraleFlee&&!s.pendingAttack){
    if(s.action!=fo3npc::CombatAction::Flee){Q6H_LOGI("NPC FLEE actor=%08X target=%08X",actor.source.refFormId,s.combatTarget);s.action=fo3npc::CombatAction::Flee;}
    const auto threat=std::array<float,3>{gSceneCenterXQ1730+s.lastThreat[0]*FO3_UNITS_PER_METRE,gSceneCenterYQ1730-(s.lastThreat[2]-SCENE_FORWARD)*FO3_UNITS_PER_METRE,gSceneFloorZQ1730+(s.lastThreat[1]-FLOOR_Y)*FO3_UNITS_PER_METRE};
    const float safe=fo3npc::CombatSetting(c,"fCombatFleeNormalDistance",INFINITY);
    if(Q240PlanarDistance(Q240GamePosition(actor),threat)>=safe){
      actor.aiPathGame.clear();actor.aiPathSurfaces.clear();actor.aiPathIndex=0;s.speed=0;s.animation=fo3npc::Animation::Idle;return;
    }
    // Source-aware escape selection; preserve the existing farthest route only
    // when the optional source distance settings are absent.
    const bool routed=std::isfinite(safe)?Q230TacticalRoute(actor,threat,safe,INFINITY,true,false,now):Q230CombatRoute(actor,threat,true,now);
    if(!routed&&actor.aiPathGame.empty())Q240AiLogOnce(actor.source.refFormId,actor.aiPackage,"combat flee has no safe reachable NAVM escape");
    Q240AdvancePath(actor,dt,now);return;
  }
  if(!armed){
    if(!visible){Q230Search(actor,s.lastThreat,false,dt,now);return;}
    Q240AiLogOnce(actor.source.refFormId,actor.aiPackage,"no usable supported combat weapon; attempting real NAVM cover");
    const std::array<float,3> game{gSceneCenterXQ1730+target[0]*FO3_UNITS_PER_METRE,gSceneCenterYQ1730-(target[2]-SCENE_FORWARD)*FO3_UNITS_PER_METRE,gSceneFloorZQ1730+(target[1]-FLOOR_Y)*FO3_UNITS_PER_METRE};
    s.action=fo3npc::CombatAction::Cover;
    Q230TacticalRoute(actor,game,0,INFINITY,false,true,now);Q240AdvancePath(actor,dt,now);return;
  }
  const auto* owned=s.equippedWeapon?p.ActorWeapon(actor.source.refFormId):nullptr;
  if(s.equippedWeapon&&!owned)return;
  const uint64_t instance=owned?owned->id:0;
  const uint32_t form=s.combatWeaponForm;
  const auto& weapon=actor.combatWeapons.at(form);const auto& d=weapon.definition;
  const auto* style=Q230Style(actor);const bool ranged=d.Firearm();
  const auto attackOrigin=[&](){
    std::array<float,3> origin{};
    if(!owned&&Q230LiveBone(actor,actor.source.creature?actor.headBone:actor.chestBone,origin))return origin;
    return fo3anim::Point(Q230WeaponMatrix(actor),{weapon.muzzle[0]/FO3_UNITS_PER_METRE,
        FLOOR_Y+weapon.muzzle[2]/FO3_UNITS_PER_METRE,SCENE_FORWARD-weapon.muzzle[1]/FO3_UNITS_PER_METRE});
  };
  const float dx=target[0]-s.position[0],dz=target[2]-s.position[2],distance=std::sqrt(dx*dx+dz*dz)*FO3_UNITS_PER_METRE;
  std::array<float,3> aimOrigin{};
  if(visible&&Q230LiveBone(actor,actor.chestBone,aimOrigin)){
    const float ax=target[0]-aimOrigin[0],az=target[2]-aimOrigin[2];
    s.aimPitch=std::atan2(target[1]-aimOrigin[1],std::hypot(ax,az));
  }else s.aimPitch=0;
  const float desired=std::atan2(-dx,-dz),error=fo3npc::Angle(desired-s.yaw);
  // While running to cover the route controls heading. Turning toward the
  // threat here would cancel its turn on every simulation update.
  if(s.combatMovement!=fo3npc::CombatAction::Cover||actor.aiPathIndex>=actor.aiPathGame.size())
    s.yaw=fo3npc::Angle(s.yaw+std::clamp(error,-fo3npc::MovementPolicy::TurnSpeed*dt,fo3npc::MovementPolicy::TurnSpeed*dt));
  s.returnYaw=s.yaw;actor.lastFrame=UINT64_MAX;
  const float maxRange=d.maxRange*(ranged&&style?style->rangeMax:1.f);
  if(s.combatMovement==fo3npc::CombatAction::Reposition&&s.manoeuvreUntil>0&&now>=s.manoeuvreUntil){
    actor.aiPathGame.clear();actor.aiPathSurfaces.clear();actor.aiPathIndex=0;s.combatMovement=fo3npc::CombatAction::Acquire;s.manoeuvreUntil=0;
  }
  bool underAttack=false,recoiling=false,unarmedTarget=false;
  for(const auto& other:gQ230NpcActors)if(!other.runtime.offScene&&other.runtime.Alive()){
    if(other.runtime.pendingAttack&&other.runtime.combatTarget==actor.source.refFormId)underAttack=true;
    if(other.source.refFormId==s.combatTarget){recoiling=other.runtime.hitUntil>now;unarmedTarget=!other.runtime.equippedWeapon;}
  }
  // Decode original CSTD probabilities/timers. Mapping the selected direction
  // onto reachable NAVM endpoints is a Quest bridge, not Bethesda's solver.
  if(ranged&&visible&&style&&style->manoeuvresValid&&s.combatMovement==fo3npc::CombatAction::Acquire&&
     now>=s.nextManoeuvre&&now>=s.burstWaitUntil){
    const auto& timers=style->manoeuvreTimers;
    s.nextManoeuvre=now+std::max(.1f,fo3npc::CombatChoice(actor.source.refFormId,s.tacticSequence++,timers[6],timers[7]));
    if(fo3npc::CombatChance(actor.source.refFormId,s.tacticSequence++,fo3npc::DodgeChance(*style,underAttack))){
      const bool lateral=fo3npc::CombatChance(actor.source.refFormId,s.tacticSequence++,style->leftRightChance);
      const float positive=lateral?50.f:fo3npc::ForwardDodgeChance(*style,underAttack,s.pendingAttack);
      const int direction=(fo3npc::CombatChance(actor.source.refFormId,s.tacticSequence++,positive)?1:-1)*(lateral?1:2);
      const size_t timer=lateral?0:direction>0?2:4;
      const std::array<float,3> threat{gSceneCenterXQ1730+target[0]*FO3_UNITS_PER_METRE,gSceneCenterYQ1730-(target[2]-SCENE_FORWARD)*FO3_UNITS_PER_METRE,gSceneFloorZQ1730+(target[1]-FLOOR_Y)*FO3_UNITS_PER_METRE};
      if(Q230TacticalRoute(actor,threat,d.minRange,maxRange,false,false,now,direction)){
        s.combatMovement=fo3npc::CombatAction::Reposition;s.action=s.combatMovement;
        s.manoeuvreUntil=now+std::max(.1f,fo3npc::CombatChoice(actor.source.refFormId,s.tacticSequence++,timers[timer],timers[timer+1]));
      }
    }
  }
  // Cover owns temporary loss of sight. Do not replace its route with Search.
  if(s.combatMovement==fo3npc::CombatAction::Cover&&!s.pendingAttack){
    if(actor.aiPathIndex<actor.aiPathGame.size()){s.action=fo3npc::CombatAction::Cover;Q240AdvancePath(actor,dt,now);return;}
    if(s.reloadUntil>0){s.speed=0;s.animation=fo3npc::Animation::Reload;return;}
    if(s.coverUntil<0)s.coverUntil=now+(style?fo3npc::CombatChoice(actor.source.refFormId,s.tacticSequence++,style->waitMin,style->waitMax):0);
    if(now<std::max(s.coverUntil,s.burstWaitUntil)){s.speed=0;s.animation=fo3npc::Animation::Aim;return;}
    const std::array<float,3> threat{gSceneCenterXQ1730+s.lastThreat[0]*FO3_UNITS_PER_METRE,gSceneCenterYQ1730-(s.lastThreat[2]-SCENE_FORWARD)*FO3_UNITS_PER_METRE,gSceneFloorZQ1730+(s.lastThreat[1]-FLOOR_Y)*FO3_UNITS_PER_METRE};
    s.combatMovement=fo3npc::CombatAction::Reposition;s.action=s.combatMovement;s.coverUntil=-1;s.manoeuvreUntil=0;
    actor.aiPathGame.clear();actor.aiPathSurfaces.clear();actor.aiPathIndex=0;s.nextPath=0;
    Q230TacticalRoute(actor,threat,d.minRange,maxRange,false,false,now);
  }
  bool movingFire=false;
  if(ranged&&s.combatMovement==fo3npc::CombatAction::Reposition&&actor.aiPathIndex<actor.aiPathGame.size()){
    Q240AdvancePath(actor,dt,now);movingFire=s.speed>0;
    if(!visible){if(s.pendingAttack){s.pendingAttack=false;++s.actionSerial;}return;}
  }
  if(s.combatMovement==fo3npc::CombatAction::Reposition&&actor.aiPathIndex>=actor.aiPathGame.size())s.combatMovement=fo3npc::CombatAction::Acquire;
  if(!visible||distance>maxRange){
    // A wind-up belongs to the current line of fire. Never carry a queued
    // attack into search/pursuit and release it after regaining visibility.
    if(s.pendingAttack){s.pendingAttack=false;s.pendingHit=0;s.actionUntil=0;s.animation=fo3npc::Animation::Aim;++s.actionSerial;}
    s.combatMovement=fo3npc::CombatAction::Acquire;s.coverUntil=-1;s.manoeuvreUntil=0;
    if(!visible){Q230Search(actor,s.lastThreat,false,dt,now);return;}
    s.action=fo3npc::CombatAction::Pursue;
    Q230CombatRoute(actor,Q230GameThreat(target),false,now);
    if(!movingFire)Q240AdvancePath(actor,dt,now);
    return;
  }
  {
    const float minimum=d.minRange*(ranged&&style?style->rangeMin:1.f);
    const std::array<float,3> game{gSceneCenterXQ1730+target[0]*FO3_UNITS_PER_METRE,gSceneCenterYQ1730-(target[2]-SCENE_FORWARD)*FO3_UNITS_PER_METRE,gSceneFloorZQ1730+(target[1]-FLOOR_Y)*FO3_UNITS_PER_METRE};
    const bool tooClose=ranged&&minimum>0&&distance<minimum;
    const bool waiting=now<s.burstWaitUntil||(s.hasFiringPoint&&s.reloadUntil>0);
    const bool active=actor.aiPathIndex<actor.aiPathGame.size()&&
      (s.combatMovement==fo3npc::CombatAction::Reposition||s.combatMovement==fo3npc::CombatAction::Cover);
    if(!active&&(s.action==fo3npc::CombatAction::Reposition||s.action==fo3npc::CombatAction::Cover))s.action=fo3npc::CombatAction::Aim;
    if(tooClose||waiting||active){
      if(!active&&now>=s.nextPath){
        const bool cover=waiting&&!s.pendingAttack&&(s.hasFiringPoint||(style&&style->coverChance>
          fo3npc::CombatChoice(actor.source.refFormId,s.tacticSequence++,0,100)));
        if(Q230TacticalRoute(actor,game,minimum,maxRange,false,cover,now)){
          s.action=cover?fo3npc::CombatAction::Cover:fo3npc::CombatAction::Reposition;
          s.combatMovement=s.action;s.coverUntil=-1;s.manoeuvreUntil=0;
          Q240AdvancePath(actor,dt,now);return;
        }
      }
      if(waiting&&!active){s.speed=0;s.animation=fo3npc::Animation::Aim;s.action=fo3npc::CombatAction::Wait;return;}
    }
  }
  if(ranged&&s.action==fo3npc::CombatAction::Acquire&&style){
    s.nextAttack=std::max(s.nextAttack,now+fo3npc::CombatChoice(actor.source.refFormId,s.fireSequence++,style->waitMin,style->waitMax));
  }
  if(!movingFire)s.speed=0;
  if(reloadAdvanced||s.reloadUntil>0){
    if(!movingFire&&s.reloadUntil>0)s.animation=fo3npc::Animation::Reload;
    return;
  }
  if(ranged&&owned->loadedRounds<d.ammoUse)return;
  if(s.pendingAttack){
    if(!movingFire)s.animation=fo3npc::Animation::Attack;Q230ActionSounds(actor,now);
    if(now<s.pendingHit)return;
    s.pendingAttack=false;
    const auto muzzle=attackOrigin();
    const float mx=target[0]-muzzle[0],my=target[1]-muzzle[1],mz=target[2]-muzzle[2];
    const float ml=std::sqrt(mx*mx+my*my+mz*mz);
    // Revalidate the actual muzzle at the authored hit key: geometry or the
    // target may have moved since the attack wind-up began.
    if(ml<=.01f||HasFo3InteractionOccluder(muzzle[0],muzzle[1],muzzle[2],mx/ml,my/ml,mz/ml,ml,s.combatTarget)||
       (ranged&&Q230AllyInLineOfFire(actor.source.refFormId,s.combatTarget,muzzle,{mx/ml,my/ml,mz/ml},ml)))return;
    const auto aim=fo3vr::Unit(fo3vr::V{mx,my,mz});
    const float damage=owned?p.ActorWeaponDamage(actor.source.refFormId):p.ActorUnarmedDamage(actor.source.refFormId);
    if(ranged){
      if(p.FireActorWeapon(actor.source.refFormId,instance)){
        const auto right=fo3vr::Unit(fo3vr::Cross(aim,{0,1,0}));const auto up=fo3vr::Unit(fo3vr::Cross(right,aim));
        weaponruntime::EmitShot(instance,actor.source.refFormId,form,d,{muzzle[0],muzzle[1],muzzle[2]},aim,right,up,damage);
        Q6H_LOGI("NPC FIRE actor=%08X target=%08X weapon=%08X",actor.source.refFormId,s.combatTarget,form);
      }
    }else if(visible&&distance<=d.maxRange){
      const float hp=p.Health();
      if(!p.ApplyAttack(actor.source.refFormId,form,s.combatTarget,damage))return;
      if(s.combatTarget==fo3player::PlayerRef){
        // The melee target point is the eye anchor. Use the contact
        // height instead so every melee blow does not cripple the head.
        const unsigned region=muzzle[1]>gQ210Head[1]-.15f?1:2;
        p.DamageLimb(region,hp-p.Health(),d.limbDamageMult);
      }
      Q6H_LOGI("NPC HIT actor=%08X target=%08X weapon=%08X damage=%.3f",actor.source.refFormId,s.combatTarget,form,damage);
    }
    return;
  }
  if(now<s.actionUntil){if(!movingFire)s.animation=fo3npc::Animation::Attack;Q230ActionSounds(actor,now);return;}
  if(!movingFire)s.animation=fo3npc::Animation::Aim;s.action=fo3npc::CombatAction::Aim;
  const auto muzzle=attackOrigin();
  const float mx=target[0]-muzzle[0],my=target[1]-muzzle[1],mz=target[2]-muzzle[2],ml=std::sqrt(mx*mx+my*my+mz*mz);
  if(std::fabs(error)>.2f||ml<=.01f)return;
  if(HasFo3InteractionOccluder(muzzle[0],muzzle[1],muzzle[2],mx/ml,my/ml,mz/ml,ml,s.combatTarget)||
       (ranged&&Q230AllyInLineOfFire(actor.source.refFormId,s.combatTarget,muzzle,{mx/ml,my/ml,mz/ml},ml))){
    if(ranged&&!movingFire&&now>=s.nextPath&&Q230TacticalRoute(actor,Q230GameThreat(target),d.minRange,maxRange,false,false,now)){
      s.combatMovement=s.action=fo3npc::CombatAction::Reposition;
    }
    return;
  }
  if(!ranged&&style&&style->meleeValid){
    if(now<s.nextMeleeDecision)return;
    s.nextMeleeDecision=now+std::max(.1f,fo3npc::CombatChoice(actor.source.refFormId,s.tacticSequence++,style->meleeHoldMin,style->meleeHoldMax));
    if(!fo3npc::CombatChance(actor.source.refFormId,s.tacticSequence++,fo3npc::MeleeAttackChance(*style,underAttack,recoiling,unarmedTarget))){s.action=fo3npc::CombatAction::Wait;return;}
  }
  bool ready=ranged?fo3npc::FireReady(s,d,now,style):now>=s.nextAttack;
  if(ready){
    const auto& clip=weapon.clips[1];float hit=0;
    for(const auto& key:clip.textKeys)if(key.text=="Hit"){
      hit=actor.source.creature?(key.time-clip.start)/clip.frequency:key.time;break;
    }
    s.actionStart=s.lastActionTime=now;s.pendingHit=now+hit;s.pendingAttack=true;
    s.actionUntil=now+(ranged?std::max(hit,fo3npc::ShotInterval(d,style)):(clip.stop-clip.start)/std::max(.01f,d.attackMult));
    if(!ranged)s.nextAttack=s.actionUntil;
    if(!movingFire)s.animation=fo3npc::Animation::Attack;s.action=fo3npc::CombatAction::Attack;++s.actionSerial;actor.lastFrame=UINT64_MAX;
  }
}
