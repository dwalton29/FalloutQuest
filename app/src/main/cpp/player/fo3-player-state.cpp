#include "fo3-player-state.h"
#include "fo3-new-game.h"
#include "fo3-actor-values.h"
#include "fo3-tag-skills.h"
#include "data/fo3-esm-reader.h"
#include "dialogue/fo3-dialogue-results.h"
#include "npc/fo3-package-schedule.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <limits>
#include <random>
#include <memory>
#include <unistd.h>
#include <unordered_set>
#include <zlib.h>

namespace fo3player {
namespace {
constexpr size_t MaxStacks = 10000;
constexpr size_t MaxSaveBytes = 4 * 1024 * 1024;
using Bytes = std::vector<uint8_t>;
struct CloseFile {
  void operator()(FILE *f) const { std::fclose(f); }
};
struct Sub {
  std::string type;
  const uint8_t *data;
  uint32_t size;
};
bool Subs(const Bytes &bytes, std::vector<Sub> &out) {
  size_t at = 0;
  uint32_t extended = 0;
  while (at < bytes.size()) {
    if (bytes.size() - at < 6)
      return false;
    const auto type = fo3esm::FourCC(bytes.data() + at);
    uint32_t n = fo3esm::ReadU16(bytes.data() + at + 4);
    at += 6;
    if (type == "XXXX") {
      if (extended || n != 4 || bytes.size() - at < 4)
        return false;
      extended = fo3esm::ReadU32(bytes.data() + at);
      if (!extended)
        return false;
      at += 4;
      continue;
    }
    if (extended) {
      n = extended;
      extended = 0;
    }
    if (n > bytes.size() - at)
      return false;
    out.push_back({type, bytes.data() + at, n});
    at += n;
  }
  return !extended;
}
int32_t I32(const uint8_t *p) {
  const auto u = fo3esm::ReadU32(p);
  int32_t result;
  std::memcpy(&result, &u, 4);
  return result;
}
void ReadOwnershipField(OwnershipData& data,const Sub& sub) {
  if(sub.type=="XOWN"){
    data.explicitOwner=true;
    if(sub.size==4)data.owner=fo3esm::ReadU32(sub.data);else data.valid=false;
  }else if(sub.type=="XRNK"){
    if(sub.size==4)data.rank=I32(sub.data);else data.valid=false;
  }else if(sub.type=="XGLB"){
    if(sub.size==4)data.global=fo3esm::ReadU32(sub.data);else data.valid=false;
  }
}
const Sub *Find(const std::vector<Sub> &subs, const char *type) {
  for (const auto &s : subs)
    if (s.type == type)
      return &s;
  return nullptr;
}
std::string Text(const std::vector<Sub> &subs, const char *type) {
  const auto *s = Find(subs, type);
  return s ? fo3esm::ZString(s->data, s->size) : std::string{};
}
bool Kind(const std::string &t, ItemKind &out) {
  static const std::pair<const char *, ItemKind> types[] = {
      {"WEAP", ItemKind::Weapon},     {"ARMO", ItemKind::Armour},
      {"AMMO", ItemKind::Ammo},       {"ALCH", ItemKind::Aid},
      {"INGR", ItemKind::Ingredient}, {"MISC", ItemKind::Misc},
      {"KEYM", ItemKind::Key},        {"BOOK", ItemKind::Book},
      {"NOTE", ItemKind::Note}};
  for (const auto &entry : types)
    if (t == entry.first) {
      out = entry.second;
      return true;
    }
  return false;
}
bool DecodeItem(uint32_t form, uint32_t flags, ItemKind kind,
                const std::vector<Sub> &subs, Item &item) {
  item.formId = form;
  item.recordFlags = flags;
  item.kind = kind;
  item.questItem = (flags & (1u << 10)) != 0;
  item.editorId = Text(subs, "EDID");
  if(const auto* et=Find(subs,"ETYP");et&&et->size==4)item.equipType=I32(et->data);
  item.name = Text(subs, "FULL");
  if(kind==ItemKind::Ammo)item.shortName=Text(subs,"ONAM");
  item.model = Text(subs, "MODL");
  item.femaleModel = Text(subs, "MOD3");
  item.groundModel=kind==ItemKind::Armour?Text(subs,"MOD2"):item.model;
  item.icon = Text(subs, "ICON");
  item.femaleIcon = Text(subs, "ICO2");
  for (const auto &pair :
       {std::pair<const char *, uint32_t *>{"SCRI", &item.script},
        {"REPL", &item.repairList}, {"EITM", &item.enchantment}}) {
    if (const auto *s = Find(subs, pair.first)) {
      if (s->size != 4)
        return false;
      *pair.second = fo3esm::ReadU32(s->data);
    }
  }
  const auto *d = Find(subs, "DATA");
  if (kind != ItemKind::Note && !d)
    return false;
  switch (kind) {
  case ItemKind::Weapon:
  case ItemKind::Armour:
    if (d->size < (kind == ItemKind::Weapon ? 15u : 12u))
      return false;
    item.value = I32(d->data);
    item.maxCondition = I32(d->data + 4);
    item.weight = fo3esm::ReadF32(d->data + 8);
    if (item.maxCondition < 0)
      return false;
    if (kind == ItemKind::Weapon) {
      const auto *dn = Find(subs, "DNAM");
      if (!dn || dn->size < 13)
        return false;
      item.playable = !(dn->data[12] & 0x80);
      item.cannotDrop = (dn->data[12] & 8) != 0;
    } else {
      const auto *bm = Find(subs, "BMDT");
      if (!bm || bm->size < 5)
        return false;
      item.bipedMask = fo3esm::ReadU32(bm->data);
      item.playable = !(bm->data[4] & 0x40);
      item.powerArmor = (bm->data[4]&0x20)!=0;
    }
    break;
  case ItemKind::Ammo:
    if (d->size < 13)
      return false;
    item.value = I32(d->data + 8);
    item.playable = !(d->data[4] & 2);
    // FO3 AMMO has no weight field (no New Vegas hardcore weight).
    break;
  case ItemKind::Aid:
  case ItemKind::Ingredient: {
    if (d->size != 4)
      return false;
    item.weight = fo3esm::ReadF32(d->data);
    const auto *en = Find(subs, "ENIT");
    if (!en || en->size < 8)
      return false;
    item.value = I32(en->data);
    item.ingestibleFlags=en->data[4];
    item.valueKnown = (en->data[4] & 1) != 0;
    // Auto-calculated effect values require the magic-effect runtime.
    break;
  }
  case ItemKind::Book:
    if (d->size != 10)
      return false;
    item.value = I32(d->data + 2);
    item.weight = fo3esm::ReadF32(d->data + 6);
    if(d->data[1]<14&&d->data[1]!=12)item.bookSkill=int8_t(d->data[1]);
    item.playable = !(d->data[0] & 2);
    break;
  case ItemKind::Misc:
  case ItemKind::Key:
    if (d->size != 8)
      return false;
    item.value = I32(d->data);
    item.weight = fo3esm::ReadF32(d->data + 4);
    break;
  case ItemKind::Note:
    break; // NOTE has neither authored weight nor value.
  }
  return std::isfinite(item.weight) && item.weight >= 0;
}
bool DecodeLoot(const std::vector<Sub> &subs, bool levelled,
                std::vector<LootEntry> &out) {
  bool extraAllowed = false;
  for (const auto &sub : subs) {
    if (sub.type == (levelled ? "LVLO" : "CNTO")) {
      LootEntry e;
      if (levelled) {
        if (sub.size != 8 && sub.size != 12)
          return false;
        e.level = fo3esm::ReadU16(sub.data);
        e.form = fo3esm::ReadU32(sub.data + 4);
        e.count = sub.size == 12 ? fo3esm::ReadU16(sub.data + 8) : 1;
      } else {
        if (sub.size != 8)
          return false;
        e.form = fo3esm::ReadU32(sub.data);
        e.count = I32(sub.data + 4);
      }
      if (!e.form || e.count <= 0 || out.size() >= 10000)
        return false;
      out.push_back(e);
      extraAllowed = true;
    } else if (sub.type == "COED") {
      if (!extraAllowed || sub.size != 12)
        return false;
      auto &e = out.back();
      e.owner = fo3esm::ReadU32(sub.data);
      e.extra = true;
      e.ownerParameter=fo3esm::ReadU32(sub.data + 4);
      e.condition = fo3esm::ReadF32(sub.data + 8);
      if (!std::isfinite(e.condition) || e.condition < 0 || e.condition > 1)
        return false;
      extraAllowed = false;
    } else
      extraAllowed = false;
  }
  return true;
}
void Put32(Bytes &b, uint32_t v) {
  for (unsigned i = 0; i < 4; ++i)
    b.push_back(static_cast<uint8_t>(v >> (8 * i)));
}
void Put64(Bytes &b, uint64_t v) {
  Put32(b, static_cast<uint32_t>(v));
  Put32(b, static_cast<uint32_t>(v >> 32));
}
void PutFloat(Bytes &b, float v) {
  uint32_t u;
  std::memcpy(&u, &v, 4);
  Put32(b, u);
}
uint64_t U64(const uint8_t *p) {
  return fo3esm::ReadU32(p) | (uint64_t{fo3esm::ReadU32(p + 4)} << 32);
}
uint32_t Crc(const Bytes &bytes) {
  return static_cast<uint32_t>(
      crc32(0, bytes.data(), static_cast<uInt>(bytes.size())));
}
bool Amount(float n) { return std::isfinite(n) && n > 0; }
bool Conflicts(const Item &a, const Item &b) {
  return (a.kind == ItemKind::Weapon && b.kind == ItemKind::Weapon &&
          a.weapon.HandGrenade() == b.weapon.HandGrenade()) ||
         (a.kind == ItemKind::Armour && b.kind == ItemKind::Armour &&
          (a.bipedMask & b.bipedMask));
}
bool CanEquip(const Item &item,bool scripted=false) {
  return (item.playable||scripted) &&
         (item.kind == ItemKind::Weapon ||
          (item.kind == ItemKind::Armour && item.bipedMask != 0));
}
} // namespace

static void FinalizePlayerCatalog(Catalog& catalog) {
  const auto perk=catalog.pipboy.formNames.find("infiltrator");
  if(perk!=catalog.pipboy.formNames.end())catalog.infiltrator=perk->second;
  // Rebuild even for copied/user-supplied Catalogs: stale indexes are not proof
  // of identity. Duplicate IDs anywhere in the catalogue remain ambiguous.
  catalog.dialogueInfos.clear();
  for(const auto& topic:catalog.pipboy.topics)for(size_t n=0;n<topic.second.size();++n){
    const auto& info=topic.second[n];
    auto inserted=catalog.dialogueInfos.emplace(info.id,std::make_pair(topic.first,n));
    if(!inserted.second||!info.id||!topic.first||info.topic!=topic.first)
      inserted.first->second={0,0};
  }
  // Read-only displays can keep their models resident while disabled.
  // Classify the authored activation body, independent of quest or FormID.
  catalog.messageActivatorBases.clear();
  for(const auto& entry:catalog.eventBaseScripts){
    if(!catalog.eventBaseNames.count(entry.first))continue;
    const auto program=catalog.eventPrograms.find(entry.second);
    if(program==catalog.eventPrograms.end()||!program->second.error.empty()||program->second.blocks.size()!=1)continue;
    const auto& event=program->second.blocks.front();
    if(event.event!="onactivate")continue;
    fo3pipdata::ResultScript script;script.source=event.body;
    std::vector<fo3dialogue::Command> commands;std::string error;
    if(!fo3dialogue::CompileResult(catalog.pipboy,script,commands,error))continue;
    using Command=fo3dialogue::CommandType;
    bool message=false,readOnly=true;
    for(const auto& command:commands){
      if(command.type==Command::ShowMessage)message=true;
      else if(command.type!=Command::If&&command.type!=Command::ElseIf&&command.type!=Command::Else&&
              command.type!=Command::EndIf&&command.type!=Command::Return){readOnly=false;break;}
    }
    if(message&&readOnly)catalog.messageActivatorBases.insert(entry.first);
  }
}

bool LoadCatalog(const std::string &path, Catalog &out, std::string &error,const TriggerModelLoader& loadTrigger) {
  error.clear();
  auto fail = [&](const char *why) {
    error = why;
    return false;
  };
  std::unique_ptr<FILE, CloseFile> file(std::fopen(path.c_str(), "rb"));
  if (!file)
    return fail("Fallout3.esm unavailable");
  const auto fileSize = fo3esm::FileSize(file.get());
  if (fileSize < 24)
    return fail("Truncated ESM");
  Catalog next;
  const auto slash=path.find_last_of('/');
  const auto ini=fo3newgame::FindInstallationIni(slash==std::string::npos?".":path.substr(0,slash));
  std::ifstream iniStream(ini);
  next.goreDisabled=fo3newgame::ReadGoreDisabled(iniStream);
  std::unordered_map<uint32_t,std::string> activatorModels;
  std::vector<uint64_t> groups;
  std::vector<uint32_t> groupCells,groupWorlds,groupTopics;
  std::unordered_map<std::string, float> settings;
  struct StartingItem {
    uint32_t form;
    int32_t count;
    float condition;
  };
  std::vector<StartingItem> starting;
  bool playerFound = false, tes4Found = false;
  uint32_t fingerprint = 0;
  uint64_t at = 0;
  while (at < static_cast<uint64_t>(fileSize)) {
    while (!groups.empty() && at == groups.back()) {
      groups.pop_back();
      groupCells.pop_back();groupWorlds.pop_back();groupTopics.pop_back();
    }
    const uint64_t boundary =
        groups.empty() ? static_cast<uint64_t>(fileSize) : groups.back();
    if (at > boundary || boundary - at < 24)
      return fail("Invalid ESM record boundary");
    if (ftello(file.get()) != static_cast<off_t>(at) &&
        fseeko(file.get(), static_cast<off_t>(at), SEEK_SET))
      return fail("ESM seek failed");
    uint8_t h[24];
    if (!fo3esm::ReadExact(file.get(), h, sizeof(h)))
      return fail("Truncated ESM header");
    const auto type = fo3esm::FourCC(h);
    const auto size = fo3esm::ReadU32(h + 4);
    if (type == "GRUP") {
      if (size < 24 || size > boundary - at)
        return fail("Invalid ESM group size");
      groups.push_back(at + size);
      const auto groupType = fo3esm::ReadU32(h + 12);
      const bool cellGroup =
          groupType == 6 || groupType == 8 || groupType == 9 || groupType == 10;
      groupCells.push_back(cellGroup
                               ? fo3esm::ReadU32(h + 8)
                               : (groupCells.empty() ? 0 : groupCells.back()));
      groupWorlds.push_back(groupType==1?fo3esm::ReadU32(h+8):(groupWorlds.empty()?0:groupWorlds.back()));
      groupTopics.push_back(groupType==7?fo3esm::ReadU32(h+8):(groupTopics.empty()?0:groupTopics.back()));
      at += 24;
      continue;
    }
    if (size > boundary - at - 24)
      return fail("Invalid ESM payload size");
    const auto flags = fo3esm::ReadU32(h + 8), form = fo3esm::ReadU32(h + 12);
    ItemKind kind{};
    const bool item = Kind(type, kind);
    const bool worldRecord = type == "REFR" || type == "DOOR" || type == "CELL";
    const bool lootRecord = type == "CONT" || type == "LVLI" || type == "GLOB";
    const bool extra = type=="FACT"||fo3pipdata::Relevant(type)||type=="ACHR"||type=="ACRE"||fo3weapon::Relevant(type);
    // Decode scripted base objects even if they have no other runtime data.
    // SCRI is on the base definition; the placed REFR/ACHR/ACRE supplies identity.
    const bool eventBase = type=="ACTI"||type=="CREA"||type=="FURN"||
        type=="MSTT"||type=="CONT"||type=="LIGH"||type=="FLOR"||
        type=="STAT"||type=="TERM"||type=="DOOR"||type=="IMAD"||type=="TACT";
    const bool selected = extra || eventBase || lootRecord || worldRecord || type == "TES4" ||
                          type == "GMST" || item ||
                          (type == "NPC_" && form == PlayerBase);
    if (at == 0 && type != "TES4")
      return fail("Missing TES4 file header");
    if (selected && !(flags & 0x20)) {
      Bytes payload;
      if (!fo3esm::ReadPayload(file.get(), {at + 24, size, flags, type},
                               payload))
        return fail("Cannot decode ESM record");
      std::vector<Sub> subs;
      if (!Subs(payload, subs))
        return fail("Malformed ESM subrecord");
      fo3pipdata::Decode(next.pipboy,type,form,flags,payload,groupCells.empty()?0:groupCells.back(),groupWorlds.empty()?0:groupWorlds.back(),groupTopics.empty()?0:groupTopics.back());
      fo3weapon::Decode(next.weapons,type,form,payload);
      if(type=="LIGH" && Text(subs,"EDID")=="PipboyLight640"){
        const auto raw=Find(subs,"DATA");
        if(raw&&raw->size>=12){
          const auto* b=raw->data;
          next.pipLight={b[8]/255.f,b[9]/255.f,b[10]/255.f,float(fo3esm::ReadU32(b+4))};
        }
      }
      if(type=="EXPL"){
        const auto raw=Find(subs,"DATA");
        if(raw&&raw->size>=36){
          const auto* b=raw->data;ExplosionDefinition e;
          e.model=Text(subs,"MODL");e.force=fo3esm::ReadF32(b);e.damage=fo3esm::ReadF32(b+4);
          e.radius=fo3esm::ReadF32(b+8);e.light=fo3esm::ReadU32(b+12);e.sound=fo3esm::ReadU32(b+16);
          e.flags=fo3esm::ReadU32(b+20);e.imageRadius=fo3esm::ReadF32(b+24);
          e.impactData=fo3esm::ReadU32(b+28);e.sound2=fo3esm::ReadU32(b+32);
          if(raw->size>=48){
            e.radiation=fo3esm::ReadF32(b+36);e.radiationTime=fo3esm::ReadF32(b+40);
            e.radiationRadius=fo3esm::ReadF32(b+44);
          }
          auto link=[&](const char* tag){const auto f=Find(subs,tag);return f&&f->size==4?fo3esm::ReadU32(f->data):0u;};
          e.imageModifier=link("MNAM");e.placedObject=link("INAM");e.enchantment=link("EITM");
          if(std::isfinite(e.radius)&&e.radius>=0&&std::isfinite(e.damage)&&e.damage>=0&&
             std::isfinite(e.force)&&std::isfinite(e.imageRadius)&&std::isfinite(e.radiation))
            next.explosions.emplace(form,std::move(e));
        }
      }
      if(const auto dest=Find(subs,"DEST");dest&&dest->size==8){
        DestructibleDefinition d;d.health=fo3esm::ReadU32(dest->data);
        for(const auto& field:subs){
          if(field.type=="DSTD"&&field.size==20){
            const auto* b=field.data;
            d.stages.push_back({b[0],b[1],b[2],b[3],fo3esm::ReadU32(b+4),
              fo3esm::ReadU32(b+8),fo3esm::ReadU32(b+12),fo3esm::ReadU32(b+16),{}});
          }else if(field.type=="DMDL"&&!d.stages.empty()){
            d.stages.back().model.assign(reinterpret_cast<const char*>(field.data),
              strnlen(reinterpret_cast<const char*>(field.data),field.size));
          }
        }
        if(d.health&&d.stages.size()==dest->data[4]&&!d.stages.empty())
          next.destructibles.emplace(form,std::move(d));
      }
      if(type=="CREA")next.deferredBases.insert(form);
      if(type=="NPC_"&&(flags&0x00080000u))next.authoredCorpseBases.insert(form);
      if(type=="ACTI")next.activatorBases.insert(form);
      if(type=="IMAD")next.imageModifiers.emplace(form,fo3script::DecodeImageModifier(payload));
      if(type=="REFR"||type=="ACHR"||type=="ACRE") {
        if(const auto* activation=Find(subs,"XAPD");activation&&activation->size==1&&(activation->data[0]&1))
          next.parentActivateOnly.insert(form);
        for(const auto& sub:subs)if(sub.type=="XAPR"&&sub.size==8){
          const uint32_t parent=fo3esm::ReadU32(sub.data);const float delay=fo3esm::ReadF32(sub.data+4);
          if(parent&&std::isfinite(delay)&&delay>=0)next.activationChildren[parent].push_back({form,delay});
        }
        if(Find(subs,"XEZN"))next.encounterZoneReferences.insert(form);
        // Keep the complete graph, including parents outside the resident cell.
        // Do not expand each of the hundreds of thousands of Reference objects.
        const auto* parent=Find(subs,"XESP");
        if(parent){EnableParent link;link.valid=parent->size==8;
          if(link.valid){link.reference=fo3esm::ReadU32(parent->data);link.flags=parent->data[4];
            link.valid=link.reference!=0&&(link.flags&~3u)==0;}
          next.enableParents.emplace(form,link);
        }
      }
      if(eventBase||type=="NPC_"||type=="WEAP"||type=="ARMO"||
         type=="BOOK"||type=="MISC"||type=="ALCH"||type=="KEYM"){
        if(const auto* script=Find(subs,"SCRI");script&&script->size==4){
          next.eventBaseScripts[form]=fo3esm::ReadU32(script->data);
          if(loadTrigger&&type=="ACTI")activatorModels.emplace(form,Text(subs,"MODL"));
        }
        if(type=="ACTI"||type=="TERM"||type=="FURN"||type=="DOOR")
          next.eventBaseNames[form]=Text(subs,"FULL");
      }
      if(type=="FACT") {
        const auto* data=Find(subs,"DATA");
        if(data&&data->size>=1&&data->size<=4){uint32_t bits=0;for(size_t i=0;i<data->size;++i)bits|=uint32_t(data->data[i])<<(8*i);next.factionFlags[form]=bits;}
      }
      if(type=="NPC_"||type=="CREA") {
        if(const auto* ai=Find(subs,"AIDT");ai&&ai->size==20)next.merchantServices[form]=fo3esm::ReadU32(ai->data+8);
        Container inventory;inventory.name=Text(subs,"FULL");
        inventory.valid=DecodeLoot(subs,false,inventory.entries);
        next.actorInventories[form]=std::move(inventory);
      }
      if(type=="ACHR"||type=="ACRE") {
        if(const auto* merchant=Find(subs,"XMRC")){
          next.merchantContainers[form]=merchant->size==4?fo3esm::ReadU32(merchant->data):0;
        }
        Reference ref;ref.flags=flags;ref.cell=groupCells.empty()?0:groupCells.back();
        const auto* base=Find(subs,"NAME");if(base&&base->size==4)ref.base=fo3esm::ReadU32(base->data);
        for(const auto& sub:subs)ReadOwnershipField(ref.ownership,sub);
        ref.owner=ref.ownership.owner;
        ref.valid=ref.base!=0;next.references[form]=ref;
        // Preserve the decoded authored placement before Pip-Boy's target
        // finalizer retains only quest/navigation references.
        const auto original=next.pipboy.targets.find(form);
        const auto* authoredPose=Find(subs,"DATA");
        if(ref.valid&&authoredPose&&authoredPose->size==24u&&
           original!=next.pipboy.targets.end())
          next.actorPlacements.emplace(form,original->second);
      }
      // Keep the v1 catalog identity stable so existing player saves migrate.
      if (lootRecord) {
        next.lootFingerprint =
            static_cast<uint32_t>(crc32(next.lootFingerprint, h, sizeof(h)));
        next.lootFingerprint =
            static_cast<uint32_t>(crc32(next.lootFingerprint, payload.data(),
                                        static_cast<uInt>(payload.size())));
      } else if (!worldRecord && !eventBase && (!extra || (type=="NPC_"&&form==PlayerBase))) {
        fingerprint = static_cast<uint32_t>(crc32(fingerprint, h, sizeof(h)));
        fingerprint = static_cast<uint32_t>(crc32(
            fingerprint, payload.data(), static_cast<uInt>(payload.size())));
      } else if (worldRecord) {
        next.worldFingerprint =
            static_cast<uint32_t>(crc32(next.worldFingerprint, h, sizeof(h)));
        next.worldFingerprint =
            static_cast<uint32_t>(crc32(next.worldFingerprint, payload.data(),
                                        static_cast<uInt>(payload.size())));
      }
      if (extra && !(type=="NPC_"&&form==PlayerBase)) {
        // Immutable Pip-Boy-only record; do not alter legacy fingerprints.
      } else if (type == "CONT") {
        Container c;
        c.name = Text(subs, "FULL");
        if (const auto *script = Find(subs, "SCRI")) {
          if (script->size != 4)
            c.valid = false;
          else
            c.script = fo3esm::ReadU32(script->data);
        }
        const auto *data = Find(subs, "DATA");
        if (!data || data->size != 5)
          c.valid = false;
        else
          c.respawns = (data->data[0] & 2) != 0;
        c.valid = DecodeLoot(subs, false, c.entries) && c.valid;
        next.containers[form] = std::move(c);
      } else if (type == "LVLI") {
        LootList list;
        const auto *chance = Find(subs, "LVLD"),
                   *listFlags = Find(subs, "LVLF");
        if (!chance || chance->size != 1 || !listFlags || listFlags->size != 1)
          list.valid = false;
        else {
          list.chanceNone = chance->data[0];
          list.flags = listFlags->data[0];
        }
        if (const auto *global = Find(subs, "LVLG")) {
          if (global->size != 4)
            list.valid = false;
          else
            list.global = fo3esm::ReadU32(global->data);
        }
        list.valid = DecodeLoot(subs, true, list.entries) && list.valid &&
                     list.chanceNone <= 100 && !(list.flags & ~7u);
        next.lootLists[form] = std::move(list);
      } else if (type == "GLOB") {
        const auto *value = Find(subs, "FLTV");
        if (value && value->size == 4 &&
            std::isfinite(fo3esm::ReadF32(value->data))) {
          const float globalValue = fo3esm::ReadF32(value->data);
          next.globals[form] = globalValue;
          const std::string editor = Text(subs, "EDID");
          // Original named engine globals, not guessed package schedules.
          if (editor == "TimeScale" && globalValue > 0.0f && globalValue <= 1000.0f) {
            next.gameTimeScale = globalValue;next.timeScaleGlobal=form;
          }
          if (editor == "GameHour" && globalValue >= 0.0f && globalValue < 24.0f) {
            next.initial.gameHour = globalValue;next.hourGlobal=form;
          }
          if (editor == "GameDaysPassed" && globalValue >= 0.0f &&
              globalValue < 1000000.0f)
            {next.initial.gameDaysPassed = static_cast<uint32_t>(globalValue);next.daysPassedGlobal=form;}
          if (editor == "GameYear" && globalValue>=1&&globalValue<=9999) {
            next.initial.gameYear = static_cast<uint32_t>(globalValue);next.yearGlobal=form;
          }
          if (editor == "GameMonth" && globalValue>=0&&globalValue<12) {
            next.initial.gameMonth = static_cast<uint32_t>(globalValue);next.monthGlobal=form;
          }
          if (editor == "GameDay" && globalValue>=1&&globalValue<=31) {
            next.initial.gameDay = static_cast<uint32_t>(globalValue);next.dayGlobal=form;
          }
        }
      } else if (type == "REFR") {
        Reference ref;
        ref.flags = flags;
        ref.cell = groupCells.empty() ? 0 : groupCells.back();
        const auto *base = Find(subs, "NAME");
        if (!base || base->size != 4)
          return fail("Invalid reference base");
        ref.base = fo3esm::ReadU32(base->data);
        for (const auto &sub : subs) {
          if (sub.type == "XTEL" && sub.size >= 28 && fo3esm::ReadU32(sub.data)) {
            Fo3DoorTeleport door;
            door.destinationDoorRefFormId = fo3esm::ReadU32(sub.data);
            door.x = fo3esm::ReadF32(sub.data + 4);
            door.y = fo3esm::ReadF32(sub.data + 8);
            door.z = fo3esm::ReadF32(sub.data + 12);
            door.rx = fo3esm::ReadF32(sub.data + 16);
            door.ry = fo3esm::ReadF32(sub.data + 20);
            door.rz = fo3esm::ReadF32(sub.data + 24);
            if (sub.size >= 32) door.flags = fo3esm::ReadU32(sub.data + 28);
            door.valid = true;
            next.doorTeleports.emplace(form, door);
          } else if (sub.type == "XCNT") {
            if (sub.size != 4)
              ref.valid = false;
            else
              ref.count = I32(sub.data);
          } else if (sub.type == "XHLP") {
            if (sub.size != 4)
              ref.valid = false;
            else
              ref.condition = fo3esm::ReadF32(sub.data);
          } else if (sub.type == "XLOC") {
            if (sub.size < 12)
              ref.valid = false;
            else {
              ref.locked =
                  true; // XLOC authors a lock, including key-only locks.
              ref.key = fo3esm::ReadU32(sub.data + 4);
              ref.lockLevel=sub.data[0];ref.lockFlags=sub.data[8];
              if(sub.size>=20)std::copy_n(sub.data+12,8,ref.lockMetadata.begin());
            }
          } else {
            ReadOwnershipField(ref.ownership,sub);
            if(sub.type=="XOWN"&&sub.size!=4)ref.valid=false;
          }
        }
        ref.owner=ref.ownership.owner;
        ref.valid = ref.valid && ref.count > 0 &&
                    std::isfinite(ref.condition) && ref.condition >= 0 &&
                    ref.condition <= 1;
        next.references[form] = ref;
      } else if (type == "CELL") {
        CellOwnership cell;cell.editor=Text(subs,"EDID");cell.name=Text(subs,"FULL");
        for(const auto& sub:subs)ReadOwnershipField(cell.data,sub);
        const auto* data=Find(subs,"DATA");
        if(data&&data->size)cell.flags=data->data[0];
        next.cellOwnership[form]=cell;
      } else if (type == "DOOR") {
        next.doorBases.insert(form);
        const auto* script = Find(subs, "SCRI");
        if (script) {
          next.scriptedBases.insert(form);
          // Original MegBrassLanternFrontDoorSCRIPT calls activate in every
          // branch; its time test only toggles the two customer references.
          if (script->size == 4 && fo3esm::ReadU32(script->data) == 0x00041719u &&
              Text(subs, "EDID") == "MegBrassLanternFrontDoor")
            next.defaultActivationDoors.insert(form);
        }
      } else if (type == "TES4") {
        if (tes4Found || Find(subs, "MAST"))
          return fail("Only standalone Fallout3.esm is supported");
        tes4Found = true;
      } else if (type == "GMST") {
        const auto id = Text(subs, "EDID");
        const auto *d = Find(subs, "DATA");
        if (!id.empty() && id[0] == 'f' && d && d->size == 4)
          {settings[id] = fo3esm::ReadF32(d->data);next.barterSettings[id]=settings[id];}
        if (!id.empty() && id[0] == 's' && d)
          next.strings[id] = fo3esm::ZString(d->data, d->size);
        if(d&&d->size==4&&(id=="iFriendHitCombatAllowed"||id=="iFriendHitNonCombatAllowed"||
           id=="iAllyHitCombatAllowed"||id=="iAllyHitNonCombatAllowed")&&I32(d->data)>=0)
          next.npcCombatSettings[id]=float(I32(d->data));
        if(id=="iVATSStrangerMaxHP"&&d&&d->size==4)next.barterSettings[id]=float(I32(d->data));
        if(id=="iBloodSplatterMaxCount"&&d&&d->size==4&&I32(d->data)>0)next.screenBloodMaxCount=uint32_t(I32(d->data));
        if(id=="iHoursToRespawnCell"&&d&&d->size==4&&I32(d->data)>0)next.merchantRespawnHours=uint32_t(I32(d->data));
        if(id=="iKarmaChangeThreshold"&&d&&d->size==4&&I32(d->data)>0)next.karmaMajorThreshold=I32(d->data);
        if(id=="iXPBumpBase"&&d&&d->size==4&&I32(d->data)>0)
          next.xpBumpBase=uint32_t(I32(d->data));
        if(id=="iLevelUpSkillPointsBase"&&d&&d->size==4&&I32(d->data)>0)
          next.levelSkillPointsBase=I32(d->data);
        if(id=="iLevelUpSkillPointsInterval"&&d&&d->size==4&&I32(d->data)>0)
          next.levelSkillPointsInterval=I32(d->data);
        if(!id.empty() && d && d->size==4 && (id[0]=='i'||id[0]=='f') &&
           (id.find("Lock")!=std::string::npos||id.find("SweetSpot")!=std::string::npos||id.find("Concentric")!=std::string::npos||id=="fPickBreakSecs"||id.find("Hack")!=std::string::npos))
          next.lockSettings[id]=id[0]=='f'?fo3esm::ReadF32(d->data):float(I32(d->data));
        if (id == "iLevItemLevelDifferenceMax" && d && d->size == 4)
          next.lootLevelDifference = std::max(0, I32(d->data));
        if(!id.empty()&&d&&d->size==4&&(id.rfind("fSneak",0)==0||id.rfind("fDetection",0)==0||id=="fMoveSneakMult"||id.rfind("iSoundLevel",0)==0||id.rfind("fCombatSearch",0)==0))next.sneakSettings[id]=id[0]=='f'?fo3esm::ReadF32(d->data):float(I32(d->data));
      } else if (item) {
        Item definition;
        if (!form || !DecodeItem(form, flags, kind, subs, definition))
          return fail("Invalid inventory item definition");
        if (kind == ItemKind::Weapon)
          fo3weapon::DecodeWeapon(payload, definition.weapon);
        if(Text(subs,"EDID")=="Lockpick")next.bobbyPin=form;
        next.items[form] = std::move(definition);
      } else if(type=="NPC_"&&form==PlayerBase) {
        if (playerFound)
          return fail("Duplicate player record");
        playerFound = true;
        const auto *ac = Find(subs, "ACBS");
        const auto *d = Find(subs, "DATA");
        const auto *dn = Find(subs, "DNAM");
        if (!ac || ac->size != 24 || !d || d->size < 11 || !dn ||
            dn->size != 28)
          return fail("Missing player stats");
        if ((fo3esm::ReadU32(ac->data) & (0x10 | 0x80)) ||
            (fo3esm::ReadU16(ac->data + 22) & (2 | 256)))
          return fail("Auto-calculated or inherited player stats/inventory "
                      "unsupported");
        next.initial.level = fo3esm::ReadU16(ac->data + 8);
        next.initial.karma = fo3esm::ReadF32(ac->data + 16);
        next.initial.baseHealth = I32(d->data);
        std::copy_n(d->data + 4, 7, next.initial.special.begin());
        std::copy_n(dn->data, 14, next.initial.skills.begin());
        std::copy_n(dn->data + 14, 14, next.initial.skillOffsets.begin());
        bool inventoryExtraAllowed = false;
        for (const auto &sub : subs) {
          if (sub.type == "CNTO") {
            if (sub.size != 8)
              return fail("Invalid player inventory");
            starting.push_back(
                {fo3esm::ReadU32(sub.data), I32(sub.data + 4), 1});
            inventoryExtraAllowed = true;
          } else if (sub.type == "COED") {
            if (!inventoryExtraAllowed || sub.size != 12)
              return fail("Invalid player inventory extra data");
            // Ownership/rank evaluation requires the faction/quest runtime.
            if (fo3esm::ReadU32(sub.data) || fo3esm::ReadU32(sub.data + 4))
              return fail("Owned starting player inventory unsupported");
            starting.back().condition = fo3esm::ReadF32(sub.data + 8);
            inventoryExtraAllowed = false;
          } else {
            inventoryExtraAllowed = false;
          }
        }
      }
    }
    at += 24ull + size;
  }
  if (!tes4Found || !playerFound || !next.initial.level ||
      next.initial.baseHealth <= 0 || !std::isfinite(next.initial.karma))
    return fail("Invalid player baseline");
  for (auto v : next.initial.special)
    if (v < 1 || v > 10)
      return fail("Invalid player SPECIAL");
  const std::pair<const char *, float *> required[] = {
      {"fAVDHealthEnduranceMult", &next.rules.healthEnduranceMult},
      {"fAVDHealthEnduranceOffset", &next.rules.healthEnduranceOffset},
      {"fAVDHealthLevelMult", &next.rules.healthLevelMult},
      {"fAVDActionPointsBase", &next.rules.apBase},
      {"fAVDActionPointsMult", &next.rules.apMult},
      {"fAVDCarryWeightsBase", &next.rules.carryBase},
      {"fAVDCarryWeightMult", &next.rules.carryMult}};
  for (const auto &entry : required) {
    const auto it = settings.find(entry.first);
    if (it == settings.end() || !std::isfinite(it->second))
      return fail("Missing/nonfinite player game setting");
    *entry.second = it->second;
  }
  for(const auto& entry:std::array<std::pair<const char*,float*>,2>{{
      {"fAVDSkillPrimaryBonusMult",&next.rules.skillPrimaryMult},{"fAVDSkillLuckBonusMult",&next.rules.skillLuckMult}}}){
    const auto setting=settings.find(entry.first);
    if(setting!=settings.end()&&std::isfinite(setting->second)&&setting->second>=0&&setting->second<=10)*entry.second=setting->second;
  }
  for(const auto& setting:std::array<std::pair<const char*,float*>,9>{{
      {"fKnockbackAgilBase",&next.rules.knockbackAgilBase},{"fKnockbackAgilMult",&next.rules.knockbackAgilMult},
      {"fKnockbackDamageBase",&next.rules.knockbackDamageBase},{"fKnockbackDamageMult",&next.rules.knockbackDamageMult},
      {"fMagicMedicineSkillBase",&next.rules.medicineBase},
      {"fMagicMedicineSkillMult",&next.rules.medicineMult},
      {"fAddictionUsageMonitorThreshold",&next.rules.addictionThreshold},
      {"fAVDRadResistEnduranceMult",&next.rules.radEnduranceMult},
      {"fAVDRadResistEnduranceOffset",&next.rules.radEnduranceOffset}}}){
    const auto found=settings.find(setting.first);
    if(found!=settings.end()&&std::isfinite(found->second))*setting.second=found->second;
  }
  const auto tagBonus=settings.find("fAVDTagSkillBonus");
  if(tagBonus!=settings.end()){if(!std::isfinite(tagBonus->second)||tagBonus->second<0||tagBonus->second>100)return fail("Invalid tag skill bonus");next.rules.tagSkillBonus=tagBonus->second;}
  // Fast NPC flee locomotion uses the actual Fallout3.esm run multiplier;
  // absent/invalid source fails closed to current walk speed.
  const auto downTime=settings.find("fEssentialDeathTime"),recover=settings.find("fEssentialHealthPercentReGain");
  if(downTime!=settings.end()&&std::isfinite(downTime->second)&&downTime->second>0)next.essentialDeathTime=downTime->second;
  if(recover!=settings.end()&&std::isfinite(recover->second)&&recover->second>0&&recover->second<=1)next.essentialRecoverFraction=recover->second;
  const auto nonnegativeSetting=[&](const char* name,float fallback){
    const auto found=settings.find(name);
    return found!=settings.end()&&std::isfinite(found->second)&&found->second>=0?found->second:fallback;
  };
  next.nearCombatMusicRadius=nonnegativeSetting("fCombatMusicNearCombatInnerRadius",2500.f);
  next.destructionSourceImpulseScale=nonnegativeSetting("fGameplayImpulseScale",150.f)*
    nonnegativeSetting("fExplosionSourceRefMult",1.f)*nonnegativeSetting("fExplosionForceMultLinear",1.f);
  const auto runSetting=settings.find("fMoveRunMult");
  if(runSetting!=settings.end()&&std::isfinite(runSetting->second)&&
     runSetting->second>=1.f&&runSetting->second<=10.f)
    next.npcRunMultiplier=runSetting->second;
  const auto baseSpeed=settings.find("fMoveBaseSpeed");
  if(baseSpeed!=settings.end()&&std::isfinite(baseSpeed->second)&&baseSpeed->second>0)
    next.npcBaseSpeed=baseSpeed->second;
  for(const char* name:{"fConfidenceCautious","fConfidenceAverage","fConfidenceBrave",
      "fFriendHitTimer","fFriendMinimumLastHitTime","fCombatFleeNormalDistance","fCombatFleeWaitTime","fCombatFleeMaxCoverDistance",
      "fCombatFleeMaxAllyDistance","fCombatFleeMinAllyDistance"}) {
    const auto setting=settings.find(name);
    if(setting!=settings.end()&&std::isfinite(setting->second)&&setting->second>=0)
      next.npcCombatSettings.emplace(name,setting->second);
  }
  for (auto& entry : next.doorTeleports) {
    auto& door = entry.second;
    const auto destination = next.references.find(door.destinationDoorRefFormId);
    if (destination != next.references.end()) door.destinationCellFormId = destination->second.cell;
  }
  fo3weapon::FinalizeStatistics(next.weapons);
  fo3pipdata::FinalizeLevelledCategories(next.pipboy,next.weapons);
  for(const auto& reference:next.references){
    const auto script=next.eventBaseScripts.find(reference.second.base);
    if(script!=next.eventBaseScripts.end()&&script->second)
      next.pipboy.objectReferenceScripts[reference.first]={script->second,reference.second.base};
  }
  // Immutable event indices are generated once from source definitions.
  // The original compiled bytes remain attached and are never inferred.
  for(const auto& script:next.pipboy.scripts)
    next.eventPrograms.emplace(script.first,fo3script::ParseEvents(script.second));
  if(loadTrigger){
    std::unordered_map<std::string,fo3pipdata::TriggerPrimitive> models;
    std::unordered_map<uint32_t,fo3pipdata::TriggerPrimitive> byBase;
    for(const auto& [base,path]:activatorModels){
      const auto script=next.eventPrograms.find(next.eventBaseScripts.at(base));
      if(path.empty()||script==next.eventPrograms.end()||!script->second.error.empty())continue;
      const auto& blocks=script->second.blocks;
      if(std::none_of(blocks.begin(),blocks.end(),[](const auto& block){
          return block.event=="ontriggerenter"||block.event=="ontriggerleave"||block.event=="ontrigger";
      }))continue;
      auto [model,fresh]=models.try_emplace(fo3script::Lower(path));
      if(fresh&&!loadTrigger(path,model->second))model->second={};
      if(model->second.valid)byBase.emplace(base,model->second);
    }
    for(const auto& [ref,placed]:next.pipboy.targets){
      const auto model=byBase.find(placed.base);
      if(model!=byBase.end())next.pipboy.triggerPrimitives.emplace(ref,model->second);
    }
  }
  fo3pipdata::Finalize(next.pipboy);
  // A matching AddPerk / RemovePerk effect grants a temporary rank for the
  // lifetime of its MGEF. Keep that rank separate from permanently earned perks.
  for(auto& entry:next.pipboy.magic){
    auto& magic=entry.second;
    if(magic.archetype!=fo3pipdata::MagicScript)continue;
    const auto program=next.eventPrograms.find(magic.script);
    if(program==next.eventPrograms.end()||!program->second.error.empty()||
       program->second.blocks.size()!=2)continue;
    std::string add,remove;
    for(const auto& block:program->second.blocks){
      if(!block.filter.empty())break;
      std::istringstream words(fo3script::Lower(block.body));
      std::string command,perk,extra;
      if(!(words>>command>>perk)||(words>>extra))break;
      if(block.event=="scripteffectstart"&&command=="addperk")add=perk;
      if(block.event=="scripteffectfinish"&&command=="removeperk")remove=perk;
    }
    const auto perk=next.pipboy.formNames.find(add);
    if(!add.empty()&&add==remove&&perk!=next.pipboy.formNames.end()&&next.pipboy.perks.count(perk->second))
      magic.temporaryPerk=perk->second;
  }
  for(const auto& volume:next.pipboy.triggerPrimitives){
    const auto association=next.pipboy.objectReferenceScripts.find(volume.first);
    if(association==next.pipboy.objectReferenceScripts.end())continue;
    const auto program=next.eventPrograms.find(association->second.first);
    if(program==next.eventPrograms.end()||!program->second.error.empty())continue;
    bool unfiltered=false;
    for(const auto& block:program->second.blocks){
      if(block.event!="ontriggerenter"&&block.event!="ontriggerleave")continue;
      if(block.filter.empty()){unfiltered=true;continue;}
      const auto actor=next.pipboy.formNames.find(block.filter);
      if(actor!=next.pipboy.formNames.end()&&next.actorPlacements.count(actor->second))
        next.actorTriggerVolumes[actor->second].push_back(volume.first);
    }
    const auto placed=next.pipboy.targets.find(volume.first);
    if(unfiltered&&placed!=next.pipboy.targets.end()){
      const auto& p=placed->second;
      next.unfilteredActorTriggersBySpace[p.world?p.world:p.cell].push_back(volume.first);
    }
  }
  // Stationary local scripts keep ticking in their physical cell even when
  // the renderer has no mesh for a container, chair, activator or trigger.
  for(const auto& [ref,association]:next.pipboy.objectReferenceScripts){
    const auto [script,base]=association;
    if(!next.containers.count(base) && !next.pipboy.furniture.count(base) &&
       !next.activatorBases.count(base) && !next.pipboy.triggerPrimitives.count(ref))continue;
    const auto placed=next.pipboy.targets.find(ref);
    const auto program=next.eventPrograms.find(script);
    if(placed==next.pipboy.targets.end() || program==next.eventPrograms.end() ||
       !program->second.error.empty())continue;
    if(std::any_of(program->second.blocks.begin(),program->second.blocks.end(),
                   [](const auto& block){return block.event=="gamemode";})){
      const auto& p=placed->second;
      next.gameModeObjectsBySpace[p.world?p.world:p.cell].push_back(ref);
    }
  }
  for(auto& entry:next.actorTriggerVolumes){
    auto& volumes=entry.second;
    std::sort(volumes.begin(),volumes.end());
    volumes.erase(std::unique(volumes.begin(),volumes.end()),volumes.end());
  }
  // All eligible original ACHR identities must remain resolvable by actor
  // health, hostility, persistence and the unloaded scheduler. Keep their
  // full authored pose even if no quest, patrol or door currently points here.
  for(const auto& entry:next.actorPlacements){
    const auto& placement=entry.second;
    if((placement.flags&0x20u)||!next.weapons.actors.count(placement.base))continue;
    next.pipboy.targets.emplace(entry.first,placement);
    const auto association=next.eventBaseScripts.find(placement.base);
    if(association==next.eventBaseScripts.end())continue;
    const auto program=next.eventPrograms.find(association->second);
    if(program!=next.eventPrograms.end()&&program->second.error.empty()&&
       std::any_of(program->second.blocks.begin(),program->second.blocks.end(),
                   [](const auto& block){return block.event=="gamemode";}))
      next.gameModeActors.push_back(entry.first);
  }
  next.fingerprint = fingerprint;
  if(settings.count("fKarmaModStealing")&&std::isfinite(settings.at("fKarmaModStealing")))next.theftKarma=settings.at("fKarmaModStealing");
  if(settings.count("fAlignEvilMaxKarma")&&std::isfinite(settings.at("fAlignEvilMaxKarma")))next.evilMaxKarma=settings.at("fAlignEvilMaxKarma");
  // Validate the exact parsed catalogue through Player without cloning every
  // quest, script, reference and NPC back out of Definitions afterwards.
  // Only this builder owns the mutable alias, and it is used again strictly
  // after the validation Player has been destroyed.
  FinalizePlayerCatalog(next);
  auto parsed=std::make_shared<Catalog>(std::move(next));
  State initialState;
  {
    Player initial{std::shared_ptr<const Catalog>(parsed)};
    if (!std::isfinite(initial.MaxHealth()) || initial.MaxHealth() <= 0 ||
        !std::isfinite(initial.MaxActionPoints()) ||
        initial.MaxActionPoints() < 0 ||
        !std::isfinite(initial.CarryCapacity()) || initial.CarryCapacity() < 0)
      return fail("Invalid derived player stats");
    for (const auto &entry : starting) {
      if (entry.count <= 0 ||
          !initial.Add(entry.form, entry.count, entry.condition))
        return fail(
            "Unresolved/unsupported player inventory (including levelled lists)");
    }
    initialState=initial.Snapshot();
  }
  parsed->initial=std::move(initialState);
  out=std::move(*parsed);
  return true;
}

static std::shared_ptr<const Catalog> SharePlayerCatalog(Catalog catalog) {
  FinalizePlayerCatalog(catalog);
  return std::make_shared<const Catalog>(std::move(catalog));
}
static uint64_t InitialScriptRandom(){std::random_device source;const uint64_t seed=(uint64_t(source())<<32)|source();return seed?seed:1;}
Player::Player(Catalog catalog)
    : catalog_(SharePlayerCatalog(std::move(catalog))), state_(catalog_->initial),scriptRandomInitial_(InitialScriptRandom()) {}
Player::Player(std::shared_ptr<const Catalog> catalog)
    : catalog_(std::move(catalog)), state_(catalog_->initial),scriptRandomInitial_(InitialScriptRandom()) {}
bool Player::SetPlayerAttributes(const std::array<uint8_t,7>& special,
                                 const std::array<uint8_t,14>& skills) {
  if(std::any_of(special.begin(),special.end(),[](uint8_t value){return value<1||value>10;}) ||
     std::any_of(skills.begin(),skills.end(),[](uint8_t value){return value>100;}))return false;
  const auto& r=catalog_->rules;
  const float maxHealth=state_.baseHealth+
      (special[2]+r.healthEnduranceOffset)*r.healthEnduranceMult+
      (state_.level-1)*r.healthLevelMult+AidModifier(16);
  const float agility=std::clamp(float(special[5])+AidModifier(10),1.f,10.f);
  const float maxAp=std::max(0.f,r.apBase+agility*r.apMult+AidModifier(12));
  if(!std::isfinite(maxHealth)||maxHealth<=0||state_.healthDamage>maxHealth||
     !std::isfinite(maxAp)||maxAp<0||state_.apSpent>maxAp)return false;
  if(state_.special==special&&state_.skills==skills)return true;
  state_.special=special;state_.skills=skills;++revision_;
  return true;
}
bool Player::AdvanceGameClock(double realSeconds) {
  if (!std::isfinite(realSeconds) || realSeconds <= 0.0 || realSeconds > 1.0 ||
      !std::isfinite(catalog_->gameTimeScale) || catalog_->gameTimeScale <= 0.0f)
    return false;
  return AdvanceGameHours(realSeconds * double(catalog_->gameTimeScale) / 3600.0);
}
bool Player::AdvanceGameHours(double hours) {
  if(!std::isfinite(hours)||hours<=0||hours>24*365||state_.gameYear>9998)return false;
  const double total=double(state_.gameHour)+hours;
  if (!std::isfinite(total)) return false;
  const uint32_t days = static_cast<uint32_t>(std::floor(total / 24.0));
  if (days > UINT32_MAX - state_.gameDaysPassed) return false;
  const float nextHour = static_cast<float>(total - double(days) * 24.0);
  if (!std::isfinite(nextHour) || nextHour < 0.0f || nextHour >= 24.0f)
    return false;
  const int beforeMinute = int(state_.gameHour * 60.0f);
  const int afterMinute = int(nextHour * 60.0f);
  if (beforeMinute != afterMinute || days) ++revision_;
  state_.gameHour = nextHour;
  state_.gameDaysPassed += days;
  for(uint32_t i=0;i<days;++i) {
    if(++state_.gameDay>uint32_t(fo3schedule::Days(int(state_.gameYear),int(state_.gameMonth)))) {
      state_.gameDay=1;
      if(++state_.gameMonth>=12){state_.gameMonth=0;++state_.gameYear;}
    }
  }
  if(catalog_->gameTimeScale>0)AdvanceActorRecovery(hours*3600.0/catalog_->gameTimeScale);
  return true;
}
bool Player::GlobalValue(uint32_t form,float& value) const {
  const auto found=catalog_->globals.find(form);
  if(found==catalog_->globals.end())return false;
  if(form==catalog_->hourGlobal)value=state_.gameHour;
  else if(form==catalog_->dayGlobal)value=float(state_.gameDay);
  else if(form==catalog_->monthGlobal)value=float(state_.gameMonth);
  else if(form==catalog_->yearGlobal)value=float(state_.gameYear);
  else if(form==catalog_->daysPassedGlobal){
    const auto adjustment=state_.pipboy.mutableGlobals.find(form);
    const double offset=adjustment==state_.pipboy.mutableGlobals.end()?0.:adjustment->second;
    value=float(double(state_.gameDaysPassed)+(double(state_.gameHour)-catalog_->initial.gameHour)/24.+offset);
  }
  else if(form==catalog_->timeScaleGlobal)value=catalog_->gameTimeScale;
  else {auto v=state_.pipboy.mutableGlobals.find(form);value=v==state_.pipboy.mutableGlobals.end()?found->second:v->second;}
  return true;
}
ActorCensusReport Player::RegisterOriginalActors() {
  ActorCensusReport report;
  report.authored=catalog_->actorPlacements.size();
  // Original FormID order makes seeding deterministic independent of hash
  // iteration order, device/compiler, or scene-entry timing.
  std::vector<uint32_t> refs;refs.reserve(report.authored);
  for(const auto& entry:catalog_->actorPlacements)refs.push_back(entry.first);
  std::sort(refs.begin(),refs.end());
  for(uint32_t id:refs){
    const auto existing=state_.actors.find(id);
    const auto& p=catalog_->actorPlacements.at(id);
    const bool authoredDead=catalog_->authoredCorpseBases.count(p.base)!=0;
    if(existing!=state_.actors.end()&&(!authoredDead||existing->second.dead||existing->second.revivedAuthoredCorpse)){
      ++report.alreadyTracked;continue;
    }
    // Track conditional actors too. Canonical enable evaluation controls
    // residency; tracking their authored state never activates them.
    if(p.flags&0x20u){++report.disabledOrConditional;continue;}
    if(!p.base||!catalog_->weapons.actors.count(p.base)||
       !catalog_->pipboy.targets.count(id)){++report.unsupportedBase;continue;}
    if((!p.cell&&!p.world)||!std::isfinite(p.x)||!std::isfinite(p.y)||
       !std::isfinite(p.z)||!std::isfinite(p.rx)||!std::isfinite(p.ry)||
       !std::isfinite(p.rz)||!std::isfinite(p.scale)||
       p.scale<=0){++report.unsupportedPlacement;continue;}
    if(existing==state_.actors.end()&&state_.actors.size()>=10000u){++report.limitReached;continue;}
    ActorState a;
    a.cell=p.cell;a.world=p.world;
    a.position={p.x,p.y,p.z};a.yaw=-p.rz;a.dead=authoredDead;
    if(existing!=state_.actors.end())a.equippedWeapon=existing->second.equippedWeapon;
    if(UpdateActor(id,a))++report.registered;
    else ++report.unsupportedBase;
  }
  return report;
}
float Player::MaxHealth() const {
  const auto &r = catalog_->rules;
  return state_.baseHealth +
         (state_.special[2] + r.healthEnduranceOffset) * r.healthEnduranceMult +
         (state_.level - 1) * r.healthLevelMult + AidModifier(16);
}
float Player::Health() const {
  return std::max(0.0f, MaxHealth() - state_.healthDamage);
}
float Player::MaxActionPoints() const {
  return std::max(0.f,catalog_->rules.apBase+EffectiveSpecial(5)*catalog_->rules.apMult+AidModifier(12));
}
float Player::ActionPoints() const {
  return std::max(0.0f, MaxActionPoints() - state_.apSpent);
}
float Player::CarryCapacity() const {
  return catalog_->rules.carryBase +
         EffectiveSpecial(0) * catalog_->rules.carryMult + AidModifier(13);
}
double Player::InventoryWeight() const {
  double result = 0;
  for (const auto &s : state_.inventory)
    result += static_cast<double>(catalog_->items.at(s.formId).weight) * s.count;
  return result;
}
bool Player::Add(uint32_t form, int32_t count, float condition) {
  if (count <= 0 || !std::isfinite(condition) || condition < 0 ||
      condition > 1 || !catalog_->items.count(form))
    return false;
  const auto &item = catalog_->items.at(form);
  if (item.maxCondition == 0 && condition != 1)
    return false;
  if (item.kind == ItemKind::Weapon) {
    if (static_cast<size_t>(count) > MaxStacks - state_.inventory.size() ||
        static_cast<uint64_t>(count) > UINT64_MAX - state_.nextStackId)
      return false;
    const auto first=state_.nextStackId;
    state_.inventory.reserve(state_.inventory.size() + count);
    for (int32_t i = 0; i < count; ++i)
      state_.inventory.push_back({state_.nextStackId++, form, 1, condition, false});
    ++revision_;
    if(item.script){
      for(int32_t i=0;i<count;++i)if(!DispatchEquipmentEvent(first+uint64_t(i),form,"OnAdd"))return false;
    }
    return true;
  }
  for (auto &s : state_.inventory)
    if (s.formId == form && s.condition == condition && !s.equipped && !s.equipmentLocked && !s.scriptInstance && !s.ownership.explicitOwner) {
      if (count > INT32_MAX - s.count)
        return false;
      s.count += count;
      ++revision_;
      return !item.script||DispatchEquipmentEvent(s.id,form,"OnAdd");
    }
  if (state_.inventory.size() >= MaxStacks || state_.nextStackId == UINT64_MAX)
    return false;
  state_.inventory.push_back(
      {state_.nextStackId++, form, count, condition, false});
  ++revision_;
  return !item.script||DispatchEquipmentEvent(state_.inventory.back().id,form,"OnAdd");
}
bool Player::Remove(uint64_t id, int32_t count) {
  auto &v = state_.inventory;
  const auto it = std::find_if(v.begin(), v.end(),
                               [&](const Stack &s) { return s.id == id; });
  if (it == v.end() || count <= 0 || count > it->count || (it->equipped&&it->equipmentLocked) ||
      (IsQuestObject(it->formId) ||
       catalog_->items.at(it->formId).cannotDrop))
    return false;
  it->count -= count;
  if (!it->count)
    v.erase(it);
  ++revision_;
  return true;
}
bool Player::Equip(uint64_t id,bool scripted) {
  auto &v = state_.inventory;
  const auto it = std::find_if(v.begin(), v.end(),
                               [&](const Stack &s) { return s.id == id; });
  if (it == v.end() || !CanEquip(catalog_->items.at(it->formId),scripted) ||
      (it->condition <= 0 && catalog_->items.at(it->formId).kind != ItemKind::Weapon))
    return false;
  if (it->equipped)
    return true;
  const Item &item = catalog_->items.at(it->formId);
  if(!scripted&&item.powerArmor&&!HasPerk("powerarmortraining"))return false;
  if(!scripted&&(it->equipmentLocked||std::any_of(v.begin(),v.end(),[&](const Stack& stack){
    return stack.equipped&&stack.equipmentLocked&&Conflicts(item,catalog_->items.at(stack.formId));
  })))return false;
  const bool split = it->count > 1;
  if (split && (v.size() >= MaxStacks || state_.nextStackId == UINT64_MAX))
    return false;
  Stack remainder = *it;
  if (split) {
    remainder.id = state_.nextStackId++;
    remainder.scriptInstance.reset();
    --remainder.count;
    it->count = 1;
  }
  std::vector<std::pair<uint64_t,uint32_t>> removed;
  for (auto &s : v)
    if (s.equipped && Conflicts(item, catalog_->items.at(s.formId))){
      if(catalog_->eventBaseScripts.count(s.formId))removed.emplace_back(s.id,s.formId);
      s.equipped = false;s.equipmentLocked=false;
    }
  it->equipped = true;
  if (split)
    v.push_back(remainder);
  ++revision_;
  for(const auto& old:removed)if(!DispatchEquipmentEvent(old.first,old.second,"OnUnequip"))return false;
  return DispatchEquipmentEvent(id,item.formId,"OnEquip");
}
bool Player::Unequip(uint64_t id) {
  for (auto &s : state_.inventory)
    if (s.id == id) {
      if (s.equipped) {
        if(s.equipmentLocked)return false;
        s.equipped = false;
        ++revision_;
        return DispatchEquipmentEvent(id,s.formId,"OnUnequip");
      }
      return true;
    }
  return false;
}
bool Player::ReferenceDisabled(uint32_t reference,bool& disabled,std::string& error) const {
  return ReferenceDisabledWith(state_.referenceEnabled,reference,disabled,error);
}
bool Player::ReferenceDisabledWith(const std::unordered_map<uint32_t,bool>& roots,
                                  uint32_t reference,bool& disabled,std::string& error) const {
  error.clear();disabled=false;
  // Bounded stack-only traversal. No hot-frame scan, allocation or mutable ESM state.
  std::array<uint32_t,128> visited{};size_t count=0;bool opposite=false;
  auto fail=[&](const char* why){error=std::string("GetDisabled reference ")+std::to_string(reference)+": "+why;return false;};
  while(reference){
    const auto ref=catalog_->references.find(reference);
    if(ref==catalog_->references.end()||(ref->second.flags&0x20))return fail("reference unavailable/deleted");
    if(count==visited.size())return fail("enable-parent depth exceeded");
    for(size_t i=0;i<count;++i)if(visited[i]==reference)return fail("enable-parent cycle");
    visited[count++]=reference;
    const auto parent=catalog_->enableParents.find(reference);
    if(parent==catalog_->enableParents.end()){
      const auto changed=roots.find(reference);
      const bool enabled=changed==roots.end()?!(ref->second.flags&0x800):changed->second;
      disabled=(!enabled)^opposite;return true;
    }
    const auto& link=parent->second;
    if(!link.valid||!link.reference||(link.flags&~3u))return fail("malformed enable parent");
    // XESP bit 0 inverts state. Bit 1 controls presentation (pop-in), not truth.
    opposite^=bool(link.flags&1);reference=link.reference;
  }
  return fail("null reference");
}
bool Player::StageReferenceEnableIn(std::unordered_map<uint32_t,bool>& roots,
                                    uint32_t reference,bool enabled,bool& changed,std::string& error) const {
  changed=false;
  bool disabled=false;
  if(!ReferenceDisabledWith(roots,reference,disabled,error))return false;
  // Original enable-parent children cannot be independently toggled. A valid
  // parent-controlled request is a no-op, not a separate shadow flag.
  if(catalog_->enableParents.count(reference)||enabled==!disabled)return true;
  const bool initial=!(catalog_->references.at(reference).flags&0x800);
  if(enabled==initial)roots.erase(reference);
  else {
    if(roots.size()>=100000&&!roots.count(reference)){
      error="reference override limit exceeded";return false;
    }
    roots[reference]=enabled;
  }
  changed=true;return true;
}
bool Player::StageReferenceEnable(uint32_t reference,bool enabled,std::string& error) {
  bool changed=false;
  if(!StageReferenceEnableIn(state_.referenceEnabled,reference,enabled,changed,error))return false;
  if(changed){++state_.referenceStateRevision;++revision_;}
  return true;
}
fo3world::ReferenceStateSnapshot Player::CaptureReferenceStateWith(
    const std::unordered_map<uint32_t,bool>& roots,uint64_t revision) const {
  fo3world::ReferenceStateSnapshot out;out.revision=revision;out.damageModelRevision=state_.damageModelRevision;
  for(const auto& damaged:state_.objectDamage){
    if(const auto* stage=ObjectDamageStage(damaged.first))
      out.modelStages.emplace(damaged.first,stage->modelStage);
    if(const auto* model=ObjectDamageStage(damaged.first,true))
      out.modelOverrides.emplace(damaged.first,model->model);
  }
  out.states.reserve(catalog_->enableParents.size()+roots.size());
  auto capture=[&](uint32_t id){bool disabled=false;std::string error;
    const bool valid=ReferenceDisabledWith(roots,id,disabled,error);
    out.states[id]=!valid?fo3world::ReferenceEnableState::Unavailable:
      disabled?fo3world::ReferenceEnableState::Disabled:fo3world::ReferenceEnableState::Enabled;
  };
  for(const auto& child:catalog_->enableParents)capture(child.first);
  for(const auto& changed:roots)capture(changed.first);
  return out;
}
fo3world::ReferenceStateSnapshot Player::CaptureReferenceState() const {
  return CaptureReferenceStateWith(state_.referenceEnabled,state_.referenceStateRevision);
}
std::unique_ptr<ReferenceEnablePlan> Player::PrepareReferenceEnablePlan(
    const std::vector<ReferenceEnableChange>& changes,std::string& error) const {
  error.clear();
  if(changes.size()>100000){error="reference mutation batch limit exceeded";return {};}
  auto plan=std::unique_ptr<ReferenceEnablePlan>(new ReferenceEnablePlan());
  plan->owner_=this;plan->ownerIdentity_=referencePlanIdentity_;
  plan->expectedRevision_=revision_;
  plan->expectedReferenceRevision_=state_.referenceStateRevision;
  plan->roots_=state_.referenceEnabled;
  for(const auto& change:changes){bool changed=false;
    if(!StageReferenceEnableIn(plan->roots_,change.reference,change.enabled,changed,error))return {};
  }
  plan->changed_=plan->roots_!=state_.referenceEnabled;
  if(plan->changed_ && (revision_>UINT64_MAX-2 || state_.referenceStateRevision>UINT64_MAX-2)){
    error="reference mutation revision exhausted";return {};
  }
  const uint64_t candidateRevision=state_.referenceStateRevision+(plan->changed_?1:0);
  plan->candidate_=std::make_shared<const fo3world::ReferenceStateSnapshot>(
      CaptureReferenceStateWith(plan->roots_,candidateRevision));
  if(!plan->changed_){plan->rollback_=plan->candidate_;return plan;}
  plan->rollback_=std::make_shared<const fo3world::ReferenceStateSnapshot>(
      CaptureReferenceStateWith(state_.referenceEnabled,state_.referenceStateRevision+2));
  // Both projections include every XESP child, not just resident references.
  // Include old and new root overrides so removal of an override is not missed.
  std::vector<uint32_t> candidates;
  candidates.reserve(plan->candidate_->states.size()+plan->rollback_->states.size());
  for(const auto& entry:plan->candidate_->states)candidates.push_back(entry.first);
  for(const auto& entry:plan->rollback_->states)candidates.push_back(entry.first);
  std::sort(candidates.begin(),candidates.end());
  candidates.erase(std::unique(candidates.begin(),candidates.end()),candidates.end());
  for(uint32_t id:candidates){
    const auto ref=catalog_->references.find(id);
    const bool authored=ref!=catalog_->references.end() && !(ref->second.flags&0x800);
    if(plan->candidate_->Enabled(id,authored)!=plan->rollback_->Enabled(id,authored))
      plan->affected_.push_back(id);
  }
  return plan;
}
bool Player::CanCommitReferenceEnablePlan(const ReferenceEnablePlan& plan) const noexcept {
  return plan.owner_==this && plan.ownerIdentity_==referencePlanIdentity_ &&
    plan.phase_==ReferenceEnablePlan::Phase::Prepared && plan.expectedRevision_==revision_ &&
    plan.expectedReferenceRevision_==state_.referenceStateRevision;
}
bool Player::CommitReferenceEnablePlan(ReferenceEnablePlan& plan) noexcept {
  if(!CanCommitReferenceEnablePlan(plan))return false;
  if(plan.changed_){
    state_.referenceEnabled.swap(plan.roots_);
    state_.referenceStateRevision=plan.candidate_->revision;
    ++revision_;
  }
  plan.expectedRevision_=revision_;plan.expectedReferenceRevision_=state_.referenceStateRevision;
  plan.phase_=ReferenceEnablePlan::Phase::Applied;return true;
}
bool Player::RollbackReferenceEnablePlan(ReferenceEnablePlan& plan) noexcept {
  if(plan.owner_!=this || plan.ownerIdentity_!=referencePlanIdentity_ ||
     plan.phase_!=ReferenceEnablePlan::Phase::Applied || plan.expectedRevision_!=revision_ ||
     plan.expectedReferenceRevision_!=state_.referenceStateRevision)return false;
  if(plan.changed_){
    state_.referenceEnabled.swap(plan.roots_);
    state_.referenceStateRevision=plan.rollback_->revision;
    ++revision_;
  }
  plan.phase_=ReferenceEnablePlan::Phase::RolledBack;return true;
}
bool Player::CanPickup(uint32_t id) const {return CanPickupPlacedItem(id,false);}
bool Player::CanActivatePlacedItem(uint32_t id) const {
  return HasReferenceEvent(id,"OnActivate")&&CanPickupPlacedItem(id,true);
}
bool Player::CanPickupPlacedItem(uint32_t id,bool scripted) const {
  const auto r = catalog_->references.find(id);
  if (r == catalog_->references.end() || IsCollected(id))
    return false;
  const auto &ref = r->second;
  const auto i = catalog_->items.find(ref.base);
  if(!ref.valid || (ref.flags & 0x20) || !ResolveOwnership(id).known || ref.locked ||
     i==catalog_->items.end() || !i->second.playable ||
     !(i->second.maxCondition>0 || ref.condition==1))return false;
  if(i->second.script&&!scripted){
    const auto program=catalog_->eventPrograms.find(i->second.script);
    if(program==catalog_->eventPrograms.end()||!program->second.error.empty()||
       HasReferenceEvent(id,"OnActivate")||!HasReferenceEvent(id,"OnAdd"))return false;
  }
  bool disabled=false;std::string error;
  return ReferenceDisabled(id,disabled,error)&&!disabled;
}
bool Player::Pickup(uint32_t id) {return PickupPlacedItem(id,false);}
bool Player::PickupPlacedItem(uint32_t id,bool scripted) {
  if (!CanPickupPlacedItem(id,scripted) || state_.collected.size() >= 100000)
    return false;
  const auto &ref = catalog_->references.at(id);
  // Record before Add (which can allocate); undo on an invalid Add.
  state_.collected.insert(id);
  if (!Add(ref.base, ref.count, ref.condition)) {
    state_.collected.erase(id);
    return false;
  }
  CommitTheft(id,ref.base,ref.count,0,ResolveOwnership(id));
  return true;
}
bool Player::CanOpenDoor(uint32_t id) const {return CanActorOpenDoor(PlayerRef,id);}
bool Player::IsActivationParent(uint32_t child,uint32_t parent)const{
  const auto found=catalog_->activationChildren.find(parent);
  if(found==catalog_->activationChildren.end())return false;
  return std::any_of(found->second.begin(),found->second.end(),[=](const auto& link){return link.reference==child;});
}
bool Player::CanActorOpenDoor(uint32_t actor,uint32_t id) const {return CanOpenDoorImpl(actor,id,false);}
bool Player::CanScriptActivateDoor(uint32_t id,uint32_t actor) const {
  const auto r=catalog_->references.find(id);
  if(actor!=PlayerRef&&!catalog_->actorPlacements.count(actor)&&IsActivationParent(id,actor)){
    bool disabled=true;std::string error;
    return r!=catalog_->references.end()&&catalog_->doorBases.count(r->second.base)&&
      ReferenceDisabled(actor,disabled,error)&&!disabled&&!GetLock(id).locked&&CanOpenDoorImpl(actor,id,true);
  }
  return r!=catalog_->references.end()&&catalog_->doorBases.count(r->second.base)&&CanOpenDoorImpl(actor,id,true);
}
bool Player::CanOpenDoorImpl(uint32_t actor,uint32_t id,bool sourceDelegated) const {
  const auto r = catalog_->references.find(id);
  if (r == catalog_->references.end())
    return false;
  const auto &ref = r->second;
  if(catalog_->parentActivateOnly.count(id)&&!IsActivationParent(id,actor))return false;
  // Ownership controls trespass/crime, not whether an unlocked door opens.
  if (!ref.valid || (ref.flags & 0x20u) ||
      (!sourceDelegated && catalog_->scriptedBases.count(ref.base) &&
       (actor!=PlayerRef||!catalog_->defaultActivationDoors.count(ref.base))))
    return false;
  bool disabled=false;std::string error;
  if(!ReferenceDisabled(id,disabled,error)||disabled)return false;
  if(actor!=PlayerRef&&ActorHealth(actor)<=0&&
     (catalog_->actorPlacements.count(actor)||!IsActivationParent(id,actor)))return false;
  if (!GetLock(id).locked)
    return true;
  // Personal NPC doors can be locked against the player even when the
  // authored owner has no key item. Leave the canonical lock in place.
  if(actor!=PlayerRef){
    const auto owner=DirectOwnership(id).owner;
    const auto placement=catalog_->actorPlacements.find(actor);
    if(owner&&placement!=catalog_->actorPlacements.end()&&
       (owner==actor||owner==placement->second.base))return true;
  }
  if (!ref.key)
    return false;
  const auto* inventory=actor==PlayerRef?&state_.inventory:ContainerContents(actor);
  if(!inventory)return false;
  for (const auto &s : *inventory)
    if (s.formId == ref.key && s.count > 0)
      return true;
  return false;
}
uint32_t Player::PlayerRace()const{
  if(state_.playerRace)return state_.playerRace;
  const auto* base=fo3pipdata::ActorCategory(catalog_->pipboy,PlayerBase,1);return base?base->race:0;
}
float Player::PlayerTrackingScale()const{
  const auto height=catalog_->pipboy.raceHeights.find(PlayerRace());
  return state_.playerScale*(height==catalog_->pipboy.raceHeights.end()?1.f:height->second[PlayerFemale()?1:0]);
}
bool Player::SetPlayerScale(float scale){
  if(!fo3scale::Valid(scale))return false;
  if(scale!=state_.playerScale){state_.playerScale=scale;++revision_;}return true;
}
bool Player::AgePlayerRace(int steps){
  if(steps<-16||steps>16)return false;
  uint32_t race=PlayerRace();
  for(int n=0;n<std::abs(steps);++n){const auto ages=catalog_->pipboy.raceAges.find(race);
    if(ages==catalog_->pipboy.raceAges.end()||!ages->second[steps>0?1:0])return false;
    race=ages->second[steps>0?1:0];if(!catalog_->pipboy.raceAges.count(race))return false;
  }
  if(race!=PlayerRace()){state_.playerRace=race;++revision_;}return true;
}
bool Player::SetPlayerToddler(bool enabled){if(state_.playerToddler!=enabled){state_.playerToddler=enabled;++revision_;}return true;}
bool Player::SetAutoDisplayObjectives(bool enabled,uint32_t owner){
  if(enabled&&catalog_->pipboy.quests.count(owner)){if(!EnsureQuestInstance(owner)||!SelectQuest(owner))return false;}
  if(state_.autoDisplayObjectives!=enabled){state_.autoDisplayObjectives=enabled;++revision_;}return true;
}
bool Player::KillQuestUpdates(){
  pendingQuestNotices_.clear();++scriptEffectRevision_;
  fo3script::Action action;action.kind=fo3script::ActionKind::KillQuestUpdates;return QueueScriptAction(std::move(action));
}
bool Player::PlayMovie(uint32_t owner,const std::string& path,uint8_t flags){
  if(!owner||state_.nameMenuOwner||state_.tagMenuOwner||state_.specialMenuOwner||state_.appearanceMenuOwner||flags>15||!fo3movie::ValidPath(path)||(!catalog_->pipboy.quests.count(owner)&&!catalog_->references.count(owner)))return false;
  auto& movie=state_.movie;
  if(movie.owner)return movie.owner==owner&&movie.path==path&&movie.flags==flags;
  if(movie.serial==UINT64_MAX)return false;
  ++movie.serial;movie.owner=owner;movie.flags=flags;movie.path=path;++revision_;return true;
}
bool Player::CompleteMovie(uint64_t serial){
  auto& movie=state_.movie;if(!movie.owner||serial!=movie.serial)return false;
  movie.owner=0;movie.path.clear();movie.flags=14;++revision_;return true;
}
std::string Player::PlayerBodyModel(unsigned slot)const{
  if(slot>=3)return {};
  const auto race=catalog_->pipboy.raceBodyModels.find(PlayerRace());
  return race==catalog_->pipboy.raceBodyModels.end()?std::string{}:race->second[PlayerFemale()?1:0][slot];
}
std::string Player::PlayerName()const{
  if(!state_.playerName.empty())return state_.playerName;
  const auto base=catalog_->pipboy.dialogueActors.find(PlayerBase);
  return base!=catalog_->pipboy.dialogueActors.end()&&!base->second.name.empty()?base->second.name:"Player";
}
bool Player::SetPlayerSex(bool female){
  if(PlayerFemale()!=female){state_.appearance={};state_.appearanceDraft={};}
  const auto sex=uint8_t(female);if(state_.playerSex!=sex){state_.playerSex=sex;++revision_;}return true;
}
static bool ValidNameDraft(const std::string& name){
  return name.size()<=32&&std::all_of(name.begin(),name.end(),[](unsigned char c){return c>=32&&c<=126;});
}
bool Player::OpenPlayerNameMenu(uint32_t owner){
  if(!owner||state_.movie.owner||state_.tagMenuOwner||state_.specialMenuOwner||state_.appearanceMenuOwner||(!catalog_->pipboy.quests.count(owner)&&!catalog_->references.count(owner)))return false;
  if(state_.nameMenuOwner)return state_.nameMenuOwner==owner;
  state_.nameMenuOwner=owner;state_.nameDraft=state_.playerName;++revision_;return true;
}
bool Player::EditPlayerName(const std::string& draft){
  if(!state_.nameMenuOwner||!ValidNameDraft(draft))return false;
  if(state_.nameDraft!=draft){state_.nameDraft=draft;++revision_;}return true;
}
bool Player::ConfirmPlayerName(){
  if(!state_.nameMenuOwner||!ValidNameDraft(state_.nameDraft))return false;
  const auto first=state_.nameDraft.find_first_not_of(' ');if(first==std::string::npos)return false;
  state_.playerName=state_.nameDraft.substr(first,state_.nameDraft.find_last_not_of(' ')-first+1);
  state_.nameMenuOwner=0;state_.nameDraft.clear();++revision_;return true;
}
bool Player::OpenAppearanceMenu(uint32_t owner){
  if(!owner||state_.movie.owner||state_.nameMenuOwner||state_.tagMenuOwner||state_.specialMenuOwner||(!catalog_->pipboy.quests.count(owner)&&!catalog_->references.count(owner)))return false;
  if(state_.appearanceMenuOwner)return state_.appearanceMenuOwner==owner;
  state_.appearanceMenuOwner=owner;++revision_;return true;
}
fo3character::Appearance Player::AppearanceDraft() const {
  if(!state_.appearanceMenuOwner)return {};
  if(state_.appearanceDraft.race)return state_.appearanceDraft;
  if(catalog_->pipboy.appearance.Valid(state_.appearance,PlayerFemale()))return state_.appearance;
  return catalog_->pipboy.appearance.Default(PlayerRace(),PlayerFemale());
}
bool Player::EditAppearance(const fo3character::Appearance& draft) {
  if(!state_.appearanceMenuOwner||!catalog_->pipboy.appearance.Valid(draft,PlayerFemale())||
     draft==AppearanceDraft())return false;
  state_.appearanceDraft=draft;++revision_;return true;
}
bool Player::ConfirmAppearance() {
  if(!state_.appearanceMenuOwner)return false;
  const auto draft=AppearanceDraft();
  if(draft.race){
    if(!catalog_->pipboy.appearance.Valid(draft,PlayerFemale()))return false;
    state_.appearance=draft;state_.playerRace=draft.race;
  }
  state_.appearanceDraft={};state_.appearanceMenuOwner=0;++revision_;
  return true;
}
int Player::SpecialBookRemaining()const{
  int remaining=int(state_.specialMenuTotal);for(auto value:state_.specialDraft)remaining-=value;return remaining;
}
bool Player::OpenSpecialBook(uint32_t owner,uint32_t total){
  if(!owner||total<7||total>70||state_.tagMenuOwner||state_.movie.owner||state_.nameMenuOwner||state_.appearanceMenuOwner||(!catalog_->pipboy.quests.count(owner)&&!catalog_->references.count(owner)))return false;
  if(state_.specialMenuOwner)return state_.specialMenuOwner==owner&&state_.specialMenuTotal==total;
  auto draft=state_.special;unsigned used=0;for(auto value:draft){if(value<1||value>10)return false;used+=value;}
  if(used>total)draft.fill(1);
  state_.specialDraft=draft;state_.specialMenuOwner=owner;state_.specialMenuTotal=total;++revision_;return true;
}
bool Player::AdjustSpecialBook(unsigned attribute,int delta){
  if(!state_.specialMenuOwner||attribute>=7||(delta!=1&&delta!=-1))return false;
  const int value=state_.specialDraft[attribute]+delta;
  if(value<1||value>10||(state_.additionalSpecial&&value<state_.special[attribute])||(delta>0&&SpecialBookRemaining()<=0))return false;
  state_.specialDraft[attribute]=uint8_t(value);++revision_;return true;
}
std::array<uint8_t,14> Player::SkillsForSpecial(const std::array<uint8_t,7>& special) const {
  // Native actor-value governing attributes, in the canonical skill order.
  // Preserve authored skill offsets and earned/tag bonuses; change only the
  // contribution of the edited SPECIAL attributes.
  static constexpr unsigned governing[14]={3,2,1,1,1,4,0,4,4,5,5,3,5,2};
  auto skills=state_.skills;const auto& rules=catalog_->rules;
  const int luck=int(std::ceil(special[6]*rules.skillLuckMult))-int(std::ceil(state_.special[6]*rules.skillLuckMult));
  for(unsigned i=0;i<14;++i){
    if(i==12)continue; // Throwing is unused in Fallout 3.
    const auto attribute=governing[i];
    const int delta=int(std::lround((int(special[attribute])-int(state_.special[attribute]))*rules.skillPrimaryMult))+luck;
    skills[i]=uint8_t(std::clamp(int(skills[i])+delta,0,100));
  }
  return skills;
}
bool Player::ConfirmSpecialBook(){
  if(!state_.specialMenuOwner||SpecialBookRemaining()!=0)return false;
  if(!SetPlayerAttributes(state_.specialDraft,SkillsForSpecial(state_.specialDraft)))return false;
  state_.additionalSpecial=false;state_.specialMenuOwner=state_.specialMenuTotal=0;state_.specialDraft={};++revision_;return true;
}
#include "fo3-tag-skills.inc"
bool Player::SetNoActivationSound(uint32_t sound){
  if(sound&&!catalog_->pipboy.sounds.count(sound))return false;
  if(state_.noActivationSound!=sound){state_.noActivationSound=sound;++revision_;}return true;
}
bool Player::SetCharacterGeneration(bool enabled){
  if(state_.inCharGen!=enabled){state_.inCharGen=enabled;++revision_;}return true;
}
bool Player::SetLocationSpecificLoadScreens(bool enabled){
  if(state_.locationSpecificLoadScreens!=enabled){state_.locationSpecificLoadScreens=enabled;++revision_;}return true;
}
void Player::AcknowledgePlayerMove(){if(state_.playerMove.pending){state_.playerMove.pending=false;++revision_;}}
bool Player::SetPlayerControls(uint32_t mask,bool enable){
  if(mask>127)return false;
  const uint8_t next=enable?(state_.disabledControls&~mask):(state_.disabledControls|mask);
  if(next!=state_.disabledControls){state_.disabledControls=next;++revision_;}return true;
}
bool Player::GetIgnoreCrime(uint32_t reference,bool& ignored)const{
  if(reference!=PlayerRef&&!catalog_->actorPlacements.count(reference))return false;
  ignored=state_.ignoredCrimeActors.count(reference)!=0;return true;
}
static bool TalkingBinding(const Catalog& c,uint32_t reference,uint32_t actor){
  const auto placed=c.references.find(reference);if(placed==c.references.end()||!placed->second.valid)return false;
  const auto object=c.pipboy.dialogueActors.find(placed->second.base);
  if(object==c.pipboy.dialogueActors.end()||!object->second.talkingActivator)return false;
  if(!actor)return true;
  const auto speaker=c.actorPlacements.find(actor);
  return speaker!=c.actorPlacements.end()&&c.weapons.actors.count(speaker->second.base);
}
bool Player::CanStartDailyPackage(uint32_t reference,uint32_t package)const{
  const auto start=state_.dailyPackages.find((uint64_t(reference)<<32)|package);
  return start==state_.dailyPackages.end()||double(state_.gameDaysPassed)+state_.gameHour/24.-start->second>=1.;
}
bool Player::RecordDailyPackage(uint32_t reference,uint32_t package){
  const auto definition=catalog_->pipboy.packages.find(package);
  if(!catalog_->actorPlacements.count(reference)||definition==catalog_->pipboy.packages.end()||!(definition->second.flags&0x400u))return false;
  const auto key=(uint64_t(reference)<<32)|package;
  if(state_.dailyPackages.size()>=100000&&!state_.dailyPackages.count(key))return false;
  state_.dailyPackages[key]=double(state_.gameDaysPassed)+state_.gameHour/24.;++revision_;return true;
}
bool Player::SetTalkingActivatorActor(uint32_t reference,uint32_t actor){
  if(!TalkingBinding(*catalog_,reference,actor))return false;
  if(TalkingActivatorActor(reference)==actor)return true;
  if(actor){if(state_.talkingActivators.size()>=10000&&!state_.talkingActivators.count(reference))return false;state_.talkingActivators[reference]=actor;}
  else state_.talkingActivators.erase(reference);
  ++revision_;return true;
}
bool Player::SetIgnoreCrime(uint32_t reference,bool ignored){
  bool previous=false;if(!GetIgnoreCrime(reference,previous))return false;
  if(previous==ignored)return true;
  if(ignored){if(state_.ignoredCrimeActors.size()>=10000)return false;state_.ignoredCrimeActors.insert(reference);}
  else state_.ignoredCrimeActors.erase(reference);
  ++revision_;return true;
}
bool Player::SetRestrained(uint32_t reference,bool restrained){
  if(reference!=PlayerRef&&!catalog_->actorPlacements.count(reference))return false;
  const bool changed=restrained?state_.restrainedActors.insert(reference).second:state_.restrainedActors.erase(reference)!=0;
  if(changed){++revision_;if(reference!=PlayerRef)ReevaluatePackage(reference);}return true;
}
bool Player::ActorValue(uint32_t reference,uint32_t id,float& value) const {
  if(reference!=PlayerRef){
    if(id==16){value=ActorHealth(reference);return value>=0;}
    if(fo3av::AIMax(id)>=0)return ActorAIValue(reference,id,value);
    if(id>=62&&id<=71)return ActorVariable(reference,id-62,value);
    return false;
  }
  if(id>=5&&id<=11)value=EffectiveSpecial(id-5);
  else if(id>=32&&id<=45)value=EffectiveSkill(id-32);
  else if(id==18)value=DamageResistance(PlayerRef);
  else if(id==20)value=std::clamp((EffectiveSpecial(2)+catalog_->rules.radEnduranceOffset)*
                                 catalog_->rules.radEnduranceMult+AidModifier(id),0.f,100.f);
  else if(id==14)value=std::clamp(EffectiveSpecial(6)+AidModifier(14),0.f,100.f);
  else if(id==19||id==21||id==49||id==52||id==55||id==56)value=std::clamp(AidModifier(id),0.f,100.f);
  else if(id>=25&&id<=30)value=100-state_.bodyDamage[id-25];
  else if(id==54)value=state_.pipboy.radiation;
  else if(id==16)value=Health();else if(id==12)value=ActionPoints();
  else if(id==23)value=state_.karma;else if(id==46)value=float(InventoryWeight());else return false;
  return true;
}
bool Player::PermanentActorValue(uint32_t reference,uint32_t id,float& value) const {
  if(reference!=PlayerRef)return false;
  if(id>=5&&id<=11)value=state_.special[id-5];
  else if(id>=32&&id<=45)value=LevelSkillValue(id-32,state_.skills[id-32]);
  else return false;
  return true;
}
bool Player::ModifyActorValue(uint32_t reference,uint32_t id,int delta){
  if(reference!=PlayerRef)return false;
  if(id>=5&&id<=11){
    auto special=state_.special;
    special[id-5]=uint8_t(std::clamp(int(special[id-5])+delta,1,10));
    return SetPlayerAttributes(special,SkillsForSpecial(special));
  }
  if(id<32||id>45)return false;
  auto& skill=state_.skills[id-32];
  const auto next=uint8_t(std::clamp(int(skill)+delta,0,100));
  if(next!=skill){skill=next;++revision_;}
  return true;
}
float Player::HealthPercentage(uint32_t reference) const {
  const float health=ActorHealth(reference);if(health<0)return -1;
  if(reference==PlayerRef)return MaxHealth()>0?health/MaxHealth():0;
  const auto damage=state_.actorDamage.find(reference);const float maximum=health+(damage==state_.actorDamage.end()?0:damage->second);
  return maximum>0?health/maximum:0;
}
bool Player::ChangeActorValueDamage(uint32_t reference,uint32_t id,float amount,bool restore){
  if(!std::isfinite(amount)||amount<0)return false;
  if(reference!=PlayerRef){
    if(id!=16)return false;
    const float health=ActorHealth(reference);
    if(health<0)return false;
    if(!amount||!health)return true; // RestoreAV cannot resurrect an actor.
    const auto prior=state_.actorDamage.find(reference);
    if(restore){
      if(prior==state_.actorDamage.end())return true;
      if(prior->second<=amount)state_.actorDamage.erase(prior);
      else prior->second-=amount;
    }else{
      if(amount>=health){
        if(!KillActor(reference))return false;
        if(ActorKnockedOut(reference))return true; // KillActor recorded the health loss.
      }
      state_.actorDamage[reference]+=std::min(amount,health);
    }
    ++revision_;
    return true;
  }
  if(id==16)return restore?RestoreHealth(amount):DamageHealth(amount);
  if(id==12){if(restore)return RestoreActionPoints(amount);const float next=std::min(MaxActionPoints(),state_.apSpent+amount);if(next!=state_.apSpent){state_.apSpent=next;++revision_;}return true;}
  if(id!=54&&(id<25||id>30))return false;
  auto& damage=id==54?state_.pipboy.radiation:state_.bodyDamage[id-25];const float next=std::clamp(damage+(restore?-amount:amount),0.f,id==54?1000.f:100.f);
  if(next!=damage){damage=next;++revision_;}
  if(id==54){
    ClampAidResources();
    if(damage>=1000)DamageHealth(MaxHealth());
  }
  return true;
}
bool Player::DamageHealth(float amount) {
  if (!Amount(amount))
    return false;
  const float value = std::min(MaxHealth(), state_.healthDamage + amount);
  if (value != state_.healthDamage) {
    state_.healthDamage = value;
    ++revision_;
  }
  return true;
}
bool Player::RestoreHealth(float amount) {
  if (!Amount(amount))
    return false;
  const float value = std::max(0.0f, state_.healthDamage - amount);
  if (value != state_.healthDamage) {
    state_.healthDamage = value;
    ++revision_;
  }
  return true;
}
bool Player::SpendActionPoints(float amount) {
  if (!Amount(amount) || amount > ActionPoints())
    return false;
  state_.apSpent += amount;
  ++revision_;
  return true;
}
bool Player::RestoreActionPoints(float amount) {
  if (!Amount(amount))
    return false;
  const float value = std::max(0.0f, state_.apSpent - amount);
  if (value != state_.apSpent) {
    state_.apSpent = value;
    ++revision_;
  }
  return true;
}

bool Player::Save(const std::string &path, std::string &error) const {
  error.clear();
  Bytes payload;
  PutFloat(payload, state_.healthDamage);
  PutFloat(payload, state_.apSpent);
  Put64(payload, state_.nextStackId);
  Put32(payload, static_cast<uint32_t>(state_.inventory.size()));
  for (const auto &s : state_.inventory) {
    Put64(payload, s.id);
    Put32(payload, s.formId);
    Put32(payload, static_cast<uint32_t>(s.count));
    PutFloat(payload, s.condition);
    payload.push_back((s.equipped?1:0)|(s.equipmentLocked?2:0));
  }
  Put32(payload, catalog_->worldFingerprint);
  Put32(payload, static_cast<uint32_t>(state_.collected.size()));
  std::vector<uint32_t> collected(state_.collected.begin(),
                                  state_.collected.end());
  std::sort(collected.begin(), collected.end());
  for (auto id : collected)
    Put32(payload, id);
  Bytes bytes{'F', 'Q', 'P', 'S'};
  Put32(payload, catalog_->lootFingerprint);
  Put32(payload, static_cast<uint32_t>(state_.containers.size()));
  std::vector<uint32_t> containerIds;
  for (const auto &entry : state_.containers)
    containerIds.push_back(entry.first);
  std::sort(containerIds.begin(), containerIds.end());
  bool hasActorApparel = false;
  for (auto id : containerIds) {
    Put32(payload, id);
    const auto &contents = state_.containers.at(id);
    Put32(payload, static_cast<uint32_t>(contents.size()));
    for (const auto &stack : contents) {
      Put64(payload, stack.id);
      Put32(payload, stack.formId);
      const bool apparel = stack.equipped && catalog_->items.at(stack.formId).kind == ItemKind::Armour;
      hasActorApparel |= apparel;
      // v38 uses the unused high bit of the positive container stack count.
      Put32(payload, uint32_t(stack.count) | (apparel ? 0x80000000u : 0u));
      PutFloat(payload, stack.condition);
    }
  }
  Bytes pipboy;
  fo3pipdata::EncodeState(state_.pipboy, pipboy);
  Put32(payload, static_cast<uint32_t>(pipboy.size()));
  payload.insert(payload.end(), pipboy.begin(), pipboy.end());
  Put32(payload, 0x57504e35); // WPN5 extension; runtime IDs, not Bethesda forms.
  Put32(payload, state_.developmentWeaponGranted ? 1 : 0);
  std::vector<const Stack *> weapons;
  for (const auto &s : state_.inventory)
    if (catalog_->items.at(s.formId).kind == ItemKind::Weapon) weapons.push_back(&s);
  for (auto id : containerIds)
    for (const auto &s : state_.containers.at(id))
      if (catalog_->items.at(s.formId).kind == ItemKind::Weapon) weapons.push_back(&s);
  Put32(payload, static_cast<uint32_t>(weapons.size()));
  for (const auto *s : weapons) {
    Put64(payload, s->id);
    Put32(payload, s->loadedRounds | (s->needsAction ? 0x10000u : 0));
  }
  Put32(payload, static_cast<uint32_t>(state_.worldWeapons.size()));
  for (const auto &w : state_.worldWeapons) {
    Put64(payload, w.instance.id);
    Put32(payload, w.instance.formId);
    PutFloat(payload, w.instance.condition);
    // Non-weapon stacks have no magazine. Reuse that word for their count.
    Put32(payload, catalog_->items.at(w.instance.formId).kind==ItemKind::Weapon?
          w.instance.loadedRounds | (w.instance.needsAction ? 0x10000u : 0):uint32_t(w.instance.count));
    Put32(payload, w.pose.cell);
    Put32(payload, w.pose.world);
    for (float f : w.pose.position) PutFloat(payload, f);
    for (float f : w.pose.rotation) PutFloat(payload, f);
    for (float f : w.pose.velocity) PutFloat(payload, f);
    for (float f : w.pose.angularVelocity) PutFloat(payload, f);
  }
  Put32(payload,static_cast<uint32_t>(state_.actorDamage.size()));
  std::vector<uint32_t> damaged;
  for(const auto&e:state_.actorDamage)damaged.push_back(e.first);
  std::sort(damaged.begin(),damaged.end());
  for(auto id:damaged){Put32(payload,id);PutFloat(payload,state_.actorDamage.at(id));}
  Put32(payload,static_cast<uint32_t>(state_.actors.size()));
  std::vector<uint32_t> actorIds;for(const auto& e:state_.actors)actorIds.push_back(e.first);
  std::sort(actorIds.begin(),actorIds.end());
  for(auto id:actorIds){const auto& a=state_.actors.at(id);Put32(payload,id);
    for(auto v:{a.cell,a.world,a.package,a.sequence,a.hostile})Put32(payload,v);
    for(float v:a.position)PutFloat(payload,v);
    PutFloat(payload,a.yaw);Put64(payload,a.equippedWeapon);Put32(payload,(a.dead?1u:0u)|(a.alert?2u:0u)|(a.weaponLocked?4u:0u)|(a.revivedAuthoredCorpse?8u:0u));PutFloat(payload,a.packageWaitSeconds);
  }
  // v10: appended after v9 actor records. v1-v9 remain readable verbatim.
  PutFloat(payload,state_.gameHour);
  Put32(payload,state_.gameDaysPassed);
  Put32(payload,state_.gameYear);
  Put32(payload,state_.gameMonth);
  Put32(payload,state_.gameDay);
  // v12: karma and mutable quest-object flags; older FQPS saves remain readable.
  PutFloat(payload,state_.karma);
  Put32(payload,static_cast<uint32_t>(state_.questObjectFlags.size()));
  std::vector<uint32_t> questFlagIds;
  for(const auto& kv:state_.questObjectFlags)questFlagIds.push_back(kv.first);
  std::sort(questFlagIds.begin(),questFlagIds.end());
  for(uint32_t form:questFlagIds) {
    Put32(payload,form);
    payload.push_back(state_.questObjectFlags.at(form)?1u:0u);
  }
  // Stable stack IDs preserve explicit ownership through scripted inventory transfers.
  std::vector<const Stack*> ownedContents;
  for(uint32_t id:containerIds)for(const auto& stack:state_.containers.at(id))
    if(stack.ownership.explicitOwner)ownedContents.push_back(&stack);
  const auto ownedContainerCount=ownedContents.size();
  for(const auto& stack:state_.inventory)
    if(stack.ownership.explicitOwner)ownedContents.push_back(&stack);
  const bool hasPlayerOwnership=ownedContents.size()!=ownedContainerCount;
  Put32(payload,static_cast<uint32_t>(ownedContents.size()));
  for(const auto* stack:ownedContents){Put64(payload,stack->id);Put32(payload,stack->ownership.owner);
    Put32(payload,static_cast<uint32_t>(stack->ownership.rank));Put32(payload,stack->ownership.global);}
  // v14: sparse lock overlays, XP. Interrupted minigames have no overlay.
  Put32(payload,state_.experience);
  std::vector<uint32_t> lockIds;for(const auto& kv:state_.locks)lockIds.push_back(kv.first);
  std::sort(lockIds.begin(),lockIds.end());Put32(payload,uint32_t(lockIds.size()));
  for(auto id:lockIds){const auto& l=state_.locks.at(id);Put32(payload,id);
    payload.push_back(uint8_t(l.change));payload.push_back(l.level);
    payload.push_back(l.forceFailures);payload.push_back(l.rewarded?1:0);}
  // Optional RFE1 after the v14 lock tail. Empty overlays keep existing v14
  // bytes unchanged; older supported saves do not require this extension.
  const bool hasEquipmentLocks=std::any_of(state_.inventory.begin(),state_.inventory.end(),[](const Stack& stack){return stack.equipmentLocked;});
  std::map<uint64_t,const ItemScriptInstance*> itemScripts;
  auto collectScript=[&](const Stack& stack){if(stack.scriptInstance)itemScripts.emplace(stack.id,stack.scriptInstance.get());};
  for(const auto& stack:state_.inventory)collectScript(stack);
  for(const auto& container:state_.containers)for(const auto& stack:container.second)collectScript(stack);
  for(const auto& weapon:state_.worldWeapons)collectScript(weapon.instance);
  const bool hasRevivedCorpse=std::any_of(state_.actors.begin(),state_.actors.end(),[](const auto& entry){return entry.second.revivedAuthoredCorpse;});
  const bool hasMerchantLinks=!state_.merchantContainerOverrides.empty();
  const bool hasOwnershipChanges=hasMerchantLinks||!state_.ownerOverrides.empty();
  const bool hasActorOrders=hasOwnershipChanges||!state_.combatStyleOverrides.empty()||!state_.playerTeammates.empty();
  const bool seededShaders=!state_.magicShaders.empty();
  const bool hasAnimations=hasActorOrders||seededShaders||!scriptAnimations_.empty();
  const bool hasEffects=hasAnimations||!state_.placedBlastHits.empty()||!state_.placedEffects.empty()||!state_.magicShaders.empty();
  const bool hasPushes=hasEffects||!state_.ragdollPushes.empty();
  const bool hasKillers=hasPushes||!state_.actorKillers.empty();
  const bool hasIncapacity=hasKillers||!state_.actorKnockouts.empty()||!state_.unconsciousActors.empty()||!state_.ghostActors.empty();
  const bool hasItemScriptSection=hasIncapacity||hasRevivedCorpse||!itemScripts.empty();
  const bool hasObjectDamage=hasItemScriptSection||hasEquipmentLocks||hasPlayerOwnership||!state_.objectDamage.empty();
  const bool hasLimbs=hasObjectDamage||hasActorApparel||!state_.actorLimbDamage.empty();
  const bool hasAid=hasLimbs||!state_.activeAid.empty()||!state_.addictions.empty();
  const bool hasAppearance=hasAid||state_.appearance.race||state_.appearanceDraft.race;
  const bool hasTags=hasAppearance||state_.scriptRandom||!scriptPrompts_.empty()||!scriptButtons_.empty()||state_.tagMenuOwner||std::any_of(state_.taggedSkills.begin(),state_.taggedSkills.end(),[](auto skill){return skill!=255;});
  if(!fo3tags::Valid(state_)||(state_.tagMenuOwner&&((!catalog_->pipboy.quests.count(state_.tagMenuOwner)&&!catalog_->references.count(state_.tagMenuOwner))||state_.movie.owner||state_.nameMenuOwner||state_.specialMenuOwner||state_.appearanceMenuOwner))){error="Invalid tag skills state";return false;}
  const bool hasTalking=hasTags||!state_.talkingActivators.empty()||!state_.dailyPackages.empty();
  const bool hasCrime=hasTalking||!state_.ignoredCrimeActors.empty();
  const bool hasLife=hasCrime||state_.playerScale!=1||state_.playerRace||state_.playerToddler||state_.autoDisplayObjectives||state_.movie.serial;
  const bool hasMenus=hasLife||state_.appearanceMenuOwner||state_.specialMenuOwner;
  const bool hasIdentity=hasMenus||state_.playerSex!=2||!state_.playerName.empty()||state_.nameMenuOwner||!state_.nameDraft.empty();
  const bool hasNewGame=hasIdentity||state_.noActivationSound||state_.inCharGen||state_.locationSpecificLoadScreens||state_.playerMove.marker;
  const bool hasFactionRanks=hasNewGame||!state_.actorFactions.empty()||!state_.actorPackageEvents.empty();
  const bool hasBodyDamage=hasFactionRanks||state_.disabledControls||!state_.restrainedActors.empty()||std::any_of(state_.bodyDamage.begin(),state_.bodyDamage.end(),[](float v){return v!=0;});
  const bool hasCorpsePoses=hasBodyDamage||std::any_of(state_.actors.begin(),state_.actors.end(),[](const auto& a){return bool(a.second.corpse);});
  const bool hasDailyInfos=hasCorpsePoses||!state_.dailySaidInfos.empty();
  const bool hasScriptPackages=hasDailyInfos||!state_.scriptPackages.empty();
  const bool hasScriptOverrides=hasScriptPackages||!state_.actorAIValues.empty()||!state_.questScriptDelays.empty()||!state_.factionRelations.empty()||!state_.essentialFlags.empty();
  const bool hasActorVariables=!state_.actorVariables.empty()||!state_.actorSpawnLevels.empty()||hasScriptOverrides;
  const bool hasDoorStates=!state_.doorStates.empty()||hasActorVariables;
  const bool hasDebugPoints=state_.debugPerkPoints!=0;
  const bool hasLevelAdvancement=state_.level!=catalog_->initial.level||hasDebugPoints||hasDoorStates;
  // v18 retains all v17 tails, even empty ones, before LVP1.
  const bool hasCompletionState=!state_.cellNameMessages.empty()||
      !state_.achievements.empty()||hasLevelAdvancement;
  const bool hasMerchantVisits=hasCompletionState||!state_.merchantVisits.empty()||!state_.actorDispositionModifiers.empty();
  const bool hasPlayerAttributeOverrides=state_.special!=catalog_->initial.special ||
      state_.skills!=catalog_->initial.skills;
  // An overriding v15 save requires RFE1 (including the empty case) before
  // PST1. Unmodified characters retain v14, including synthetic test actors.
  if(hasMerchantVisits||hasPlayerAttributeOverrides||!state_.referenceEnabled.empty()) {
    if(state_.referenceEnabled.size()>100000){error="Too many reference overrides";return false;}
    std::vector<uint32_t> ids;
    for(const auto& entry:state_.referenceEnabled){
      const auto ref=catalog_->references.find(entry.first);
      if(ref==catalog_->references.end()||(ref->second.flags&0x20)||catalog_->enableParents.count(entry.first)){
        error="Invalid reference override";return false;
      }
      ids.push_back(entry.first);
    }
    std::sort(ids.begin(),ids.end());Put32(payload,0x31454652);Put32(payload,uint32_t(ids.size()));
    for(auto id:ids){Put32(payload,id);payload.push_back(state_.referenceEnabled.at(id)?1:0);}
  }
  // v15: player stats are save-owned overrides. Earlier saves inherit original
  // Fallout3.esm NPC_ 00000007 values. Do not mutate the ESM catalogue.
  if(hasMerchantVisits||hasPlayerAttributeOverrides){
    if(std::any_of(state_.special.begin(),state_.special.end(),[](uint8_t v){return v<1||v>10;})||
       std::any_of(state_.skills.begin(),state_.skills.end(),[](uint8_t v){return v>100;})){
      error="Invalid player attributes";return false;
    }
    Put32(payload,0x31545350); // PST1: 7 SPECIAL bytes, 14 base skill bytes.
    payload.insert(payload.end(),state_.special.begin(),state_.special.end());
    payload.insert(payload.end(),state_.skills.begin(),state_.skills.end());
  }
  if(hasMerchantVisits){
    if(state_.merchantVisits.size()>10000){error="Too many merchant visits";return false;}
    Put32(payload,0x31524d42); // BMR1: last observed game time for merchant storage.
    std::vector<uint32_t> refs;for(const auto& visit:state_.merchantVisits)refs.push_back(visit.first);
    std::sort(refs.begin(),refs.end());Put32(payload,uint32_t(refs.size()));
    for(auto ref:refs){const auto& visit=state_.merchantVisits.at(ref);
      const auto placed=catalog_->references.find(ref);
      if(placed==catalog_->references.end()||!catalog_->containers.count(placed->second.base)||
         !state_.containers.count(ref)||!std::isfinite(visit.hour)||visit.hour<0||visit.hour>=24||
         visit.day>state_.gameDaysPassed||(visit.day==state_.gameDaysPassed&&visit.hour>state_.gameHour)){
        error="Invalid merchant visit";return false;}
      Put32(payload,ref);Put32(payload,visit.day);PutFloat(payload,visit.hour);
    }
  }
  if(hasMerchantVisits){
    if(state_.actorDispositionModifiers.size()>10000){error="Too many disposition modifiers";return false;}
    Put32(payload,0x31524442); // BDR1: authored ModDisposition instance deltas.
    std::vector<uint32_t> refs;for(const auto& entry:state_.actorDispositionModifiers)refs.push_back(entry.first);
    std::sort(refs.begin(),refs.end());Put32(payload,uint32_t(refs.size()));
    for(auto id:refs){const auto actor=catalog_->references.find(id);
      if(actor==catalog_->references.end()||!catalog_->pipboy.dialogueActors.count(actor->second.base)){
        error="Invalid disposition actor";return false;}
      Put32(payload,id);Put32(payload,uint32_t(state_.actorDispositionModifiers.at(id)));
    }
  }
  if(hasCompletionState){
    if(state_.cellNameMessages.size()>10000||state_.achievements.size()>256){error="Too many completion overrides";return false;}
    Put32(payload,0x314E4D43);Put32(payload,uint32_t(state_.cellNameMessages.size())); // CMN1
    std::vector<uint32_t> cells;for(const auto& e:state_.cellNameMessages)cells.push_back(e.first);
    std::sort(cells.begin(),cells.end());
    for(auto cell:cells){const auto message=state_.cellNameMessages.at(cell);
      if(!catalog_->cellOwnership.count(cell)||!catalog_->pipboy.messages.count(message)||catalog_->pipboy.messages.at(message).title.empty()){error="Invalid cell name override";return false;}
      Put32(payload,cell);Put32(payload,message);
    }
    std::vector<uint32_t> achievements(state_.achievements.begin(),state_.achievements.end());
    std::sort(achievements.begin(),achievements.end());Put32(payload,uint32_t(achievements.size()));
    for(auto id:achievements){if(id>255){error="Invalid achievement";return false;}Put32(payload,id);}
  }
  if(hasLevelAdvancement){
    if(state_.level<catalog_->initial.level||
       state_.level>fo3experience::BaseGameLevelCap||
       state_.experience<fo3experience::ThresholdForLevel(
           state_.level,catalog_->xpBumpBase)){
      error="Invalid committed level";return false;
    }
    Put32(payload,0x3150564c); // LVP1: committed level, after all v17 tails.
    Put32(payload,state_.level);
  }
  if(hasDebugPoints||hasDoorStates){
    if(state_.debugPerkPoints>1000){error="Invalid debug perk budget";return false;}
    Put32(payload,0x31504244);Put32(payload,state_.debugPerkPoints); // DBP1
  }
  if(hasDoorStates){
    if(state_.doorStates.size()>100000){error="Too many door states";return false;}
    Put32(payload,0x31535244);Put32(payload,uint32_t(state_.doorStates.size())); // DRS1
    std::vector<uint32_t> ids;for(const auto& door:state_.doorStates)ids.push_back(door.first);std::sort(ids.begin(),ids.end());
    for(auto id:ids){const auto r=catalog_->references.find(id);if(r==catalog_->references.end()||!r->second.valid||!catalog_->HasOpenState(r->second.base)){error="Invalid door state";return false;}
      Put32(payload,id);payload.push_back(state_.doorStates.at(id)?1:0);}
  }
  if(hasActorVariables){
    Put32(payload,0x31564141);Put32(payload,uint32_t(state_.actorVariables.size())); // AAV1
    std::vector<uint32_t> ids;for(const auto& entry:state_.actorVariables)ids.push_back(entry.first);std::sort(ids.begin(),ids.end());
    for(auto id:ids){if(!catalog_->actorPlacements.count(id)){error="Invalid actor values reference";return false;}
      Put32(payload,id);for(float v:state_.actorVariables.at(id)){if(!std::isfinite(v)){error="Invalid actor value";return false;}PutFloat(payload,v);}}
  }
  if(hasActorVariables){
    std::vector<uint32_t> ids;for(const auto& e:state_.actorSpawnLevels)ids.push_back(e.first);std::sort(ids.begin(),ids.end());
    Put32(payload,uint32_t(ids.size()));for(auto id:ids){Put32(payload,id);Put32(payload,state_.actorSpawnLevels.at(id));}
    std::vector<uint64_t> keys;for(const auto& e:state_.actorTemplateChoices)keys.push_back(e.first);std::sort(keys.begin(),keys.end());
    Put32(payload,uint32_t(keys.size()));for(auto key:keys){Put64(payload,key);Put32(payload,state_.actorTemplateChoices.at(key));}
  }
  if(hasScriptOverrides){
    Put32(payload,0x3149414E);Put32(payload,uint32_t(state_.actorAIValues.size())); // NAI1
    std::vector<uint64_t> keys;for(const auto& entry:state_.actorAIValues)keys.push_back(entry.first);std::sort(keys.begin(),keys.end());
    for(auto key:keys){const auto av=uint32_t(key);const float value=state_.actorAIValues.at(key);
      if(!catalog_->actorPlacements.count(uint32_t(key>>32))||!std::isfinite(value)||std::floor(value)!=value||value<0||value>fo3av::AIMax(av)){error="Invalid AI actor value";return false;}
      Put64(payload,key);PutFloat(payload,value);}
  }
  if(hasScriptOverrides){
    Put32(payload,0x314C4451);Put32(payload,uint32_t(state_.questScriptDelays.size())); // QDL1
    std::vector<uint32_t> ids;for(const auto& entry:state_.questScriptDelays)ids.push_back(entry.first);std::sort(ids.begin(),ids.end());
    for(auto id:ids){const float value=state_.questScriptDelays.at(id);
      if(!catalog_->pipboy.quests.count(id)||!std::isfinite(value)||value<0){error="Invalid quest delay";return false;}
      Put32(payload,id);PutFloat(payload,value);}
  }
  if(hasScriptOverrides){
    Put32(payload,0x31434146);Put32(payload,uint32_t(state_.factionRelations.size())); // FAC1
    std::vector<uint64_t> keys;for(const auto& entry:state_.factionRelations)keys.push_back(entry.first);std::sort(keys.begin(),keys.end());
    for(auto key:keys){const auto value=state_.factionRelations.at(key);
      if(!catalog_->factionFlags.count(uint32_t(key>>32))||!catalog_->factionFlags.count(uint32_t(key))||value>3){error="Invalid faction relation";return false;}
      Put64(payload,key);payload.push_back(value);}
    Put32(payload,0x31535345);Put32(payload,uint32_t(state_.essentialFlags.size())); // ESS1
    std::vector<uint32_t> ids;for(const auto& entry:state_.essentialFlags)ids.push_back(entry.first);std::sort(ids.begin(),ids.end());
    for(auto id:ids){if(!catalog_->weapons.actors.count(id)){error="Invalid essential actor base";return false;}Put32(payload,id);payload.push_back(state_.essentialFlags.at(id)?1:0);}
  }
  if(hasScriptPackages){
    Put32(payload,0x314B5053);Put32(payload,uint32_t(state_.scriptPackages.size())); // SPK1
    std::vector<uint32_t> refs;for(const auto& row:state_.scriptPackages)refs.push_back(row.first);std::sort(refs.begin(),refs.end());
    for(auto ref:refs){const auto& packages=state_.scriptPackages.at(ref);
      if((ref!=PlayerRef&&!catalog_->actorPlacements.count(ref))||packages.size()>128){error="Invalid script package owner/count";return false;}
      Put32(payload,ref);Put32(payload,uint32_t(packages.size()));std::unordered_set<uint32_t> seen;
      for(auto id:packages){if(!catalog_->pipboy.packages.count(id)||!seen.insert(id).second){error="Invalid script package";return false;}Put32(payload,id);}
    }
  }
  if(hasDailyInfos){
    std::unordered_set<uint32_t> valid;for(const auto& topic:catalog_->pipboy.topics)for(const auto& info:topic.second)if(info.flags2&1u)valid.insert(info.id);
    Put32(payload,0x31494144);Put32(payload,uint32_t(state_.dailySaidInfos.size())); // DAI1
    std::vector<uint64_t> keys;for(const auto& row:state_.dailySaidInfos)keys.push_back(row.first);std::sort(keys.begin(),keys.end());
    const double now=double(state_.gameDaysPassed)+state_.gameHour/24.;
    for(auto key:keys){const float time=state_.dailySaidInfos.at(key);
      if(!catalog_->pipboy.referenceScripts.count(uint32_t(key>>32))||!valid.count(uint32_t(key))||!std::isfinite(time)||time<0||time>now+1e-5){error="Invalid daily INFO history";return false;}
      Put64(payload,key);PutFloat(payload,time);}
  }
  if(hasCorpsePoses){
    Put32(payload,0x31504752);uint32_t count=0;for(const auto& a:state_.actors)if(a.second.corpse)++count;Put32(payload,count);
    std::vector<uint32_t> refs;for(const auto& a:state_.actors)if(a.second.corpse)refs.push_back(a.first);std::sort(refs.begin(),refs.end());
    auto string=[&](const std::string& v){Put32(payload,uint32_t(v.size()));payload.insert(payload.end(),v.begin(),v.end());};
    for(auto ref:refs){const auto& a=state_.actors.at(ref);const auto& corpse=*a.corpse;
      if(!a.dead||!ValidCorpsePose(corpse)){error="Invalid corpse pose";return false;}
      Put32(payload,ref);string(corpse.model);Put32(payload,corpse.sleeping);Put32(payload,uint32_t(corpse.bones.size()));
      for(const auto& bone:corpse.bones){string(bone.name);for(float v:bone.global)PutFloat(payload,v);for(float v:bone.linear)PutFloat(payload,v);for(float v:bone.angular)PutFloat(payload,v);}
    }
  }
  if(hasBodyDamage){Put32(payload,0x31564442);for(float v:state_.bodyDamage)PutFloat(payload,v);Put32(payload,state_.disabledControls);
    std::vector<uint32_t> refs(state_.restrainedActors.begin(),state_.restrainedActors.end());std::sort(refs.begin(),refs.end());Put32(payload,uint32_t(refs.size()));for(auto id:refs)Put32(payload,id);
  }
  if(hasFactionRanks){
    if(state_.actorFactions.size()>10000){error="Too many faction membership owners";return false;}
    Put32(payload,0x314B5246);Put32(payload,uint32_t(state_.actorFactions.size())); // FRK1
    std::vector<uint32_t> refs;for(const auto& row:state_.actorFactions)refs.push_back(row.first);std::sort(refs.begin(),refs.end());
    for(auto ref:refs){const auto& ranks=state_.actorFactions.at(ref);
      if((ref!=PlayerRef&&!catalog_->actorPlacements.count(ref))||ranks.size()>1000){error="Invalid faction membership owner/count";return false;}
      Put32(payload,ref);Put32(payload,uint32_t(ranks.size()));
      std::vector<uint32_t> factions;for(const auto& row:ranks)factions.push_back(row.first);std::sort(factions.begin(),factions.end());
      for(auto faction:factions){const auto rank=ranks.at(faction);if(!catalog_->factionFlags.count(faction)||rank<-1){error="Invalid faction membership";return false;}Put32(payload,faction);payload.push_back(uint8_t(rank));}
    }
  }
  if(hasFactionRanks){
    if(state_.actorPackageEvents.size()>10000){error="Too many package event owners";return false;}
    Put32(payload,0x31564550);Put32(payload,uint32_t(state_.actorPackageEvents.size())); // PEV1
    std::vector<uint32_t> refs;for(const auto& row:state_.actorPackageEvents)refs.push_back(row.first);std::sort(refs.begin(),refs.end());
    for(auto ref:refs){const auto& event=state_.actorPackageEvents.at(ref);
      if(!catalog_->actorPlacements.count(ref)||(event.first&&!catalog_->pipboy.packages.count(event.first))){error="Invalid package event owner/package";return false;}
      Put32(payload,ref);Put32(payload,event.first);payload.push_back(event.second?1:0);
    }
  }
  if(hasNewGame){
    const auto& m=state_.playerMove;
    if(m.marker&&(!catalog_->pipboy.targets.count(m.marker)||!m.cell||
       !std::all_of(m.position.begin(),m.position.end(),[](float v){return std::isfinite(v);})||
       !std::all_of(m.rotation.begin(),m.rotation.end(),[](float v){return std::isfinite(v);}))) {error="Invalid player MoveTo state";return false;}
    Put32(payload,0x31474E43); // CNG1
    Put32(payload,uint32_t(state_.inCharGen)|(uint32_t(state_.locationSpecificLoadScreens)<<1)|(uint32_t(m.pending)<<2));
    Put32(payload,m.marker);Put32(payload,m.cell);Put32(payload,m.world);Put32(payload,state_.noActivationSound);
    for(auto v:m.position)PutFloat(payload,v);
    for(auto v:m.rotation)PutFloat(payload,v);
  }
  if(hasIdentity){
    if(state_.playerSex>2||!ValidNameDraft(state_.playerName)||!ValidNameDraft(state_.nameDraft)||
       (!state_.nameMenuOwner&&!state_.nameDraft.empty())||
       (state_.nameMenuOwner&&!catalog_->pipboy.quests.count(state_.nameMenuOwner)&&!catalog_->references.count(state_.nameMenuOwner))){error="Invalid player identity";return false;}
    Put32(payload,0x314E4449); // IDN1
    Put32(payload,state_.playerSex);Put32(payload,state_.nameMenuOwner);
    Put32(payload,uint32_t(state_.playerName.size()));payload.insert(payload.end(),state_.playerName.begin(),state_.playerName.end());
    Put32(payload,uint32_t(state_.nameDraft.size()));payload.insert(payload.end(),state_.nameDraft.begin(),state_.nameDraft.end());
  }
  if(hasMenus){
    auto validOwner=[&](uint32_t owner){return !owner||catalog_->pipboy.quests.count(owner)||catalog_->references.count(owner);};
    unsigned used=0;for(auto value:state_.specialDraft)used+=value;
    if(!validOwner(state_.appearanceMenuOwner)||!validOwner(state_.specialMenuOwner)||state_.nameMenuOwner||
       (state_.specialMenuOwner&&(state_.appearanceMenuOwner||state_.specialMenuTotal<7||state_.specialMenuTotal>70||used>state_.specialMenuTotal||std::any_of(state_.specialDraft.begin(),state_.specialDraft.end(),[](auto v){return v<1||v>10;})))||
       (!state_.specialMenuOwner&&(used||state_.specialMenuTotal))){error="Invalid character menu state";return false;}
    Put32(payload,0x31495543); // CUI1
    Put32(payload,state_.appearanceMenuOwner);Put32(payload,state_.specialMenuOwner);Put32(payload,state_.specialMenuTotal|(state_.additionalSpecial?0x80000000u:0u));
    for(auto value:state_.specialDraft)Put32(payload,value);
  }
  if(hasLife){
    const auto& movie=state_.movie;
    if(!fo3scale::Valid(state_.playerScale)||(state_.playerRace&&!catalog_->pipboy.raceAges.count(state_.playerRace))||movie.flags>15||
       (movie.owner&&(state_.nameMenuOwner||state_.tagMenuOwner||state_.specialMenuOwner||state_.appearanceMenuOwner||!movie.serial||!fo3movie::ValidPath(movie.path)||(!catalog_->pipboy.quests.count(movie.owner)&&!catalog_->references.count(movie.owner))))||(!movie.owner&&!movie.path.empty())){error="Invalid player lifecycle state";return false;}
    Put32(payload,0x31415453); // STA1
    Put32(payload,uint32_t(state_.playerToddler)|(uint32_t(state_.autoDisplayObjectives)<<1));PutFloat(payload,state_.playerScale);Put32(payload,state_.playerRace);
    Put64(payload,movie.serial);Put32(payload,movie.owner);Put32(payload,movie.flags);Put32(payload,uint32_t(movie.path.size()));payload.insert(payload.end(),movie.path.begin(),movie.path.end());
  }
  if(hasCrime){
    if(state_.ignoredCrimeActors.size()>10000){error="Too many crime-ignore actors";return false;}
    Put32(payload,0x31524349);Put32(payload,uint32_t(state_.ignoredCrimeActors.size())); // ICR1
    std::vector<uint32_t> refs(state_.ignoredCrimeActors.begin(),state_.ignoredCrimeActors.end());std::sort(refs.begin(),refs.end());
    for(uint32_t ref:refs){if(ref!=PlayerRef&&!catalog_->actorPlacements.count(ref)){error="Invalid crime-ignore actor";return false;}Put32(payload,ref);}
  }
  if(hasTalking){
    if(state_.talkingActivators.size()>10000){error="Too many talking activators";return false;}
    Put32(payload,0x31504154);Put32(payload,uint32_t(state_.talkingActivators.size())); // TAP1
    std::vector<std::pair<uint32_t,uint32_t>> bindings(state_.talkingActivators.begin(),state_.talkingActivators.end());std::sort(bindings.begin(),bindings.end());
    for(const auto& binding:bindings){if(!binding.second||!TalkingBinding(*catalog_,binding.first,binding.second)){error="Invalid talking activator binding";return false;}Put32(payload,binding.first);Put32(payload,binding.second);}
    if(state_.dailyPackages.size()>100000){error="Too many daily packages";return false;}
    Put32(payload,0x3144504f);Put32(payload,uint32_t(state_.dailyPackages.size())); // OPD1
    std::vector<std::pair<uint64_t,double>> starts(state_.dailyPackages.begin(),state_.dailyPackages.end());std::sort(starts.begin(),starts.end());
    for(const auto& start:starts){
      const auto definition=catalog_->pipboy.packages.find(uint32_t(start.first));
      if(!catalog_->actorPlacements.count(uint32_t(start.first>>32))||definition==catalog_->pipboy.packages.end()||!(definition->second.flags&0x400u)||!std::isfinite(start.second)||start.second<0){error="Invalid daily package history";return false;}
      uint64_t bits;std::memcpy(&bits,&start.second,8);Put64(payload,start.first);Put64(payload,bits);
    }
  }
  if(hasTags){
    Put32(payload,0x31534754); // TGS1
    payload.insert(payload.end(),state_.taggedSkills.begin(),state_.taggedSkills.end());
    payload.insert(payload.end(),state_.tagBonuses.begin(),state_.tagBonuses.end());
    Put32(payload,state_.tagMenuOwner);Put32(payload,state_.tagMenuTotal|(state_.additionalTags?0x80000000u:0u));Put32(payload,state_.tagDraft);
    Put32(payload,0x31474e52);Put64(payload,state_.scriptRandom); // RNG1
    if(scriptPrompts_.size()>16||scriptButtons_.size()>10000){error="Too many script prompts/buttons";return false;}
    Put32(payload,0x31504d53);Put32(payload,uint32_t(scriptPrompts_.size())); // SMP1
    for(const auto& prompt:scriptPrompts_){
      ScriptMessage verified;
      if((!catalog_->pipboy.quests.count(prompt.owner)&&!catalog_->references.count(prompt.owner))||!MakeScriptMessage(prompt.form,prompt.argument,prompt.hasArgument,prompt.owner,verified)||verified.buttons.empty()){error="Invalid script prompt";return false;}
      Put32(payload,prompt.form);Put32(payload,prompt.owner);PutFloat(payload,prompt.argument);Put32(payload,prompt.hasArgument?1:0);
    }
    Put32(payload,0x31424d53);Put32(payload,uint32_t(scriptButtons_.size())); // SMB1
    std::vector<std::pair<uint32_t,int>> buttons(scriptButtons_.begin(),scriptButtons_.end());std::sort(buttons.begin(),buttons.end());
    for(const auto& button:buttons){if((!catalog_->pipboy.quests.count(button.first)&&!catalog_->references.count(button.first))||button.second<0||button.second>31){error="Invalid script button";return false;}Put32(payload,button.first);Put32(payload,uint32_t(button.second));}

  }
  if(hasAppearance){
    if((state_.appearance.race&&!catalog_->pipboy.appearance.Valid(state_.appearance,PlayerFemale()))||
       (state_.appearanceDraft.race&&(!state_.appearanceMenuOwner||
           !catalog_->pipboy.appearance.Valid(state_.appearanceDraft,PlayerFemale())))){
      error="Invalid player appearance";return false;
    }
    Put32(payload,0x31505041); // APP1
    for(const auto* a:{&state_.appearance,&state_.appearanceDraft}){
      for(uint32_t value:{a->race,a->preset,a->hair,a->eyes,a->beard})Put32(payload,value);
      payload.insert(payload.end(),a->color.begin(),a->color.end());
      for(int value:a->adjustments)payload.push_back(uint8_t(value+10));
    }
  }
  if(hasAid){
    if(!ValidateAidState(state_)){error="Invalid active Aid state";return false;}
    Put32(payload,0x31444941); // AID1
    Put32(payload,uint32_t(state_.activeAid.size()));
    for(const auto& effect:state_.activeAid){
      Put32(payload,effect.source);Put32(payload,effect.index);
      PutFloat(payload,effect.magnitude);
      uint64_t time;std::memcpy(&time,&effect.remaining,sizeof(time));Put64(payload,time);
    }
    std::vector<uint32_t> addictions(state_.addictions.begin(),state_.addictions.end());
    std::sort(addictions.begin(),addictions.end());
    Put32(payload,uint32_t(addictions.size()));
    for(auto spell:addictions)Put32(payload,spell);
  }
  if(hasLimbs){
    if(state_.actorLimbDamage.size()>150000){error="Too many damaged limbs";return false;}
    Put32(payload,0x314d424c); // LBM1
    std::vector<std::pair<uint64_t,float>> limbs(state_.actorLimbDamage.begin(),state_.actorLimbDamage.end());
    std::sort(limbs.begin(),limbs.end());
    Put32(payload,uint32_t(limbs.size()));
    for(const auto& limb:limbs){
      if(!catalog_->actorPlacements.count(uint32_t(limb.first>>32))||uint32_t(limb.first)>=14||
         !std::isfinite(limb.second)||limb.second<=0||limb.second>1){error="Invalid damaged limb";return false;}
      Put64(payload,limb.first);PutFloat(payload,limb.second);
    }
  }
  if(hasObjectDamage){
    std::vector<std::pair<uint32_t,float>> damage(state_.objectDamage.begin(),state_.objectDamage.end());
    std::sort(damage.begin(),damage.end());Put32(payload,0x314a424f); // OBJ1
    Put32(payload,uint32_t(damage.size()));
    for(const auto& object:damage){Put32(payload,object.first);PutFloat(payload,object.second);}
  }
  if(hasItemScriptSection){
    Put32(payload,0x31534949); // IIS1, locals belong to an individual inventory instance.
    Put32(payload,uint32_t(itemScripts.size()));
    for(const auto& [id,instance]:itemScripts){
      Put64(payload,id);Put32(payload,instance->reference);
      Put32(payload,uint32_t(instance->numbers.size()));Put32(payload,uint32_t(instance->references.size()));
      for(const auto& [slot,value]:instance->numbers){Put32(payload,slot);PutFloat(payload,value);}
      for(const auto& [slot,value]:instance->references){Put32(payload,slot);Put32(payload,value);}
    }
  }
  if(hasIncapacity){
    Put32(payload,0x31434e49); // INC1
    std::vector<uint32_t> forced(state_.unconsciousActors.begin(),state_.unconsciousActors.end());
    std::sort(forced.begin(),forced.end());Put32(payload,uint32_t(forced.size()));
    for(auto ref:forced)Put32(payload,ref);
    std::vector<uint32_t> ghosts(state_.ghostActors.begin(),state_.ghostActors.end());
    std::sort(ghosts.begin(),ghosts.end());Put32(payload,uint32_t(ghosts.size()));
    for(auto ref:ghosts)Put32(payload,ref);
    std::map<uint32_t,float> timed(state_.actorKnockouts.begin(),state_.actorKnockouts.end());
    Put32(payload,uint32_t(timed.size()));
    for(const auto& [ref,remaining]:timed){Put32(payload,ref);PutFloat(payload,remaining);}
  }
  if(hasKillers){
    Put32(payload,0x31524c4b); // KLR1
    std::map<uint32_t,uint32_t> killers(state_.actorKillers.begin(),state_.actorKillers.end());
    Put32(payload,uint32_t(killers.size()));
    for(const auto& [victim,killer]:killers){Put32(payload,victim);Put32(payload,killer);}
  }
  if(hasPushes){
    Put32(payload,0x31485350); // PSH1
    Put32(payload,uint32_t(state_.ragdollPushes.size()));
    for(const auto& [reference,pushes]:state_.ragdollPushes){
      Put32(payload,reference);Put32(payload,uint32_t(pushes.size()));
      for(const auto& push:pushes){
        for(float v:push.originOffset)PutFloat(payload,v);
        PutFloat(payload,push.speed);
      }
    }
  }
  if(hasEffects){
    Put32(payload,0x31584645); // EFX1
    Put32(payload,uint32_t(state_.magicShaders.size()));
    for(const auto& [key,playback]:state_.magicShaders){
      Put32(payload,key.first);Put32(payload,key.second);PutFloat(payload,playback.elapsed);PutFloat(payload,playback.duration);
      Put32(payload,playback.variantSeed);
    }
    Put32(payload,uint32_t(state_.placedEffects.size()));
    for(const auto& effect:state_.placedEffects){
      Put32(payload,effect.target);Put32(payload,effect.enchantment);Put32(payload,effect.index);
      PutFloat(payload,effect.remaining);PutFloat(payload,effect.magnitude);
    }
    Put32(payload,uint32_t(state_.placedBlastHits.size()));
    for(const auto& hit:state_.placedBlastHits){
      Put32(payload,hit.explosion);Put32(payload,hit.target);PutFloat(payload,hit.distance);
    }
  }
  if(hasAnimations){
    Put32(payload,0x314d4e41); // ANM1
    Put32(payload,uint32_t(scriptAnimations_.size()));
    for(const auto& [reference,run]:scriptAnimations_){
      Put32(payload,reference);
      const double elapsed=std::max(0.,scriptRuntimeSeconds_-run.started);
      const double phase=run.loop?elapsed:std::min(elapsed,run.duration);
      for(double value:{phase,run.duration}){
        uint64_t bits;std::memcpy(&bits,&value,8);Put64(payload,bits);
      }
      payload.push_back(run.loop);
      Put32(payload,uint32_t(run.group.size()));
      payload.insert(payload.end(),run.group.begin(),run.group.end());
    }
  }
  if(hasActorOrders){
    Put32(payload,0x31524f41); // AOR1
    Put32(payload,uint32_t(state_.combatStyleOverrides.size()));
    for(const auto& [actor,style]:state_.combatStyleOverrides){Put32(payload,actor);Put32(payload,style);}
    Put32(payload,uint32_t(state_.playerTeammates.size()));
    for(uint32_t actor:state_.playerTeammates)Put32(payload,actor);
  }
  if(hasOwnershipChanges){
    Put32(payload,0x314e574f); // OWN1
    Put32(payload,uint32_t(state_.ownerOverrides.size()));
    for(const auto& [target,owner]:state_.ownerOverrides){Put32(payload,target);Put32(payload,owner);}
  }
  if(hasMerchantLinks){
    Put32(payload,0x3143524d); // MRC1
    Put32(payload,uint32_t(state_.merchantContainerOverrides.size()));
    for(const auto& [actor,chest]:state_.merchantContainerOverrides){Put32(payload,actor);Put32(payload,chest);}
  }
  Put32(bytes, hasMerchantLinks ? 52 : hasOwnershipChanges ? 51 : hasActorOrders ? 50 : seededShaders ? 49 : hasAnimations ? 48 : hasEffects ? 47 : hasPushes ? 46 : hasKillers ? 45 : hasIncapacity ? 44 : hasRevivedCorpse ? 43 : hasItemScriptSection ? 42 : hasEquipmentLocks ? 41 : hasPlayerOwnership ? 40 : hasObjectDamage ? 39 : hasActorApparel ? 38 : hasLimbs ? 37 : hasAid ? 36 : hasAppearance ? 35 : hasTags ? 34 : hasTalking ? 33 : hasCrime ? 32 : hasLife ? 31 : hasMenus ? 30 : hasIdentity ? 29 : hasNewGame ? 28 : hasFactionRanks ? 27 : hasBodyDamage ? 26 : hasCorpsePoses ? 25 : hasDailyInfos ? 24 : hasScriptPackages ? 23 : hasScriptOverrides ? 22 : hasActorVariables ? 21 : hasDoorStates ? 20 : hasDebugPoints ? 19 : hasLevelAdvancement ? 18 : hasCompletionState ? 17 :
      hasMerchantVisits ? 16 : hasPlayerAttributeOverrides ? 15 : 14);
  Put32(bytes, catalog_->fingerprint);
  Put32(bytes, static_cast<uint32_t>(payload.size()));
  Put32(bytes, Crc(payload));
  bytes.insert(bytes.end(), payload.begin(), payload.end());
  const auto tmp = path + ".tmp";
  const auto slash = path.find_last_of('/');
  const std::string directory =
      slash == std::string::npos ? "."
                                 : (slash == 0 ? "/" : path.substr(0, slash));
  const int directoryFd = open(directory.c_str(), O_RDONLY | O_DIRECTORY);
  if (directoryFd < 0) {
    error = "Cannot open player save directory";
    return false;
  }
  FILE *f = std::fopen(tmp.c_str(), "wb");
  if (!f) {
    close(directoryFd);
    error = "Cannot open temporary player save";
    return false;
  }
  bool ok = std::fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size();
  if (ok)
    ok = std::fflush(f) == 0;
  if (ok)
    ok = fsync(fileno(f)) == 0;
  if (std::fclose(f) != 0)
    ok = false;
  if (ok)
    ok = std::rename(tmp.c_str(), path.c_str()) == 0;
  if (!ok) {
    std::remove(tmp.c_str());
    error = "Cannot commit player save; existing save retained";
  }
  if (ok && fsync(directoryFd) != 0) {
    ok = false;
    error = "Player save committed, but directory sync failed";
  }
  close(directoryFd);
  return ok;
}
bool Player::Restore(const std::string &path, std::string &error) {
  error.clear();
  auto fail = [&](const char *why) {
    error = why;
    return false;
  };
  std::unique_ptr<FILE, CloseFile> f(std::fopen(path.c_str(), "rb"));
  if (!f)
    return fail("Cannot open player save");
  const auto size = fo3esm::FileSize(f.get());
  if (size < 40 || size > static_cast<int64_t>(MaxSaveBytes))
    return fail("Invalid player save size");
  Bytes bytes(static_cast<size_t>(size));
  if (!fo3esm::ReadExact(f.get(), bytes.data(), bytes.size()))
    return fail("Truncated player save");
  const auto *h = bytes.data();
  const auto version = fo3esm::ReadU32(h + 4);
  if (std::memcmp(h, "FQPS", 4) ||
      (version < 1 || version > 52))
    return fail("Unsupported player save format");
  if (fo3esm::ReadU32(h + 8) != catalog_->fingerprint)
    return fail("Player save belongs to different game definitions");
  if (fo3esm::ReadU32(h + 12) != bytes.size() - 20)
    return fail("Invalid player save payload size");
  Bytes payload(bytes.begin() + 20, bytes.end());
  if (fo3esm::ReadU32(h + 16) != Crc(payload))
    return fail("Player save checksum failed");
  const auto *p = payload.data();
  decltype(scriptAnimations_) restoredAnimations;
  State next = catalog_->initial;
  std::vector<ScriptMessage> restoredPrompts;std::unordered_map<uint32_t,int> restoredButtons;
  next.referenceEnabled.clear();
  next.referenceStateRevision=state_.referenceStateRevision+1;
  next.worldWeapons.clear();
  next.ownerOverrides.clear();next.merchantContainerOverrides.clear();
  next.combatStyleOverrides.clear();next.playerTeammates.clear();
  next.actorDamage.clear();next.actorKillers.clear();next.ragdollPushes.clear();next.magicShaders.clear();next.placedEffects.clear();next.placedBlastHits.clear();next.actorKnockouts.clear();next.unconsciousActors.clear();next.ghostActors.clear();
  next.actors.clear();
  next.developmentWeaponGranted = false;
  next.healthDamage = fo3esm::ReadF32(p);
  next.apSpent = fo3esm::ReadF32(p + 4);
  next.nextStackId = U64(p + 8);
  const uint32_t count = fo3esm::ReadU32(p + 16);
  const size_t inventoryEnd = 20 + static_cast<size_t>(count) * 21;
  if (count > MaxStacks || payload.size() < inventoryEnd ||
      (version == 1 && payload.size() != inventoryEnd) || !next.nextStackId)
    return fail("Invalid player save inventory size");
  if (!std::isfinite(next.healthDamage) || next.healthDamage < 0 ||
      !std::isfinite(next.apSpent) || next.apSpent < 0)
    return fail("Invalid saved player resources");
  next.inventory.clear();
  std::unordered_set<uint64_t> ids;
  for (uint32_t i = 0; i < count; ++i) {
    const auto *s = p + 20 + i * 21;
    Stack stack{U64(s), fo3esm::ReadU32(s + 8), I32(s + 12),
                fo3esm::ReadF32(s + 16), (s[20]&1) != 0};
    stack.equipmentLocked=(s[20]&2)!=0;
    const auto item = catalog_->items.find(stack.formId);
    if (!stack.id || stack.id >= next.nextStackId ||
        !ids.insert(stack.id).second || item == catalog_->items.end() ||
        stack.count <= 0 || !std::isfinite(stack.condition) ||
        stack.condition < 0 || stack.condition > 1 || s[20] > (version>=41?3:1) ||
        (stack.equipmentLocked&&!CanEquip(item->second,true)) ||
        (item->second.maxCondition == 0 && stack.condition != 1) ||
        (stack.equipped &&
         (stack.count != 1 || !CanEquip(item->second,true) ||
          (stack.condition == 0 && item->second.kind != ItemKind::Weapon))) ||
        (version >= 5 && item->second.kind == ItemKind::Weapon && stack.count != 1))
      return fail("Invalid saved inventory stack");
    for (const auto &prior : next.inventory)
      if (prior.equipped && stack.equipped &&
          Conflicts(catalog_->items.at(prior.formId), item->second))
        return fail("Conflicting saved equipment");
    next.inventory.push_back(stack);
  }
  next.collected.clear();
  size_t worldEnd = inventoryEnd;
  if (version >= 2) {
    if (payload.size() - inventoryEnd < 8)
      return fail("Missing collected references");
    if (fo3esm::ReadU32(p + inventoryEnd) != catalog_->worldFingerprint)
      return fail("Collected references belong to different world definitions");
    const auto n = fo3esm::ReadU32(p + inventoryEnd + 4);
    worldEnd = inventoryEnd + 8ull + 4ull * n;
    if (n > 100000 || worldEnd > payload.size() ||
        (version == 2 && worldEnd != payload.size()))
      return fail("Invalid collected reference count");
    for (uint32_t i = 0; i < n; ++i) {
      const auto id = fo3esm::ReadU32(p + inventoryEnd + 8 + i * 4);
      if (!id || !catalog_->references.count(id) ||
          !catalog_->items.count(catalog_->references.at(id).base) ||
          !next.collected.insert(id).second)
        return fail("Invalid collected reference");
    }
  }
  next.containers.clear();next.merchantVisits.clear();next.actorDispositionModifiers.clear();next.cellNameMessages.clear();next.achievements.clear();
  if (version >= 3) {
    if (payload.size() - worldEnd < 8 ||
        fo3esm::ReadU32(p + worldEnd) != catalog_->lootFingerprint)
      return fail("Invalid container definitions");
    const auto number = fo3esm::ReadU32(p + worldEnd + 4);
    if (number > 10000)
      return fail("Too many saved containers");
    size_t at = worldEnd + 8, totalStacks = 0;
    for (uint32_t c = 0; c < number; ++c) {
      if (payload.size() - at < 8)
        return fail("Truncated container header");
      const auto ref = fo3esm::ReadU32(p + at),
                 size = fo3esm::ReadU32(p + at + 4);
      at += 8;
      const auto found = catalog_->references.find(ref);
      if (found == catalog_->references.end() ||
          (!catalog_->containers.count(found->second.base)&&!catalog_->actorInventories.count(found->second.base)) ||
          next.containers.count(ref) || size > 10000 ||
          (totalStacks += size) > 30000 || payload.size() - at < 20ull * size)
        return fail("Invalid saved container");
      std::vector<Stack> contents;
      uint32_t apparelSlots = 0;
      for (uint32_t i = 0; i < size; ++i, at += 20) {
        const uint32_t storedCount = fo3esm::ReadU32(p + at + 12);
        const bool apparel = version >= 38 && (storedCount & 0x80000000u);
        Stack stack{U64(p + at), fo3esm::ReadU32(p + at + 8),
                    int32_t(apparel ? storedCount & 0x7fffffffu : storedCount),
                    fo3esm::ReadF32(p + at + 16), apparel};
        const auto item = catalog_->items.find(stack.formId);
        if (!stack.id || stack.id >= next.nextStackId ||
            !ids.insert(stack.id).second || item == catalog_->items.end() ||
            stack.count <= 0 || !std::isfinite(stack.condition) ||
            stack.condition < 0 || stack.condition > 1 ||
            (item->second.maxCondition == 0 && stack.condition != 1) ||
            (version >= 5 && item->second.kind == ItemKind::Weapon && stack.count != 1))
          return fail("Invalid container stack");
        if (apparel) {
          const auto slots = item->second.bipedMask;
          if (!catalog_->actorInventories.count(found->second.base) ||
              item->second.kind != ItemKind::Armour || !slots || (slots & apparelSlots))
            return fail("Invalid equipped actor apparel");
          apparelSlots |= slots;
        }
        contents.push_back(stack);
      }
      next.containers.emplace(ref, std::move(contents));
    }
    if (version == 4 && !fo3pipdata::DecodeState(next.pipboy,catalog_->pipboy,p+at,payload.size()-at,error))return false;
    if (version >= 5) {
      if (payload.size() - at < 4) return fail("Missing Pip-Boy length");
      const uint32_t pipSize = fo3esm::ReadU32(p + at);
      at += 4;
      if (pipSize > payload.size() - at ||
          !fo3pipdata::DecodeState(next.pipboy, catalog_->pipboy, p + at, pipSize, error))
        return fail("Invalid Pip-Boy extension");
      at += pipSize;
      if (payload.size() - at < 12 || fo3esm::ReadU32(p + at) != 0x57504e35 ||
          fo3esm::ReadU32(p + at + 4) > 1)
        return fail("Invalid weapon extension");
      next.developmentWeaponGranted = fo3esm::ReadU32(p + at + 4) != 0;
      const uint32_t number = fo3esm::ReadU32(p + at + 8);
      at += 12;
      std::unordered_map<uint64_t, Stack *> weapons;
      for (auto &s : next.inventory)
        if (catalog_->items.at(s.formId).kind == ItemKind::Weapon) weapons.emplace(s.id, &s);
      for (auto &c : next.containers)
        for (auto &s : c.second)
          if (catalog_->items.at(s.formId).kind == ItemKind::Weapon) weapons.emplace(s.id, &s);
      if (number != weapons.size() || payload.size() - at < 12ull * number)
        return fail("Invalid weapon instance count");
      auto setRounds = [&](Stack &s, uint32_t packed) {
        const auto &def = catalog_->items.at(s.formId).weapon;
        if ((packed & ~0x1ffffu) || (packed & 0xffffu) > def.clip ||
            (!def.Firearm() && packed)) return false;
        s.loadedRounds = packed & 0xffffu;
        s.needsAction = (packed & 0x10000u) != 0;
        return true;
      };
      for (uint32_t i = 0; i < number; ++i, at += 12) {
        const uint64_t id = U64(p + at);
        const auto found = weapons.find(id);
        if (found == weapons.end() || !setRounds(*found->second, fo3esm::ReadU32(p + at + 8)))
          return fail("Invalid saved weapon ammunition");
        weapons.erase(found);
      }
      if (payload.size() - at < 4) return fail("Missing world weapons");
      const uint32_t worldCount = fo3esm::ReadU32(p + at);
      at += 4;
      if (worldCount > 10000 || payload.size() - at < 80ull * worldCount)
        return fail("Invalid world weapon count");
      for (uint32_t i = 0; i < worldCount; ++i) {
        WorldWeapon w;
        w.instance.id = U64(p + at);
        w.instance.formId = fo3esm::ReadU32(p + at + 8);
        w.instance.count = 1;
        w.instance.condition = fo3esm::ReadF32(p + at + 12);
        const auto item = catalog_->items.find(w.instance.formId);
        if (!w.instance.id || w.instance.id >= next.nextStackId ||
            !ids.insert(w.instance.id).second || item == catalog_->items.end() ||
            (!item->second.weapon.Physical()&&item->second.groundModel.empty()) ||
            !item->second.playable || item->second.script || item->second.questItem ||
            item->second.cannotDrop || !std::isfinite(w.instance.condition) ||
            w.instance.condition < 0 || w.instance.condition > 1 ||
            (item->second.maxCondition == 0 && w.instance.condition != 1) ||
            (item->second.kind==ItemKind::Weapon?
              !setRounds(w.instance, fo3esm::ReadU32(p + at + 16)):
              (w.instance.count=I32(p+at+16))<=0))
          return fail("Invalid saved world weapon");
        w.pose.cell = fo3esm::ReadU32(p + at + 20);
        w.pose.world = fo3esm::ReadU32(p + at + 24);
        size_t field = at + 28;
        for (float &f : w.pose.position) {f = fo3esm::ReadF32(p + field); field += 4;}
        for (float &f : w.pose.rotation) {f = fo3esm::ReadF32(p + field); field += 4;}
        for (float &f : w.pose.velocity) {f = fo3esm::ReadF32(p + field); field += 4;}
        for (float &f : w.pose.angularVelocity) {f = fo3esm::ReadF32(p + field); field += 4;}
        if (!fo3weapon::ValidPose(w.pose)) return fail("Invalid saved world weapon pose");
        next.worldWeapons.push_back(w);
        at += 80;
      }
      if(version>=6){
        if(payload.size()-at<4)return fail("Missing actor damage extension");
        const auto n=fo3esm::ReadU32(p+at);at+=4;
        if(n>100000||payload.size()-at<8ull*n)return fail("Invalid actor damage count");
        for(uint32_t i=0;i<n;++i,at+=8){
          const auto id=fo3esm::ReadU32(p+at);const auto damage=fo3esm::ReadF32(p+at+4);
          const auto actor=catalog_->pipboy.targets.find(id);
          if(actor==catalog_->pipboy.targets.end()||!catalog_->weapons.actors.count(actor->second.base)||
             !std::isfinite(damage)||damage<0||!next.actorDamage.emplace(id,damage).second)return fail("Invalid actor damage");
        }
      }
      if(version>=7){
        if(payload.size()-at<4)return fail("Missing actor state count");
        const auto n=fo3esm::ReadU32(p+at);at+=4;
        const size_t actorBytes=version>=9?56:version>=8?52:48;
        const size_t tailBytes = version >= 12 ? 28u : version >= 11 ? 20u : version >= 10 ? 8u : 0u;
        if(n>10000||(version>=12 ? payload.size()-at<actorBytes*n+tailBytes : payload.size()-at!=actorBytes*n+tailBytes))return fail("Invalid actor state count");
        for(uint32_t i=0;i<n;++i,at+=actorBytes){
          const auto id=fo3esm::ReadU32(p+at);ActorState a;
          a.cell=fo3esm::ReadU32(p+at+4);a.world=fo3esm::ReadU32(p+at+8);
          a.package=fo3esm::ReadU32(p+at+12);a.sequence=fo3esm::ReadU32(p+at+16);a.hostile=fo3esm::ReadU32(p+at+20);
          for(size_t j=0;j<3;++j)a.position[j]=fo3esm::ReadF32(p+at+24+j*4);
          a.yaw=fo3esm::ReadF32(p+at+36);a.equippedWeapon=U64(p+at+40);
          // A later SetEssential on the base never revives an already-dead reference.
          if(version>=8){const auto life=fo3esm::ReadU32(p+at+48);if(life>(version>=43?15u:7u))return fail("Invalid actor lifecycle");a.revivedAuthoredCorpse=life&8u;if(a.revivedAuthoredCorpse&&!catalog_->AuthoredCorpse(id))return fail("Invalid authored corpse override");a.dead=life&1u;a.alert=life&2u;a.weaponLocked=life&4u;}
          if(version>=9)a.packageWaitSeconds=fo3esm::ReadF32(p+at+52);
          if(!std::isfinite(a.packageWaitSeconds)||a.packageWaitSeconds<0)return fail("Invalid actor package wait");
          if(a.equippedWeapon){
            auto contents=next.containers.find(id);bool found=false;
            if(contents!=next.containers.end())for(auto& s:contents->second)if(s.id==a.equippedWeapon&&catalog_->items.at(s.formId).kind==ItemKind::Weapon){s.equipped=true;found=true;}
            if(!found)return fail("Invalid actor equipped weapon");
          }
          const auto ref=catalog_->pipboy.targets.find(id);
          if(ref==catalog_->pipboy.targets.end()||!catalog_->weapons.actors.count(ref->second.base)||
             (!a.cell&&!a.world)||!std::isfinite(a.yaw)||
             !std::all_of(a.position.begin(),a.position.end(),[](float v){return std::isfinite(v);})||
             (a.package&&!catalog_->pipboy.packages.count(a.package))||
             (a.hostile&&a.hostile!=0x14&&!catalog_->pipboy.targets.count(a.hostile))||
             !next.actors.emplace(id,a).second)return fail("Invalid actor state");
        }
      }
      if (version >= 10) {
        if (version>=12 ? payload.size()-at<28u : payload.size()-at != (version>=11 ? 20u : 8u)) return fail("Missing game clock");
        next.gameHour = fo3esm::ReadF32(p+at);
        next.gameDaysPassed = fo3esm::ReadU32(p+at+4);
        if (!std::isfinite(next.gameHour) || next.gameHour < 0.0f ||
            next.gameHour >= 24.0f || next.gameDaysPassed > 1000000u)
          return fail("Invalid saved game clock");
        at += 8;
      }
      if (version >= 11) {
        if (version>=12 ? payload.size()-at<20u : payload.size()-at != 12u) return fail("Missing game calendar");
        next.gameYear = fo3esm::ReadU32(p+at);
        next.gameMonth = fo3esm::ReadU32(p+at+4);
        next.gameDay = fo3esm::ReadU32(p+at+8);
        if (next.gameYear>9999u ||
            !fo3schedule::Valid({int(next.gameYear),int(next.gameMonth),int(next.gameDay)}))
          return fail("Invalid saved game calendar");
        at += 12;
      }
      if(version>=12){
        if(payload.size()-at<8u)return fail("Missing quest scripting save extension");
        next.karma=fo3esm::ReadF32(p+at);at+=4;
        if(!std::isfinite(next.karma)||next.karma<-1000.f||next.karma>1000.f)
          return fail("Invalid saved karma");
        const auto n=fo3esm::ReadU32(p+at);at+=4;
        if(n>10000||(version>=13 ? payload.size()-at<5ull*n+4 : payload.size()-at!=5ull*n))return fail("Invalid quest-object override count");
        for(uint32_t i=0;i<n;++i,at+=5){
          const uint32_t form=fo3esm::ReadU32(p+at),flag=p[at+4];
          const auto item=catalog_->items.find(form);
          if(item==catalog_->items.end()||flag>1||item->second.questItem==bool(flag)||
             !next.questObjectFlags.emplace(form,flag!=0).second)
            return fail("Invalid quest-object override");
        }
      }
      if(version>=13){
        if(payload.size()-at<4)return fail("Missing ownership extension");
        const auto n=fo3esm::ReadU32(p+at);at+=4;
        if(n>(version>=40?40000u:30000u)||(version>=14 ? payload.size()-at<20ull*n+8 : payload.size()-at!=20ull*n))return fail("Invalid ownership extension size");
        std::unordered_map<uint64_t,Stack*> stacks;
        for(auto& container:next.containers)for(auto& stack:container.second)stacks.emplace(stack.id,&stack);
        if(version>=40)for(auto& stack:next.inventory)stacks.emplace(stack.id,&stack);
        std::unordered_set<uint64_t> seen;
        for(uint32_t i=0;i<n;++i,at+=20){
          const auto id=U64(p+at);auto found=stacks.find(id);
          if(found==stacks.end()||!seen.insert(id).second)return fail("Invalid ownership stack identity");
          OwnershipData owner;owner.owner=fo3esm::ReadU32(p+at+8);owner.rank=I32(p+at+12);owner.global=fo3esm::ReadU32(p+at+16);owner.explicitOwner=true;
          if(!owner.owner||(!catalog_->factionFlags.count(owner.owner)&&!catalog_->pipboy.dialogueActors.count(owner.owner))||
             (owner.global&&!catalog_->globals.count(owner.global))||
             (catalog_->factionFlags.count(owner.owner)&&owner.global))return fail("Invalid saved item ownership");
          found->second->ownership=owner;
        }
      }
      if(version>=14){
        if(payload.size()-at<8)return fail("Missing lock extension");
        next.experience=fo3esm::ReadU32(p+at);const auto n=fo3esm::ReadU32(p+at+4);at+=8;
        if(n>100000||payload.size()-at<8ull*n)return fail("Invalid lock extension");
        next.locks.clear();
        for(uint32_t i=0;i<n;++i,at+=8){const auto id=fo3esm::ReadU32(p+at);
          LockOverride l;l.change=LockChange(p[at+4]);l.level=p[at+5];l.forceFailures=p[at+6];l.rewarded=p[at+7]!=0;
          auto ref=catalog_->references.find(id);
          if(ref==catalog_->references.end()||!ref->second.valid||p[at+4]>uint8_t(LockChange::ScriptUnlocked)||l.forceFailures>2||p[at+7]>1||
             (l.change==LockChange::Broken&&!l.forceFailures)||(l.change==LockChange::Key&&!ref->second.key)||
             ((l.change==LockChange::Picked||l.change==LockChange::Forced)&&l.level>100)||!next.locks.emplace(id,l).second)return fail("Invalid saved lock");
        }
      }
      if(version>=14&&at<payload.size()){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x31454652)return fail("Invalid reference-state extension");
        const auto n=fo3esm::ReadU32(p+at+4);at+=8;
        if(n>100000||(version>=16 ? payload.size()-at<5ull*n+41u : version>=15 ? payload.size()-at!=5ull*n+25u : payload.size()-at!=5ull*n))return fail("Invalid reference-state extension size");
        for(uint32_t i=0;i<n;++i,at+=5){
          const auto id=fo3esm::ReadU32(p+at);const auto ref=catalog_->references.find(id);
          if(ref==catalog_->references.end()||(ref->second.flags&0x20)||catalog_->enableParents.count(id)||p[at+4]>1||
             !next.referenceEnabled.emplace(id,p[at+4]!=0).second)return fail("Invalid saved reference state");
        }
      }
      if(version>=15){
        // Explicit stats extension follows the required RFE1 reference block.
        if((version>=16?payload.size()-at<41u:payload.size()-at!=25u)||fo3esm::ReadU32(p+at)!=0x31545350)
          return fail("Missing/invalid player attributes extension");
        at+=4;
        std::copy_n(p+at,7,next.special.begin());at+=7;
        std::copy_n(p+at,14,next.skills.begin());at+=14;
        if(std::any_of(next.special.begin(),next.special.end(),[](uint8_t v){return v<1||v>10;})||
           std::any_of(next.skills.begin(),next.skills.end(),[](uint8_t v){return v>100;}))
          return fail("Invalid saved player attributes");
      }
      if(version>=16){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x31524d42)return fail("Missing merchant visit extension");
        const auto n=fo3esm::ReadU32(p+at+4);at+=8;
        if(n>10000||payload.size()-at<12ull*n+8u)return fail("Invalid merchant visit extension");
        next.merchantVisits.clear();
        for(uint32_t i=0;i<n;++i,at+=12){const auto ref=fo3esm::ReadU32(p+at);
          MerchantVisit visit{fo3esm::ReadU32(p+at+4),fo3esm::ReadF32(p+at+8)};
          const auto placed=catalog_->references.find(ref);
          if(placed==catalog_->references.end()||!catalog_->containers.count(placed->second.base)||
             !next.containers.count(ref)||!std::isfinite(visit.hour)||visit.hour<0||visit.hour>=24||
             visit.day>next.gameDaysPassed||(visit.day==next.gameDaysPassed&&visit.hour>next.gameHour)||
             !next.merchantVisits.emplace(ref,visit).second)return fail("Invalid saved merchant visit");
        }
      }
      if(version>=16){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x31524442)return fail("Missing disposition extension");
        const auto n=fo3esm::ReadU32(p+at+4);at+=8;
        if(n>10000||(version>=17?payload.size()-at<8ull*n+12u:payload.size()-at!=8ull*n))return fail("Invalid disposition extension");
        next.actorDispositionModifiers.clear();
        for(uint32_t i=0;i<n;++i,at+=8){const auto id=fo3esm::ReadU32(p+at);const auto actor=catalog_->references.find(id);
          if(actor==catalog_->references.end()||!catalog_->pipboy.dialogueActors.count(actor->second.base)||
             !next.actorDispositionModifiers.emplace(id,I32(p+at+4)).second)return fail("Invalid saved disposition actor");
        }
      }
      if(version>=17){
        if(payload.size()-at<12||fo3esm::ReadU32(p+at)!=0x314E4D43)return fail("Missing cell-name extension");
        const auto n=fo3esm::ReadU32(p+at+4);at+=8;
        if(n>10000||payload.size()-at<8ull*n+4u)return fail("Invalid cell-name count");
        for(uint32_t i=0;i<n;++i,at+=8){const auto cell=fo3esm::ReadU32(p+at),message=fo3esm::ReadU32(p+at+4);
          if(!catalog_->cellOwnership.count(cell)||!catalog_->pipboy.messages.count(message)||catalog_->pipboy.messages.at(message).title.empty()||!next.cellNameMessages.emplace(cell,message).second)return fail("Invalid saved cell name");
        }
        const auto achievements=fo3esm::ReadU32(p+at);at+=4;
        if(achievements>256||(version>=20 ? payload.size()-at<4ull*achievements+24u : version>=18
            ? payload.size()-at!=4ull*achievements+(version>=19?16u:8u)
            : payload.size()-at!=4ull*achievements))
          return fail("Invalid achievement count");
        for(uint32_t i=0;i<achievements;++i,at+=4){const auto id=fo3esm::ReadU32(p+at);
          if(id>255||!next.achievements.insert(id).second)return fail("Invalid saved achievement");}
      }
      if(version>=18){
        if((version>=20?payload.size()-at<24u:payload.size()-at!=(version>=19?16u:8u))||fo3esm::ReadU32(p+at)!=0x3150564c)
          return fail("Invalid level-up extension");
        const auto level=fo3esm::ReadU32(p+at+4);at+=8;
        if((version>=19?level<catalog_->initial.level:level<=catalog_->initial.level)||
           level>fo3experience::BaseGameLevelCap||
           next.experience<fo3experience::ThresholdForLevel(
               uint16_t(level),catalog_->xpBumpBase))
          return fail("Invalid saved player level");
        next.level=uint16_t(level);
      }
      if(version>=19){
        if((version>=20?payload.size()-at<16u:payload.size()-at!=8)||fo3esm::ReadU32(p+at)!=0x31504244||
           fo3esm::ReadU32(p+at+4)>1000)return fail("Invalid debug perk budget");
        next.debugPerkPoints=uint16_t(fo3esm::ReadU32(p+at+4));at+=8;
      }
      if(version>=20){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x31535244)return fail("Missing door state extension");
        const auto n=fo3esm::ReadU32(p+at+4);at+=8;
        if(n>100000||(version>=21?payload.size()-at<5ull*n+8:payload.size()-at!=5ull*n))return fail("Invalid door state count");
        for(uint32_t i=0;i<n;++i,at+=5){const auto id=fo3esm::ReadU32(p+at);const auto r=catalog_->references.find(id);
          if(r==catalog_->references.end()||!r->second.valid||!catalog_->HasOpenState(r->second.base)||p[at+4]>1||!next.doorStates.emplace(id,p[at+4]!=0).second)return fail("Invalid saved door state");}
      }
      if(version>=21){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x31564141)return fail("Missing actor values");
        const auto n=fo3esm::ReadU32(p+at+4);at+=8;
        if(n>10000||payload.size()-at<44ull*n+8)return fail("Invalid actor value count");
        for(uint32_t i=0;i<n;++i){const auto id=fo3esm::ReadU32(p+at);at+=4;std::array<float,10> values{};
          if(!catalog_->actorPlacements.count(id)||next.actorVariables.count(id))return fail("Invalid actor values reference");
          for(float& v:values){v=fo3esm::ReadF32(p+at);at+=4;if(!std::isfinite(v))return fail("Invalid actor value");}
          next.actorVariables.emplace(id,values);
        }
        if(payload.size()-at<4)return fail("Missing actor spawn levels");
        const auto count=fo3esm::ReadU32(p+at);at+=4;
        if(count>10000||payload.size()-at<8ull*count+4)return fail("Invalid actor spawn levels");
        for(uint32_t i=0;i<count;++i,at+=8){const auto id=fo3esm::ReadU32(p+at),level=fo3esm::ReadU32(p+at+4);
          if(!catalog_->actorPlacements.count(id)||!level||level>20||!next.actorSpawnLevels.emplace(id,uint16_t(level)).second)return fail("Invalid actor spawn level");}
        const auto selections=fo3esm::ReadU32(p+at);at+=4;
        if(selections>100000||(version>=22?payload.size()-at<12ull*selections+8:payload.size()-at!=12ull*selections))return fail("Invalid actor template count");
        for(uint32_t i=0;i<selections;++i,at+=12){const auto key=U64(p+at);const auto selected=fo3esm::ReadU32(p+at+8);
          const auto list=catalog_->weapons.levelledActors.find(uint32_t(key));
          if(!next.actorSpawnLevels.count(uint32_t(key>>32))||list==catalog_->weapons.levelledActors.end()||
             (selected&&std::none_of(list->second.entries.begin(),list->second.entries.end(),[&](const auto& e){return e.actor==selected;}))||
             !next.actorTemplateChoices.emplace(key,selected).second)return fail("Invalid actor template selection");}

      }
      if(version>=22){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x3149414E)return fail("Missing AI actor values");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>10000||payload.size()-at<12ull*count+8)return fail("Invalid AI actor value count");
        for(uint32_t i=0;i<count;++i,at+=12){const auto key=U64(p+at);const auto av=uint32_t(key);const float value=fo3esm::ReadF32(p+at+8);
          if(!catalog_->actorPlacements.count(uint32_t(key>>32))||!std::isfinite(value)||std::floor(value)!=value||value<0||value>fo3av::AIMax(av)||!next.actorAIValues.emplace(key,value).second)return fail("Invalid AI actor value");}
      }
      if(version>=22){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x314C4451)return fail("Missing quest delays");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>10000||payload.size()-at<8ull*count+8)return fail("Invalid quest delay count");
        for(uint32_t i=0;i<count;++i,at+=8){const auto id=fo3esm::ReadU32(p+at);const float value=fo3esm::ReadF32(p+at+4);
          if(!catalog_->pipboy.quests.count(id)||!std::isfinite(value)||value<0||!next.questScriptDelays.emplace(id,value).second)return fail("Invalid quest delay");}
      }
      if(version>=22){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x31434146)return fail("Missing faction relations");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>10000||payload.size()-at<9ull*count+8)return fail("Invalid faction relation count");
        for(uint32_t i=0;i<count;++i,at+=9){const auto key=U64(p+at);const auto value=p[at+8];
          if(!catalog_->factionFlags.count(uint32_t(key>>32))||!catalog_->factionFlags.count(uint32_t(key))||value>3||!next.factionRelations.emplace(key,value).second)return fail("Invalid faction relation");}
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x31535345)return fail("Missing essential actors");
        const auto bases=fo3esm::ReadU32(p+at+4);at+=8;
        if(bases>10000||(version>=23?payload.size()-at<5ull*bases+8:payload.size()-at!=5ull*bases))return fail("Invalid essential actor count");
        for(uint32_t i=0;i<bases;++i,at+=5){const auto id=fo3esm::ReadU32(p+at);const auto value=p[at+4];
          if(!catalog_->weapons.actors.count(id)||value>1||!next.essentialFlags.emplace(id,value!=0).second)return fail("Invalid essential actor base");}
      }
      if(version>=23){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x314B5053)return fail("Missing script packages");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>10000)return fail("Invalid script package actor count");
        for(uint32_t i=0;i<count;++i){
          if(payload.size()-at<8)return fail("Truncated script packages");
          const auto ref=fo3esm::ReadU32(p+at),n=fo3esm::ReadU32(p+at+4);at+=8;
          if((ref!=PlayerRef&&!catalog_->actorPlacements.count(ref))||!n||n>128||payload.size()-at<4ull*n||next.scriptPackages.count(ref))return fail("Invalid script package owner/count");
          auto& packages=next.scriptPackages[ref];std::unordered_set<uint32_t> seen;
          for(uint32_t j=0;j<n;++j,at+=4){const auto id=fo3esm::ReadU32(p+at);if(!catalog_->pipboy.packages.count(id)||!seen.insert(id).second)return fail("Invalid script package");packages.push_back(id);}
        }
      }
      if(version>=24){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x31494144)return fail("Missing daily INFO history");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>100000||(version>=25?payload.size()-at<12ull*count+8u:payload.size()-at!=12ull*count))return fail("Invalid daily INFO count");
        std::unordered_set<uint32_t> valid;for(const auto& topic:catalog_->pipboy.topics)for(const auto& info:topic.second)if(info.flags2&1u)valid.insert(info.id);
        const double now=double(next.gameDaysPassed)+next.gameHour/24.;
        for(uint32_t i=0;i<count;++i,at+=12){const auto key=U64(p+at);const auto time=fo3esm::ReadF32(p+at+8);
          if(!catalog_->pipboy.referenceScripts.count(uint32_t(key>>32))||!valid.count(uint32_t(key))||!std::isfinite(time)||time<0||time>now+1e-5||!next.dailySaidInfos.emplace(key,time).second)return fail("Invalid daily INFO history");}
      }
      if(version>=25){
        auto u32=[&](uint32_t& v){if(payload.size()-at<4)return false;v=fo3esm::ReadU32(p+at);at+=4;return true;};
        auto string=[&](std::string& v,size_t max){uint32_t n;if(!u32(n)||!n||n>max||payload.size()-at<n)return false;v.assign(reinterpret_cast<const char*>(p+at),n);at+=n;return true;};
        uint32_t magic,count;if(!u32(magic)||magic!=0x31504752||!u32(count)||count>10000)return fail("Missing corpse pose extension");
        for(uint32_t n=0;n<count;++n){uint32_t ref,sleeping,bones;CorpsePose corpse;
          if(!u32(ref)||!string(corpse.model,512)||!u32(sleeping)||sleeping>1||!u32(bones)||bones<2||bones>64)return fail("Invalid corpse pose header");
          auto actor=next.actors.find(ref);if(actor==next.actors.end()||!actor->second.dead||actor->second.corpse)return fail("Invalid corpse pose actor");
          corpse.sleeping=sleeping;corpse.bones.resize(bones);
          for(auto& bone:corpse.bones){if(!string(bone.name,128)||payload.size()-at<88)return fail("Invalid corpse bone");for(float& v:bone.global){v=fo3esm::ReadF32(p+at);at+=4;}for(auto* velocity:{&bone.linear,&bone.angular})for(float& v:*velocity){v=fo3esm::ReadF32(p+at);at+=4;}}
          if(!ValidCorpsePose(corpse))return fail("Invalid corpse transform");
          next.actors.Edit(ref)->corpse=std::make_shared<const CorpsePose>(std::move(corpse));
        }
      }
      if(version>=26){
        if(payload.size()-at<36||fo3esm::ReadU32(p+at)!=0x31564442)return fail("Invalid body damage extension");
        at+=4;
        for(size_t n=0;n<next.bodyDamage.size();++n){float v=fo3esm::ReadF32(p+at);at+=4;if(!std::isfinite(v)||v<0||v>100)return fail("Invalid body damage");next.bodyDamage[n]=v;}
        const auto controls=fo3esm::ReadU32(p+at),count=fo3esm::ReadU32(p+at+4);at+=8;
        if(controls>127||count>10000||payload.size()-at<4ull*count)return fail("Invalid script controls/restraint state");
        next.disabledControls=uint8_t(controls);
        for(uint32_t n=0;n<count;++n){const auto ref=fo3esm::ReadU32(p+at);at+=4;if((ref!=PlayerRef&&!catalog_->actorPlacements.count(ref))||!next.restrainedActors.insert(ref).second)return fail("Invalid restrained actor");}

      }
      if(version>=27){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x314B5246)return fail("Missing faction memberships");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;if(count>10000)return fail("Too many faction membership owners");
        for(uint32_t n=0;n<count;++n){
          if(payload.size()-at<8)return fail("Truncated faction memberships");
          const auto ref=fo3esm::ReadU32(p+at),size=fo3esm::ReadU32(p+at+4);at+=8;
          if((ref!=PlayerRef&&!catalog_->actorPlacements.count(ref))||size>1000||payload.size()-at<5ull*size)return fail("Invalid faction membership owner/count");
          auto [entry,inserted]=next.actorFactions.emplace(ref,std::unordered_map<uint32_t,int8_t>{});if(!inserted)return fail("Duplicate faction membership owner");
          for(uint32_t j=0;j<size;++j){const auto faction=fo3esm::ReadU32(p+at);const auto rank=int8_t(p[at+4]);at+=5;
            if(!catalog_->factionFlags.count(faction)||rank<-1||!entry->second.emplace(faction,rank).second)return fail("Invalid faction membership");}
        }
      }
      if(version>=27){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x31564550)return fail("Missing package event state");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>10000||(version>=29?payload.size()-at<9ull*count+68u:payload.size()-at!=9ull*count+(version>=28?48u:0u)))return fail("Invalid package event count");
        for(uint32_t n=0;n<count;++n){const auto ref=fo3esm::ReadU32(p+at),package=fo3esm::ReadU32(p+at+4);const auto done=p[at+8];at+=9;
          if(!catalog_->actorPlacements.count(ref)||(package&&!catalog_->pipboy.packages.count(package))||done>1||(!package&&done)||!next.actorPackageEvents.emplace(ref,std::make_pair(package,done!=0)).second)return fail("Invalid package event state");}
      }
      if(version>=28){
        if((version>=29?payload.size()-at<68:payload.size()-at!=48)||fo3esm::ReadU32(p+at)!=0x31474E43)return fail("Missing character generation state");
        const auto flags=fo3esm::ReadU32(p+at+4);auto& m=next.playerMove;
        m.marker=fo3esm::ReadU32(p+at+8);m.cell=fo3esm::ReadU32(p+at+12);m.world=fo3esm::ReadU32(p+at+16);next.noActivationSound=fo3esm::ReadU32(p+at+20);at+=24;
        for(auto& v:m.position){v=fo3esm::ReadF32(p+at);at+=4;}
        for(auto& v:m.rotation){v=fo3esm::ReadF32(p+at);at+=4;}
        if(flags>7||(next.noActivationSound&&!catalog_->pipboy.sounds.count(next.noActivationSound))||(m.marker&&(!catalog_->pipboy.targets.count(m.marker)||!m.cell))||(!m.marker&&(flags&4))||
           !std::all_of(m.position.begin(),m.position.end(),[](float v){return std::isfinite(v);})||
           !std::all_of(m.rotation.begin(),m.rotation.end(),[](float v){return std::isfinite(v);}))return fail("Invalid character generation state");
        next.inCharGen=flags&1;next.locationSpecificLoadScreens=flags&2;m.pending=flags&4;
      }
      if(version>=29){
        if(payload.size()-at<20||fo3esm::ReadU32(p+at)!=0x314E4449)return fail("Missing player identity");
        const auto sex=fo3esm::ReadU32(p+at+4);next.nameMenuOwner=fo3esm::ReadU32(p+at+8);at+=12;
        if(sex>2||(next.nameMenuOwner&&!catalog_->pipboy.quests.count(next.nameMenuOwner)&&!catalog_->references.count(next.nameMenuOwner)))return fail("Invalid player identity owner/sex");
        next.playerSex=uint8_t(sex);
        for(auto* value:{&next.playerName,&next.nameDraft}){
          if(payload.size()-at<4)return fail("Missing player name length");
          const auto size=fo3esm::ReadU32(p+at);at+=4;
          if(size>32||payload.size()-at<size)return fail("Invalid player name length");
          value->assign(reinterpret_cast<const char*>(p+at),size);at+=size;
          if(!ValidNameDraft(*value))return fail("Invalid player name characters");
        }
        if(!next.nameMenuOwner&&!next.nameDraft.empty())return fail("Orphan player name draft");
      }
      if(version>=30){
        if((version>=31?payload.size()-at<44:payload.size()-at!=44)||fo3esm::ReadU32(p+at)!=0x31495543)return fail("Missing character menu state");
        next.appearanceMenuOwner=fo3esm::ReadU32(p+at+4);next.specialMenuOwner=fo3esm::ReadU32(p+at+8);next.specialMenuTotal=fo3esm::ReadU32(p+at+12);at+=16;
        next.additionalSpecial=(next.specialMenuTotal>>31)!=0;next.specialMenuTotal&=0x7fffffffu;
        if(next.additionalSpecial&&!next.specialMenuOwner)return fail("Orphan additional SPECIAL points");
        unsigned used=0;for(auto& value:next.specialDraft){const auto raw=fo3esm::ReadU32(p+at);at+=4;if(raw>10)return fail("Invalid SPECIAL draft value");value=uint8_t(raw);used+=value;}
        auto validOwner=[&](uint32_t owner){return !owner||catalog_->pipboy.quests.count(owner)||catalog_->references.count(owner);};
        if(next.additionalSpecial){
          for(size_t i=0;i<next.special.size();++i)if(next.specialDraft[i]<next.special[i])return fail("Invalid additional SPECIAL draft");
        }
        if(!validOwner(next.appearanceMenuOwner)||!validOwner(next.specialMenuOwner)||next.nameMenuOwner||
           (next.specialMenuOwner&&(next.appearanceMenuOwner||next.specialMenuTotal<7||next.specialMenuTotal>70||used>next.specialMenuTotal||std::any_of(next.specialDraft.begin(),next.specialDraft.end(),[](auto v){return v<1;})))||
           (!next.specialMenuOwner&&(used||next.specialMenuTotal)))return fail("Invalid character menu state");
      }
      if(version>=31){
        if(payload.size()-at<36||fo3esm::ReadU32(p+at)!=0x31415453)return fail("Missing player lifecycle state");
        const auto flags=fo3esm::ReadU32(p+at+4);next.playerScale=fo3esm::ReadF32(p+at+8);next.playerRace=fo3esm::ReadU32(p+at+12);
        next.playerToddler=flags&1;next.autoDisplayObjectives=flags&2;next.movie.serial=U64(p+at+16);next.movie.owner=fo3esm::ReadU32(p+at+24);
        const auto movieFlags=fo3esm::ReadU32(p+at+28),length=fo3esm::ReadU32(p+at+32);at+=36;
        if(flags>3||!fo3scale::Valid(next.playerScale)||(next.playerRace&&!catalog_->pipboy.raceAges.count(next.playerRace))||movieFlags>15||length>240||(version>=32?payload.size()-at<length:payload.size()-at!=length))return fail("Invalid player lifecycle state");
        next.movie.flags=uint8_t(movieFlags);next.movie.path.assign(reinterpret_cast<const char*>(p+at),length);at+=length;
        if((next.movie.owner&&(next.nameMenuOwner||next.specialMenuOwner||next.appearanceMenuOwner||!next.movie.serial||!fo3movie::ValidPath(next.movie.path)||(!catalog_->pipboy.quests.count(next.movie.owner)&&!catalog_->references.count(next.movie.owner))))||(!next.movie.owner&&!next.movie.path.empty()))return fail("Invalid saved movie request");
      }
      if(version>=32){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x31524349)return fail("Missing crime-ignore state");
        const uint32_t count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>10000||(version>=33?payload.size()-at<size_t(count)*4:payload.size()-at!=size_t(count)*4))return fail("Invalid crime-ignore count");
        for(uint32_t n=0;n<count;++n){const uint32_t ref=fo3esm::ReadU32(p+at);at+=4;
          if((ref!=PlayerRef&&!catalog_->actorPlacements.count(ref))||!next.ignoredCrimeActors.insert(ref).second)return fail("Invalid crime-ignore actor");
        }
      }
      if(version>=33){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x31504154)return fail("Missing talking activator state");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>10000||payload.size()-at<size_t(count)*8+8)return fail("Invalid talking activator count");
        for(uint32_t n=0;n<count;++n){const auto ref=fo3esm::ReadU32(p+at),actor=fo3esm::ReadU32(p+at+4);at+=8;
          if(!actor||!TalkingBinding(*catalog_,ref,actor)||!next.talkingActivators.emplace(ref,actor).second)return fail("Invalid talking activator binding");
        }
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x3144504f)return fail("Missing daily package state");
        const auto packages=fo3esm::ReadU32(p+at+4);at+=8;
        if(packages>100000||(version>=34?payload.size()-at<size_t(packages)*16:payload.size()-at!=size_t(packages)*16))return fail("Invalid daily package count");
        for(uint32_t n=0;n<packages;++n){const auto key=U64(p+at),bits=U64(p+at+8);at+=16;double time;std::memcpy(&time,&bits,8);
          const auto definition=catalog_->pipboy.packages.find(uint32_t(key));
          if(!catalog_->actorPlacements.count(uint32_t(key>>32))||definition==catalog_->pipboy.packages.end()||!(definition->second.flags&0x400u)||!std::isfinite(time)||time<0||!next.dailyPackages.emplace(key,time).second)return fail("Invalid daily package history");
        }
      }
      if(version>=34){
        if(payload.size()-at<62||fo3esm::ReadU32(p+at)!=0x31534754)return fail("Invalid tag skills state");
        at+=4;
        std::copy_n(p+at,4,next.taggedSkills.begin());at+=4;std::copy_n(p+at,14,next.tagBonuses.begin());at+=14;
        next.tagMenuOwner=fo3esm::ReadU32(p+at);next.tagMenuTotal=fo3esm::ReadU32(p+at+4);const auto draft=fo3esm::ReadU32(p+at+8);at+=12;next.tagDraft=uint16_t(draft);
        next.additionalTags=(next.tagMenuTotal>>31)!=0;next.tagMenuTotal&=0x7fffffffu;
        if(next.additionalTags&&(!next.tagMenuOwner||(fo3tags::Mask(next.taggedSkills)&~next.tagDraft)))return fail("Invalid additional tag draft");
        if(draft>65535||!fo3tags::Valid(next)||(next.tagMenuOwner&&((!catalog_->pipboy.quests.count(next.tagMenuOwner)&&!catalog_->references.count(next.tagMenuOwner))||next.movie.owner||next.nameMenuOwner||next.specialMenuOwner||next.appearanceMenuOwner)))return fail("Invalid saved tag skills");
        if(fo3esm::ReadU32(p+at)!=0x31474e52)return fail("Missing script random state");
        next.scriptRandom=U64(p+at+4);at+=12;
        if(payload.size()-at<16||fo3esm::ReadU32(p+at)!=0x31504d53)return fail("Missing script prompts");
        const auto prompts=fo3esm::ReadU32(p+at+4);at+=8;if(prompts>16||payload.size()-at<size_t(prompts)*16+8)return fail("Invalid script prompt count");
        for(uint32_t i=0;i<prompts;++i){const auto form=fo3esm::ReadU32(p+at),owner=fo3esm::ReadU32(p+at+4),flags=fo3esm::ReadU32(p+at+12);const auto argument=fo3esm::ReadF32(p+at+8);at+=16;ScriptMessage message;
          if(flags>1||!std::isfinite(argument)||(!catalog_->pipboy.quests.count(owner)&&!catalog_->references.count(owner))||!MakeScriptMessage(form,argument,flags!=0,owner,message)||message.buttons.empty())return fail("Invalid saved script prompt");
          restoredPrompts.push_back(std::move(message));
        }
        if(fo3esm::ReadU32(p+at)!=0x31424d53)return fail("Missing script buttons");
        const auto buttons=fo3esm::ReadU32(p+at+4);at+=8;if(buttons>10000||payload.size()-at<size_t(buttons)*8)return fail("Invalid script button count");
        for(uint32_t i=0;i<buttons;++i){const auto owner=fo3esm::ReadU32(p+at),index=fo3esm::ReadU32(p+at+4);at+=8;
          if(index>31||(!catalog_->pipboy.quests.count(owner)&&!catalog_->references.count(owner))||!restoredButtons.emplace(owner,int(index)).second)return fail("Invalid saved script button");
        }

      }
      if(version>=35){
        constexpr size_t appearanceBytes=23+fo3character::ControlLimit;
        if((version>=36?payload.size()-at<4+2*appearanceBytes:payload.size()-at!=4+2*appearanceBytes)||fo3esm::ReadU32(p+at)!=0x31505041)return fail("Missing saved appearance");
        at+=4;
        const bool female=next.playerSex<2?next.playerSex==1:catalog_->pipboy.playerFemale;
        for(auto* a:{&next.appearance,&next.appearanceDraft}){
          for(uint32_t* value:{&a->race,&a->preset,&a->hair,&a->eyes,&a->beard}){
            *value=fo3esm::ReadU32(p+at);at+=4;
          }
          std::copy_n(p+at,3,a->color.begin());at+=3;
          for(auto& value:a->adjustments){if(p[at]>20)return fail("Invalid saved appearance adjustment");value=int8_t(int(p[at++])-10);}
          if(a->race?!catalog_->pipboy.appearance.Valid(*a,female):*a!=fo3character::Appearance{})
            return fail("Invalid saved appearance");
        }
        if(next.appearanceDraft.race&&!next.appearanceMenuOwner)return fail("Orphaned appearance draft");
      }
      if(version>=36){
        if(payload.size()-at<12||fo3esm::ReadU32(p+at)!=0x31444941)return fail("Missing active Aid state");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>MaxActiveAid||payload.size()-at<20ull*count+4)return fail("Invalid active Aid count");
        for(uint32_t i=0;i<count;++i,at+=20){
          const uint64_t time=fo3esm::ReadU32(p+at+12)|(uint64_t(fo3esm::ReadU32(p+at+16))<<32);
          double remaining;std::memcpy(&remaining,&time,sizeof(remaining));
          next.activeAid.push_back({fo3esm::ReadU32(p+at),fo3esm::ReadU32(p+at+4),
                                    fo3esm::ReadF32(p+at+8),remaining});
        }
        const auto addictions=fo3esm::ReadU32(p+at);at+=4;
        if(addictions>catalog_->pipboy.effectSpells.size()||
           (version>=37?payload.size()-at<4ull*addictions+8:payload.size()-at!=4ull*addictions))
          return fail("Invalid saved addictions");
        for(uint32_t i=0;i<addictions;++i,at+=4)
          if(!next.addictions.insert(fo3esm::ReadU32(p+at)).second)return fail("Duplicate saved addiction");
        if(!ValidateAidState(next))return fail("Invalid active Aid state");
      }
      if(version>=37){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x314d424c)return fail("Missing limb damage state");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>150000||(version>=39?payload.size()-at<12ull*count+8:payload.size()-at!=12ull*count))return fail("Invalid damaged limb count");
        for(uint32_t i=0;i<count;++i,at+=12){
          const uint64_t key=U64(p+at);
          const float damage=fo3esm::ReadF32(p+at+8);
          if(!catalog_->actorPlacements.count(uint32_t(key>>32))||uint32_t(key)>=14||
             !std::isfinite(damage)||damage<=0||damage>1||!next.actorLimbDamage.emplace(key,damage).second)
            return fail("Invalid damaged limb");
        }
      }
      if(version>=39){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x314a424f)return fail("Missing object damage");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>catalog_->references.size()||(version>=42?payload.size()-at<size_t(count)*8+8:payload.size()-at!=size_t(count)*8))return fail("Invalid object damage count");
        for(uint32_t i=0;i<count;++i,at+=8){
          const auto ref=fo3esm::ReadU32(p+at);const auto damage=fo3esm::ReadF32(p+at+4);
          const auto placed=catalog_->references.find(ref);
          if(placed==catalog_->references.end())return fail("Unknown damaged object");
          const auto def=catalog_->destructibles.find(placed->second.base);
          if(def==catalog_->destructibles.end()||!std::isfinite(damage)||damage<0||damage>def->second.health||
             (damage==0&&(def->second.stages.front().healthPercent!=100||!(def->second.stages.front().flags&1)))||
             !next.objectDamage.emplace(ref,damage).second)return fail("Invalid object damage");
        }
      }
      if(version>=42){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x31534949)return fail("Missing inventory script instances");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>50000||payload.size()-at<size_t(count)*20)return fail("Invalid inventory script count");
        std::unordered_map<uint64_t,Stack*> stacks;
        for(auto& stack:next.inventory)stacks.emplace(stack.id,&stack);
        for(auto& container:next.containers)for(auto& stack:container.second)stacks.emplace(stack.id,&stack);
        for(auto& weapon:next.worldWeapons)stacks.emplace(weapon.instance.id,&weapon.instance);
        std::unordered_set<uint32_t> runtimeRefs;
        for(uint32_t i=0;i<count;++i){
          if(payload.size()-at<20)return fail("Truncated inventory script instance");
          auto stack=stacks.find(U64(p+at));auto instance=std::make_shared<ItemScriptInstance>();
          instance->reference=fo3esm::ReadU32(p+at+8);
          const auto numbers=fo3esm::ReadU32(p+at+12),refs=fo3esm::ReadU32(p+at+16);at+=20;
          if(stack==stacks.end()||stack->second->scriptInstance||instance->reference<=0xff000000u||
             !runtimeRefs.insert(instance->reference).second||catalog_->references.count(instance->reference))
            return fail("Invalid inventory script identity");
          const auto binding=catalog_->eventBaseScripts.find(stack->second->formId);
          if(binding==catalog_->eventBaseScripts.end()||!catalog_->pipboy.scripts.count(binding->second))
            return fail("Missing original inventory script");
          const auto& vars=catalog_->pipboy.scripts.at(binding->second).variables;
          const uint64_t slots=uint64_t(numbers)+refs;
          if(slots>vars.size()||slots>(payload.size()-at)/8)return fail("Invalid inventory script locals");
          for(uint64_t n=0;n<slots;++n,at+=8){
            const auto slot=fo3esm::ReadU32(p+at);const auto var=vars.find(slot);
            if(var==vars.end()||!fo3script::DeclaredLocalKey(catalog_->pipboy,instance->reference,binding->second,var->second,n>=numbers))return fail("Invalid inventory script slot");
            if(n<numbers){
              const auto value=fo3esm::ReadF32(p+at+4);
              if(!std::isfinite(value)||!instance->numbers.emplace(slot,value).second)return fail("Invalid inventory numeric local");
            }else if(!instance->references.emplace(slot,fo3esm::ReadU32(p+at+4)).second)return fail("Duplicate inventory reference local");
          }
          stack->second->scriptInstance=std::move(instance);
        }
      }
      if(version>=44){
        if(payload.size()-at<12||fo3esm::ReadU32(p+at)!=0x31434e49)return fail("Missing actor incapacity");
        const auto forced=fo3esm::ReadU32(p+at+4);at+=8;
        if(forced>10000||payload.size()-at<4+size_t(forced)*4)return fail("Invalid unconscious actor count");
        for(uint32_t i=0;i<forced;++i,at+=4){
          const auto ref=fo3esm::ReadU32(p+at);
          if(!catalog_->actorPlacements.count(ref)||!next.unconsciousActors.insert(ref).second)return fail("Invalid unconscious actor");
        }
        const auto ghosts=fo3esm::ReadU32(p+at);at+=4;
        if(ghosts>10001||payload.size()-at<4+size_t(ghosts)*4)return fail("Invalid ghost count");
        for(uint32_t i=0;i<ghosts;++i,at+=4){
          const auto ref=fo3esm::ReadU32(p+at);
          if((ref!=PlayerRef&&!catalog_->actorPlacements.count(ref))||!next.ghostActors.insert(ref).second)return fail("Invalid ghost actor");
        }
        const auto timed=fo3esm::ReadU32(p+at);at+=4;
        if(timed>10000||payload.size()-at<size_t(timed)*8)return fail("Invalid knockout count");
        for(uint32_t i=0;i<timed;++i,at+=8){
          const auto ref=fo3esm::ReadU32(p+at);const float remaining=fo3esm::ReadF32(p+at+4);
          if(!catalog_->actorPlacements.count(ref)||!std::isfinite(remaining)||remaining<=0||
             !next.actorKnockouts.emplace(ref,remaining).second)return fail("Invalid actor knockout");
        }
      }
      if(version>=45){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x31524c4b)return fail("Missing death attribution");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>catalog_->actorPlacements.size()||payload.size()-at<size_t(count)*8)return fail("Invalid death attribution count");
        for(uint32_t i=0;i<count;++i,at+=8){
          const auto victim=fo3esm::ReadU32(p+at),killer=fo3esm::ReadU32(p+at+4);
          if(!catalog_->actorPlacements.count(victim)||(killer!=PlayerRef&&!catalog_->actorPlacements.count(killer))||
             !next.actorKillers.emplace(victim,killer).second)return fail("Invalid actor death attribution");
        }
      }
      if(version>=46){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x31485350)return fail("Missing ragdoll pushes");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>next.actors.size())return fail("Invalid ragdoll push count");
        for(uint32_t i=0;i<count;++i){
          if(payload.size()-at<8)return fail("Missing actor push");
          const auto ref=fo3esm::ReadU32(p+at),n=fo3esm::ReadU32(p+at+4);at+=8;
          const auto actor=next.actors.find(ref);
          if(!n||n>64||payload.size()-at<size_t(n)*16||actor==next.actors.end()||
             next.ragdollPushes.count(ref))return fail("Invalid saved ragdoll push");
          auto& pushes=next.ragdollPushes[ref];
          for(unsigned j=0;j<n;++j,at+=16){
            RagdollPush push;push.speed=fo3esm::ReadF32(p+at+12);
            for(unsigned k=0;k<3;++k)push.originOffset[k]=fo3esm::ReadF32(p+at+4*k);
            if(!std::isfinite(push.speed)||!std::all_of(push.originOffset.begin(),push.originOffset.end(),
               [](float v){return std::isfinite(v);}))return fail("Invalid ragdoll velocity");
            pushes.push_back(push);
          }
        }
      }
      if(version>=47){
        if(payload.size()-at<12||fo3esm::ReadU32(p+at)!=0x31584645)return fail("Missing saved magic effects");
        const auto shaders=fo3esm::ReadU32(p+at+4);at+=8;
        const size_t shaderBytes=version>=49?20:16;
        if(shaders>1024||payload.size()-at<shaderBytes*shaders+4)return fail("Invalid saved shader count");
        for(unsigned i=0;i<shaders;++i,at+=shaderBytes){
          const auto target=fo3esm::ReadU32(p+at),shader=fo3esm::ReadU32(p+at+4);
          ShaderPlayback play{fo3esm::ReadF32(p+at+8),fo3esm::ReadF32(p+at+12),
                              version>=49?fo3esm::ReadU32(p+at+16):target^(shader*2654435761u)};
          if((target!=PlayerRef&&!catalog_->references.count(target))||!catalog_->pipboy.effectShaders.count(shader)||
             !std::isfinite(play.elapsed)||play.elapsed<0||!std::isfinite(play.duration)||(play.duration<0&&play.duration!=-1)||
             !next.magicShaders.emplace(std::make_pair(target,shader),play).second)return fail("Invalid saved magic shader");
        }
        const auto count=fo3esm::ReadU32(p+at);at+=4;
        if(count>1024||payload.size()-at<20ull*count+4)return fail("Invalid saved enchantment count");
        for(unsigned i=0;i<count;++i,at+=20){
          PlacedEffect entry{fo3esm::ReadU32(p+at),fo3esm::ReadU32(p+at+4),fo3esm::ReadU32(p+at+8),
                             fo3esm::ReadF32(p+at+12),fo3esm::ReadF32(p+at+16)};
          const auto enchant=catalog_->pipboy.enchantments.find(entry.enchantment);
          if((entry.target!=PlayerRef&&!catalog_->actorPlacements.count(entry.target))||enchant==catalog_->pipboy.enchantments.end()||
             entry.index>=enchant->second.effects.size())return fail("Invalid saved enchantment binding");
          const auto& effect=enchant->second.effects[entry.index];
          const auto m=catalog_->pipboy.magic.find(effect.id);
          if(m==catalog_->pipboy.magic.end()||(m->second.archetype!=fo3pipdata::MagicScript&&m->second.archetype!=fo3pipdata::MagicValue)||
             !std::isfinite(entry.remaining)||entry.remaining<=0||entry.remaining>effect.duration||
             !std::isfinite(entry.magnitude)||entry.magnitude<0||entry.magnitude>float(effect.magnitude))return fail("Invalid saved enchantment timing");
          next.placedEffects.push_back(entry);
        }
        const auto hits=fo3esm::ReadU32(p+at);at+=4;
        if(hits>1024||payload.size()-at<12ull*hits)return fail("Invalid saved blast count");
        for(unsigned i=0;i<hits;++i,at+=12){
          PlacedBlastHit hit{fo3esm::ReadU32(p+at),fo3esm::ReadU32(p+at+4),fo3esm::ReadF32(p+at+8)};
          const auto blast=catalog_->explosions.find(hit.explosion);
          if(blast==catalog_->explosions.end()||(hit.target!=PlayerRef&&!catalog_->actorPlacements.count(hit.target))||
             !std::isfinite(hit.distance)||hit.distance<0||!(hit.distance<blast->second.radius))return fail("Invalid saved blast hit");
          next.placedBlastHits.push_back(hit);
        }
      }
      if(version>=48){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x314d4e41)return fail("Missing object animations");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>(payload.size()-at)/26)return fail("Invalid object animation count");
        for(uint32_t i=0;i<count;++i){
          if(payload.size()-at<25)return fail("Truncated object animation");
          const auto ref=fo3esm::ReadU32(p+at),length=fo3esm::ReadU32(p+at+21);
          const auto phaseBits=U64(p+at+4),durationBits=U64(p+at+12);
          double phase,duration;std::memcpy(&phase,&phaseBits,8);std::memcpy(&duration,&durationBits,8);
          const auto loop=p[at+20];at+=25;
          if(!catalog_->references.count(ref)||!length||length>payload.size()-at||
             !std::isfinite(phase)||phase<0||!std::isfinite(duration)||duration<0||loop>1||(!loop&&phase>duration))
            return fail("Invalid object animation");
          std::string group(reinterpret_cast<const char*>(p+at),length);at+=length;
          if(group.find(char(0))!=std::string::npos||!restoredAnimations.emplace(ref,
             fo3script::AnimationRun{std::move(group),-phase,duration,bool(loop)}).second)return fail("Invalid object animation binding");
        }
      }
      if(version>=50){
        if(payload.size()-at<12||fo3esm::ReadU32(p+at)!=0x31524f41)return fail("Missing actor orders");
        const auto styles=fo3esm::ReadU32(p+at+4);at+=8;
        if(styles>(payload.size()-at-4)/8)return fail("Truncated actor combat styles");
        for(uint32_t i=0;i<styles;++i,at+=8){
          const auto actor=fo3esm::ReadU32(p+at),style=fo3esm::ReadU32(p+at+4);
          const auto def=catalog_->weapons.styles.find(style);
          if((actor!=PlayerRef&&!catalog_->actorPlacements.count(actor))||def==catalog_->weapons.styles.end()||
             !def->second.valid||!next.combatStyleOverrides.emplace(actor,style).second)return fail("Invalid actor combat style");
        }
        const auto teammates=fo3esm::ReadU32(p+at);at+=4;
        if(teammates>(payload.size()-at)/4)return fail("Truncated player teammates");
        for(uint32_t i=0;i<teammates;++i,at+=4){
          const auto actor=fo3esm::ReadU32(p+at);
          if(actor==PlayerRef||!catalog_->actorPlacements.count(actor)||
             !next.playerTeammates.insert(actor).second)return fail("Invalid player teammate");
        }
      }
      if(version>=51){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x314e574f)return fail("Missing ownership changes");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(count>(payload.size()-at)/8)return fail("Invalid ownership change count");
        for(uint32_t i=0;i<count;++i,at+=8){
          const auto target=fo3esm::ReadU32(p+at),owner=fo3esm::ReadU32(p+at+4);
          if((!catalog_->references.count(target)&&(!owner||!catalog_->cellOwnership.count(target)))||
             (owner&&OwnershipBase(owner)!=owner)||!next.ownerOverrides.emplace(target,owner).second)
            return fail("Invalid saved ownership");
        }
      }
      if(version>=52){
        if(payload.size()-at<8||fo3esm::ReadU32(p+at)!=0x3143524d)return fail("Missing merchant container links");
        const auto count=fo3esm::ReadU32(p+at+4);at+=8;
        if(payload.size()-at!=8ull*count)return fail("Invalid merchant link count");
        for(uint32_t i=0;i<count;++i,at+=8){
          const auto actor=fo3esm::ReadU32(p+at),chest=fo3esm::ReadU32(p+at+4);
          if(!ValidMerchantLink(actor,chest)||(chest&&!(catalog_->references.at(chest).flags&0x400))||
             !next.merchantContainerOverrides.emplace(actor,chest).second)return fail("Invalid saved merchant link");
        }
      }
      if(at!=payload.size())return fail("Trailing player save data");
    }
    if (version == 3 && at != payload.size())
      return fail("Trailing container save data");
  }
  // Resource validation must use the restored SPECIAL values, not the ESM
  // baseline. A character with 10 END/AGI may have higher HP/AP limits.
  const auto& rule=catalog_->rules;
  const float maxHealth=next.baseHealth+(next.special[2]+rule.healthEnduranceOffset)*rule.healthEnduranceMult+
      (next.level-1)*rule.healthLevelMult+AidModifier(next,16);
  const float maxAp=std::max(0.f,rule.apBase+EffectiveSpecial(next,5)*rule.apMult+AidModifier(next,12));
  // Older saves used unmodified resources even if radiation was already high.
  if(version<36&&next.pipboy.radiation>0&&next.apSpent<=rule.apBase+next.special[5]*rule.apMult)
    next.apSpent=std::min(next.apSpent,maxAp);
  // Legacy v1-v14 catalogues may have zero maximum health.
  if(!std::isfinite(maxHealth)||(version>=15&&maxHealth<=0)||next.healthDamage>maxHealth||
     !std::isfinite(maxAp)||maxAp<0||next.apSpent>maxAp)
    return fail("Invalid saved player resources");
  for(const auto& global:next.pipboy.mutableGlobals) {
    if(!catalog_->globals.count(global.first)||global.first==catalog_->hourGlobal||global.first==catalog_->dayGlobal||global.first==catalog_->monthGlobal||global.first==catalog_->yearGlobal||global.first==catalog_->timeScaleGlobal||
       (global.first==catalog_->daysPassedGlobal&&std::abs(global.second)>1000001.f))
      return fail("Invalid mutable script global");
  }
  if (version < 5 && !MigrateWeaponInstances(next))
    return fail("Legacy weapon inventory exceeds instance limits");
  next.damageModelRevision=state_.damageModelRevision+(next.objectDamage!=state_.objectDamage);
  friendlyPlayerHits_.clear();
  state_ = std::move(next);
  questScriptClock_=questScriptAccumulator_=referenceScriptAccumulator_=0;questScriptLastTicks_.clear();
  pendingKarmaEvents_.clear();pendingTheftEvents_.clear();pendingQuestNotices_.clear();pendingScriptItems_.clear();
  pendingExperienceNotices_.clear();pendingLocationNotices_.clear();
  scriptPlayerHeading_=0;scriptPlayerHeadingKnown_=false;ClearScriptActorFurniture();
  pendingScriptActions_.clear();scriptActorMoves_.clear();scriptActorProcedures_.clear();scriptTalking_.clear();scriptPlayingIdles_.clear();scriptDetection_.clear();scriptAnimations_=std::move(restoredAnimations);scriptRuntimeSeconds_=scriptElapsedSeconds_=0;scriptInsideTriggers_.clear();scriptActorInsideTriggers_.clear();++scriptRuntimeGeneration_;
  scriptPrompts_=restoredPrompts;pendingScriptMessages_=std::move(restoredPrompts);scriptButtons_=std::move(restoredButtons);
  pendingScriptSounds_.clear();pendingBarters_.clear();pendingRepairs_.clear();EndContainerInteraction();
  ++revision_;
  return true;
}
bool Session::Flush(std::string &error) {
  error.clear();
  if (saveBlocked) {
    error = "Existing player save was rejected and is preserved";
    return false;
  }
  if (player.Health() <= 0) {
    error = "Dead player state cannot replace the saved checkpoint";
    return false;
  }
  if (savedRevision == player.Revision())
    return true;
  if (!player.Save(savePath, error))
    return false;
  savedRevision = player.Revision();
  return true;
}
} // namespace fo3player

#include "fo3-ownership-state.inc"
#include "fo3-lock-state.inc"
