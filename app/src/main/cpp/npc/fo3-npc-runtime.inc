#include "fo3-actor-clip-path.h"
#include "fo3-response-animation.h"
#include "fo3-combat-animation.h"
#include "audio/fo3-animation-sounds.h"
#include "rendering/performance-capture.h"
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
static void Q230ActorSound(const Q230ActorVisual& actor,uint32_t sound){
  if(!sound)return;
  const float dx=actor.runtime.position[0]-gQ210Head[0],dy=actor.runtime.position[1]-gQ210Head[1],
        dz=actor.runtime.position[2]-gQ210Head[2];
  const float horizontal=std::hypot(dx,dz),yaw=gQ210Head[3];
  const float pan=horizontal>0?(dx*std::cos(yaw)-dz*std::sin(yaw))/horizontal:0;
  fo3audio::SoundAt(sound,std::hypot(horizontal,dy)*FO3_UNITS_PER_METRE,pan);
}
#endif
static bool Q230CacheIdle(Q230ActorVisual& actor,const fo3pipdata::Definitions& d,uint32_t idle){
  if(actor.responseClips.count(idle))return true;
  const auto model=d.idleModels.find(idle);
  if(model==d.idleModels.end()||d.idleAnimationObjects.count(idle))return false;
  std::vector<uint8_t> bytes;fo3anim::Clip clip;
  if(!LoadFalloutMeshFile(model->second,bytes)||!fo3anim::DecodeClip(bytes,clip)||clip.tracks.empty()||clip.frequency<=0||clip.stop<=clip.start)return false;
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
  for(const auto& key:clip.textKeys)if(key.text.rfind("Sound: ",0)==0)fo3audio::PreloadSound(key.text.substr(7));
#endif
  actor.responseClips.emplace(idle,std::move(clip));return true;
}
static bool Q230PlayScriptIdle(Q230ActorVisual& actor,const fo3pipdata::Definitions& d,uint32_t idle,double now){
  if(!Q230CacheIdle(actor,d,idle))return false;
  actor.responseIdle=0; // An explicit PlayIdle restarts the same clip.
  fo3npc::SelectResponseAnimation(actor,idle,now);
  const auto& clip=actor.responseClips.at(idle);
  actor.runtime.scriptIdleUntil=now+(clip.stop-clip.start)/clip.frequency;
  actor.lastFrame=UINT64_MAX;
  return true;
}
void Q230CacheDialogueAnimations(Q230ActorVisual& actor,const fo3pipdata::Definitions* d) {
  actor.animations[0]=actor.clip;
  const auto root=actor.source.skeletonModel.substr(0,actor.source.skeletonModel.find_last_of("\\/")+1);
  std::array<std::string,size_t(fo3npc::Animation::Count)> paths{"",root+"locomotion\\mtturnleft.kf",root+"locomotion\\mtturnright.kf","",
    root+"locomotion\\"+(actor.source.female?std::string("female\\"):std::string("male\\"))+"mtforward.kf",
    ""};
  if(d)for(const auto& entry:std::array<std::pair<size_t,const char*>,2>{{{3,fo3npc::DialoguePolicy::ConversationIdle},{5,fo3npc::DialoguePolicy::SpeakingIdle}}}) {
    std::string name=entry.second;for(auto& c:name)c=char(std::tolower((unsigned char)c));
    const auto named=d->formNames.find(name);if(named==d->formNames.end())continue;
    const auto model=d->idleModels.find(named->second);if(model!=d->idleModels.end())paths[entry.first]=model->second;
  }
  paths[size_t(fo3npc::Animation::Run)]=root+"locomotion\\"+
      (actor.source.female?std::string("female\\"):std::string("male\\"))+
      "mtfastforward.kf";
  paths[size_t(fo3npc::Animation::StepLeft)]=root+"locomotion\\"+
      (actor.source.female?std::string("female\\"):std::string("male\\"))+"mtleft.kf";
  paths[size_t(fo3npc::Animation::StepRight)]=root+"locomotion\\"+
      (actor.source.female?std::string("female\\"):std::string("male\\"))+"mtright.kf";
  paths[size_t(fo3npc::Animation::StepBack)]=root+"locomotion\\"+
      (actor.source.female?std::string("female\\"):std::string("male\\"))+"mtbackward.kf";
  if(!actor.source.creature){
    paths[size_t(fo3npc::Animation::CrouchIdle)]=root+"sneakmtidle.kf";
    paths[size_t(fo3npc::Animation::CrouchWalk)]=root+"sneakmtforward.kf";
  }
  if(actor.source.creature){
    paths[3].clear(); // Do not bind humanoid conversation IDLEs to a creature.
    paths[1]=Fo3ActorClipPath(actor.source.skeletonModel,"mtturnleft",true);
    paths[2]=Fo3ActorClipPath(actor.source.skeletonModel,"mtturnright",true);
    paths[4]=Fo3ActorClipPath(actor.source.skeletonModel,"mtforward",true,false,true);
    paths[5]=Fo3ActorClipPath(actor.source.skeletonModel,"talking",true);
    paths[size_t(fo3npc::Animation::Run)]=Fo3ActorClipPath(actor.source.skeletonModel,"mtfastforward",true);
    paths[size_t(fo3npc::Animation::StepLeft)]=Fo3ActorClipPath(actor.source.skeletonModel,"mtleft",true);
    paths[size_t(fo3npc::Animation::StepRight)]=Fo3ActorClipPath(actor.source.skeletonModel,"mtright",true);
    paths[size_t(fo3npc::Animation::StepBack)]=Fo3ActorClipPath(actor.source.skeletonModel,"mtbackward",true);
  }
  for(size_t i=1;i<paths.size();++i){std::vector<uint8_t> bytes;
    bool ready=!paths[i].empty()&&LoadFalloutMeshFile(paths[i],bytes)&&fo3anim::DecodeClip(bytes,actor.animations[i]);
    if(!ready&&actor.source.creature&&i==size_t(fo3npc::Animation::Walk)){
      paths[i]=Fo3ActorClipPath(actor.source.skeletonModel,"mtforward",true);
      ready=LoadFalloutMeshFile(paths[i],bytes)&&fo3anim::DecodeClip(bytes,actor.animations[i]);
    }
    if(!ready&&!actor.source.creature&&(i==size_t(fo3npc::Animation::Run)||i==size_t(fo3npc::Animation::CrouchIdle)||i==size_t(fo3npc::Animation::CrouchWalk))){
      const auto name=paths[i].substr(paths[i].find_last_of("\\/")+1);
      for(const auto& prefix:{root+"locomotion\\",root,root+"locomotion\\"+(actor.source.female?"female\\":"male\\")}){
        if(prefix+name==paths[i])continue;
        if(LoadFalloutMeshFile(prefix+name,bytes)&&fo3anim::DecodeClip(bytes,actor.animations[i])){paths[i]=prefix+name;ready=true;break;}
      }
    }
    (void)ready;Q6H_LOGI("NPC CLIP actor=%08X slot=%zu ready=%d path=%s",actor.source.refFormId,i,ready,paths[i].c_str());
  }
  if(d){
    std::unordered_set<uint32_t> idles;
    if(!actor.source.creature)for(const auto& topic:d->topics)for(const auto& info:topic.second){
      const bool speaker=info.speaker==actor.source.baseFormId||std::any_of(info.conditions.begin(),info.conditions.end(),[&](const auto& c){return c.function==72&&c.a==actor.source.baseFormId&&c.run==0;});
      if(speaker)for(const auto& response:info.responses)if(response.speakerAnimation)idles.insert(response.speakerAnimation);
    }
    if(const auto* definition=fo3pipdata::ActorCategory(*d,actor.source.baseFormId,16))for(uint32_t package:definition->packages){
      const auto found=d->packages.find(package);if(found==d->packages.end())continue;
      for(uint32_t idle:found->second.procedureIdles)if(idle)idles.insert(idle);
      for(uint32_t idle:found->second.idleAnimations)if(idle)idles.insert(idle);
    }
    for(uint32_t id:idles)Q230CacheIdle(actor,*d,id);
  }
  actor.headBone=fo3anim::FindBone(actor.skeleton,"Bip01 Head");
  actor.chestBone=fo3anim::FindBone(actor.skeleton,"Bip01 Spine2");
  if(actor.source.creature&&actor.chestBone<0){
    actor.chestBone=fo3anim::FindBone(actor.skeleton,"Bip01 Spine1");
    if(actor.chestBone<0)actor.chestBone=actor.headBone;
  }
  const auto& crouch=actor.animations[size_t(fo3npc::Animation::CrouchIdle)];
  if(actor.headBone>=0&&!crouch.tracks.empty()){
    fo3anim::Pose pose;fo3anim::BindClip(actor.skeleton,crouch,pose);
    if(fo3anim::Sample(actor.skeleton,crouch,0,pose)){
      const float height=pose.global[actor.headBone][14]*actor.source.scale/FO3_UNITS_PER_METRE;
      if(std::isfinite(height)&&height>0)actor.runtime.crouchHeadHeight=height;
    }
  }
  actor.blendFrom.resize(actor.skeleton.bones.size());
}

