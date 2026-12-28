// Fallout 3 LevelUpMenu: two canonical pages (skills, perks) followed by
// Intense Training's S.P.E.C.I.A.L. choice when selected. World-space panel
// uses the established VR text renderer; source data comes from PERK/GMST.
#include "player/fo3-levelup-rules.h"

struct Fo3LevelUpSession {
    enum class Page : uint8_t { Skills, Perks, Intense, Tag };
    fo3dialogue::Panel panel;
    fo3loot::Cursor cursor;
    fo3levelup::Skills original{},allocated{};
    std::vector<uint32_t> eligible;
    Page page=Page::Skills;
    fo3player::Player* owner=nullptr;
    fo3player::Player* observedPlayer=nullptr;
    uint32_t observedExperience=0;
    double experienceFeedbackUntil=0;
    uint32_t selectedPerk=0;
    int points=0,remaining=0;
    bool lastA=false,lastB=false,preloadedSounds=false;
    uint64_t serial=20000000;
};
Fo3LevelUpSession gLevelUp;

// The existing interaction runtime has a safe pointer-backed focus query.

static constexpr std::array<const char*,14> Fo3LevelUpSkillNames{
    "Barter","Big Guns","Energy Weapons","Explosives","Lockpick",
    "Medicine","Melee Weapons","Repair","Science","Small Guns",
    "Sneak","Speech","Throwing","Unarmed"
};
static constexpr std::array<const char*,7> Fo3LevelUpSpecialNames{
    "Strength","Perception","Endurance","Charisma",
    "Intelligence","Agility","Luck"
};
void Fo3LevelUpRefresh() {
    auto& u=gLevelUp;
    if(!u.owner)return;
    const auto& player=*u.owner;
    auto& panel=u.panel;panel.choices.clear();panel.visible=true;
    const auto level=uint32_t(player.Snapshot().level)+1;
    panel.title="WELCOME TO LEVEL "+std::to_string(level);
    if(u.page==Fo3LevelUpSession::Page::Skills){
        panel.subtitle="SKILL POINTS LEFT: "+std::to_string(u.remaining)+
            " / "+std::to_string(u.points);
        for(size_t i=0;i<u.allocated.size();++i) {
            if(i==12)continue; // No Throwing skill in original Fallout 3.
            panel.choices.push_back(std::string(Fo3LevelUpSkillNames[i])+
                "  "+std::to_string(player.LevelSkillValue(i,u.allocated[i]))+
                (u.allocated[i]>u.original[i]?
                    " (+"+std::to_string(int(u.allocated[i])-int(u.original[i]))+")":""));
        }
        panel.choices.push_back("RESET SKILL POINTS");
        panel.choices.push_back("CONTINUE");
        panel.footer="A Add/Select    B Remove    Stick Navigate";
    }else if(u.page==Fo3LevelUpSession::Page::Perks){
        u.eligible.clear();
        const auto& data=player.Definitions().pipboy;
        for(const auto& p:data.perks)
            if(player.CanSelectPerk(p.first,u.allocated))u.eligible.push_back(p.first);
        std::sort(u.eligible.begin(),u.eligible.end(),[&](uint32_t a,uint32_t b){
            const auto& x=data.perks.at(a).name;const auto& y=data.perks.at(b).name;
            return x==y?a<b:x<y;
        });
        for(uint32_t id:u.eligible) {
            const auto& p=data.perks.at(id);
            const auto acquired=player.Snapshot().pipboy.perks.find(id);
            panel.choices.push_back(p.name+
                (acquired==player.Snapshot().pipboy.perks.end()?"": 
                 " (RANK "+std::to_string(acquired->second+1)+")"));
        }
        panel.subtitle="CHOOSE 1 PERK";
        panel.footer="A Select Perk    B Back    Stick Navigate";
    }else if(u.page==Fo3LevelUpSession::Page::Tag){
        panel.subtitle="TAG! CHOOSE AN ADDITIONAL SKILL";
        for(unsigned i=0;i<14;++i)if(i!=12)
            panel.choices.push_back(std::string(Fo3LevelUpSkillNames[i])+
                (player.IsPlayerTagSkill(32+i)?" (TAGGED)":"  "+std::to_string(player.LevelSkillValue(i,u.allocated[i]))));
        panel.footer="A Select    B Back    Stick Navigate";
    }else {
        const auto& special=player.Snapshot().special;
        panel.subtitle="INTENSE TRAINING: CHOOSE 1 SPECIAL POINT";
        for(size_t i=0;i<special.size();++i)
            panel.choices.push_back(std::string(Fo3LevelUpSpecialNames[i])+
                " "+std::to_string(special[i])+
                (special[i]>=10?" (MAX)":""));
        panel.footer="A Select    B Back    Stick Navigate";
    }
    u.cursor.Target(uint32_t(u.page)+101,uint32_t(panel.choices.size()));
    panel.selected=u.cursor.selected;
    if((u.page==Fo3LevelUpSession::Page::Skills||u.page==Fo3LevelUpSession::Page::Tag)&&
       panel.selected<13) {
        const size_t slot=panel.selected<12?panel.selected:panel.selected+1;
        const auto& skill=player.Definitions().pipboy.skills[slot];
        panel.subtitle+="\n\n"+std::string(Fo3LevelUpSkillNames[slot])+
            " "+std::to_string(player.LevelSkillValue(slot,u.allocated[slot]))+
            "\n"+skill.description;
    }
    if(u.page==Fo3LevelUpSession::Page::Intense &&
       panel.selected<7){
        const auto& attribute=player.Definitions().pipboy.special[panel.selected];
        panel.subtitle+="\n\n"+std::string(Fo3LevelUpSpecialNames[panel.selected])+
            "\n"+attribute.description;
    }
    if(u.page==Fo3LevelUpSession::Page::Perks &&
       panel.selected<u.eligible.size()) {
        const auto& perk=player.Definitions().pipboy.perks.at(
            u.eligible[panel.selected]);
        panel.subtitle+="\n\n"+perk.name+"\n"+perk.description;
    }
    panel.revision=++u.serial;
}

