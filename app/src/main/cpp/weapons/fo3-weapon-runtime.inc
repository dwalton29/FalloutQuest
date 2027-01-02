#include "audio/fo3-animation-sounds.h"
// Render-thread bridge for physical weapons. Canonical state stays in Player;
// this file owns cached presentation, transient input and physical poses only.
namespace weaponruntime {
using Matrix=fo3anim::Matrix;
using fqspacewarp::PlacementKind;
using V=fo3vr::V;
using R=fo3vr::R;
struct Model {
  std::shared_ptr<const Fo3PreparedRigidBody> rigidBody;
  fo3weapon::Asset asset;
  std::vector<GpuObject> objects,flash,looseAmmo,projectileParts;
  std::vector<uint8_t> magazines,slides;
  V ammoCentre{},centre{},half{},supportAxis{1,0,0};
  std::array<V,3> strikePoints{};
  fo3anim::Clip prime;
  bool cartonVisible=false;
  uint64_t fingerRig=UINT64_MAX;
  fo3weapon::GripFingers fingers;
  std::vector<fo3anim::Transform> gripShape;
  std::vector<int> bones;fo3anim::Pose reloadHands,reloadModel;
  bool attempted=false,ready=false;
};
struct World {
  uint64_t id=0;
  Matrix pose=fo3anim::Identity();
  Q223DynamicBody motion;
  uint32_t cell=0,world=0;
  float originX=gSceneCenterXQ1730,originY=gSceneCenterYQ1730,originZ=gSceneFloorZQ1730;
};
std::unordered_map<uint32_t,Model> models;
std::unordered_map<uint64_t,World> world;
fo3weapon::Inputs inputs;
fo3weapon::Trigger trigger;
uint64_t active=0;
bool held=false,support=false,inside=false,magazine=false,charging=false,pouchNearby=false;
fo3weapon::ReloadPlayback animatedReload;
fo3weapon::HandReload handReload;
double reloadSoundTime=-1,primeStarted=-1,primeSoundTime=-1,cartonNearSince=-1;
bool rawHeldReady=false;Matrix rawToWeapon=fo3anim::Identity();V rawPalmLocal{},rawSupportPalmLocal{};
Matrix pose=fo3anim::Identity(),magPose=fo3anim::Identity(),magStart=fo3anim::Identity();
V supportLocal{},chargeStart{},magPalm{};
float magQuat[4]{0,0,0,1};
fo3weapon::Zone hip,back,pouch;
fo3weapon::StowAccess stowAccess;
bool zonesReady=false;
uint64_t holsterSlots[2]{};
fo3weapon::DrawSource drawnFrom=fo3weapon::DrawSource::Holster;
Q223DynamicBody motion;
double last=0,recoil=0,ejectUntil=0,flashUntil=0;
fo3weapon::SupportAim supportAim;
float chargeTravel=0,reloadHandWeight=0;
Matrix ejectPose=fo3anim::Identity();
V ejectVelocity{};
uint32_t ejectForm=0;
uint64_t ejectionSerial=0;
char ammoText[48]{};
float sceneX=INFINITY,sceneY=INFINITY,sceneZ=INFINITY;

R Rotation(const Matrix&m){return {m[0],m[4],m[8],m[1],m[5],m[9],m[2],m[6],m[10]};}
Matrix Rigid(R r,V p){auto m=fo3anim::Identity();for(int i=0;i<3;i++)for(int j=0;j<3;j++)m[j*4+i]=r[i*3+j];m[12]=p.x;m[13]=p.y;m[14]=p.z;return m;}
V Position(const Matrix&m){return {m[12],m[13],m[14]};}
V Point(const Matrix&m,V v){auto p=fo3anim::Point(m,{v.x,v.y,v.z});return {p[0],p[1],p[2]};}
V Direction(const Matrix&m,V v){auto p=fo3anim::Point(m,{v.x,v.y,v.z},true);return {p[0],p[1],p[2]};}
V GamePoint(std::array<float,3> p){return {p[0]/FO3_UNITS_PER_METRE,p[2]/FO3_UNITS_PER_METRE,-p[1]/FO3_UNITS_PER_METRE};}
Matrix GameRigid(const Matrix&m){
  const R c{1,0,0,0,0,1,0,-1,0};
  return Rigid(fo3vr::Multiply(fo3vr::Multiply(c,Rotation(m)),fo3vr::Transpose(c)),GamePoint({m[12],m[13],m[14]}));
}
void Pulse(int hand,float amplitude=.22f){gWeaponHaptic[hand]=std::max(gWeaponHaptic[hand],amplitude);}
void MeleeHaptics(int hand,bool weapon,bool twoHanded=false){
  Pulse(hand,weapon?.55f:.42f);
  if(twoHanded)Pulse(1-hand,.32f);
}
void Log(const char*event,uint64_t id,uint32_t form,uint64_t dynamic=0){
  if(!gPlayerSession)return;
  auto&p=gPlayerSession->player;auto*s=p.Weapon(id);
  if(!s)for(const auto&w:p.Snapshot().worldWeapons)if(w.instance.id==id){s=&w.instance;break;}
  auto i=p.Definitions().items.find(form);if(i==p.Definitions().items.end())return;
  Q6H_LOGI("WEAPON %s: instance=%llu base=%08X loaded=%u reserve=%d condition=%.6f held=%d support=%d holster=%d dynamic=%llu",
    event,(unsigned long long)id,form,s?s->loadedRounds:0,p.AmmoReserve(i->second.weapon.ammo),s?s->condition:0,held,support,!held,(unsigned long long)dynamic);
}
std::vector<uint8_t> LoadHandGrip(const std::string& group,uint8_t grip){
  // WEAP uses the animation-group IDs HandGrip1..HandGrip6 (171..176).
  // The sequence filenames can include a descriptive suffix in the archive.
  std::vector<uint8_t> bytes;
  if(grip<171||grip>176)return bytes;
  const auto prefix=group+"handgrip"+std::to_string(grip-170);
  std::vector<FalloutMeshIndexEntry> entries;
  if(ListFalloutMeshFilesByPrefix(prefix,entries)){
    for(const auto& entry:entries)
      if(entry.path.size()>=3&&entry.path.compare(entry.path.size()-3,3,".kf")==0&&
         LoadFalloutMeshFile(entry.path,bytes,nullptr))break;
  }
  return bytes;
}
Model* Ensure(uint32_t form){
  auto&out=models[form];if(out.attempted)return out.ready?&out:nullptr;out.attempted=true;
  if(!gPlayerSession)return nullptr;
  auto i=gPlayerSession->player.Definitions().items.find(form);
  if(i==gPlayerSession->player.Definitions().items.end()||!i->second.weapon.Physical())return nullptr;
  const auto&item=i->second;const auto aimPath=fo3weapon::AimPath(item.weapon);
  const auto projectileDefinition=gPlayerSession->player.Definitions().weapons.projectiles.find(item.weapon.projectile);
  const bool melee=item.weapon.TwoHandMelee();
  if(aimPath.empty()||(!melee&&(projectileDefinition==gPlayerSession->player.Definitions().weapons.projectiles.end()||(!projectileDefinition->second.DirectFire() &&
      !(projectileDefinition->second.ImpactMissile() && gPlayerSession->player.Definitions().explosions.count(projectileDefinition->second.explosion))))))return nullptr;
  const auto group=aimPath.substr(0,aimPath.size()-6); // strip aim.kf
  std::vector<uint8_t> nif,fp,aim;
  if(!LoadFalloutMeshFile(item.model,nif,nullptr)||
    !LoadFalloutMeshFile("Characters\\_1stPerson\\Skeleton.NIF",fp,nullptr)||
    !LoadFalloutMeshFile(aimPath,aim,nullptr)||
    !out.asset.Decode(nif,fp,aim,melee,LoadHandGrip(group,item.weapon.grip))||(melee&&!out.asset.hasSupport)) {
    Q6H_LOGW("WEAPON ASSET unavailable: base=%08X model=%s authored grip/muzzle required",form,item.model.c_str());return nullptr;
  }
  std::vector<uint8_t> reloadBytes;
  if(item.weapon.reload<26&&LoadFalloutMeshFile(group+"reload"+char('a'+item.weapon.reload)+".kf",reloadBytes,nullptr))out.asset.Reload(reloadBytes);
  if(out.asset.ReloadInteraction(item.weapon)==fo3weapon::ReloadFamily::Carton){
    std::vector<uint8_t> attack;
    if(LoadFalloutMeshFile("Characters\\_1stPerson\\2hrattackright.kf",attack,nullptr)&&
       fo3anim::DecodeClip(attack,out.prime))
      for(const auto& key:out.prime.textKeys)fo3audio::PreloadSound(fo3animsound::Resolve(gPlayerSession->player.Definitions().pipboy,key.text));
  }
  Fo3WorldPlacement placement;placement.modelPath=item.model;placement.baseFormId=form;placement.baseRecordType="WEAP";placement.scale=1;
  std::vector<CpuObject> parts;
  if(!BuildCpuObjects(placement,parts,false,out.asset.cartonNode>=0))return nullptr;
  V lo{INFINITY,INFINITY,INFINITY},hi{-INFINITY,-INFINITY,-INFINITY};
  for(auto&part:parts){
    if(!out.rigidBody)out.rigidBody=part.rigidBody;
    const bool carton=out.asset.Descendant(part.mesh.shapeBlock,out.asset.cartonNode);
    const bool mag=carton||out.asset.Descendant(part.mesh.shapeBlock,out.asset.clipNode);
    const bool slide=out.asset.Descendant(part.mesh.shapeBlock,out.asset.slideNode);
    if(!carton)for(size_t n=0;n<part.mesh.positions.size();n+=3){auto p=GamePoint({part.mesh.positions[n],part.mesh.positions[n+1],part.mesh.positions[n+2]});lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};}
    GpuObject gpu;if(!UploadCpuObject(part,0,0,0,gpu))continue;
    gpu.physicalWeapon=true;gpu.refFormId=0;out.objects.push_back(std::move(gpu));out.magazines.push_back(mag);out.slides.push_back(slide);out.bones.push_back(part.mesh.shapeBlock<out.asset.blocks.size()?out.asset.blocks[part.mesh.shapeBlock]:-1);
  }
  // An internal feed can have an animated socket but no detachable mesh.
  // In that case the player's actual AMMO record supplies the carried prop.
  if(item.weapon.LongGun()&&!item.weapon.CartonReload()&&
     std::none_of(out.magazines.begin(),out.magazines.end(),[](uint8_t shown){return shown!=0;})){
    const auto ammo=gPlayerSession->player.Definitions().items.find(item.weapon.ammo);
    if(ammo!=gPlayerSession->player.Definitions().items.end()&&!ammo->second.model.empty()){
      Fo3WorldPlacement ammoPlacement;ammoPlacement.baseFormId=ammo->first;ammoPlacement.baseRecordType="AMMO";
      ammoPlacement.modelPath=ammo->second.model;ammoPlacement.scale=1;
      parts.clear();V low{INFINITY,INFINITY,INFINITY},high{-INFINITY,-INFINITY,-INFINITY};
      if(BuildCpuObjects(ammoPlacement,parts)){
        for(auto& part:parts){
          GpuObject gpu;if(!UploadCpuObject(part,0,0,0,gpu))continue;
          for(size_t n=0;n+2<part.mesh.positions.size();n+=3){
            const auto p=GamePoint({part.mesh.positions[n],part.mesh.positions[n+1],part.mesh.positions[n+2]});
            low={std::min(low.x,p.x),std::min(low.y,p.y),std::min(low.z,p.z)};
            high={std::max(high.x,p.x),std::max(high.y,p.y),std::max(high.z,p.z)};
          }
          gpu.physicalWeapon=true;gpu.refFormId=0;out.looseAmmo.push_back(std::move(gpu));
        }
        if(fo3vr::Finite(low)&&fo3vr::Finite(high))out.ammoCentre=(low+high)*.5f;
      }
    }
  }
  const auto projectile=gPlayerSession->player.Definitions().weapons.projectiles.find(item.weapon.projectile);
  if(projectile!=gPlayerSession->player.Definitions().weapons.projectiles.end() && projectile->second.ImpactMissile()){
    Fo3WorldPlacement missile;
    missile.modelPath=projectile->second.model;missile.baseRecordType="PROJ";
    if(BuildCpuObjects(missile,parts))for(auto& part:parts){
      GpuObject gpu;
      if(UploadCpuObject(part,0,0,0,gpu)){gpu.physicalWeapon=true;out.projectileParts.push_back(std::move(gpu));}
    }
  }
  if(projectile!=gPlayerSession->player.Definitions().weapons.projectiles.end()&&!projectile->second.flashModel.empty()){
    placement.modelPath=projectile->second.flashModel;parts.clear();
    if(BuildCpuObjects(placement,parts))for(auto&part:parts){GpuObject gpu;if(UploadCpuObject(part,0,0,0,gpu)){gpu.physicalWeapon=true;out.flash.push_back(std::move(gpu));}}
  }
  out.centre=(lo+hi)*.5f;out.half=(hi-lo)*.5f;
  if(!melee)out.supportAxis=fo3vr::Unit(GamePoint(out.asset.muzzleForward));
  if(melee){
    // The longest mesh axis runs from the handle to the striking end.
    const auto h=out.half;
    out.supportAxis=h.x>=h.y&&h.x>=h.z?V{1,0,0}:h.y>=h.z?V{0,1,0}:V{0,0,1};
    const float halfLength=fo3vr::Dot(h,out.supportAxis);
    Matrix rightInWeapon;
    if(!fo3anim::Inverse(out.asset.handToWeapon,rightInWeapon))return nullptr;
    const float handle=fo3vr::Dot(GamePoint({rightInWeapon[12],rightInWeapon[13],rightInWeapon[14]})-out.centre,out.supportAxis);
    for(size_t n=0;n<out.strikePoints.size();++n)
      out.strikePoints[n]=out.centre+out.supportAxis*(std::copysign(halfLength,-handle)*(1.f-.28f*float(n)));
  }
  for(auto sound:{item.weapon.fire3D,item.weapon.fire2D,item.weapon.dry,item.weapon.equip,item.weapon.unequip})fo3audio::PreloadSound(sound);
  for(const auto&sound:out.asset.reloadSounds)fo3audio::PreloadSound(sound);
  out.ready=!out.objects.empty()&&fo3vr::Finite(out.half);
  const size_t magazineShapes=std::count(out.magazines.begin(),out.magazines.end(),uint8_t(1));
  Q6H_LOGI("WEAPON ASSET: base=%08X shapes=%zu grip=%s clipNode=%d slideNode=%d magazineShapes=%zu reloadFamily=%d muzzle=(%.4f %.4f %.4f)",
    form,out.objects.size(),aimPath.c_str(),out.asset.clipNode,out.asset.slideNode,magazineShapes,
    int(out.asset.ReloadInteraction(item.weapon)),out.asset.muzzle[0],out.asset.muzzle[1],out.asset.muzzle[2]);
  return out.ready?&out:nullptr;
}
// Ground models use the normal placement loader. They must not depend on
// a first-person skeleton, an aim clip, or firearm reload attachments.
Model* GroundModel(uint32_t form){
  const auto& item=gPlayerSession->player.Definitions().items.at(form);
  if(item.weapon.Physical())return Ensure(form);
  auto& out=models[form];
  if(out.attempted)return out.ready?&out:nullptr;
  out.attempted=true;
  if(item.groundModel.empty())return nullptr;
  Fo3WorldPlacement place;place.modelPath=item.groundModel;place.baseFormId=form;
  place.baseRecordType="MISC";place.scale=1;
  std::vector<CpuObject> parts;
  if(!BuildCpuObjects(place,parts,false,false))return nullptr;
  V lo{INFINITY,INFINITY,INFINITY},hi{-INFINITY,-INFINITY,-INFINITY};
  for(auto& part:parts){
    if(!out.rigidBody)out.rigidBody=part.rigidBody;
    const auto& vertices=part.mesh.positions;
    for(size_t i=0;i+2<vertices.size();i+=3){
      auto v=GamePoint({vertices[i],vertices[i+1],vertices[i+2]});
      lo={std::min(lo.x,v.x),std::min(lo.y,v.y),std::min(lo.z,v.z)};
      hi={std::max(hi.x,v.x),std::max(hi.y,v.y),std::max(hi.z,v.z)};
    }
    GpuObject gpu;if(!UploadCpuObject(part,0,0,0,gpu))continue;
    gpu.physicalWeapon=true;gpu.refFormId=0;out.objects.push_back(std::move(gpu));
    out.magazines.push_back(0);out.slides.push_back(0);out.bones.push_back(-1);
  }
  out.centre=(lo+hi)*.5f;out.half=(hi-lo)*.5f;
  out.ready=!out.objects.empty()&&std::isfinite(out.centre.x);
  return out.ready?&out:nullptr;
}
Matrix ToScene(const fo3weapon::WorldPose&p){
  fo3anim::Transform t;t.rotation={p.rotation[3],p.rotation[0],p.rotation[1],p.rotation[2]};auto m=fo3anim::ToMatrix(t);
  // Persist absolute FO3 world positions; frame origin changes across CELLs.
  m[12]=(p.position[0]-gSceneCenterXQ1730)/FO3_UNITS_PER_METRE;
  m[13]=FLOOR_Y+(p.position[2]-gSceneFloorZQ1730)/FO3_UNITS_PER_METRE;
  m[14]=SCENE_FORWARD-(p.position[1]-gSceneCenterYQ1730)/FO3_UNITS_PER_METRE;return m;
}
fo3weapon::WorldPose ToSave(const World&w){
  fo3weapon::WorldPose p;p.cell=w.cell;p.world=w.world;
  p.position={w.originX+w.pose[12]*FO3_UNITS_PER_METRE,w.originY-(w.pose[14]-SCENE_FORWARD)*FO3_UNITS_PER_METRE,w.originZ+(w.pose[13]-FLOOR_Y)*FO3_UNITS_PER_METRE};
  auto q=fo3anim::QuaternionFromMatrix(Rotation(w.pose).data());p.rotation={q[1],q[2],q[3],q[0]};
  const auto&v=w.motion.linearVelocity;const auto&a=w.motion.angularVelocity;p.velocity={v.x,v.y,v.z};p.angularVelocity={a.x,a.y,a.z};return p;
}
bool Physical(uint64_t id,const Model& model,const Matrix& modelPose,const Vec3& velocity={},const Vec3& angular={}){
  if(!id||!model.rigidBody)return false;auto& physics=fo3rigid::Live();const auto key=fo3rigid::WeaponId(id);
  if(physics.Has(key))return true;
  const auto c=model.rigidBody->centerGame;const V centre=Point(modelPose,GamePoint({c.x,c.y,c.z}));
  const auto bodyPose=Rigid(Rotation(modelPose),centre);
  if(!physics.Add(key,model.rigidBody->asset,bodyPose))return false;
  physics.Place(key,bodyPose,{velocity.x,velocity.y,velocity.z},{angular.x,angular.y,angular.z});return true;
}
void Advance(World&w,const Model& model,float){
  if(!Physical(w.id,model,w.pose,w.motion.linearVelocity,w.motion.angularVelocity))return;
  Matrix body;fo3rigid::V v,a;if(!fo3rigid::Live().Pose(fo3rigid::WeaponId(w.id),body,&v,&a))return;
  const auto c=model.rigidBody->centerGame;const auto local=GamePoint({c.x,c.y,c.z});
  w.pose=Rigid(Rotation(body),Position(body)-Direction(body,local));
  w.motion.linearVelocity={v[0],v[1],v[2]};w.motion.angularVelocity={a[0],a[1],a[2]};
}

