// Transient presentation of one owned dose. The stack stays in inventory
// until the normal Aid transaction succeeds.
struct WaistStimpak {
  uint32_t form=0;
  bool attempted=false,visible=false;
  int hand=-1;
  fo3weapon::Edge trigger;
  std::vector<GpuObject> parts;
  V centre{},tip{};
  R orientation=fo3vr::Identity(),heldOrientation=fo3vr::Identity();
  Matrix transform=fo3anim::Identity();
  void Reset(){hand=-1;visible=false;trigger.Block();}
};
WaistStimpak stim;

bool PrepareWaistStimpak(const fo3player::Player& player){
  if(stim.attempted)return !stim.parts.empty();
  stim.attempted=true;
  const auto item=player.Definitions().items.find(stim.form);
  if(item==player.Definitions().items.end())return false;
  Fo3WorldPlacement placement;
  placement.baseFormId=stim.form;placement.baseRecordType="ALCH";placement.modelPath=item->second.model;
  std::vector<CpuObject> parts;
  if(!BuildCpuObjects(placement,parts))return false;
  std::vector<V> points;
  for(auto& part:parts){
    GpuObject gpu;
    if(!UploadCpuObject(part,0,0,0,gpu))continue;
    gpu.physicalWeapon=true;
    stim.parts.push_back(std::move(gpu));
    for(const auto& v:part.positionsGame)points.push_back(GamePoint({v.x,v.y,v.z}));
  }
  if(points.empty()){Q74DeleteGpuObjects(stim.parts);return false;}
  // Measure the syringe in its own model space. At the two ends of its
  // longest dimension the narrow end is the needle, the wide end the plunger.
  V axis{1,0,0};
  float longest=-1;
  V low{},high{};
  for(V candidate:{V{1,0,0},V{0,1,0},V{0,0,1}}){
    auto ends=std::minmax_element(points.begin(),points.end(),[&](V a,V b){
      return fo3vr::Dot(a,candidate)<fo3vr::Dot(b,candidate);
    });
    const float span=fo3vr::Dot(*ends.second-*ends.first,candidate);
    if(span>longest){longest=span;axis=candidate;low=*ends.first;high=*ends.second;}
  }
  auto width=[&](V end){
    float radius=0;
    for(V p:points)if(std::abs(fo3vr::Dot(p-end,axis))<=longest*.07f)
      radius=std::max(radius,fo3vr::Length(fo3vr::Project(p-end,axis)));
    return radius;
  };
  const bool positive=width(high)<width(low);
  stim.tip=positive?high:low;
  stim.centre=(high+low)*.5f;
  stim.orientation=fo3vr::FrameRotation(positive?axis:axis*-1,
      axis.y==0?V{0,1,0}:V{0,0,1},{0,0,-1},{0,1,0});
  // The grip rig points -Z from the little finger toward the thumb in both hands.
  stim.heldOrientation=fo3vr::FrameRotation(stim.tip-stim.centre,
      axis.y==0?V{0,1,0}:V{0,0,1},{0,0,1},{0,1,0});
  return true;
}

void UpdateWaistStimpak(fo3player::Player& player,bool modal){
  if(modal||!zonesReady){stim.Reset();return;}
  if(!stim.form){
    const auto& names=player.Definitions().pipboy.formNames;
    const auto entry=names.find("stimpak");
    if(entry==names.end())return;
    stim.form=entry->second;
  }
  uint64_t stack=0;
  for(const auto& s:player.Snapshot().inventory)
    if(s.formId==stim.form && s.count>0){stack=s.id;break;}
  if(!stack||!PrepareWaistStimpak(player)){stim.Reset();return;}
  const int pelvis=fo3anim::FindBone(gVrSkeleton,"Bip01 Pelvis");
  const auto toScene=[](V p){return VrPoint(Q211TransformPoint(gQ210PlayerRoot,RuntimePoint(p)));};
  const V waist=toScene(VrPoint(VrSkeletonPoint(pelvis)));
  const V belt=waist+fo3vr::Rotate(pouch.body,fqsettings::options[fqsettings::Seated]?V{0,.165f,-.22f}:V{0,-.015f,-.16f});
  if(stim.hand>=0&&(!gWeaponPalmValid[stim.hand]||gQ217FingerGrip[stim.hand]<=.25f))stim.Reset();
  if(stim.hand<0){
    for(int side=0;side<2;++side){
      const bool occupied=side==1?held:(support||magazine||charging||handReload||animatedReload);
      if(!occupied&&!gQ220Grab[side].active&&gWeaponPalmValid[side]&&(side?inputs.r:inputs.l)&&
         fo3vr::Length(VrPoint(gWeaponPalm[side])-belt)<=.105f){
        stim.hand=side;stim.trigger.Block();Pulse(side);break;
      }
    }
  }
  stim.visible=true;
  const int side=stim.hand;
  // Rest the syringe across the belt. In hand its needle points out of the grip base.
  R rotation=fo3vr::Multiply(pouch.body,fo3vr::Axis({0,1,0},-fo3vr::Pi*.5f));
  V anchor=belt;
  if(side>=0){
    const auto controller=Rotation(side?RawPrimaryHand():RawSupportHand());
    // Grip the upper barrel and leave the needle visible below the fingers.
    const float halfLength=fo3vr::Length(stim.tip-stim.centre);
    anchor=VrPoint(gWeaponPalm[side])+fo3vr::Rotate(controller,{0,0,.012f+.55f*halfLength});
    rotation=fo3vr::Multiply(controller,stim.heldOrientation);
    if(side){inputs.r=false;inputs.fire=false;}
    else {inputs.l=false;inputs.left.armed=false;}
  }else rotation=fo3vr::Multiply(rotation,stim.orientation);
  stim.transform=Rigid(rotation,anchor-fo3vr::Rotate(rotation,stim.centre+V{0,FLOOR_Y,SCENE_FORWARD}));
  if(side<0||!stim.trigger.Press(gQ217FingerTrigger[side]))return;
  const V needle=anchor+fo3vr::Rotate(rotation,stim.tip-stim.centre);
  const int chest=fo3anim::FindBone(gVrSkeleton,"Bip01 Spine2");
  const auto& arm=gVrSolvedArms[1-side];
  bool contact=chest>=0&&fo3vr::Length(needle-fo3weapon::ClosestSupport(needle,waist,toScene(VrPoint(VrSkeletonPoint(chest)))))<=.17f;
  if(!contact && arm.valid && gWeaponPalmValid[1-side]){
    const V elbow=toScene(arm.elbow);
    contact=fo3vr::Length(needle-fo3weapon::ClosestSupport(needle,toScene(arm.shoulder),elbow))<=.085f ||
            fo3vr::Length(needle-fo3weapon::ClosestSupport(needle,elbow,toScene(arm.wrist)))<=.075f;
  }
  if(contact&&player.Use(stack)){
    const auto aid=player.Definitions().pipboy.aid.find(stim.form);
    if(aid!=player.Definitions().pipboy.aid.end())fo3audio::SoundEvent(aid->second.sound);
    Pulse(side,.5f);FlushFo3PlayerState();stim.Reset();
  }
}
