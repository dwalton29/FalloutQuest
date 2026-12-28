#pragma once
#include "startup-state.h"
#include "ui/loading/fo3-loading-pose.h"
#include <array>

namespace fqstartup {
constexpr int CanvasWidth=1280, CanvasHeight=800;
constexpr float PixelMetres=.00225f;
enum class Target { None, Fallout, Vegas, FalloutHelp, VegasHelp, Primary, Back };
struct Hit {
    float x=0,y=0;
    bool inside=false;
    Target target=Target::None;
};

// LauncherPanel uses the same pixel coordinates for its cogs, labels and buttons.
inline Target TargetAt(Page page,float x,float y) {
    if(page==Page::Games){
        bool left=x>=100 && x<=600, right=x>=680 && x<=1180;
        if(y>=207 && y<=695){
            if(left)return Target::Fallout;
            if(right)return Target::Vegas;
        }
        if(y>=708 && y<=779){
            if(left)return Target::FalloutHelp;
            if(right)return Target::VegasHelp;
        }
    }
    if((page==Page::Guide || page==Page::Recovery) && y>=644 && y<=741){
        if(x>=125 && x<=616)return Target::Primary;
        if(x>=664 && x<=1155)return Target::Back;
    }
    return Target::None;
}

// The OpenXR aim ray is local -Z. Intersect the actual world-space panel,
// then undo its rigid transform and the Y flip used by WorldRegion.
template<class Pose>
inline Hit Project(Page page,const fo3loadingpose::Matrix& panel,const Pose& aim){
    const auto& q=aim.orientation;
    const auto& p=aim.position;
    const float* m=panel.m;
    const float dx=-2*(q.x*q.z+q.w*q.y), dy=2*(q.w*q.x-q.y*q.z),
                dz=2*(q.x*q.x+q.y*q.y)-1;
    const float ox=p.x-m[12],oy=p.y-m[13],oz=p.z-m[14];
    const float denom=dx*m[8]+dy*m[9]+dz*m[10];
    if(!(denom<-.0001f))return {};
    const float distance=-(ox*m[8]+oy*m[9]+oz*m[10])/denom;
    if(!(distance>0))return {};
    const float x=ox+distance*dx,y=oy+distance*dy,z=oz+distance*dz;
    const float u=CanvasWidth*.5f+(x*m[0]+y*m[1]+z*m[2])/PixelMetres;
    const float v=CanvasHeight*.5f-(x*m[4]+y*m[5]+z*m[6])/PixelMetres;
    if(!(u>=0 && u<CanvasWidth && v>=0 && v<CanvasHeight))return {};
    return {u,v,true,TargetAt(page,u,v)};
}

struct Pointers {
    std::array<Hit,2> dots{};
    std::array<bool,2> released{};
    void Reset(){dots={};released={};}

    // Consume presses even on empty space. Tracking must be valid at release
    // and at press so moving a held trigger into a target cannot activate it.
    void Input(State& s,const std::array<Hit,2>& hits,const std::array<bool,2>& tracked,
               const std::array<float,2>& pressure,bool& a,bool& b,float& y){
        Target click=Target::None,hover=Target::None;
        for(unsigned i=0;i<2;++i){
            const auto previous=dots[i].target;
            if(!tracked[i]){dots[i]={};released[i]=false;continue;}
            dots[i]=hits[i];
            auto target=hits[i].target;
            if(target!=previous && target!=Target::None)hover=target;
            if(pressure[i]<.25f)released[i]=true;
            else if(pressure[i]>.68f){
                if(released[i] && target!=Target::None)click=target;
                released[i]=false;
            }
        }
        if(a || b)return;
        auto choice=click!=Target::None?click:hover;
        if(choice==Target::Fallout || choice==Target::FalloutHelp)s.selected=0;
        if(choice==Target::Vegas || choice==Target::VegasHelp)s.selected=1;
        if(click==Target::Back)b=true;
        else if(click==Target::FalloutHelp || click==Target::VegasHelp)y=-1;
        else if(click!=Target::None)a=true;
    }
};
}