#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
static fo3anim::Clip Q230CreatureAttackClip(const std::string& root){
  static std::mutex mutex;
  static std::unordered_map<std::string,fo3anim::Clip> clips;
  std::lock_guard<std::mutex> lock(mutex);
  const auto found=clips.find(root);
  if(found!=clips.end())return found->second;
  fo3anim::Clip attack;
  const auto load=[&](const std::string& path){
    std::vector<uint8_t> bytes;fo3anim::Clip clip;
    if(!LoadFalloutMeshFile(path,bytes)||!fo3anim::DecodeClip(bytes,clip)||
       clip.tracks.empty()||clip.stop<=clip.start||clip.frequency<=0)return false;
    if(std::none_of(clip.textKeys.begin(),clip.textKeys.end(),[&](const auto& key){
      return key.text=="Hit"&&key.time>=clip.start&&key.time<=clip.stop;
    }))return false;
    attack=std::move(clip);
    return true;
  };
  if(!load(root+"h2hattackright.kf")&&!load(root+"h2hattackright_a.kf")){
    std::vector<FalloutMeshIndexEntry> entries;
    ListFalloutMeshFilesByPrefix(root,entries);
    for(const auto& entry:entries){
      auto name=entry.path.substr(entry.path.find_last_of("\\/")+1);
      for(auto& ch:name)ch=char(std::tolower(static_cast<unsigned char>(ch)));
      if(name.size()>3&&name.find("attack")!=std::string::npos&&name.substr(name.size()-3)==".kf"&&load(entry.path))break;
    }
  }
  return clips.emplace(root,std::move(attack)).first->second;
}
static void Q230CacheCreatureAttack(Q230ActorVisual& actor,const fo3player::Catalog& catalog,
                                    const fo3weapon::Definitions::Actor* stats,const std::string& root) {
    const auto fists=catalog.pipboy.formNames.find("fists");
    if(!stats||!stats->creature||stats->creatureDamage<=0||!stats->creatureReach||
       fists==catalog.pipboy.formNames.end())return;
    const auto item=catalog.items.find(fists->second);
    if(item==catalog.items.end()||!item->second.weapon.valid)return;
    Q230CombatWeapon ready;
    ready.clips[1]=Q230CreatureAttackClip(root);
    if(ready.clips[1].tracks.empty())return;
    std::vector<uint8_t> bytes;
    if(!LoadFalloutMeshFile(root+"h2haim.kf",bytes)||!fo3anim::DecodeClip(bytes,ready.clips[0])||ready.clips[0].tracks.empty())
      ready.clips[0]=actor.clip;
    for(const auto& key:ready.clips[1].textKeys)if(key.text.rfind("Sound: ",0)==0)fo3audio::PreloadSound(key.text.substr(7));
    ready.definition=item->second.weapon;
    ready.definition.maxRange=stats->creatureReach*actor.source.scale;
    ready.definition.attackMult=ready.clips[1].frequency;
    ready.ready=true;actor.combatWeapons.emplace(fists->second,std::move(ready));
}
void Q230CacheCombat(Q230ActorVisual& actor,const fo3player::Catalog* catalog,
                     const std::unordered_map<uint64_t,uint32_t>* templateChoices) {
  if(!catalog)return;
  const auto root=actor.source.skeletonModel.substr(0,actor.source.skeletonModel.find_last_of("\\/")+1);
  if(actor.source.creature){
    auto selected=[&](uint32_t list){
      if(!templateChoices)return uint32_t(0);
      const auto it=templateChoices->find((uint64_t(actor.source.refFormId)<<32)|list);
      return it==templateChoices->end()?0u:it->second;
    };
    const auto* stats=fo3weapon::ActorStatistics(catalog->weapons,actor.source.baseFormId,selected);
    Q230CacheCreatureAttack(actor,*catalog,stats,root);
  }
  const auto candidates=fo3npc::CombatWeaponCandidates(actor.source,*catalog);
  Q6H_LOGI("NPC COMBAT CANDIDATES actor=%08X source=%zu weapons=%zu",
    actor.source.refFormId,actor.source.inventory.size(),candidates.size());
  for(const uint32_t form:candidates) {
    if(actor.combatWeapons.count(form))continue;
    const auto item=catalog->items.find(form);if(item==catalog->items.end())continue;
    const auto& d=item->second.weapon;
    const bool melee=d.valid&&(d.animation==1||d.animation==2);
    if(!melee&&!d.Firearm())continue;
    if((d.flags2&0x41)||d.animation>=8)continue;
    const auto proj=catalog->weapons.projectiles.find(d.projectile);
    if(!melee&&(proj==catalog->weapons.projectiles.end()||!proj->second.DirectFire()))continue;
    const std::string group=d.animation==1?"1hm":d.animation==2?"2hm":d.animation<=4?"1hp":d.animation==6?"2ha":"2hr";
    Q230CombatWeapon ready;ready.definition=d;std::vector<uint8_t> bytes;
    // WEAP DNAM byte 41 is the authored animation-group enum (xEdit FO3).
    std::string attack;
    switch(d.attackAnimation){case 26:attack="AttackLeft";break;case 32:attack="AttackRight";break;case 38:attack="Attack3";break;case 44:attack="Attack4";break;case 50:attack="Attack5";break;case 56:attack="Attack6";break;case 62:attack="Attack7";break;case 68:attack="Attack8";break;case 74:attack="AttackLoop";break;case 80:attack="AttackSpin";break;case 86:attack="AttackSpin2";break;case 255:attack=melee?"AttackRight_A":"AttackRight";break;}
    if(attack.empty())continue; // Undecoded engine default/group, never fake it.
    std::string attackPath=attack;for(auto& ch:attackPath)ch=char(std::tolower((unsigned char)ch));
    const std::array<std::string,4> names{group+"aim.kf",group+attackPath+".kf",
      d.reload<26?group+"reload"+char('a'+d.reload)+".kf":"",group+"recoil.kf"};
    bool valid=true;
    for(size_t i=0;i<names.size();++i){
      bool ok=!names[i].empty()&&LoadFalloutMeshFile(root+names[i],bytes)&&fo3anim::DecodeClip(bytes,ready.clips[i]);
      if(ok&&i==1)ok=ready.clips[i].name==attack;
      if(ok&&i==0)ok=ready.clips[i].name=="Aim";
      if(ok&&i==2)ok=ready.clips[i].name==std::string("Reload")+char('A'+d.reload);
      if(i<2||(!melee&&i==2))valid=valid&&ok;
      if(ok)for(const auto& key:ready.clips[i].textKeys)if(key.text.rfind("Sound: ",0)==0)fo3audio::PreloadSound(key.text.substr(7));
    }
    if(!valid||!LoadFalloutMeshFile(item->second.model,bytes)||!fo3anim::DecodeModelHierarchy(bytes,ready.model,ready.modelBlocks)) {
      Q6H_LOGI("NPC EQUIP UNSUPPORTED actor=%08X weapon=%08X reason=missing original animation/model",actor.source.refFormId,form);continue;
    }
    if(!melee){const int muzzle=fo3anim::FindBone(ready.model,"ProjectileNode");if(muzzle<0)continue;ready.muzzle=fo3anim::Point(ready.model.bindGlobal[muzzle],{});}
    if(fo3anim::FindBone(actor.skeleton,"Weapon")<0)continue;
    Fo3WorldPlacement placement;placement.modelPath=item->second.model;placement.baseFormId=form;
    placement.baseRecordType="WEAP";placement.scale=1;
    std::vector<CpuObject> parts;
    if(!BuildCpuObjects(placement,parts)||parts.empty())continue;
    for(auto& part:parts)actor.parts.push_back(std::move(part));
    for(size_t i=0;i<2;++i){
      const auto path=root+group+(i==0?"aimup.kf":"aimdown.kf");
      auto& aim=ready.aimVariants[i];
      if(!LoadFalloutMeshFile(path,bytes)||!fo3anim::DecodeClip(bytes,aim)||
         aim.name!=(i==0?"AimUp":"AimDown"))aim={};
    }
    ready.ready=true;actor.combatWeapons.emplace(form,std::move(ready));
    fo3audio::PreloadSound(d.fire3D);fo3audio::PreloadSound(d.equip);
  }
  if(actor.source.creature)return;
  // Fists is the engine's weapon for an empty hand. Its original WEAP has
  // no model, and melee reach comes from the attack pose rather than DNAM range.
  const auto fists=catalog->pipboy.formNames.find("fists");
  const auto weapon=fists==catalog->pipboy.formNames.end()?catalog->items.end():catalog->items.find(fists->second);
  if(weapon!=catalog->items.end()&&weapon->second.weapon.valid&&weapon->second.weapon.animation==0){
    Q230CombatWeapon ready;ready.definition=weapon->second.weapon;
    std::vector<uint8_t> bytes;
    auto& aim=ready.clips[0];auto& attack=ready.clips[1];
    if(LoadFalloutMeshFile(root+"h2haim.kf",bytes)&&fo3anim::DecodeClip(bytes,aim)&&!aim.tracks.empty()&&
       LoadFalloutMeshFile(root+"h2hattackright_a.kf",bytes)&&fo3anim::DecodeClip(bytes,attack)&&
       !attack.tracks.empty()&&attack.frequency>0){
      const auto hit=std::find_if(attack.textKeys.begin(),attack.textKeys.end(),[](const auto& key){return key.text=="Hit";});
      const int hand=fo3anim::FindBone(actor.skeleton,"Bip01 R Hand");
      const int origin=fo3anim::FindBone(actor.skeleton,attack.accumulationRoot);
      fo3anim::Pose pose;
      if(hit!=attack.textKeys.end()&&hand>=0&&origin>=0){
        fo3anim::BindClip(actor.skeleton,attack,pose);
        if(fo3anim::Sample(actor.skeleton,attack,(hit->time-attack.start)/attack.frequency,pose)){
          const auto& a=pose.global[hand];const auto& b=pose.global[origin];
          ready.definition.maxRange=std::hypot(a[12]-b[12],a[13]-b[13])*actor.source.scale;
          ready.ready=ready.definition.maxRange>0;
          if(ready.ready)actor.combatWeapons.emplace(fists->second,std::move(ready));
        }
      }
    }
  }
  // All original A/B/C hit IDLEs. Skip missing clips without inventing
  // stand-ins; choose among loaded siblings on an actual nonfatal impact.
  for(size_t slot=0;slot<fo3npc::HitIdleNames.size();++slot)
    for(size_t variant=0;variant<fo3npc::HitIdleNames[slot].size();++variant){
      const auto named=catalog->pipboy.formNames.find(fo3npc::HitIdleNames[slot][variant]);
      if(named==catalog->pipboy.formNames.end())continue;
      const auto model=catalog->pipboy.idleModels.find(named->second);
      if(model==catalog->pipboy.idleModels.end())continue;
      std::vector<uint8_t> bytes;
      auto& clip=actor.authoredHitClips[slot][variant];
      if(LoadFalloutMeshFile(model->second,bytes)&&fo3anim::DecodeClip(bytes,clip)&&
         !clip.tracks.empty())
        Q6H_LOGI("NPC HIT CLIP actor=%08X region=%zu variant=%zu form=%08X path=%s",
          actor.source.refFormId,slot,variant,named->second,model->second.c_str());
    }
  for(const auto& idle:catalog->pipboy.idleModels) {
    std::string path=idle.second;for(auto& c:path)c=char(std::tolower((unsigned char)c));
    if(path.find("deathpose1.kf")==std::string::npos)continue;
    std::vector<uint8_t> bytes;
    if(LoadFalloutMeshFile(idle.second,bytes))fo3anim::DecodeClip(bytes,actor.animations[size_t(fo3npc::Animation::Death)]);
    break;
  }
}
#endif

