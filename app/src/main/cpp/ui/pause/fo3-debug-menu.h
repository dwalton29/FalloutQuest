#pragma once
#include "ui/title/fo3-title-state.h"
#include "weapons/fo3-reload-policy.h"
#include "player/fo3-player-state.h"
#include "player/fo3-vr-height.h"
#include "scripting/fo3-script-quest-entry.h"
#include "dialogue/fo3-dialogue-panel.h"
#include <algorithm>
#include <cstdio>

namespace fo3debug {
inline std::string Hex(uint32_t id){char b[9];std::snprintf(b,sizeof b,"%08X",id);return b;}
inline std::string Time(float hour){char b[16];const int m=int(hour*60+.001f)%1440;std::snprintf(b,sizeof b,"%02d:%02d",m/60,m%60);return b;}
// Pure controller-driven menu model. The render thread owns admission and
// persistence; no highlighted row ever changes canonical player state.
class Menu {
public:
  enum class Page { Root,PassTime,Files,ConfirmFile,ConfirmQuit,Result,Settings,Debug,Time,XP,Categories,Items,Hex,Item,Points,Perks,Perk,Special,Quests,Quest };
  fo3dialogue::Panel panel;
  enum class Request { None,Save,Load,Quit,Wait,Rest };
  Request request=Request::None;
  // Keep file selection and its screenshot metadata intact during a prompt.
  fo3title::Model files, presentation;
  std::function<void(fo3title::Model::Action)> settingsAction;
  const fo3title::Model& View() const {
    return page==Page::Files || page==Page::Settings ? files : presentation;
  }
  void ApplySetting(fo3title::Model::Action a){
    if(a!=fo3title::Model::Action::None && settingsAction)settingsAction(a);
  }
  std::function<std::vector<fo3title::Save>()> listFiles;
  static constexpr size_t WaitIndex=FqDebugMenu?6:5;
  bool resting=false;
  int duration=1;
  bool canSave=true;
  Page page=Page::Root;
  void Browse(bool save){
    files.paused=true;files.saving=save;
    files.saves=listFiles?listFiles():fo3title::Saves(fo3title::SaveRoot);
    if(save){
      auto& rows=files.saves;
      rows.erase(std::remove_if(rows.begin(),rows.end(),[](const auto& row){return !row.manual;}),rows.end());
      rows.insert(rows.begin(),fo3title::Save{});
    }
    files.Go(fo3title::Model::Page::Load);
    if(files.saves.empty())Result("[NO SAVES FOUND]");
    else Go(Page::Files);
  }
  void Result(const std::string& text){Go(Page::Result);feedback=text;Refresh();}
  void ConfirmPrompt(Page next){Go(next);selected=1;Refresh();}
  size_t selected=0,itemPage=0,perkPage=0,questPage=0;
  static constexpr size_t PageSize=10;
  fo3player::Player* owner=nullptr;
  std::vector<uint32_t> items,perks,quests;
  std::function<bool(fo3player::Player&,uint32_t,std::string&)> startQuest;
  std::array<uint8_t,7> special{};
  int hour=0,minute=0,points=0,category=0;
  uint32_t form=0,hex=0;
  float condition=1;
  bool ownedOnly=false;
  // Local renderer diagnostic. Not player state and never saved to FQPS.
  uint8_t perfHudMode=0; // 0=Off, 1=FPS, 2=FPS/CPU/NPC
  uint64_t serial=30000000;
  std::string feedback;
  static constexpr const char* SpecialNames[7]={"Strength","Perception","Endurance","Charisma","Intelligence","Agility","Luck"};
  void Open(fo3player::Player& player){owner=&player;panel.visible=true;Go(Page::Root);}
  void Close(){panel.visible=false;owner=nullptr;request=Request::None;files.saves.clear();}
  void Go(Page p){
    page=p;selected=0;feedback.clear();
    if(p==Page::Settings){files.paused=true;files.saving=false;files.Go(fo3title::Model::Page::Settings);}
    Refresh();
  }
  void Reject(const char* message){feedback=message;Refresh();}
  void Feedback(bool ok,const char* success){feedback=ok?success:"Rejected: invalid, unsupported, resource limit or insufficient points";Refresh();}
  void Refresh(){
    if(!owner)return;
    panel.choices.clear();panel.title="DEBUG";panel.subtitle=feedback;

    const auto& player=*owner;const auto& state=player.Snapshot();
    auto add=[&](std::string s){panel.choices.push_back(std::move(s));};
    switch(page){
      case Page::Root:panel.title="";
        for(const char* key:{"sContinue","sSave","sLoad","sSettings","sQuit"}){
          const auto it=player.Definitions().strings.find(key);
          add(it==player.Definitions().strings.end()?std::string(key+1):it->second);
        }
        if(FqDebugMenu)add("Debug");
        add("Wait");add("Rest");
        break;
      case Page::PassTime:
        panel.title=resting?"Rest":"Wait";
        panel.subtitle="Current time "+Time(state.gameHour);
        add(std::to_string(duration)+(duration==1?" hour":" hours")+"  ("+Time(std::fmod(state.gameHour+duration,24.f))+")");
        add(resting?"Rest":"Wait");
        add("Cancel");
        break;
      case Page::Files:
        panel.title=files.saving?"Save":"Load";

        break;
      case Page::ConfirmFile:{
        const auto& slot=files.saves[files.selected];
        panel.title=files.saving?"Overwrite this game?":"Load this game?";
        panel.subtitle=(slot.manual?"#"+std::to_string(slot.displayNumber):std::string("AUTO"))+
            "  "+(slot.details.location[0]?std::string(slot.details.location):slot.label);
        if(!files.saving)panel.subtitle+="\nWARNING:  Any unsaved progress will be lost.";
        add("Yes");add("No");break;
      }
      case Page::ConfirmQuit:
        panel.title="Quit to the main menu?";
        panel.subtitle="WARNING:  Any unsaved progress will be lost.";
        add("Yes");add("No");break;
      case Page::Result:panel.title=feedback;panel.subtitle="";add("Back");break;
      case Page::Settings:break;
      case Page::Debug:
        for(const char* s:{"Set Time","Add XP / Level","Add Items","Perk Points","Chosen Perks","SPECIAL Allocations"}) {add(s);}
        add(std::string("Performance HUD: ")+(perfHudMode==0?"Off":perfHudMode==1?"FPS":"Detailed"));
        add("Unlock all map locations");
        add("Quest Starts");
        add(std::string("Manual reloading: ")+(fo3weapon::ManualReloadEnabled()?"On":"Off (B reloads)"));
        break;
      case Page::Quests:panel.title="QUEST STARTS - PAGE "+std::to_string(questPage+1);
        for(size_t i=questPage*PageSize;i<quests.size()&&i<(questPage+1)*PageSize;++i){const auto id=quests[i];const auto& q=player.Definitions().pipboy.quests.at(id);add(q.name+" ["+Hex(id)+"]");}
        add("Previous Page");add("Next Page");break;
      case Page::Quest:{
        panel.title="START QUEST";const auto& q=player.Definitions().pipboy.quests.at(form);
        uint16_t stage=0;std::string error;const bool available=fo3script::QuestEntryStage(player,form,stage,error);
        const auto current=state.pipboy.quests.find(form);
        const std::string status=current==state.pipboy.quests.end()?"No saved quest progress":"Current stage: "+std::to_string(current->second.stage)+(current->second.running?" (running)":" (stopped)");
        panel.subtitle=q.name+" ["+Hex(form)+"]\n"+q.editor+"\n"+status+"\n"+(!feedback.empty()?feedback:available?"":error);

        add(available?"Start original entry (stage "+std::to_string(stage)+")":"Entry unavailable");break;
      }
      case Page::Time:panel.title="SET TIME";
        panel.subtitle="Current Time: "+Time(state.gameHour)+"\nSelected Time: "+Time(float(hour)+float(minute)/60)+"\n"+feedback;
        add("Hour: "+std::to_string(hour));add("Minute: "+std::to_string(minute));add("Apply Time");break;
      case Page::XP:panel.title="ADD XP / LEVEL";
        panel.subtitle="XP: "+std::to_string(state.experience)+"    Level: "+std::to_string(state.level)+"\n"+feedback;
        for(const char* s:{"Add 100 XP","Add 500 XP","Add 1,000 XP","Reach Next Level"}) {add(s);}
        break;
      case Page::Categories:panel.title="ADD ITEMS";
        for(const char* s:{"Weapons","Armour","Ammunition","Aid","Miscellaneous","Other","Enter hexadecimal FormID"}) {add(s);}
        break;
      case Page::Items:panel.title="ITEMS - PAGE "+std::to_string(itemPage+1);
        for(size_t i=itemPage*PageSize;i<items.size()&&i<(itemPage+1)*PageSize;++i){const auto& item=player.Definitions().items.at(items[i]);add(item.name+" ["+Hex(items[i])+"]");}
        add("Previous Page");add("Next Page");break;
      case Page::Hex:panel.title="FORMID: "+Hex(hex);panel.subtitle="Select a digit, adjust left/right, then Lookup.\n"+feedback;
        for(int i=0;i<8;++i) {add("Digit "+std::to_string(i+1)+": "+Hex(hex).substr(size_t(i),1));}
        add("Lookup FormID");break;
      case Page::Item:{panel.title="ADD ITEM";const auto found=player.Definitions().items.find(form);
        if(found==player.Definitions().items.end())break;
        panel.subtitle=found->second.name+" ["+Hex(form)+"]\n"+feedback;
        add("Add 1");add("Add 10");add("Add 100");
        if(found->second.maxCondition>0) {add("Condition: "+std::to_string(int(condition*100+.5f))+"%");}
        break;}
      case Page::Points:panel.title="PERK POINTS";
        panel.subtitle="Extra debug selection budget; normal level-ups still grant their perk.\n"+feedback;
        add("Selected points: "+std::to_string(points));add("Apply Perk Points");break;
      case Page::Perks:panel.title="CHOSEN PERKS - PAGE "+std::to_string(perkPage+1);
        panel.subtitle="Points: "+std::to_string(state.debugPerkPoints)+"\n"+feedback;
        for(size_t i=perkPage*PageSize;i<perks.size()&&i<(perkPage+1)*PageSize;++i){const auto id=perks[i];const auto& p=player.Definitions().pipboy.perks.at(id);auto it=state.pipboy.perks.find(id);
          add(p.name+" ["+Hex(id)+"] Rank "+std::to_string(it==state.pipboy.perks.end()?0:it->second)+(player.LevelUpPerkSupported(id)?"":" (unsupported)"));}
        add("Previous Page");add("Next Page");add(ownedOnly?"Show All Perks":"Show Chosen Perks");break;
      case Page::Perk:{panel.title="EDIT PERK";const auto& p=player.Definitions().pipboy.perks.at(form);const auto it=state.pipboy.perks.find(form);
        panel.subtitle=p.name+" ["+Hex(form)+"]\nRank "+std::to_string(it==state.pipboy.perks.end()?0:it->second)+" / "+std::to_string(p.ranks)+"  Points "+std::to_string(state.debugPerkPoints)+"\n"+feedback;
        add("Add One Rank (uses 1 point)");add("Remove One Rank (refunds 1 point)");
        break;}
      case Page::Special:panel.title="SPECIAL ALLOCATIONS";
        panel.subtitle="Edit base SPECIAL (1-10). Existing skill allocations are retained.\n"+feedback;
        for(size_t i=0;i<special.size();++i) {add(std::string(SpecialNames[i])+": "+std::to_string(special[i]));}
        add("Apply SPECIAL");break;
    }
    selected=std::min(selected,panel.choices.empty()?size_t(0):panel.choices.size()-1);
    panel.selected=selected;panel.revision=++serial;
    if(page==Page::Files || page==Page::Settings)return;
    using Screen=fo3title::Model::Page;
    auto& view=presentation;
    view.paused=true;view.canSave=canSave;
    view.page=page==Page::Root?Screen::Main:
        page==Page::ConfirmFile||page==Page::ConfirmQuit?Screen::Prompt:
        page==Page::Result?Screen::Notice:Screen::Panel;
    view.selected=selected;view.choices=panel.choices;
    view.heading=panel.title;view.notice=page==Page::Result?feedback:panel.subtitle;
    view.revision=serial;
  }
  void Move(int direction){
    if(page==Page::Files||page==Page::Settings){files.Move(direction);return;}
    if(panel.choices.empty())return;
    selected=size_t((int(selected)+direction+int(panel.choices.size()))%int(panel.choices.size()));Refresh();}
  void Adjust(int direction){
    if(page==Page::Settings){ApplySetting(files.Adjust(direction));return;}
    if(page==Page::PassTime&&selected==0)duration=(duration-1+direction+24)%24+1;
    else if(page==Page::Time&&selected<2){int& v=selected?minute:hour;const int max=selected?60:24;v=(v+direction+max)%max;}
    else if(page==Page::Hex&&selected<8){const int shift=int(7-selected)*4;const auto digit=((hex>>shift)+direction)&15u;hex=(hex&~(15u<<shift))|(digit<<shift);}
    else if(page==Page::Points&&selected==0)points=std::clamp(points+direction,0,1000);
    else if(page==Page::Special&&selected<7)special[selected]=uint8_t(std::clamp(int(special[selected])+direction,1,10));
    else if(page==Page::Item&&selected==3)condition=float(std::clamp(int(condition*100+.5f)+direction*10,0,100))/100;
    Refresh();
  }
  void BuildItems(){items.clear();for(const auto& kv:owner->Definitions().items){const auto& item=kv.second;int c=5;
    switch(item.kind){case fo3player::ItemKind::Weapon:c=0;break;case fo3player::ItemKind::Armour:c=1;break;case fo3player::ItemKind::Ammo:c=2;break;case fo3player::ItemKind::Aid:case fo3player::ItemKind::Ingredient:c=3;break;case fo3player::ItemKind::Misc:c=4;break;default:break;}
    if(c==category&&!item.name.empty())items.push_back(kv.first);}
    std::sort(items.begin(),items.end(),[&](uint32_t a,uint32_t b){const auto& x=owner->Definitions().items.at(a).name;const auto& y=owner->Definitions().items.at(b).name;return x==y?a<b:x<y;});itemPage=0;}
  void BuildPerks(){perks.clear();for(const auto& kv:owner->Definitions().pipboy.perks)if((kv.second.playable&&!kv.second.hidden)||owner->Snapshot().pipboy.perks.count(kv.first))if(!ownedOnly||owner->Snapshot().pipboy.perks.count(kv.first))perks.push_back(kv.first);
    std::sort(perks.begin(),perks.end(),[&](uint32_t a,uint32_t b){const auto& x=owner->Definitions().pipboy.perks.at(a).name;const auto& y=owner->Definitions().pipboy.perks.at(b).name;return x==y?a<b:x<y;});perkPage=0;}
  void BuildQuests(){quests.clear();questPage=0;
    for(const auto& entry:owner->Definitions().pipboy.quests)if(!entry.second.name.empty()&&!entry.second.stages.empty())quests.push_back(entry.first);
    std::sort(quests.begin(),quests.end(),[&](uint32_t a,uint32_t b){const auto& x=owner->Definitions().pipboy.quests.at(a).name;const auto& y=owner->Definitions().pipboy.quests.at(b).name;return x==y?a<b:x<y;});
  }
  // Caller checks safe mutation admission on EVERY confirm, including resume.
  bool Confirm(){
    if(!owner)return false;
    auto& p=*owner;const auto index=selected;bool changed=false;
    switch(page){
      case Page::Root:
        if(index==0)Close();
        else if(index==1){if(canSave)Browse(true);else Result("You cannot save right now.");}
        else if(index==2)Browse(false);
        else if(index==3)Go(Page::Settings);
        else if(index==4)ConfirmPrompt(Page::ConfirmQuit);
        else if(FqDebugMenu && index==5)Go(Page::Debug);
        else if(index==WaitIndex||index==WaitIndex+1){duration=1;resting=index==WaitIndex+1;Go(Page::PassTime);}
        break;
      case Page::PassTime:
        if(index==0)Adjust(1);
        else if(index==1)request=resting?Request::Rest:Request::Wait;
        else Back();
        break;
      case Page::Files:
        if(files.selected>=files.saves.size())break;
        if(files.saving && !files.selected)request=Request::Save;
        else ConfirmPrompt(Page::ConfirmFile);
        break;
      case Page::ConfirmFile:
        if(index==0)request=files.saving?Request::Save:Request::Load;
        else Back();
        break;
      case Page::ConfirmQuit:if(index==0)request=Request::Quit;else Back();break;
      case Page::Result:Back();break;
      case Page::Settings:ApplySetting(files.Confirm());break;
      case Page::Debug:
        if(index==0){const int m=int(p.Snapshot().gameHour*60)%1440;hour=m/60;minute=m%60;Go(Page::Time);}
        else if(index==1)Go(Page::XP);else if(index==2)Go(Page::Categories);
        else if(index==3){points=p.Snapshot().debugPerkPoints;Go(Page::Points);}
        else if(index==4){BuildPerks();Go(Page::Perks);}
        else if(index==5){special=p.Snapshot().special;Go(Page::Special);}
        else if(index==7){const auto n=p.DebugUnlockLocations();changed=n!=0;feedback=std::to_string(n)+" locations unlocked";Refresh();}
        else if(index==8){BuildQuests();Go(Page::Quests);}
        else if(index==9){fqsettings::options.Adjust(fqsettings::ButtonReload,1);
          ApplySetting(fo3title::Model::Action::Preferences);
          Refresh();}
        else if(index==6){perfHudMode=uint8_t((perfHudMode+1u)%3u);Refresh();}
        break;
      case Page::Quests:{const auto begin=questPage*PageSize;const auto count=std::min(PageSize,quests.size()-std::min(begin,quests.size()));
        if(index<count){form=quests[begin+index];Go(Page::Quest);}else{if(index==count&&questPage)--questPage;else if(index==count+1&&(questPage+1)*PageSize<quests.size())++questPage;selected=0;Refresh();}break;}
      case Page::Quest:{std::string error;
        if(startQuest)changed=startQuest(p,form,error);
        else {auto plan=fo3script::PrepareQuestEntry(p,form,error);if(plan){if(plan->HasReferenceChanges())error="Quest entry requires resident world publication";else changed=p.CommitScriptTransaction(*plan);}}
        feedback=changed?"Original quest entry requested":error.empty()?"Quest entry rejected":error;Refresh();break;}
      case Page::Time:if(index==2){changed=p.DebugSetTime(hour,minute);Feedback(changed,"Time applied");}else Adjust(1);break;
      case Page::XP:{
        if(index==3&&p.ExperienceProgress().ready){Reject("Level-up already pending. Close pause to allocate it.");break;}
        if(index==3&&p.Snapshot().level>=p.ExperienceProgress().maxLevel){Reject("Current level cap reached");break;}
        const uint32_t awards[]={100,500,1000};changed=index<3?p.RewardExperience(awards[index]):p.DebugReachNextLevel();Feedback(changed,"XP awarded; close pause to allocate pending levels");break;}
      case Page::Categories:if(index==6)Go(Page::Hex);else{category=int(index);BuildItems();Go(Page::Items);}break;
      case Page::Items:{const auto start=itemPage*PageSize;const auto count=std::min(PageSize,items.size()-std::min(start,items.size()));
        if(index<count){form=items[start+index];condition=1;Go(Page::Item);}else{if(index==count&&itemPage)--itemPage;else if(index==count+1&&(itemPage+1)*PageSize<items.size())++itemPage;selected=0;Refresh();}break;}
      case Page::Hex:if(index<8)Adjust(1);else if(p.Definitions().items.count(hex)){form=hex;condition=1;Go(Page::Item);}else Reject("Unknown item FormID");break;
      case Page::Item:if(index<3){const int amounts[]={1,10,100};changed=p.Add(form,amounts[index],condition);Feedback(changed,"Item added to inventory");}else Adjust(1);break;
      case Page::Points:if(index==1){changed=p.DebugSetPerkPoints(points);Feedback(changed,"Perk points applied");}else Adjust(1);break;
      case Page::Perks:{const auto start=perkPage*PageSize;const auto count=std::min(PageSize,perks.size()-std::min(start,perks.size()));
        if(index<count){form=perks[start+index];Go(Page::Perk);}else{if(index==count&&perkPage)--perkPage;else if(index==count+1&&(perkPage+1)*PageSize<perks.size())++perkPage;else if(index==count+2){ownedOnly=!ownedOnly;BuildPerks();}selected=0;Refresh();}break;}
      case Page::Perk:{const auto it=p.Snapshot().pipboy.perks.find(form);const int rank=it==p.Snapshot().pipboy.perks.end()?0:it->second;changed=p.DebugSetPerkRank(form,rank+(index==0?1:-1));Feedback(changed,"Perk rank applied");
        if(!changed&&index==0){
          const auto intense=p.Definitions().pipboy.formNames.find("intensetraining");
          if(intense!=p.Definitions().pipboy.formNames.end()&&form==intense->second)Reject("Use normal level-up for Intense Training, or edit SPECIAL directly.");
          else if(p.Definitions().pipboy.formNames.count("tag")&&p.Definitions().pipboy.formNames.at("tag")==form)
            Reject("Use normal level-up for Tag! to choose a skill.");
          else if(index&&std::any_of(p.Definitions().pipboy.perks.at(form).effects.begin(),
              p.Definitions().pipboy.perks.at(form).effects.end(),[](const auto& effect){return effect.type==0;}))
            Reject("This perk has a permanent quest reward. Load a prior save to undo it.");
          else if(!p.LevelUpPerkSupported(form))Reject("This perk's effects are not implemented; rank was not granted.");
          else if(!p.Snapshot().debugPerkPoints)Reject("No perk points. Set a budget in Debug > Perk Points.");
          else Reject("Maximum original perk rank reached");
        }
        break;}
      case Page::Special:if(index==7){changed=p.SetPlayerAttributes(special,p.Snapshot().skills);Feedback(changed,"SPECIAL applied");}else Adjust(1);break;
    }return changed;
  }
  void Back(){switch(page){
    case Page::PassTime:Go(Page::Root);selected=WaitIndex+size_t(resting);Refresh();break;
    case Page::Files:case Page::Result:case Page::ConfirmQuit:{
      const auto index=page==Page::ConfirmQuit?4:files.saving?1:2;
      Go(Page::Root);selected=index;Refresh();break;}
    case Page::ConfirmFile:Go(Page::Files);break;
    case Page::Root:Close();break;case Page::Settings:
      if(files.page==fo3title::Model::Page::Settings){Go(Page::Root);selected=3;Refresh();}
      else files.Back();
      break;
    case Page::Debug:Go(Page::Root);break;case Page::Items:case Page::Hex:Go(Page::Categories);break;case Page::Quest:Go(Page::Quests);break;case Page::Quests:Go(Page::Debug);break;case Page::Item:Go(Page::Categories);break;case Page::Perk:Go(Page::Perks);break;default:Go(Page::Debug);break;}}
};
}
