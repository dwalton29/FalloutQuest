#define FO3_NPC_FURNITURE_HOST_TEST
bool furnitureLoading=false;
#define FO3_NPC_FURNITURE_LOADING furnitureLoading
#define main PackageFixtureMain
#include "npc_package_runtime_tests.cpp"
#undef main
#undef Q6H_LOGI
#include "../../app/src/main/cpp/rendering/mesh/fo3-static-nif.cpp"
#include <fstream>
#include <map>
std::string meshRoot;
bool LoadFalloutMeshFile(const std::string& path,std::vector<uint8_t>& bytes,std::string*) {
  std::string p=path;for(auto& c:p){if(c=='\\')c='/';else c=char(std::tolower((unsigned char)c));}
  std::ifstream f(meshRoot+"/"+p,std::ios::binary);bytes.assign(std::istreambuf_iterator<char>(f),{});return !bytes.empty();
}
static void SyntheticFurniture(){
  auto a=Actor(4);auto scene=std::make_shared<fo3furniture::Scene>();
  auto program=std::make_shared<fo3furniture::Program>();program->enter.cycle=program->exit.cycle=2;program->enter.stop=program->exit.stop=1;
  fo3anim::Track t;t.bone="Bip01";t.hasTranslation=true;t.base.translation={0,20,0};
  program->enter.accumulationRoot=program->exit.accumulationRoot=program->loop.accumulationRoot="Bip01";program->enter.tracks={t};program->exit.tracks={t};program->loop.tracks={t};
  fo3furniture::Slot slot;slot.reference=55;slot.sleep=true;slot.program=program;slot.alignment=fo3anim::Identity();slot.alignment[12]=1000;slot.alignment[13]=2000;slot.alignment[14]=20;scene->slots={slot};
  auto c=gPlayerSession->player.Definitions();c.pipboy.packages[50].location.value=55;c.pipboy.targets[55].base=99;c.pipboy.furniture[99].valid=true;gPlayerSession=std::make_unique<Session>(std::move(c));
  a.runtime.furniture.scene=scene;Q240UpdateNpcPackage(a,0);
  for(int i=1;i<100;++i)Q240UpdateNpcPackage(a,i*.1);
  assert(a.runtime.furniture.phase==fo3furniture::Phase::Loop&&scene->reservations->owners.size()==1);
  a.runtime.BeginDialogue();for(int i=100;i<140;++i)Q240UpdateNpcPackage(a,i*.1);
  assert(a.runtime.furniture.phase==fo3furniture::Phase::Loop&&scene->reservations->owners.size()==1);
  const auto facing=a.runtime.yaw;a.runtime.Face(facing+1,1);assert(a.runtime.yaw==facing);a.runtime.EndDialogue();
  for(int i=140;i<240;++i)Q240UpdateNpcPackage(a,i*.1);
  assert(a.runtime.furniture.phase==fo3furniture::Phase::Loop);a.runtime.BeginCombat(0x14);
  for(int i=240;i<280;++i)Q240UpdateNpcPackage(a,i*.1);
  assert(!a.runtime.furniture.Active()&&scene->reservations->owners.empty());a.runtime.EndCombat();
  for(int i=280;i<380;++i)Q240UpdateNpcPackage(a,i*.1);assert(a.runtime.furniture.Active());a.runtime.Die(38);assert(scene->reservations->owners.empty());
  a.runtime.activity=fo3npc::Activity::Package;
  for(int i=380;i<480;++i)Q240UpdateNpcPackage(a,i*.1);assert(a.runtime.furniture.phase==fo3furniture::Phase::Loop);
  furnitureLoading=true;Q240UpdateNpcPackage(a,48);assert(!a.runtime.furniture.Active()&&scene->reservations->owners.empty());furnitureLoading=false;
  for(int i=480;i<580;++i)Q240UpdateNpcPackage(a,i*.1);assert(a.runtime.furniture.phase==fo3furniture::Phase::Loop);
  auto changed=gPlayerSession->player.Definitions();changed.pipboy.packages[50].type=6;gPlayerSession=std::make_unique<Session>(std::move(changed));a.runtime.nextPackageEvaluation=0;
  for(int i=580;i<680;++i)Q240UpdateNpcPackage(a,i*.1);assert(!a.runtime.furniture.Active()&&scene->reservations->owners.empty());
  std::cout<<"Furniture ownership, dialogue pose retention, combat exits and death cleanup passed\n";
}
static std::shared_ptr<Q240NavigationGraph> Navigation(uint32_t cell,uint32_t world,const char* esm){
 std::vector<Fo3NpcNavMeshQ240> raw;assert(LoadFo3NpcNavigationQ240(cell,world,raw,esm));auto graph=std::make_shared<Q240NavigationGraph>();
 for(auto& m:raw){auto mesh=std::make_shared<Fo3NpcNavMeshQ240>(std::move(m));graph->triangleOffsets.push_back(graph->triangleCount);graph->triangleCount+=mesh->triangles.size();graph->byForm[mesh->formId]=graph->meshes.size();graph->meshes.push_back(mesh);}return graph;
}
static void OriginalFurniture(const char* esm,bool eat=false){
 fo3player::Catalog c;std::string error;assert(fo3player::LoadCatalog(esm,c,error));gPlayerSession=std::make_unique<Session>(std::move(c));
 const auto& d=gPlayerSession->player.Definitions().pipboy;
 for(uint32_t cell:{0x3a2au,0x3a33u}){
  gCurrentCellFormId=cell;gExteriorWorldspaceQ1890=0;
  auto scene=fo3furniture::BuildScene(d,cell,0,[](const auto& p,auto& bytes){return LoadFalloutMeshFile(p,bytes,nullptr);},eat);
  std::cout<<"Cell "<<std::hex<<cell<<std::dec<<" verified furniture slots="<<scene->slots.size()<<'\n';assert(!scene->slots.empty());
  auto graph=Navigation(cell,0,esm);std::vector<Fo3NpcActorQ230> residents;assert(LoadFo3CellActors(cell,residents,esm));
  bool exercised=false;
  for(const auto& source:residents){const auto* def=fo3pipdata::ActorCategory(d,source.baseFormId,16);if(!def)continue;
   for(uint32_t id:def->packages){const auto& p=d.packages.at(id);if(p.type!=(eat?3:4)||p.location.type!=0)continue;
    Q230ActorVisual a;a.source=source;a.runtime.reference=source.refFormId;a.navigationGraph=graph;a.runtime.position=Q240ScenePosition({source.x,source.y,source.z});a.runtime.furniture.scene=scene;
    const size_t target=Q240FurnitureTarget(a,p);if(target==SIZE_MAX)continue;
    const auto* original= &scene->slots[target];assert(original->reference==p.location.value);
    packageHour=p.schedule.hour+.5f;uint32_t selected=0;std::array<float,3> anchor{};float radius=0;
    assert(Q240SelectPackage(a,selected,anchor,radius)&&selected==id);
    Q240AdoptPackage(a,id,p,{original->alignment[12],original->alignment[13],original->alignment[14]});
    double now=0;for(int i=0;i<1500&&a.runtime.furniture.phase!=fo3furniture::Phase::Loop;++i){now+=.1;Q240AdvanceFurniture(a,&p,id,.1,now);}
    assert(a.runtime.furniture.phase==fo3furniture::Phase::Loop);
    const auto root=a.runtime.position;const auto yaw=a.runtime.yaw;
    for(int cycle=0;cycle<3;++cycle){
      for(int i=0;i<100;++i){now+=.1;Q240AdvanceFurniture(a,&p,id,.1,now);}assert(a.runtime.position==root);
      a.runtime.furniture.RequestExit();for(int i=0;i<100&&a.runtime.furniture.Active();++i){now+=.1;Q240AdvanceFurniture(a,nullptr,0,.1,now);}
      assert(!a.runtime.furniture.Active()&&scene->reservations->owners.empty());
      for(int i=0;i<1000&&a.runtime.furniture.phase!=fo3furniture::Phase::Loop;++i){now+=.1;Q240AdvanceFurniture(a,&p,id,.1,now);}assert(a.runtime.furniture.phase==fo3furniture::Phase::Loop&&a.runtime.position==root&&a.runtime.yaw==yaw);
    }
    a.runtime.furniture.Clear();assert(scene->reservations->owners.empty());exercised=true;
    std::cout<<source.fullName<<" original package "<<std::hex<<id<<" furniture "<<original->reference<<std::dec<<(eat?" three seated Eat":" three Sleep")<<" cycles without root drift passed\n";break;
   }if(exercised)break;
  }assert(exercised);
 }
}
static void Coverage(const char* esm){
  const auto& d=gPlayerSession->player.Definitions().pipboy;size_t assigned[2]{},completed[2]{};std::map<std::string,size_t> blockers;
  for(uint32_t cell:{0xa96u,0x3a29u,0x3a2au,0x3a2cu,0x3a2du,0x3a2eu,0x3a2fu,0x3a31u,0x3a32u,0x3a33u,0x3a34u,0x3a35u,0x4357u}){
    const uint32_t world=cell==0xa96?0xa74:0;gCurrentCellFormId=cell;gExteriorWorldspaceQ1890=world;
    auto scene=fo3furniture::BuildScene(d,cell,world,[](const auto& p,auto& bytes){return LoadFalloutMeshFile(p,bytes,nullptr);},true);
    std::vector<Fo3NpcActorQ230> actors;assert(LoadFo3CellActors(cell,actors,esm));auto nav=Navigation(cell,world,esm);
    for(const auto& source:actors){const auto* def=fo3pipdata::ActorCategory(d,source.baseFormId,16);if(!def)continue;
      for(auto id:def->packages){const auto& p=d.packages.at(id);if(p.type!=3&&p.type!=4)continue;const int kind=p.type==4?0:1;++assigned[kind];
        Q230ActorVisual a;a.source=source;a.runtime.reference=source.refFormId;a.navigationGraph=nav;a.runtime.position=Q240ScenePosition({source.x,source.y,source.z});a.runtime.furniture.scene=scene;
        const float hour=p.schedule.hour<0?12:std::fmod(p.schedule.hour+.5f,24.f);
        if(!Q240ScheduleActive(p.schedule,hour)||p.scripted){++blockers["schedule/script"];continue;}
        fo3dialogue::Context ctx;ctx.player=&gPlayerSession->player;ctx.speaker={source.refFormId,source.baseFormId,cell,world};ctx.target={0x14,7,cell,world};std::string error;
        const bool conditions=fo3dialogue::Conditions(p.conditions,ctx,error);if(!error.empty()||!conditions){++blockers["conditions unverified/false"];std::cout<<"Unverified "<<source.fullName<<" "<<std::hex<<id<<std::dec<<" condition="<<(error.empty()?"false in tested state":error)<<'\n';continue;}
        if(Q240FurnitureTarget(a,p)==SIZE_MAX){++blockers["no resident supported marker/ownership/child"];std::cout<<"Unverified "<<source.fullName<<" "<<std::hex<<id<<" location="<<p.location.type<<":"<<p.location.value<<std::dec<<" no available verified marker\n";continue;}
        a.aiPackage=id;a.runtime.package=id;a.runtime.packageKnown=true;double now=0;
        for(int i=0;i<1200&&a.runtime.furniture.phase!=fo3furniture::Phase::Loop;++i){now+=.1;if(a.runtime.packageRetryAfter.count(id))break;Q240AdvanceFurniture(a,&p,id,.1,now);}
        if(a.runtime.furniture.phase!=fo3furniture::Phase::Loop){++blockers["NAVM approach/timeout"];a.runtime.furniture.Clear();continue;}
        a.runtime.furniture.RequestExit();for(int i=0;i<200&&a.runtime.furniture.Active();++i){now+=.1;Q240AdvanceFurniture(a,nullptr,0,.1,now);}assert(!a.runtime.furniture.Active());++completed[kind];
      }
    }
    assert(scene->reservations->owners.empty());
    for(float hour:{12.f,20.f,1.f}){packageHour=hour;std::vector<Q230ActorVisual> population;
      for(const auto& source:actors){Q230ActorVisual a;a.source=source;a.runtime.reference=source.refFormId;a.runtime.position=Q240ScenePosition({source.x,source.y,source.z});a.navigationGraph=nav;a.runtime.furniture.scene=scene;population.push_back(std::move(a));}
      activePackageTargets=&population;for(int i=0;i<800;++i)for(auto& a:population)Q240UpdateNpcPackage(a,i*.1);
      size_t seated=0;for(const auto& a:population)seated+=a.runtime.furniture.phase==fo3furniture::Phase::Loop;
      std::cout<<"Schedule simulation cell="<<std::hex<<cell<<std::dec<<" hour="<<hour<<" population="<<population.size()<<" occupied="<<seated<<'\n';
    }
  }
  std::cout<<"Original-data lifecycle coverage Sleep="<<completed[0]<<"/"<<assigned[0]<<" Eat seating="<<completed[1]<<"/"<<assigned[1]<<'\n';
  for(const auto& b:blockers)std::cout<<"Coverage blocker "<<b.first<<"="<<b.second<<'\n';
  assert(assigned[0]==36&&assigned[1]==33);activePackageTargets=&packageTargets;
}
static void OriginalAccompany(const char* esm){
 const auto& d=gPlayerSession->player.Definitions().pipboy;
 const auto& harden=d.packages.at(0x4009);const auto& nathan=d.packages.at(0x19542);
 assert(harden.type==7&&harden.target.value==0x3b5c&&harden.target.radius==200&&!harden.location.valid);
 assert(nathan.type==7&&nathan.target.value==0x3b58&&nathan.target.radius==210&&!nathan.location.valid);
 gCurrentCellFormId=0x3a32;gExteriorWorldspaceQ1890=0;auto nav=Navigation(gCurrentCellFormId,0,esm);
 std::vector<Fo3NpcActorQ230> sources;assert(LoadFo3CellActors(gCurrentCellFormId,sources,esm));std::vector<Q230ActorVisual> population;
 for(const auto& source:sources){Q230ActorVisual a;a.source=source;a.runtime.reference=source.refFormId;a.runtime.position=Q240ScenePosition({source.x,source.y,source.z});a.navigationGraph=nav;population.push_back(std::move(a));}
 activePackageTargets=&population;Q230ActorVisual *follower=nullptr,*leader=nullptr;for(auto& a:population){if(a.source.refFormId==0x3b57)follower=&a;if(a.source.refFormId==0x3b58)leader=&a;}assert(follower&&leader);
 const auto& lp=d.packages.at(0x4162);const auto& placement=d.targets.at(lp.location.value);const std::array<float,3> anchor{placement.x,placement.y,placement.z};
 Q240AdoptPackage(*leader,0x4162,lp,anchor);leader->runtime.activity=fo3npc::Activity::Package;assert(Q240BuildPackagePath(*leader,lp,anchor,float(lp.location.radius)));

 bool eligible=false;for(int minute=0;minute<1440;++minute){packageHour=minute/60.f;uint32_t id=0;std::array<float,3> goal{};float radius=0;
  if(Q240SelectPackage(*follower,id,goal,radius)&&id==0x19542){eligible=true;break;}}
 assert(eligible);for(int i=0;i<1200;++i)Q240UpdateNpcPackage(*follower,i*.1);
 assert(follower->aiPackage==0x19542);assert(Q240PlanarDistance(Q240GamePosition(*follower),Q240GamePosition(*leader))<=218.f);
 follower->runtime.BeginDialogue();follower->runtime.EndDialogue();Q240UpdateNpcPackage(*follower,121);assert(follower->aiPackage==0x19542);
 follower->runtime.BeginCombat(0x14);follower->runtime.EndCombat();Q240UpdateNpcPackage(*follower,122);assert(follower->aiPackage==0x19542);
 leader->runtime.Die(123);Q240UpdateNpcPackage(*follower,123);assert(follower->aiPackage!=0x19542);
 std::cout<<"Original Nathan/Manya Accompany selection, NAVM destination intent, distance, interruptions and target loss passed; Harden/Maggie blocked by separate resident cells\n";
 // Harden's original assignment is rejected in its authored separate-cell state.
 gCurrentCellFormId=0x3a29;gExteriorWorldspaceQ1890=0;nav=Navigation(gCurrentCellFormId,0,esm);sources.clear();assert(LoadFo3CellActors(gCurrentCellFormId,sources,esm));population.clear();
 for(const auto& source:sources){Q230ActorVisual a;a.source=source;a.runtime.reference=source.refFormId;a.runtime.position=Q240ScenePosition({source.x,source.y,source.z});a.navigationGraph=nav;population.push_back(std::move(a));}
 size_t h=SIZE_MAX;for(size_t i=0;i<population.size();++i)if(population[i].source.refFormId==0x3b45)h=i;assert(h!=SIZE_MAX);packageHour=10;
 uint32_t selected=0;std::array<float,3> destination{};float radius=0;Q240SelectPackage(population[h],selected,destination,radius);assert(selected!=0x4009);
 // Controlled canonical scene dependency, not an edited PACK/ACHR or teleport implementation.
 sources.clear();assert(LoadFo3CellActors(0x3a33,sources,esm));Q230ActorVisual maggie;bool found=false;for(const auto& source:sources)if(source.refFormId==0x3b5c){maggie.source=source;found=true;}assert(found);
 const auto root=Q240Centroid(*nav->meshes.front(),0);fo3player::ActorState target;target.cell=gCurrentCellFormId;target.position=root;assert(gPlayerSession->player.UpdateActor(0x3b5c,target));
 maggie.runtime.reference=0x3b5c;maggie.runtime.position=Q240ScenePosition(root);maggie.runtime.activity=fo3npc::Activity::Package;maggie.stateRestored=true;maggie.aiPathGame={nav->meshes.front()->vertices[nav->meshes.front()->triangles.front().vertex[0]]};population.push_back(std::move(maggie));
 assert(Q240SelectPackage(population[h],selected,destination,radius)&&selected==0x4009);
 for(int i=0;i<1200;++i)Q240UpdateNpcPackage(population[h],i*.1);assert(population[h].aiPackage==0x4009);assert(Q240PlanarDistance(Q240GamePosition(population[h]),root)<=208.f);
 packageHour=17;Q240UpdateNpcPackage(population[h],121);assert(population[h].aiPackage!=0x4009);
 std::cout<<"Original Harden/Maggie Accompany: separate-cell rejection, unchanged original PACK with controlled co-residency, distance and schedule expiration passed\n";
 activePackageTargets=&packageTargets;
}
static void SandboxCoverage(const char* esm){
 const auto& d=gPlayerSession->player.Definitions().pipboy;size_t assigned=0,activities=0,wander=0,blocked=0;
 for(uint32_t cell:{0xa96u,0x3a29u,0x3a2au,0x3a2cu,0x3a2du,0x3a2eu,0x3a2fu,0x3a31u,0x3a32u,0x3a33u,0x3a34u,0x3a35u,0x4357u}){
  const uint32_t world=cell==0xa96?0xa74:0;gCurrentCellFormId=cell;gExteriorWorldspaceQ1890=world;auto nav=Navigation(cell,world,esm);
  auto scene=fo3furniture::BuildScene(d,cell,world,[](const auto& p,auto& bytes){return LoadFalloutMeshFile(p,bytes,nullptr);},true);
  std::vector<Fo3NpcActorQ230> actors;assert(LoadFo3CellActors(cell,actors,esm));
  for(const auto& source:actors){const auto* def=fo3pipdata::ActorCategory(d,source.baseFormId,16);if(!def)continue;
   for(auto id:def->packages){const auto& p=d.packages.at(id);if(p.type!=12)continue;++assigned;
    Q230ActorVisual a;a.source=source;a.runtime.reference=source.refFormId;a.navigationGraph=nav;a.runtime.position=Q240ScenePosition({source.x,source.y,source.z});a.runtime.furniture.scene=scene;a.aiPackage=id;
    const float hour=p.schedule.hour<0?12:std::fmod(p.schedule.hour+.5f,24.f);packageHour=hour;
    fo3dialogue::Context ctx;ctx.player=&gPlayerSession->player;ctx.speaker={source.refFormId,source.baseFormId,cell,world};ctx.target={0x14,7,cell,world};std::string error;
    bool supported=Q240ScheduleActive(p.schedule,hour)&&!p.scripted&&fo3dialogue::Conditions(p.conditions,ctx,error)&&error.empty();
    std::array<float,3> anchor{};float radius=float(std::max(0,p.location.radius));
    if(p.location.type==0){auto t=d.targets.find(p.location.value);if(t==d.targets.end()||t->second.world!=world||(!world&&t->second.cell!=cell))supported=false;else anchor={t->second.x,t->second.y,t->second.z};}
    else if(p.location.type==3)anchor={source.x,source.y,source.z};
    else if(p.location.type==1&&p.location.value==cell){anchor=Q240GamePosition(a);radius=std::numeric_limits<float>::max();}else supported=false;
    if(!supported){++blocked;continue;}
    a.runtime.evaluatedAnchor=anchor;a.runtime.evaluatedRadius=radius;
    const auto target=Q240SandboxTarget(a,p,anchor,radius);
    if(target!=SIZE_MAX){
      double now=0;for(int j=0;j<1400&&!a.runtime.packageRetryAfter.count(id)&&a.runtime.furniture.phase!=fo3furniture::Phase::Loop;++j){now+=.1;Q240AdvanceFurniture(a,&p,id,.1,now);}
      if(a.runtime.furniture.phase==fo3furniture::Phase::Loop){++activities;const auto* slot=a.runtime.furniture.Selected();std::cout<<"Sandbox activity "<<source.fullName<<" package="<<std::hex<<id<<" target="<<slot->reference<<std::dec<<" marker="<<slot->idleMarker<<'\n';
        for(int j=0;j<1000&&a.runtime.furniture.Active();++j){now+=.1;Q240AdvanceFurniture(a,&p,id,.1,now);}assert(!a.runtime.furniture.Active());continue;}
      a.runtime.furniture.Clear();
    }
    if(!(p.typeFlags&32u)&&Q240BuildPackagePath(a,p,anchor,radius)){++wander;}else ++blocked;
   }
  }
  assert(scene->reservations->owners.empty());
 }
 std::cout<<"Sandbox coverage assignments="<<assigned<<" activities="<<activities<<" wander-only="<<wander<<" blocked="<<blocked<<'\n';assert(assigned==90);
}
static void SandboxActivities(){
 SyntheticFurniture();auto a=Actor(12);auto scene=std::make_shared<fo3furniture::Scene>();
 auto program=std::make_shared<fo3furniture::Program>();program->enter.stop=program->exit.stop=1;program->enter.frequency=program->exit.frequency=1;
 fo3anim::Track t;t.bone="Bip01";program->enter.tracks=program->loop.tracks=program->exit.tracks={t};
 fo3furniture::Slot slot;slot.reference=55;slot.program=program;slot.alignment=fo3anim::Identity();slot.alignment[12]=1000;slot.alignment[13]=2000;slot.alignment[14]=20;slot.placement.x=1000;slot.placement.y=2000;slot.placement.z=20;
 scene->slots={slot};a.runtime.furniture.scene=scene;
 auto c=gPlayerSession->player.Definitions();c.pipboy.packages[50].typeFlags=32;gPlayerSession=std::make_unique<Session>(std::move(c));
 for(int i=0;i<1600;++i)Q240UpdateNpcPackage(a,i*.1);
 assert(a.runtime.sandboxCycles>=4);assert(a.aiPackage==50);assert(a.runtime.sandboxLastTarget==55);
 const auto occupied=scene->reservations->owners;
 a.runtime.BeginDialogue();for(int i=1600;i<1640;++i)Q240UpdateNpcPackage(a,i*.1);assert(scene->reservations->owners==occupied);a.runtime.EndDialogue();
 for(int i=1640;i<1800;++i)Q240UpdateNpcPackage(a,i*.1);assert(a.runtime.furniture.Active());
 a.runtime.BeginCombat(0x14);for(int i=1800;i<1840;++i)Q240UpdateNpcPackage(a,i*.1);assert(scene->reservations->owners.empty());a.runtime.EndCombat();
 auto restricted=gPlayerSession->player.Definitions();restricted.pipboy.packages[50].typeFlags=48;gPlayerSession=std::make_unique<Session>(std::move(restricted));a.runtime.nextPackageEvaluation=0;
 for(int i=1840;i<1900;++i)Q240UpdateNpcPackage(a,i*.1);assert(!a.runtime.furniture.Active());assert(a.aiPathGame.empty());
 // Marker shares the same lease and approach/orientation owner, with original clip duration.
 auto markerCatalog=gPlayerSession->player.Definitions();markerCatalog.pipboy.packages[50].typeFlags=48;gPlayerSession=std::make_unique<Session>(std::move(markerCatalog));
 fo3furniture::Slot marker=slot;marker.reference=56;marker.idleMarker=true;marker.program.reset();marker.idleTimer=2;
 fo3furniture::MarkerIdle idle;idle.form=70;idle.clip.stop=1;idle.clip.frequency=1;idle.clip.cycle=2;idle.clip.tracks={t};
 auto alternate=idle;alternate.form=71;marker.idles={idle,alternate};scene->slots.push_back(marker);
 bool seenIdles[2]{};
 a.runtime.nextPackageEvaluation=0;
 for(int i=1900;i<2140;++i){
   Q240UpdateNpcPackage(a,i*.1);
   const auto& state=a.runtime.furniture;
   if(state.Active()&&state.Selected()&&state.Selected()->reference==56&&state.phase==fo3furniture::Phase::Loop)
     if(state.idleIndex<2)seenIdles[state.idleIndex]=true;
 }
 assert(a.runtime.sandboxLastTarget==56&&seenIdles[0]&&seenIdles[1]);
 a.runtime.Die(210);assert(scene->reservations->owners.empty());
 std::cout<<"Sandbox repeated chair activity, authored No Wandering/No Furniture, dialogue retention/combat release passed\n";
}

