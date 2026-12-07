// Render-thread ownership. One shared physics step and one immutable pose for
// both eyes/SpaceWarp; draws never advance simulation or write player state.
static void Q230TrackRagdollMotion(Q230ActorVisual& actor,double now){
 if(actor.ragdollStarted)return;const float dt=float(now-actor.ragdollMotionAt);auto velocity=fo3rigid::V{};
 if(actor.ragdollMotionAt>=0&&dt>.001f&&dt<.1f){float distance=0;for(int k=0;k<3;++k){const float d=actor.runtime.position[k]-actor.ragdollPreviousPosition[k];distance+=d*d;velocity[k]=d/dt;}if(distance>1)velocity={};}
 actor.ragdollVelocity=velocity;actor.ragdollPreviousPosition=actor.runtime.position;actor.ragdollMotionAt=now;
}
static void Q230StartRagdoll(Q230ActorVisual& actor,bool resume=false){
 if(actor.ragdollParked)return;
 if(!gPlayerSession||!actor.stateRestored||actor.runtime.offScene||actor.rigs.empty()||!actor.ragdollDefinition)return;
 const auto id=actor.source.refFormId;auto& player=gPlayerSession->player;auto& world=fo3rigid::Live();
 const bool living=player.ActorHealth(id)!=0;
 const bool pending=player.Snapshot().ragdollPushes.count(id)!=0;
 if(living&&!pending&&(!actor.ragdollStarted||world.RagdollSleeping(id))){
  if(actor.ragdollStarted){world.RemoveRagdoll(id);actor.ragdollStarted=false;actor.corpsePose.reset();actor.lastFrame=UINT64_MAX;}return;
 }
 if(world.HasRagdoll(id))return;
 if(!actor.corpsePose&&player.Definitions().AuthoredCorpse(id)){
  const auto& death=actor.animations[size_t(fo3npc::Animation::Death)];
  if(death.stop>death.start&&death.frequency>0){
   fo3anim::BindClip(actor.skeleton,death,actor.pose);
   fo3anim::Sample(actor.skeleton,death,(death.stop-death.start)/death.frequency,actor.pose);
  }
 }
 // Use the last animated pose on the death edge, before Die selects another
 // clip. Restored corpses already have their physical global bone transforms.
 if(actor.pose.global.size()!=actor.skeleton.bones.size())return;
 auto root=fo3anim::Identity();const float yaw=actor.runtime.yaw-actor.runtime.authoredYaw;
 root[0]=root[10]=std::cos(yaw);root[2]=-std::sin(yaw);root[8]=-root[2];
 const auto& placement=actor.rigs[0].scenePlacement;
 root[12]=actor.runtime.position[0]-root[0]*placement[12]-root[8]*placement[14];root[13]=actor.runtime.position[1]-placement[13];root[14]=actor.runtime.position[2]-root[2]*placement[12]-root[10]*placement[14];
 actor.dialogueRoot=root;const auto scene=fo3anim::Multiply(root,placement);
 float scale=0;for(int r=0;r<3;++r)scale+=scene[r]*scene[r];scale=std::sqrt(scale);
 actor.ragdollScales.clear();
 std::vector<fo3rigid::M> bones;for(size_t i=0;i<actor.ragdollBones.size();++i){
  const auto& global=actor.corpsePose?actor.corpsePose->bones[i].global:actor.pose.global[actor.ragdollBones[i]];
  auto transform=fo3anim::Multiply(scene,global);float length=0;for(int r=0;r<3;++r)length+=transform[r]*transform[r];actor.ragdollScales.push_back(std::sqrt(length));if(!fo3rag::Rigid(transform))return;bones.push_back(transform);
 }
 const bool restored=bool(actor.corpsePose);
 if(!world.AddRagdoll(id,*actor.ragdollDefinition,bones,scale,actor.ragdollVelocity,actor.ragdollScales))return;
 if(actor.corpsePose){auto rotation=scene;if(!fo3rag::Rigid(rotation))return;std::vector<fo3rigid::V> linear,angular;for(const auto& bone:actor.corpsePose->bones){linear.push_back(fo3anim::Point(scene,bone.linear,true));angular.push_back(fo3anim::Point(rotation,bone.angular,true));}world.SetRagdollMotion(id,linear,angular);if(actor.corpsePose->sleeping&&!resume)world.SleepRagdoll(id);}
 if(!actor.corpsePose){fo3player::CorpsePose initial;initial.model=actor.source.skeletonModel;fo3anim::Matrix inverse;if(!fo3anim::Inverse(scene,inverse))return;const auto velocity=fo3anim::Point(inverse,actor.ragdollVelocity,true);for(size_t i=0;i<actor.ragdollBones.size();++i)initial.bones.push_back({actor.ragdollDefinition->bodies[i].bone,actor.pose.global[actor.ragdollBones[i]],velocity,{}});actor.corpsePose=std::make_shared<const fo3player::CorpsePose>(std::move(initial));}
 actor.ragdollStarted=true;actor.lastFrame=UINT64_MAX;
 if(!living)player.SetCorpsePose(id,*actor.corpsePose);
 Q6H_LOGI("NPC RAGDOLL START actor=%08X restored=%d bodies=%zu",id,restored,bones.size());
}
void Q230PrepareRagdolls(){
 auto& world=fo3rigid::Live();
 for(auto id:world.RagdollActors())if(std::none_of(gQ230NpcActors.begin(),gQ230NpcActors.end(),[&](const auto& a){return a.source.refFormId==id;}))world.RemoveRagdoll(id);
 for(auto& actor:gQ230NpcActors){
  const auto ref=actor.source.refFormId;
  const bool trace=fqperf::capture.recording&&fqperf::capture.size%36==0;
  const bool resume=actor.ragdollParked;
  if(resume){
   if(!Q230CollisionCoversRoot(actor.parkedRoot)){
    if(trace)Q6H_LOGI("RAGDOLL FLOOR actor=%08X parked=1 xyz=(%.3f %.3f %.3f) collisionWindow=0",
                       ref,actor.parkedRoot[0],actor.parkedRoot[1],actor.parkedRoot[2]);
    continue;
   }
   actor.ragdollParked=false;
  }
  Q230StartRagdoll(actor,resume);
  fo3rigid::V root,velocity;
  if(world.RagdollRoot(ref,root,velocity)){
   if(!Q230CollisionCoversRoot(root)){
    // Capture ran after the previous step. Retain its pose and velocities
    // across collision unload, including pending script pushes.
    actor.parkedRoot=root;actor.ragdollParked=true;world.RemoveRagdoll(ref);
    continue;
   }
   if(root[1]<actor.runtime.position[1]-4.f && fqperf::capture.serial%36==0 &&
      world.RecoverRagdollBelowWorld(ref,actor.runtime.position))
   {
    Q6H_LOGI("RAGDOLL FLOOR recovered actor=%08X previousY=%.3f",ref,root[1]);
    world.RagdollRoot(ref,root,velocity);
   }
   if(trace){
    float below=NAN,fromAnchor=NAN;
    world.StaticFloor(root,root[1]-256.f,below);
    world.StaticFloor({root[0],actor.runtime.position[1]+1.f,root[2]},
                      actor.runtime.position[1]-256.f,fromAnchor);
    bool contact=false;float quietSeconds=0;world.RagdollRestState(ref,contact,quietSeconds);
    Q6H_LOGI("RAGDOLL FLOOR actor=%08X parked=0 xyz=(%.3f %.3f %.3f) vy=%.3f floorBelow=%.3f floorFromAnchor=%.3f contact=%d quietSeconds=%.3f sleeping=%d",
             ref,root[0],root[1],root[2],velocity[1],below,fromAnchor,contact,quietSeconds,world.RagdollSleeping(ref));
   }
  }
  if(!gPlayerSession||!actor.ragdollStarted||!actor.corpsePose||actor.rigs.empty())continue;
  auto& player=gPlayerSession->player;const auto id=actor.source.refFormId;
  const auto push=player.Snapshot().ragdollPushes.find(id);
  if(push==player.Snapshot().ragdollPushes.end())continue;
  fo3anim::Matrix inverse;
  const auto scene=fo3anim::Multiply(actor.dialogueRoot,actor.rigs[0].scenePlacement);
  if(!fo3anim::Inverse(scene,inverse))continue;
  std::vector<fo3rigid::M> bones;std::vector<fo3rigid::V> linear,angular;
  if(!world.RagdollPose(id,bones,nullptr,&linear,&angular))continue;
  auto pose=*actor.corpsePose;pose.sleeping=false;
  if(pose.bones.size()!=linear.size())continue;
  for(size_t i=0;i<linear.size();++i){
   // The original actor applies radial velocity separately to each Havok
   // body, weighted by the body-part field of its collision filter.
   static constexpr std::array<float,32> weights{1,1,1,1,1,1,.75f,.5f,.75f,.5f,.25f,1,.75f,.5f,.75f,.5f,.25f,.75f,.75f,.75f,.75f,.75f,.75f};
   const auto& body=actor.ragdollDefinition->bodies[i];
   auto local=body.center;for(auto& v:local)v*=actor.ragdollScales[i];
   const auto center=fo3anim::Point(bones[i],local);
   for(const auto& effect:push->second){
    fo3rigid::V direction{};
    for(unsigned k=0;k<3;++k)direction[k]=center[k]-actor.runtime.position[k]-effect.originOffset[k];
    const float distance=std::hypot(direction[0],direction[1],direction[2]);
    if(distance>0)for(unsigned k=0;k<3;++k)linear[i][k]+=effect.speed*weights[body.bodyPart]*direction[k]/distance;
   }
   pose.bones[i].linear=fo3anim::Point(inverse,linear[i],true);
  }
  if(!fo3player::ValidCorpsePose(pose)||!world.SetRagdollMotion(id,linear,angular))continue;
  if(player.AcceptRagdollPush(id,pose)){
   actor.corpsePose=std::make_shared<const fo3player::CorpsePose>(std::move(pose));
   actor.lastFrame=UINT64_MAX;
  }
 }
}
void Q230CaptureRagdolls(){
 if(!gPlayerSession)return;
 for(auto& actor:gQ230NpcActors){
  if(!actor.ragdollStarted||actor.rigs.empty())continue;
  // Check activation before allocating/copying 18 body transforms and velocities.
  if(actor.corpsePose&&actor.corpsePose->sleeping&&fo3rigid::Live().RagdollSleeping(actor.source.refFormId))continue;
  std::vector<fo3rigid::M> bones;std::vector<fo3rigid::V> linear,angular;bool sleeping=false;
  if(!fo3rigid::Live().RagdollPose(actor.source.refFormId,bones,&sleeping,&linear,&angular))continue;
  if(sleeping&&actor.corpsePose&&actor.corpsePose->sleeping)continue;
  const auto scene=fo3anim::Multiply(actor.dialogueRoot,actor.rigs[0].scenePlacement);fo3anim::Matrix inverse;
  if(!fo3anim::Inverse(scene,inverse))continue;
  auto inverseRotation=inverse;if(!fo3rag::Rigid(inverseRotation))continue;
  float sceneScale=0;for(int r=0;r<3;++r)sceneScale+=scene[r]*scene[r];sceneScale=std::sqrt(sceneScale);
  fo3player::CorpsePose corpse;corpse.model=actor.source.skeletonModel;corpse.sleeping=sleeping;
  for(size_t i=0;i<bones.size();++i){auto global=fo3anim::Multiply(inverse,bones[i]);if(!fo3rag::Rigid(global)){corpse.bones.clear();break;}for(int c=0;c<3;++c)for(int r=0;r<3;++r)global[c*4+r]*=actor.ragdollScales[i]/sceneScale;corpse.bones.push_back({actor.ragdollDefinition->bodies[i].bone,global,fo3anim::Point(inverse,linear[i],true),fo3anim::Point(inverseRotation,angular[i],true)});}
  if(!fo3player::ValidCorpsePose(corpse))continue;
  actor.corpsePose=std::make_shared<const fo3player::CorpsePose>(std::move(corpse));actor.lastFrame=UINT64_MAX;
  if(gPlayerSession->player.ActorHealth(actor.source.refFormId)==0)
   gPlayerSession->player.SetCorpsePose(actor.source.refFormId,*actor.corpsePose);
 }
}

