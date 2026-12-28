// Included by fo3-pipboy-player.cpp. PERK ranks are zero-based in the
// record and one-based in the save. Only the current rank's effects apply.
namespace {
uint32_t PerkForm(const fo3pipdata::Definitions& data,const std::string& name){
  const auto it=data.formNames.find(name);
  return it==data.formNames.end()?0:it->second;
}
template<class Evaluate>
bool PerkConditions(const std::vector<fo3pipdata::Condition>& conditions,Evaluate eval){
  bool group=false;
  for(size_t i=0;i<conditions.size();++i){
    const auto& c=conditions[i];
    if((c.flags&0x1e)||c.run||c.reference)return false;
    float value=0;
    if(!eval(c,value))return false;
    group|=fo3levelup::Compare(value,c.value,c.flags);
    if(!(c.flags&1)||i+1==conditions.size()){
      if(!group)return false;
      group=false;
    }
  }
  return true;
}
bool NumericPerkEntry(const fo3pipdata::PerkEffect& e){
  return e.type==2&&!e.scripted&&e.parameterType==1&&e.parameters.size()==4&&
    e.function>=1&&e.function<=3&&std::isfinite(fo3esm::ReadF32(e.parameters.data()));
}
}
bool Player::HasPerk(const char* editor)const{
  const auto& owned=state_.pipboy.perks;
  if(owned.empty())return false;
  const auto it=owned.find(PerkForm(catalog_->pipboy,editor));
  return it!=owned.end()&&it->second;
}
float Player::PerkModifier(const State& state,uint32_t av,bool permanentOnly)const{
  const auto& data=catalog_->pipboy;
  float result=0;
  for(const auto& [id,rank]:state.pipboy.perks){
    const auto p=data.perks.find(id);
    if(p==data.perks.end())continue;
    for(const auto& entry:p->second.effects){
      if(entry.type!=1||entry.rank+1!=rank)continue;
      const auto s=data.effectSpells.find(entry.form);
      if(s==data.effectSpells.end())continue;
      for(const auto& effect:s->second.effects){
        if(effect.av!=av||effect.duration||(permanentOnly&&!effect.conditions.empty()))continue;
        const auto m=data.magic.find(effect.id);
        if(m==data.magic.end()||m->second.archetype!=fo3pipdata::MagicValue||
           !(m->second.flags&fo3pipdata::MagicRecover)||m->second.av!=av)continue;
        if(!PerkConditions(effect.conditions,[&](const auto& c,float& value){
          switch(c.function){
            case 74:if(!catalog_->hourGlobal||c.a!=catalog_->hourGlobal)return false;
                    value=state.gameHour;return true;
            case 14:if(c.a!=23)return false;value=state.karma;return true;
            case 300:if(!scriptPlayerPositionKnown_)return false;value=!scriptPlayerWorld_;return true;
            case 431:{
              // The low-health condition belongs to STR/DR effects. Never recurse for HP.
              if(av==16)return false;
              const auto& r=catalog_->rules;
              const float hp=state.baseHealth+(state.special[2]+r.healthEnduranceOffset)*r.healthEnduranceMult+
                (state.level-1)*r.healthLevelMult+AidModifier(state,16);
              if(hp<=0)return false;
              value=std::max(0.f,hp-state.healthDamage)/hp;return true;
            }
            case 109:{
              const auto* weapon=EquippedWeapon();
              const auto it=weapon?catalog_->items.find(weapon->formId):catalog_->items.end();
              value=(it==catalog_->items.end()?45u:it->second.weapon.skill)==c.a;return true;
            }
            default:return false;
          }
        }))continue;
        result+=(m->second.flags&fo3pipdata::MagicDetrimental?-1.f:1.f)*effect.magnitude;
      }
    }
  }
  return result;
}
int Player::LevelSkillValue(unsigned slot,int allocated)const{
  return std::clamp(allocated+int(PerkModifier(state_,32+slot,true)),0,100);
}
int Player::LevelSkillBudget()const{
  const int budget=fo3levelup::SkillBudget(state_.special,catalog_->levelSkillPointsBase,
      catalog_->levelSkillPointsInterval,state_.pipboy.perks,catalog_->pipboy.perks);
  int capacity=0;
  for(unsigned i=0;i<14;++i)if(fo3tags::Skill(i))capacity+=100-LevelSkillValue(i,state_.skills[i]);
  return std::min(budget,capacity);
}
bool Player::CanSelectPerk(uint32_t id,const fo3levelup::Skills& chosen)const{
  if(!LevelUpPerkSupported(id))return false;
  const auto& d=catalog_->pipboy;
  if(id==PerkForm(d,"intensetraining")&&*std::min_element(state_.special.begin(),state_.special.end())>=10)return false;
  if(id==PerkForm(d,"hereandnow")&&state_.level+ExperienceProgress().pendingLevels>=fo3experience::BaseGameLevelCap)return false;
  if(id==PerkForm(d,"tag")&&fo3tags::Count(fo3tags::Mask(state_.taggedSkills))>=4)return false;
  auto skills=chosen;
  for(unsigned i=0;i<14;++i)skills[i]=uint8_t(LevelSkillValue(i,skills[i]));
  return fo3levelup::PerkEligible(id,d.perks.at(id),state_.level+1,state_.special,skills,PlayerFemale(),state_.pipboy.perks);
}
bool Player::LevelUpPerkSupported(uint32_t id)const{
  const auto& data=catalog_->pipboy;
  const auto it=data.perks.find(id);
  if(it==data.perks.end())return false;
  const auto& p=it->second;
  if(id==catalog_->infiltrator||id==PerkForm(data,"computerwhiz")||id==PerkForm(data,"intensetraining"))return true;
  if(p.effects.empty())return id==PerkForm(data,"childatheart")||id==PerkForm(data,"fastmetabolism");
  for(const auto& e:p.effects){
    if(e.type==0){
      if(!e.form||e.form!=PerkForm(data,"generic")||!data.quests.count(e.form)||
         !data.quests.at(e.form).stages.count(e.stage))return false;
      if(e.stage!=10&&e.stage!=20&&e.stage!=30&&e.stage!=40&&e.stage!=50&&e.stage!=60&&e.stage!=70)return false;
    }else if(e.type==1){
      auto s=data.effectSpells.find(e.form);
      if(s==data.effectSpells.end()||s->second.effects.empty())return false;
      for(const auto& effect:s->second.effects){
        auto m=data.magic.find(effect.id);
        if(m==data.magic.end()||(m->second.archetype!=fo3pipdata::MagicValue&&
          effect.id!=PerkForm(data,"solarpoweredregen")))return false;
      }
    }else{
      if(e.entryPoint==21&&e.function==8&&e.parameterType==3&&e.parameters.size()==4&&
         catalog_->lootLists.count(fo3esm::ReadU32(e.parameters.data())))continue;
      if(e.entryPoint==27&&e.function==9&&!e.actionLabel.empty()&&
         (id==PerkForm(data,"cannibal")||id==PerkForm(data,"mistersandman")||id==PerkForm(data,"roboticsexpert")))continue;
      if(!NumericPerkEntry(e)||e.rank>=p.ranks)return false;
      switch(e.entryPoint){
        case 0:case 2:case 4:case 6:case 8:case 9:case 10:case 11:case 17:case 23:
        case 25:case 26:case 28:case 29:case 31:case 33:case 35:break;
        default:return false;
      }
      for(const auto& tab:e.conditions)for(const auto& c:tab.second)
        if((e.entryPoint!=0&&e.entryPoint!=2&&e.entryPoint!=8)||
            (c.function!=70&&c.function!=108&&c.function!=109&&c.function!=438&&
             c.function!=372&&c.function!=408&&c.function!=45))return false;
    }
  }
  return true;
}
// Apply the one-off results of the original Generic quest stages to the
// pending state. A cancelled allocation cannot leak a reward or spend a rank.
bool Player::PerkReward(State& next,uint32_t id,int choice)const{
  const auto& data=catalog_->pipboy;
  const auto rank=next.pipboy.perks.at(id);
  if(id==PerkForm(data,"intensetraining")){
    if(choice<0||choice>=7||next.special[choice]>=10)return false;
    ++next.special[choice];
    const auto adjusted=SkillsForSpecial(next.special);
    for(size_t i=0;i<14;++i)
      next.skills[i]=uint8_t(std::min(100,int(next.skills[i])+adjusted[i]-state_.skills[i]));
    return true;
  }
  if(choice!=-1&&id!=PerkForm(data,"tag"))return false;
  for(const auto& e:data.perks.at(id).effects){
    if(e.type!=0||e.rank+1!=rank||!e.form||e.form!=PerkForm(data,"generic"))continue;
    switch(e.stage){
      case 10:{
        const auto progress=fo3experience::Evaluate(next.level,next.experience,catalog_->xpBumpBase);
        const unsigned reached=next.level+progress.pendingLevels;
        if(reached>=progress.maxLevel)return false;
        next.experience=fo3experience::ThresholdForLevel(uint16_t(reached+1),catalog_->xpBumpBase);
        break;
      }
      case 20:case 30:{
        const auto a=PerkForm(data,"animalfriendfaction"),b=PerkForm(data,"playerfaction");
        if(!catalog_->factionFlags.count(a)||!catalog_->factionFlags.count(b))return false;
        next.factionRelations[(uint64_t(a)<<32)|b]=next.factionRelations[(uint64_t(b)<<32)|a]=e.stage==20?3:2;
        break;
      }
      case 40:{
        if(choice<0||!fo3tags::Skill(unsigned(choice))||IsPlayerTagSkill(32+choice))return false;
        auto tags=next.taggedSkills;
        auto empty=std::find(tags.begin(),tags.end(),255);
        if(empty==tags.end())return false;
        *empty=uint8_t(choice);
        fo3tags::Apply(next,tags,unsigned(std::lround(catalog_->rules.tagSkillBonus)));
        break;
      }
      case 50:
        for(const auto& m:data.markers)if(!(m.second.mapFlags&4)&&MapMarkerEnabled(m.first))
          next.pipboy.revealed.insert(m.first);
        break;
      case 60:case 70:{
        const auto q=data.quests.find(e.form);
        if(q==data.quests.end()||!q->second.stages.count(e.stage))return false;
        bool changed=false;
        for(const auto& item:q->second.stages.at(e.stage).items){
          std::istringstream lines(item.result.source);
          std::string line;
          while(std::getline(lines,line)){
            line=line.substr(0,line.find(';'));
            for(auto& ch:line)ch=char(std::tolower(static_cast<unsigned char>(ch)));
            std::istringstream words(line);std::string command,name,to;float value=0;
            if(!(words>>command))continue;
            if(command!="set"||!(words>>name>>to>>value)||to!="to"||!std::isfinite(value))return false;
            const auto form=PerkForm(data,name);
            if(!catalog_->globals.count(form))return false;
            next.pipboy.mutableGlobals[form]=value;changed=true;
          }
        }
        if(!changed)return false;
        break;
      }
      default:break;
    }
  }
  return true;
}

