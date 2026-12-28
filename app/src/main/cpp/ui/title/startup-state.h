#pragma once
#include <algorithm>
#include <cmath>

namespace fqstartup {
// Values 0..5 select the Android canvas. Title uses the native authored UI.
enum class Page { Logo, Name, Games, Guide, Recovery, Checking, Title };
enum class Action { None, Scan, Access, Open, Exit };
struct State {
    static constexpr int Busy=1, Access=2, Ready=4;
    Page page=Page::Logo;
    int selected=0, attempts=0;
    bool armed=false, drawn=false, recenter=true;
    double elapsed=0, previous=-1, retryAt=0;
    void Go(Page next) {
        page=next;
        armed=drawn=false;
        if(next==Page::Games || next==Page::Title)recenter=true;
    }
    void Suspend(){
        previous=-1;
        armed=false;
        recenter=true;
    }
    float Fade() const {
        if(page!=Page::Logo && page!=Page::Name)return 1;
        double t=elapsed-(page==Page::Name?2.5:0.);
        return float(std::clamp(std::min(t/.45,(2.5-t)/.35),0.,1.));
    }
    Action Tick(double now,bool focus,bool a,bool b,float x,float y,int status) {
        if(!focus){Suspend();return Action::None;}
        if(previous>=0 && drawn)elapsed+=std::clamp(now-previous,0.,.1);
        previous=now;
        if(page==Page::Checking && !(status&Busy)){
            if(status&Ready)return Action::Open;
            Go(Page::Guide);
        }
        if(page==Page::Logo && elapsed>=2.5)Go(Page::Name);
        if(page==Page::Name && elapsed>=5)Go(Page::Games);
        if(!drawn || page==Page::Title)return Action::None;
        if(!a && !b && std::abs(x)<.3f && std::abs(y)<.3f)armed=true;
        if(!armed || (!a && !b && std::abs(x)<.65f && std::abs(y)<.65f))return Action::None;
        armed=false;
        if(page==Page::Logo || page==Page::Name){
            if(a && !(status&Busy))Go(Page::Games);
        }else if(page==Page::Games){
            if(b)return Action::Exit;
            if(a && !selected && (status&Ready)){
                Go(Page::Checking);
                return Action::Scan; // Revalidate before binding the process to an install.
            }
            if(a || y<-.65f)Go(Page::Guide);
            else if(std::abs(x)>.65f)selected=x>0;
        }else if(page==Page::Guide){
            if(b)Go(Page::Games);
            else if(a && !(status&Busy))return status&Access?Action::Scan:Action::Access;
        }else if(page==Page::Recovery){
            if(b)Go(Page::Games);
            else if(a){Go(Page::Checking);return Action::Scan;}
        }
        return Action::None;
    }
    void Opening(){
        attempts=0;retryAt=0;
        Go(Page::Title);
    }
    void Failed(double now){
        drawn=false;
        if(++attempts>=3)Go(Page::Recovery);
        else retryAt=now+.45;
    }
};
}