bool Q230LiveBone(const Q230ActorVisual& actor,int bone,std::array<float,3>& world) {
  if(bone<0||size_t(bone)>=actor.pose.global.size()||actor.rigs.empty())return false;
  world=fo3anim::Point(actor.rigs[0].scenePlacement,
    {actor.pose.global[bone][12],actor.pose.global[bone][13],actor.pose.global[bone][14]});
  world=fo3anim::Point(actor.dialogueRoot,world);return true;
}

// Render-thread ownership and CPU preparation bridge for authored actors.
// Included by the runtime; all CPU data is request-local until scene commit.
// Built only on the scene preparation worker. Atomic shared_ptr publication
// prevents render-frame ESM scans and races with live package evaluation.
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
static std::shared_ptr<const fo3xtel::Index> gQ230NpcXtelIndex;
static std::mutex gQ230NpcXtelMutex;
static std::shared_ptr<const fo3xtel::Index> Q230NpcXtelIndex(){
  return std::atomic_load(&gQ230NpcXtelIndex);
}
static void Q240IndexRoaming(Q240NavigationGraph&);
#endif
void Q230PrepareActors(uint32_t cell, uint32_t worldspace,
                       std::vector<Q230ActorVisual> &out,
                       const std::atomic<bool> &cancel
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
                       ,const fo3player::PagedStateMap<fo3player::ActorState>* savedOverride,
                       const std::unordered_set<uint32_t>* onlyRefs,
                       const fo3player::Catalog* catalogOverride,float centreX,float centreY,const std::unordered_map<uint64_t,uint32_t>* templateChoices
#endif
                       ) {
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
  if(!Q230NpcXtelIndex()){
    std::lock_guard<std::mutex> lock(gQ230NpcXtelMutex);
    if(!Q230NpcXtelIndex()){
      auto graph=std::make_shared<fo3xtel::Index>();std::string reason;
      if(graph->Build(fo3assets::FalloutMasterPath(),reason)){
        std::shared_ptr<const fo3xtel::Index> ready=graph;
        std::atomic_store(&gQ230NpcXtelIndex,ready);
        Q6H_LOGI("NPC XTEL INDEX READY edges=%zu",graph->Size());
      }else Q6H_LOGI("NPC XTEL INDEX FAILED reason=%s",reason.c_str());
    }
  }
  // Include original ACHR/ACRE identities physically inside the resident
  // window, including persistent references and canonical XTEL arrivals.
  // For background arrival preparation use an immutable actor-state snapshot,
  // rather than reading mutable Player actor states from the worker thread.
  const auto* savedActors=savedOverride?savedOverride:
      (gPlayerSession?&gPlayerSession->player.Snapshot().actors:nullptr);
  const auto* catalog=catalogOverride?catalogOverride:(gPlayerSession?&gPlayerSession->player.Definitions():nullptr);
  const auto* defs=catalog?&catalog->pipboy:nullptr;
  const bool small=defs&&defs->worlds.count(worldspace)&&(defs->worlds.at(worldspace).flags&1);
  auto resident=[&](const fo3player::ActorState& a){return fo3npc::Resident(cell,worldspace,small,centreX,centreY,a.cell,a.world,a.position);};
  std::unordered_set<uint32_t> arrivals;
  if(savedActors&&defs)for(const auto& entry:*savedActors){
    const auto& saved=entry.second;
    if((!saved.dead||saved.corpse||catalog->AuthoredCorpse(entry.first))&&resident(saved) &&
       (!onlyRefs||onlyRefs->count(entry.first)))
      arrivals.insert(entry.first);
  }
  std::vector<Fo3NpcActorQ230> actors;

  auto select=[&](uint32_t ref,uint32_t list){const auto key=(uint64_t(ref)<<32)|list;if(!templateChoices)return uint32_t(0);const auto it=templateChoices->find(key);return it==templateChoices->end()?0:it->second;};
  if(!LoadFo3CellActors(cell,actors,{},&arrivals,select))return;
  actors.erase(std::remove_if(actors.begin(),actors.end(),[&](const auto& a){return !arrivals.count(a.refFormId);}),actors.end());
  for(uint32_t ref:arrivals)if(std::none_of(actors.begin(),actors.end(),[&](const auto& actor){return actor.refFormId==ref;}))
    Q6H_LOGI("NPC RESIDENT SOURCE UNAVAILABLE ref=%08X cell=%08X world=%08X templateChoices=%zu",ref,cell,worldspace,templateChoices?templateChoices->size():0);
  Q6H_LOGI("NPC RESIDENT SOURCE CENSUS cell=%08X world=%08X canonical=%zu resolved=%zu",cell,worldspace,arrivals.size(),actors.size());
#else
  std::vector<Fo3NpcActorQ230> actors;
  if(!LoadFo3CellActors(cell,actors))return;
#endif
  std::vector<Fo3NpcNavMeshQ240> rawNavigation;
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
  std::unordered_set<uint32_t> navCells{cell};
  if(defs&&worldspace)for(const auto& grid:defs->cellGrids){
    const auto world=defs->cellWorlds.find(grid.first);
    if(world!=defs->cellWorlds.end()&&world->second==worldspace&&
       (small||(std::abs(grid.second[0]-int(std::floor(centreX/4096.f)))<=1&&
                 std::abs(grid.second[1]-int(std::floor(centreY/4096.f)))<=1)))navCells.insert(grid.first);
  }
  LoadFo3NpcNavigationQ240(cell,worldspace,rawNavigation,{},&navCells);
#else
  LoadFo3NpcNavigationQ240(cell,worldspace,rawNavigation);
#endif
  auto navigation=std::make_shared<Q240NavigationGraph>();
  navigation->meshes.reserve(rawNavigation.size());
  navigation->triangleOffsets.reserve(rawNavigation.size());
  for(auto& mesh:rawNavigation) {
    auto stored=std::make_shared<const Fo3NpcNavMeshQ240>(std::move(mesh));
    navigation->triangleOffsets.push_back(navigation->triangleCount);
    navigation->triangleCount+=stored->triangles.size();
    navigation->byForm[stored->formId]=navigation->meshes.size();
    navigation->meshes.push_back(std::move(stored));
  }
  navigation->nearest.Build(navigation->meshes);
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
  Q240IndexRoaming(*navigation);
#endif
  std::shared_ptr<fo3furniture::Scene> furniture;
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
  if(defs)furniture=fo3furniture::BuildScene(*defs,cell,worldspace,[](const std::string& path,std::vector<uint8_t>& bytes){return LoadFalloutMeshFile(path,bytes);},true,&navCells,true);
#endif
  // ACHR/ACRE FormIDs are identity keys, even when the authored CELL and
  // relocated-XTEL admission enumerate the same reference. Duplicate rig
  // instances would double animation/skinning and compete over one saved state.
  std::unordered_set<uint32_t> q227PreparedRefs;
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
  std::unordered_map<std::string,std::shared_ptr<const fo3rag::Definition>> ragdollAssets;
#endif
  for(auto source:actors) {
    if(cancel.load(std::memory_order_acquire))return;
    if(!q227PreparedRefs.insert(source.refFormId).second) {
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
      Q6H_LOGI("Q227 NPC DUPLICATE SOURCE suppressed ref=%08X cell=%08X world=%08X",
          source.refFormId,cell,worldspace);
#endif
      continue;
    }
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
    if(onlyRefs&&!onlyRefs->count(source.refFormId))continue;
    if(savedActors){
      const auto it=savedActors->find(source.refFormId);
      if(it!=savedActors->end()){
        const auto& pose=it->second;
        if((pose.dead&&!pose.corpse&&(!catalog||!catalog->AuthoredCorpse(source.refFormId)))||
           (defs&&!resident(pose)))
          continue;
        // Use the canonical arrival root when constructing the new rig;
        // later Q230SimulateActor restores its package and remaining state.
        source.x=pose.position[0];source.y=pose.position[1];source.z=pose.position[2];
        source.rz=-pose.yaw; // Saved actor headings use scene yaw, opposite ACHR DATA.rz.
      }
    }
#endif
    Q230ActorVisual visual;
    if (Q230BuildNpcActor(source, visual)) {
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
      Q230CacheRagdoll(visual,ragdollAssets,savedActors,catalog&&catalog->AuthoredCorpse(source.refFormId));
#endif
      float nearest=INFINITY;
      for(const auto& mesh:navigation->meshes) {
        float candidate=INFINITY;
        for(const auto& vertex:mesh->vertices) {
          const float dx=vertex[0]-source.x,dy=vertex[1]-source.y,dz=vertex[2]-source.z;
          candidate=std::min(candidate,dx*dx+dy*dy+dz*dz);
        }
        if(candidate<nearest){nearest=candidate;visual.navigation=mesh;}
      }
      visual.navigationGraph=navigation;visual.runtime.furniture.scene=furniture;
      if(furniture){
        if(visual.renderEnvelope.empty())visual.renderEnvelope=fo3anim::ClipEnvelope(visual.skeleton,visual.clip);
        for(const auto& slot:furniture->slots)if(slot.program)for(const auto* clip:{&slot.program->enter,&slot.program->loop,&slot.program->exit}){
          const auto envelope=fo3anim::ClipEnvelope(visual.skeleton,*clip);
          for(size_t i=0;i<envelope.size()&&i<visual.renderEnvelope.size();++i){visual.renderEnvelope[i].translation=std::max(visual.renderEnvelope[i].translation,envelope[i].translation);visual.renderEnvelope[i].scale=std::max(visual.renderEnvelope[i].scale,envelope[i].scale);}
        }
      }
      out.push_back(std::move(visual));
    }
  }
}


