// Player-side actions shared by the wrist display, hotkeys and world interactions.
float Player::ArmourBonus(const Item& item,uint32_t av)const{
  if(item.kind!=ItemKind::Armour||!item.enchantment)return 0;
  auto& data=catalog_->pipboy;
  const auto enchant=data.enchantments.find(item.enchantment);
  if(enchant==data.enchantments.end())return 0;
  float value=0;
  for(const auto& effect:enchant->second.effects){
    if(effect.av!=av||effect.duration||effect.range||!effect.conditions.empty())continue;
    const auto magic=data.magic.find(effect.id);
    if(magic==data.magic.end()||magic->second.av!=av||magic->second.archetype!=fo3pipdata::MagicValue)continue;
    value+=(magic->second.flags&fo3pipdata::MagicDetrimental?-1.f:1.f)*effect.magnitude;
  }
  return value;
}

float Player::LegSpeed()const{
  const int legs=(state_.bodyDamage[4]>=100)+(state_.bodyDamage[5]>=100);
  if(!legs)return 1;
  return PerkSetting(legs==1?"fMoveOneCrippledLegSpeedMult":"fMoveTwoCrippledLegsSpeedMult",1);
}
float Player::ArmSpread()const{
  const float damage=(state_.bodyDamage[2]+state_.bodyDamage[3])*.005f;
  return damage>0?std::max(0.f,PerkSetting("fGunSpreadArmBase",0)+
         PerkSetting("fGunSpreadArmMult",0)*(1-damage)):0;
}
void Player::DamageLimb(unsigned region,float hpLost,float weaponMult){
  if(!region||region>6||!(hpLost>0&&weaponMult>0))return;
  const auto& defs=catalog_->weapons;
  const auto parts=defs.bodyParts.find(defs.humanoidBodyParts);
  if(parts==defs.bodyParts.end())return;
  for(auto& part:parts->second){
    if(!part.healthPercent||unsigned(fo3weapon::BoneRegion(part.target))!=region)continue;
    const float capacity=MaxHealth()*part.healthPercent/100.f;
    const float damage=hpLost*weaponMult*PerkSetting("fCombatPlayerLimbDamageMult",1);
    if(capacity>0)ChangeActorValueDamage(PlayerRef,24+region,AidEntryPoint(6,100*damage/capacity),false);
    return;
  }
}

bool Player::RestInBed(unsigned hours){
  if(!hours||hours>24||Health()<=0||!AdvanceGameHours(hours))return false;
  RestoreHealth(MaxHealth());
  for(unsigned i=25;i<=30;++i)ChangeActorValueDamage(PlayerRef,i,100,true);
  RestoreActionPoints(MaxActionPoints());return true;
}
bool Player::ReadPipNote(uint32_t id){
  if(!catalog_->pipboy.notes.count(id)||ItemCount(id)<=0||!state_.pipboy.readNotes.insert(id).second)return false;
  ++revision_;return true;
}
void Player::LearnStations(const std::vector<uint32_t>& stations){
  for(auto id:stations)if(catalog_->pipboy.transmitters.count(id)&&state_.pipboy.knownStations.insert(id).second)++revision_;
}
bool Player::BindHotkey(unsigned slot,uint32_t form){
  auto& keys=state_.pipboy.hotkeys;
  if(slot>=keys.size()||(form&&ItemCount(form)<=0))return false;
  if(keys[slot]==form)form=0;
  for(auto& key:keys)if(key==form)key=0;
  keys[slot]=form;++revision_;return true;
}
bool Player::TogglePipLight(){
  state_.pipboy.light=!state_.pipboy.light;++revision_;return true;
}

float Player::RepairResult(uint64_t target,uint64_t donor)const{
  const Stack *base=nullptr,*part=nullptr;
  for(const auto& s:state_.inventory){
    if(s.id==target)base=&s;
    if(s.id==donor)part=&s;
  }
  if(!base||!part||base->equipmentLocked||part->equipmentLocked||part->equipped||
     (base==part&&base->count<2)||part->loadedRounds||part->scriptInstance)return 0;
  const auto& item=catalog_->items.at(base->formId);
  const auto& supply=catalog_->items.at(part->formId);
  if(item.maxCondition<=0||!item.repairList||supply.kind!=item.kind||supply.cannotDrop||
     supply.script||IsQuestObject(part->formId)||supply.maxCondition<=0||
     (item.kind!=ItemKind::Armour&&item.kind!=ItemKind::Weapon))return 0;
  auto list=catalog_->pipboy.formLists.find(item.repairList);
  if(list==catalog_->pipboy.formLists.end()||
     std::find(list->second.begin(),list->second.end(),part->formId)==list->second.end())return 0;
  const float skill=EffectiveSkill(size_t(Skill::Repair))*.01f;
  const float minimum=PerkSetting("fRepairSkillBase",4);
  const float cap=std::clamp((minimum+(PerkSetting("fRepairSkillMax",10)-minimum)*skill)*.1f,0.f,1.f);
  const float better=std::max(base->condition,part->condition);
  const float worse=std::min(base->condition,part->condition);
  // Keep the stronger condition, then apply salvage and skill under the repair cap.
  const float next=std::min(cap,better+.05f+skill*.15f+worse*.5f);
  return next>better?next:0;
}
bool Player::CombineGear(uint64_t target,uint64_t donor){
  const float next=RepairResult(target,donor);
  if(!next)return false;
  auto& v=state_.inventory;
  auto find=[&](){return std::find_if(v.begin(),v.end(),[&](auto& s){return s.id==target;});};
  const auto original=*find();
  const bool split=original.count>(target==donor?2:1);
  if(split&&(v.size()>=10000||state_.nextStackId==UINT64_MAX))return false;
  if(!Remove(donor,1))return false;
  auto it=find();
  it->condition=next;
  if(split){
    Stack remainder=original;remainder.count=it->count-1;remainder.id=state_.nextStackId++;
    it->count=1;v.push_back(remainder);
  }
  ++state_.pipboy.itemsRepaired;++revision_;return true;
}

bool Player::DropPipItem(uint64_t id,int count,const fo3weapon::WorldPose& pose){
  if(!fo3weapon::ValidPose(pose)||state_.worldWeapons.size()>=10000||count<=0)return false;
  auto& v=state_.inventory;
  auto s=std::find_if(v.begin(),v.end(),[&](const auto& i){return i.id==id;});
  if(s==v.end()||count>s->count||s->equipmentLocked||s->scriptInstance||s->ownership.explicitOwner)return false;
  const auto& item=catalog_->items.at(s->formId);
  if(!item.playable||item.script||item.groundModel.empty()||item.cannotDrop||item.questItem||IsQuestObject(s->formId))return false;
  Stack instance=*s;
  if(count<s->count){
    if(state_.nextStackId==UINT64_MAX)return false;
    instance.id=state_.nextStackId++;
  }
  instance.count=count;instance.equipped=false;
  state_.worldWeapons.push_back({instance,pose});
  if(!(s->count-=count))v.erase(s);
  ++revision_;return true;
}
