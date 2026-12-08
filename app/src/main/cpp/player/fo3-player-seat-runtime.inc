// Original FURN marker and KF data is prepared with the scene, never loaded
// from an aiming ray or the per-eye draw path.
bool Fo3PlayerSeatBlocked(){return gPlayerSeat.Busy();}
uint32_t Fo3PlayerSeatReference(){return gPlayerSeat.seated?gPlayerSeat.reference:0;}
static size_t Fo3PlayerSeatSlot(uint32_t reference,bool requireFree=false){
 if(!gPlayerSeat.scene)return SIZE_MAX;
 for(size_t i=0;i<gPlayerSeat.scene->slots.size();++i){const auto& s=gPlayerSeat.scene->slots[i];
  if(s.reference!=reference||!fo3seat::Usable(s))continue;
  if(!requireFree||!gPlayerSeat.scene->reservations->owners.count(fo3furniture::ReservationKey(reference,s.seat)))return i;
 }return SIZE_MAX;
}
bool CanFo3PlayerSit(uint32_t reference){
 if(!gPlayerSession||gPlayerSession->saveBlocked||gPlayerSeat.Busy())return false;
 if(gPlayerSeat.seated)return reference==gPlayerSeat.reference;
 const auto& p=gPlayerSession->player;if(!IsFo3ReferenceEnabled(p,reference))return false;
 const auto owner=p.ResolveOwnership(reference);if(!owner.known||(!owner.permitted&&!owner.inherited))return false;
 return gQ210PlayerBodyReady&&Fo3PlayerSeatSlot(reference,true)!=SIZE_MAX;
}
bool HasFo3PlayerSeat(uint32_t reference){return Fo3PlayerSeatSlot(reference)!=SIZE_MAX;}
bool BeginFo3PlayerSit(uint32_t reference){
 if(!CanFo3PlayerSit(reference))return false;
 const double now=std::chrono::duration<double>(Fo3GameplayNow().time_since_epoch()).count();
 if(gPlayerSeat.seated){gPlayerSeat.Leave(now);return true;}
 const auto index=Fo3PlayerSeatSlot(reference,true);Vec3 eye;if(!Q211FindAvatarHeadAnchor(eye))return false;
 fo3seat::Pose sit,stand;
 if(!fo3seat::TargetsFromSceneEye(gPlayerSeat.scene->slots[index],gVrSkeleton,{eye.x,eye.y,eye.z},SCENE_FORWARD,FLOOR_Y,FO3_UNITS_PER_METRE,sit,stand))return false;
 // Convert authored game-world skin matrices to the VR scene once per seating.
 const float u=1.f/FO3_UNITS_PER_METRE;
 const auto origin=Q240ScenePosition({0,0,0});
 const fo3anim::Matrix worldFromGame={u,0,0,0,0,0,-u,0,0,u,0,0,origin[0],origin[1],origin[2],1};
 auto bindFromGame=worldFromGame;bindFromGame[12]=0;bindFromGame[13]=FLOOR_Y;bindFromGame[14]=SCENE_FORWARD;
 fo3anim::Matrix gameFromBind;
 if(!fo3anim::Inverse(bindFromGame,gameFromBind))return false;
 for(auto& bone:sit.lowerBody)bone.second=fo3anim::Multiply(worldFromGame,fo3anim::Multiply(bone.second,gameFromBind));
 sit.eye=Q240ScenePosition(sit.eye);stand.eye=Q240ScenePosition(stand.eye);sit.bodyDrop/=FO3_UNITS_PER_METRE;
 return gPlayerSeat.Begin(reference,index,sit,stand,now);
}