bool Resident(const fo3weapon::WorldPose&p){
  if(!gExteriorWorldspaceQ1890)return p.world==0&&p.cell==gCurrentCellFormId;
  if(p.world!=gExteriorWorldspaceQ1890)return false;
  return p.world!=0x3c||fo3weapon::CollisionResident(p,gExteriorWindowGridXQ1890,gExteriorWindowGridYQ1890);
}
Matrix RawPrimaryHand(){Matrix raw;const float identity[4]{0,0,0,1};Q220ControllerDeltaMatrix({},identity,{gQ210RightHand[0],gQ210RightHand[1],gQ210RightHand[2]},gQ218RightHandQuat,raw.data());return raw;}
Matrix RawSupportHand(){Matrix raw;const float identity[4]{0,0,0,1};Q220ControllerDeltaMatrix({},identity,{gQ210LeftHand[0],gQ210LeftHand[1],gQ210LeftHand[2]},gQ218LeftHandQuat,raw.data());return raw;}
Matrix HandPose(const Model&m,int side=1,bool weapon=true){
  const int hand=fo3anim::FindBone(gVrSkeleton,side==1?"Bip01 R Hand":"Bip01 L Hand");
  if(hand<0)return pose;
  const auto bind=GameRigid(gVrSkeleton.bindGlobal[hand]);
  const auto&solved=gVrSolvedArms[side];
  Matrix root;std::copy(gQ210PlayerRoot,gQ210PlayerRoot+16,root.begin());
  auto wrist=solved.hand.Point({bind[12]+0,bind[13]+FLOOR_Y,bind[14]+SCENE_FORWARD});
  const auto local=Rigid(fo3vr::Multiply(solved.hand.rotation,Rotation(bind)),wrist);
  const auto wristWorld=fo3anim::Multiply(root,local);
  return weapon?fo3anim::Multiply(wristWorld,GameRigid(m.asset.handToWeapon)):wristWorld;
}
void Zones(){
  zonesReady=false;if(!gQ210PlayerBodyReady)return;
  Matrix root;std::copy(gQ210PlayerRoot,gQ210PlayerRoot+16,root.begin());auto body=Rotation(root);
  const int thigh=fo3anim::FindBone(gVrSkeleton,"Bip01 R Thigh"),pelvis=fo3anim::FindBone(gVrSkeleton,"Bip01 Pelvis");
  if(thigh<0||pelvis<0)return;
  hip=fo3weapon::Hip(VrPoint(Q211TransformPoint(gQ210PlayerRoot,VrSkeletonPoint(thigh))),body);
  if(fqsettings::options[fqsettings::Seated])
    hip.center=hip.center+fo3vr::Rotate(body,{0,.20f,-.06f});
  const auto shoulder=gShoulderZone.ready?V{gShoulderZone.shoulder[0],gShoulderZone.shoulder[1],gShoulderZone.shoulder[2]}:
    VrPoint(Q211TransformPoint(gQ210PlayerRoot,RuntimePoint(gVrArms[1].shoulder)));
  back=fo3weapon::Back(shoulder,body);
  pouch=fo3weapon::Pouch(VrPoint(Q211TransformPoint(gQ210PlayerRoot,VrSkeletonPoint(pelvis))),body);
  if(fqsettings::options[fqsettings::Seated])
    pouch.center=pouch.center+fo3vr::Rotate(body,{0,.18f,-.12f});
  zonesReady=true;
}
struct Flight {bool active=false;uint64_t instance=0;uint32_t projectile=0,base=0,attacker=0x14;V position{},velocity{},source{};float distance=0,limit=0,damage=0;uint64_t serial=0;};
uint64_t nextFlightSerial=0;
std::array<Flight,64> flights{};
uint32_t randomState=0x463351;
float Random(){randomState^=randomState<<13;randomState^=randomState>>17;randomState^=randomState<<5;return (randomState&0xffffff)/float(0x1000000);}
void ActorImpact(fo3player::Player& p,uint32_t attacker,uint32_t target,
                 uint32_t base,float damage,uint8_t region,V origin,
                 const fo3weapon::BodyPart* part=nullptr,bool vats=false){
  const float healthBefore=p.HealthPercentage(target);
  const bool provoke=attacker==fo3player::PlayerRef||target==fo3player::PlayerRef||
      !fo3npc::Friendly(fo3npc::Relationship(p,target,attacker));
  const bool targetInCombat=attacker==fo3player::PlayerRef&&std::any_of(gQ230NpcActors.begin(),gQ230NpcActors.end(),
      [&](const auto& actor){return actor.source.refFormId==target&&actor.runtime.activity==fo3npc::Activity::Combat;});
  if(attacker==fo3player::PlayerRef)damage+=p.CriticalBonus(base,target,Random()*100.f,vats);
  const float hpBefore=target==fo3player::PlayerRef?p.Health():0;
  if(!p.ApplyAttack(attacker,base,target,damage,part,provoke,targetInCombat))return;
  if(target==fo3player::PlayerRef){
    const float lost=hpBefore-p.Health();
    const auto source=p.Definitions().items.find(base);
    const float mult=source!=p.Definitions().items.end()?source->second.weapon.limbDamageMult:1.f;
    if(region)p.DamageLimb(region,lost,mult);
    else for(unsigned limb=1;limb<=6;++limb)p.DamageLimb(limb,lost/6.f,mult);
  }
  if(attacker==fo3player::PlayerRef&&target!=fo3player::PlayerRef){
    const double eventTime=std::chrono::duration<double>(Fo3GameplayNow().time_since_epoch()).count();
    for(auto& actor:gQ230NpcActors)if(actor.source.refFormId==target){
      actor.playerDetection.Hit(p.Definitions().sneakSettings,eventTime,{origin.x,origin.y,origin.z});
      actor.runtime.nextThink=0;
      break;
    }
  }
  if(Fo3DialogueFocus())EndFo3Dialogue("weapon damage");
  if(target!=fo3player::PlayerRef)
    Q230ActorHitReaction(target,region,healthBefore-p.HealthPercentage(target));
  Q6H_LOGI("NPC DAMAGE attacker=%08X weapon=%08X target=%08X region=%u damage=%.3f health=%.3f",
           attacker,base,target,unsigned(region),damage,p.ActorHealth(target));
}
void HeldShotEffects(const fo3player::Player& p,const fo3weapon::Definition& d,V muzzle,double now){
  if(d.soundLevel<=2){
    const auto& settings=p.Definitions().sneakSettings;
    const float strength=fo3sneak::Setting(settings,d.soundLevel==0?"iSoundLevelLoud":d.soundLevel==1?"iSoundLevelNormal":"iSoundLevelSilent");
    const double time=std::chrono::duration<double>(Fo3GameplayNow().time_since_epoch()).count();
    gPlayerDetectionShot={{muzzle.x,muzzle.y,muzzle.z},time,strength,p.IsSneaking()};
  }
  const auto projectile=p.Definitions().weapons.projectiles.find(d.projectile);
  if(projectile!=p.Definitions().weapons.projectiles.end())flashUntil=now+projectile->second.flashDuration;
  fo3audio::Gunshot(d.fire3D?d.fire3D:d.fire2D,0,0);
  Pulse(1,std::clamp(d.rumbleRight,.15f,.65f));
  recoil=1;
}
// Resolve a weapon blast at the swept impact point. Route the contact and
// area damage through a single weapon hit for each affected actor.
void Detonate(fo3player::Player& player,uint32_t explosion,uint32_t attacker,uint32_t weapon,
              V point,V source,uint32_t direct,float contactDamage,uint8_t region){
  const auto& effect=player.Definitions().explosions.at(explosion);
  fo3script::Action action;
  action.kind=fo3script::ActionKind::Explosion;action.reference=attacker;action.form=explosion;
  action.world=gExteriorWorldspaceQ1890;action.cell=gCurrentCellFormId;
  action.position={gSceneCenterXQ1730+point.x*FO3_UNITS_PER_METRE,
      gSceneCenterYQ1730-(point.z-SCENE_FORWARD)*FO3_UNITS_PER_METRE,
      gSceneFloorZQ1730+(point.y-FLOOR_Y)*FO3_UNITS_PER_METRE};
  player.QueueScriptAction(std::move(action));
  auto apply=[&](uint32_t target,V nearest,V centre){
    const float distance=target==direct?0.f:fo3vr::Length(nearest-point)*FO3_UNITS_PER_METRE;
    float damage=effect.damage*effect.RadialFraction(distance,effect.radius);
    if(target!=direct && damage>0 && !(effect.flags&0x10)){
      const auto ray=fo3vr::Unit(centre-point);
      Fo3WorldSurfaceHit obstruction;
      if(TraceFo3WorldSurface(point.x,point.y,point.z,ray.x,ray.y,ray.z,
          fo3vr::Length(centre-point),0,target,&obstruction))return;
    }
    if(attacker==fo3player::PlayerRef)damage=player.AidEntryPoint(0,damage);
    if(target==direct)damage+=contactDamage;
    if(damage<=0)return;
    if(target==attacker && target==fo3player::PlayerRef)
    {
      const float hp=player.Health();
      player.DamageHealth(damage*fqsettings::DamageScale(false,true)*(1-player.DamageResistance(target)/100.f));
      for(unsigned i=1;i<=6;++i)player.DamageLimb(i,(hp-player.Health())/6.f,1);
    }
    else ActorImpact(player,attacker,target,weapon,damage,target==direct?region:0,source);
  };
  for(auto& actor:gQ230NpcActors){
    const auto id=actor.source.refFormId;
    if(actor.runtime.offScene||player.ActorGhost(id)||player.ActorHealth(id)<=0)continue;
    std::array<float,3> lo{},hi{};
    if(!Q230LiveBounds(actor,lo,hi))continue;
    apply(id,{std::clamp(point.x,lo[0],hi[0]),std::clamp(point.y,lo[1],hi[1]),std::clamp(point.z,lo[2],hi[2])},
             {(lo[0]+hi[0])*.5f,(lo[1]+hi[1])*.5f,(lo[2]+hi[2])*.5f});
  }
  const V head{gQ210Head[0],gQ210Head[1],gQ210Head[2]};
  apply(fo3player::PlayerRef,head,head);
}
bool Hit(uint64_t instance,V origin,V direction,float limit,uint32_t base,float damage,
         uint32_t attacker=0x14,const V* attackSource=nullptr,uint32_t explosion=0){
  if(!gPlayerSession)return false;
  auto&p=gPlayerSession->player;uint32_t target=0;uint8_t region=0;float nearest=limit;
  for(auto&actor:gQ230NpcActors){
    if(actor.source.refFormId==attacker||p.ActorGhost(actor.source.refFormId)||p.ActorHealth(actor.source.refFormId)<=0)continue;
    // Visibility envelopes are broad phase only; actual skinned authored
    // surfaces determine whether a bullet hits the actor.
    std::array<float,3> liveLo{},liveHi{};float entry=0;
    if(!Q230LiveBounds(actor,liveLo,liveHi)||
       !fo3interaction::Box({origin.x,origin.y,origin.z},{direction.x,direction.y,direction.z},
      {liveLo[0],liveLo[1],liveLo[2]},{liveHi[0],liveHi[1],liveHi[2]},nearest,entry))continue;
    const fo3interaction::Point o{origin.x,origin.y,origin.z},d{direction.x,direction.y,direction.z};
    for(const auto&rig:actor.rigs){
      for(size_t v=0;v+2<rig.hitVertices.size();v+=3){
        std::array<fo3interaction::Point,3> triangle;
        for(size_t corner=0;corner<3;corner++){
          const auto blended=fqskin::Blend(rig.skin.mapping.attributes.data()+(v+corner)*8,rig.skin.palette,false);
          triangle[corner]=fqskin::Transform(blended.data(),rig.hitVertices[v+corner].data(),false);
        }
        if(fo3weapon::Surface(o,d,triangle[0],triangle[1],triangle[2],nearest)){target=actor.source.refFormId;region=v/3<rig.hitRegions.size()?rig.hitRegions[v/3]:0;}
      }
    }
  }
  if(attacker!=0x14&&p.Health()>0) {
    // Exact current VR skin, then the canonical player root. No combat-only
    // player capsule or separately-owned health.
    for(const auto& part:gQ211PlayerRigParts)for(size_t v=0;v+2<part.bindExpanded.size()/18;v+=3){
      std::array<fo3interaction::Point,3> triangle;
      for(size_t corner=0;corner<3;++corner){
        const auto blended=fqskin::Blend(part.skin.mapping.attributes.data()+(v+corner)*8,part.skin.palette,true);
        const auto local=fqskin::Transform(blended.data(),part.bindExpanded.data()+(v+corner)*18,false);
        const auto point=Q211TransformPoint(gQ210PlayerRoot,{local[0],local[1],local[2]});triangle[corner]={point.x,point.y,point.z};
      }
      if(fo3weapon::Surface({origin.x,origin.y,origin.z},{direction.x,direction.y,direction.z},triangle[0],triangle[1],triangle[2],nearest)){
        target=fo3player::PlayerRef;
        // Resolve the struck limb from the skin weights of the actual hit triangle.
        std::array<float,7> weights{};
        for(size_t j=4*v;j<4*(v+3)&&j<part.expandedBoneIndices.size()&&j<part.expandedBoneWeights.size();++j){
          const size_t bone=part.expandedBoneIndices[j];
          if(bone<part.boneNames.size()&&part.expandedBoneWeights[j]>0)
            weights[size_t(fo3weapon::BoneRegion(part.boneNames[bone]))]+=part.expandedBoneWeights[j];
        }
        region=uint8_t(std::max_element(weights.begin(),weights.end())-weights.begin());
      }
    }
  }
  Fo3WorldSurfaceHit surface;
  const bool worldHit=TraceFo3WorldSurface(origin.x,origin.y,origin.z,direction.x,direction.y,direction.z,nearest,attacker,target,&surface);
  if(target&&(!worldHit||surface.distance>=nearest)){
    if(explosion)Detonate(p,explosion,attacker,base,origin+direction*nearest,*attackSource,target,damage,region);
    else ActorImpact(p,attacker,target,base,damage,region,attackSource?*attackSource:origin);
    return true;
  }
  if(worldHit){
    if(explosion)Detonate(p,explosion,attacker,base,origin+direction*std::max(0.f,surface.distance-.005f),*attackSource,0,0,0);
    if(surface.reference&&!p.Definitions().actorPlacements.count(surface.reference))
      p.QueueWeaponHit(surface.reference,attacker,base);
    return true;
  }
  return false;
}
void EmitShot(uint64_t instance,uint32_t attacker,uint32_t base,const fo3weapon::Definition&d,V muzzle,V forward,V right,V up,float shotDamage){
  if(attacker!=fo3player::PlayerRef){
    const V delta=muzzle-V{gQ210Head[0],gQ210Head[1],gQ210Head[2]};
    const float horizontal=std::hypot(delta.x,delta.z),yaw=gQ210Head[3];
    const float pan=horizontal>.001f?(delta.x*std::cos(yaw)-delta.z*std::sin(yaw))/horizontal:0;
    fo3audio::Gunshot(d.fire3D,fo3vr::Length(delta)*FO3_UNITS_PER_METRE,pan);
  }
  const auto& defs=gPlayerSession->player.Definitions().weapons;
  const auto q=defs.projectiles.find(d.projectile);if(q==defs.projectiles.end())return;
  const auto& projectile=q->second;
  for(unsigned pellet=0;pellet<d.pellets;++pellet){
    const float angle=Random()*2*fo3vr::Pi,spread=std::tan((d.minSpread+(attacker==fo3player::PlayerRef?gPlayerSession->player.ArmSpread():0.f))*fo3vr::Pi/180)*std::sqrt(Random());
    const auto direction=fo3vr::Unit(forward+right*(std::cos(angle)*spread)+up*(std::sin(angle)*spread));
    const float limit=projectile.range/FO3_UNITS_PER_METRE;
    const float damage=shotDamage/d.pellets;
    if(projectile.Hitscan())Hit(instance,muzzle,direction,limit,base,damage,attacker);
    else for(auto&f:flights)if(!f.active){f={true,instance,d.projectile,base,attacker,muzzle,direction*(projectile.speed/FO3_UNITS_PER_METRE),muzzle,0,limit,damage,++nextFlightSerial};break;}
  }
}
void Shoot(uint64_t instance,const fo3weapon::Definition&d,const Model&model,float shotDamage){
  const auto&defs=gPlayerSession->player.Definitions().weapons;const auto q=defs.projectiles.find(d.projectile);if(q==defs.projectiles.end())return;
  const auto muzzle=Point(pose,GamePoint(model.asset.muzzle));
  // Models are authored with their barrel along local X. Named muzzle anchor
  // supplies origin; the original minimum spread supplies the angular cone.
  auto forward=fo3vr::Unit(Direction(pose,GamePoint(model.asset.muzzleForward)));auto right=fo3vr::Unit(Direction(pose,{0,0,1})),up=fo3vr::Unit(Direction(pose,{0,0,-1}));
  const auto* owned=gPlayerSession->player.Weapon(instance);if(!owned)return;
  EmitShot(instance,0x14,owned->formId,d,muzzle,forward,right,up,shotDamage);
}
void AdvanceFlights(float dt){
  for(auto&f:flights){if(!f.active)continue;
    const auto q=gPlayerSession->player.Definitions().weapons.projectiles.find(f.projectile);
    if(q==gPlayerSession->player.Definitions().weapons.projectiles.end()){f.active=false;continue;}
    float remaining=dt;
    while(remaining>1e-5f&&f.active){const float step=std::min(remaining,.016f);remaining-=step;
      f.velocity.y-=q->second.gravity*9.80665f*step;const auto move=f.velocity*step;const float distance=fo3vr::Length(move);
      const float travel=std::min(distance,f.limit-f.distance);
      if(travel<=0||Hit(f.instance,f.position,fo3vr::Unit(move),travel,f.base,f.damage,f.attacker,&f.source,q->second.ImpactMissile()?q->second.explosion:0)){f.active=false;break;}
      f.position=f.position+move;f.distance+=distance;if(f.distance>=f.limit)f.active=false;
    }
  }
}
void RetireReload(){
  animatedReload={};handReload={};magazine=charging=support=pouchNearby=false;
  supportAim={};reloadHandWeight=chargeTravel=0;primeStarted=cartonNearSince=-1;
}
void Draw(uint64_t id,uint32_t form,fo3weapon::DrawSource source=fo3weapon::DrawSource::Holster){
  auto& player=gPlayerSession->player;
  if(!player.Equip(id))return;
  const auto& d=player.Definitions().items.at(form).weapon;
  drawnFrom=source;
  if(source==fo3weapon::DrawSource::Holster)holsterSlots[d.BackHolster()?1:0]=id;
  stowAccess.Reset();active=id;held=true;rawHeldReady=false;inside=false;
  RetireReload();motion={};Pulse(1);fo3audio::SoundEvent(d.equip);Log("DRAW",id,form);
}
Matrix HolsterPose(const fo3weapon::Definition& weapon,const Model* model){
  const bool onBack=weapon.BackHolster();
  const auto& zone=onBack?back:hip;
  const auto display=onBack?fo3weapon::BackDisplay(zone):fo3weapon::HipDisplay(zone);
  auto rotation=fo3vr::Axis({0,0,1},onBack?fo3vr::Pi*.5f:-fo3vr::Pi*.5f);
  if(weapon.animation==9 && model){
    // The launcher can be authored along a different axis from a rifle.
    // Stand its muzzle up and preserve the existing roll where possible.
    const V forward=model->supportAxis;
    const R correction=fo3vr::FrameRotation(fo3vr::Rotate(rotation,forward),
        {0,0,1},{0,1,0},{0,0,1});
    rotation=fo3vr::Multiply(correction,rotation);
  }
  if(weapon.TwoHandMelee()&&model){
    const auto strikingEnd=model->strikePoints.front()-model->centre;
    rotation=fo3weapon::TwoHand(fo3vr::Axis({0,1,0},0),{},{0,-1,0},strikingEnd);
  }
  return Rigid(fo3vr::Multiply(zone.body,rotation),display);
}
const fo3player::Stack* Slot(const fo3player::Player& player,bool longGun){
  return fo3weapon::Holstered(player,longGun,active,holsterSlots[longGun?1:0],[](uint32_t form){auto i=models.find(form);return i!=models.end()&&i->second.ready;});
}
void DrawWeaponPart(GpuObject& object,const Matrix& matrix,bool alpha,fqspacewarp::Placement placement,
                    const std::array<float,4>* headClearance=nullptr){
  if(object.alphaBlend!=alpha)return;
  std::copy(matrix.begin(),matrix.end(),object.q220DynamicTransform);
  PrepareFo3InteriorObjectLights(object,nullptr);
  glDepthMask(object.zBufferWriteQ1200?GL_TRUE:GL_FALSE);glEnable(GL_DEPTH_TEST);
  if(alpha){glEnable(GL_BLEND);glBlendFunc(Q1150BlendFactor(object.alphaSourceBlend,true),Q1150BlendFactor(object.alphaDestBlend,false));}
  if(headClearance)glUniform4fv(gWeaponHeadClearanceLocation,1,headClearance->data());
  DrawSceneObject(object,false,placement,headClearance);
  if(headClearance)glUniform4f(gWeaponHeadClearanceLocation,0,0,0,0);
}
void DrawModel(Model&m,fqspacewarp::Placement placement,const Matrix&root,bool alpha,bool onlyMag=false,bool removeMag=false,float action=0,bool animated=false){
  auto transform=root;
  // Uploaded vertices include the runtime's fixed model-space origin.
  auto offset=fo3anim::Identity();offset[13]=-FLOOR_Y;offset[14]=-SCENE_FORWARD;transform=fo3anim::Multiply(root,offset);
  if(onlyMag&&!m.looseAmmo.empty()){
    const auto at=Rigid(fo3vr::Identity(),GamePoint(m.asset.clip)-m.ammoCentre);
    const auto matrix=fo3anim::Multiply(fo3anim::Multiply(root,at),offset);
    for(auto& part:m.looseAmmo)DrawWeaponPart(part,matrix,alpha,placement);
    return;
  }
  const auto& headSphere=gFirstPersonEyeClearance;
  for(size_t n=0;n<m.objects.size();n++){
    const bool hiddenCarton=m.asset.cartonNode>=0&&(!animated||!m.cartonVisible);
    if((onlyMag&&!m.magazines[n])||(!onlyMag&&m.magazines[n]&&(removeMag||hiddenCarton)))continue;
    auto&o=m.objects[n];if(o.alphaBlend!=alpha)continue;
    auto partTransform=transform;
    if(animated&&n<m.bones.size()&&m.bones[n]>=0&&size_t(m.bones[n])<m.reloadModel.delta.size())partTransform=fo3anim::Multiply(fo3anim::Multiply(root,GameRigid(m.reloadModel.delta[size_t(m.bones[n])])),offset);
    if(action>0&&m.slides[n]){auto travel=fo3anim::Identity();travel[12]=-action*m.supportAxis.x;travel[13]=-action*m.supportAxis.y;travel[14]=-action*m.supportAxis.z;partTransform=fo3anim::Multiply(transform,travel);}
    bool clipAtHead=false;
    if(held&&placement.kind==PlacementKind::Weapon&&placement.id==active){
      // Original rifles can combine stock, receiver, sights and barrel in a single draw.
      // Only request fragment clipping when the transformed draw bounds touch the sphere.
      const V low{o.minX,o.minY,o.minZ},high{o.maxX,o.maxY,o.maxZ};
      const V head{headSphere[0],headSphere[1],headSphere[2]};
      clipAtHead=fo3weapon::BoxDistance(Rotation(partTransform),Position(partTransform),head,
                                        (low+high)*.5f,(high-low)*.5f)<headSphere[3];
    }
    DrawWeaponPart(o,partTransform,alpha,placement,clipAtHead?&headSphere:nullptr);
  }
}
#include "fo3-waist-stimpak.inc"
#include "fo3-chest-grenade.inc"
void DrawFlash(Model&m,uint64_t instance,bool alpha){
  auto transform=fo3anim::Multiply(pose,GameRigid(m.asset.nodes.bindGlobal[m.asset.muzzleNode]));
  auto offset=fo3anim::Identity();offset[13]=-FLOOR_Y;offset[14]=-SCENE_FORWARD;transform=fo3anim::Multiply(transform,offset);
  for(auto&o:m.flash){if(o.alphaBlend!=alpha)continue;std::copy(transform.begin(),transform.end(),o.q220DynamicTransform);PrepareFo3InteriorObjectLights(o,nullptr);glDepthMask(o.zBufferWriteQ1200?GL_TRUE:GL_FALSE);glEnable(GL_DEPTH_TEST);if(alpha){glEnable(GL_BLEND);glBlendFunc(Q1150BlendFactor(o.alphaSourceBlend,true),Q1150BlendFactor(o.alphaDestBlend,false));}DrawSceneObject(o,false,{PlacementKind::Weapon,instance});}
}
// The left controller transports the rendered inventory prop. Keep inventory
// mutations at the two boundaries (removed from the socket, released into it).
// A short gun without a usable magazine grip has no manual transfer
// handler. Use the existing B reload there, including in manual mode.
bool UsesButtonReload(const fo3weapon::Definition& d,const Model& m){
  if(!fo3weapon::ManualReloadEnabled())return true;
  if(d.LongGun())return false;
  return m.asset.ReloadInteraction(d)!=fo3weapon::ReloadFamily::DetachablePistol||!m.asset.hasMagazineGrip;
}
void PrepareReloadGuide(const fo3player::Stack& s,const fo3weapon::Definition& d,
                        const Model& m,int reserve,double now){
  using namespace fo3weapon;
  const auto family=m.asset.ReloadInteraction(d);
  ReloadView v;
  v.broken=s.condition<=0;
  v.empty=s.loadedRounds<d.ammoUse;
  v.spare=reserve>0;
  v.needsAction=s.needsAction;
  v.button=UsesButtonReload(d,m);
  v.playing=bool(animatedReload);
  v.supporting=support;
  v.leftBusy=chestGrenade.hand==0||stim.hand==0||gQ220Grab[0].active;
  v.carton=family==ReloadFamily::Carton;
  v.individual=m.asset.individualAmmo&&d.LongGun();
  v.pistol=family==ReloadFamily::DetachablePistol;
  v.charging=charging;
  v.carrying=magazine;
  v.grip=handReload.grip;
  const auto socket=Point(pose,GamePoint(m.asset.clip));
  v.aligned=v.carton?cartonNearSince>=0:handReload.aligned;
  if(magazine&&v.pistol)
    v.aligned=fo3vr::Length(Point(magPose,GamePoint(m.asset.clip))-socket)<.09f&&
              InsertionZone(VrPoint(gWeaponPalm[0]),Point(pose,m.centre),m.half);
  const auto hint=NextReloadHint(v);
  V anchor{};
  switch(hint.target){
    case ReloadTarget::Pouch:anchor=pouch.center;break;
    case ReloadTarget::Socket:anchor=socket;break;
    case ReloadTarget::Slide:anchor=Point(pose,GamePoint(m.asset.slide));break;
    case ReloadTarget::Pull:anchor=Point(pose,chargeStart-m.supportAxis*.045f);break;
    case ReloadTarget::Pour:anchor=Position(fo3anim::Multiply(pose,GameRigid(m.asset.cartonPour)));break;
    case ReloadTarget::None:break;
  }
  fo3reloadui::Prepare(hint,anchor,now);
}
void UpdateLongReload(fo3player::Player& p,const fo3player::Stack& stack,Model& m,
                      const fo3weapon::Definition& d,V left,bool tracked,double now){
  const auto id=stack.id;const auto form=stack.formId;
  const bool single=m.asset.individualAmmo;
  const bool action=m.asset.ReloadInteraction(d)==fo3weapon::ReloadFamily::DetachableRifle;
  const V local=GamePoint(m.asset.clip),socket=Point(pose,local);
  auto dropProp=[&](const Matrix& released){
    ejectPose=released;ejectVelocity={0,-.3f,0};ejectUntil=now+3;ejectForm=form;++ejectionSerial;
  };
  auto eject=[&](bool falling){
    if(!p.EjectMagazine(id))return false;
    if(falling)dropProp(pose);
    if(!m.asset.reloadSounds[1].empty())fo3audio::NamedSound(m.asset.reloadSounds[0]);
    Pulse(0);FlushFo3PlayerState();return true;
  };
  if(inputs.eject&&!single&&!stack.needsAction&&!handReload&&!charging){
    eject(true);return;
  }
  if(!tracked||gQ220Grab[0].active){handReload={};charging=pouchNearby=false;return;}
  const bool needsSpare=single?stack.loadedRounds<d.clip:stack.needsAction&&!stack.loadedRounds;
  const bool inPouch=!support&&!handReload&&needsSpare&&p.AmmoReserve(d.ammo)>0&&pouch.Contains(left,true);
  if(inPouch&&!pouchNearby)Pulse(0,.12f);
  pouchNearby=inPouch;
  if(inputs.l&&!support&&!handReload&&!charging){
    const bool remove=!single&&!stack.needsAction&&fo3vr::Length(left-socket)<.08f;
    if(inPouch||remove){
      handReload.Grab(inPouch);
      if(remove)magStart=pose;
      else if(m.asset.hasMagazineGrip)
        magStart=fo3anim::Multiply(HandPose(m,0,false),GameRigid(m.asset.magazineInLeft));
      else{
        const R rotation=Rotation(RawSupportHand());
        magStart=Rigid(rotation,left-fo3vr::Rotate(rotation,local));
      }
      magPalm=left;std::copy(gQ218LeftHandQuat,gQ218LeftHandQuat+4,magQuat);
      Pulse(0,.2f);
    }else if(action&&stack.needsAction&&stack.loadedRounds&&fo3vr::Length(left-Point(pose,GamePoint(m.asset.slide)))<.10f){
      Matrix inverse;
      if(fo3anim::Inverse(pose,inverse)){chargeStart=Point(inverse,left);chargeTravel=0;charging=true;Pulse(0,.12f);}
    }
  }
  if(handReload){
    Matrix delta;Q220ControllerDeltaMatrix(RuntimePoint(magPalm),magQuat,gWeaponPalm[0],gQ218LeftHandQuat,delta.data());
    magPose=fo3anim::Multiply(delta,magStart);
    const bool wasAligned=handReload.aligned,removed=handReload.grip==fo3weapon::AmmoGrip::Removed;
    const bool released=gQ217FingerGrip[0]<=.25f;
    const auto event=handReload.Update(tracked,released,fo3vr::Length(Point(magPose,local)-socket));
    if(handReload.aligned&&!wasAligned)Pulse(0,.14f);
    if(removed&&released)dropProp(magPose);
    if(event==fo3weapon::AmmoTransfer::Eject){
      if(!eject(false))handReload={};
      else if(released)dropProp(magPose);
    }
    if(event==fo3weapon::AmmoTransfer::Insert){
      const bool seated=action?p.LoadMagazine(id):p.InsertWeaponAmmo(id,single);
      if(seated){
        fo3audio::NamedSound(m.asset.reloadSounds[1].empty()?m.asset.reloadSounds[0]:m.asset.reloadSounds[1]);
        Pulse(0,.32f);FlushFo3PlayerState();Log("HAND RELOAD INSERT",id,form);
      }
    }
    return;
  }
  if(charging){
    chargeTravel=fo3weapon::RearwardPull(Rotation(pose),Position(pose),left,chargeStart,m.supportAxis);
    if(chargeTravel>=.045f&&p.ChamberWeapon(id)){
      charging=false;Pulse(0);fo3audio::NamedSound(m.asset.reloadSounds[2]);FlushFo3PlayerState();
    }
    if(gQ217FingerGrip[0]<=.25f)charging=false;
  }
}
} // namespace weaponruntime