static void SyntheticUseItemAt(bool directSeat=false){
  auto actor=Actor(8);
  auto catalog=gPlayerSession->player.Definitions();
  auto& p=catalog.pipboy.packages[50];p.typeFlags=2;
  p.target={0,directSeat?60u:61u,0,true};p.location.value=60;
  catalog.pipboy.targets[60].base=99;catalog.pipboy.furniture[99].valid=true;
  catalog.pipboy.targets[61].base=100;
  catalog.pipboy.targets[61].world=gExteriorWorldspaceQ1890;
  catalog.pipboy.targets[61].cell=gCurrentCellFormId;
  catalog.pipboy.terminalBases.insert(100);
  gPlayerSession=std::make_unique<Session>(std::move(catalog));
  auto scene=std::make_shared<fo3furniture::Scene>();
  auto program=std::make_shared<fo3furniture::Program>();
  program->enter.cycle=program->exit.cycle=2;
  program->enter.stop=program->exit.stop=1;
  fo3anim::Track track;track.bone="Bip01";track.hasTranslation=true;
  track.base.translation={0,20,0};
  program->enter.accumulationRoot=program->exit.accumulationRoot="Bip01";
  program->enter.tracks={track};program->exit.tracks={track};program->loop.tracks={track};
  fo3furniture::Slot slot;slot.reference=60;slot.program=program;
  slot.alignment=fo3anim::Identity();slot.alignment[12]=1900;slot.alignment[13]=2900;slot.alignment[14]=20;
  scene->slots.push_back(std::move(slot));actor.runtime.furniture.scene=scene;
  Q240UpdateNpcPackage(actor,0);
  assert(actor.aiPackage==50&&actor.runtime.furniture.Active());
  for(int i=1;i<800&&actor.runtime.furniture.phase!=fo3furniture::Phase::Loop;++i)
    Q240UpdateNpcPackage(actor,i*.1);
  assert(actor.runtime.furniture.phase==fo3furniture::Phase::Loop);
  assert(scene->reservations->owners.size()==1);
  actor.runtime.BeginDialogue();
  for(int i=800;i<860;++i)Q240UpdateNpcPackage(actor,i*.1);
  assert(actor.runtime.furniture.phase==fo3furniture::Phase::Loop&&scene->reservations->owners.size()==1);
  actor.runtime.EndDialogue();
  auto invalid=gPlayerSession->player.Definitions();
  invalid.pipboy.packages[50].typeFlags=0; // Unverified nonseated behavior rejected.
  gPlayerSession=std::make_unique<Session>(std::move(invalid));
  actor.runtime.nextPackageEvaluation=0;
  for(int i=0;i<40&&actor.aiPackage==50;++i)Q240UpdateNpcPackage(actor,90+i*.1);
  assert(actor.aiPackage!=50&&!actor.runtime.furniture.Active());
  std::cout<<"Use Item At seated interaction and unsupported fallback passed\\n";
}
static void OriginalUseItemAt(const char* esm){
  fo3player::Catalog catalog;std::string error;
  assert(fo3player::LoadCatalog(esm,catalog,error));
  const auto& d=catalog.pipboy;
  const auto& p=d.packages.at(0x3e5da);
  assert(p.editor=="MS03EntryMegaton"&&p.type==8&&p.typeFlags==2);
  assert(p.location.valid&&p.location.type==0&&p.location.value==0x3e5d0&&p.location.radius==110);
  assert(p.target.valid&&p.target.type==0&&p.target.value==0x3dae);
  assert(d.targets.at(0x3e5d0).base==0xab475);
  assert(d.targets.at(0x3dae).base==0x58823&&d.terminalBases.count(0x58823));
  assert(p.scripted&&!p.otherProcedureScript&&!p.procedureActions);
  assert(p.onBeginScript=="Set MS03.MoiraDataEntry to 0");
  assert(p.conditions.size()==2&&p.conditions[0].function==79&&p.conditions[1].function==79);
  gPlayerSession=std::make_unique<Session>(std::move(catalog));
  const auto& live=gPlayerSession->player.Definitions().pipboy;
  const auto& original=live.packages.at(0x3e5da);
  const auto key=fo3dialogue::VariableKey(live,"MS03.MoiraDataEntry");
  assert(key&&gPlayerSession->player.SetDialogueVariable(key,1));
  fo3dialogue::Context ctx;ctx.player=&gPlayerSession->player;
  std::string conditionError;
  assert(fo3dialogue::Conditions(original.conditions,ctx,conditionError)&&conditionError.empty());
  fo3pipdata::ResultScript begin;begin.source=original.onBeginScript;
  assert(gPlayerSession->player.ExecuteDialogueResult(begin,error));
  assert(gPlayerSession->player.Snapshot().pipboy.dialogueVariables.at(key)==0);
  assert(!fo3dialogue::Conditions(p.conditions,ctx,conditionError));
  std::cout<<"Original MS03 seated target, condition, and POBA result passed\\n";
}

