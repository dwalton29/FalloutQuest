#include "npc/fo3-npc-combat.h"
#include "npc/fo3-npc-combat-assets.h"
#include "weapons/fo3-weapon-hit.h"
#include "dialogue/fo3-dialogue-conditions.h"
#include <cassert>
#include <cstring>
#include <iostream>
#include <fstream>
#include <unistd.h>
#include <zlib.h>
using namespace fo3player;
static Catalog Fixture(bool finite=true) {
  Catalog c;c.initial.baseHealth=100;c.initial.special.fill(1);c.weapons.skillBase=1;c.weapons.conditionBase=1;
  Item w;w.formId=10;w.kind=ItemKind::Weapon;w.name="Authored weapon";w.maxCondition=100;
  auto& d=w.weapon;d.valid=true;d.animation=3;d.ammo=11;d.clip=3;d.ammoUse=1;d.pellets=1;d.damage=20;d.shotsPerSecond=4;d.flags2=finite?2:0;
  c.items[10]=w;Item ammo;ammo.formId=11;ammo.kind=ItemKind::Ammo;ammo.name="Ammo";c.items[11]=ammo;
  Item armour;armour.formId=12;armour.kind=ItemKind::Armour;armour.bipedMask=4;c.items[12]=armour;c.weapons.armourDR[12]=50;
  for(uint32_t ref:{100,101}){c.references[ref].base=ref+100;c.pipboy.targets[ref].base=ref+100;c.pipboy.targets[ref].cell=1;
    c.weapons.actors[ref+100].health=100;
    auto& inventory=c.actorInventories[ref+100];inventory.entries={{10,0,1,1,1,false},{11,0,4,1,1,false},{12,0,1,1,1,false}};
    auto& actor=c.pipboy.dialogueActors[ref+100];actor.aiData.resize(20);actor.aiData[0]=1;actor.aiData[1]=3;actor.aiData[14]=1;actor.factions[500+ref]=0;
  }
  c.pipboy.packages[77].type=6;c.weapons.relations[600][601]=1;return c;
}
static void ScriptedCombatStop(){
  auto c=Fixture();for(uint32_t ref:{100,101}){c.actorPlacements[ref].base=ref+100;c.actorPlacements[ref].cell=1;}
  c.pipboy.formNames["actorref"]=100;c.pipboy.formNames["otherref"]=101;
  Player p(c);std::string error;fo3pipdata::ResultScript script;fo3script::Action action;
  assert(p.SetActorHostile(100,PlayerRef)&&p.SetActorHostile(101,100));
  script.source="ActorRef.StopCombat";
  assert(p.PreviewDialogueResult(script,error)&&p.Snapshot().actors.at(100).hostile==PlayerRef&&!p.PollScriptAction(action));
  assert(p.ExecuteDialogueResult(script,error)&&p.Snapshot().actors.at(100).hostile==0&&p.Snapshot().actors.at(101).hostile==100);
  assert(p.PollScriptAction(action)&&action.kind==fo3script::ActionKind::StopCombat&&action.reference==100&&!p.PollScriptAction(action));
  assert(p.SetActorHostile(100,PlayerRef));
  script.source="ActorRef.StopCombat\nActorRef.SetAV NotAnActorValue 1";
  assert(!p.ExecuteDialogueResult(script,error)&&p.Snapshot().actors.at(100).hostile==PlayerRef&&!p.PollScriptAction(action));
  script.source="StopCombat";assert(p.ExecuteDialogueResult(script,error,100)&&p.Snapshot().actors.at(100).hostile==0);
  assert(p.PollScriptAction(action)&&action.reference==100);
  script.source="player.StopCombat";assert(!p.ExecuteDialogueResult(script,error));
  const auto save="/tmp/fq-script-stop-combat-"+std::to_string(getpid());assert(p.Save(save,error));
  Player restored(c);assert(restored.Restore(save,error));unlink(save.c_str());assert(restored.Snapshot().actors.at(100).hostile==0&&restored.Snapshot().actors.at(101).hostile==100);
}
static void ScriptedMemberships(){
  using namespace fo3npc;auto c=Fixture();
  for(uint32_t ref:{100,101}){c.actorPlacements[ref].base=ref+100;c.actorPlacements[ref].cell=1;}
  c.pipboy.dialogueActors[PlayerBase].factions[600]=0;
  for(uint32_t faction:{600,601,602})c.factionFlags[faction]=0;
  c.weapons.relations[602][601]=1;c.pipboy.dialogueActors[200].factions.clear();
  c.pipboy.formNames["soldier"]=100;c.pipboy.formNames["battlefaction"]=602;
  c.references[90].valid=true;c.references[90].ownership={602,0,0,true,true};
  Player p(c);std::string error;fo3pipdata::ResultScript script;
  script.source="soldier.AddToFaction BattleFaction 0";
  assert(Relationship(p,100,101)==Reaction::Neutral);
  assert(p.PreviewDialogueResult(script,error)&&p.ActorFactionRank(100,602)==-1);
  assert(p.ExecuteDialogueResult(script,error)&&p.ActorFactionRank(100,602)==0);
  assert(Relationship(p,100,101)==Reaction::Enemy&&Acquires(AI(c.pipboy,200),Relationship(p,100,101)));
  assert(p.ActorFactionRank(101,602)==-1&&c.pipboy.dialogueActors.at(200).factions.empty());
  script.source="if soldier.GetInFaction BattleFaction && soldier.GetFactionRank BattleFaction == 0\nRewardKarma 1\nendif";
  assert(p.ExecuteDialogueResult(script,error)&&p.Snapshot().karma==1);
  fo3dialogue::Context context;context.player=&p;context.speaker.reference=100;context.speaker.base=200;
  fo3pipdata::Condition condition;condition.function=71;condition.a=602;condition.value=1;
  assert(fo3dialogue::Conditions({condition},context,error));
  assert(!p.ResolveOwnership(90).permitted);
  script.source="player.addfac BattleFaction 1";assert(p.ExecuteDialogueResult(script,error)&&p.ResolveOwnership(90).permitted);
  auto file="/tmp/fq-memberships-"+std::to_string(getpid());assert(p.Save(file,error));Player restored(c);assert(restored.Restore(file,error));
  assert(restored.ActorFactionRank(100,602)==0&&restored.ResolveOwnership(90).permitted&&Relationship(restored,100,101)==Reaction::Enemy);
  script.source="soldier.RemoveFromFaction BattleFaction";assert(restored.ExecuteDialogueResult(script,error));
  assert(Relationship(restored,100,101)==Reaction::Neutral&&restored.ActorFactions(100)->empty());
  assert(restored.Save(file,error));Player empty(c);assert(empty.Restore(file,error)&&empty.ActorFactions(100)->empty());unlink(file.c_str());
  const auto revision=empty.Revision();script.source="soldier.addfac BattleFaction 0\nUnsupportedEffect";
  assert(!empty.ExecuteDialogueResult(script,error)&&empty.Revision()==revision&&empty.ActorFactionRank(100,602)==-1);
}
static void CorpsePersistence(){
 auto c=Fixture();Player player(c);ActorState state;state.cell=1;state.position={100,200,300};assert(player.UpdateActor(100,state));
 CorpsePose pose;pose.model="Characters/OriginalSkeleton.nif";pose.sleeping=true;
 std::array<float,16> identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};pose.bones={{"Pelvis",identity},{"Spine",identity}};pose.bones[1].global[14]=20;
 assert(!player.SetCorpsePose(100,pose));assert(player.ApplyWeaponHit(10,100,1000));assert(player.ActorHealth(100)==0);
 auto before=player.Snapshot();const auto packageRevision=player.PackageRevision();assert(player.SetCorpsePose(100,pose)&&player.PackageRevision()==packageRevision);assert(!before.actors.at(100).corpse);
 const auto revision=player.Revision();assert(player.SetCorpsePose(100,pose)&&player.Revision()==revision);
 const auto savedPose=player.Snapshot().actors.at(100).corpse;state.dead=true;state.position[0]+=10;assert(player.UpdateActor(100,state));assert(player.Snapshot().actors.at(100).corpse==savedPose);
 auto invalid=pose;invalid.bones[0].global[0]=NAN;assert(!player.SetCorpsePose(100,invalid));invalid=pose;invalid.bones[0].global[4]=.5f;assert(!player.SetCorpsePose(100,invalid));invalid=pose;invalid.bones[1].name=invalid.bones[0].name;assert(!player.SetCorpsePose(100,invalid));
 const auto path="/tmp/fq-ragdoll-save-"+std::to_string(getpid());std::string error;assert(player.Save(path,error));Player restored(c);if(!restored.Restore(path,error))std::cerr<<error<<std::endl;assert(restored.Restore(path,error));assert(*restored.Snapshot().actors.at(100).corpse==pose&&restored.ActorHealth(100)==0);
 auto immutable=restored.Snapshot();pose.sleeping=false;pose.bones[1].global[12]=10;assert(restored.SetCorpsePose(100,pose));assert(immutable.actors.at(100).corpse->sleeping&&immutable.actors.at(100).corpse->bones[1].global[12]==0);
 assert(restored.Save(path,error));Player returned(c);assert(returned.Restore(path,error)&&*returned.Snapshot().actors.at(100).corpse==pose);
 // Corrupt a persisted transform with a correct CRC: reject atomically.
 std::ifstream f(path,std::ios::binary);std::vector<uint8_t> bytes(std::istreambuf_iterator<char>(f),{});f.close();
 auto put=[&](size_t at,uint32_t n){for(int k=0;k<4;++k)bytes[at+k]=uint8_t(n>>(8*k));};put(bytes.size()-4,0x7fc00000);put(16,crc32(0,bytes.data()+20,bytes.size()-20));std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());out.close();const auto unchanged=returned.Revision();assert(!returned.Restore(path,error)&&returned.Revision()==unchanged&&*returned.Snapshot().actors.at(100).corpse==pose);unlink(path.c_str());
}
static void ScriptedRelationsAndEssential(){
  using namespace fo3npc;auto c=Fixture();c.factionFlags[600]=0;c.factionFlags[601]=0;
  c.pipboy.formNames["fa"]=600;c.pipboy.formNames["fb"]=601;c.pipboy.formNames["baseactor"]=200;
  c.pipboy.targets[102].base=200;c.pipboy.targets[102].cell=1;c.references[102].base=200;
  for(uint32_t reference:{100,102})c.actorPlacements[reference]=c.pipboy.targets.at(reference);
  Player p(c);p.RegisterOriginalActors();std::string error;
  auto run=[&](const char* source){fo3pipdata::ResultScript script;script.source=source;return p.ExecuteDialogueResult(script,error);};
  auto relation=[&](uint32_t a,uint32_t b){return Relationship(p.Definitions(),a,b,{},{},&p.Snapshot().factionRelations);};
  assert(relation(200,201)==Reaction::Enemy);
  assert(run("SetEnemy fa fb 1 0")&&relation(200,201)==Reaction::Neutral&&relation(201,200)==Reaction::Enemy);
  assert(run("SetAlly fa fb 0 1")&&relation(200,201)==Reaction::Ally&&relation(201,200)==Reaction::Friend);
  assert(run("SetEnemy fa fa 1 1")&&relation(200,200)==Reaction::Neutral);
  assert(c.weapons.relations.at(600).at(601)==1);
  assert(run("SetEssential baseactor 2")&&p.Essential(100)&&p.Essential(102));
  assert(p.ApplyWeaponHit(10,100,1000)&&p.ActorHealth(100)==0&&p.ActorKnockedOut(100));
  bool dead=true;assert(p.ActorDeathState(100,dead)&&!dead);
  assert(run("SetEssential baseactor -1")&&!p.Essential(100)&&!p.Essential(102));
  assert(p.ApplyWeaponHit(10,102,1000)&&p.ActorHealth(102)==0);
  assert(run("SetEssential baseactor 1")&&p.ActorHealth(102)==0);
  const auto revision=p.Revision();assert(!run("SetEssential baseactor 0\nSetEnemy fa baseactor")&&p.Revision()==revision&&p.Essential(100));
  auto file="/tmp/fq-scripted-ai-"+std::to_string(getpid());assert(p.Save(file,error));Player restored(c);assert(restored.Restore(file,error));unlink(file.c_str());
  assert(restored.Essential(100)&&restored.ActorHealth(100)==0&&restored.ActorKnockedOut(100)&&restored.ActorHealth(102)==0);
  assert(restored.Snapshot().actors.at(102).dead&&!restored.ActorKnockedOut(102));
  assert(restored.Snapshot().factionRelations==p.Snapshot().factionRelations);
  restored.AdvanceActorRecovery(c.essentialDeathTime);
  assert(!restored.ActorKnockedOut(100)&&std::fabs(restored.ActorHealth(100)-100*c.essentialRecoverFraction)<.001f);
  assert(restored.ActorHealth(102)==0&&restored.ActorDeathState(102,dead)&&dead);
}
static void ScriptedNotes(){
  auto c=Fixture();c.items[400].formId=400;c.items[400].kind=ItemKind::Note;c.items[400].name="Authored note";
  c.pipboy.notes[400].type=1;c.pipboy.notes[400].text="Original fixture text";c.pipboy.formNames["authorednote"]=400;
  Player p(c);std::string error;fo3pipdata::ResultScript body;body.source="Player.AddNote AuthoredNote";
  assert(p.PreviewDialogueResult(body,error)&&p.ItemCount(400)==0);
  assert(p.ExecuteDialogueResult(body,error)&&p.ItemCount(400)==1);
  ScriptItemNotice notice;assert(p.PollScriptItemNotice(notice)&&notice.form==400&&notice.count==1);
  const bool repeat=p.ExecuteDialogueResult(body,error);const auto count=p.ItemCount(400);const bool notified=p.PollScriptItemNotice(notice);
  if(!repeat||count!=1||notified)std::cerr<<"AddNote repeat="<<repeat<<" count="<<count<<" notified="<<notified<<" error="<<error<<std::endl;
  assert(repeat&&count==1&&!notified);
  auto file="/tmp/fq-addnote-"+std::to_string(getpid());assert(p.Save(file,error));Player restored(c);assert(restored.Restore(file,error));unlink(file.c_str());
  assert(restored.ItemCount(400)==1&&restored.Definitions().pipboy.notes.at(400).text=="Original fixture text");
  assert(restored.ExecuteDialogueResult(body,error)&&restored.ItemCount(400)==1&&!restored.PollScriptItemNotice(notice));
  body.source="Player.AddNote AuthoredNote\nPlayer.RemoveItem UnknownItem 1";const auto revision=p.Revision();
  assert(!p.ExecuteDialogueResult(body,error)&&p.Revision()==revision&&p.ItemCount(400)==1);
}
static void ScriptPlacementsSurviveFinalization(){
  fo3pipdata::Definitions d;d.targets[300].cell=2;d.targets[301].cell=2;
  std::vector<uint8_t> script={'S','C','R','O',4,0,44,1,0,0};
  fo3pipdata::Decode(d,"SCPT",500,0,script,0,0,0);fo3pipdata::Finalize(d);
  assert(d.targets.count(300)&&!d.targets.count(301));
}
static void ScriptedActorMovement(){
  auto c=Fixture();c.actorPlacements[100].base=200;
  auto& marker=c.pipboy.targets[300];marker.cell=2;marker.x=100;marker.y=200;marker.z=300;marker.rz=1.25f;
  c.pipboy.formNames["actorref"]=100;c.pipboy.formNames["destmarker"]=300;
  Player p(c);std::string error;ActorState initial;initial.cell=1;initial.position={1,2,3};initial.package=77;
  assert(p.UpdateActor(100,initial));
  fo3pipdata::ResultScript body;body.source="ActorRef.MoveTo DestMarker 10 -20 30";
  assert(p.PreviewDialogueResult(body,error));assert(p.Snapshot().actors.at(100).cell==1&&!p.ScriptActorMoveEpoch(100));
  auto plan=p.PrepareDialogueTransaction(body,{},error);assert(plan&&p.CommitScriptTransaction(*plan));
  auto moved=p.Snapshot().actors.at(100);assert(moved.cell==2&&moved.world==0&&moved.yaw==-1.25f&&moved.package==77);
  assert((moved.position==std::array<float,3>{110,180,330})&&p.ScriptActorMoveEpoch(100));
  assert(p.RollbackScriptTransaction(*plan));assert(p.Snapshot().actors.at(100).cell==1&&!p.ScriptActorMoveEpoch(100));
  assert(p.ExecuteDialogueResult(body,error));const auto epoch=p.ScriptActorMoveEpoch(100);
  auto file="/tmp/fq-moveto-"+std::to_string(getpid());assert(p.Save(file,error));Player restored(c);assert(restored.Restore(file,error));unlink(file.c_str());
  assert(restored.Snapshot().actors.at(100).position==moved.position&&!restored.ScriptActorMoveEpoch(100));
  body.source="ActorRef.MoveToMarker DestMarker";assert(p.ExecuteDialogueResult(body,error)&&p.ScriptActorMoveEpoch(100)>epoch);
  body.source="ActorRef.MoveTo DestMarker\nPlayer.RemoveItem UnknownItem 1";
  const auto revision=p.Revision();assert(!p.ExecuteDialogueResult(body,error)&&p.Revision()==revision);
  const auto npcPosition=p.Snapshot().actors.at(100).position;
  assert(!p.MoveActorTo(100,0x14,{})); // Moving an NPC to the tracked player still requires its own adapter.
  assert(p.MoveActorTo(fo3player::PlayerRef,300,{}));
  const auto& arrival=p.Snapshot().playerMove;
  assert(arrival.pending&&arrival.marker==300&&arrival.cell==2&&arrival.rotation[2]==marker.rz);
  assert((arrival.position==std::array<float,3>{100,200,300}));
  assert(p.Snapshot().actors.at(100).position==npcPosition);
  fo3npc::RuntimeState runtime;runtime.position={1,2,3};runtime.navigationDoor=1;runtime.xtelDoor=2;runtime.nextPath=20;
  runtime.Relocate({4,5,6},1.25f,false);assert(runtime.offScene&&runtime.xtelDoor==0&&runtime.navigationDoor==0&&runtime.nextPath==0);
  assert((runtime.position==std::array<float,3>{4,5,6})&&runtime.returnYaw==1.25f);
  runtime.Relocate({1,2,3},0,true);assert(!runtime.offScene);
}
static void StateAndPerception() {
  using namespace fo3npc;RuntimeState s;s.activity=Activity::Package;s.package=77;s.position={1,2,3};s.speed=2;
  s.BeginDialogue();assert(s.activity==Activity::Dialogue&&s.speed==0);s.BeginCombat(101);
  assert(s.activity==Activity::Combat&&!s.CanTalk()&&!s.dialogue&&s.suspendedPackage==77);
  s.EndCombat();assert(s.activity==Activity::Package&&s.package==77&&s.position[0]==1);
  s.BeginCombat(101);s.Die(2);assert(s.activity==Activity::Dying&&!s.Alive()&&!s.CanTalk()&&s.combatTarget==0);
  s.BeginDialogue();assert(!s.dialogue);s.BeginCombat(100);assert(s.activity==Activity::Dying);
  assert(fo3weapon::BoneRegion("Bip01 Head")==fo3weapon::Region::Head&&fo3weapon::BoneRegion("Bip01 L Forearm")==fo3weapon::Region::LeftArm&&fo3weapon::BoneRegion("Bip01 R Calf")==fo3weapon::Region::RightLeg&&fo3weapon::BoneRegion("CreatureLeg")==fo3weapon::Region::Unknown);
  auto c=Fixture();auto ai=AI(c.pipboy,200);assert(ai.valid&&ai.aggression==1&&ai.confidence==3);
  assert(Relationship(c,200,201)==Reaction::Enemy&&Acquires(ai,Reaction::Enemy)&&!Acquires(ai,Reaction::Ally)&&!Acquires(ai,Reaction::Neutral));
  ai.aggression=2;assert(Acquires(ai,Reaction::Neutral)&&!Acquires(ai,Reaction::Friend));
  ai.aggression=0;assert(!Acquires(ai,Reaction::Enemy));assert(Assists(ai,Reaction::Ally)&&!Assists(ai,Reaction::Neutral));
  fo3pipdata::PackageDefinition defensive;assert(!Defensive(&defensive)&&!Defensive(nullptr));defensive.flags=1u<<22;assert(Defensive(&defensive));defensive.flags=1u<<26;assert(!Defensive(&defensive));
  c.pipboy.dialogueActors[200].aiData.resize(19);assert(!AI(c.pipboy,200).valid);
  s={};s.BeginCombat(0x14);
  assert(MayPlayHitReaction(s));
  assert(!StrongHitCanStagger(s,.04f,1)&&StrongHitCanStagger(s,.20f,1));
  s.nextStagger=2;
  assert(!StrongHitCanStagger(s,.20f,1.99)&&StrongHitCanStagger(s,.20f,2));
  s.pendingAttack=true;assert(!MayPlayHitReaction(s));
  s.pendingAttack=false;s.reloadUntil=2.5;assert(!MayPlayHitReaction(s));
  s.reloadUntil=0;assert(MayPlayHitReaction(s));
  s.activity=Activity::Package;s.pendingAttack=true;assert(MayPlayHitReaction(s));
  s={};s.BeginCombat(101);auto d=c.items.at(10).weapon;
  assert(FireReady(s,d,1)&&!FireReady(s,d,1.1)&&FireReady(s,d,1.25));s.reloadUntil=5;assert(!FireReady(s,d,8));s.reloadUntil=0;
  assert(FireReady(s,d,9)&&!FireReady(s,d,9));
  c.npcCombatSettings={{"fConfidenceCautious",.375f},{"fConfidenceAverage",.1875f},{"fConfidenceBrave",.0375f}};
  for(uint8_t confidence=0;confidence<=4;++confidence){
    ai.confidence=confidence;
    assert(ShouldFlee(ai,c,100,100,true)==(confidence==0));
    assert(ShouldFlee(ai,c,100,100,false)==(confidence<=2));
    assert(ShouldFlee(ai,c,1,100,true)==(confidence<4));
    assert(!ShouldFlee(ai,c,0,100,false));
  }
  ai.confidence=2;assert(ShouldFlee(ai,c,100,100,true,.15f)&&!ShouldFlee(ai,c,100,100,true,.3f));
  ai.confidence=2;assert(!ShouldFlee(ai,c,20,100,true)&&ShouldFlee(ai,c,18,100,true));
  fo3weapon::Definitions::CombatStyle burst;burst.valid=true;burst.fireMin=burst.fireMax=1;burst.pauseMin=burst.pauseMax=2;burst.delayMin=burst.delayMax=1;
  s={};s.BeginCombat(101);
  assert(FireReady(s,d,1,&burst)&&FireReady(s,d,1.25,&burst));
  assert(!FireReady(s,d,2,&burst)&&s.burstWaitUntil==4);
  assert(!FireReady(s,d,3.99,&burst)&&FireReady(s,d,4,&burst));
  s.EndCombat();s.BeginCombat(101);assert(s.burstUntil==0&&s.burstWaitUntil==0);
}
static void CombatAssetCandidates() {
  auto c=Fixture();
  Fo3NpcActorQ230 npc;npc.refFormId=100;npc.baseFormId=200;
  auto addSource=[&](uint32_t form,const char* type){
    Fo3NpcVisualItemQ230 item;
    item.formId=form;item.count=1;item.recordType=type;
    npc.inventory.push_back(std::move(item));
  };
  addSource(10,"WEAP");
  addSource(301,"LVLI");
  addSource(302,"LVLI");
  fo3player::Item ranged=c.items.at(10);ranged.formId=20;c.items[20]=ranged;
  c.lootLists[301].valid=true;c.lootLists[301].entries.push_back({302,0,1,1,1,false});
  c.lootLists[302].valid=true;c.lootLists[302].entries.push_back({20,0,1,1,1,false});
  c.lootLists[302].entries.push_back({301,0,1,1,1,false}); // Cycle must terminate.
  const auto forms=fo3npc::CombatWeaponCandidates(npc,c);
  assert(forms.size()==2&&forms[0]==10&&forms[1]==20);
  assert(fo3npc::CombatWeaponCandidates(npc,c,1).size()==1);
  assert(fo3npc::HitRegionSlot(0)==1&&fo3npc::HitRegionSlot(1)==0&&
         fo3npc::HitRegionSlot(6)==5);
  const std::array<bool,3> all{true,true,true},partial{false,true,true},none{};
  assert(fo3npc::HitVariant(all,0)==0&&fo3npc::HitVariant(all,1)==1&&
         fo3npc::HitVariant(all,2)==2&&fo3npc::HitVariant(all,3)==0);
  assert(fo3npc::HitVariant(partial,0)==1&&fo3npc::HitVariant(partial,2)==2&&
         fo3npc::HitVariant(none,1)==-1);
}
static void InventoryDamagePersistence(bool finite) {
  auto c=Fixture(finite);Player p(c);assert(p.PrepareActorInventory(100)&&p.PrepareActorInventory(101));
  const auto id=p.ContainerContents(100)->at(0).id;assert(!p.FireActorWeapon(100,id));assert(p.EquipActorWeapon(100,id));
  assert(p.ReloadActorWeapon(100,id)&&p.ActorWeapon(100)->loadedRounds==3);
  assert(p.ContainerContents(100)->at(1).count==(finite?1:4));
  for(int i=0;i<3;++i)assert(p.FireActorWeapon(100,id));assert(!p.FireActorWeapon(100,id));
  assert(p.ReloadActorWeapon(100,id)&&p.ActorWeapon(100)->loadedRounds==(finite?1:3));
  assert(p.DamageResistance(101)==50&&p.ApplyAttack(100,10,101,20)&&p.ActorHealth(101)==90);
  assert(p.Snapshot().actors.at(101).hostile==100);
  const float before=p.Health();assert(p.ApplyAttack(100,10,0x14,20)&&p.Health()==before-20);
  assert(!p.ApplyAttack(100,10,100,20)&&!p.ApplyAttack(100,10,101,NAN));
  c.weapons.actors[201].flags=2;c.actorPlacements[101]=c.pipboy.targets.at(101);
  Player essential(c);essential.RegisterOriginalActors();assert(essential.PrepareActorInventory(101));
  assert(essential.SetIgnoreCrime(101,true));
  assert(essential.ApplyAttack(0x14,10,101,20)&&essential.ActorHealth(101)==90);
  assert(essential.Snapshot().actors.at(101).hostile==0x14); // IgnoreCrime does not remove direct self-defence.
  assert(essential.ApplyAttack(0x14,10,101,10000)&&essential.ActorHealth(101)==0&&essential.ActorKnockedOut(101)&&!essential.CanLootContainer(101));
  assert(essential.Snapshot().actors.at(101).hostile==0);
  ActorState a=p.Snapshot().actors.at(100);a.position={123,456,789};a.yaw=.7f;a.package=77;a.sequence=4;a.packageWaitSeconds=7.5f;
  assert(p.UpdateActor(100,a));a.position[1]=NAN;assert(!p.UpdateActor(100,a));a=p.Snapshot().actors.at(100);a.packageWaitSeconds=-1;assert(!p.UpdateActor(100,a));
  const std::string path="/tmp/fq-npc-combat-"+std::to_string(getpid());std::string error;assert(p.Save(path,error));
  Player restored(c);assert(restored.Restore(path,error));assert(restored.ActorWeapon(100)->id==id&&restored.Snapshot().actors.at(100).position[0]==123&&restored.ActorHealth(101)==90&&restored.Snapshot().actors.at(100).packageWaitSeconds==7.5f);
  { // Migrate the initial v7 actor extension without lifecycle flags.
    std::ifstream f(path,std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});f.close();
    const size_t start=bytes.size()-112-20-8-4-8; // v12 quest extension and empty v13 ownership table follow actor/calendar payload
    std::vector<uint8_t> legacy(bytes.begin(),bytes.begin()+start);
    for(size_t i=0;i<2;++i)legacy.insert(legacy.end(),bytes.begin()+start+i*56,bytes.begin()+start+i*56+48);
    auto put=[&](size_t at,uint32_t n){for(int i=0;i<4;++i)legacy[at+i]=(n>>(8*i))&255;};put(4,7);put(12,legacy.size()-20);put(16,crc32(0,legacy.data()+20,legacy.size()-20));
    std::ofstream out(path,std::ios::binary);out.write((const char*)legacy.data(),legacy.size());out.close();
    Player v7(c);assert(v7.Restore(path,error)&&v7.ActorWeapon(100)->id==id&&v7.Snapshot().actors.at(100).position[0]==123);
  }
  { // Revision 8 retained lifecycle but had no package-wait duration.
    assert(p.Save(path,error));std::ifstream f(path,std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});f.close();
    const size_t start=bytes.size()-112-20-8-4-8; // v12 quest extension and empty v13 ownership table follow actor/calendar payload
    std::vector<uint8_t> legacy(bytes.begin(),bytes.begin()+start);
    for(size_t i=0;i<2;++i)legacy.insert(legacy.end(),bytes.begin()+start+i*56,bytes.begin()+start+i*56+52);
    auto put=[&](size_t at,uint32_t n){for(int i=0;i<4;++i)legacy[at+i]=(n>>(8*i))&255;};put(4,8);put(12,legacy.size()-20);put(16,crc32(0,legacy.data()+20,legacy.size()-20));
    std::ofstream out(path,std::ios::binary);out.write((const char*)legacy.data(),legacy.size());out.close();Player v8(c);assert(v8.Restore(path,error)&&v8.Snapshot().actors.at(100).packageWaitSeconds==0);
  }
  { // Valid CRC does not authorize a NaN duration. Restore stays transactional.
    assert(p.Save(path,error));std::ifstream f(path,std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});f.close();
    auto put=[&](size_t at,uint32_t n){for(int i=0;i<4;++i)bytes[at+i]=(n>>(8*i))&255;};put(bytes.size()-44,0x7fc00000);put(16,crc32(0,bytes.data()+20,bytes.size()-20));
    std::ofstream out(path,std::ios::binary);out.write((const char*)bytes.data(),bytes.size());out.close();assert(!restored.Restore(path,error)&&restored.Snapshot().actors.at(100).packageWaitSeconds==7.5f);
  }
  assert(p.ApplyAttack(0x14,10,100,10000)&&p.ActorHealth(100)==0&&p.PrepareContainer(100));
  if(!finite)assert(p.ContainerContents(100)->at(0).loadedRounds==0);
  assert(p.TakeContainerStack(100,id)&&p.Weapon(id)&&!p.Weapon(id)->equipped);
  assert(p.Save(path,error));Player corpse(c);assert(corpse.Restore(path,error));assert(corpse.ActorHealth(100)==0&&corpse.Weapon(id)&&!corpse.ActorWeapon(100)&&corpse.Snapshot().actors.at(100).dead);
  auto higherHealth=c;higherHealth.weapons.actors[200].health=200;Player levelled(higherHealth);assert(levelled.Restore(path,error)&&levelled.ActorHealth(100)==0);
  {
    std::ifstream f(path,std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});f.close();
    auto put=[&](size_t at,uint32_t n){for(int i=0;i<4;++i)bytes[at+i]=(n>>(8*i))&255;};
    put(bytes.size()-44,0x7fc00000);put(16,crc32(0,bytes.data()+20,bytes.size()-20));
    std::ofstream out(path,std::ios::binary);out.write((const char*)bytes.data(),bytes.size());out.close();
    assert(!corpse.Restore(path,error)&&corpse.ActorHealth(100)==0&&corpse.Weapon(id));
  }
  // v6 has no actor extension: preserve older damage/inventory, rebuild routes.
  Player empty(c);assert(empty.Save(path,error));std::ifstream f(path,std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});f.close();bytes.resize(bytes.size()-44); // v12 adds eight bytes and v13 adds four after the v11 clock/calendar
  auto put=[&](size_t at,uint32_t n){for(int i=0;i<4;++i)bytes[at+i]=(n>>(8*i))&255;};put(4,6);put(12,bytes.size()-20);put(16,crc32(0,bytes.data()+20,bytes.size()-20));
  std::ofstream out(path,std::ios::binary);out.write((const char*)bytes.data(),bytes.size());out.close();assert(corpse.Restore(path,error)&&corpse.Snapshot().actors.empty());
  unlink(path.c_str());
}
static void StyleDecodeValidation(){
  std::vector<uint8_t> standard(82),advanced(84),simple(64),payload;
  const auto put=[](std::vector<uint8_t>& bytes,size_t at,float value){std::memcpy(bytes.data()+at,&value,4);};
  standard[37]=100;standard[80]=1;put(standard,72,.5f);put(standard,76,1.5f);
  for(size_t i=0;i<21;++i)put(advanced,i*4,1);put(advanced,0,-20); // Signed fatigue coefficient is legal.
  const auto decode=[&](){payload.clear();for(const auto& entry:std::array<std::pair<const char*,const std::vector<uint8_t>*>,3>{{{"CSTD",&standard},{"CSAD",&advanced},{"CSSD",&simple}}}){
      payload.insert(payload.end(),entry.first,entry.first+4);const size_t size=entry.second->size();payload.push_back(uint8_t(size));payload.push_back(uint8_t(size>>8));payload.insert(payload.end(),entry.second->begin(),entry.second->end());}
    fo3weapon::Definitions definitions;fo3weapon::Decode(definitions,"CSTY",200,payload);return definitions.styles.at(200);};
  auto style=decode();assert(style.meleeValid&&style.advancedValid&&style.meleeHoldMin==.5f);
  put(standard,72,-1);style=decode();assert(!style.meleeValid&&style.advancedValid);
  put(advanced,16,NAN);assert(!decode().advancedValid);
}
static void SourceContext(){
  fo3weapon::Definitions::CombatStyle style;style.dodgeChance=80;
  style.meleeAttackChance=40;style.flags=1;style.recoilAttackBonus=5;style.unarmedAttackBonus=5;
  style.advancedValid=true;style.advanced[4]=1;style.advanced[5]=.75f;
  style.advanced[6]=1;style.advanced[7]=.7f;style.advanced[8]=1;style.advanced[9]=.5f;
  style.advanced[16]=.75f;style.advanced[17]=1;
  assert(fo3npc::DodgeChance(style,true)==80&&fo3npc::DodgeChance(style,false)==60);
  assert(fo3npc::ForwardDodgeChance(style,true,true)==50);
  assert(fo3npc::ForwardDodgeChance(style,false,false)<50);
  assert(fo3npc::MeleeAttackChance(style,false,true,true)==50);
  assert(fo3npc::MeleeAttackChance(style,true,false,false)==30);
  style.flags=0;assert(fo3npc::MeleeAttackChance(style,true,false,false)==100);
  for(unsigned i=0;i<1000;++i){assert(fo3npc::CombatChance(42,i,100));assert(!fo3npc::CombatChance(42,i,0));}
}
static void Original(const char* path) {
  Catalog c;std::string error;assert(LoadCatalog(path,c,error));assert(c.weapons.styles.size()==48&&c.weapons.detectionDistance==2500&&c.weapons.drMax==85);
  // Original Fallout3.esm has fMoveRunMult=4.0; only active combat Flee uses it.
  assert(std::fabs(c.npcRunMultiplier-4.f)<.001f);
  assert(c.npcBaseSpeed==77&&c.weapons.defaultCombatStyle==0x3d);
  assert(c.npcCombatSettings.at("fCombatFleeNormalDistance")==1400);
  assert(std::fabs(c.npcCombatSettings.at("fConfidenceAverage")-.1875f)<.0001f);
  const auto& style=c.weapons.styles.at(c.weapons.defaultCombatStyle);
  assert(style.manoeuvresValid&&style.dodgeChance==75&&style.leftRightChance==50);
  assert(style.meleeValid&&style.meleeAttackChance==40&&style.meleeHoldMin==.5f&&style.meleeHoldMax==1.5f);
  assert(style.advancedValid&&style.advanced[4]==1&&style.advanced[5]==.75f&&style.advanced[16]==.75f);
  assert((style.manoeuvreTimers==std::array<float,8>{.5f,1.5f,.5f,1.f,.25f,.75f,.5f,1.5f}));
  assert(style.coverRadius==2048&&style.coverChance==100&&style.pauseMin==2&&style.pauseMax==2);
  // Canonical MegatonSettlerWeapon and WithAmmoAssaultRifleNPC LVLI records.
  // These were previously invisible to the combat asset-preparation loop.
  for(uint32_t list:{0x0006C36Bu,0x00029367u}){
    assert(c.lootLists.count(list));
    Fo3NpcActorQ230 source;
    Fo3NpcVisualItemQ230 entry;
    entry.formId=list;entry.count=1;entry.recordType="LVLI";
    source.inventory.push_back(std::move(entry));
    const auto candidates=fo3npc::CombatWeaponCandidates(source,c);
    assert(!candidates.empty());
    for(uint32_t weapon:candidates)assert(c.items.at(weapon).kind==ItemKind::Weapon);
  }
  size_t count=0;for(const auto& r:c.references){if(count==5)break;if(!c.actorInventories.count(r.second.base))continue;
    Player p(c);if(!p.PrepareActorInventory(r.first))continue;
    const auto* contents=p.ContainerContents(r.first);uint64_t id=0;uint32_t form=0;
    for(const auto& s:*contents){const auto& d=c.items.at(s.formId).weapon;if(d.Firearm()&&d.animation<8){id=s.id;form=s.formId;break;}}
    if(!id||!p.EquipActorWeapon(r.first,id)||!p.ReloadActorWeapon(r.first,id))continue;
    assert(p.ActorWeapon(r.first)->loadedRounds<=c.items.at(form).weapon.clip&&p.FireActorWeapon(r.first,id));
    std::cout<<"Original NPC "<<std::hex<<r.first<<" base="<<r.second.base<<" weapon="<<form<<std::dec<<std::endl;
    assert(fo3npc::AI(c.pipboy,r.second.base,[&](uint32_t list){return p.ActorTemplate(r.first,list);}).valid);++count;
  }assert(count==5);
}
int main(int argc,char** argv){ScriptedCombatStop();ScriptedMemberships();CorpsePersistence();ScriptedRelationsAndEssential();ScriptedNotes();ScriptPlacementsSurviveFinalization();ScriptedActorMovement();StyleDecodeValidation();SourceContext();StateAndPerception();CombatAssetCandidates();InventoryDamagePersistence(true);InventoryDamagePersistence(false);if(argc>1)Original(argv[1]);std::cout<<"NPC combat state tests passed\n";}