#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
static bool Q230PathBlocked(Q230ActorVisual&,float,float,float,float,float);
static bool Q230RoamEndpointOccupied(uint32_t,const std::array<float,3>&);
static bool Q230CrowdStep(const Q230ActorVisual&,const std::array<float,3>&);
#define FO3_NPC_ACCOMPANY_TARGET(reference,point) Q240ResidentAccompanyTarget(gQ230NpcActors,reference,point)
#define FO3_NPC_PACKAGE_ACTOR_TARGET(reference,point) Q240ResidentPackageTarget(gQ230NpcActors,reference,point)
#define FO3_NPC_PATH_BLOCKED Q230PathBlocked
#define FO3_NPC_ROAM_ENDPOINT_OCCUPIED(actor,point) Q230RoamEndpointOccupied(actor,point)
#define FO3_NPC_CROWD_STEP(actor,point) Q230CrowdStep(actor,point)
#define FO3_NPC_ROUTE_RESIDENTS gQ230NpcActors
#define FO3_NPC_STAGGER_ROUTING
#define FO3_NPC_WORLD_GROUND(x,z,referenceY,feetY,outY) SampleFo3ActorGroundQ240(x,z,referenceY,feetY,outY)
#define FO3_NPC_FURNITURE_LOADING IsFo3LoadingVisible()
#define FO3_NPC_XTEL_INDEX() Q230NpcXtelIndex()
#define FO3_NPC_CHAT_AVAILABLE(actor,reference,package) Q230ChatEligible(actor,reference,package)
#define FO3_NPC_CHAT_REQUEST(speaker,listener,now) Q230ChatBegin(speaker,listener,now)
#define FO3_NPC_PACKAGE_EVENT(reference,package,completed) ::fo3worldscript::PackageEvent(reference,package,completed)
#include "fo3-npc-package-runtime.inc"
#undef FO3_NPC_PACKAGE_EVENT
#undef FO3_NPC_CHAT_REQUEST
#undef FO3_NPC_CHAT_AVAILABLE
#undef FO3_NPC_XTEL_INDEX
#undef FO3_NPC_FURNITURE_LOADING
#undef FO3_NPC_WORLD_GROUND
#undef FO3_NPC_PATH_BLOCKED
#undef FO3_NPC_ROUTE_RESIDENTS
#undef FO3_NPC_STAGGER_ROUTING
#undef FO3_NPC_ROAM_ENDPOINT_OCCUPIED
#undef FO3_NPC_CROWD_STEP
#undef FO3_NPC_ACCOMPANY_TARGET
#undef FO3_NPC_PACKAGE_ACTOR_TARGET
// Local VR crowd-preference only. Does not change authored package locations,
// fixed Patrol marker order, furniture reservation or nonresident actors.
static bool Q230RoamEndpointOccupied(uint32_t self,const std::array<float,3>& point){
  for(const auto& other:gQ230NpcActors){
    if(other.source.refFormId==self||other.runtime.offScene||!other.runtime.Alive())continue;
    const auto here=Q240CrowdPosition(other);
    if(std::fabs(here[2]-point[2])>90.f)continue; // Megaton's stacked walkways
    if(Q240PlanarDistance(point,here)<70.f)return true;
    if((other.runtime.activity==fo3npc::Activity::Package||other.runtime.activity==fo3npc::Activity::Combat) &&
       other.aiPathIndex<other.aiPathGame.size() &&
       std::fabs(other.aiPathGame.back()[2]-point[2])<90.f &&
       Q240PlanarDistance(point,other.aiPathGame.back())<70.f)return true;
  }
  return false;
}
static bool Q230CrowdStep(const Q230ActorVisual& actor,const std::array<float,3>& point){
  return Q240CrowdStepAllowed(actor,point,gQ230NpcActors);
}
#include "fo3-npc-door-runtime.inc"
#endif

fo3anim::Matrix Q230PlacementMatrix(const Fo3WorldPlacement &placement) {
  auto matrix = fo3anim::Identity();
  const Vec3 axes[3] = {ApplyEsmRotation({placement.scale, 0, 0}, placement),
                        ApplyEsmRotation({0, placement.scale, 0}, placement),
                        ApplyEsmRotation({0, 0, placement.scale}, placement)};
  for (int c = 0; c < 3; ++c) {
    matrix[c * 4] = axes[c].x;
    matrix[c * 4 + 1] = axes[c].y;
    matrix[c * 4 + 2] = axes[c].z;
  }
  matrix[12] = placement.x;
  matrix[13] = placement.y;
  matrix[14] = placement.z;
  return matrix;
}