// The input damage already includes unconditioned effects (including chems)
// from WeaponDamage. Only the impact knows the victim and its resolved traits.
float Player::CombatPerkValue(uint8_t entry,float base,const fo3weapon::Definition& weapon,
                              uint32_t form,uint32_t target,int part)const{
  if(state_.pipboy.perks.empty())return base;
  const auto& data=catalog_->pipboy;
  const auto* traits=target?ActorCategory(target,1):nullptr;
  std::vector<std::pair<uint32_t,const fo3pipdata::PerkEffect*>> matches;
  for(const auto& [id,rank]:state_.pipboy.perks){
    const auto p=data.perks.find(id);
    if(p==data.perks.end())continue;
    for(const auto& e:p->second.effects){
      if(e.rank+1!=rank||e.entryPoint!=entry||!NumericPerkEntry(e)||
         (entry==0&&e.conditions.empty()))continue;
      bool applies=true;
      for(const auto& [tab,conditions]:e.conditions){
        if(!PerkConditions(conditions,[&](const auto& c,float& value){
          switch(c.function){
            case 70:if(tab!=2||!traits||traits->creature)return false;value=uint32_t(traits->female)==c.a;return true;
            case 438:if(tab!=2||!traits||!traits->creature)return false;value=traits->creatureType==c.a;return true;
            case 372:{
              const auto list=data.formLists.find(c.a);
              if(tab!=1||list==data.formLists.end())return false;
              value=std::find(list->second.begin(),list->second.end(),form)!=list->second.end();return true;
            }
            case 45:if(tab!=0||c.a!=PlayerRef||!target)return false;value=ScriptActorDetectedPlayer(target);return IsSneaking();
            case 109:if(tab!=1)return false;value=weapon.animation==0?c.a==45:weapon.skill==c.a;return true;
            case 108:if(tab!=0)return false;
              // CTDA GetWeaponAnimType groups both pistol animations.
              value=weapon.animation==3?4:weapon.animation==7?6:weapon.animation;return true;
            case 408:if(tab!=0||c.a!=5||part<0)return false;
              value=(c.b==25&&part==1)||(c.b==31&&part==2);return true;
            default:return false;
          }
        })){applies=false;break;}
      }
      if(applies)matches.emplace_back(id,&e);
    }
  }
  std::stable_sort(matches.begin(),matches.end(),[](const auto& a,const auto& b){
    return a.second->priority==b.second->priority?a.first<b.first:a.second->priority<b.second->priority;
  });
  for(auto& pair:matches){
    const auto& e=*pair.second;const float n=fo3esm::ReadF32(e.parameters.data());
    if(e.function==1)base=n;
    if(e.function==2)base+=n;
    if(e.function==3)base*=n;
  }
  return std::max(0.f,base);
}
float Player::CriticalBonus(uint32_t form,uint32_t target,float roll,bool vats)const{
  const auto item=catalog_->items.find(form);
  if(item==catalog_->items.end()||!std::isfinite(roll)||roll<0)return 0;
  const auto& w=item->second.weapon;
  const bool sneak=IsSneaking()&&!ScriptActorDetectedPlayer(target);
  const float chance=(EffectiveSpecial(6)+AidModifier(14))*w.criticalMult+(vats?15.f:0.f);
  if(!sneak&&roll>=chance)return 0;
  const float base=w.animation==0?ActorUnarmedDamage(PlayerRef):float(w.criticalDamage);
  return CombatPerkValue(2,base,w,form,target);
}
unsigned Player::VatsPerkChance(unsigned chance,const fo3weapon::Definition& weapon,int part,unsigned hits)const{
  if(!chance)return 0;
  float adjusted=CombatPerkValue(8,float(chance),weapon,0,0,part);
  if(hits&&HasPerk("concentratedfire"))adjusted+=5.f*hits;
  return unsigned(std::round(std::min(adjusted,std::clamp(catalog_->weapons.vats.maxChance,0.f,100.f))));
}

