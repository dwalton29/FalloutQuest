// Optional integration test. Supply the user's original Fallout3.esm as argv[1].
#include "player/fo3-player-state.h"
#include <cassert>
#include <iostream>
#include <cmath>
#include <cstdio>
#include <unistd.h>
using namespace fo3player;
int main(int argc,char** argv){
  if(argc!=2)return 2;
  auto c=std::make_shared<Catalog>();std::string error;
  if(!LoadCatalog(argv[1],*c,error)){std::cerr<<error<<"\n";return 1;}
  const auto& data=c->pipboy;
  auto form=[&](const char* name){return data.formNames.at(name);};
  unsigned choices=0,ranks=0;
  const auto original=c->initial;
  for(const auto& [id,perk]:data.perks){
    if(!perk.playable||perk.hidden)continue;
    ++choices;
    c->initial=original;
    c->initial.inCharGen=false;
    c->initial.level=perk.minLevel-1;
    c->initial.special.fill(8);
    c->initial.skills.fill(82);
    c->initial.playerSex=0;
    for(const auto& condition:perk.prerequisites)
      if(condition.function==70)c->initial.playerSex=uint8_t(condition.a);
    Session session(c);auto& p=session.player;
    for(unsigned rank=1;rank<=perk.ranks;++rank){
      assert(p.DebugReachNextLevel());
      auto skills=p.Snapshot().skills;
      int points=p.LevelSkillBudget();
      for(unsigned i=0;i<14&&points>0;++i)if(i!=12){
        const int n=std::min(points,100-p.LevelSkillValue(i,skills[i]));
        skills[i]+=n;points-=n;
      }
      assert(points==0);
      int option=-1;
      if(id==form("intensetraining"))option=int(rank-1)/2;
      if(id==form("tag"))option=13;
      if(option!=-1)assert(!p.CommitLevelUp(skills,id));
      if(!p.CommitLevelUp(skills,id,option)){
        std::cerr<<"Failed level-up for "<<perk.name<<" rank "<<rank<<" supported="<<p.LevelUpPerkSupported(id)
                 <<" eligible="<<p.CanSelectPerk(id,skills)<<"\n";return 1;
      }
      assert(p.Snapshot().pipboy.perks.at(id)==rank);
      if(id==form("tag"))assert(p.IsPlayerTagSkill(45));
      if(id==form("hereandnow"))assert(p.ExperienceProgress().pendingLevels==1);
      if(id==form("explorer"))assert(!p.Snapshot().pipboy.revealed.empty()&&p.Snapshot().pipboy.discovered==original.pipboy.discovered);
      if(id==form("scrounger"))assert(p.Snapshot().pipboy.mutableGlobals.at(form("scroungerodds"))==25);
      if(id==form("fortunefinder"))assert(p.Snapshot().pipboy.mutableGlobals.at(form("fortunefinderodds"))==90);
      if(id==form("gunnut"))assert(p.PerkModifier(41)==rank*5&&p.PerkModifier(39)==rank*5);
      if(id==form("ironfist"))assert(p.PerkModifier(56)==rank*5);
      if(id==form("actionboy")||id==form("actiongirl"))assert(p.PerkModifier(12)==25);
      if(id==form("lifegiver"))assert(p.PerkModifier(16)==30);
      if(id==form("strongback"))assert(p.PerkModifier(13)==50);
      if(id==form("toughness"))assert(p.DamageResistance(PlayerRef)==10);
      if(id==form("nightperson")){
        assert(p.DebugSetTime(12,0)&&p.PerkModifier(6)==0);
        assert(p.DebugSetTime(23,0)&&p.PerkModifier(6)==2);
      }
      if(id==form("nerdrage")){
        assert(p.PerkModifier(18)==0&&p.DamageHealth(p.MaxHealth()*.85f)&&p.PerkModifier(18)==50);
      }
      if(id==form("educated"))assert(p.LevelSkillBudget()==21);
      if(id==form("grimreapersprint"))assert(p.AidEntryPoint(35,0)==1000);
      if(id==form("gunslinger")||id==form("commando")||id==form("sniper")){
        const auto& gun=c->items.at(form(id==form("gunslinger")?"weap10mmpistol":"weapassaultrifle")).weapon;
        assert(p.VatsPerkChance(60,gun,1,0)==75);
        assert(p.VatsPerkChance(0,gun,1,0)==0);
      }
      if(id==form("demolitionexpert")||id==form("pyromaniac")){
        auto base=form(id==form("pyromaniac")?"weapflamer":"weapgrenadefrag");
        const float expected=id==form("pyromaniac")?150.f:100.f+20.f*rank;
        assert(std::abs(p.CombatPerkValue(0,100,c->items.at(base).weapon,base)-expected)<.01f);
      }
      ++ranks;
    }
    assert(!p.CanSelectPerk(id,p.Snapshot().skills));
  }
  assert(choices==61);
  c->initial=original;
  Session first(c),second(c);
  auto& p=first.player;auto& q=second.player;
  // The original ALCH contains mutually exclusive 30/36 HP effects.
  std::vector<Player::AidEffect> aid;
  assert(p.AidEffects(form("stimpak"),aid)&&aid.size()==1);
  const float base=aid.front().magnitude;
  assert(p.GrantPerk(form("fastmetabolism"),1)&&p.AidEffects(form("stimpak"),aid)&&aid.size()==1);
  assert(std::abs(aid.front().magnitude-1.2f*base)<.001f);
  assert(p.GrantPerk(form("leadbelly"),1));
  bool drank=false;
  for(const auto& [id,ref]:c->references)if(ref.base==form("drinksink")){
    assert(p.DamageHealth(30));
    const float before=p.Health();float resist=0;
    assert(p.ActorValue(PlayerRef,20,resist)&&p.DrinkWater(id));
    assert(p.Health()==before+24&&std::abs(p.Snapshot().pipboy.radiation-3*(1-resist/100))<.001f);
    drank=true;break;
  }
  assert(drank);
  const auto stranger=c->actorInventories.find(form("stranger"));
  assert(stranger!=c->actorInventories.end()&&p.PerkSetting("iVATSStrangerMaxHP",0)==150);
  assert(std::any_of(stranger->second.entries.begin(),stranger->second.entries.end(),[&](auto& e){
    return e.form==form("mysteriousstranger44magnum")&&c->items.at(e.form).weapon.Firearm();
  }));
  auto& gun=c->items.at(form("weap10mmpistol")).weapon;
  assert(p.GrantPerk(form("bettercriticals"),1)&&p.CriticalBonus(form("weap10mmpistol"),0,0)==1.5f*gun.criticalDamage);
  assert(p.GrantPerk(form("paralyzingpalm"),1)&&p.GrantPerk(form("roboticsexpert"),1)&&
         p.GrantPerk(form("entomologist"),1)&&p.GrantPerk(form("cannibal"),1));
  p.SetSneaking(true);
  uint32_t robot=0,insect=0,corpse=0;
  for(const auto& [id,placement]:c->actorPlacements){
    const auto* a=p.ActorCategory(id,1);
    if(!a)continue;
    if(!robot&&p.PerkAction(id)==Player::SneakAction::Deactivate)robot=id;
    if(!insect&&a->creature&&a->creatureType==2&&p.ActorHealth(id)>0)insect=id;
    if(!corpse&&p.PerkAction(id)==Player::SneakAction::Devour)corpse=id;
    if(robot&&insect&&corpse)break;
  }
  assert(robot&&insect&&corpse);
  assert(p.CombatPerkValue(0,100,gun,0,robot)==125&&p.CombatPerkValue(0,100,gun,0,insect)==150);
  assert(p.UsePerkAction(robot,Player::SneakAction::Deactivate)&&p.ActorUnconscious(robot));
  assert(p.UsePerkAction(corpse,Player::SneakAction::Devour)&&!p.UsePerkAction(corpse,Player::SneakAction::Devour));
  assert(!p.ParalyzingPalm(insect,.9f)&&p.ParalyzingPalm(insect,.1f));
  p.AdvanceActorRecovery(5);
  const auto path=std::string("/tmp/fq-perk-")+std::to_string(getpid())+".fqps";
  assert(p.GrantPerk(form("lifegiver"),1)&&p.GrantPerk(form("gunnut"),3));
  assert(p.GrantPerk(form("scrounger"),1)&&p.GrantPerk(form("explorer"),1));
  assert(p.Save(path,error)&&q.Restore(path,error));std::remove(path.c_str());
  assert(q.ActorUnconscious(insect)&&q.ActorUnconscious(robot)&&q.Snapshot().pipboy.devoured.count(corpse));
  q.AdvanceActorRecovery(25);
  assert(!q.ActorUnconscious(insect)&&q.ActorUnconscious(robot));
  assert(q.MaxHealth()==p.MaxHealth()&&q.EffectiveSkill(9)==p.EffectiveSkill(9));
  assert(q.Snapshot().pipboy.revealed==p.Snapshot().pipboy.revealed);
  assert(q.Snapshot().pipboy.mutableGlobals==p.Snapshot().pipboy.mutableGlobals);
  std::cout<<choices<<" original level-up perks, "<<ranks<<" ranks and save round trip passed\n";
}