bool Q230UploadActorPart(Q230ActorVisual &actor, CpuObject &part, float centerX,
                         float centerY, float floorZ) {
  // A pure refraction mesh needs a scene-color sample. Omit it from the
  // ordinary actor pass so it cannot show up as opaque fallback geometry.
  if(part.mesh.RefractionOnly())return true;
  // BSDismember partitions 101..113 / 201..213 are wound caps,
  // not geometry on the intact actor. Keep the original body partitions.
  if(part.mesh.dismemberSkin && part.mesh.skinTriangleBodyParts.size()==part.mesh.indices.size()/3){
    std::vector<uint32_t> intact;
    for(size_t t=0;t<part.mesh.skinTriangleBodyParts.size();++t){
      const auto region=part.mesh.skinTriangleBodyParts[t];
      if((region>=101&&region<=113)||(region>=201&&region<=213))continue;
      intact.insert(intact.end(),part.mesh.indices.begin()+t*3,part.mesh.indices.begin()+t*3+3);
    }
    if(intact.size()!=part.mesh.indices.size()){
      part.mesh.indices=std::move(intact);part.q1960ExpandedReady=false;
      if(part.mesh.indices.empty())return true;
    }
  }
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
  if(part.placement.baseRecordType=="WEAP") {
    GpuObject gpu;if(!UploadCpuObject(part,0,0,0,gpu))return false;
    gpu.q230NpcActor=true;gpu.physicalWeapon=true;
    actor.combatWeapons.at(part.placement.baseFormId).gpu.push_back(actor.objects.size());
    actor.objects.push_back(std::move(gpu));return true;
  }
#endif
  Q230RigPart rig;
  rig.centerX = centerX;
  rig.centerY = centerY;
  rig.floorZ = floorZ;
  const bool animationReady =
      !actor.skeleton.bones.empty() && !actor.clip.tracks.empty();
  if (animationReady) {
    rig.placement = Q230PlacementMatrix(part.placement);
    if (!fo3anim::Inverse(rig.placement, rig.inversePlacement))
      return false;
    if (!part.mesh.skinned) {
      const bool headPart = fo3appearance::HeadPart(actor.source, part.placement.modelPath);
      if(!part.mesh.attachmentBone.empty())
        rig.rigidBone=fo3anim::FindBone(actor.skeleton,part.mesh.attachmentBone);
      else if(headPart)
        rig.rigidBone=fo3anim::FindBone(actor.skeleton,"Bip01 Head");
    }
  }
  const bool deform =
      animationReady && (part.mesh.skinned || rig.rigidBone >= 0);
  if (deform) {
    auto scene=fo3anim::Identity();
    scene[0]=1.0f/FO3_UNITS_PER_METRE;scene[5]=0;scene[10]=0;
    scene[6]=-1.0f/FO3_UNITS_PER_METRE;scene[9]=1.0f/FO3_UNITS_PER_METRE;
    scene[12]=-rig.centerX/FO3_UNITS_PER_METRE;
    scene[13]=FLOOR_Y-rig.floorZ/FO3_UNITS_PER_METRE;
    scene[14]=SCENE_FORWARD+rig.centerY/FO3_UNITS_PER_METRE;
    fo3anim::Matrix inverseScene{};fo3anim::Inverse(scene,inverseScene);
    rig.scenePlacement=fo3anim::Multiply(scene,rig.placement);
    rig.inverseScenePlacement=fo3anim::Multiply(rig.inversePlacement,inverseScene);
    auto geometryToModel=fo3anim::Identity();
    for(size_t row=0;row<3;++row){
      for(size_t col=0;col<3;++col)geometryToModel[col*4+row]=part.mesh.geometryDeltaToModel[row*3+col];
      geometryToModel[12+row]=part.mesh.geometryOriginInModel[row];
    }
    fo3anim::Matrix modelToGeometry;
    const bool invertible=fo3anim::Inverse(geometryToModel,modelToGeometry);
    for(const auto& bone:part.mesh.skinBones){
      const int index=fo3anim::FindBone(actor.skeleton,bone.name);
      rig.bones.push_back(index);
      // Vertices already include the shape transform. Undo it before applying
      // this particular mesh's NiSkinData offset, including bind rotation.
      auto modelToBone=index>=0?actor.skeleton.inverseBind[index]:fo3anim::Identity();
      if(invertible&&bone.hasGeometryToBone)modelToBone=fo3anim::Multiply(bone.geometryToBone,modelToGeometry);
      rig.sceneToBone.push_back(fo3anim::Multiply(modelToBone,rig.inverseScenePlacement));
    }
    if (!PrepareExpandedVertexStreamQ1960(part, centerX, centerY, floorZ))
      return false;
    // FaceGen/morphed bind geometry is uploaded once, never rebuilt in update.

  }
  // UploadCpuObject consumes the expanded stream. Preserve a setup-time copy
  // until CreateSkin has selected GPU mode or the explicit CPU fallback.
  const std::vector<float> bindExpanded = deform ? part.q1960ExpandedVertices : std::vector<float>{};
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
  const auto facial=actor.facialAssets.find(part.placement.modelPath);
  if(deform&&facial!=actor.facialAssets.end()&&facial->second->vertices==part.positionsGame.size()) {
    fo3anim::Matrix headAttach=fo3anim::Identity();
    if(!part.mesh.skinned&&rig.rigidBone>=0)
      fo3appearance::HeadBindTransform(actor.skeleton,Q230PlacementMatrix(part.placement),headAttach,
        fo3appearance::BoneLocalFacePart(actor.source,part.placement.modelPath,part.mesh.attachmentBone));
    for(size_t channel=0;channel<fo3face::MorphNames.size();++channel) {
      const auto morph=facial->second->morphs.find(fo3face::MorphNames[channel]);
      if(morph==facial->second->morphs.end())continue; // No invented target aliases.
      auto& expanded=rig.facialDeltas[channel];expanded.reserve(part.mesh.indices.size());
      const auto* m=part.mesh.geometryDeltaToModel;
      for(auto vertex:part.mesh.indices) {
        const auto& d=morph->second[vertex];
        Vec3 model{m[0]*d[0]+m[1]*d[1]+m[2]*d[2],m[3]*d[0]+m[4]*d[1]+m[5]*d[2],m[6]*d[0]+m[7]*d[1]+m[8]*d[2]};
        model=ApplyEsmRotation(Q211Mul(model,part.placement.scale),part.placement);
        const auto game=fo3anim::Point(headAttach,{model.x,model.y,model.z},true);
        expanded.push_back({game[0]/FO3_UNITS_PER_METRE,game[2]/FO3_UNITS_PER_METRE,-game[1]/FO3_UNITS_PER_METRE});
        for(float d:expanded.back())rig.facialRadius[channel]=std::max(rig.facialRadius[channel],std::abs(d));
      }
    }
    if(std::any_of(rig.facialDeltas.begin(),rig.facialDeltas.end(),[](const auto& d){return !d.empty();})) {
      rig.facialBind=rig.facialWork=bindExpanded;
      rig.facialIndices.assign(part.mesh.indices.begin(),part.mesh.indices.end());
    }
  }
#endif
  GpuObject gpu;
  if (!UploadCpuObject(part, centerX, centerY, floorZ, gpu))
    return false;
#if defined(FQ_ENABLE_VULKAN) && !defined(FO3_ACTOR_RUNTIME_HOST_TEST)
  if(fqvk::hooks.detail && deform&&!gpu.q236Indexed&&!bindExpanded.empty()){
    fqdetail::Levels levels;
    const bool head=!rig.facialBind.empty() || fo3appearance::HeadPart(actor.source,part.placement.modelPath);
    const bool distant=DistantActorsEnabled();
    if(!gpu.alphaBlend && (distant || (!gpu.alphaTest && !head)))
      levels=fqdetail::Build(fqdetail::Family::Actor,bindExpanded.data(),bindExpanded.size()/18,18,
        part.mesh.indices,true,part.mesh.skinned?&part.mesh.skinBoneIndices:nullptr,
        part.mesh.skinned?&part.mesh.skinBoneWeights:nullptr,distant);
    fqdetail::AppendExactActorIndices(levels,bindExpanded,part.mesh.indices);
    levels.actorPart=gpu.alphaBlend?fqdetail::ActorPart::Other:gpu.alphaTest?fqdetail::ActorPart::Cutout:
        head?fqdetail::ActorPart::Head:fqdetail::ActorPart::Body;
    fqvk::Detail(gpu.vao,levels);
  }
#endif
  gpu.q230NpcActor = true;
  rig.gpuIndex = actor.objects.size();
  if (deform) {
    std::vector<uint16_t> indices;
    std::vector<float> weights;
    indices.reserve(part.mesh.indices.size()*4);weights.reserve(part.mesh.indices.size()*4);
    if(!part.mesh.skinned && rig.rigidBone>=0) rig.bones={rig.rigidBone};
    for(uint32_t vertex:part.mesh.indices) for(size_t j=0;j<4;++j) {
      const size_t at=static_cast<size_t>(vertex)*4+j;
      const bool weighted=part.mesh.skinned && at<part.mesh.skinBoneIndices.size() && at<part.mesh.skinBoneWeights.size();
      indices.push_back(weighted ? part.mesh.skinBoneIndices[at] : 0);
      weights.push_back(weighted ? part.mesh.skinBoneWeights[at] : (rig.rigidBone>=0 && j==0 ? 1.0f : 0.0f));
    }
    if(QActorCreateSkin(gpu,rig.skin,indices,weights,rig.bones.size(),false,bindExpanded)) {
      // Retain only position triplets for weapon-hit skinning, not a duplicate VBO.
      rig.hitVertices.reserve(part.mesh.indices.size());
      for(uint32_t index:part.mesh.indices){const auto&v=part.positionsGame[index];rig.hitVertices.push_back({(v.x-centerX)/FO3_UNITS_PER_METRE,FLOOR_Y+(v.z-floorZ)/FO3_UNITS_PER_METRE,SCENE_FORWARD-(v.y-centerY)/FO3_UNITS_PER_METRE});}
      for(size_t v=0;v+2<rig.hitVertices.size();v+=3){
        std::array<float,7> regions{};
        for(size_t corner=0;corner<3;++corner)for(size_t j=0;j<4;++j){
          const auto* a=rig.skin.mapping.attributes.data()+(v+corner)*8;const size_t slot=size_t(a[4+j]);
          if(a[j]<=0||slot==0||slot>rig.skin.mapping.sources.size())continue;
          const int source=rig.skin.mapping.sources[slot-1];if(source<0||size_t(source)>=rig.bones.size())continue;
          const int bone=rig.bones[source];if(bone<0||size_t(bone)>=actor.skeleton.bones.size())continue;
          regions[size_t(fo3weapon::BoneRegion(actor.skeleton.bones[bone].name))]+=a[j];
        }
        rig.hitRegions.push_back(uint8_t(std::max_element(regions.begin(),regions.end())-regions.begin()));
      }
      rig.interactionBounds.resize(rig.skin.palette.size(),{{INFINITY,INFINITY,INFINITY},{-INFINITY,-INFINITY,-INFINITY}});
      for(size_t v=0;v<rig.hitVertices.size();++v) {
        const auto* attribute=rig.skin.mapping.attributes.data()+v*8;
        const auto include=[&](size_t slot){
          auto& bounds=rig.interactionBounds[slot];
          for(size_t c=0;c<3;++c){
            bounds.first[c]=std::min(bounds.first[c],rig.hitVertices[v][c]);
            bounds.second[c]=std::max(bounds.second[c],rig.hitVertices[v][c]);
          }
        };
        float sum=0;
        for(size_t j=0;j<4;++j)if(attribute[j]>0){
          sum+=attribute[j];
          include(size_t(attribute[4+j]));
        }
        if(sum<=1e-8f){rig.hasUnweighted=true;include(0);}
      }
      if(actor.rigs.empty()) {
        actor.runtime.authoredYaw=actor.runtime.yaw=actor.runtime.returnYaw=std::atan2(-rig.scenePlacement[4],-rig.scenePlacement[6]);
        actor.runtime.position={rig.scenePlacement[12],rig.scenePlacement[13],rig.scenePlacement[14]};
      }
      actor.rigs.push_back(std::move(rig));
    }
  }
  GpuObject bounds=gpu;
  if(deform && !actor.rigs.empty() && actor.rigs.back().gpuIndex==rig.gpuIndex) {
    if(actor.renderEnvelope.empty()) actor.renderEnvelope=fo3anim::ClipEnvelope(actor.skeleton,actor.clip);
    double bindRadius=0;
    for(const auto& vertex:part.positionsGame) {
      const auto local=fo3anim::Point(actor.rigs.back().inversePlacement,{vertex.x,vertex.y,vertex.z});
      bindRadius=std::max(bindRadius,std::sqrt(double(local[0])*local[0]+double(local[1])*local[1]+double(local[2])*local[2]));
    }
    // rig was moved into actor.rigs; use its stable, cached bone association.
    const auto& readyRig=actor.rigs.back();
    double radius=bindRadius;
    for(int bone:readyRig.bones) radius=std::max(radius,fo3anim::DeltaRadius(actor.skeleton,actor.renderEnvelope,bone,bindRadius));
    radius=radius*fo3anim::LinearNormBound(readyRig.placement)/FO3_UNITS_PER_METRE;
    const float x=(readyRig.placement[12]-centerX)/FO3_UNITS_PER_METRE;
    const float y=FLOOR_Y+(readyRig.placement[14]-floorZ)/FO3_UNITS_PER_METRE;
    const float z=SCENE_FORWARD-(readyRig.placement[13]-centerY)/FO3_UNITS_PER_METRE;
    if(!std::isfinite(radius)) {
      bounds.minX=bounds.minY=bounds.minZ=-1e30f;bounds.maxX=bounds.maxY=bounds.maxZ=1e30f;
    } else {
      const float r=static_cast<float>(radius)+0.01f;
      bounds.minX=std::min(bounds.minX,x-r);bounds.maxX=std::max(bounds.maxX,x+r);
      bounds.minY=std::min(bounds.minY,y-r);bounds.maxY=std::max(bounds.maxY,y+r);
      bounds.minZ=std::min(bounds.minZ,z-r);bounds.maxZ=std::max(bounds.maxZ,z+r);
    }
  }
  if(!actor.renderBoundsReady) { actor.renderBounds=bounds;actor.renderBoundsReady=true; }
  else {
    auto& a=actor.renderBounds;
    a.minX=std::min(a.minX,bounds.minX);a.maxX=std::max(a.maxX,bounds.maxX);
    a.minY=std::min(a.minY,bounds.minY);a.maxY=std::max(a.maxY,bounds.maxY);
    a.minZ=std::min(a.minZ,bounds.minZ);a.maxZ=std::max(a.maxZ,bounds.maxZ);
  }
  actor.objects.push_back(std::move(gpu));
  return true;
}

