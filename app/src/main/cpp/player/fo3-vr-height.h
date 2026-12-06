#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace fo3vrheight {
inline constexpr float StandardStandingHeight=1.55f;
// Device preferences, independent of Fallout saves and authored actor scale.
struct Settings {
    float adjustment=0,standing=0,crouchDrop=.28f;
    bool physicalCrouch=true;
    // Virtual floor-relative origin correction, independent of fine adjustment.
    float originOffset=0;
    bool Valid()const{return std::isfinite(adjustment)&&adjustment>=-.5f&&adjustment<=.5f&&
        std::isfinite(standing)&&(standing==0||(standing>=.7f&&standing<=2.5f))&&
        std::isfinite(crouchDrop)&&crouchDrop>=.15f&&crouchDrop<=.5f&&
        std::isfinite(originOffset)&&std::abs(originOffset)<=1.5f;}
    bool Load(const std::string& path){
        FILE* f=std::fopen(path.c_str(),"r");if(!f)return false;
        Settings next;int version=0,physical=0;
        const int read=std::fscanf(f,"FQVR %d %f %f %f %d",&version,&next.adjustment,&next.standing,&next.crouchDrop,&physical);
        const bool offsetRead=version==1||(version==2&&std::fscanf(f,"%f",&next.originOffset)==1);
        std::fclose(f);next.physicalCrouch=physical!=0;
        if(read!=5||!offsetRead||(physical!=0&&physical!=1)||!next.Valid())return false;
        *this=next;return true;
    }
    bool Save(const std::string& path)const{
        if(path.empty()||!Valid())return false;
        const std::string temp=path+".tmp";FILE* f=std::fopen(temp.c_str(),"w");if(!f)return false;
        std::fprintf(f,"FQVR 2 %.6f %.6f %.6f %d %.6f\n",adjustment,standing,crouchDrop,physicalCrouch,originOffset);
        const bool ok=!std::ferror(f);const bool closed=std::fclose(f)==0;
        return ok&&closed&&std::rename(temp.c_str(),path.c_str())==0;
    }
};
// Tracking-space estimate, in metres. Leave room to lean over the feet.
struct SupportAnchor {
    float x=0,z=0;
    bool ready=false;
    void Follow(float headX,float headZ,float drop){
        if(!ready){x=headX;z=headZ;ready=true;return;}
        const float dx=headX-x,dz=headZ-z,distance=std::hypot(dx,dz);
        const float reach=.16f+std::clamp(drop,0.f,.45f)*.55f;
        if(distance>reach){x=headX-dx*reach/distance;z=headZ-dz*reach/distance;}
    }
};
struct Tracking {
    float floor=-StandardStandingHeight,head=0,candidate=0,stableSeconds=0;
    bool floorReady=false,stageFloor=false,headTracked=false;
    void Observe(float headY,bool tracked,bool floorValid,float floorY,const Settings& settings){
        headTracked=tracked&&std::isfinite(headY)&&std::abs(headY)<20;
        if(!headTracked)return;
        head=headY;
        if(floorValid&&std::isfinite(floorY)&&std::abs(floorY)<20){floor=floorY;floorReady=stageFloor=true;}
        else if(!floorReady){floor=headY-(settings.standing>0?settings.standing-settings.originOffset:StandardStandingHeight);floorReady=true;}
    }
    float PhysicalHeight(float y)const{return y-floor;}
    float MappedHeight(float y,const Settings& settings)const{return PhysicalHeight(y)+settings.originOffset;}
    float Shift(float sceneFloor,const Settings& settings)const{return sceneFloor-floor+settings.originOffset+settings.adjustment;}
    // Reset the virtual viewpoint to standard standing eye height at the
    // current tracked pose, without requiring the user to stand physically.
    bool ResetHeight(Settings& settings)const{
        const float height=PhysicalHeight(head);
        if(!headTracked||!floorReady||!std::isfinite(height)||height<.08f||height>3.f)return false;
        Settings next;
        next.standing=StandardStandingHeight;
        next.originOffset=next.standing-height;
        if(!next.Valid())return false;
        settings=next;return true;
    }
    bool Calibrate(Settings& settings)const{
        const float height=PhysicalHeight(head);
        if(!headTracked||!floorReady||height<.7f||height>2.5f)return false;
        settings.standing=height;settings.originOffset=0;return true;
    }
    bool AutoCalibrate(Settings& settings,float dt){
        if(settings.standing>0)return false;
        const float height=PhysicalHeight(head);
        if(!headTracked||height<.7f||height>2.5f){candidate=stableSeconds=0;return false;}
        if(candidate==0||std::abs(height-candidate)>.04f){candidate=height;stableSeconds=0;return false;}
        stableSeconds+=std::clamp(dt,0.f,.05f);
        return stableSeconds>=.5f&&Calibrate(settings);
    }
    void Recenter(float oldFromNewY){
        if(floorReady&&std::isfinite(oldFromNewY))floor-=oldFromNewY;
        headTracked=false;
        candidate=stableSeconds=0;
    }
};
// A capsule may become a sphere, but may never be shorter than its diameter.
inline float CapsuleHeight(float desired,float radius,float scale){
    return std::clamp(desired,2*radius+.002f*scale,3.1f*scale);
}
}