void WeaponLeftFingerPose(std::unordered_map<std::string,Q211Delta>& fingers){
  using namespace weaponruntime;
  if(!held||(!supportAim.weight&&!reloadHandWeight)||!gPlayerSession)return;
  const auto* gun=gPlayerSession->player.EquippedWeapon();
  if(!gun||gun->id!=active)return;
  const auto entry=models.find(gun->formId);
  if(entry==models.end())return;
  auto& m=entry->second;
  auto jointPose=[&](const fo3weapon::GripJoint& joint){
    const auto matrix=GameRigid(joint.delta);
    const auto pivot=GamePoint(fo3anim::Point(gVrSkeleton.bindGlobal[joint.avatar],{}));
    const auto point=Point(matrix,pivot);
    fo3anim::Transform out;
    out.rotation=fo3anim::QuaternionFromMatrix(Rotation(matrix).data());
    out.translation={point.x,point.y+FLOOR_Y,point.z+SCENE_FORWARD};
    return out;
  };
  if(m.fingerRig!=gQ211RigRevision){
    m.fingers.Bind(m.asset.firstPerson,gVrSkeleton);
    m.fingers.Sample(gVrSkeleton,m.asset.aimLocals);
    m.gripShape.clear();
    for(const auto& joint:m.fingers.joints)m.gripShape.push_back(jointPose(joint));
    m.fingerRig=gQ211RigRevision;
  }
  if(reloadHandWeight>0)m.fingers.Sample(gVrSkeleton,m.reloadHands.local);
  for(size_t i=0;i<m.fingers.joints.size();++i){
    const auto& joint=m.fingers.joints[i];
    auto& delta=fingers[joint.name];
    const auto pivot=VrSkeletonPoint(joint.avatar),tracked=Q211ApplyDelta(delta,pivot);
    fo3anim::Transform result;
    result.rotation=fo3anim::QuaternionFromMatrix(delta.r);
    result.translation={tracked.x,tracked.y,tracked.z};
    if(supportAim.weight>0)result=fo3anim::MixTransform(result,m.gripShape[i],supportAim.weight);
    if(reloadHandWeight>0)result=fo3anim::MixTransform(result,jointPose(joint),reloadHandWeight);
    const V point{result.translation[0],result.translation[1],result.translation[2]};
    const auto rotation=Rotation(fo3anim::ToMatrix(result));
    delta=RuntimeDelta(fo3vr::Segment(VrPoint(pivot),{1,0,0},point,rotation));
  }
}
// Apply the support and reload contacts only to the final visual solve. The
// preliminary solve supplies independent tracking samples to gameplay/physics.
void WeaponLeftHandPose(fo3vr::V& target,fo3vr::R& rotation){
  using namespace weaponruntime;
  if(!held||(!supportAim.weight&&!reloadHandWeight)||!gPlayerSession||!gVrArms[0].valid)return;
  const auto* gun=gPlayerSession->player.EquippedWeapon();
  if(!gun||gun->id!=active)return;
  const auto model=models.find(gun->formId);
  if(model==models.end())return;
  const auto& m=model->second;
  const int hand=fo3anim::FindBone(gVrSkeleton,"Bip01 L Hand");
  Matrix root,inverseRoot;
  std::copy(gQ210PlayerRoot,gQ210PlayerRoot+16,root.begin());
  if(hand<0||!fo3anim::Inverse(root,inverseRoot))return;
  const Matrix weapon=fo3anim::Multiply(inverseRoot,pose);
  const R inverseBind=fo3vr::Transpose(Rotation(GameRigid(gVrSkeleton.bindGlobal[hand])));
  auto handRotation=[&](const Matrix& wrist){
    // Strip uniform avatar scale before converting to a quaternion.
    return fo3vr::Multiply(fo3vr::Frame(Direction(wrist,{1,0,0}),Direction(wrist,{0,0,1})),inverseBind);
  };
  auto blend=[&](V palm,R desired,float weight){
    if(!fo3vr::Finite(palm))return;
    target=target+(palm-target)*weight;
    fo3anim::Transform from,to;
    from.rotation=fo3anim::QuaternionFromMatrix(rotation.data());
    to.rotation=fo3anim::QuaternionFromMatrix(desired.data());
    rotation=Rotation(fo3anim::ToMatrix(fo3anim::MixTransform(from,to,weight)));
  };
  if(supportAim.weight>0){
    const auto wrist=fo3anim::Multiply(weapon,GameRigid(m.asset.weaponToLeft));
    const auto desired=handRotation(wrist);
    // Retarget the original wrist to the avatar's actual palm anchor, keeping
    // any allowed slide along a melee handle in weapon space.
    const auto slide=Direction(weapon,supportLocal-GamePoint(m.asset.support));
    blend(Position(wrist)+slide+fo3vr::Rotate(desired,gVrArms[0].palm-gVrArms[0].wrist),
          desired,supportAim.weight);
  }
  if(reloadHandWeight<=0)return;
  const int left=fo3anim::FindBone(m.asset.firstPerson,"Bip01 L Hand");
  const int anchor=fo3anim::FindBone(m.asset.firstPerson,"Weapon");
  Matrix inverse;
  if(left<0||anchor<0||size_t(std::max(left,anchor))>=m.reloadHands.global.size()||
     !fo3anim::Inverse(m.reloadHands.global[anchor],inverse))return;
  const auto wrist=fo3anim::Multiply(weapon,GameRigid(fo3anim::Multiply(inverse,m.reloadHands.global[left])));
  const auto desired=handRotation(wrist);
  blend(Position(wrist)+fo3vr::Rotate(desired,gVrArms[0].palm-gVrArms[0].wrist),desired,reloadHandWeight);
}
bool WeaponHeld(){return weaponruntime::held;}
// The left hand owns the spare magazine/charging gesture; arm raise must not
// switch to Pip-Boy focus and retire its reload state.
bool WeaponReloadActive(){
  const auto* gun=gPlayerSession?gPlayerSession->player.EquippedWeapon():nullptr;
  return weaponruntime::chestGrenade.hand>=0||weaponruntime::stim.hand>=0||weaponruntime::support||weaponruntime::handReload||weaponruntime::animatedReload||fo3weapon::ReloadOwnsLeftHand(weaponruntime::magazine,
    weaponruntime::charging,weaponruntime::held,
    gun&&gun->needsAction&&!gPlayerSession->player.Definitions().items.at(gun->formId).weapon.CartonReload());
}
void WeaponPersistWorld(){
  using namespace weaponruntime;if(!gPlayerSession)return;
  for(const auto&e:world)gPlayerSession->player.UpdateWorldWeapon(e.first,ToSave(e.second));
}
void WeaponShutdown(){
  using namespace weaponruntime;WeaponPersistWorld();for(const auto&e:world)fo3rigid::Live().Remove(fo3rigid::WeaponId(e.first));if(active)fo3rigid::Live().Remove(fo3rigid::WeaponId(active));for(auto&e:models){Q74DeleteGpuObjects(e.second.objects);Q74DeleteGpuObjects(e.second.flash);Q74DeleteGpuObjects(e.second.looseAmmo);Q74DeleteGpuObjects(e.second.projectileParts);}models.clear();world.clear();
  Q74DeleteGpuObjects(stim.parts);stim={};
  for(auto& mesh:grenadeMeshes)Q74DeleteGpuObjects(mesh.second.parts);
  grenadeMeshes.clear();chestGrenade={};thrownGrenades={};
  active=0;held=false;stowAccess.Reset();zonesReady=false;holsterSlots[0]=holsterSlots[1]=0;RetireReload();inputs={};flights={};ejectUntil=flashUntil=last=0;ammoText[0]=0;fo3ammoui::Shutdown();fo3reloadui::Shutdown();
}
void WeaponRender(bool alpha){
  using namespace weaponruntime;if(!gPlayerSession||IsFo3LoadingVisible())return;
  const auto&p=gPlayerSession->player;const auto*s=p.EquippedWeapon();
  for(const auto& f:flights)if(f.active){
    const auto model=models.find(f.base);
    if(model==models.end()||model->second.projectileParts.empty())continue;
    const auto rotation=fo3vr::FrameRotation({0,0,-1},{0,1,0},fo3vr::Unit(f.velocity),{0,1,0});
    const auto transform=Rigid(rotation,f.position-fo3vr::Rotate(rotation,{0,FLOOR_Y,SCENE_FORWARD}));
    for(auto& shape:model->second.projectileParts)
      DrawWeaponPart(shape,transform,alpha,{PlacementKind::Projectile,f.serial});
  }
  if(chestGrenade.instance)RenderGrenade(p.Definitions().items.at(chestGrenade.form).model,chestGrenade.position,
      chestGrenade.rotation,alpha,{PlacementKind::ChestGrenade,chestGrenade.instance});
  for(const auto& f:thrownGrenades)if(f.serial){
    const auto& item=p.Definitions().items.at(f.form);
    RenderGrenade(p.Definitions().weapons.projectiles.at(item.weapon.projectile).model,f.flight.position,f.flight.rotation,
                  alpha,{PlacementKind::Projectile,f.serial});
  }
  if(stim.visible)for(auto& part:stim.parts)
    DrawWeaponPart(part,stim.transform,alpha,{PlacementKind::WaistStimpak,stim.form});
  if(s&&s->id==active){auto m=models.find(s->formId);if(m!=models.end()&&m->second.ready){
    DrawModel(m->second,{PlacementKind::Weapon,s->id},pose,alpha,false,!animatedReload&&(((s->needsAction||m->second.asset.individualAmmo)&&s->loadedRounds==0)||handReload.grip==fo3weapon::AmmoGrip::Seated),
              charging?chargeTravel:0,(animatedReload&&m->second.asset.ReloadClipSeconds()>0)||primeStarted>=0);
    if(magazine||handReload)DrawModel(m->second,{PlacementKind::SpareMagazine,s->id},magPose,alpha,true);
    else if(held&&fo3weapon::ManualReloadEnabled()&&!animatedReload&&
            m->second.asset.ReloadInteraction(p.Definitions().items.at(s->formId).weapon)==fo3weapon::ReloadFamily::Carton&&
            p.CanReloadWeapon(s->id)){
      const auto local=m->second.asset.nodes.bindGlobal[m->second.asset.cartonNode];
      DrawModel(m->second,{PlacementKind::SpareMagazine,s->id},Rigid(pouch.body,pouch.center-fo3vr::Rotate(pouch.body,Position(GameRigid(local)))),alpha,true);
    }
    else if(held&&!UsesButtonReload(p.Definitions().items.at(s->formId).weapon,m->second)&&!animatedReload&&
            ((s->needsAction&&!s->loadedRounds)||m->second.asset.individualAmmo)&&p.CanReloadWeapon(s->id)&&
            (p.Definitions().items.at(s->formId).weapon.LongGun()||
             m->second.asset.ReloadInteraction(p.Definitions().items.at(s->formId).weapon)==fo3weapon::ReloadFamily::DetachablePistol)) {
      // Render the exact detachable mesh from the original WEAP NIF at the
      // physical left-waist pouch. No invented magazine mesh or orientation.
      const auto orientation=pouch.body;
      const auto clip=GamePoint(m->second.asset.clip);
      const auto waistPose=Rigid(orientation,pouch.center-fo3vr::Rotate(orientation,clip));
      DrawModel(m->second,{PlacementKind::SpareMagazine,s->id},waistPose,alpha,true);
    }
    if(held&&flashUntil>last&&!m->second.flash.empty())DrawFlash(m->second,s->id,alpha);
  }}
  if(zonesReady)for(bool longGun:{false,true}){
    const auto* slot=Slot(p,longGun);
    if(!slot||slot->id==active)continue;
    auto m=models.find(slot->formId);
    if(m==models.end())continue;
    const auto holster=HolsterPose(p.Definitions().items.at(slot->formId).weapon,&m->second);
    DrawModel(m->second,{PlacementKind::Weapon,slot->id},holster,alpha,false,slot->needsAction&&slot->loadedRounds==0);
  }
  for(const auto& w:p.Snapshot().worldWeapons){
    const auto v=world.find(w.instance.id);
    auto m=models.find(w.instance.formId);
    if(v!=world.end()&&m!=models.end()&&m->second.ready){
      DrawModel(m->second,{PlacementKind::Weapon,w.instance.id},v->second.pose,alpha,false,
                w.instance.needsAction&&w.instance.loadedRounds==0);
    }
  }
  if(ejectUntil>last){
    auto m=models.find(ejectForm);
    if(m!=models.end())DrawModel(m->second,{PlacementKind::EjectedMagazine,ejectionSerial},ejectPose,alpha,true);
  }
}
void WeaponUpdate(double now,bool backButton,bool modal){
  using namespace weaponruntime;
  fo3reloadui::Hide();
  // Never turn masked held grips into a synthetic release/drop after pause.
  if(gFo3GameplayInputSuppressed){chestGrenade={};stim.Reset();cartonNearSince=-1;last=now;return;}
  if(!gWeaponPalmValid[0]||!gWeaponPalmValid[1]){cartonNearSince=-1;handReload={};}
  if(!fo3weapon::ManualReloadEnabled()){handReload={};magazine=charging=false;}

  if(!gWeaponPalmValid[1]&&held){RetireReload();rawHeldReady=false;}
  const float dt=std::clamp(float(now-last),0.f,.064f);last=now;
  const auto frame=fo3weapon::FrameAccessFor(gSceneReady,IsFo3LoadingVisible(),
    gPlayerSession&&gPlayerSession->saveBlocked,Fo3PipboyFocus(),gShoulderFocused);
  const bool blocked=(gPlayerSession&&gPlayerSession->player.PlayerControlDisabled(2))||Fo3BarterFocus()||Fo3LockpickInputBlocked()||!gPlayerSession||!frame.weaponControls;
  inputs.Update(blocked,gQ217FingerGrip[1],gQ217FingerGrip[0],gQ217FingerTrigger[1],backButton);
  if(Fo3DialogueFocus()){inputs.r=false;inputs.l=false;} // Dialogue suppresses new grabs; held trigger can interrupt.
  if(!gPlayerSession)return;auto&p=gPlayerSession->player;
  // Explicit milestone bootstrap, never part of authored starting inventory.
  if(!gPlayerSession->saveBlocked&&!p.Snapshot().developmentWeaponGranted&&!p.Snapshot().inCharGen&&!p.Snapshot().playerMove.marker){if(p.BootstrapDevelopmentWeapon()){auto*s=p.EquippedWeapon();if(s)Log("GRANT",s->id,s->formId);}}
  auto*s=p.EquippedWeapon();
  if(!s||s->id!=active){if(active&&!world.count(active))fo3rigid::Live().Remove(fo3rigid::WeaponId(active));active=s?s->id:0;held=false;inside=false;stowAccess.Reset();RetireReload();trigger={};motion={};if(s)Log("EQUIP",s->id,s->formId);}
  if(sceneX!=gSceneCenterXQ1730||sceneY!=gSceneCenterYQ1730||sceneZ!=gSceneFloorZQ1730){
    RetireReload();WeaponPersistWorld();for(const auto& e:world)fo3rigid::Live().Remove(fo3rigid::WeaponId(e.first));world.clear();flights={};thrownGrenades={};chestGrenade={};
    sceneX=gSceneCenterXQ1730;sceneY=gSceneCenterYQ1730;sceneZ=gSceneFloorZQ1730;
  }
  // Cache owned and saved-world resources independently of trigger events.
  for(const auto&i:p.Snapshot().inventory){const auto definition=p.Definitions().items.find(i.formId);if(definition!=p.Definitions().items.end()&&definition->second.weapon.Physical())Ensure(i.formId);}
  for(const auto&w:p.Snapshot().worldWeapons)if(Resident(w.pose)){
    auto*m=GroundModel(w.instance.formId);if(!m)continue;
    auto found=world.find(w.instance.id);if(found==world.end()){
      World v;v.id=w.instance.id;v.pose=ToScene(w.pose);v.cell=w.pose.cell;v.world=w.pose.world;v.motion.linearVelocity={w.pose.velocity[0],w.pose.velocity[1],w.pose.velocity[2]};v.motion.angularVelocity={w.pose.angularVelocity[0],w.pose.angularVelocity[1],w.pose.angularVelocity[2]};world.emplace(w.instance.id,v);
    }else if(!Resident(ToSave(found->second)))p.UpdateWorldWeapon(w.instance.id,ToSave(found->second));
    else if(!blocked)Advance(found->second,*m,dt);
  }
  // A CELL origin change is handled by persisted world positions at transition.
  for(auto it=world.begin();it!=world.end();){bool keep=false;for(const auto&w:p.Snapshot().worldWeapons)if(w.instance.id==it->first&&Resident(w.pose)){keep=true;break;}if(!keep){p.UpdateWorldWeapon(it->first,ToSave(it->second));fo3rigid::Live().Remove(fo3rigid::WeaponId(it->first));it=world.erase(it);}else ++it;}
  // Flights are owned by the world, not by whether VR hands can use a weapon.
  // Run after scene-origin retirement, including during Pip-Boy and holster focus.
  if(frame.advanceProjectiles)AdvanceFlights(dt);
  if(frame.advanceProjectiles)AdvanceGrenades(p,dt);
  s=p.EquippedWeapon();
  if(blocked){
    chestGrenade={};stim.Reset();
    if(held){if(active)fo3rigid::Live().Remove(fo3rigid::WeaponId(active));held=false;if(s)Log("HOLSTER FOCUS",s->id,s->formId);}
    RetireReload();inside=false;stowAccess.Reset();
    if(s&&gQ210PlayerBodyReady){Zones();const auto model=models.find(s->formId);pose=HolsterPose(p.Definitions().items.at(s->formId).weapon,model!=models.end()&&model->second.ready?&model->second:nullptr);}
    for(int hand=0;hand<2;hand++){gQ220Grab[hand].grabUntil=-1;gQ220Grab[hand].previousGrip=gQ217FingerGrip[hand];}return;
  }
  Zones();
  UpdateChestGrenade(p,now,modal);
  UpdateWaistStimpak(p,modal);
  s=p.EquippedWeapon(); // Aid use commits a new player snapshot.
  bool physicsAdvanced=false;
  Model*m=s?Ensure(s->formId):nullptr;
  const V accessPoint{gQ210RightHand[0],gQ210RightHand[1],gQ210RightHand[2]};
  const bool accessTracked=zonesReady&&gQ210RightHandValid&&fo3vr::Finite(accessPoint);
  if(s&&m&&held){
    const auto& d=p.Definitions().items.at(s->formId).weapon;
    const bool wasInside=inside;
    inside=stowAccess.Update(d.BackHolster()?back:hip,accessTracked,accessPoint,now);
    if(inside&&!wasInside)Pulse(1,.12f);
    if(fo3weapon::ReturnToHolster(drawnFrom,inside)&&gQ217FingerGrip[1]<=.25f){
      fo3rigid::Live().Release(1);fo3rigid::Live().Remove(fo3rigid::WeaponId(s->id));
      holsterSlots[d.BackHolster()?1:0]=s->id;held=false;RetireReload();stowAccess.Reset();inside=false;
      rawHeldReady=false;motion={};flashUntil=0;recoil=0;
      Pulse(1);fo3audio::SoundEvent(d.unequip);Log("HOLSTER",s->id,s->formId);
    }
  }else {stowAccess.Reset();inside=false;}
  if(s&&m){const auto&d=p.Definitions().items.at(s->formId).weapon;
    if(!held)pose=HolsterPose(d,m);
    else if(gWeaponPalmValid[1]){
      const auto raw=RawPrimaryHand();
      const auto previousPose=pose;const bool hadPose=rawHeldReady;
      if(!rawHeldReady){
        pose=HandPose(*m);Matrix inverse;
        if(fo3anim::Inverse(raw,inverse)){rawToWeapon=fo3anim::Multiply(inverse,pose);rawPalmLocal=Point(inverse,VrPoint(gWeaponPalm[1]));rawHeldReady=true;}
      }
      pose=fo3anim::Multiply(raw,rawToWeapon);
      const auto rawSupport=RawSupportHand();
      const V right=Point(raw,rawPalmLocal),left=support?Point(rawSupport,rawSupportPalmLocal):VrPoint(gWeaponPalm[0]);
      const bool tracked=chestGrenade.hand!=0&&stim.hand!=0&&gWeaponPalmValid[0]&&fo3vr::Finite(left);
      const auto reloadFamily=m->asset.ReloadInteraction(d);
      if(support&&(!tracked||!inputs.left.armed)){
        support=false;Log("SUPPORT RELEASE",s->id,s->formId);
      }
      Matrix inversePose;
      if(fo3anim::Inverse(pose,inversePose)){
        const auto& visible=hadPose?previousPose:pose;
        const bool canHandle=d.LongGun()&&d.Firearm()&&fo3weapon::ManualReloadEnabled();
        const bool nearSlot=fo3vr::Length(left-Point(visible,GamePoint(m->asset.clip)))<.08f;
        const bool nearAction=s->needsAction&&s->loadedRounds&&reloadFamily==fo3weapon::ReloadFamily::DetachableRifle&&
          fo3vr::Length(left-Point(visible,GamePoint(m->asset.slide)))<.10f;
        const bool pouchAccess=(m->asset.individualAmmo||s->needsAction||reloadFamily==fo3weapon::ReloadFamily::Carton)&&pouch.Contains(left,true);
        const bool manualAction=canHandle&&(nearAction||pouchAccess||
          (inputs.l&&nearSlot&&!m->asset.individualAmmo&&!s->needsAction&&reloadFamily!=fo3weapon::ReloadFamily::Carton));
        if(!support&&tracked&&inputs.left.armed&&!Fo3DialogueFocus()&&!gQ220Grab[0].active&&
           d.BackHolster()&&m->asset.hasSupport&&!manualAction&&!magazine&&!handReload&&!charging&&!animatedReload){
          // Capture against the last displayed mesh, including contact with scenery.
          Matrix inverseVisible,inverseSupport;
          if(fo3anim::Inverse(visible,inverseVisible)&&fo3anim::Inverse(rawSupport,inverseSupport)){
            const auto point=fo3weapon::ForeEndContact(Point(inverseVisible,left),GamePoint(m->asset.support),
                                                       m->supportAxis,GamePoint(m->asset.muzzle),d.TwoHandMelee());
            if(fo3vr::Length(left-Point(visible,point))<.12f){
              supportLocal=d.TwoHandMelee()?point:GamePoint(m->asset.support);
              rawSupportPalmLocal=Point(inverseSupport,left);
              support=true;Pulse(0);Log("SUPPORT",s->id,s->formId);
            }
          }
        }
        supportAim.Update(support,left-right,dt);
        if(supportAim.weight>0){
          const auto primaryLocal=Point(inversePose,right);
          const auto r=fo3weapon::TwoHand(Rotation(pose),right,right+supportAim.separation,supportLocal-primaryLocal,supportAim.weight);
          pose=Rigid(r,right-fo3vr::Rotate(r,primaryLocal));
        }
      }
      if(Physical(s->id,*m,pose)){
        auto& physics=fo3rigid::Live();const auto key=fo3rigid::WeaponId(s->id);
        const auto c=m->rigidBody->centerGame;const auto local=GamePoint({c.x,c.y,c.z});
        const auto target=Rigid(Rotation(pose),Point(pose,local));
        if(physics.Held(1)!=key){physics.Place(key,target);physics.Grab(key,1,Rigid(Rotation(raw),right),{right.x,right.y,right.z});}
        physics.TargetBody(key,target);
        // Solve the current tracking target before sampling aim, throw velocity,
        // reload geometry and the displayed gun. Advance the shared world once.
        Q223AdvanceDynamicBodies();physicsAdvanced=true;
        Matrix actual;if(physics.Pose(key,actual))pose=Rigid(Rotation(actual),Position(actual)-Direction(actual,local));
      }
      // Support-hand skin alignment is published with the final render pose.
      const auto sampledRotation=fo3anim::QuaternionFromMatrix(Rotation(pose).data());
      const float sampledQuat[4]{sampledRotation[1],sampledRotation[2],sampledRotation[3],sampledRotation[0]};
      Q223SampleHeldMotion(motion,RuntimePoint(Point(pose,m->centre)),sampledQuat);
      // Body access uses the raw controller, independently of IK/physics constraints.
      if(gQ217FingerGrip[1]<=.25f){
        fo3rigid::Live().Release(1);
        // Only a loose pickup released away from a slot reaches this path.
        {World v;v.pose=pose;v.cell=gCurrentCellFormId;v.world=gExteriorWorldspaceQ1890;v.motion.linearVelocity=motion.sampledLinearVelocity;v.motion.angularVelocity=motion.sampledAngularVelocity;
          const auto id=s->id;const auto form=s->formId;
          if(p.DropWeapon(id,ToSave(v))){v.id=id;world[id]=v;held=false;RetireReload();active=0;Log("DROP",id,form,id);s=nullptr;}
          else{held=false;RetireReload();Log("HOLSTER DROP DENIED",id,form);}
        }
      }
      const bool movingAmmo=bool(handReload)||charging;
      const bool buttonReload=UsesButtonReload(d,*m);
      if(!buttonReload&&animatedReload){animatedReload={};reloadHandWeight=0;}
      if(s&&held&&fo3weapon::ManualReloadEnabled()&&!animatedReload&&d.Firearm()&&d.LongGun()&&reloadFamily!=fo3weapon::ReloadFamily::Carton){
        const auto id=s->id;UpdateLongReload(p,*s,*m,d,left,tracked,now);s=p.Weapon(id);
      }
      if(s&&held&&!buttonReload&&!animatedReload&&reloadFamily==fo3weapon::ReloadFamily::DetachablePistol){
        const auto id=s->id;const auto form=s->formId;
        if(inputs.eject&&!support){
          if(p.EjectMagazine(id)){magazine=charging=false;ejectPose=pose;ejectVelocity={0,-.3f,0};ejectUntil=now+3;ejectForm=form;++ejectionSerial;fo3audio::NamedSound(m->asset.reloadSounds[0]);Log("MAG OUT",id,form);s=p.Weapon(id);}
        }
        const bool needsPouch=s->needsAction&&!s->loadedRounds&&!magazine&&
          p.AmmoReserve(d.ammo)>0&&!support;
        const bool handInPouch=needsPouch&&gWeaponPalmValid[0]&&pouch.Contains(left);
        if(handInPouch&&!pouchNearby)Pulse(0,.12f);
        pouchNearby=handInPouch;
        if(inputs.l&&!gQ220Grab[0].active&&!support&&gWeaponPalmValid[0]){
          if(handInPouch&&m->asset.hasMagazineGrip){
            magazine=true;magStart=fo3anim::Multiply(HandPose(*m,0,false),GameRigid(m->asset.magazineInLeft));magPalm=left;std::copy(gQ218LeftHandQuat,gQ218LeftHandQuat+4,magQuat);Pulse(0);Log("MAG POUCH",id,form);
          }else if(s->needsAction&&s->loadedRounds&&fo3vr::Length(left-Point(pose,GamePoint(m->asset.slide)))<.10f){Matrix inverse;if(fo3anim::Inverse(pose,inverse)){charging=true;chargeTravel=0;chargeStart=Point(inverse,left);Pulse(0,.12f);}}
        }
        if(magazine&&!gWeaponPalmValid[0])magazine=false;
        if(magazine){Matrix delta;Q220ControllerDeltaMatrix(RuntimePoint(magPalm),magQuat,gWeaponPalm[0],gQ218LeftHandQuat,delta.data());magPose=fo3anim::Multiply(delta,magStart);
          const bool near=fo3weapon::InsertionZone(left,Point(pose,m->centre),m->half);
          if(gQ217FingerGrip[0]<=.25f){magazine=false;if(near&&p.LoadMagazine(id)){Pulse(0);fo3audio::NamedSound(m->asset.reloadSounds[1]);Log("RELOAD INSERT",id,form);s=p.Weapon(id);}}
        }
        if(charging&&!gWeaponPalmValid[0])charging=false;
        if(charging){chargeTravel=fo3weapon::RearwardPull(Rotation(pose),Position(pose),left,chargeStart,m->supportAxis);if(chargeTravel>=.045f&&p.ChamberWeapon(id)){charging=false;Pulse(0);fo3audio::NamedSound(m->asset.reloadSounds[2]);Log("RELOAD CHAMBER",id,form);s=p.Weapon(id);}if(gQ217FingerGrip[0]<=.25f)charging=false;}
      }
      if(s&&held&&fo3weapon::ManualReloadEnabled()&&!animatedReload&&reloadFamily==fo3weapon::ReloadFamily::Carton){
        const bool tracked=gWeaponPalmValid[0];
        const bool handInPouch=!support&&!magazine&&tracked&&p.CanReloadWeapon(s->id)&&pouch.Contains(left,true);
        if(handInPouch&&!pouchNearby)Pulse(0,.12f);
        pouchNearby=handInPouch;
        if(inputs.l&&handInPouch&&!gQ220Grab[0].active){
          magazine=true;cartonNearSince=-1;
          magStart=fo3anim::Multiply(HandPose(*m,0,false),GameRigid(m->asset.magazineInLeft));
          magPalm=left;std::copy(gQ218LeftHandQuat,gQ218LeftHandQuat+4,magQuat);Pulse(0);
        }
        if(magazine&&!tracked){magazine=false;cartonNearSince=-1;}
        if(magazine){
          Matrix delta;Q220ControllerDeltaMatrix(RuntimePoint(magPalm),magQuat,gWeaponPalm[0],gQ218LeftHandQuat,delta.data());
          magPose=fo3anim::Multiply(delta,magStart);
          const auto carton=fo3anim::Multiply(magPose,GameRigid(m->asset.nodes.bindGlobal[m->asset.cartonNode]));
          const auto pour=fo3anim::Multiply(pose,GameRigid(m->asset.cartonPour));
          const bool aligned=fo3weapon::CartonAligned(Position(carton),Rotation(carton),Position(pour),Rotation(pour));
          const bool released=gQ217FingerGrip[0]<=.25f;
          if(!aligned)cartonNearSince=-1;
          else if(cartonNearSince<0){cartonNearSince=now;Pulse(0,.12f);}
          const bool poured=aligned&&(released||now-cartonNearSince>=.14);
          if(poured||released){
            if(poured){
              const auto id=s->id;const auto form=s->formId;
              if(p.LoadWeaponCarton(id)){
                Pulse(0,.32f);fo3audio::NamedSound(m->asset.reloadSounds[0]);Log("CARTON LOAD",id,form);s=p.Weapon(id);
                FlushFo3PlayerState();
              }
            }
            magazine=false;cartonNearSince=-1;
          }
        }
      }
      const float clipSeconds=m->asset.ReloadClipSeconds();
      const float reloadSeconds=clipSeconds>0?clipSeconds:d.reloadTime;
      if(s&&held&&buttonReload&&inputs.eject&&!animatedReload&&!magazine&&!charging&&
         !gQ220Grab[0].active&&p.CanReloadWeapon(s->id)&&animatedReload.Begin(now,reloadSeconds)){
        primeStarted=-1;reloadSoundTime=-1;Pulse(1);
      }
      m->cartonVisible=false;reloadHandWeight=0;
      if(animatedReload&&s&&held){
        const auto& clip=m->asset.reloadAnimation;const double time=now-animatedReload.start;
        if(clipSeconds>0){
          fo3animsound::Advance(p.Definitions().pipboy,clip,reloadSoundTime,time,[](uint32_t sound){fo3audio::SoundEvent(sound);});
          reloadSoundTime=time;
        }
        if(clipSeconds>0&&time<clipSeconds&&fo3anim::Sample(m->asset.firstPerson,clip,time,m->reloadHands)&&
           fo3anim::Sample(m->asset.nodes,clip,time,m->reloadModel)){
          reloadHandWeight=animatedReload.PoseWeight(time);
          for(const auto& property:m->reloadModel.properties)
            if(property.kind==fo3anim::PropertyKind::Visibility&&property.bone==m->asset.cartonNode)
              m->cartonVisible=property.value[0]!=0;
          const int hand=fo3anim::FindBone(m->asset.firstPerson,"Bip01 R Hand"),weapon=fo3anim::FindBone(m->asset.firstPerson,"Weapon");Matrix inverse,aimInverse;
          if(hand>=0&&weapon>=0&&fo3anim::Inverse(m->reloadHands.global[hand],inverse)&&fo3anim::Inverse(m->asset.handToWeapon,aimInverse)){
            const auto delta=GameRigid(fo3anim::Multiply(aimInverse,fo3anim::Multiply(inverse,m->reloadHands.global[weapon])));
            fo3anim::Transform offset;
            offset.rotation=fo3anim::QuaternionFromMatrix(Rotation(delta).data());
            offset.translation={delta[12],delta[13],delta[14]};
            pose=fo3anim::Multiply(pose,fo3anim::ToMatrix(fo3anim::MixTransform({},offset,reloadHandWeight)));
          }
        }
        if(animatedReload.Finish(now)){
          const auto id=s->id;const auto form=s->formId;
          if(p.ReloadWeapon(id)){Pulse(1);FlushFo3PlayerState();Log("BUTTON RELOAD",id,form);}
          s=p.Weapon(id);
        }
      }
      if(s&&held&&d.Firearm()&&!animatedReload&&!movingAmmo&&!handReload&&!(magazine&&reloadFamily==fo3weapon::ReloadFamily::Carton)&&
         gWeaponPalmValid[1]&&trigger.Ready(d,inputs,gQ217FingerTrigger[1],now)){
        if(Fo3DialogueFocus())EndFo3Dialogue("player weapon fire");
        const auto id=s->id;const auto form=s->formId;
        const float shotDamage=p.WeaponDamage(id);
        if(p.FireWeapon(id)){
          HeldShotEffects(p,d,Point(pose,GamePoint(m->asset.muzzle)),now);
          Shoot(id,d,*m,shotDamage);Log("FIRE",id,form);
          if(!m->prime.tracks.empty()){primeStarted=now;primeSoundTime=-1;}
        }
        else{fo3audio::SoundEvent(d.dry);Pulse(1,.06f);Log("EMPTY",id,form);}
        s=p.Weapon(id);
      }
      if(primeStarted>=0&&!animatedReload){
        const double elapsed=now-primeStarted;
        fo3animsound::Advance(p.Definitions().pipboy,m->prime,primeSoundTime,elapsed,[](uint32_t sound){fo3audio::SoundEvent(sound);});
        primeSoundTime=elapsed;
        if(elapsed>=(m->prime.stop-m->prime.start)/m->prime.frequency||
           !fo3anim::Sample(m->asset.nodes,m->prime,elapsed,m->reloadModel))primeStarted=-1;
      }
      // Comfortable short VR recoil, controller remains the primary anchor.
      recoil*=std::exp(-20*dt);
      if(recoil>1e-4){const float weight=1.f-.55f*supportAim.weight;auto kick=fo3vr::Axis({0,0,1},float(recoil)*.035f*weight);pose=Rigid(fo3vr::Multiply(Rotation(pose),kick),Position(pose)+Direction(pose,{-float(recoil)*.006f*weight,0,0}));}
    }
  }
  if(!held&&active&&!world.count(active))fo3rigid::Live().Remove(fo3rigid::WeaponId(active));
  // Right primary-grip priority: body weapon, dynamic exact instance, authored
  // weapon REFR, then existing non-weapon loose-object grabbing.
  if(inputs.r&&accessTracked&&!held&&!gQ220Grab[1].active){
    const auto hand=gWeaponPalmValid[1]?VrPoint(gWeaponPalm[1]):accessPoint;
    const auto* hipWeapon=Slot(p,false);const auto* backWeapon=Slot(p,true);
    const auto bodySlot=fo3weapon::BodySlot(accessPoint,hip,back,hipWeapon!=nullptr,backWeapon!=nullptr);
    const auto* slot=bodySlot==fo3weapon::HolsterSlot::Hip?hipWeapon:bodySlot==fo3weapon::HolsterSlot::Back?backWeapon:nullptr;
    if(slot)Draw(slot->id,slot->formId);
    else if(gWeaponPalmValid[1]){
      uint64_t best=0;float distance=.16f;
      for(const auto&w:p.Snapshot().worldWeapons){auto v=world.find(w.instance.id);if(v==world.end())continue;auto model=models.find(w.instance.formId);if(model==models.end())continue;float d=fo3weapon::BoxDistance(Rotation(v->second.pose),Position(v->second.pose),hand,model->second.centre,model->second.half);if(d<distance){best=w.instance.id;distance=d;}}
      if(best&&p.PickupWorldWeapon(best)){fo3rigid::Live().Remove(fo3rigid::WeaponId(best));world.erase(best);s=p.EquippedWeapon();
        if(s&&s->id==best){Draw(s->id,s->formId,fo3weapon::DrawSource::World);Log("PICKUP",s->id,s->formId,best);}
        FlushFo3PlayerState();}
      else {uint32_t ref=0;Vec3 centre;float surface=0;if(Q220FindNearestLooseRef(gWeaponPalm[1],ref,centre,surface)){
        const auto r=p.Definitions().references.find(ref);
        if(r!=p.Definitions().references.end()){auto item=p.Definitions().items.find(r->second.base);
          if(item!=p.Definitions().items.end()&&item->second.weapon.Physical()&&Ensure(item->first)&&p.PickupWeapon(ref)){
            fo3rigid::Live().Remove(ref);gQ223DynamicBodies.erase(ref);RefreshFo3RemovedCollisionRefs();s=p.EquippedWeapon();Draw(s->id,s->formId,fo3weapon::DrawSource::World);Log("PICKUP",s->id,s->formId);
          }
        }
      }}
    }
  }
  if(ejectUntil>now){ejectVelocity.y-=9.80665f*dt;ejectPose[12]+=ejectVelocity.x*dt;ejectPose[13]+=ejectVelocity.y*dt;ejectPose[14]+=ejectVelocity.z*dt;}
  if(!physicsAdvanced)Q223AdvanceDynamicBodies();
  {
    FQ_PERF_SCOPE(LooseGrab);
    if(chestGrenade.hand!=0&&stim.hand!=0&&!support&&!magazine&&!handReload&&!charging&&!animatedReload)Q220UpdateLooseGrab(0,gWeaponPalmValid[0],gWeaponPalm[0],gQ218LeftHandQuat,gQ217FingerGrip[0],!modal);
    else {gQ220Grab[0].grabUntil=-1;gQ220Grab[0].previousGrip=gQ217FingerGrip[0];}
    if(chestGrenade.hand!=1&&stim.hand!=1&&!held)Q220UpdateLooseGrab(1,gWeaponPalmValid[1],gWeaponPalm[1],gQ218RightHandQuat,gQ217FingerGrip[1],!modal);
    else {gQ220Grab[1].grabUntil=-1;gQ220Grab[1].previousGrip=gQ217FingerGrip[1];}
  }
  s=p.EquippedWeapon();ammoText[0]=0;if(s&&held&&p.Definitions().items.at(s->formId).weapon.Firearm()){
    const auto&d=p.Definitions().items.at(s->formId).weapon;
    const int reserve=p.AmmoReserve(d.ammo);
    std::snprintf(ammoText,sizeof(ammoText),"%u / %d",s->loadedRounds,reserve);
    if(!modal&&fqsettings::options[fqsettings::GuidedAmmo]&&zonesReady&&rawHeldReady&&gWeaponPalmValid[1]){
      const auto model=models.find(s->formId);
      if(model!=models.end()&&model->second.ready)PrepareReloadGuide(*s,d,model->second,reserve,now);
    }
  }
  fo3ammoui::Prepare(ammoText);
}

bool PreparePipDrop(uint32_t form,fo3weapon::WorldPose& pose){
  if(!gPlayerSession||!gSceneReady||!gQ210RightHandValid)return false;
  auto* model=weaponruntime::GroundModel(form);
  if(!model)return false;
  weaponruntime::World item;item.cell=gCurrentCellFormId;item.world=gExteriorWorldspaceQ1890;
  item.pose[12]=gQ210RightHand[0]-model->centre.x;
  item.pose[13]=(model->rigidBody?gQ210RightHand[1]:FLOOR_Y+model->half.y)-model->centre.y;
  item.pose[14]=gQ210RightHand[2]-model->centre.z;
  pose=weaponruntime::ToSave(item);
  return fo3weapon::ValidPose(pose);
}