#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
// Only TRI-bearing head parts upload differential bind geometry. Body skinning
// continues to update bone palettes without rebuilding its vertices.
void Q230UpdateFacialPart(Q230ActorVisual& actor,Q230RigPart& rig) {
  FQ_PERF_SCOPE(Facial);
    const bool facialChanged=!rig.facialBind.empty()&&rig.facialPublished!=actor.facialWeights;
    if(facialChanged) {
      if(!fo3face::BlendExpanded(rig.facialBind,rig.facialDeltas,actor.facialWeights,rig.facialWork))return;
      if(!fo3face::UpdateDirections(rig.facialBind,rig.facialIndices,rig.facialWork))return;
      auto& object=actor.objects[rig.gpuIndex];
      if(object.skinMode) {
        glBindBuffer(GL_ARRAY_BUFFER,object.vbo);
        glBufferSubData(GL_ARRAY_BUFFER,0,rig.facialWork.size()*sizeof(float),rig.facialWork.data());
#ifdef FQ_ENABLE_VULKAN
        fqvk::DynamicMesh(object.vao,rig.facialWork.data(),rig.facialWork.size());
#endif
        glBindBuffer(GL_ARRAY_BUFFER,0);
      }else rig.skin.bind=rig.facialWork;
      rig.facialPublished=actor.facialWeights;
    }
    if(fqmotion::requested&&!rig.facialBind.empty()&&actor.objects[rig.gpuIndex].skinMode&&
       (facialChanged||!actor.objects[rig.gpuIndex].motionShape||actor.objects[rig.gpuIndex].motionShape->deformedPositions.empty())){
      auto& object=actor.objects[rig.gpuIndex];
      if(!object.motionShape)object.motionShape=std::make_shared<fqspacewarp::Drawable>();
      fqmotion::Positions(*object.motionShape,rig.facialWork.empty()?rig.facialBind:rig.facialWork);
    }
}
#endif

