// Included inside weaponruntime. The equipped instance stays in inventory until release.
struct GrenadeMesh {
  std::vector<GpuObject> parts;
  V centre{};
};
std::unordered_map<std::string,GrenadeMesh> grenadeMeshes;
struct ChestGrenade {
  int hand=-1;
  uint64_t instance=0;
  uint32_t form=0;
  V position{};
  Q223DynamicBody motion;
  fo3weapon::ThrowSampleWindow swing;
  V controller{};
  R rotation=fo3vr::Identity();
  double sampledAt=0;
};
ChestGrenade chestGrenade;

struct ThrownGrenade {
  uint64_t serial=0;
  uint32_t form=0,cell=0,world=0;
  V source{};
  fo3weapon::GrenadeFlight flight;
};
std::array<ThrownGrenade,64> thrownGrenades{};

const GrenadeMesh& PrepareGrenadeMesh(const std::string& path) {
  auto entry=grenadeMeshes.try_emplace(path);
  auto& mesh=entry.first->second;
  if (!entry.second || path.empty()) return mesh;
  Fo3WorldPlacement placement;
  placement.modelPath=path; placement.baseRecordType="WEAP"; placement.scale=1;
  std::vector<CpuObject> parts;
  if (!BuildCpuObjects(placement,parts)) return mesh;
  V lo{INFINITY,INFINITY,INFINITY},hi{-INFINITY,-INFINITY,-INFINITY};
  for (auto& part:parts) {
    GpuObject gpu;
    if (!UploadCpuObject(part,0,0,0,gpu)) continue;
    gpu.physicalWeapon=true;
    mesh.parts.push_back(std::move(gpu));
    for (const auto& vertex:part.positionsGame) {
      const V p=GamePoint({vertex.x,vertex.y,vertex.z});
      lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
      hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
  }
  if (fo3vr::Finite(lo)&&fo3vr::Finite(hi)) mesh.centre=(lo+hi)*.5f;
  return mesh;
}

void UpdateChestGrenade(fo3player::Player& player,double now,bool modal) {
  auto& g=chestGrenade;
  const auto* stack=player.EquippedGrenade();
  if (modal || !zonesReady || !stack) {g={};return;}
  if (g.instance!=stack->id) g={};
  const auto& catalog=player.Definitions();
  const auto& item=catalog.items.at(stack->formId);
  const auto proj=catalog.weapons.projectiles.find(item.weapon.projectile);
  if (proj==catalog.weapons.projectiles.end() || !proj->second.TimedGrenade() ||
      !catalog.explosions.count(proj->second.explosion) ||
      PrepareGrenadeMesh(item.model).parts.empty() ||
      PrepareGrenadeMesh(proj->second.model).parts.empty()) {g={};return;}
  const int spine=fo3anim::FindBone(gVrSkeleton,"Bip01 Spine2");
  if (spine<0) {g={};return;}
  g.form=stack->formId;g.instance=stack->id;
  if (g.hand<0) {
    g.rotation=pouch.body;
    g.position=VrPoint(Q211TransformPoint(gQ210PlayerRoot,VrSkeletonPoint(spine)))+
               fo3vr::Rotate(pouch.body,{-.085f,0,-.15f});
    for (int h=0;h<2;++h) {
      const bool busy=h?held:(support||magazine||charging||handReload||animatedReload);
      if (busy || stim.hand==h || gQ220Grab[h].active || !gWeaponPalmValid[h] ||
          !(h?inputs.r:inputs.l)) continue;
      const V palm=VrPoint(gWeaponPalm[h]);
      if (fo3vr::Length(palm-g.position)>.12f) continue;
      g.hand=h;g.position=palm;g.motion={};g.swing={};g.sampledAt=now;
      Pulse(h);break;
    }
    if (g.hand<0) return;
  }
  const int h=g.hand;
  if (h) {inputs.r=false;inputs.fire=false;} else {inputs.l=false;inputs.left.armed=false;}
  if (!gWeaponPalmValid[h]) {g={};return;}
  const V palm=VrPoint(gWeaponPalm[h]);
  const float elapsed=float(now-g.sampledAt);
  if (!fo3vr::Finite(palm) || elapsed<0 || elapsed>.15f) {g={};return;}
  const V controller=Position(h?RawPrimaryHand():RawSupportHand());
  g.swing.Add(now,elapsed,controller-g.controller);g.controller=controller;
  Q223SampleHeldMotion(g.motion,RuntimePoint(palm),h?gQ218RightHandQuat:gQ218LeftHandQuat);
  g.sampledAt=now;g.position=palm;
  g.rotation=Rotation(h?RawPrimaryHand():RawSupportHand());
  if (gQ217FingerGrip[h]>.25f) return;
  auto free=std::find_if(thrownGrenades.begin(),thrownGrenades.end(),
                         [](const ThrownGrenade& f){return !f.serial;});
  if (free!=thrownGrenades.end() && player.ThrowEquippedGrenade(g.instance)) {
    const V velocity=g.swing.Release(now,proj->second.speed/FO3_UNITS_PER_METRE);
    *free={++nextFlightSerial,g.form,gCurrentCellFormId,gExteriorWorldspaceQ1890,
           palm,{palm,velocity,VrPoint(g.motion.sampledAngularVelocity),g.rotation,proj->second.detonationTime,false}};
    fo3audio::SoundEvent(item.weapon.fire3D?item.weapon.fire3D:item.weapon.fire2D);
    FlushFo3PlayerState();
  }
  g={};
}

void AdvanceGrenades(fo3player::Player& player,float dt) {
  for (auto& f:thrownGrenades) {
    if (!f.serial) continue;
    if (f.world!=gExteriorWorldspaceQ1890 || (!f.world && f.cell!=gCurrentCellFormId)) {f={};continue;}
    const auto& q=player.Definitions().weapons.projectiles.at(player.Definitions().items.at(f.form).weapon.projectile);
    const auto trace=[](V origin,V ray,float length,float& distance,V& normal) {
      Fo3WorldSurfaceHit hit;
      if (!TraceFo3WorldSurface(origin.x,origin.y,origin.z,ray.x,ray.y,ray.z,length,
                                fo3player::PlayerRef,0,&hit)) return false;
      distance=hit.distance;
      normal={hit.normal[0],hit.normal[1],hit.normal[2]};
      return true;
    };
    if (fo3weapon::AdvanceGrenade(f.flight,dt,q.gravity,trace)) {
      Detonate(player,q.explosion,fo3player::PlayerRef,f.form,f.flight.position,f.source,0,0,0);
      f={};FlushFo3PlayerState();
    }
  }
}
void RenderGrenade(const std::string& path,V position,const R& rotation,bool alpha,fqspacewarp::Placement placement) {
  const auto mesh=grenadeMeshes.find(path);
  if (mesh==grenadeMeshes.end()) return;
  const auto transform=Rigid(rotation,position-fo3vr::Rotate(rotation,mesh->second.centre+V{0,FLOOR_Y,SCENE_FORWARD}));
  for (auto& part:mesh->second.parts) DrawWeaponPart(part,transform,alpha,placement);
}
