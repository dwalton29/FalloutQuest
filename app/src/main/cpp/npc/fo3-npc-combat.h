#pragma once
#include "fo3-npc-state.h"
#include "player/fo3-player-state.h"
namespace fo3npc {
struct AiData {
  uint8_t aggression=0,confidence=0,energy=0,responsibility=0,assistance=0;
  int32_t radius=0;bool radiusEnabled=false,valid=false;
};
inline AiData AI(const fo3pipdata::Definitions& d,uint32_t base,const std::function<uint32_t(uint32_t)>& select={}){
  AiData out;const auto* a=fo3pipdata::ActorCategory(d,base,8,select);
  if(!a||a->aiData.size()!=20)return out;
  const auto& b=a->aiData;
  out.aggression=b[0];out.confidence=b[1];out.energy=b[2];out.responsibility=b[3];out.assistance=b[14];out.radiusEnabled=b[15]&1;
  uint32_t r=0;for(int i=0;i<4;++i)r|=uint32_t(b[16+i])<<(i*8);out.radius=int32_t(r);
  out.valid=out.aggression<=3&&out.confidence<=4&&out.assistance<=2&&out.radius>=0;return out;
}
// Explicit FACT XNAM combat reactions; disposition alone is not hostility.
enum class Reaction { Neutral, Enemy, Ally, Friend };
inline Reaction FactionRelationship(const fo3player::Catalog& c,const std::unordered_map<uint32_t,int8_t>* x,const std::unordered_map<uint32_t,int8_t>* y,const std::unordered_map<uint64_t,uint8_t>* overrides){
  if(!x||!y)return Reaction::Neutral;
  Reaction result=Reaction::Neutral;
  for(const auto& from:*x)if(from.second>=0)for(const auto& to:*y)if(to.second>=0){
    uint8_t relation=from.first==to.first?2:0;
    const auto f=c.weapons.relations.find(from.first);
    if(f!=c.weapons.relations.end()){const auto r=f->second.find(to.first);if(r!=f->second.end())relation=r->second;}
    if(overrides&&!overrides->empty()){const auto r=overrides->find((uint64_t(from.first)<<32)|to.first);if(r!=overrides->end())relation=r->second;}
    if(relation==1)return Reaction::Enemy;
    if(relation==2)result=Reaction::Ally;
    if(relation==3&&result==Reaction::Neutral)result=Reaction::Friend;
  }
  return result;
}
inline Reaction Relationship(const fo3player::Catalog& c,uint32_t a,uint32_t b,const std::function<uint32_t(uint32_t)>& selectA={},const std::function<uint32_t(uint32_t)>& selectB={},const std::unordered_map<uint64_t,uint8_t>* overrides=nullptr){
  const auto* x=fo3pipdata::ActorCategory(c.pipboy,a,4,selectA);
  const auto* y=fo3pipdata::ActorCategory(c.pipboy,b,4,selectB);
  return FactionRelationship(c,x?&x->factions:nullptr,y?&y->factions:nullptr,overrides);
}
// Live references consume the same saved memberships as conditions and ownership.
// No per-pair map copy or base-record mutation on the combat thread.
inline Reaction Relationship(const fo3player::Player& player,uint32_t a,uint32_t b){
  if(player.IsPlayerTeammate(a))a=fo3player::PlayerRef;
  if(player.IsPlayerTeammate(b))b=fo3player::PlayerRef;
  if(a==fo3player::PlayerRef&&a==b)return Reaction::Ally;
  return FactionRelationship(player.Definitions(),player.ActorFactions(a),player.ActorFactions(b),&player.Snapshot().factionRelations);
}
inline bool Friendly(Reaction relation){return relation==Reaction::Ally||relation==Reaction::Friend;}
inline bool Acquires(const AiData& a,Reaction reaction){
  return a.valid&&(a.aggression==3||(a.aggression>=1&&reaction==Reaction::Enemy)||
    (a.aggression==2&&reaction==Reaction::Neutral));
}
inline bool Assists(const AiData& a,Reaction reaction){
  return a.valid&&((a.assistance>=1&&reaction==Reaction::Ally)||(a.assistance==2&&reaction==Reaction::Friend));
}
// xEdit FO3 PKDT general bit 22: defensive actors do not initiate combat.
inline bool Defensive(const fo3pipdata::PackageDefinition* package){return package&&(package->flags&(1u<<22));}
// A received hit should not erase a committed attack or restart a reload.
inline bool MayPlayHitReaction(const RuntimeState& s){
  return s.activity!=Activity::Combat||(!s.pendingAttack&&s.reloadUntil<=0);
}
// Small impacts keep their damage and threat response without stopping the
// actor. Strong hits have a recovery window beyond their visible flinch.
inline bool StrongHitCanStagger(const RuntimeState& state,float healthLost,double now){
  return std::isfinite(healthLost)&&healthLost>=.15f&&now>=state.nextStagger&&
         MayPlayHitReaction(state);
}
inline float CombatSetting(const fo3player::Catalog& c,const char* key,float fallback=0){
  const auto it=c.npcCombatSettings.find(key);return it==c.npcCombatSettings.end()?fallback:it->second;
}
// Quest morale bridge: source confidence determines the source threshold;
// comparing remaining health to it is an explicit approximation, not the
// recovered Bethesda relative combat-strength algorithm.
inline bool ShouldFlee(const AiData& ai,const fo3player::Catalog& c,
                       float health,float maximum,bool armed,float strengthRatio=1.f){
  if(!ai.valid||health<=0)return false;
  if(ai.confidence==0)return true;
  if(ai.confidence==4)return false;
  if(!armed&&ai.confidence<=2)return true;
  const char* key=ai.confidence==1?"fConfidenceCautious":
                  ai.confidence==2?"fConfidenceAverage":"fConfidenceBrave";
  const float threshold=CombatSetting(c,key);
  return threshold>0&&maximum>0&&std::min(health/maximum,strengthRatio)<=threshold;
}
inline float CombatChoice(uint32_t reference,uint32_t serial,float minimum,float maximum){
  const uint32_t hash=reference*2654435761u^serial*2246822519u;
  return minimum+(std::max(minimum,maximum)-minimum)*float(hash%1000u)/999.f;
}
inline bool CombatChance(uint32_t reference,uint32_t serial,float percent){
  return percent>=100||(percent>0&&CombatChoice(reference,serial,0,100)<percent);
}
// Source context multipliers only. Fatigue/encumbrance/skill formulas remain
// undecoded; no guessed formula is substituted for them.
inline float DodgeChance(const fo3weapon::Definitions::CombatStyle& style,bool underAttack){
  return std::clamp(float(style.dodgeChance)*(style.advancedValid?style.advanced[underAttack?4:5]:1.f),0.f,100.f);
}
inline float ForwardDodgeChance(const fo3weapon::Definitions::CombatStyle& style,bool underAttack,bool attacking){
  if(!style.advancedValid)return 50;
  const float forward=style.advanced[attacking?8:9],back=style.advanced[underAttack?6:7];
  return forward+back>0?forward/(forward+back)*100:0;
}
inline float MeleeAttackChance(const fo3weapon::Definitions::CombatStyle& style,bool underAttack,bool recoiling,bool unarmed){
  if(!(style.flags&1))return 100; // CSTD Choose Attack using % Chance.
  float chance=style.meleeAttackChance+(recoiling?style.recoilAttackBonus:0)+(unarmed?style.unarmedAttackBonus:0);
  if(style.advancedValid)chance*=style.advanced[underAttack?16:17];
  return std::clamp(chance,0.f,100.f);
}
// Timing derives from WEAP/CSTY; no catch-up volley after a long frame.
inline float ShotInterval(const fo3weapon::Definition& d,const fo3weapon::Definitions::CombatStyle* style){
  const float rate=d.Automatic()?d.rate:d.shotsPerSecond;
  float delay=d.delayMin;
  if(!d.Automatic()&&style&&style->valid)delay*=style->delayMin;
  return std::max(delay,rate>0?1.f/rate:0.f);
}
inline bool FireReady(RuntimeState& s,const fo3weapon::Definition& d,double now,const fo3weapon::Definitions::CombatStyle* style=nullptr){
  const auto interval=ShotInterval(d,style);
  if(s.activity!=Activity::Combat||!std::isfinite(now)||interval<=0||s.reloadUntil>0||now<s.nextAttack)return false;
  if(style&&style->valid&&style->fireMax>0){
    if(now<s.burstWaitUntil)return false;
    if(s.burstUntil>0&&now>=s.burstUntil){
      s.burstUntil=0;s.burstWaitUntil=now+CombatChoice(s.reference,s.fireSequence++,style->pauseMin,style->pauseMax);
      return false;
    }
    if(s.burstUntil<=0)s.burstUntil=now+std::max(.01f,CombatChoice(s.reference,s.fireSequence++,style->fireMin,style->fireMax));
  }
  float delay=d.delayMin;
  if(!d.Automatic()){
    delay=CombatChoice(s.reference,s.fireSequence++,d.delayMin,d.delayMax);
    if(style&&style->valid)delay*=CombatChoice(s.reference,s.fireSequence++,style->delayMin,style->delayMax);
  }
  s.nextAttack=now+std::max(interval,delay);return true;
}
}
