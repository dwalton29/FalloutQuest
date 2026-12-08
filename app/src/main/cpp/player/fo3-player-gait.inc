// Bake the original third-person ankle tracks when binding the VR skeleton.
// Runtime work is two interpolations and two IK solves, shared by all outfits.
struct PlayerStride {
    static constexpr int Samples=32;
    std::array<std::array<fo3vr::V,Samples>,2> feet{};
    float length=0,duration=0;

    void Load(const std::string& path,const std::array<int,2>& ankles) {
        *this={};
        std::vector<uint8_t> bytes;
        fo3anim::Clip clip;
        if(!LoadFalloutMeshFile(path,bytes)||!fo3anim::DecodeClip(bytes,clip)||
           ankles[0]<0||ankles[1]<0||clip.frequency<=0||clip.stop<=clip.start)return;
        const float seconds=(clip.stop-clip.start)/clip.frequency;
        float contact=0;
        for(const auto& key:clip.textKeys)if(key.text=="m:L")
            contact=std::clamp((key.time-clip.start)/(clip.stop-clip.start),0.f,1.f);
        fo3anim::Pose pose;
        for(int i=0;i<Samples;++i){
            const float t=std::fmod(contact+float(i)/Samples,1.f)*seconds;
            if(!fo3anim::Sample(gVrSkeleton,clip,t,pose))return;
            for(int side=0;side<2;++side){
                const auto& m=pose.global[ankles[side]];
                feet[side][i]={m[12]/FO3_UNITS_PER_METRE,m[14]/FO3_UNITS_PER_METRE,-m[13]/FO3_UNITS_PER_METRE};
            }
        }
        float excursion=0;
        for(auto& foot:feet){
            fo3vr::V centre{};
            float bottom=foot.front().y,front=foot.front().z,back=front;
            for(auto p:foot){
                centre=centre+p*(1.f/Samples);
                bottom=std::min(bottom,p.y);
                front=std::min(front,p.z);back=std::max(back,p.z);
            }
            centre.y=bottom;
            for(auto& p:foot)p=p-centre;
            excursion=std::max(excursion,back-front);
        }
        if(excursion<.025f)return;
        length=2*excursion;
        for(const auto& track:clip.tracks)if(track.bone==clip.accumulationRoot&&track.translation.keys.size()>=2){
            const auto& a=track.translation.keys.front().value;
            const auto& b=track.translation.keys.back().value;
            const float travel=std::hypot(b[0]-a[0],b[1]-a[1])/FO3_UNITS_PER_METRE;
            if(travel>.1f)length=travel;
        }
        duration=seconds;
    }

    fo3vr::V Foot(int side,float phase)const{
        const float sample=phase*Samples;
        const int i=int(sample)%Samples;
        const float blend=sample-int(sample);
        return feet[side][i]*(1-blend)+feet[side][(i+1)%Samples]*blend;
    }
};
struct PlayerLegRig {
    PlayerStride walk,run,sneak;
    std::array<std::array<int,3>,2> bones{};
    std::array<fo3vr::V,2> worldOffsets{};
    float phase=0;

    void Bind(){
        *this={};
        std::array<int,2> ankles;
        for(int side=0;side<2;++side){
            const std::string prefix=side?"Bip01 R ":"Bip01 L ";
            bones[side]={fo3anim::FindBone(gVrSkeleton,prefix+"Thigh"),fo3anim::FindBone(gVrSkeleton,prefix+"Calf"),fo3anim::FindBone(gVrSkeleton,prefix+"Foot")};
            ankles[side]=bones[side][2];
        }
        const std::string root="characters/_male/";
        const std::string movement=root+"locomotion/"+(gPlayerSession&&gPlayerSession->player.PlayerFemale()?"female/":"male/");
        walk.Load(movement+"mtforward.kf",ankles);
        run.Load(movement+"mtfastforward.kf",ankles);
        sneak.Load(root+"sneakmtforward.kf",ankles);
    }

    void Advance(float dx,float dz,float dt,bool enabled,bool crouched,float yaw){
        const float distance=std::hypot(dx,dz);
        if(!enabled||dt<=0||distance>.7f){worldOffsets={};phase=0;return;}
        const float speed=distance/dt;
        const PlayerStride* gait=&walk;
        if(crouched&&sneak.duration>0)gait=&sneak;
        else if(run.duration>0&&(walk.duration<=0||speed>(walk.length/walk.duration+run.length/run.duration)*.5f))gait=&run;
        const bool moving=gait->duration>0&&speed>.06f;
        if(moving)phase=std::fmod(phase+distance/gait->length,1.f);
        const auto right=fo3vr::Rotate(fo3vr::Axis({0,1,0},yaw),{1,0,0});
        const float blend=1.f-std::exp(-dt*(moving?24.f:16.f));
        for(int side=0;side<2;++side){
            fo3vr::V target{};
            if(moving){
                const auto p=gait->Foot(side,phase);
                target=right*p.x+fo3vr::V{-dx/distance,0,-dz/distance}*p.z;
                target.y=p.y;
            }
            auto& offset=worldOffsets[side];
            offset=offset+(target-offset)*blend;
            if(!moving&&fo3vr::Length(offset)<.001f)offset={};
        }
    }
} gPlayerLegRig;