std::string Fo3LevelUpSelectedIcon(){
    const auto& u=gLevelUp;
    if(!u.panel.visible||!u.owner)return {};
    if((u.page==Fo3LevelUpSession::Page::Skills||u.page==Fo3LevelUpSession::Page::Tag)&&
       u.panel.selected<13) {
        const size_t slot=u.panel.selected<12?
            u.panel.selected:u.panel.selected+1;
        return u.owner->Definitions().pipboy.skills[slot].icon;
    }
    if(u.page==Fo3LevelUpSession::Page::Intense &&
       u.panel.selected<7)
        return u.owner->Definitions().pipboy.special[u.panel.selected].icon;
    if(u.page!=Fo3LevelUpSession::Page::Perks||
       u.panel.selected>=u.eligible.size())return {};
    const auto it=u.owner->Definitions().pipboy.perks.find(
        u.eligible[u.panel.selected]);
    return it==u.owner->Definitions().pipboy.perks.end()?
        std::string{}:it->second.icon;
}

bool Fo3LevelUpCombatActive() {
    // Original level-up is deferred while any live actor is attacking the player.
    for(const auto& actor:gQ230NpcActors)
        if(actor.runtime.activity==fo3npc::Activity::Combat&&
           actor.runtime.combatTarget==fo3player::PlayerRef)return true;
    return false;
}

