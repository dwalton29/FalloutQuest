static std::array<float,4> Q230RagdollRotation(const std::array<float,3>& a,bool legacy){
 const float cx=std::cos(a[0]/2),sx=std::sin(a[0]/2),cy=std::cos(a[1]/2),sy=std::sin(a[1]/2),cz=std::cos(a[2]/2),sz=std::sin(a[2]/2);
 // ACHR stores the inverse of the bone-to-parent rotation.
 const float sign=legacy?1.f:-1.f;
 return {cx*cy*cz+sx*sy*sz,sign*(sx*cy*cz-cx*sy*sz),sign*(cx*sy*cz+sx*cy*sz),sign*(cx*cy*sz-sx*sy*cz)};
}
// Scene worker: decode the original rig once per skeleton in this batch.
static void Q230CacheRagdoll(Q230ActorVisual& actor,
 std::unordered_map<std::string,std::shared_ptr<const fo3rag::Definition>>& cache,
 const fo3player::PagedStateMap<fo3player::ActorState>* saved,bool startsDead){
 // Initial globals/local attachment transforms must exist even before the
 // first visible draw, including on restored corpses that bypass animation.
 fo3anim::BindClip(actor.skeleton,actor.clip,actor.pose);
 if(!fo3anim::Sample(actor.skeleton,actor.clip,0,actor.pose))return;
 const auto& path=actor.source.skeletonModel;
 auto found=cache.find(path);
 if(found==cache.end()){
  std::vector<uint8_t> bytes;auto definition=std::make_shared<fo3rag::Definition>();std::string error;
  if(!LoadFalloutMeshFile(path,bytes)||!fo3rag::Read(bytes,*definition,error)){
   Q6H_LOGI("NPC RAGDOLL UNAVAILABLE model=%s reason=%s",path.c_str(),error.c_str());definition.reset();
  }else Q6H_LOGI("NPC RAGDOLL ASSET model=%s bodies=%zu joints=%zu",path.c_str(),definition->bodies.size(),definition->joints.size());
  found=cache.emplace(path,std::move(definition)).first;
 }
 if(!found->second)return;
 for(const auto& body:found->second->bodies){const int bone=fo3anim::FindBone(actor.skeleton,body.bone);if(bone<0){actor.ragdollBones.clear();return;}actor.ragdollBones.push_back(bone);}
 actor.ragdollDefinition=found->second;
 if(saved){const auto state=saved->find(actor.source.refFormId);
  if(state!=saved->end()&&!state->second.dead)return;
  if(state!=saved->end()&&state->second.dead&&state->second.corpse&&state->second.corpse->model==path){
   const auto& corpse=*state->second.corpse;bool matches=corpse.bones.size()==actor.ragdollBones.size();
   for(size_t i=0;matches&&i<corpse.bones.size();++i)matches=corpse.bones[i].name==actor.ragdollDefinition->bodies[i].bone;
   if(matches&&fo3rag::ApplyPose(actor.skeleton,actor.pose,corpse)){actor.corpsePose=state->second.corpse;actor.ragdollStarted=true;}
  }
 }
 const auto& placed=actor.source.placedBones;
 if(!startsDead||placed.empty()||placed.size()!=actor.ragdollBones.size())return;
 for(size_t i=0;i<placed.size();++i)
  if(placed[i].bodyPart!=actor.ragdollDefinition->bodies[i].bodyPart)return;
 auto pose=actor.pose;
 auto compose=[&](bool legacy){
  for(size_t i=0;i<pose.local.size();++i)pose.local[i]=actor.skeleton.bones[i].bind;
  const int root=actor.skeleton.bones[actor.ragdollBones.front()].parent;
  if(root>=0)pose.local[root].rotation=Q230RagdollRotation(actor.source.ragdollRotation,legacy);
  for(size_t i=0;i<placed.size();++i){
   auto& bone=pose.local[actor.ragdollBones[i]];
   bone.translation=placed[i].translation;
   bone.rotation=Q230RagdollRotation(placed[i].angles,legacy);
  }
  return fo3anim::ComposePose(actor.skeleton,pose);
 };
 if(actor.corpsePose){
  // Old saves can contain either version of the editor pose, marked asleep
  // before the first physics step. Preserve every pose moved by simulation.
  if(!actor.corpsePose->sleeping)return;
  auto matchesPlacement=[&](bool legacy){
   if(!compose(legacy))return false;
   for(size_t i=0;i<placed.size();++i){
    const auto& bone=actor.corpsePose->bones[i];
    if(bone.global!=pose.global[actor.ragdollBones[i]]||
       bone.linear!=fo3rag::V{}||bone.angular!=fo3rag::V{})return false;
   }
   return true;
  };
  if(!matchesPlacement(false)&&!matchesPlacement(true))return;
 }
 if(!compose(false))return;
 fo3player::CorpsePose corpse;corpse.model=path;corpse.sleeping=false;
 for(size_t i=0;i<placed.size();++i)corpse.bones.push_back({actor.ragdollDefinition->bodies[i].bone,pose.global[actor.ragdollBones[i]],{},{}});
 if(!fo3player::ValidCorpsePose(corpse))return;
 actor.pose=std::move(pose);
 actor.corpsePose=std::make_shared<const fo3player::CorpsePose>(std::move(corpse));
 actor.ragdollStarted=true;
}
