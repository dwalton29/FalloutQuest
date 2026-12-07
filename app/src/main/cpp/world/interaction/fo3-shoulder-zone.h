#pragma once
#include <array>
#include <cmath>
#include <cstdint>

namespace fo3shoulder {
using Point = std::array<float,3>;
struct Zone {
    Point shoulder{}, right{1,0,0}, rear{0,0,1};
    bool ready=false;
    bool Contains(Point hand,bool entered) const {
        if(!ready)return false;
        const float dx=hand[0]-shoulder[0],dy=hand[1]-shoulder[1],dz=hand[2]-shoulder[2];
        const float side=dx*right[0]+dz*right[2],back=dx*rear[0]+dz*rear[2];
        const float margin=entered?.07f:0.f;
        // Admit an over-the-top reach before the controller disappears behind the HMD.
        return std::abs(side)<=.26f+margin && dy>=-.17f-margin && dy<=.37f+margin &&
               back<=.42f+margin && back>=(dy>.06f?-.12f:-.045f)-margin;
    }
};
struct Gesture {
    uint32_t reference=0;
    bool inside=false,armed=false;
    double lastInside=0;
    void Reset(){*this={};}
    bool Update(int hand,uint32_t ref,bool tracked,bool eligible,float grip,
                const Zone& zone,Point controller,double now){
        if(hand<0||hand>1||!ref||!eligible||!std::isfinite(grip)||!std::isfinite(now)){Reset();return false;}
        if(reference!=ref){Reset();reference=ref;}
        if(armed&&(now<lastInside||now-lastInside>.30))armed=false;
        if(tracked){
            inside=zone.Contains(controller,inside);
            if(!inside)armed=false;
            else if(grip>.25f){armed=true;lastInside=now;}
        }
        if(grip>.25f)return false;
        const bool stow=armed;
        Reset();return stow;
    }
};
struct MouthHold {
    double began=-1,last=-1;
    bool attempted=false;
    bool Update(bool contact,double now){
        if(!contact||!std::isfinite(now)){*this={};return false;}
        if(last<0||now<last||now-last>.15){began=now;attempted=false;}
        last=now;
        if(attempted||now-began<.35)return false;
        attempted=true;return true;
    }
};
}