static bool Q230RagdollBounds(const Q230ActorVisual& actor,questrender::Bounds& out){
 if(!actor.corpsePose||!actor.ragdollDefinition||actor.rigs.empty())return false;
 const auto scene=fo3anim::Multiply(actor.dialogueRoot,actor.rigs[0].scenePlacement);
 if(actor.boundsCorpse==actor.corpsePose&&actor.corpseBoundsScene==scene){out=actor.cachedCorpseBounds;return true;}
 out={INFINITY,-INFINITY,INFINITY,-INFINITY,INFINITY,-INFINITY};
 for(size_t i=0;i<actor.corpsePose->bones.size();++i){
  const auto transform=fo3anim::Multiply(scene,actor.corpsePose->bones[i].global);
  const auto& body=actor.ragdollDefinition->bodies[i];float scale=0;for(int r=0;r<3;++r)scale+=transform[r]*transform[r];scale=std::sqrt(scale);
  const auto include=[&](const fo3rag::Capsule& capsule){
   const float margin=capsule.radius*scale+.2f;
   for(const auto& end:{capsule.a,capsule.b}){const auto p=fo3anim::Point(transform,end);out.minX=std::min(out.minX,p[0]-margin);out.maxX=std::max(out.maxX,p[0]+margin);out.minY=std::min(out.minY,p[1]-margin);out.maxY=std::max(out.maxY,p[1]+margin);out.minZ=std::min(out.minZ,p[2]-margin);out.maxZ=std::max(out.maxZ,p[2]+margin);}
  };
  include({body.a,body.b,body.radius});
  for(const auto& capsule:body.extraCapsules)include(capsule);
 }actor.boundsCorpse=actor.corpsePose;actor.corpseBoundsScene=scene;actor.cachedCorpseBounds=out;return true;
}