float Player::PerkSetting(const char* key,float fallback)const{
  const auto it=catalog_->barterSettings.find(key);
  return it!=catalog_->barterSettings.end()&&std::isfinite(it->second)?it->second:fallback;
}
bool Player::ParalyzingPalm(uint32_t reference,float roll){
  if(!HasPerk("paralyzingpalm")||EquippedWeapon()||!catalog_->actorPlacements.count(reference)||
     ActorHealth(reference)<=0||!std::isfinite(roll)||roll<0||roll>=PerkSetting("fVATSParalyzePalmChance",0))return false;
  state_.pipboy.paralysis[reference]=30;
  ++revision_;return true;
}
Player::SneakAction Player::PerkAction(uint32_t reference)const{
  if(!IsSneaking()||state_.pipboy.perks.empty()||!catalog_->actorPlacements.count(reference))return SneakAction::None;
  const auto* actor=ActorCategory(reference,1);
  if(!actor||catalog_->pipboy.childRaces.count(actor->race))return SneakAction::None;
  if(ActorHealth(reference)==0&&!actor->creature&&!ActorKnockedOut(reference)&&
     HasPerk("cannibal")&&!state_.pipboy.devoured.count(reference))return SneakAction::Devour;
  if(ActorHealth(reference)<=0||ActorUnconscious(reference)||ActorGhost(reference))return SneakAction::None;
  if(actor->creature&&actor->creatureType==6&&!ScriptActorDetectedPlayer(reference)&&HasPerk("roboticsexpert"))
    return SneakAction::Deactivate;
  if(!actor->creature&&HasPerk("mistersandman")&&!Essential(reference)&&
     ActorFactionRank(reference,PerkForm(catalog_->pipboy,"mistersandmanfaction"))<0){
    uint32_t furniture=0;uint8_t marker=0,sitting=0;
    // The resident furniture observer sends a bed reference with no sitting state.
    if(ScriptFurniture(reference,furniture,marker,sitting)&&furniture&&sitting==0)return SneakAction::Murder;
  }
  return SneakAction::None;
}
std::string Player::PerkActionName(SneakAction action)const{
  const auto& data=catalog_->pipboy;
  const auto id=PerkForm(data,action==SneakAction::Devour?"cannibal":
                        action==SneakAction::Deactivate?"roboticsexpert":"mistersandman");
  const auto perk=data.perks.find(id);
  if(perk!=data.perks.end())for(const auto& e:perk->second.effects)
    if(e.type==2&&e.entryPoint==27)return e.actionLabel;
  return {};
}
bool Player::UsePerkAction(uint32_t reference,SneakAction action){
  if(action==SneakAction::None||PerkAction(reference)!=action)return false;
  switch(action){
    case SneakAction::Devour:
      state_.pipboy.devoured.insert(reference);
      RestoreHealth(25);ChangeActorValueDamage(PlayerRef,54,2,false);RewardKarma(-1);
      break;
    case SneakAction::Deactivate:
      if(!SetActorUnconscious(reference,true))return false;
      ++state_.pipboy.robotsDisabled;break;
    case SneakAction::Murder:
      if(!KillActor(reference,PlayerRef))return false;
      ++state_.pipboy.sandmanKills;RewardExperience(50);break;
    default:return false;
  }
  ++revision_;return true;
}
// Entry 21 is evaluated at death, never when reopening or scrolling a corpse.
void Player::PerkDeathLoot(uint32_t reference){
  if(!HasPerk("lawbringer")&&!HasPerk("contractkiller"))return;
  const auto* actor=ActorCategory(reference,1);
  if(!actor||actor->creature||catalog_->pipboy.childRaces.count(actor->race))return;
  const int alignment=actor->karma>=catalog_->karmaMajorThreshold?0:actor->karma<=-catalog_->karmaMajorThreshold?2:1;
  for(const auto& [id,rank]:state_.pipboy.perks){
    const auto p=catalog_->pipboy.perks.find(id);
    if(p==catalog_->pipboy.perks.end())continue;
    for(const auto& e:p->second.effects){
      if(e.type!=2||e.entryPoint!=21||e.rank+1!=rank||e.function!=8||e.parameterType!=3||
         e.parameters.size()!=4||e.conditions.size()!=1||!e.conditions.count(1))continue;
      if(!PerkConditions(e.conditions.at(1),[&](const auto& c,float& value){
        if(c.function==64){value=actor->creature;return true;}
        if(c.function!=474)return false;
        value=int(c.a)==alignment;return true;
      }))continue;
      const auto list=fo3esm::ReadU32(e.parameters.data());
      if(!catalog_->lootLists.count(list)||!PrepareActorInventory(reference))continue;
      auto contents=state_.containers.at(reference);auto next=state_.nextStackId;
      if(!ExpandLoot({LootEntry{list}},list^reference,contents,next))continue;
      state_.containers.at(reference)=std::move(contents);state_.nextStackId=next;++revision_;
    }
  }
}

