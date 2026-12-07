#include "fo3-player-state.h"
#include <algorithm>
#include <functional>
#include <limits>
#include <random>

namespace fo3player {
bool Player::CanLootContainer(uint32_t id) const {
  bool disabled=false;std::string error;
  if(!ReferenceDisabled(id,disabled,error)||disabled)return false;
  if(id!=0x14&&catalog_->pipboy.targets.count(id)&&
     catalog_->weapons.actors.count(catalog_->pipboy.targets.at(id).base))
    return ActorHealth(id)==0&&!Essential(id)&&catalog_->references.count(id)&&
      catalog_->actorInventories.count(catalog_->references.at(id).base);
  const auto r = catalog_->references.find(id);
  if (r == catalog_->references.end())
    return false;
  const auto c = catalog_->containers.find(r->second.base);
  return c != catalog_->containers.end() && c->second.valid &&
         (!c->second.script || scriptOpenedContainer_==id) &&
         CanOpenDoorImpl(PlayerRef,id,true); // Share lock/key access; container ownership is separate.
}
const std::vector<Stack> *Player::ContainerContents(uint32_t id) const {
  const auto c = state_.containers.find(id);
  return c == state_.containers.end() ? nullptr : &c->second;
}
bool Player::PrepareContainer(uint32_t id) {
  if (!CanLootContainer(id))
    return false;
  const bool actor=catalog_->actorInventories.count(catalog_->references.at(id).base)!=0;
  if(!PrepareInventory(id,actor))return false;
  if(actor){
    if(auto* saved=state_.actors.Edit(id)){saved->equippedWeapon=0;saved->weaponLocked=false;}
  }
  if(actor)for(auto& s:state_.containers.at(id)) {
    const auto& d=catalog_->items.at(s.formId).weapon;
    if(d.Firearm()&&!(d.flags2&2)&&s.loadedRounds){s.loadedRounds=0;++revision_;}
    if(s.equipped){s.equipped=false;++revision_;}
  }
  return true;
}
bool Player::PrepareActorInventory(uint32_t id) {
  const auto ref=catalog_->references.find(id);
  if(ref==catalog_->references.end()||!catalog_->actorInventories.count(ref->second.base))return false;
  if(catalog_->actorPlacements.count(id)&&!RealizeActor(id))return false;
  return PrepareInventory(id,true);
}
bool Player::PrepareInventory(uint32_t id,bool actor) {
  if (state_.containers.count(id))
    return true;
  if (state_.containers.size() >= 10000)
    return false;
  uint32_t base=catalog_->references.at(id).base;
  if(actor) {
    for(int depth=0;depth<16;++depth){const auto a=catalog_->weapons.actors.find(base);
      if(a==catalog_->weapons.actors.end()){base=ActorTemplate(id,base);if(!base)return false;continue;}
      if(!(a->second.templates&0x100))break;
      base=a->second.templateId;if(depth==15)return false;
    }
  }
  const auto found=(actor?catalog_->actorInventories:catalog_->containers).find(base);
  if(found==(actor?catalog_->actorInventories:catalog_->containers).end()||!found->second.valid)return false;
  const auto &c=found->second;
  std::vector<Stack> contents;uint64_t nextId=state_.nextStackId;
  const uint32_t seed=id ^ catalog_->lootFingerprint ^ catalog_->worldFingerprint ^ state_.level ^
      (state_.merchantVisits.count(id)?state_.merchantVisits.at(id).day:0);
  if(!ExpandLoot(c.entries,seed,contents,nextId))return false;
  size_t total=contents.size();for(const auto& existing:state_.containers)total+=existing.second.size();
  if(total>30000)return false;
  state_.containers.emplace(id, std::move(contents));
  state_.nextStackId = nextId;
  ++revision_;
  return true;
}
bool Player::ExpandLoot(const std::vector<LootEntry>& entries,uint32_t seed,
                        std::vector<Stack>& contents,uint64_t& nextId) const {
  // Runtime-owned RNG; outcomes persist once. Not Bethesda save/RNG parity.
  std::mt19937 random(seed);
  std::unordered_set<uint32_t> path;
  size_t work = 0;
  std::function<bool(uint32_t, int32_t, float, uint32_t, uint32_t, unsigned)> expand;
  expand = [&](uint32_t form, int32_t count, float condition, uint32_t owner,uint32_t parameter,
               unsigned depth) {
    if (++work > 10000 || depth > 32 || count <= 0)
      return false;
    if(owner&&!catalog_->factionFlags.count(owner)&&!catalog_->pipboy.dialogueActors.count(owner))return false;
    OwnershipData ownership;ownership.owner=owner;ownership.explicitOwner=owner!=0;
    if(owner){if(catalog_->factionFlags.count(owner))ownership.rank=static_cast<int32_t>(parameter);
      else ownership.global=parameter;}
    const auto item = catalog_->items.find(form);
    if (item != catalog_->items.end()) {
      if (item->second.maxCondition == 0 && condition != 1)
        return false;
      if (item->second.kind == ItemKind::Weapon) {
        if (static_cast<size_t>(count) > 10000 - contents.size() ||
            static_cast<uint64_t>(count) > UINT64_MAX - nextId)
          return false;
        for (int32_t i = 0; i < count; ++i)
          {contents.push_back({nextId++, form, 1, condition, false});contents.back().ownership=ownership;}
        return true;
      }
      for (auto &s : contents)
        if (s.formId == form && s.condition == condition && s.ownership.owner==owner &&
            s.ownership.rank==ownership.rank && s.ownership.global==ownership.global) {
          if (count > INT32_MAX - s.count)
            return false;
          s.count += count;
          return true;
        }
      if (contents.size() >= 10000 ||
          nextId == UINT64_MAX)
        return false;
      contents.push_back({nextId++, form, count, condition, false});
      contents.back().ownership=ownership;
      return true;
    }
    const auto found = catalog_->lootLists.find(form);
    if (found == catalog_->lootLists.end() || !found->second.valid ||
        path.count(form))
      return false;
    const auto &list = found->second;
    float chance = list.chanceNone;
    if (list.global) {
      const auto g = catalog_->globals.find(list.global);
      if (g == catalog_->globals.end() || g->second < 0 || g->second > 100)
        return false;
      chance = g->second;
    }
    // Use All supersedes level filtering and per-count recalculation.
    const int rolls = (list.flags & 2) && !(list.flags & 4) ? count : 1;
    if (rolls > 10000)
      return false;
    path.insert(form);
    bool ok = true;
    for (int roll = 0; roll < rolls && ok; ++roll) {
      if (std::uniform_real_distribution<float>(0, 100)(random) < chance)
        continue;
      uint16_t highest = 0;
      for (const auto &e : list.entries)
        if (e.level <= state_.level)
          highest = std::max(highest, e.level);
      std::vector<const LootEntry *> eligible;
      for (const auto &e : list.entries) {
        if ((list.flags & 4) ||
            (e.level <= state_.level &&
             ((list.flags & 1)
                  ? (!catalog_->lootLevelDifference ||
                     highest - e.level <= catalog_->lootLevelDifference)
                  : e.level == highest)))
          eligible.push_back(&e);
      }
      if (eligible.empty())
        continue;
      auto child = [&](const LootEntry &e) {
        const int64_t amount = int64_t{e.count} * (rolls == 1 ? count : 1);
        if (amount <= 0 || amount > INT32_MAX)
          return false;
        return expand(e.form, static_cast<int32_t>(amount),
                      e.extra ? e.condition : condition,
                      e.extra && e.owner ? e.owner : owner,
                      e.extra && e.owner ? e.ownerParameter : parameter, depth + 1);
      };
      if (list.flags & 4) {
        for (const auto *e : eligible)
          if (!child(*e)) {
            ok = false;
            break;
          }
      } else
        ok = child(*eligible[std::uniform_int_distribution<size_t>(
            0, eligible.size() - 1)(random)]);
    }
    path.erase(form);
    return ok;
  };
  for(const auto& e:entries)
    if(!expand(e.form,e.count,e.condition,e.owner,e.ownerParameter,0))return false;
  return true;
}
bool Player::CanScriptActivateContainer(uint32_t id) const {
  const auto r=catalog_->references.find(id);if(r==catalog_->references.end())return false;
  const auto c=catalog_->containers.find(r->second.base);
  return c!=catalog_->containers.end()&&c->second.valid&&CanOpenDoorImpl(PlayerRef,id,true);
}
bool Player::OpenScriptContainer(uint32_t id) {
  if(!CanScriptActivateContainer(id)||!PrepareInventory(id,false))return false;
  if(GetLock(id).locked&&!UnlockByKey(id))return false;
  scriptOpenedContainer_=id;++scriptEffectRevision_;return true;
}
bool Player::AddScriptItem(uint32_t form,int32_t count,bool silent,float condition) {
  if(catalog_->items.count(form)){
    if((!silent&&pendingScriptItems_.size()>=128)||!Add(form,count,condition))return false;
    if(!silent){pendingScriptItems_.push_back({form,count});++scriptEffectRevision_;}return true;
  }
  std::vector<Stack> items;uint64_t nextId=state_.nextStackId;
  // Same original LVLI selection rules as containers. The committed outcome
  // persists; preview never consumes live RNG state (not Bethesda RNG parity).
  const uint32_t seed=form ^ catalog_->lootFingerprint ^ catalog_->worldFingerprint ^
      state_.level ^ uint32_t(state_.nextStackId);
  LootEntry entry;entry.form=form;entry.count=count;entry.condition=condition;
  if(!ExpandLoot({entry},seed,items,nextId)||(!silent&&(pendingScriptItems_.size()>128||items.size()>128-pendingScriptItems_.size())))return false;
  for(const auto& item:items){
    if(!Add(item.formId,item.count,item.condition))return false;
    if(!silent){pendingScriptItems_.push_back({item.formId,item.count});++scriptEffectRevision_;}
  }
  return true;
}
bool Player::CanTakeContainerStack(uint32_t id, uint64_t stack) const {
  if (!CanLootContainer(id))
    return false;
  const auto *contents = ContainerContents(id);
  if (!contents)
    return false;
  for (const auto &s : *contents)
    if (s.id == stack) {
      const auto &item = catalog_->items.at(s.formId);
      return item.playable && !item.script && !item.name.empty() && ContainerStackOwnership(id,stack).known;
    }
  return false;
}
bool Player::CanStoreContainerStack(uint32_t id,const Stack& s) const {
  auto it=catalog_->items.find(s.formId);
  return CanLootContainer(id)&&it!=catalog_->items.end()&&it->second.playable&&!it->second.script&&
      !it->second.cannotDrop&&!s.equipmentLocked&&!IsQuestObject(s.formId)&&!s.scriptInstance;
}
bool Player::TransferContainerItems(uint32_t id,bool depositing,const std::vector<uint64_t>& stacks,int32_t count){
  if(count<=0||!CanLootContainer(id)||!ContainerContents(id))return false;
  Player candidate(*this,ScriptCandidateTag{});
  auto& contents=candidate.state_.containers.at(id);
  auto& from=depositing?candidate.state_.inventory:contents;
  size_t total=0;for(const auto& c:candidate.state_.containers)total+=c.second.size();
  for(uint64_t key:stacks){
    auto it=std::find_if(from.begin(),from.end(),[&](const Stack& s){return s.id==key;});
    if(it==from.end())return false;
    int n=std::min(count,it->count);
    if(depositing){
      if(!candidate.CanStoreContainerStack(id,*it)||contents.size()>=10000||total>=30000)return false;
      Stack moved=*it;moved.count=n;moved.equipped=false;
      if(n<it->count){
        if(candidate.state_.nextStackId==UINT64_MAX)return false;
        moved.id=candidate.state_.nextStackId++;
      }
      if(!candidate.Remove(key,n))return false;
      contents.push_back(std::move(moved));++total;
    }else{
      if(n<it->count){
        if(it->scriptInstance||candidate.state_.nextStackId==UINT64_MAX)return false;
        Stack remainder=*it;remainder.id=candidate.state_.nextStackId++;remainder.count-=n;
        it->count=n;from.push_back(std::move(remainder));
      }
      if(!candidate.TakeContainerStack(id,key))return false;
    }
    count-=n;if(!count)break;
  }
  if(count)return false;
  SwapScriptPayload(candidate);
  containerInteraction_=candidate.containerInteraction_;containerKarmaCommitted_=candidate.containerKarmaCommitted_;
  ++revision_;++scriptEffectRevision_;return true;
}
bool Player::TakeAllContainerItems(uint32_t reference) {
  const auto* contents = ContainerContents(reference);
  if (!contents || !CanLootContainer(reference)) return false;
  Player candidate(*this, ScriptCandidateTag{});
  bool moved = false;
  for (const auto& stack : *contents) {
    if (!CanTakeContainerStack(reference, stack.id)) continue;
    if (!candidate.TakeContainerStack(reference, stack.id)) return false;
    moved = true;
  }
  if (!moved) return false;
  SwapScriptPayload(candidate);
  containerInteraction_ = candidate.containerInteraction_;
  containerKarmaCommitted_ = candidate.containerKarmaCommitted_;
  ++revision_;
  ++scriptEffectRevision_;
  return true;
}
bool Player::TakeContainerStack(uint32_t id, uint64_t stack) {
  if (!CanTakeContainerStack(id, stack))
    return false;
  auto &contents = state_.containers.at(id);
  const auto s = std::find_if(contents.begin(), contents.end(),
                              [&](const Stack &s) { return s.id == stack; });
  const Stack transferred=*s;
  const auto ownership=ContainerStackOwnership(id,stack);
  BeginContainerInteraction(id);
  if (catalog_->items.at(s->formId).kind == ItemKind::Weapon || s->scriptInstance) {
    if (state_.inventory.size() >= 10000 || s->count != 1)
      return false;
    auto actor=state_.actors.find(id);
    if(actor!=state_.actors.end()&&actor->second.equippedWeapon==stack){
      auto* saved=state_.actors.Edit(id);saved->equippedWeapon=0;saved->weaponLocked=false;
    }
    state_.inventory.push_back(*s);
    state_.inventory.back().equipped=false;
    state_.inventory.back().ownership={};
    contents.erase(s);
    ++revision_;
    CommitTheft(id,transferred.formId,transferred.count,id,ownership);
    return true;
  }
  if (!Add(s->formId, s->count, s->condition))
    return false;
  contents.erase(s);
  CommitTheft(id,transferred.formId,transferred.count,id,ownership);
  return true;
}
} // namespace fo3player
#include "fo3-barter-state.inc"
#include "fo3-repair-state.inc"

