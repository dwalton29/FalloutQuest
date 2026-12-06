// One Bullet body per authored wreck fragment, shared by all its material draws.
namespace fo3wreck {
struct Blast {std::array<float,3> game;float radius,impulse;};
static std::unordered_map<uint32_t,Blast> blasts;
struct Piece {Vec3 center;std::vector<size_t> draws;fo3rigid::M publishedPose{};bool published=false;};
static std::unordered_map<uint64_t,Piece> pieces;
static uint64_t revision=UINT64_MAX;

static void Clear(){
    pieces.clear();
    blasts.clear();
    revision=UINT64_MAX;
}
static void RememberBlast(uint32_t ref,const std::array<float,3>& game,float radius,float impulse){
    blasts[ref]={game,radius,impulse};
}
static void Prepare(){
    const auto next=gFo3VisualPublication.Revision();
    if(revision==next)return;
    revision=next;
    if(pieces.empty()&&blasts.empty()&&(!gFo3ReferenceState||gFo3ReferenceState->modelStages.empty()))return;
    auto& world=fo3rigid::Live();
    for(auto& entry:pieces){entry.second.draws.clear();entry.second.published=false;}
    std::unordered_set<uint32_t> delivered;
    for(size_t i=0;i<gObjects.size();++i){
        const auto& object=gObjects[i];
        if(!object.fragmentId||!object.rigidBody)continue;
        auto& part=pieces[object.fragmentId];
        part.draws.push_back(i);
        if(world.Has(object.fragmentId))continue;
        part.center=object.rigidCenter;
        auto pose=fo3rigid::Identity();
        pose[12]=part.center.x;pose[13]=part.center.y;pose[14]=part.center.z;
        if(!world.Add(object.fragmentId,object.rigidBody->asset,pose,fo3rigid::World::PropKind::Debris))continue;
        const auto it=blasts.find(object.refFormId);
        if(it==blasts.end())continue;
        const auto& b=it->second;
        const fo3rigid::V origin{(b.game[0]-gSceneCenterXQ1730)/FO3_UNITS_PER_METRE,
            FLOOR_Y+(b.game[2]-gSceneFloorZQ1730)/FO3_UNITS_PER_METRE,
            SCENE_FORWARD-(b.game[1]-gSceneCenterYQ1730)/FO3_UNITS_PER_METRE};
        world.BlastBody(object.fragmentId,origin,b.radius/FO3_UNITS_PER_METRE,b.impulse);
        delivered.insert(object.refFormId);
    }
    for(auto ref:delivered)blasts.erase(ref);
    for(auto it=pieces.begin();it!=pieces.end();){
        if(!it->second.draws.empty()){++it;continue;}
        world.Remove(it->first);
        it=pieces.erase(it);
    }
}
static void Update(){
    for(auto& [key,piece]:pieces){
        fo3rigid::M pose;
        if(!fo3rigid::Live().Pose(key,pose))continue;
        if(piece.published&&piece.publishedPose==pose)continue;
        piece.publishedPose=pose;piece.published=true;
        const auto& c=piece.center;
        for(unsigned row=0;row<3;++row)pose[12+row]-=pose[row]*c.x+pose[4+row]*c.y+pose[8+row]*c.z;
        for(auto draw:piece.draws)std::copy(pose.begin(),pose.end(),gObjects[draw].q220DynamicTransform);
    }
}
}