void UpdateFo3LevelUp(double now,float scroll,bool pressedA,bool pressedB,
                      bool focused) {
    auto& u=gLevelUp;
    gFo3LevelUpFocusFlag=&u.panel.visible;
    if(!u.preloadedSounds&&gPlayerSession&&gSceneReady) {
        u.preloadedSounds=true;
        for(const char* id:{"UIPopUpExperienceUp","UILevelUp",
                            "UILevelUpText","UIPerk","UIMenuOK",
                            "UIMenuPrevNext","UIMenuCancel","UIMenuFocus"})
            fo3audio::PreloadSound(id);
    }
    const bool a=pressedA&&!u.lastA,b=pressedB&&!u.lastB;
    u.lastA=pressedA;u.lastB=pressedB;
    if(!gPlayerSession||gPlayerSession->saveBlocked||
       IsFo3LoadingVisible()||!gSceneReady||!focused||
       Fo3LevelUpCombatActive()) {
        if(u.panel.visible)u.panel.visible=false;
        u.owner=nullptr;
        return;
    }
    auto& player=gPlayerSession->player;
    // Let the original XP popup/audio appear before opening the allocation
    // modal. A restored pending level has no new XP event and can open at once.
    if(u.observedPlayer!=&player){
        u.observedPlayer=&player;u.observedExperience=player.Snapshot().experience;
        u.experienceFeedbackUntil=0;
    }else if(u.observedExperience!=player.Snapshot().experience){
        u.observedExperience=player.Snapshot().experience;
        u.experienceFeedbackUntil=now+2.5;
    }
    if(!u.panel.visible) {
        if(now<u.experienceFeedbackUntil)return;
        if(!player.ExperienceProgress().ready||
           Fo3DialogueFocus()||Fo3ScriptMessageFocus()||Fo3PipboyFocus()||
           Fo3LockpickFocus()||Fo3TerminalFocus()||Fo3BarterFocus()||
           GetFo3LootPanel().reference||
           fo3notify::Notifications().Size())return;
        const int budget=player.LevelSkillBudget();
        if(budget<0)return;
        u.owner=&player;u.original=player.Snapshot().skills;
        u.allocated=u.original;u.points=u.remaining=budget;
        u.page=Fo3LevelUpSession::Page::Skills;u.selectedPerk=0;
        u.cursor={};u.lastA=pressedA;u.lastB=pressedB;
        Fo3LevelUpRefresh();
        fo3audio::NamedSound("UILevelUpText");
        return;
    }
    if(u.owner!=&player) {u.panel.visible=false;u.owner=nullptr;return;}
    const auto prev=u.cursor.selected;
    u.cursor.Scroll(scroll,now,u.panel.choices.size());
    if(prev!=u.cursor.selected) {
        Fo3LevelUpRefresh();
        fo3audio::NamedSound("UIMenuFocus");
    }
    const size_t selected=u.cursor.selected;
    if(u.page==Fo3LevelUpSession::Page::Skills){
        // 13 playable skills, then Reset and Continue.
        if(selected<13) {
            const size_t slot=selected<12?selected:selected+1;
            if(a&&u.remaining>0&&player.LevelSkillValue(slot,u.allocated[slot])<100){
                ++u.allocated[slot];--u.remaining;Fo3LevelUpRefresh();
                fo3audio::NamedSound("UIMenuPrevNext");
            } else if(b&&u.allocated[slot]>u.original[slot]){
                --u.allocated[slot];++u.remaining;Fo3LevelUpRefresh();
                fo3audio::NamedSound("UIMenuPrevNext");
            }
        }else if(a&&selected==13){
            u.allocated=u.original;u.remaining=u.points;
            Fo3LevelUpRefresh();fo3audio::NamedSound("UIMenuOK");
        }else if(a&&selected==14&&u.remaining==0){
            u.page=Fo3LevelUpSession::Page::Perks;
            Fo3LevelUpRefresh();fo3audio::NamedSound("UIMenuOK");
        }
        return;
    }
    if(u.page==Fo3LevelUpSession::Page::Perks) {
        if(b) {u.page=Fo3LevelUpSession::Page::Skills;
            Fo3LevelUpRefresh();fo3audio::NamedSound("UIMenuCancel");return;}
        if(!a||selected>=u.eligible.size())return;
        u.selectedPerk=u.eligible[selected];
        const auto special=player.Definitions().pipboy.formNames.find("intensetraining");
        if(special!=player.Definitions().pipboy.formNames.end()&&
           u.selectedPerk==special->second){
            u.page=Fo3LevelUpSession::Page::Intense;
            Fo3LevelUpRefresh();fo3audio::NamedSound("UIMenuOK");return;
        }
        const auto tag=player.Definitions().pipboy.formNames.find("tag");
        if(tag!=player.Definitions().pipboy.formNames.end()&&u.selectedPerk==tag->second){
            u.page=Fo3LevelUpSession::Page::Tag;u.cursor={};
            Fo3LevelUpRefresh();fo3audio::NamedSound("UIMenuOK");return;
        }
        if(player.CommitLevelUp(u.allocated,u.selectedPerk)){
            u.panel.visible=false;u.owner=nullptr;
            fo3audio::NamedSound("UIPerk");
        }
        return;
    }
    if(b){u.page=Fo3LevelUpSession::Page::Perks;
        Fo3LevelUpRefresh();fo3audio::NamedSound("UIMenuCancel");return;}
    const bool tag=u.page==Fo3LevelUpSession::Page::Tag;
    if(a&&selected<(tag?13u:7u)&&player.CommitLevelUp(
           u.allocated,u.selectedPerk,int(tag&&selected==12?13:selected))){
        u.panel.visible=false;u.owner=nullptr;
        fo3audio::NamedSound("UIPerk");
    }
}

// A developer stat/perk edit can change Educated/INT budgets or eligibility.
// Rebuild an uncommitted allocation from authoritative state on resume.
void ResetFo3LevelUpDraftAfterDebug() {
    gLevelUp.panel.visible=false;gLevelUp.owner=nullptr;
}