namespace fo3player {
bool Player::ScriptAddItem(uint32_t receiver,uint32_t form,int32_t count,bool silent,float condition){
  if(count<0||!std::isfinite(condition)||condition<0||condition>1)return false;
  if(receiver==PlayerRef){
    if(!count)return catalog_->items.count(form)||catalog_->lootLists.count(form);
    return AddScriptItem(form,count,silent,condition);
  }
  const auto ref=catalog_->references.find(receiver);
  if(ref==catalog_->references.end())return false;
  if(!count)return catalog_->items.count(form)||catalog_->lootLists.count(form);
  const bool actor=catalog_->actorInventories.count(ref->second.base)!=0;
  if(!PrepareInventory(receiver,actor))return false;
  std::vector<Stack> added;uint64_t next=state_.nextStackId;
  LootEntry entry;entry.form=form;entry.count=count;entry.condition=condition;
  if(!ExpandLoot({entry},receiver^form^uint32_t(next)^catalog_->lootFingerprint,added,next))return false;
  size_t total=added.size();for(const auto& inventory:state_.containers)total+=inventory.second.size();
  if(total>30000)return false;
  auto& contents=state_.containers.at(receiver);
  contents.insert(contents.end(),added.begin(),added.end());state_.nextStackId=next;++revision_;return true;
}
} // namespace fo3player
