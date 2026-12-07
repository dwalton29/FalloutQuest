#include "fo3-dialogue-conditions.h"
#include "fo3-dialogue-results.h"
#include "fo3-dialogue-selection.h"
#include <cmath>
#include <algorithm>
#include <cstring>
#include <cctype>
namespace fo3dialogue {
float GameDistance(const fo3pipdata::Location& a,float az,const fo3pipdata::Location& b,float bz){
  if(a.world!=b.world||(!a.world&&a.cell!=b.cell))return 1e9f;
  return std::hypot(a.x-b.x,a.y-b.y,az-bz);
}

static bool DistanceCondition(const fo3pipdata::Condition& c,const Context& ctx,float& value,std::string& error){
  uint32_t subject=0;
  switch(c.run){
    case 0: subject=ctx.speaker.proxy?ctx.speaker.proxy:ctx.speaker.reference;break;
    case 1: subject=ctx.target.proxy?ctx.target.proxy:ctx.target.reference;break;
    case 2: subject=c.reference;break;
    case 4:{
      const auto& targets=ctx.player->Definitions().pipboy.targets;
      auto owner=targets.find(ctx.speaker.proxy?ctx.speaker.proxy:ctx.speaker.reference);
      if(owner!=targets.end())subject=owner->second.linkedReference;
      break;
    }
    default:error="unsupported distance run-on context";return false;
  }
  // Live participants may already have moved since the last actor snapshot.
  auto locate=[&](uint32_t id,fo3pipdata::Location& where,float& z){
    if(!id)return false;
    for(const auto* actor:{&ctx.speaker,&ctx.target}){
      if(id!=(actor->proxy?actor->proxy:actor->reference)||(!actor->cell&&!actor->world))continue;
      where={actor->cell,actor->world,actor->x,actor->y,0};
      z=actor->z;
      return true;
    }
    return ctx.player->ScriptReferenceLocation(id,where,&z);
  };
  fo3pipdata::Location a,b;
  float az=0,bz=0;
  if(!locate(subject,a,az)||!locate(c.a,b,bz)){error="distance reference unavailable";return false;}
  value=GameDistance(a,az,b,bz);
  return true;
}
bool Compare(float a,float b,uint8_t flags) {
  if(!std::isfinite(a)||!std::isfinite(b))return false;
  switch(flags>>5){case 0:return a==b;case 1:return a!=b;case 2:return a>b;case 3:return a>=b;case 4:return a<b;case 5:return a<=b;default:return false;}
}
bool InteriorCell(const fo3player::Player& player,uint32_t cell,float& value,std::string& error){
  const auto& cells=player.Definitions().cellOwnership;
  const auto it=cells.find(cell);
  if(it==cells.end()){error="interior query cell unavailable";return false;}
  value=(it->second.flags&1)!=0;return true;
}
bool DeadCount(const fo3player::Player& player,uint32_t base,float& value,std::string& error){
  const auto& definitions=player.Definitions();
  if(!definitions.pipboy.dialogueActors.count(base)){error="GetDeadCount actor base unavailable";return false;}
  const auto actor=definitions.weapons.actors.find(base);
  if(actor==definitions.weapons.actors.end()||(actor->second.flags&8)){error="GetDeadCount respawning/unknown actor unsupported";return false;}
  value=0;
  for(const auto& placement:definitions.actorPlacements){
    if(placement.second.base!=base||(placement.second.flags&0x20))continue;
    bool dead=false;
    if(!player.ActorDeathState(placement.first,dead)){error="GetDeadCount actor death state unavailable";return false;}
    if(dead)++value;
  }
  return true;
}
uint64_t VariableKey(const fo3pipdata::Definitions& d,uint32_t owner,uint32_t index,bool quest,CommandFormCapture* capture) {
  uint32_t script=0,base=0;
  if(quest){auto q=d.quests.find(owner);if(q!=d.quests.end())script=q->second.script;}
  else {auto ref=d.referenceScripts.find(owner);if(ref!=d.referenceScripts.end()){
    base=ref->second.second;
    auto a=d.dialogueActors.find(ref->second.second);if(a!=d.dialogueActors.end())script=a->second.script;
  }}
  if(!script){const auto object=d.objectReferenceScripts.find(owner);if(object!=d.objectReferenceScripts.end()){script=object->second.first;base=object->second.second;}}
  auto s=d.scripts.find(script);
  if(s==d.scripts.end())return 0;
  const auto slot=s->second.variables.find(index);if(slot==s->second.variables.end())return 0;
  if(capture&&!capture->AddIndexedVariable(owner,script,index,base,quest,slot->second))return 0;
  return (uint64_t(owner)<<32)|index;
}
uint64_t VariableKey(const fo3pipdata::Definitions& d,const std::string& name,CommandFormCapture* capture,bool* integer) {
  auto key=name;for(auto& c:key)c=char(std::tolower((unsigned char)c));
  auto dot=key.find('.');if(dot==std::string::npos)return 0;
  auto owner=d.formNames.find(key.substr(0,dot));if(owner==d.formNames.end())return 0;
  uint32_t script=0,base=0;
  auto q=d.quests.find(owner->second);if(q!=d.quests.end())script=q->second.script;
  else {auto ref=d.referenceScripts.find(owner->second);if(ref!=d.referenceScripts.end()){
    base=ref->second.second;
    auto a=d.dialogueActors.find(ref->second.second);if(a!=d.dialogueActors.end())script=a->second.script;
  }}
  if(!script){const auto object=d.objectReferenceScripts.find(owner->second);if(object!=d.objectReferenceScripts.end()){script=object->second.first;base=object->second.second;}}
  auto s=d.scripts.find(script);if(s==d.scripts.end())return 0;
  for(auto& v:s->second.variables){auto n=v.second;for(auto& c:n)c=char(std::tolower((unsigned char)c));if(n==key.substr(dot+1)){
    if(integer)fo3script::DeclaredLocalIndex(d,script,n,false,integer);
    if(capture&&!capture->AddVariable(owner->second,script,v.first,base,q!=d.quests.end(),key,dot))return 0;
    return(uint64_t(owner->second)<<32)|v.first;
  }}
  return 0;
}
static bool Value(const fo3pipdata::Condition& c,const Context& ctx,float& value,std::string& error) {
  if(!ctx.player){error="missing player";return false;}
  const auto& p=*ctx.player;const auto& d=p.Definitions().pipboy;const auto& state=p.Snapshot();
  if(c.function==1)return DistanceCondition(c,ctx,value,error);
  const bool cellQuery=c.function==32||c.function==67||c.function==230||c.function==300||c.function==310;
  ActorContext who=ctx.speaker;
  if(c.run==1)who=ctx.target;
  else if(c.run==2&&cellQuery)who={c.reference};
  else if(c.run==2){if(c.reference==0x14){who=ctx.target;who.reference=fo3player::PlayerRef;}else if(c.reference!=ctx.speaker.reference){
    if(c.function==35||c.function==278){
      auto ref=p.Definitions().references.find(c.reference);
      if(ref==p.Definitions().references.end()){error="condition reference unavailable";return false;}
      who.reference=c.reference;who.base=ref->second.base;
    }else {
      auto ref=d.targets.find(c.reference);
      if(ref==d.targets.end()||(c.function!=46&&c.function!=47&&c.function!=5&&c.function!=65&&c.function!=522&&c.function!=192&&c.function!=71&&c.function!=73&&c.function!=409&&c.function!=143&&c.function!=157&&c.function!=159&&c.function!=160&&c.function!=454&&c.function!=455)){error="reference context unavailable";return false;}
      who.reference=c.reference;who.base=ref->second.base;
    }
  }}
  else if(c.run==4){
    const auto source=d.targets.find(ctx.speaker.reference);
    if(source==d.targets.end()||!source->second.linkedReference){error="linked reference context unavailable";return false;}
    const auto linked=p.Definitions().references.find(source->second.linkedReference);
    if(linked==p.Definitions().references.end()||!linked->second.valid){error="linked reference unavailable";return false;}
    if(cellQuery)who={};
    who.reference=linked->first;who.base=linked->second.base;
  }
  else if(c.run!=0){error="unsupported run-on context";return false;}
  if(cellQuery){
    auto cellOf=[&](uint32_t ref){
      if(!ref)return 0u;
      if(const auto cell=p.ScriptReferenceCell(ref))return cell;
      for(const auto* actor:{&ctx.speaker,&ctx.target})
        if(ref==(actor->proxy?actor->proxy:actor->reference)&&actor->cell)return actor->cell;
      return 0u;
    };
    // GetInCellParam permits a null second operand in CTDA and falls back
    // to the run-on subject (the Bumble escort packages use this encoding).
    const auto ref=c.function==230&&c.b?c.b:(who.proxy?who.proxy:who.reference);
    const auto cell=ref?cellOf(ref):who.cell;
    if(c.function==310){
      if(!d.worlds.count(c.a)){error="worldspace query form unavailable";return false;}
      const auto world=d.cellWorlds.find(cell);
      if(world!=d.cellWorlds.end()){value=world->second==c.a;return true;}
      if(who.world){value=who.world==c.a;return true;}
      error="worldspace query location unavailable";return false;
    }
    if(!cell){error="condition reference cell unavailable";return false;}
    if(c.function==32){
      const auto other=cellOf(c.a);
      if(!other){error="GetInSameCell target cell unavailable";return false;}
      value=cell==other;return true;
    }
    if(c.function==300)return InteriorCell(p,cell,value,error);
    if(!d.cellWorlds.count(c.a)){error="condition comparison cell unavailable";return false;}
    value=fo3pipdata::InCell(d,cell,c.a);return true;
  }
  const bool pc=who.reference==0x14;
  const auto* def=(pc||!d.targets.count(who.reference))?fo3pipdata::ActorCategory(d,pc?7:who.base,(c.function==71||c.function==73)?4:1):p.ActorCategory(who.reference,(c.function==71||c.function==73)?4:1);
  auto quest=state.pipboy.quests.find(c.a);
  switch(c.function) {
  case 5:case 65:case 522: {auto lock=p.GetLock(who.reference);
    if(!lock.known||lock.leveled){error="lock state unavailable";return false;}
    value=c.function==5?float(lock.locked):c.function==65?float(lock.level):float(lock.broken);return true;}
  case 14:
    if(p.ActorValue(who.reference,c.a,value))return true;
    error="actor value unsupported";return false;
  case 35: {bool disabled=false;
    if(!p.ReferenceDisabled(who.reference,disabled,error))return false;
    value=disabled;return true;}
  case 107:case 237:case 242:
    if(!pc&&!p.Definitions().actorPlacements.count(who.reference)){error="actor state unavailable";return false;}
    value=c.function==107?p.ActorKnockedOut(who.reference):c.function==237?p.ActorGhost(who.reference):p.ActorUnconscious(who.reference);
    return true;
  case 278:
    if(p.ScriptIsOwner(who.reference,c.a?c.a:fo3player::PlayerBase,value))return true;
    error="ownership query reference or owner unavailable";return false;
  case 454:
    if(!pc&&!p.Definitions().actorPlacements.count(who.reference)){error="teammate actor unavailable";return false;}
    value=p.IsPlayerTeammate(who.reference);return true;
  case 455:value=float(state.playerTeammates.size());return true;
  case 84:return DeadCount(p,c.a,value,error);
  case 550:value=p.Definitions().goreDisabled;return true;
  case 354:value=p.Essential(who.reference);return true;
  case 46:{bool dead=false;if(!p.ActorDeathState(pc?fo3player::PlayerRef:who.reference,dead)){error="actor death state unavailable";return false;}value=dead;return true;}
  case 47:
    value=p.ScriptItemCount(who.reference,c.a);
    if(value<0){error="reference inventory state unavailable";return false;}
    return true;
  case 50:value=state.pipboy.talkedActors.count(who.reference);return true;
  case 53:case 79: {auto key=VariableKey(d,c.a,c.b,c.function==79);if(!key){error="script variable unavailable";return false;}
    auto v=state.pipboy.dialogueVariables.find(key);value=v==state.pipboy.dialogueVariables.end()?0:v->second;return true;}
  case 56:{auto q=d.quests.find(c.a);if(q==d.quests.end()){error="quest unavailable";return false;}value=quest==state.pipboy.quests.end()?(q->second.flags&1)!=0:quest->second.running;return true;}
  case 58:value=quest==state.pipboy.quests.end()?0:quest->second.stage;return d.quests.count(c.a)!=0;
  case 59:value=quest!=state.pipboy.quests.end()&&quest->second.stages.count(c.b);return d.quests.count(c.a)!=0;
  case 68:case 69:case 70:case 71:case 73:
    if(!def){error="actor identity unavailable";return false;}
    if(c.function==68)value=def->actorClass==c.a;
    if(c.function==69)value=(pc?p.PlayerRace():def->race)==c.a;
    if(c.function==70)value=uint32_t(pc?p.PlayerFemale():def->female)==c.a;
    if(c.function==71)value=p.ActorFactionRank(who.reference,c.a)>=0;
    if(c.function==73)value=p.ActorFactionRank(who.reference,c.a);
    return true;
  case 72:value=(pc?7:who.base)==c.a;return true;
  case 74:if(!p.GlobalValue(c.a,value)){error="global unavailable";return false;}return true;
  case 77:if(!std::isfinite(ctx.randomPercent)||ctx.randomPercent<0||ctx.randomPercent>99){error="random percent sample unavailable";return false;}value=ctx.randomPercent;return true;
  case 80:if(!pc){error="NPC effective level unavailable";return false;}value=state.level;return true;
  case 101:value=(pc?p.EquippedWeapon():p.ActorWeapon(who.reference))!=nullptr;return true;
  case 131:value=uint32_t(p.PlayerFemale())==c.a;return true;
  case 136:value=who.reference==c.a;return true;
  case 141:value=ctx.talking&&who.reference==ctx.speaker.reference;return true;
  case 409:
    if(!p.IsActorKiller(who.reference,c.a,value)){error="invalid death attribution actor";return false;}
    return true;
  case 143:
    if(!p.ScriptActorProcedure(who.reference,value)){error="actor AI procedure unavailable";return false;}
    return true;
  case 157:value=p.ScriptOpenState(who.reference);return true;
  case 159:case 160:{uint32_t ref=0;uint8_t marker=0,sitting=0;if(!p.ScriptFurniture(who.reference,ref,marker,sitting)){error="actor furniture observation unavailable";return false;}value=c.function==159?sitting:marker;return true;}
  case 161:if(!who.packageKnown){error="package not executing";return false;}value=who.package==c.a;return true;
  case 182:{
    if(!d.formNames.empty()&&!p.Definitions().items.count(c.a)){error="equipped item unavailable";return false;}
    bool equipped=false;
    if(!p.ScriptEquippedItem(pc?fo3player::PlayerRef:who.reference,c.a,equipped)){error="equipped inventory unavailable";return false;}
    value=equipped;
    return true;
  }
  case 255:{
    if(!who.packageKnown){error="service package unavailable";return false;}
    const auto package=d.packages.find(who.package);
    if(package==d.packages.end()){error="service package missing";return false;}
    value=(package->second.flags&1)!=0&&!who.combat;return true;
  }
  case 192:{bool ignored=false;if(!p.GetIgnoreCrime(who.reference,ignored)){error="crime-ignore actor unavailable";return false;}value=ignored;return true;}
  case 286:if(!pc){error="NPC sneak posture unavailable";return false;}value=p.IsSneaking();return true;
  case 289:value=who.combat;return true;
  case 546:if(!d.quests.count(c.a)){error="quest unavailable";return false;}value=quest!=state.pipboy.quests.end()&&quest->second.status!=fo3pipdata::Completion::Active;return true;
  // Quest is neither of the original console platforms. These gates also
  // occur on tutorial stage items, so rejecting them blocks the caller's INFO.
  case 309:case 523:value=0;return true;
  case 372:{auto list=d.formLists.find(c.a);if(list==d.formLists.end()){error="form list unavailable";return false;}value=std::find(list->second.begin(),list->second.end(),pc?7:who.base)!=list->second.end();return true;}
  case 449:{
    if(!pc||!d.perks.count(c.a)){error="perk state unavailable";return false;}
    const auto rank=state.pipboy.perks.find(c.a);
    value=rank!=state.pipboy.perks.end()&&rank->second>0;
    return true;
  }
  case 427:{auto voice=p.ActorVoice(who.reference);if(!voice)voice=fo3pipdata::ActorVoice(d,who.base);if(!voice){error="voice type unavailable";return false;}value=voice==c.a;return true;}
  default:error="unsupported function "+std::to_string(c.function);return false;
  }
}
bool Conditions(const std::vector<fo3pipdata::Condition>& list,const Context& ctx,std::string& error) {
  error.clear();bool group=false;
  for(const auto& c:list) {
    float value=0,comparison=c.value;
    if((c.flags&0x1a)||!Value(c,ctx,value,error)){if(error.empty())error="unsupported CTDA flags";return false;}
    if(c.flags&4){uint32_t id;std::memcpy(&id,&c.value,4);if(!ctx.player->GlobalValue(id,comparison)){error="comparison global unavailable";return false;}}
    group=group||Compare(value,comparison,c.flags);
    if(!(c.flags&1)){if(!group)return false;group=false;}
  }
  // The record boundary closes the final OR group. Original MSObjectives
  // has valid items with every condition marked OR, including the last one.
  if(!list.empty()&&(list.back().flags&1))return group;
  return true;
}
}