bool Player::DrinkWater(uint32_t reference){
  const auto& data=catalog_->pipboy;
  const auto ref=catalog_->references.find(reference);
  if(ref==catalog_->references.end()||Health()<=0)return false;
  const auto source=data.waterSources.find(ref->second.base);
  if(source==data.waterSources.end())return false;
  const auto water=data.waterSpells.find(source->second);
  if(water==data.waterSpells.end())return false;
  const auto spell=data.effectSpells.find(water->second);
  if(spell==data.effectSpells.end())return false;
  float hp=0,rads=0;
  for(const auto& e:spell->second.effects){
    const auto m=data.magic.find(e.id);
    if(m==data.magic.end()||e.duration||e.area||e.range||!e.conditions.empty())return false;
    if(e.av==16&&!(m->second.flags&fo3pipdata::MagicDetrimental))hp+=e.magnitude;
    else if(e.av==54&&(m->second.flags&fo3pipdata::MagicDetrimental))rads+=e.magnitude;
    else return false;
  }
  if(hp==0&&rads==0)return false;
  if(hp>0)RestoreHealth(hp);
  float resist=0;
  if(rads>0&&ActorValue(PlayerRef,20,resist))
    ChangeActorValueDamage(PlayerRef,54,AidEntryPoint(26,rads)*(1-std::clamp(resist,0.f,100.f)/100.f),false);
  return true;
}
