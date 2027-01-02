#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>

namespace fqsettings {
// Device preferences. Kept separate from player state and tracking calibration.
enum Key { Difficulty, Rest, Wait, Travel, Brightness, Opacity, Hud, Pip,
           Dialogue, General, Turning, Vignette, Seated, GuidedAmmo, ButtonReload, Count };
struct Item { const char* name; int initial,maximum; };
inline constexpr Item rows[Count]{
    {"Difficulty",2,4},{"Save on Rest",1,1},{"Save on Wait",1,1},{"Save on Travel",1,1},
    {"Brightness",16,20},{"HUD Opacity",10,10},{"HUD Colour",0,3},{"Pip-Boy Colour",0,3},
    {"Dialog Subtitles",1,1},{"General Subtitles",0,1},
    {"Turning",1,3},{"Smooth Turning Vignetting",1,1},{"Play Mode",0,1},{"Guided Ammo",1,1},{"Reload Mode",0,1}
};
struct Preferences {
    std::array<int,Count> values{};
    Preferences(){for(int i=0;i<Count;++i)values[i]=rows[i].initial;}
    int operator[](Key k)const{return values[k];}
    void Adjust(Key k,int direction){
        int& v=values[k];
        const int max=rows[k].maximum;
        v=k==Brightness||k==Opacity?std::clamp(v+direction,0,max):(v+direction+max+1)%(max+1);
    }
    std::string Label(Key k)const{
        constexpr const char* levels[]{"Very Easy","Easy","Normal","Hard","Very Hard"};
        constexpr const char* colours[]{"Green","Amber","Blue","White"};
        constexpr const char* turns[]{"Snap 15 deg","Snap 30 deg","Snap 45 deg","Smooth"};
        const int v=values[k];
        std::string label=std::string(rows[k].name)+": ";
        switch(k){
        case Difficulty:return label+levels[v];
        case Hud:case Pip:return label+colours[v];
        case Brightness:case Opacity:return label+std::to_string(v*100/rows[k].maximum)+"%";
        case Turning:return label+turns[v];
        case ButtonReload:return label+(v?"Press B":"Manual (VR)");
        case Seated:return label+(v?"Seated":"Standing");
        default:return label+(v?"On":"Off");
        }
    }
    bool Load(const std::string& root){
        FILE* f=std::fopen((root+"/menu-settings.cfg").c_str(),"r");
        if(!f)return false;
        Preferences next;
        int version=0;
        bool ok=std::fscanf(f,"FQMENU %3d",&version)==1&&version>=1&&version<=3;
        // v1 ends after Play Mode. Keep all existing choices and default new fields.
        const int fields=version==1?int(Seated)+1:version==2?int(GuidedAmmo)+1:int(Count);
        for(int i=0;i<fields&&ok;++i){
            int& v=next.values[i];
            ok=std::fscanf(f,"%5d",&v)==1&&v>=0&&v<=rows[i].maximum;
        }
        char tail;
        ok=ok&&std::fscanf(f," %c",&tail)==EOF&&!std::ferror(f);
        std::fclose(f);
        if(ok)*this=next;
        return ok;
    }
    bool Save(const std::string& root)const{
        const auto path=root+"/menu-settings.cfg",temp=path+".tmp";
        FILE* f=std::fopen(temp.c_str(),"w");
        if(!f)return false;
        std::fprintf(f,"FQMENU 3");
        for(int v:values)std::fprintf(f," %d",v);
        std::fputc('\n',f);
        const bool ok=!std::ferror(f);
        if(std::fclose(f)==0&&ok&&std::rename(temp.c_str(),path.c_str())==0)return true;
        std::remove(temp.c_str());
        return false;
    }
};
inline Preferences options;
inline bool SaveArrival(bool fastTravel){return !fastTravel || options[Travel];}
inline float Gamma(){return 1.4f-.04f*options[Brightness];}
inline float Alpha(){return .1f*options[Opacity];}
inline const float* Colour(Key k){
    static constexpr float rgb[][3]{{26.f/255,1,128.f/255},{1,.71f,.22f},{.36f,.75f,1},{1,1,1}};
    return rgb[options[k]];
}
// fDiffMultHPByPC / fDiffMultHPToPC, VE through VH.
inline float DamageScale(bool byPlayer,bool toPlayer){
    constexpr float scales[]{2,1.5f,1,.75f,.5f};
    const int level=options[Difficulty];
    return byPlayer==toPlayer?1.f:scales[byPlayer?level:4-level];
}
inline float vignette=0;
inline float TurnDelta(float x,float dt,bool blocked,bool& latched){
    const float axis=std::abs(x);
    if(blocked){latched=axis>=.30f;vignette=0;return 0;}
    if(axis<.30f)latched=false;
    const float step=std::clamp(dt,0.f,.05f);
    const bool smooth=options[Turning]==3;
    const float speed=(smooth&&!latched)?std::clamp((axis-.30f)/.70f,0.f,1.f):0;
    const float target=options[Vignette]?speed:0;
    vignette+=std::clamp(target-vignette,-step*5,step*9);
    constexpr float rad=3.14159265f/180;
    if(smooth)return -std::copysign(90*rad*step*speed,x);
    if(latched||axis<=.65f)return 0;
    latched=true;
    return -std::copysign(15*rad*(1+options[Turning]),x);
}
}