static void OriginalSeatedPackage(const char* path,const char* root,bool pod){
  const uint32_t actorId=pod?0x19d09:0xc6e91;
  const uint32_t packageId=pod?0x4b1d2:0xc6e8e;
  const uint32_t chair=pod?0xb3644:0xc6e92;
  fo3player::Catalog catalog;std::string error;assert(fo3player::LoadCatalog(path,catalog,error));gPlayerSession=std::make_unique<Session>(std::move(catalog));gPlayerSession->player.RegisterOriginalActors();
  const auto& d=gPlayerSession->player.Definitions().pipboy;const auto& placed=d.targets.at(actorId);
  gCurrentCellFormId=placed.cell;gExteriorWorldspaceQ1890=placed.world;packageHour=12;q240GroundProbe=false;
  std::unordered_set<uint32_t> refs{actorId},cells{placed.cell};
  for(const auto& grid:d.cellGrids){const auto world=d.cellWorlds.find(grid.first);if(world!=d.cellWorlds.end()&&world->second==placed.world&&std::abs(grid.second[0]-int(std::floor(placed.x/4096.f)))<=1&&std::abs(grid.second[1]-int(std::floor(placed.y/4096.f)))<=1)cells.insert(grid.first);}std::vector<Fo3NpcActorQ230> actors;
  assert(LoadFo3CellActors(placed.cell,actors,path,&refs));auto found=std::find_if(actors.begin(),actors.end(),[&](const auto& a){return a.refFormId==actorId;});assert(found!=actors.end());
  std::vector<Fo3NpcNavMeshQ240> meshes;assert(LoadFo3NpcNavigationQ240(placed.cell,placed.world,meshes,path,&cells));auto graph=std::make_shared<Q240NavigationGraph>();
  for(auto& mesh:meshes){graph->triangleOffsets.push_back(graph->triangleCount);graph->triangleCount+=mesh.triangles.size();graph->byForm[mesh.formId]=graph->meshes.size();graph->meshes.push_back(std::make_shared<Fo3NpcNavMeshQ240>(std::move(mesh)));}
  auto scene=fo3furniture::BuildScene(d,placed.cell,placed.world,[&](std::string name,auto& bytes){for(auto& c:name){if(c=='\\')c='/';else c=char(std::tolower(static_cast<unsigned char>(c)));}std::ifstream file(std::string(root)+"/"+name,std::ios::binary);bytes.assign(std::istreambuf_iterator<char>(file),{});return !bytes.empty();},true,&cells);
  Q230ActorVisual actor;actor.source=*found;actor.runtime.reference=found->refFormId;actor.runtime.position=Q240ScenePosition({found->x,found->y,found->z});actor.navigationGraph=graph;actor.runtime.furniture.scene=scene;
  for(int i=0;i<1000&&actor.runtime.furniture.phase!=fo3furniture::Phase::Loop;++i)Q240UpdateNpcPackage(actor,i*.1);
  assert(actor.aiPackage==packageId&&actor.runtime.furniture.phase==fo3furniture::Phase::Loop);
  assert(actor.runtime.furniture.Selected()->reference==chair&&actor.runtime.furniture.Selected()->marker.reference==(pod?16:17));
  std::cout<<"Original PACK, target chair, NAVM and original entry/loop clips reach seated state\n";
}
int main(int argc,char** argv){if(argc>3&&(std::string(argv[3])=="--floor"||std::string(argv[3])=="--pod")){meshRoot=argv[2];OriginalSeatedPackage(argv[1],argv[2],std::string(argv[3])=="--pod");return 0;}AccompanyTests();SyntheticUseItemAt();SyntheticUseItemAt(true);AccompanyRecoveryTests();SandboxActivities();SyntheticFurniture();if(argc>2){meshRoot=argv[2];OriginalUseItemAt(argv[1]);OriginalFurniture(argv[1]);OriginalFurniture(argv[1],true);Coverage(argv[1]);SandboxCoverage(argv[1]);OriginalAccompany(argv[1]);}std::cout<<"Furniture package runtime tests passed\n";}
