#include "npc/fo3-navigation-index.h"
#include "npc/fo3-npc.h"
#include "npc/fo3-actor-animation.h"
#include "data/fo3-texture-bsa.h"
#include "npc/fo3-npc-state.h"
#include "npc/fo3-detection.h"
#include "player/fo3-player-state.h"
#include "dialogue/fo3-dialogue-conditions.h"
#include "dialogue/fo3-dialogue-session.h"
#include "npc/fo3-facial-data.h"
#include <memory>
#include <unordered_set>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
#include <iostream>
#include <queue>
#include <fstream>
#include <functional>
#include <unistd.h>
#if !defined(FO3_NPC_FURNITURE_HOST_TEST) && !defined(FO3_NPC_LOOSE_MESH_HOST_TEST)
bool LoadFalloutMeshFile(const std::string&,std::vector<uint8_t>&,std::string*) {return false;}
#endif
bool LoadFalloutTextureRgba(const std::string&,Fo3RgbaTexture&) {return false;}
bool originalLogs=false;
template<class... T> void TestLog(const char* fmt,T... args){if(originalLogs){
  if constexpr(sizeof...(args)==0)std::fputs(fmt,stdout);
  else std::printf(fmt,args...);
  std::puts("");
}}
#define Q6H_LOGI(...) TestLog(__VA_ARGS__)
namespace fo3tod {float WrapHour(float h){return std::fmod(h+24.f,24.f);}}
float packageHour=12;
float GetFo3TimeOfDayHour(){return packageHour;}
float gSceneCenterXQ1730=1000,gSceneCenterYQ1730=2000,gSceneFloorZQ1730=20;
constexpr float FO3_UNITS_PER_METRE=100,FLOOR_Y=-1,SCENE_FORWARD=-3;
std::array<float,3> gQ210Head{};
uint32_t gCurrentCellFormId=1,gExteriorWorldspaceQ1890=2;
struct Session {bool saveBlocked=false;fo3player::Player player;explicit Session(fo3player::Catalog c):player(std::move(c)) {}};
std::unique_ptr<Session> gPlayerSession;
struct Q240NavigationGraph {
    fo3npc::NavigationIndex nearest;
    std::vector<fo3npc::RoamTriangle> roam;
  std::vector<std::shared_ptr<const Fo3NpcNavMeshQ240>> meshes;
  std::unordered_map<uint32_t,size_t> byForm;
  std::vector<size_t> triangleOffsets;
  size_t triangleCount=0;
};
struct Q230CombatWeapon {fo3weapon::Definition definition;std::array<fo3anim::Clip,4> clips;std::array<fo3anim::Clip,2> aimVariants;std::vector<size_t> gpu;std::array<float,3> muzzle{};bool ready=false;};
struct Q230ActorVisual {
  fo3sneak::Observer playerDetection;
  fo3face::Weights facialWeights{};
  std::unordered_map<uint32_t,Q230CombatWeapon> combatWeapons;
  std::array<fo3anim::Clip,size_t(fo3npc::Animation::Count)> animations;
  bool stateRestored=false;int headBone=0,chestBone=1;
  Fo3NpcActorQ230 source;
  fo3npc::RuntimeState runtime;
  std::vector<int> rigs{1};
  std::shared_ptr<const Q240NavigationGraph> navigationGraph;
  std::vector<std::array<float,3>> aiPathGame;
    std::vector<std::pair<size_t,size_t>> aiPathSurfaces;
    std::array<float,3> aiAnchorGame{};
  size_t aiPathIndex=0;
  uint32_t aiPackage=0,aiSequence=0,responseIdle=0;
  double aiLastUpdate=-1,aiRepathAt=0;
  uint64_t lastFrame=1;
};
std::vector<Q230ActorVisual> packageTargets;
std::vector<Q230ActorVisual>* activePackageTargets=&packageTargets;
bool allRoamEndpointsOccupied=false;
#define FO3_NPC_ROAM_ENDPOINT_OCCUPIED(actor,point) (allRoamEndpointsOccupied)
bool q240GroundProbe=false;
float q240GroundReference=0,q240GroundResult=0;
static bool TestNpcWorldGround(float,float,float referenceY,float* outY) {
  if(!q240GroundProbe||!outY)return false;
  q240GroundReference=referenceY;*outY=q240GroundResult;return true;
}
#define FO3_NPC_ACCOMPANY_TARGET(reference,point) Q240ResidentAccompanyTarget(*activePackageTargets,reference,point)
#define FO3_NPC_PACKAGE_ACTOR_TARGET(reference,point) Q240ResidentPackageTarget(*activePackageTargets,reference,point)
#define FO3_NPC_WORLD_GROUND(x,z,referenceY,feetY,outY) TestNpcWorldGround(x,z,referenceY,outY)
#ifdef FO3_NPC_DOOR_HOST_TEST
static bool Q230PathBlocked(Q230ActorVisual&,float,float,float,float,float);
#define FO3_NPC_PATH_BLOCKED Q230PathBlocked
#endif
#ifdef FO3_NPC_CROWD_HOST_TEST
#define FO3_NPC_ROUTE_RESIDENTS (*activePackageTargets)
#define FO3_NPC_CROWD_STEP(actor,point) Q240CrowdStepAllowed(actor,point,*activePackageTargets)
#endif
#include "npc/fo3-npc-package-runtime.inc"
#undef FO3_NPC_ROUTE_RESIDENTS
#undef FO3_NPC_ROAM_ENDPOINT_OCCUPIED
#undef FO3_NPC_WORLD_GROUND
#undef FO3_NPC_ACCOMPANY_TARGET
#undef FO3_NPC_PACKAGE_ACTOR_TARGET
#ifdef FO3_NPC_DOOR_HOST_TEST
#undef FO3_NPC_PATH_BLOCKED
#endif
static std::shared_ptr<Q240NavigationGraph> Graph(bool invalid=false) {
  auto graph=std::make_shared<Q240NavigationGraph>();
  // Two original-format triangles sharing edge 1 -> 2 on the first mesh.
  for(size_t i=0;i<2;++i) {
    auto mesh=std::make_shared<Fo3NpcNavMeshQ240>();mesh->formId=uint32_t(100+i);
    mesh->vertices=i==0?std::vector<std::array<float,3>>{{1000,2000,20},{2000,2000,20},{1000,3000,20}}:
      std::vector<std::array<float,3>>{{2000,2000,20},{2000,3000,20},{1000,3000,20}};
    Fo3NpcNavTriangleQ240 t;t.vertex[0]=0;t.vertex[1]=1;t.vertex[2]=2;
    const int edge=i==0?1:2;t.flags=1u<<edge;t.neighbor[edge]=0;
    mesh->external.push_back({uint32_t(i==0?(invalid?999:101):100),0});mesh->triangles.push_back(t);
    graph->triangleOffsets.push_back(graph->triangleCount++);graph->byForm[mesh->formId]=i;graph->meshes.push_back(mesh);
  }
  return graph;
}
static Q230ActorVisual Actor(uint8_t type,bool linkedFurniture=false) {
  activePackageTargets=&packageTargets;
  packageTargets.clear();
  fo3player::Catalog c;c.initial.baseHealth=100;c.initial.special.fill(1);
  c.pipboy.targets[42].base=43;c.weapons.actors[43].health=100;
  auto& d=c.pipboy;d.dialogueActors[43].packages={51,50};
  d.packages[51].type=3; // Unsupported higher priority must not block the route.
  auto& p=d.packages[50];p.type=type;p.location={};p.location.valid=true;
  p.location.type=0;p.location.value=60;p.location.radius=2000;
  d.targets[60].x=1900;d.targets[60].y=2900;d.targets[60].z=20;d.targets[60].world=2;
  if(linkedFurniture){d.targets[42].linkedReference=60;d.targets[60].base=61;d.furniture[61].valid=true;p.location.type=6;p.location.value=0;}
  gPlayerSession=std::make_unique<Session>(std::move(c));
  Q230ActorVisual actor;actor.source.refFormId=42;actor.source.baseFormId=43;
  actor.runtime.position=Q240ScenePosition({1010,2010,20});actor.navigationGraph=Graph();return actor;
}
static void TravelToActorRadius(){
  auto actor=Actor(6);auto catalog=gPlayerSession->player.Definitions();
  auto& package=catalog.pipboy.packages.at(50);
  package.location.radius=150;
  catalog.references[60].base=61;catalog.actorPlacements[60].base=61;
  catalog.pipboy.targets[60].base=61;catalog.weapons.actors[61].health=100;
  gPlayerSession=std::make_unique<Session>(std::move(catalog));
  auto target=actor;target.source.refFormId=60;target.source.baseFormId=61;
  target.stateRestored=true;target.runtime.position=Q240ScenePosition({1400,2250,20});
  packageTargets={target};
  for(int i=0;i<240;++i)Q240UpdateNpcPackage(actor,i*.05);
  const auto near=Q240PlanarDistance(Q240GamePosition(actor),Q240GamePosition(target));
  assert(actor.runtime.procedure==fo3npc::Procedure::Completed&&near>120.f&&near<=150.f);
  packageTargets[0].runtime.position=Q240ScenePosition({1600,2400,20});
  for(int i=240;i<480;++i)Q240UpdateNpcPackage(actor,i*.05);
  const auto moved=Q240PlanarDistance(Q240GamePosition(actor),Q240GamePosition(packageTargets[0]));
  assert(actor.runtime.procedure==fo3npc::Procedure::Completed&&moved>120.f&&moved<=150.f);
  packageTargets.clear();
}
static void DailyPackageRetirement(){
  auto actor=Actor(6);auto c=gPlayerSession->player.Definitions();c.references[42].base=43;c.actorPlacements[42].base=43;
  c.pipboy.packages[50].flags=0x404;c.pipboy.packages[50].procedureScripts[2].source="RewardKarma 3";
  c.pipboy.packages[52]=c.pipboy.packages[50];c.pipboy.packages[52].flags=0;c.pipboy.packages[52].procedureScripts[2]={};c.pipboy.dialogueActors[43].packages.push_back(52);
  gPlayerSession=std::make_unique<Session>(c);auto& p=gPlayerSession->player;
  for(unsigned n=0;n<3000&&actor.aiPackage!=52;++n)Q240UpdateNpcPackage(actor,n*.05);
  assert(actor.aiPackage==52&&p.Snapshot().karma==3&&!p.CanStartDailyPackage(42,50)&&p.CanStartDailyPackage(44,50));
  const auto path="/tmp/fq-daily-package-"+std::to_string(getpid());std::string error;assert(p.Save(path,error));fo3player::Player restored(c);assert(restored.Restore(path,error));unlink(path.c_str());
  assert(!restored.CanStartDailyPackage(42,50));assert(restored.AdvanceGameHours(23.99)&&!restored.CanStartDailyPackage(42,50));assert(restored.AdvanceGameHours(.02)&&restored.CanStartDailyPackage(42,50));
}
static void EndIdleRetirement(){
  auto actor=Actor(6);auto c=gPlayerSession->player.Definitions();
  c.references[42].base=43;c.actorPlacements[42].base=43;
  c.pipboy.formNames["ended"]=700;c.pipboy.quests[700].stages[1].items.emplace_back();
  auto& package=c.pipboy.packages[50];package.flags=4;package.procedureIdles[1]=701;
  package.procedureScripts[2].source="SetStage Ended 1";
  fo3pipdata::Condition unfinished;unfinished.function=58;unfinished.a=700;unfinished.value=0;package.conditions.push_back(unfinished);
  gPlayerSession=std::make_unique<Session>(c);auto& player=gPlayerSession->player;std::string error;
  for(bool done:{false,true}){auto plan=player.PreparePackageEventTransaction(42,50,done,error);assert(plan&&player.CommitScriptTransaction(*plan));}
  fo3script::Action action;while(player.PollScriptAction(action)){}
  actor.aiPackage=actor.runtime.package=50;actor.runtime.packageKnown=true;actor.aiLastUpdate=0;
  Q240UpdateNpcPackage(actor,1);assert(actor.runtime.packageEndIdle==701&&actor.runtime.packageEndIdleUntil<0);
  assert(player.PollScriptAction(action)&&action.kind==fo3script::ActionKind::PackageIdle&&action.form==701&&!player.PollScriptAction(action));
  Q240UpdateNpcPackage(actor,50);assert(!player.Snapshot().pipboy.quests.count(700)); // Missing idle never claims success.
  actor.runtime.packageEndIdleUntil=52; // Recording clip adapter acknowledges actual decoded duration.
  Q240UpdateNpcPackage(actor,51);assert(!player.Snapshot().pipboy.quests.count(700));
  Q240UpdateNpcPackage(actor,52);assert(player.Snapshot().pipboy.quests.at(700).stage==1&&actor.aiPackage==0);
  const auto revision=player.Revision();Q240UpdateNpcPackage(actor,53);assert(player.Revision()==revision);
}
static void OriginalColvinArrival(const fo3player::Catalog& original,const char* path){
  // Isolate the authored arrival checkpoint. The valid stage-74 snapshot is
  // a test precondition, not a stage command or a claim of full D.C. traversal.
  auto c=original;const auto mq=c.pipboy.formNames.at("mq01"),ld=c.pipboy.formNames.at("mq01ld");
  auto& quest=c.initial.pipboy.quests[mq];quest.stage=74;quest.running=true;quest.stages.insert(74);
  const auto ref=c.pipboy.formNames.at("mq01colvinref"),package=c.pipboy.formNames.at("mq01colvinadvancefromcheckpoint");
  const auto& p=c.pipboy.packages.at(package);const auto marker=c.pipboy.targets.at(p.location.value);
  gCurrentCellFormId=marker.cell;gExteriorWorldspaceQ1890=marker.world;
  std::vector<Fo3NpcNavMeshQ240> meshes;assert(LoadFo3NpcNavigationQ240(marker.cell,marker.world,meshes,path));
  auto graph=std::make_shared<Q240NavigationGraph>();
  for(auto& mesh:meshes){graph->triangleOffsets.push_back(graph->triangleCount);graph->triangleCount+=mesh.triangles.size();graph->byForm[mesh.formId]=graph->meshes.size();graph->meshes.push_back(std::make_shared<Fo3NpcNavMeshQ240>(std::move(mesh)));}
  assert(graph->triangleCount);gPlayerSession=std::make_unique<Session>(c);gPlayerSession->player.RegisterOriginalActors();
  Q230ActorVisual actor;actor.source.refFormId=ref;actor.source.baseFormId=c.pipboy.targets.at(ref).base;
  actor.navigationGraph=graph;actor.runtime.position=Q240ScenePosition({marker.x,marker.y,marker.z});
  for(int i=0;i<100&&gPlayerSession->player.Snapshot().pipboy.quests.at(mq).stage==74;++i)Q240UpdateNpcPackage(actor,i*.05);
  assert(gPlayerSession->player.Snapshot().pipboy.quests.at(mq).stage==75);
  assert(gPlayerSession->player.Snapshot().pipboy.quests.at(ld).stage==70);
  assert(gPlayerSession->player.Snapshot().actorPackageEvents.at(ref)==std::make_pair(package,true));
  std::cout<<"Original Colvin stage-74 arrival fixture: production NAVM Travel completion executes actor OnPackageDone -> MQ01 75 -> MQ01LD 70\n";
}
static void OriginalToddlerArrivals(const fo3player::Catalog& original,const char* path){
  for(const auto& checkpoint:std::array<std::pair<const char*,uint16_t>,2>{{{"cg01dadclosegate",14},{"cg01dadshowbibleverse",73}}}){
    auto c=original;const auto quest=c.pipboy.formNames.at("cg01"),ref=c.pipboy.formNames.at("cg01dadref"),package=c.pipboy.formNames.at(checkpoint.first);
    auto& initial=c.initial.pipboy.quests[quest];initial.stage=checkpoint.second;initial.running=true;
    const auto& definition=c.pipboy.packages.at(package);const auto marker=c.pipboy.targets.at(definition.location.value);
    gCurrentCellFormId=marker.cell;gExteriorWorldspaceQ1890=marker.world;
    std::vector<Fo3NpcNavMeshQ240> meshes;assert(LoadFo3NpcNavigationQ240(marker.cell,marker.world,meshes,path));
    auto graph=std::make_shared<Q240NavigationGraph>();
    for(auto& mesh:meshes){graph->triangleOffsets.push_back(graph->triangleCount);graph->triangleCount+=mesh.triangles.size();graph->byForm[mesh.formId]=graph->meshes.size();graph->meshes.push_back(std::make_shared<Fo3NpcNavMeshQ240>(std::move(mesh)));}
    assert(graph->triangleCount);gPlayerSession=std::make_unique<Session>(c);gPlayerSession->player.RegisterOriginalActors();
    Q230ActorVisual actor;actor.source.refFormId=ref;actor.source.baseFormId=c.pipboy.targets.at(ref).base;actor.navigationGraph=graph;
    const auto from=c.pipboy.targets.at(c.pipboy.formNames.at("cg01dadstartmarker"));actor.runtime.position=Q240ScenePosition({from.x,from.y,from.z});
    for(unsigned i=0;i<5000&&gPlayerSession->player.Snapshot().pipboy.quests.at(quest).stage==checkpoint.second;++i)Q240UpdateNpcPackage(actor,i*.05);
    if(gPlayerSession->player.Snapshot().pipboy.quests.at(quest).stage==checkpoint.second)std::cerr<<"Toddler package stalled "<<checkpoint.first<<" package="<<actor.aiPackage<<" procedure="<<unsigned(actor.runtime.procedure)<<"\n";
    assert(gPlayerSession->player.Snapshot().pipboy.quests.at(quest).stage==(checkpoint.second==14?16:74));
    assert(gPlayerSession->player.Snapshot().actorPackageEvents.at(ref)==std::make_pair(package,true));
  }
  std::cout<<"Original toddler NAVM Travel executes gate and Bible package OnEnd stages, without reference-only callbacks\n";
}
static void Original(const char* path) {
  originalLogs=true;
  fo3player::Catalog catalog;std::string error;assert(fo3player::LoadCatalog(path,catalog,error));
  OriginalToddlerArrivals(catalog,path);
  OriginalColvinArrival(catalog,path);
  size_t linkedRoutes=0;for(const auto& r:catalog.pipboy.actorPatrols)if(!r.second.empty())++linkedRoutes;
  std::cout<<"Original valid actor-linked Patrol routes="<<linkedRoutes<<'\n';assert(linkedRoutes>10);
  assert(catalog.pipboy.packages.at(0xc2f11).escortDistance==300&&catalog.pipboy.packages.at(0xc2f11).escortDistanceValid);
  assert(!catalog.pipboy.packages.at(0xc2f11).scripted&&catalog.pipboy.packages.at(0xc2f11).target.value==0x14);
  assert(catalog.pipboy.packages.at(0x7e6dd).patrol.size()==4);
  assert(!catalog.pipboy.packages.at(0x7e6dd).patrolRepeat);
  assert(catalog.pipboy.packages.at(0x7e6dd).patrol.back().placement.patrolWait==20);
  gPlayerSession=std::make_unique<Session>(std::move(catalog));
  {auto& player=gPlayerSession->player;player.RegisterOriginalActors();assert(player.DebugSetTime(18,0));
    const auto& d=player.Definitions().pipboy;
    auto activation=player.PrepareReferenceEventTransaction(d.formNames.at("megmoriartysmaindoorexref"),"OnActivate",fo3player::PlayerRef,error,fo3player::ScriptProgramCapture::EnteredPrograms);
    assert(activation&&player.CommitScriptTransaction(*activation));
    std::unordered_set<uint32_t> refs;
    for(const auto& row:player.Snapshot().actors){bool disabled=true;if(row.second.cell==0x3a35&&player.ReferenceDisabled(row.first,disabled,error)&&!disabled){assert(player.RealizeActor(row.first));refs.insert(row.first);}}
    auto choose=[&](uint32_t ref,uint32_t list){const auto& choices=player.Snapshot().actorTemplateChoices;const auto it=choices.find((uint64_t(ref)<<32)|list);return it==choices.end()?0:it->second;};
    std::vector<Fo3NpcActorQ230> saloon;assert(LoadFo3CellActors(0x3a35,saloon,path,&refs,choose));
    for(uint32_t ref:{0x3b3cu,0x3b3du,0x3b3fu,0x41709u,0x4170au,0x4170bu})assert(std::any_of(saloon.begin(),saloon.end(),[&](const auto& a){return a.refFormId==ref;}));
    std::cout<<"Original evening saloon ingress realizes Moriarty, Gob, Nova and all three authored customers\n";
  }
  std::vector<Fo3NpcActorQ230> actors;assert(LoadFo3CellActors(0xa96,actors,path));
  for(const auto& source:actors){Q230ActorVisual target;target.source=source;target.runtime.position=Q240ScenePosition({source.x,source.y,source.z});packageTargets.push_back(target);}
  size_t fleeFrom=0;for(const auto& entry:gPlayerSession->player.Definitions().pipboy.packages){const auto& p=entry.second;
    if(p.type==10&&!p.scripted&&!p.procedureActions&&!p.location.valid&&p.target.valid&&p.target.type==0&&p.target.radius>0)++fleeFrom;
  }
  assert(fleeFrom==4);std::cout<<"Original script-free Flee From definitions="<<fleeFrom<<'\n';
  const auto& originalFlee=gPlayerSession->player.Definitions().pipboy.packages.at(0x58a13);
  assert(originalFlee.type==10&&originalFlee.target.value==0x14&&originalFlee.target.radius==2000&&!originalFlee.scripted);
  const auto& npcFlee=gPlayerSession->player.Definitions().pipboy.packages.at(0x4e5de);
  assert(npcFlee.target.value==0x4e5c3&&npcFlee.target.radius==256&&!npcFlee.location.valid);
  std::vector<Fo3NpcNavMeshQ240> meshes;assert(LoadFo3NpcNavigationQ240(0xa96,0xa74,meshes,path));
  auto graph=std::make_shared<Q240NavigationGraph>();
  for(auto& mesh:meshes){graph->triangleOffsets.push_back(graph->triangleCount);graph->triangleCount+=mesh.triangles.size();graph->byForm[mesh.formId]=graph->meshes.size();graph->meshes.push_back(std::make_shared<Fo3NpcNavMeshQ240>(std::move(mesh)));}
  gCurrentCellFormId=0xa96;gExteriorWorldspaceQ1890=0xa74;
  std::cout<<"Original Megaton NAVM meshes="<<graph->meshes.size()<<" triangles="<<graph->triangleCount<<'\n';
  size_t edges=0,rejected=0;
  for(size_t m=0;m<graph->meshes.size();++m)for(size_t t=0;t<graph->meshes[m]->triangles.size();++t)Q240Neighbors(*graph,{m,t},[&](const Q240Node& to){++edges;std::array<float,3> p{};if(!Q240Portal(*graph,{m,t},to,p))++rejected;});
  std::cout<<"Original Megaton links="<<edges<<" rejected portals="<<rejected<<'\n';
  // Execute an original Flee From definition on the original resident NAVM,
  // independently of its quest-specific condition/PKID selection. No IDs enter
  // runtime behavior, and no authored conditions are bypassed in the game.
  assert(!actors.empty());Q230ActorVisual escaping;escaping.source=actors.front();escaping.navigationGraph=graph;
  escaping.runtime.position=Q240ScenePosition({escaping.source.x,escaping.source.y,escaping.source.z});escaping.aiPackage=0x58a13;
  const auto origin=Q240GamePosition(escaping);
  for(int i=0;i<5000;++i)Q240AdvanceFleePackage(escaping,originalFlee,origin,.016f,i*.016);
  assert(Q240PlanarDistance(Q240GamePosition(escaping),origin)>=originalFlee.target.radius);
  std::cout<<"Original Flee From minimum maintained on resident NAVM="<<originalFlee.target.radius<<'\n';
  // Every exterior ACHR shares NAVM ownership but owns its route/progress.
  std::vector<Q230ActorVisual> residents;
  for(const auto& source:actors){Q230ActorVisual actor;actor.source=source;actor.runtime.position=Q240ScenePosition({source.x,source.y,source.z});actor.navigationGraph=graph;residents.push_back(std::move(actor));}
  assert(residents.size()>=3);std::vector<std::array<float,3>> initial;
  activePackageTargets=&residents;
  for(const auto& actor:residents)initial.push_back(actor.runtime.position);
  for(int frame=0;frame<7500;++frame)for(auto& actor:residents)Q240UpdateNpcPackage(actor,frame*.016);
  size_t executable=0,moved=0;
  for(size_t i=0;i<residents.size();++i){const auto& actor=residents[i];executable+=actor.aiPackage!=0;moved+=actor.runtime.position!=initial[i];assert(actor.runtime.Alive()&&!actor.runtime.dialogue);}
  // All 27 original VarWastelander entries inherit identical statistics.
  // Health is therefore independent of a random spawn choice.
  const auto& statistics=gPlayerSession->player.Definitions().weapons;
  assert(statistics.levelledActors.at(0x2e2a4).entries.size()==27);
  assert(fo3weapon::ActorStatistics(statistics,0x3b1c)==fo3weapon::ActorStatistics(statistics,0x2e29b));
  assert(gPlayerSession->player.ActorHealth(0x1942f)==35);
  assert(fo3pipdata::ActorCategory(gPlayerSession->player.Definitions().pipboy,0x3b1c,8)==
    &gPlayerSession->player.Definitions().pipboy.dialogueActors.at(0x3b1c));
  assert(fo3pipdata::ActorCategory(gPlayerSession->player.Definitions().pipboy,0x2e2a4,8)==
    fo3pipdata::ActorCategory(gPlayerSession->player.Definitions().pipboy,0x2e29b,8));
  assert(executable>=3);assert(moved>=1);
  std::cout<<"Simultaneous exterior residents="<<residents.size()<<" executable="<<executable<<" moved="<<moved<<" seconds=120\n";
  for(const auto& source:actors){
    Q230ActorVisual actor;actor.source=source;actor.runtime.position=Q240ScenePosition({source.x,source.y,source.z});actor.navigationGraph=graph;
    uint32_t id=0;std::array<float,3> anchor{};float radius=0;
    const auto* p=Q240SelectPackage(actor,id,anchor,radius);
    std::cout<<source.editorId<<" selected="<<std::hex<<id<<std::dec<<" type="<<(p?int(p->type):-1)<<" radius="<<radius<<'\n';
    if(!p)continue;actor.aiPackage=id;
    assert(Q240BuildPackagePath(actor,*p,anchor,radius));
    actor.aiPackage=0;auto before=actor.runtime.position;for(int frame=0;frame<2400;++frame)Q240UpdateNpcPackage(actor,frame*.016);
    if(source.baseFormId==0xa60){
      assert(actor.aiPathIndex==actor.aiPathGame.size()); // Authored WaitForGreeting Travel.
      fo3dialogue::Context ctx;ctx.player=&gPlayerSession->player;ctx.speaker={source.refFormId,source.baseFormId};ctx.target={0x14,7};
      fo3dialogue::Session dialogue;assert(dialogue.Start(ctx,gPlayerSession->player));
      while(dialogue.phase==fo3dialogue::Phase::Speaking)dialogue.AudioDone(dialogue.audioToken,true,ctx,gPlayerSession->player);
      assert(dialogue.choices.size()==3);
      assert(dialogue.Choose(0,ctx,gPlayerSession->player));
      while(dialogue.phase==fo3dialogue::Phase::Speaking)dialogue.AudioDone(dialogue.audioToken,true,ctx,gPlayerSession->player);
      assert(dialogue.Choose(0,ctx,gPlayerSession->player));
      while(dialogue.phase==fo3dialogue::Phase::Speaking)dialogue.AudioDone(dialogue.audioToken,true,ctx,gPlayerSession->player);
      Q240UpdateNpcPackage(actor,40);
      assert(actor.aiPackage!=0x3dbce);
      const auto released=actor.runtime.position;
      for(int frame=1;frame<1200;++frame) {
        Q240UpdateNpcPackage(actor,40+frame*.016);
        if(actor.runtime.animation==fo3npc::Animation::Walk&&actor.aiPathIndex<actor.aiPathSurfaces.size()) {
          const auto face=actor.aiPathSurfaces[actor.aiPathIndex];const auto game=Q240GamePosition(actor);
          const auto onSurface=Q240GroundPoint(*graph->meshes[face.first],face.second,game);
          assert(std::fabs(game[2]-onSurface[2])<.01f);
        }
      }
      assert(actor.runtime.position!=released);
      std::cout<<"Lucas after greeting package="<<std::hex<<actor.aiPackage<<std::dec<<" sequence="<<actor.aiSequence<<'\n';
    }
    std::cout<<"Actor update complete; sequence="<<actor.aiSequence<<" waypoints="<<actor.aiPathGame.size()<<" next="<<actor.aiPathIndex<<" deltaY="<<actor.runtime.position[1]-before[1]<<'\n';
  }
  size_t interiorLoaded=0,interiorExecutable=0,interiorMoved=0;
  for(uint32_t cell:{0x3a29u,0x3a2au,0x3a2cu,0x3a2du,0x3a2eu,0x3a2fu,0x3a31u,0x3a32u,0x3a33u,0x3a34u,0x3a35u,0x4357u}) {
    gCurrentCellFormId=cell;gExteriorWorldspaceQ1890=0;packageHour=12;
    std::vector<Fo3NpcActorQ230> sources;assert(LoadFo3CellActors(cell,sources,path));
    std::vector<Fo3NpcNavMeshQ240> raw;assert(LoadFo3NpcNavigationQ240(cell,0,raw,path));
    auto nav=std::make_shared<Q240NavigationGraph>();
    for(auto& mesh:raw){nav->triangleOffsets.push_back(nav->triangleCount);nav->triangleCount+=mesh.triangles.size();nav->byForm[mesh.formId]=nav->meshes.size();nav->meshes.push_back(std::make_shared<Fo3NpcNavMeshQ240>(std::move(mesh)));}
    std::vector<Q230ActorVisual> population;std::vector<std::array<float,3>> initialPositions;
    for(const auto& source:sources){Q230ActorVisual actor;actor.source=source;actor.runtime.position=Q240ScenePosition({source.x,source.y,source.z});actor.navigationGraph=nav;initialPositions.push_back(actor.runtime.position);population.push_back(std::move(actor));}
    activePackageTargets=&population;
    interiorLoaded+=population.size();
    for(int frame=0;frame<3600;++frame){packageHour=frame<1200?12.f:frame<2400?20.f:7.f;for(auto& actor:population)Q240UpdateNpcPackage(actor,frame*.016);}
    for(size_t i=0;i<population.size();++i){const auto& actor=population[i];interiorExecutable+=actor.aiPackage!=0;interiorMoved+=Q240PlanarDistance(Q240GamePosition(actor),{actor.source.x,actor.source.y,actor.source.z})>16;
      std::cout<<"RESIDENT ref="<<std::hex<<actor.source.refFormId<<" cell="<<cell<<" selected="<<actor.aiPackage<<std::dec<<" health="<<gPlayerSession->player.ActorHealth(actor.source.refFormId)<<" changed="<<(actor.runtime.position!=initialPositions[i])<<'\n';}
  }
  assert(interiorLoaded==34);assert(interiorMoved>=3);
  activePackageTargets=&packageTargets;
  std::cout<<"Original interiors loaded="<<interiorLoaded<<" executableAt07="<<interiorExecutable<<" movedPlanar="<<interiorMoved<<'\n';
}
static void AccompanyTests(){
 auto a=Actor(7);auto c=gPlayerSession->player.Definitions();auto& p=c.pipboy.packages[50];p.location.valid=false;p.target={0,60,200,true};c.weapons.actors[61].health=100;c.pipboy.targets[60].base=61;
 gPlayerSession=std::make_unique<Session>(std::move(c));Q230ActorVisual leader;leader.source.refFormId=60;leader.source.baseFormId=61;leader.runtime.reference=60;leader.runtime.position=Q240ScenePosition({1100,2100,20});leader.runtime.activity=fo3npc::Activity::Package;leader.aiPathGame={{1700,2700,20}};packageTargets.push_back(leader);
 Q240UpdateNpcPackage(a,0);assert(a.aiPackage==50);const auto first=a.runtime.pathDestinationGame;
 assert(Q240PlanarDistance(first,{1100,2100,20})>100&&Q240PlanarDistance(first,{1100,2100,20})<=200.01f);
 packageTargets[0].aiPathGame={{1700,2100,20}};Q240UpdateNpcPackage(a,1);assert(a.runtime.pathDestinationGame!=first);
 a.runtime.BeginDialogue();const auto root=a.runtime.position;Q240UpdateNpcPackage(a,2);assert(a.runtime.position==root);const auto priorIntent=a.runtime.pathDestinationGame;packageTargets[0].aiPathGame.back()[1]+=5;a.runtime.EndDialogue();Q240UpdateNpcPackage(a,2.1);assert(a.aiPackage==50&&a.runtime.pathDestinationGame!=priorIntent);
 a.runtime.BeginCombat(0x14);Q240UpdateNpcPackage(a,3);a.runtime.EndCombat();Q240UpdateNpcPackage(a,3.1);assert(a.aiPackage==50);
#ifdef FO3_NPC_FURNITURE_LOADING
 gPlayerSession->saveBlocked=true;const auto paused=a.runtime.position;Q240UpdateNpcPackage(a,3.2);assert(a.runtime.position==paused&&a.aiPathGame.empty()&&a.runtime.procedure==fo3npc::Procedure::Interrupted);gPlayerSession->saveBlocked=false;Q240UpdateNpcPackage(a,3.3);assert(a.aiPackage==50&&!a.aiPathGame.empty());
 FO3_NPC_FURNITURE_LOADING=true;Q240UpdateNpcPackage(a,3.4);assert(a.aiPathGame.empty());FO3_NPC_FURNITURE_LOADING=false;Q240UpdateNpcPackage(a,3.5);assert(a.aiPackage==50&&!a.aiPathGame.empty());
#endif
 packageTargets[0].runtime.Die(4);Q240UpdateNpcPackage(a,4);assert(a.aiPackage==0&&a.aiPathGame.empty());
 // Restored targets use canonical roots until their live simulation is ready.
 packageTargets[0].runtime.activity=fo3npc::Activity::Package;packageTargets[0].aiPathGame.clear();
 fo3player::ActorState saved;saved.world=2;saved.cell=1;saved.position={1700,2700,20};assert(gPlayerSession->player.UpdateActor(60,saved));
 std::array<float,3> current{},goal{};assert(Q240AccompanyDestination(a,gPlayerSession->player.Definitions().pipboy.packages.at(50),current,goal));assert(current==saved.position&&goal==saved.position);
 packageTargets[0].stateRestored=true;assert(Q240AccompanyDestination(a,gPlayerSession->player.Definitions().pipboy.packages.at(50),current,goal));assert(current!=saved.position);
 c=gPlayerSession->player.Definitions();c.pipboy.packages[50].schedule.valid=true;c.pipboy.packages[50].schedule.hour=12;c.pipboy.packages[50].schedule.duration=1;gPlayerSession=std::make_unique<Session>(c);
 packageHour=14;Q240UpdateNpcPackage(a,5);assert(a.aiPackage==0);packageHour=12;Q240UpdateNpcPackage(a,6);assert(a.aiPackage==50);
 packageTargets.clear();Q240UpdateNpcPackage(a,7);assert(a.aiPackage==0&&a.aiPathGame.empty());
 c.pipboy.packages[50].target.value=0x14;gPlayerSession=std::make_unique<Session>(c);Q240UpdateNpcPackage(a,8);assert(a.aiPackage==0); // No invented player destination.
 fo3dialogue::Context ctx;ctx.player=&gPlayerSession->player;fo3pipdata::Condition condition;condition.function=77;condition.flags=0xa0;condition.value=33;std::string error;
 assert(!fo3dialogue::Conditions({condition},ctx,error)&&!error.empty());ctx.randomPercent=20;assert(fo3dialogue::Conditions({condition},ctx,error));ctx.randomPercent=70;assert(!fo3dialogue::Conditions({condition},ctx,error)&&error.empty());
 std::cout<<"Accompany destination awareness, distance envelope, target changes/death and interruptions passed\n";
}
static void AccompanyRecoveryTests(){
 auto a=Actor(7);auto c=gPlayerSession->player.Definitions();auto& p=c.pipboy.packages[50];p.location={};p.target={0,60,200,true};c.weapons.actors[61].health=100;c.pipboy.targets[60].base=61;
 c.pipboy.targets[44].base=43;c.pipboy.packages[52]=c.pipboy.packages[50];c.pipboy.packages[52].type=6;c.pipboy.packages[52].location={0,60,0,true};c.pipboy.dialogueActors[43].packages={50,52};
 gPlayerSession=std::make_unique<Session>(c);Q230ActorVisual leader;leader.source.refFormId=60;leader.source.baseFormId=61;leader.runtime.position=Q240ScenePosition({1100,2100,20});leader.runtime.activity=fo3npc::Activity::Package;leader.aiPathGame={{1700,2700,20}};packageTargets.push_back(leader);
 auto b=a;b.source.refFormId=44;const auto untouched=packageTargets[0].runtime.position;
 Q240UpdateNpcPackage(a,0);Q240UpdateNpcPackage(b,0);assert(a.aiPackage==50&&b.aiPackage==50&&packageTargets[0].runtime.position==untouched);
 const auto bRoute=b.aiPathGame;packageTargets[0].aiPathGame={{1700,2100,20}};Q240UpdateNpcPackage(a,1);assert(b.aiPathGame==bRoute); // Independent intent and route ownership.
 a.runtime.position=packageTargets[0].runtime.position;packageTargets[0].aiPathGame.clear();Q240UpdateNpcPackage(a,2);assert(a.runtime.procedure==fo3npc::Procedure::Waiting&&a.aiPathGame.empty());
 packageTargets[0].runtime.position=Q240ScenePosition({1700,2700,20});Q240UpdateNpcPackage(a,3);assert(!a.aiPathGame.empty()); // Stopped target moved beyond distance: catch up.
 a.runtime.position=packageTargets[0].runtime.position;packageTargets[0].aiPathGame={{1100,2100,20}};Q240UpdateNpcPackage(a,4);assert(a.runtime.pathDestinationGame[0]<1700); // Reverse destination.
 a.aiPathIndex=a.aiPathGame.size();a.runtime.position=Q240ScenePosition({1010,2010,20});Q240UpdateNpcPackage(a,5);assert(a.aiPathIndex<a.aiPathGame.size()); // Displacement invalidates exhausted route.
 packageTargets[0].runtime.position=Q240ScenePosition({9000,9000,20});packageTargets[0].aiPathGame.clear();Q240UpdateNpcPackage(a,6);assert(a.runtime.procedure==fo3npc::Procedure::RouteFailed&&a.aiPathGame.empty());Q240UpdateNpcPackage(a,6.1);assert(a.aiPackage==52);
 packageTargets[0].runtime.position=untouched;Q240UpdateNpcPackage(a,9);assert(a.aiPackage==50); // Bounded retry recovers when NAVM target returns.
 fo3player::ActorState target;target.cell=999;target.position={1100,2100,20};assert(gPlayerSession->player.UpdateActor(60,target));Q240UpdateNpcPackage(a,10);assert(a.aiPackage==52); // Canonical cell transition, no local retry loop.
 target.world=2;target.cell=1;assert(gPlayerSession->player.UpdateActor(60,target));Q240UpdateNpcPackage(a,11);assert(a.aiPackage==50);
 fo3player::ActorState saved;saved.world=2;saved.cell=1;saved.package=50;saved.position={1900,2900,20};assert(gPlayerSession->player.UpdateActor(42,saved));
 const char* path="/tmp/fq-accompany-host-save";std::string error;assert(gPlayerSession->player.Save(path,error));auto restored=std::make_unique<Session>(c);assert(restored->player.Restore(path,error));std::remove(path);gPlayerSession=std::move(restored);
 Q230ActorVisual fresh;fresh.source=a.source;fresh.navigationGraph=a.navigationGraph;const auto& canonical=gPlayerSession->player.Snapshot().actors.at(42);fresh.aiPackage=fresh.runtime.package=canonical.package;fresh.runtime.position=Q240ScenePosition(canonical.position);fresh.stateRestored=true;
 Q240UpdateNpcPackage(fresh,12);assert(fresh.aiPackage==50&&!fresh.aiPathGame.empty()); // No ephemeral route survives save restoration.
 auto dying=fresh;dying.runtime.Die(13);const auto dead=dying.runtime.position;Q240UpdateNpcPackage(dying,14);assert(dying.runtime.position==dead&&dying.aiPathGame.empty());
 fo3pipdata::Condition gate;gate.function=72;gate.a=99;gate.value=1;c.pipboy.packages[50].conditions={gate};gPlayerSession=std::make_unique<Session>(c);Q240UpdateNpcPackage(fresh,15);assert(fresh.aiPackage==52);
 std::cout<<"Accompany stop/reverse, two actors, exhausted routes, retry, cross-cell fallback, save/load and condition invalidation passed\n";
}
static void PackageCallbacks(){
  auto actor=Actor(6);auto c=gPlayerSession->player.Definitions();
  c.references[42].base=43;c.actorPlacements[42].base=43;c.actorPlacements[42].cell=1;
  c.eventBaseScripts[43]=90;c.pipboy.formNames["trip"]=50;
  auto& script=c.pipboy.scripts[90];script.source="scn Actor\nBegin OnPackageStart Trip\nRewardKarma 1\nEnd\nBegin OnPackageDone Trip\nRewardKarma 10\nEnd\nBegin OnPackageChange Trip\nRewardKarma 100\nEnd";
  c.eventPrograms[90]=fo3script::ParseEvents(script);
  c.pipboy.packages[50].schedule.valid=true;c.pipboy.packages[50].schedule.hour=12;c.pipboy.packages[50].schedule.duration=1;
  auto& actions=c.pipboy.packages[50];actions.scripted=true;
  actions.procedureScripts[0].source="RewardKarma 2";actions.procedureScripts[1].source="RewardKarma 20";actions.procedureScripts[2].source="RewardKarma 200";
  actions.procedureIdles={701,702,0};
  c.pipboy.packages[52]=c.pipboy.packages[50];c.pipboy.packages[52].schedule.valid=false;
  c.pipboy.packages[52].procedureScripts={};c.pipboy.packages[52].procedureIdles={};c.pipboy.packages[52].scripted=false;
  c.pipboy.dialogueActors[43].packages.push_back(52);
  gPlayerSession=std::make_unique<Session>(c);packageHour=12;
  for(int i=0;i<2000;++i)Q240UpdateNpcPackage(actor,i*.05);
  assert(gPlayerSession->player.Snapshot().karma==33&&actor.runtime.procedure==fo3npc::Procedure::Completed);
  assert(!gPlayerSession->player.PackageEventNeeded(42,50,true));
  fo3script::Action action;std::vector<uint32_t> idles;while(gPlayerSession->player.PollScriptAction(action))if(action.kind==fo3script::ActionKind::PackageIdle)idles.push_back(action.form);
  assert(idles==std::vector<uint32_t>({701,702}));
  auto path="/tmp/fq-package-events-"+std::to_string(getpid());std::string error;
  assert(gPlayerSession->player.Save(path,error));gPlayerSession=std::make_unique<Session>(c);assert(gPlayerSession->player.Restore(path,error));unlink(path.c_str());
  // Displace/reload a visual and let the production route reach its endpoint
  // again. Neither OnStart nor OnDone may replay for this same adoption.
  actor.aiPackage=0;actor.aiSequence=0;actor.aiPathGame.clear();actor.aiPathIndex=0;actor.aiLastUpdate=-1;
  actor.runtime.position=Q240ScenePosition({1010,2010,20});actor.runtime.nextPackageEvaluation=0;
  for(int i=0;i<2000;++i)Q240UpdateNpcPackage(actor,100+i*.05);
  assert(gPlayerSession->player.Snapshot().karma==33);
  packageHour=14;actor.runtime.nextPackageEvaluation=0;
  for(int i=0;i<20;++i)Q240UpdateNpcPackage(actor,201+i*.05);
  assert(actor.aiPackage==52&&gPlayerSession->player.Snapshot().karma==333);packageHour=12;
  // PACK-only actors need no SCRI to execute their own fragments. Rejecting a
  // later boundary keeps the completion record and its effects unpublished.
  c.eventBaseScripts.clear();fo3player::Player only(c);std::string failure;
  auto begin=only.PreparePackageEventTransaction(42,50,false,failure);assert(begin&&only.CommitScriptTransaction(*begin)&&only.Snapshot().karma==2);
  c.pipboy.packages[50].procedureScripts[1].source="RewardKarma 20\nUnsupportedBoundary";
  fo3player::Player rejected(c);begin=rejected.PreparePackageEventTransaction(42,50,false,failure);assert(begin&&rejected.CommitScriptTransaction(*begin));
  assert(!rejected.PreparePackageEventTransaction(42,50,true,failure)&&rejected.Snapshot().karma==2&&!rejected.Snapshot().actorPackageEvents.at(42).second);
  std::cout<<"Production NAVM package start/arrival/change callbacks and reload replay protection passed\n";
}
static void IndexedNavigationMatchesLinear(){
  Q240NavigationGraph linear;
  for(unsigned i=0;i<128;++i){
    auto mesh=std::make_shared<Fo3NpcNavMeshQ240>();
    const float x=float(i%16)*100,y=float(i/16)*100,z=float(i%3)*6;
    mesh->vertices={{x,y,z},{x+100,y,z},{x,y+100,z},{x+100,y+100,z}};
    Fo3NpcNavTriangleQ240 t;t.vertex[1]=1;t.vertex[2]=2;mesh->triangles.push_back(t);
    t.vertex[0]=3;mesh->triangles.push_back(t);
    linear.meshes.push_back(mesh);
  }
  auto indexed=linear;indexed.nearest.Build(indexed.meshes);
  for(int i=0;i<1000;++i){
    const std::array<float,3> point{float(i*31%2000-200),float(i*97%1200-200),float(i%80-40)};
    float dx,dy;
    auto x=Q240NearestNode(linear,point,&dx),y=Q240NearestNode(indexed,point,&dy);
    assert(x.mesh==y.mesh&&x.triangle==y.triangle&&dx==dy);
  }
  assert(Q240NearestNode(indexed,{50,50,0}).triangle==0);
  size_t visits=0;float best=INFINITY;
  assert(indexed.nearest.Nearest({10,10,0},best,[&](size_t m,size_t t){
    ++visits;if(!m&&!t)best=0;
  }));
  assert(visits>0&&visits<32);
}
int main(int argc,char** argv) {
  IndexedNavigationMatchesLinear();
  auto peakSpeed=[](uint32_t flags){
    auto actor=Actor(6);auto catalog=gPlayerSession->player.Definitions();
    auto& package=catalog.pipboy.packages.at(50);package.flags=flags;package.location.radius=0;
    catalog.npcBaseSpeed=100;catalog.npcRunMultiplier=2;catalog.sneakSettings["fMoveSneakMult"]=.57f;
    gPlayerSession=std::make_unique<Session>(catalog);
    actor.animations[size_t(fo3npc::Animation::Run)].tracks.emplace_back();
    float peak=0;bool ran=false;
    for(unsigned i=0;i<60;++i){
      Q240UpdateNpcPackage(actor,i*.05);
      peak=std::max(peak,actor.runtime.speed);ran|=actor.runtime.animation==fo3npc::Animation::Run;
    }
    assert(actor.runtime.packageSneak==bool(flags&0x20000u));
    assert(ran==bool(flags&0x2000u));return peak;
  };
  assert(peakSpeed(0x2000u)>1.5f&&peakSpeed(0x20000u)<.6f&&peakSpeed(0)>.9f);
  DailyPackageRetirement();
  TravelToActorRadius();EndIdleRetirement();
  PackageCallbacks();
  {
    auto actor=Actor(6);
    auto catalog=gPlayerSession->player.Definitions();
    catalog.pipboy.formNames["xmarkerheading"]=34;
    auto& marker=catalog.pipboy.targets.at(60);
    marker.base=34;marker.rz=1.7f;
    catalog.pipboy.packages.at(50).location.radius=0;
    gPlayerSession=std::make_unique<Session>(catalog);
    actor.runtime.position=Q240ScenePosition({marker.x,marker.y,marker.z});
    for(int frame=0;frame<60&&actor.runtime.procedure!=fo3npc::Procedure::Completed;++frame)
      Q240UpdateNpcPackage(actor,frame*.05);
    assert(actor.runtime.procedure==fo3npc::Procedure::Completed);
    assert(std::fabs(fo3npc::Angle(actor.runtime.yaw+marker.rz))<.001f&&actor.runtime.returnYaw==actor.runtime.yaw);
  }
  {
    auto actor=Actor(6);actor.runtime.authoredMotionUntil=4;
    const auto position=actor.runtime.position;const float yaw=actor.runtime.yaw;
    for(int frame=0;frame<39;++frame){Q240UpdateNpcPackage(actor,frame*.1);assert(actor.runtime.position==position&&actor.runtime.yaw==yaw&&actor.runtime.speed==0);}
    assert(actor.runtime.OwnsAuthoredMotion(3.99)&&!actor.runtime.OwnsAuthoredMotion(4));
    for(int frame=40;frame<60;++frame)Q240UpdateNpcPackage(actor,frame*.1);
    assert(actor.runtime.position!=position);
    actor.runtime.authoredMotionUntil=100;actor.runtime.BeginCombat(0x14);assert(!actor.runtime.OwnsAuthoredMotion(5));
    std::cout<<"Production package movement waits for authored full-body response, resumes at completion and yields to combat\n";
  }

  {auto actor=Actor(6,true);
    auto c=gPlayerSession->player.Definitions();c.references[42].base=43;c.actorPlacements[42].base=43;c.actorPlacements[42].cell=1;
    c.eventBaseScripts[43]=90;c.pipboy.formNames["trip"]=50;
    c.pipboy.scripts[90].source="Begin OnPackageDone Trip\nRewardKarma 2\nEnd";c.eventPrograms[90]=fo3script::ParseEvents(c.pipboy.scripts[90]);
    gPlayerSession=std::make_unique<Session>(c);auto scene=std::make_shared<fo3furniture::Scene>();fo3furniture::Slot slot;
    slot.reference=60;slot.base=61;slot.marker.reference=slot.marker.reference2=17;
    slot.placement=gPlayerSession->player.Definitions().pipboy.targets.at(60);slot.alignment=fo3furniture::Placement(slot.placement);
    auto program=std::make_shared<fo3furniture::Program>();
    for(auto* clip:{&program->enter,&program->loop,&program->exit}){clip->stop=.2f;fo3anim::Track track;track.bone="root";clip->tracks.push_back(track);}
    program->enter.cycle=program->exit.cycle=2;program->loop.cycle=0;slot.program=program;scene->slots.push_back(slot);actor.runtime.furniture.scene=scene;
    for(int i=0;i<1000&&actor.runtime.furniture.phase!=fo3furniture::Phase::Loop;++i)Q240UpdateNpcPackage(actor,i*.1);
    assert(actor.runtime.furniture.phase==fo3furniture::Phase::Loop&&actor.aiPackage==50);
    assert(gPlayerSession->player.Snapshot().karma==2);
    assert(actor.runtime.furniture.Selected()->marker.reference==17);
    actor.runtime.furniture.RequestExit();for(int i=1000;i<1010&&actor.runtime.furniture.Active();++i)Q240AdvanceFurniture(actor,nullptr,0,.1f,i*.1);
    assert(!actor.runtime.furniture.Active()&&scene->reservations->owners.empty());
    std::cout<<"Linked Travel furniture: authored floor-sit entry/loop/exit and lease release passed\n";
  }

  AccompanyTests();AccompanyRecoveryTests();
  fo3pipdata::PackageSchedule schedule;schedule.valid=true;schedule.hour=22;schedule.duration=4;
  assert(Q240ScheduleActive(schedule,23)&&Q240ScheduleActive(schedule,1)&&!Q240ScheduleActive(schedule,12));
  auto graph=Graph();float distance=0;
  auto start=Q240NearestNode(*graph,{1010,2010,20},&distance);
  assert(start.mesh==0&&distance<.001f); // 457 units from centroid, on surface.
  std::vector<std::array<float,3>> path;
  assert(Q240Path(*graph,{1010,2010,20},{1900,2900,20},path));
  assert(path.size()==2&&path.back()[0]==1900&&path.back()[1]==2900);
  assert(path[0][0]==1500&&path[0][1]==2500); // Actual shared portal.
  assert(Q240Path(*graph,{1010,2010,20},{1050,2050,20},path));
  assert(path.size()==1&&path.back()[0]==1050); // Same-triangle exact target.
  assert(!Q240Path(*Graph(true),{1010,2010,20},{1900,2900,20},path));
  auto outOfRange=Graph();auto invalidTarget=std::make_shared<Fo3NpcNavMeshQ240>(*outOfRange->meshes[0]);
  invalidTarget->external[0].triangle=99;outOfRange->meshes[0]=invalidTarget;
  assert(!Q240Path(*outOfRange,{1010,2010,20},{1900,2900,20},path));
  auto disconnected=Graph();auto altered=std::make_shared<Fo3NpcNavMeshQ240>(*disconnected->meshes[1]);
  for(auto& v:altered->vertices)v[0]+=100;disconnected->meshes[1]=altered;
  assert(!Q240Path(*disconnected,{1010,2010,20},{2000,2900,20},path));
  // A sloped surface must determine the new root height immediately, even
  // when an authored actor placement starts 150 units above/below that surface.
  auto sloped=std::make_shared<Fo3NpcNavMeshQ240>(*graph->meshes[0]);
  sloped->vertices[0][2]=20;sloped->vertices[1][2]=120;sloped->vertices[2][2]=220;
  auto ground=Q240GroundPoint(*sloped,0,{1250,2250,170});
  assert(std::fabs(ground[2]-95)<.001f);
  ground=Q240GroundPoint(*sloped,0,{1250,2250,-170});assert(std::fabs(ground[2]-95)<.001f);
  auto grounded=Actor(6);
  auto single=std::make_shared<Q240NavigationGraph>();single->meshes={sloped};single->byForm[100]=0;single->triangleOffsets={0};single->triangleCount=1;
  grounded.navigationGraph=single;
  auto& target=gPlayerSession->player; (void)target;
  grounded.aiPackage=50;grounded.aiSequence=1;grounded.aiPathGame={{1400,2200,100}};grounded.aiPathSurfaces={{0,0}};
  grounded.runtime.position=Q240ScenePosition({1250,2250,245});grounded.runtime.yaw=std::atan2(-150.f,50.f)+3.14159265f;grounded.aiLastUpdate=0;
  const auto navGame=Q240GroundPoint(*sloped,0,Q240GamePosition(grounded));
  const auto navScene=Q240ScenePosition(navGame);
  q240GroundProbe=true;q240GroundResult=navScene[1]+.13f;q240GroundReference=999.f;
  Q240UpdateNpcPackage(grounded,.1);
  assert(grounded.runtime.animation==fo3npc::Animation::TurnLeft||grounded.runtime.animation==fo3npc::Animation::TurnRight);
  assert(std::fabs(q240GroundReference-navScene[1])<.001f);
  assert(std::fabs(grounded.runtime.position[1]-q240GroundResult)<.001f);
  q240GroundProbe=false;
  // Wander must keep walking within one large authored triangle.
  auto lone=Actor(5);lone.navigationGraph=single;
  std::array<float,3> anchor{1250,2250,95};
  assert(Q240BuildPackagePath(lone,gPlayerSession->player.Definitions().pipboy.packages.at(50),anchor,300));
  assert(lone.aiPathGame.size()==1&&Q240PlanarDistance(lone.aiPathGame.back(),anchor)<=300);
  auto actor=Actor(6);
  const auto game=Q240GamePosition(actor);assert(game[0]==1010&&game[1]==2010&&game[2]==20);
  Q240UpdateNpcPackage(actor,0);actor.lastFrame=1;
  Q240UpdateNpcPackage(actor,.1);assert(actor.lastFrame==UINT64_MAX); // Same-frame prior skin sample is invalidated.
  for(int i=2;i<1000;++i)Q240UpdateNpcPackage(actor,i*.1);
  assert(actor.aiPackage==50&&actor.aiSequence==1&&actor.aiPathIndex==actor.aiPathGame.size());
  auto final=Q240GamePosition(actor);assert(std::fabs(final[0]-1900)<.01&&std::fabs(final[1]-2900)<.01);
  Q240UpdateNpcPackage(actor,101);assert(actor.aiSequence==1&&actor.runtime.speed==0);
  // Arrival must survive dialogue, but a displaced root must rebuild after
  // combat. A saved leg number without an ephemeral route is never arrival.
  actor.runtime.BeginDialogue();actor.runtime.EndDialogue();Q240UpdateNpcPackage(actor,101.1);
  assert(actor.runtime.procedure==fo3npc::Procedure::Completed);
  actor.runtime.BeginCombat(0x14);actor.runtime.position=Q240ScenePosition({1010,2010,20});
  actor.runtime.EndCombat();Q240UpdateNpcPackage(actor,101.2);
  assert(actor.aiPathIndex<actor.aiPathGame.size());
  for(int i=0;i<1500;++i)Q240UpdateNpcPackage(actor,102+i*.1);
  assert(Q240PlanarDistance(Q240GamePosition(actor),{1900,2900,20})<.01f);
  actor.aiPathGame.clear();actor.aiPathSurfaces.clear();actor.aiPathIndex=0;actor.aiSequence=1;
  actor.runtime.position=Q240ScenePosition({1010,2010,20});Q240UpdateNpcPackage(actor,260);
  assert(!actor.aiPathGame.empty()&&actor.aiPathIndex<actor.aiPathGame.size());
  {
    // An unreachable priority package backs off per actor/package. The lower
    // authored package runs, then the first package is reconsidered on time.
    auto recovering=Actor(6);recovering.navigationGraph=Graph(true);
    auto c=gPlayerSession->player.Definitions();auto& d=c.pipboy;
    d.packages[52]=d.packages[50];d.packages[52].location.value=61;
    d.targets[61]=d.targets[60];d.targets[61].x=1100;d.targets[61].y=2100;
    d.dialogueActors[43].packages={50,52};gPlayerSession=std::make_unique<Session>(c);
    Q240UpdateNpcPackage(recovering,0);assert(recovering.runtime.procedure==fo3npc::Procedure::RouteFailed);
    Q240UpdateNpcPackage(recovering,.1);assert(recovering.aiPackage==52&&!recovering.aiPathGame.empty());
    uint32_t id=0;std::array<float,3> target{};float radius=0;
    auto independent=recovering;independent.runtime.packageRetryAfter.clear();
    assert(Q240SelectPackage(independent,id,target,radius)&&id==50);
    Q240UpdateNpcPackage(recovering,1.9);assert(recovering.aiPackage==52);
    recovering.navigationGraph=Graph();Q240UpdateNpcPackage(recovering,2.2);
    assert(recovering.aiPackage==50&&!recovering.aiPathGame.empty());
  }
  for(uint8_t type:{5,12}) {
    actor=Actor(type);
    for(int i=0;i<1500;++i)Q240UpdateNpcPackage(actor,i*.1);
    assert(actor.aiSequence>3); // Production update traverses and builds more routes.
    actor.runtime.BeginDialogue();auto held=actor.runtime.position;
    Q240UpdateNpcPackage(actor,151);assert(actor.runtime.position==held);
    actor.runtime.EndDialogue();Q240UpdateNpcPackage(actor,152);assert(!actor.runtime.dialogue);
  }
  {
    // The original Stockholm package has Wander PLDT radius zero: reach its
    // authored point and stay there, rather than fail to find another point.
    auto stationary=Actor(5);auto c=gPlayerSession->player.Definitions();c.pipboy.packages[50].location.radius=0;
    gPlayerSession=std::make_unique<Session>(c);
    for(int i=0;i<1500;++i)Q240UpdateNpcPackage(stationary,i*.1);
    assert(stationary.aiPackage==50&&stationary.aiSequence==1&&stationary.runtime.procedure==fo3npc::Procedure::Completed);
    assert(Q240PlanarDistance(Q240GamePosition(stationary),{1900,2900,20})<.01f);
    assert(stationary.runtime.packageRetryAfter.empty());
  }
  {
    auto guard=Actor(14);for(int i=0;i<1500;++i)Q240UpdateNpcPackage(guard,i*.1);assert(guard.aiPackage==50&&guard.aiSequence==1);
    const auto held=guard.runtime.position;Q240UpdateNpcPackage(guard,160);assert(guard.runtime.position==held&&guard.runtime.speed==0);
    auto ambush=Actor(9);Q240UpdateNpcPackage(ambush,1);assert(ambush.aiPackage==0);
  }
  {
    auto inherited=Actor(6);auto c=gPlayerSession->player.Definitions();
    c.pipboy.dialogueActors[44].templateActor=43;c.pipboy.dialogueActors[44].templateFlags=16;
    inherited.source.baseFormId=44;gPlayerSession=std::make_unique<Session>(std::move(c));
    Q240UpdateNpcPackage(inherited,1);assert(inherited.aiPackage==50);
  }
  {
    auto c=gPlayerSession->player.Definitions();
    c.pipboy.dialogueActors[80].templateActor=82;c.pipboy.dialogueActors[80].templateFlags=8|16;
    c.pipboy.dialogueActors[81].templateActor=43;c.pipboy.dialogueActors[81].templateFlags=8|16;
    c.weapons.levelledActors[82].valid=true;c.weapons.levelledActors[82].entries={{1,1,43},{1,1,81}};
    fo3pipdata::FinalizeLevelledCategories(c.pipboy,c.weapons);
    assert(fo3pipdata::ActorCategory(c.pipboy,80,16)==&c.pipboy.dialogueActors.at(43));
    c.pipboy.dialogueActors[81].templateFlags=8;
    fo3pipdata::FinalizeLevelledCategories(c.pipboy,c.weapons);
    assert(!fo3pipdata::ActorCategory(c.pipboy,80,16));
    assert(fo3pipdata::ActorCategory(c.pipboy,80,8)==&c.pipboy.dialogueActors.at(43));
    c.pipboy.dialogueActors[81].templateActor=80;
    fo3pipdata::FinalizeLevelledCategories(c.pipboy,c.weapons);
    assert(!fo3pipdata::ActorCategory(c.pipboy,80,8));
  }
  {
    auto patrol=Actor(13);auto c=gPlayerSession->player.Definitions();
    c.pipboy.referenceScripts[42]={"actor",43};
    c.pipboy.packages[50].schedule.duration=24;c.pipboy.packages[50].patrolRepeat=false;
    c.pipboy.targets[60].linkedReference=61;c.pipboy.targets[60].patrolWait=2;
    c.pipboy.targets[61]=c.pipboy.targets[60];c.pipboy.targets[61].linkedReference=0;c.pipboy.targets[61].x=1100;c.pipboy.targets[61].y=2100;
    fo3pipdata::Finalize(c.pipboy);assert(c.pipboy.packages.at(50).patrol.size()==2);
    gPlayerSession=std::make_unique<Session>(c);
    for(int i=0;i<1600;++i)Q240UpdateNpcPackage(patrol,i*.1);
    assert(patrol.aiSequence==3&&Q240PlanarDistance(Q240GamePosition(patrol),{1100,2100,20})<.01f);
    // Saved leg progress must build a route to its next authored marker.
    patrol.aiSequence=2;patrol.aiPathGame.clear();patrol.aiRepathAt=0;Q240UpdateNpcPackage(patrol,170);
    assert(patrol.aiPathGame.back()[0]==1100);
    // Unsupported marker behavior rejects the whole high-priority route.
    c.pipboy.targets[60].patrolAction=true;fo3pipdata::Finalize(c.pipboy);
    assert(c.pipboy.packages.at(50).patrol.empty()&&!c.pipboy.packages.at(50).patrolUnsupported.empty());
    // Open repeat routes start at the closest marker, then reverse at endpoints.
    c.pipboy.targets[60].patrolAction=false;c.pipboy.targets[61]=c.pipboy.targets[60];c.pipboy.targets[61].linkedReference=0;c.pipboy.targets[61].x=1100;c.pipboy.targets[61].y=2100;c.pipboy.packages[50].patrolRepeat=true;fo3pipdata::Finalize(c.pipboy);
    gPlayerSession=std::make_unique<Session>(c);patrol.runtime.position=Q240ScenePosition({1100,2100,20});patrol.aiSequence=0;patrol.aiPathGame.clear();
    Q240UpdateNpcPackage(patrol,180);assert(patrol.aiSequence==2);
    Q240UpdateNpcPackage(patrol,180.1);assert(patrol.aiSequence==3);
    const auto waiting=patrol.runtime.position;Q240UpdateNpcPackage(patrol,181);assert(patrol.runtime.position==waiting);
    Q240UpdateNpcPackage(patrol,183);assert(patrol.aiPathGame.back()[0]==1900);
    const auto leg=patrol.aiSequence;
    patrol.aiPathIndex=patrol.aiPathGame.size();
    Q240UpdateNpcPackage(patrol,183.1);
    assert(patrol.aiSequence==leg&&patrol.aiPathIndex<patrol.aiPathGame.size());
    // The reached index with a displaced root must not skip a marker wait.
    patrol.runtime.position=Q240ScenePosition(patrol.aiPathGame.back());patrol.aiPathIndex=patrol.aiPathGame.size();
    Q240UpdateNpcPackage(patrol,183.2);assert(patrol.aiSequence==leg+1&&patrol.aiPathGame.empty());
    Q240SuspendPackageWait(patrol,184.2);assert(std::fabs(patrol.runtime.suspendedPackageWait-1.f)<.001f);
    patrol.runtime.BeginDialogue();patrol.runtime.EndDialogue();Q240ResumePackageWait(patrol,200);
    const auto atMarker=patrol.runtime.position;Q240UpdateNpcPackage(patrol,200.5);
    assert(patrol.runtime.position==atMarker&&patrol.aiPathGame.empty());
    Q240UpdateNpcPackage(patrol,201.1);assert(!patrol.aiPathGame.empty());
    c.pipboy.packages[50].location.type=6;c.pipboy.packages[50].location.value=0;c.pipboy.targets[42].linkedReference=60;
    fo3pipdata::Finalize(c.pipboy);assert(c.pipboy.actorPatrols.at((uint64_t(42)<<32)|50).size()==2);
    gPlayerSession=std::make_unique<Session>(c);uint32_t id=0;std::array<float,3> start{};float radius=0;
    assert(Q240SelectPackage(patrol,id,start,radius)&&id==50&&start[0]==1900);
    // Missing own linked reference invalidates this package rather than using
    // a fabricated destination or the unused PLDT value.
    c.pipboy.targets[42].linkedReference=0;fo3pipdata::Finalize(c.pipboy);
    gPlayerSession=std::make_unique<Session>(c);assert(!Q240SelectPackage(patrol,id,start,radius));
  }
  {
    auto escort=Actor(2);auto c=gPlayerSession->player.Definitions();auto& p=c.pipboy.packages[50];p.target={};p.target.valid=true;p.target.type=0;p.target.value=0x14;p.escortDistance=300;p.escortDistanceValid=true;
    gPlayerSession=std::make_unique<Session>(c);gQ210Head=Q240ScenePosition({1010,2010,20});
    Q240UpdateNpcPackage(escort,0);assert(escort.aiPackage==50&&escort.aiSequence==1&&!escort.aiPathGame.empty());
    gQ210Head=Q240ScenePosition({500,1500,20});const auto held=escort.runtime.position;Q240UpdateNpcPackage(escort,1);assert(escort.runtime.position==held&&escort.runtime.speed==0);
    const auto leadPoint=Q240ScenePosition(escort.aiPathGame.front());escort.runtime.yaw=std::atan2(-(leadPoint[0]-held[0]),-(leadPoint[2]-held[2]));gQ210Head=Q240ScenePosition({1800,2800,20});Q240UpdateNpcPackage(escort,2);assert(escort.runtime.position!=held); // Player ahead does not stall leader.
    for(int i=0;i<1300;++i){gQ210Head=escort.runtime.position;Q240UpdateNpcPackage(escort,3+i*.1);}
    assert(escort.aiSequence==2&&Q240PlanarDistance(Q240GamePosition(escort),{1900,2900,20})<.01f);
    escort.runtime.BeginDialogue();escort.runtime.EndDialogue();Q240UpdateNpcPackage(escort,134);
    assert(escort.aiSequence==2&&escort.runtime.procedure==fo3npc::Procedure::Completed);
    escort.runtime.BeginCombat(0x14);escort.runtime.position=Q240ScenePosition({1010,2010,20});escort.runtime.EndCombat();
    gQ210Head=escort.runtime.position;Q240UpdateNpcPackage(escort,135);
    assert(escort.aiSequence==1&&escort.aiPathIndex<escort.aiPathGame.size());
    escort.aiSequence=2;escort.aiPathGame.clear();escort.aiPathSurfaces.clear();escort.aiPathIndex=0;
    Q240UpdateNpcPackage(escort,136);assert(escort.aiSequence==1&&!escort.aiPathGame.empty());
    c.pipboy.packages[50].target.value=60;gPlayerSession=std::make_unique<Session>(c);uint32_t id=0;std::array<float,3> point{};float radius=0;assert(!Q240SelectPackage(escort,id,point,radius));
    c.pipboy.packages[50].target.value=0x14;gPlayerSession=std::make_unique<Session>(c);escort.aiSequence=0;escort.aiPathGame.clear();escort.aiPathIndex=0;escort.aiRepathAt=0;escort.runtime.position=Q240ScenePosition({1010,2010,20});gQ210Head=Q240ScenePosition({1900,2900,20});
    Q240UpdateNpcPackage(escort,140);assert(escort.aiSequence==0&&!escort.aiPathGame.empty()); // First approach an out-of-range escorted player.
  }
  {
    // Real actor targets use the resident root, including before persistence.
    auto follower=Actor(1);auto c=gPlayerSession->player.Definitions();auto& p=c.pipboy.packages[50];p.target.valid=true;p.target.type=0;p.target.value=70;p.target.radius=100;
    c.pipboy.targets[70].base=71;c.weapons.actors[71].health=100;c.pipboy.targets[70].world=2;c.pipboy.targets[70].x=99999;
    c.pipboy.packages[52]=c.pipboy.packages[50];c.pipboy.packages[52].type=6;c.pipboy.dialogueActors[43].packages={50,52};
    gPlayerSession=std::make_unique<Session>(c);packageTargets.emplace_back();auto& leader=packageTargets.back();leader.source.refFormId=70;leader.source.baseFormId=71;leader.runtime.position=Q240ScenePosition({1900,2900,20});
    Q240UpdateNpcPackage(follower,0);assert(follower.aiPackage==50&&follower.aiPathGame.back()[0]==1900);
    leader.runtime.position=Q240ScenePosition({1400,2200,20});Q240UpdateNpcPackage(follower,2);assert(follower.aiPathGame.back()[0]==1400);
    fo3player::ActorState savedLeader;savedLeader.world=2;savedLeader.cell=1;savedLeader.position={1700,2700,20};assert(gPlayerSession->player.UpdateActor(70,savedLeader));
    Q240UpdateNpcPackage(follower,3);assert(follower.aiPathGame.back()[0]==1700); // Canonical restore precedes the leader's first simulation.
    leader.stateRestored=true;Q240UpdateNpcPackage(follower,4);assert(follower.aiPathGame.back()[0]==1400); // Live root wins over last persisted root.
    follower.runtime.navigationDoor=123;follower.runtime.blockedSince=3;
    leader.runtime.position=follower.runtime.position;Q240UpdateNpcPackage(follower,4.1);
    assert(follower.aiPathGame.empty()&&follower.aiPathSurfaces.empty()&&follower.aiPathIndex==0&&follower.runtime.navigationDoor==0);
    assert(follower.runtime.procedure==fo3npc::Procedure::Waiting&&follower.runtime.blockedSince<0);
    leader.runtime.position=Q240ScenePosition({1800,2800,20});Q240UpdateNpcPackage(follower,5.1);
    assert(!follower.aiPathGame.empty()&&follower.aiPathIndex<follower.aiPathGame.size());
    leader.runtime.activity=fo3npc::Activity::Dead;Q240UpdateNpcPackage(follower,5.4);assert(follower.aiPackage==52); // Lower priority valid route, never a corpse's spawn.
    leader.runtime.activity=fo3npc::Activity::Package;Q240UpdateNpcPackage(follower,6);assert(follower.aiPackage==50);
    c.pipboy.packages[50].type=10;c.pipboy.packages[50].location={};c.pipboy.packages[50].target.radius=500;gPlayerSession=std::make_unique<Session>(c);
    follower.aiPackage=0;follower.aiSequence=0;leader.runtime.position=follower.runtime.position;Q240UpdateNpcPackage(follower,7);assert(follower.aiPackage==50&&!follower.aiPathGame.empty());
    leader.rigs.clear();Q240UpdateNpcPackage(follower,8);assert(follower.aiPackage==52);leader.rigs={1};
    packageTargets.clear();Q240UpdateNpcPackage(follower,9);assert(follower.aiPackage==52);
  }
  {
    auto flee=Actor(10);auto c=gPlayerSession->player.Definitions();auto& p=c.pipboy.packages[50];p.location={};p.target.valid=true;p.target.type=0;p.target.value=0x14;p.target.radius=500;
    fo3pipdata::Condition gate;gate.function=72;gate.a=43;gate.value=1;p.conditions={gate};
    c.pipboy.packages[52]=c.pipboy.packages[50];c.pipboy.packages[52].type=6;c.pipboy.packages[52].conditions.clear();c.pipboy.packages[52].location.valid=true;c.pipboy.packages[52].location.type=0;c.pipboy.packages[52].location.value=60;
    c.pipboy.dialogueActors[43].packages={50,52};gPlayerSession=std::make_unique<Session>(c);gQ210Head=flee.runtime.position;
    Q240UpdateNpcPackage(flee,0);assert(flee.aiPackage==50&&flee.aiSequence==1&&flee.runtime.activity==fo3npc::Activity::Package&&!flee.aiPathGame.empty());
    assert(Q240PlanarDistance(flee.aiPathGame.back(),Q240GamePosition(flee))>=500);
    c.pipboy.packages[50].conditions[0].a=44;gPlayerSession=std::make_unique<Session>(c);Q240UpdateNpcPackage(flee,.1);assert(flee.aiPackage==50); // Valid false condition does not terminate an entered Flee.
    auto fresh=flee;fresh.aiPackage=0;fresh.aiSequence=0;Q240UpdateNpcPackage(fresh,.2);assert(fresh.aiPackage==52); // Same false condition prevents entry.
    for(int i=2;i<400;++i)Q240UpdateNpcPackage(flee,i*.1);
    const auto safe=flee.runtime.position;assert(Q240PlanarDistance(Q240GamePosition(flee),{1010,2010,20})>=500);Q240UpdateNpcPackage(flee,41);assert(flee.runtime.position==safe&&flee.runtime.speed==0&&flee.aiPathGame.empty());
    gQ210Head=flee.runtime.position;Q240UpdateNpcPackage(flee,42);assert(!flee.aiPathGame.empty()); // Threat approaches; resume avoidance.
    const auto route=flee.aiPathGame;gQ210Head=flee.runtime.position;gQ210Head[0]+=.5f;Q240UpdateNpcPackage(flee,42.1);assert(flee.aiPathGame==route); // No per-frame rebuild.
    flee.runtime.BeginDialogue();const auto held=flee.runtime.position;Q240UpdateNpcPackage(flee,43);assert(flee.runtime.position==held);flee.runtime.EndDialogue();
    flee.runtime.BeginCombat(0x14);Q240UpdateNpcPackage(flee,44);assert(flee.runtime.position==held&&flee.runtime.activity==fo3npc::Activity::Combat);flee.runtime.EndCombat();Q240UpdateNpcPackage(flee,45);assert(flee.aiPackage==50&&flee.aiSequence==1);
    flee.runtime.activity=fo3npc::Activity::Unconscious;const auto unconscious=flee.runtime.position;Q240UpdateNpcPackage(flee,45.1);assert(flee.runtime.position==unconscious&&flee.runtime.activity==fo3npc::Activity::Unconscious);flee.runtime.activity=fo3npc::Activity::Package;
    c.pipboy.packages[50].conditions[0].function=9999;gPlayerSession=std::make_unique<Session>(c);Q240UpdateNpcPackage(flee,46);assert(flee.aiPackage==52); // Unsupported condition never becomes success, even after entry.
    c.pipboy.packages[50].conditions.clear();c.pipboy.packages[50].location.valid=true;gPlayerSession=std::make_unique<Session>(c);Q240UpdateNpcPackage(flee,47);assert(flee.aiPackage==52); // Start-location/cower variant explicitly rejected.
    c.pipboy.packages[50].location={};c.pipboy.packages[50].schedule.valid=true;c.pipboy.packages[50].schedule.hour=12;c.pipboy.packages[50].schedule.duration=1;
    gPlayerSession=std::make_unique<Session>(c);Q240UpdateNpcPackage(flee,48);assert(flee.aiPackage==50);packageHour=14;Q240UpdateNpcPackage(flee,49);assert(flee.aiPackage==52);packageHour=12;
    c.pipboy.packages[50].location={};c.pipboy.packages[50].procedureActions=true;gPlayerSession=std::make_unique<Session>(c);Q240UpdateNpcPackage(flee,50);assert(flee.aiPackage==52);
    std::array<float,3> endpoint{};auto cut=Graph(true);assert(!Q240FleeDestination(*cut,Q240Centroid(*cut->meshes[0],0),{1010,2010,20},2000,endpoint)); // Disconnected safer mesh is unavailable.
    assert(!Q240FleeDestination(*Graph(),{1010,2010,2000},{1010,2010,20},500,endpoint)); // Off-surface actor cannot teleport onto NAVM.
  }
  {
    auto malformed=Actor(6);auto c=gPlayerSession->player.Definitions();c.pipboy.packages[50].combatStyleValid=false;c.pipboy.packages[52]=c.pipboy.packages[50];c.pipboy.packages[52].combatStyleValid=true;c.pipboy.dialogueActors[43].packages={50,52};gPlayerSession=std::make_unique<Session>(c);Q240UpdateNpcPackage(malformed,1);assert(malformed.aiPackage==52);
  }
  {
    // Repeated Sandbox routes must stay on authored NAVM and have different
    // endpoints when alternatives exist. Fixed Travel is covered below.
    auto wanderer=Actor(12);
    const auto& pack=gPlayerSession->player.Definitions().pipboy.packages.at(50);
    auto baseline=wanderer;
    auto indexed=std::make_shared<Q240NavigationGraph>(*wanderer.navigationGraph);
    Q240IndexRoaming(*indexed);
    assert(indexed->roam.size()==2&&indexed->roam[0].neighbors[0]==1);
    assert(indexed->roam[0].Outside(4000,4000,50));
    auto broken=Graph(true);Q240IndexRoaming(*broken);
    assert(broken->roam[0].neighbors[0]==UINT32_MAX);
    auto malformed=std::make_shared<Fo3NpcNavMeshQ240>(*broken->meshes[1]);
    malformed->triangles[0].vertex[2]=3;
    broken->meshes[1]=malformed;
    Q240IndexRoaming(*broken);
    assert(broken->roam.empty());
    wanderer.navigationGraph=indexed;
    std::vector<std::array<float,3>> endpoints;
    bool variedPortal=false;
    for(int i=0;i<12;++i){
      assert(Q240BuildPackagePath(wanderer,pack,{1900,2900,20},2000));
      assert(Q240BuildPackagePath(baseline,pack,{1900,2900,20},2000));
      assert(wanderer.aiPathGame==baseline.aiPathGame&&wanderer.aiPathSurfaces==baseline.aiPathSurfaces);
      assert(wanderer.aiSequence==baseline.aiSequence);
      assert(!wanderer.aiPathGame.empty());
      const auto endpoint=wanderer.aiPathGame.back();
      assert(Q240PlanarDistance(endpoint,{1900,2900,20})<=2000);
      endpoints.push_back(endpoint);
      for(size_t j=0;j+1<wanderer.aiPathSurfaces.size();++j){
        const auto from=wanderer.aiPathSurfaces[j],to=wanderer.aiPathSurfaces[j+1];
        std::array<float,3> midpoint{};
        std::array<std::array<float,3>,2> edges{};
        assert(Q240Portal(*wanderer.navigationGraph,{from.first,from.second},
          {to.first,to.second},midpoint,&edges));
        const auto point=wanderer.aiPathGame[j];
        const float edgeLength=Q240PlanarDistance(edges[0],edges[1]);
        assert(Q240PlanarDistance(point,edges[0])<=edgeLength+.01f);
        assert(Q240PlanarDistance(point,edges[1])<=edgeLength+.01f);
        if(Q240PlanarDistance(point,midpoint)>.01f)variedPortal=true;
      }
      if(i>0)assert(Q240PlanarDistance(endpoints[i],endpoints[i-1])>96.f);
    }
    assert(variedPortal);
    std::cout<<"Sandbox endpoint memory and in-portal route variety passed\\n";
  }
  {
    auto walker=Actor(6);walker.stateRestored=true;
    const auto& pack=gPlayerSession->player.Definitions().pipboy.packages.at(50);
    assert(Q240BuildPackagePath(walker,pack,{1900,2900,20},0));
    walker.runtime.yaw=-.785398163f;
    bool crossed=false;
    for(int i=0;i<500&&walker.aiPathIndex<walker.aiPathGame.size();++i){
      const size_t before=walker.aiPathIndex;
      Q240AdvancePath(walker,.05f,i*.05);
      if(before==0&&walker.aiPathIndex==1){
        crossed=true;assert(walker.runtime.speed>0&&walker.runtime.animation==fo3npc::Animation::Walk);
      }
    }
    assert(crossed&&walker.aiPathIndex==walker.aiPathGame.size());
    assert(Q240PlanarDistance(Q240GamePosition(walker),{1900,2900,20})<.01f);
    assert(walker.runtime.locomotionTime>0);
    // A shortcut whose line never crosses the mandatory portal is rejected.
    walker.aiPathIndex=0;walker.aiPathGame.back()={1050,2050,20};
    assert(!Q240CorridorLine(walker,{1010,2010,20},1));
    auto other=walker;other.source.refFormId=99;other.stateRestored=true;
    other.runtime.position=Q240ScenePosition({1200,2200,20});
    walker.runtime.position=Q240ScenePosition({1100,2200,20});
    assert(Q240CrowdStepAllowed(walker,{1150,2200,20},std::vector<Q230ActorVisual>{other}));
    assert(!Q240CrowdStepAllowed(walker,{1175,2200,20},std::vector<Q230ActorVisual>{other}));
    assert(Q240CrowdStepAllowed(walker,{1100,2250,20},std::vector<Q230ActorVisual>{other}));
    other.runtime.position=walker.runtime.position;
    assert(Q240CrowdStepAllowed(walker,{1105,2200,20},std::vector<Q230ActorVisual>{other}));
    other.source.refFormId=1;
    assert(!Q240CrowdStepAllowed(walker,{1105,2200,20},std::vector<Q230ActorVisual>{other}));
    other.runtime.position=Q240ScenePosition({1100,2200,200});
    assert(Q240CrowdStepAllowed(walker,{1105,2200,20},std::vector<Q230ActorVisual>{other}));
    auto roaming=Actor(12);allRoamEndpointsOccupied=true;roaming.aiLastUpdate=10;
    assert(!Q240BuildPackagePath(roaming,gPlayerSession->player.Definitions().pipboy.packages.at(50),{1900,2900,20},2000));
    assert(roaming.runtime.roamWaitUntil==10.5&&roaming.aiPathGame.empty());
    allRoamEndpointsOccupied=false;
    assert(Q240BuildPackagePath(roaming,gPlayerSession->player.Definitions().pipboy.packages.at(50),{1900,2900,20},2000));
  }
  {
    // Two original-format linked NAVM triangles provide a real shared portal.
    // After its midpoint is blocked, alternate only the existing authored
    // edge; do not invent a path or allow unlimited oscillation.
    auto walker=Actor(6);
    const auto& pack=gPlayerSession->player.Definitions().pipboy.packages.at(50);
    const std::array<float,3> home{1900,2900,20};
    assert(Q240BuildPackagePath(walker,pack,home,0));
    assert(walker.aiPathSurfaces.size()>1);
    const auto midpoint=walker.aiPathGame.front();
    assert(Q240AlternatePortalWaypoint(walker));
    const auto quarter=walker.aiPathGame.front();
    assert(Q240PlanarDistance(midpoint,quarter)>.01f);
    assert(Q240AlternatePortalWaypoint(walker));
    assert(Q240PlanarDistance(walker.aiPathGame.front(),quarter)>.01f);
    assert(!Q240AlternatePortalWaypoint(walker));
    assert(walker.aiPathGame.back()==home);
  }
  {
    auto dated=Actor(6);
    fo3pipdata::PackageSchedule calendar;
    calendar.valid=true;calendar.hour=12;calendar.duration=2;
    calendar.month=7;calendar.date=17;
    calendar.weekday=fo3schedule::Weekday({2277,7,17});
    assert(Q240ScheduleActive(calendar,12.5f));
    assert(!Q240ScheduleActive(calendar,14.5f));
    calendar.month=8;assert(!Q240ScheduleActive(calendar,12.5f));calendar.month=7;
    calendar.date=18;assert(!Q240ScheduleActive(calendar,12.5f));calendar.date=17;
    calendar.weekday=(calendar.weekday+1)%7;
    assert(!Q240ScheduleActive(calendar,12.5f));
    (void)dated;
  }
  if(argc>1)Original(argv[1]);
  std::cout<<"Production NPC package traversal, surface projection, shared portals, Travel and repathing passed\n";
  return 0;
}