void Q230UpdateActor(Q230ActorVisual &actor) {
  FQ_PERF_SCOPE(Animation);
  if (actor.lastFrame == gStereoFrame || actor.rigs.empty()) return;
#if !defined(FO3_ACTOR_RUNTIME_HOST_TEST) || defined(FO3_NPC_SLEEP_HOST_TEST)
  // Keep the settled palette resident. Wake/corpse/appearance/MoveTo changes
  // invalidate lastFrame, so the first changed pose is still uploaded.
  if(actor.ragdollStarted&&actor.corpsePose&&actor.corpsePose->sleeping&&actor.lastFrame!=UINT64_MAX){actor.lastFrame=gStereoFrame;return;}
#endif
  actor.lastFrame=gStereoFrame;
  actor.poseReady=actor.liveBoxReady=false;
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
  if(fqperf::capture.recording&&actor.profiledAnimationFrame!=gStereoFrame) {
      actor.profiledAnimationFrame=gStereoFrame;++fqperf::capture.current.animated;
  }
#endif
  ++fqactor::npc.actors;
  const double elapsed=std::chrono::duration<double>(Fo3GameplayNow()-actor.animationStart).count();
  fo3anim::SampleTimings timings;
  const fo3furniture::Program* animatedFurniture=nullptr;
  {
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
  if(!actor.ragdollStarted)
#endif
  {
  int selected=int(actor.runtime.animation);
  if(selected<0||size_t(selected)>=actor.animations.size())selected=0;
  if(actor.animations[selected].tracks.empty())selected=0;
  const bool combatLayer=(actor.runtime.activity==fo3npc::Activity::Combat||actor.runtime.PackageWeaponReady())&&
      actor.runtime.equippedWeapon&&actor.runtime.animation!=fo3npc::Animation::Hit;
  if(combatLayer&&(selected==int(fo3npc::Animation::Attack)||selected==int(fo3npc::Animation::Reload)))
    selected=int(fo3npc::Animation::Aim);
  const bool crouch=actor.runtime.teammateSneak||(actor.runtime.activity==fo3npc::Activity::Package?actor.runtime.packageSneak:
    combatLayer&&actor.runtime.combatMovement==fo3npc::CombatAction::Cover&&actor.runtime.speed<.01f);
  if(crouch&&(selected==int(fo3npc::Animation::Idle)||selected==int(fo3npc::Animation::Aim)||selected==int(fo3npc::Animation::Walk))){
    const auto stance=selected==int(fo3npc::Animation::Walk)?fo3npc::Animation::CrouchWalk:fo3npc::Animation::CrouchIdle;
    if(!actor.animations[size_t(stance)].tracks.empty())selected=int(stance);
  }
  const bool locomotion=fo3npc::Locomotion(fo3npc::Animation(selected));
  if(selected!=actor.activeAnimation||(!locomotion&&!combatLayer&&actor.animationSerial!=actor.runtime.actionSerial)) {
    actor.animationSerial=actor.runtime.actionSerial;
    actor.blendFrom=actor.pose.local;actor.blendPrioritiesFrom=actor.basePriorities;actor.blendStart=elapsed;actor.activeAnimation=selected;
    fo3anim::BindClip(actor.skeleton,actor.animations[selected],actor.pose);
    if(actor.runtime.activity!=fo3npc::Activity::Combat)
      Q6H_LOGI("NPC ANIM actor=%08X clip=%s visual=%p frame=%llu",
          actor.source.refFormId,actor.animations[selected].name.c_str(),
          static_cast<const void*>(&actor),(unsigned long long)gStereoFrame);
  }
  const auto& clip=actor.animations[actor.activeAnimation].tracks.empty()?actor.clip:actor.animations[actor.activeAnimation];
  const double clipTime=actor.blendStart<0?elapsed:elapsed-actor.blendStart;
  double sampleTime=locomotion?actor.runtime.locomotionTime:clipTime;
  const double duration=std::max(0.f,clip.stop-clip.start);
  if(actor.runtime.activity==fo3npc::Activity::Dead)sampleTime=duration;
  if(actor.runtime.activity==fo3npc::Activity::Unconscious&&actor.runtime.animation==fo3npc::Animation::Death)
    sampleTime=std::min(sampleTime,duration);
  const auto& furniture=actor.runtime.furniture;
  const auto* slot=furniture.Selected();
  if(actor.runtime.speed>.01f&&!actor.runtime.packagePoseIdle)actor.responseIdle=0;
  const double responseNow=std::chrono::duration<double>(Fo3GameplayNow().time_since_epoch()).count();
  if(actor.runtime.scriptIdleUntil>=0&&responseNow>=actor.runtime.scriptIdleUntil){
    actor.responseIdle=0;actor.runtime.scriptIdleUntil=-1;
  }
  const auto responseClip=actor.responseClips.find(actor.responseIdle);
  const bool responsePose=actor.runtime.Alive()&&actor.runtime.activity!=fo3npc::Activity::Combat&&!actor.runtime.furniture.Active()&&actor.runtime.speed<.01f&&responseClip!=actor.responseClips.end()&&(actor.runtime.packagePoseIdle==actor.responseIdle||fo3npc::RetainsResponsePose(responseClip->second)||responseNow-actor.responseStarted<(responseClip->second.stop-responseClip->second.start)/responseClip->second.frequency);
  const auto* program=furniture.SelectedProgram();
  const bool furniturePose=!responsePose&&slot&&(slot->idleMarker||program)&&
      (furniture.phase==fo3furniture::Phase::Enter||furniture.phase==fo3furniture::Phase::Loop||furniture.phase==fo3furniture::Phase::Exit);
  if(responsePose){
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
    const double keyTime=(responseNow-actor.responseStarted)*responseClip->second.frequency+responseClip->second.start;
    if(gPlayerSession&&!actor.runtime.offScene&&!IsFo3LoadingVisible()){
      for(const auto& key:responseClip->second.textKeys){
        if(key.time<=actor.responseLastTime||key.time>keyTime||key.text.rfind("Sound: ",0)!=0)continue;
        const auto sound=fo3animsound::Resolve(gPlayerSession->player.Definitions().pipboy,key.text);
        if(!sound)continue;
        // Residents in other rooms of the same CELL still animate. An actor
        // sound key uses the emitter's distance, not a listener-wide effect.
        Q230ActorSound(actor,sound);
      }
    }
    actor.responseLastTime=keyTime;
#endif
    fo3anim::BindClip(actor.skeleton,responseClip->second,actor.pose);
    if(!fo3anim::Sample(actor.skeleton,responseClip->second,responseNow-actor.responseStarted,actor.pose,&timings,
      fo3anim::ControlsAccumulationRoot(responseClip->second)?fo3anim::RootPolicy::Furniture:fo3anim::RootPolicy::Locomotion))return;
  }else if(furniturePose){
    animatedFurniture=program;
    const auto& authored=slot->idleMarker?slot->idles[furniture.idleIndex].clip:furniture.phase==fo3furniture::Phase::Enter?program->enter:furniture.phase==fo3furniture::Phase::Exit?program->exit:program->loop;
    const double now=std::chrono::duration<double>(Fo3GameplayNow().time_since_epoch()).count();
    fo3anim::BindClip(actor.skeleton,authored,actor.pose);
    const auto root=!slot->idleMarker&&furniture.phase==fo3furniture::Phase::Loop?program->LoopRoot(furniture.retainedRoot):furniture.retainedRoot;
    const auto policy=slot->idleMarker?fo3anim::RootPolicy::Locomotion:
        furniture.phase==fo3furniture::Phase::Loop?program->loopPolicy:fo3anim::RootPolicy::Furniture;
    if(!fo3anim::Sample(actor.skeleton,authored,now-furniture.started,actor.pose,&timings,policy,&root))return;
  }else if(!fo3anim::Sample(actor.skeleton,clip,sampleTime,actor.pose,&timings)) return;
  actor.basePriorities=actor.pose.priorities;
  if(!responsePose&&!furniturePose&&actor.blendStart>=0&&elapsed-actor.blendStart<fo3npc::DialoguePolicy::BlendSeconds&&actor.blendFrom.size()==actor.pose.local.size()) {
    const float mix=float((elapsed-actor.blendStart)/fo3npc::DialoguePolicy::BlendSeconds);
    for(size_t i=0;i<actor.pose.local.size();++i) {
      auto& to=actor.pose.local[i];const auto& from=actor.blendFrom[i];
      for(int j=0;j<3;++j)to.translation[j]=from.translation[j]*(1-mix)+to.translation[j]*mix;
      float dot=0;for(int j=0;j<4;++j)dot+=from.rotation[j]*to.rotation[j];
      float norm=0;for(int j=0;j<4;++j){to.rotation[j]=from.rotation[j]*(1-mix)+(dot<0?-1:1)*to.rotation[j]*mix;norm+=to.rotation[j]*to.rotation[j];}
      norm=std::sqrt(norm);if(norm>1e-6f)for(auto& v:to.rotation)v/=norm;
      to.scale=from.scale*(1-mix)+to.scale*mix;
      // Keep an outgoing gait's leg ownership until its blend reaches the
      // standing pose. Use base-clip priorities, never a prior weapon overlay.
      if(i<actor.blendPrioritiesFrom.size())
        actor.pose.priorities[i]=std::max(actor.pose.priorities[i],actor.blendPrioritiesFrom[i]);
    }
    // Blending must preserve Sample()'s in-place accumulation-root invariant.
    // Otherwise a previous clip's root motion can leak back for the blend.
    if(actor.pose.accumulation>=0&&size_t(actor.pose.accumulation)<actor.pose.local.size())
      actor.pose.local[size_t(actor.pose.accumulation)]=fo3anim::Transform{};
    fo3anim::ComposePose(actor.skeleton,actor.pose);
  }
  if(combatLayer&&!furniturePose&&!responsePose&&
     (actor.runtime.PackageWeaponReady()||actor.runtime.action!=fo3npc::CombatAction::Flee||actor.runtime.reloadUntil>0)){
    const double now=std::chrono::duration<double>(Fo3GameplayNow().time_since_epoch()).count();
    fo3npc::LayerWeapon(actor.skeleton,actor.pose,actor.animations,actor.runtime,now,elapsed,actor.combatPose);
  }else{
    actor.combatPose.instance=0;actor.combatPose.selected=fo3npc::Animation::Count;
  }
  if(!furniturePose&&!actor.runtime.OwnsAuthoredMotion(responseNow))fo3anim::LookYaw(actor.skeleton,actor.pose,actor.headBone,actor.runtime.headYaw);
  }} // A corpse is driven by physics, never a resampled death animation.
  auto root=fo3anim::Identity();const float yaw=actor.runtime.yaw-actor.runtime.authoredYaw;
  root[0]=root[10]=std::cos(yaw);root[2]=-std::sin(yaw);root[8]=-root[2];
  if(!actor.rigs.empty()) {
    const auto& placement=actor.rigs[0].scenePlacement;const float x=placement[12],y=placement[13],z=placement[14];
    root[12]=actor.runtime.position[0]-root[0]*x-root[8]*z;
    root[13]=actor.runtime.position[1]-y;
    root[14]=actor.runtime.position[2]-root[2]*x-root[10]*z;
  }
  if(animatedFurniture&&!actor.rigs.empty()&&animatedFurniture->entryOrigin!=std::array<float,3>{}){
    const auto frame=fo3anim::Multiply(root,actor.rigs[0].scenePlacement);
    const auto corrected=animatedFurniture->Frame(frame);
    for(int axis=12;axis<15;++axis)root[axis]+=corrected[axis]-frame[axis];
  }
  actor.dialogueRoot=root;
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
  if(actor.ragdollStarted&&actor.corpsePose)fo3rag::ApplyPose(actor.skeleton,actor.pose,*actor.corpsePose);
#endif
  fqactor::npc.clip+=timings.clipUs;fqactor::npc.pose+=timings.skeletonUs;
  for(auto& rig:actor.rigs) {
    const auto started=fqopaque::Clock::now();
    { FQ_PERF_SCOPE(Palette);
    fqskin::Pack(rig.skin.palette[0],actor.dialogueRoot,actor.dialogueRoot);
    // Q229: the root/scene transform is invariant for all bones in this rig.
    // Multiply it once rather than once per palette slot. The per-bone
    // conjugation and authored KF pose are otherwise unchanged.
    const auto rootScene=fo3anim::Multiply(actor.dialogueRoot,rig.scenePlacement);
    for(size_t slot=0;slot<rig.skin.mapping.sources.size();++slot) {
      const int index=rig.skin.mapping.sources[slot];
      const int bone=index<static_cast<int>(rig.bones.size()) ? rig.bones[index] : -1;
      auto delta=actor.dialogueRoot;
      if(bone>=0){
        const auto posed=size_t(index)<rig.sceneToBone.size()
            ?fo3anim::Multiply(actor.pose.global[bone],rig.sceneToBone[index])
            :fo3anim::Multiply(actor.pose.delta[bone],rig.inverseScenePlacement);
        delta=fo3anim::Multiply(rootScene,posed);
      }
      // Uniform game->scene scale cancels in this conjugation; direction w=0.
      fqskin::Pack(rig.skin.palette[slot+1],delta,delta);
    }
    }
    fqactor::npc.bones+=fqopaque::Micros(started);
  }
  actor.poseReady=actor.skinPending=true;
}

// Combat rays, dialogue and interaction can all sample a pose before stereo
// preparation. Only the final visible pose needs to cross the GPU boundary.
void Q230PublishActor(Q230ActorVisual& actor) {
  if(!actor.renderVisible||!actor.skinPending)return;
  for(auto& rig:actor.rigs) {
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
    Q230UpdateFacialPart(actor,rig);
#endif
    { FQ_PERF_SCOPE(Upload);QActorUploadSkin(actor.objects[rig.gpuIndex],rig.skin,fqactor::npc,false); }
  }
  actor.skinPending=false;
}

static bool Q230ExtendRigBox(const Q230RigPart& rig,fqskin::PoseBox& box,float margin=0) {
  if(rig.interactionBounds.size()!=rig.skin.palette.size())return false;
  bool any=false;
  for(size_t slot=0;slot<rig.interactionBounds.size();++slot) {
    const auto& b=rig.interactionBounds[slot];
    if(b.first[0]==INFINITY&&b.second[0]==-INFINITY)continue;
    if(!box.Extend(rig.skin.palette[slot].data(),b.first,b.second,margin))return false;
    any=true;
  }
  return any;
}

static bool Q230CacheLiveBox(Q230ActorVisual& actor) {
  if(actor.liveBoxReady)return true;
  actor.liveBox={};
  for(const auto& rig:actor.rigs)if(!Q230ExtendRigBox(rig,actor.liveBox))return false;
  actor.liveBoxReady=!actor.rigs.empty();
  return actor.liveBoxReady;
}

#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
static bool Q230RagdollBounds(const Q230ActorVisual&,questrender::Bounds&);
#endif
bool Q230LiveBounds(Q230ActorVisual& actor,std::array<float,3>& lo,std::array<float,3>& hi) {
  if(actor.runtime.offScene)return false;
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
  questrender::Bounds physical;
  if(actor.ragdollStarted&&Q230RagdollBounds(actor,physical)){
    lo={physical.minX,physical.minY,physical.minZ};hi={physical.maxX,physical.maxY,physical.maxZ};
    return true;
  }
#endif
  Q230UpdateActor(actor);
  if(!Q230CacheLiveBox(actor))return false;
  lo=actor.liveBox.lo;hi=actor.liveBox.hi;
  return true;
}

#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
void Q230ActorHitReaction(uint32_t target,uint8_t region,float healthFractionLost) {
  if(!gPlayerSession||gPlayerSession->player.ActorHealth(target)<=0)return;
  const double now=std::chrono::duration<double>(
    Fo3GameplayNow().time_since_epoch()).count();
  for(auto& actor:gQ230NpcActors) {
    if(actor.source.refFormId!=target||actor.runtime.offScene||
       !actor.runtime.Alive()||now<actor.runtime.hitUntil)continue;
    // fo3weapon::Region is source geometry, never a guessed hit location.
    const size_t slot=fo3npc::HitRegionSlot(region);
    auto& s=actor.runtime;
    // A hit cannot indefinitely cancel a wind-up or restart a reload.
    // Let the original combat event finish; the damage and hostility still apply.
    if(!fo3npc::StrongHitCanStagger(s,healthFractionLost,now))return;
    std::array<bool,3> available{};
    for(size_t i=0;i<3;++i)available[i]=!actor.authoredHitClips[slot][i].tracks.empty();
    const int variant=fo3npc::HitVariant(available,s.hitSequence++);
    if(variant<0)return;
    const auto& clip=actor.authoredHitClips[slot][size_t(variant)];
    const double duration=(clip.stop-clip.start)/std::max(.01f,clip.frequency);
    if(!std::isfinite(duration)||duration<=0)return;
    actor.animations[size_t(fo3npc::Animation::Hit)]=clip;
    s.furniture.Clear();s.speed=0;
    // Outside combat the reaction may interrupt movement, not erase damage
    // attribution or a paused combat reload.
    s.hitUntil=now+std::min(std::clamp(duration,.08,1.5),
                             s.activity==fo3npc::Activity::Combat?.15:.35);
    s.nextStagger=s.hitUntil+.85;
    s.animation=fo3npc::Animation::Hit;++s.actionSerial;actor.lastFrame=UINT64_MAX;
    Q6H_LOGI("NPC HIT REACTION actor=%08X region=%u variant=%d duration=%.3f clip=%s",
      target,unsigned(region),variant,s.hitUntil-now,clip.name.c_str());
    return;
  }
}
#include "fo3-npc-combat-runtime.inc"
#endif
void Q230RenderNpcActors(bool alphaPass) {
  const auto drawStarted=fqopaque::Clock::now();
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
  const auto drawsBefore=fqgl::counters.draws;
#endif
  for (auto &actor : gQ230NpcActors) {
    if(!actor.renderVisible) continue;
    for (size_t objectIndex=0;objectIndex<actor.objects.size();++objectIndex) {
      auto& object=actor.objects[objectIndex];
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
      // Weapon visuals are already flagged during the original WEAP upload.
      // Avoid repeatedly traversing every weapon's GPU-index vector for every
      // body part in both eyes; the dedicated weapon renderer handles them.
      if(object.physicalWeapon)continue;
#endif
      if (object.alphaBlend != alphaPass)
        continue;
      if (object.zBufferTestQ1200)
        glEnable(GL_DEPTH_TEST);
      else
        glDisable(GL_DEPTH_TEST);
      glDepthMask(object.zBufferWriteQ1200 ? GL_TRUE : GL_FALSE);
      if (alphaPass) {
        glEnable(GL_BLEND);
        glBlendFunc(Q1150BlendFactor(object.alphaSourceBlend, true),
                    Q1150BlendFactor(object.alphaDestBlend, false));
      }
#if defined(FQ_ENABLE_VULKAN) && !defined(FO3_ACTOR_RUNTIME_HOST_TEST)
      fqrender::DetailScope actorDetail(actor.geometryTier);
#endif
      DrawSceneObject(object);
    }
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
    Q230RenderWeapon(actor,alphaPass);
#endif
  }
  fqactor::npc.draw+=fqopaque::Micros(drawStarted);
#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
  if(fqperf::capture.recording)fqperf::capture.current.npcDraws+=fqgl::counters.draws-drawsBefore;
#endif
}

#ifndef FO3_ACTOR_RUNTIME_HOST_TEST
void Q230PlayPackageIdle(Q230ActorVisual& actor,uint32_t idle,uint32_t packageFlags){
  // Preserve the active voice token so its next update does not immediately
  // replace this package action. A genuinely new response still takes over.
  actor.runtime.scriptIdleUntil=-1;
  actor.responseIdle=idle;actor.responseLastTime=-1;actor.runtime.packagePoseIdle=idle;
  actor.responseStarted=std::chrono::duration<double>(Fo3GameplayNow().time_since_epoch()).count();actor.lastFrame=UINT64_MAX;
  const auto clip=actor.responseClips.find(idle);
  const auto& packages=gPlayerSession->player.Definitions().pipboy.packages;
  const auto package=packages.find(actor.aiPackage);
  const double duration=clip!=actor.responseClips.end()&&clip->second.frequency>0&&clip->second.stop>clip->second.start?
      (clip->second.stop-clip->second.start)/clip->second.frequency:0.;
  if(package!=packages.end()&&package->second.procedureIdles[1]==idle){
    actor.runtime.packageEndIdle=idle;
    actor.runtime.packageEndIdleUntil=actor.responseStarted+duration;
  }
  if(clip==actor.responseClips.end()){
    actor.responseIdle=actor.runtime.packagePoseIdle=0;
    Q6H_LOGW("PACKAGE IDLE UNAVAILABLE actor=%08X idle=%08X",actor.source.refFormId,idle);
    return;
  }
  actor.runtime.authoredMotionUntil=((packageFlags&4)||fo3anim::ControlsAccumulationRoot(clip->second))?
    actor.responseStarted+duration:0;
}
void Q230DialogueResponseAnimation(Q230ActorVisual& actor,const fo3dialogue::Session& session){
  if(session.phase!=fo3dialogue::Phase::Speaking||(actor.responseToken==session.audioToken&&actor.responseInfo==session.info))return;
  actor.responseToken=session.audioToken;actor.responseInfo=session.info;const auto* info=session.Current(gPlayerSession->player.Definitions().pipboy);
  const auto idle=info&&session.response<info->responses.size()?info->responses[session.response].speakerAnimation:0;
  const double now=std::chrono::duration<double>(Fo3GameplayNow().time_since_epoch()).count();
  if(fo3npc::SelectResponseAnimation(actor,idle,now))actor.lastFrame=UINT64_MAX;
  if(idle&&!actor.responseClips.count(idle))Q6H_LOGI("DIALOGUE IDLE UNAVAILABLE actor=%08X idle=%08X",actor.source.refFormId,idle);
}
#endif
