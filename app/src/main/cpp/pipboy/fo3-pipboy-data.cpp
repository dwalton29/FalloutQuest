#include "fo3-pipboy-data.h"
#include "data/fo3-esm-reader.h"
#include "weapons/fo3-weapon-data.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <queue>
#include <functional>
namespace fo3pipdata {
namespace {
struct Sub {
  std::string type;
  const uint8_t *p;
  uint32_t n;
};
using Subs = std::vector<Sub>;
const Sub *Find(const Subs &s, const char *t) {
  for (auto &v : s)
    if (v.type == t)
      return &v;
  return nullptr;
}
uint32_t U(const Sub *s, uint32_t offset = 0) {
  return s && s->n >= offset + 4 ? fo3esm::ReadU32(s->p + offset) : 0;
}
std::string Text(const Subs &s, const char *t) {
  auto v = Find(s, t);
  return v ? fo3esm::ZString(v->p, v->n) : "";
}
Condition Cond(const Sub &s) {
  Condition c;
  if (s.n == 20 || s.n == 24 || s.n >= 28) {
    c.flags = s.p[0];
    c.value = fo3esm::ReadF32(s.p + 4);
    c.function = fo3esm::ReadU16(s.p + 8);
    c.a = fo3esm::ReadU32(s.p + 12);
    c.b = fo3esm::ReadU32(s.p + 16);
    if (s.n >= 24) c.run = fo3esm::ReadU32(s.p + 20);
    if (s.n >= 28) c.reference = fo3esm::ReadU32(s.p + 24);
  }
  return c;
}
std::vector<Effect> Effects(const Subs& subs) {
  std::vector<Effect> effects;
  for(const auto& sub:subs){
    if(sub.type=="EFID"&&sub.n==4){
      effects.emplace_back();
      effects.back().id=U(&sub);
    }else if(sub.type=="EFIT"&&sub.n==20&&!effects.empty()){
      auto& e=effects.back();
      e.magnitude=U(&sub);e.area=U(&sub,4);e.duration=U(&sub,8);
      e.range=U(&sub,12);e.av=U(&sub,16);
    }else if(sub.type=="CTDA"&&!effects.empty()){
      effects.back().conditions.push_back(Cond(sub));
    }
  }
  return effects;
}
Placement Place(uint32_t flags, const Subs &s, uint32_t cell, uint32_t world) {
  Placement p;
  p.flags = flags;
  p.cell = cell;
  p.world = world;
  p.base = U(Find(s, "NAME"));
  auto d = Find(s, "DATA");
  if (d && d->n == 24) {
    p.x = fo3esm::ReadF32(d->p);
    p.y = fo3esm::ReadF32(d->p + 4);
    p.z = fo3esm::ReadF32(d->p + 8);
    p.rx=fo3esm::ReadF32(d->p+12);p.ry=fo3esm::ReadF32(d->p+16);p.rz=fo3esm::ReadF32(d->p+20);
  }
  if(auto scale=Find(s,"XSCL");scale&&scale->n==4)p.scale=fo3esm::ReadF32(scale->p);
  p.openByDefault=Find(s,"ONAM")!=nullptr;
  p.owner=U(Find(s,"XOWN"));
  auto e = Find(s, "XESP");
  if (e && e->n >= 5) {
    p.parent = U(e);
    p.opposite = e->p[4] & 1;
  }
  return p;
}
} // namespace
std::string VoicePath(const Definitions &d, const Info &i, const Response &r,
                      uint32_t voice) {
  auto v = d.voices.find(voice);
  if (v == d.voices.end())
    return {};
  char tail[40];
  std::snprintf(tail, sizeof(tail), "_%08x_%u", i.id, r.number);
  // Resolve by exact INFO/response identity in the installed voice directory.
  // Never guess/truncate the authored filename prefix or synthesize a playlist.
  return "@voice:" + v->second + ":" + tail;
}
bool Relevant(const std::string &t) {
  return t=="WATR" || t == "EXPL" || t == "AVIF" || t == "MESG" || t == "ANIO" || t == "IDLM" || t == "FURN" || t == "TERM" || t == "RADS" || t == "WRLD" || t == "PERK" || t == "QUST" ||
         t == "MGEF" || t == "ENCH" || t == "EFSH" || t == "DEBR" || t == "SPEL" || t == "TACT" || t == "INFO" || t == "DIAL" ||
         t == "RACE" || t == "HAIR" || t == "EYES" || t == "HDPT" || t == "FLST" || t == "IDLE" || t == "SOUN" || t == "VTYP" || t == "SCPT" || t == "NPC_" || t == "CREA" || t == "PACK";
}
void Decode(Definitions &d, const std::string &t, uint32_t id, uint32_t flags,
            const std::vector<uint8_t> &bytes, uint32_t cell, uint32_t world,
            uint32_t topic) {
  Subs s;
  fo3esm::WalkSubrecords(bytes,
                         [&](const char *tag, const uint8_t *p, uint32_t n) {
                           s.push_back({std::string(tag, 4), p, n});
                         });
  // Result scripts occur in SCPT, QUST, INFO, terminal entries and patrol
  // records. Keep their authored SCRO dependencies independently of map targets.
  for(const auto& v:s){
    if(v.type=="SCRO"&&v.n==4)d.scriptReferencedForms.insert(U(&v));
    if(v.type=="CTDA"){
      const auto condition=Cond(v);
      if(condition.function==1){
        if(condition.a)d.scriptReferencedForms.insert(condition.a);
        if(condition.run==2&&condition.reference)d.scriptReferencedForms.insert(condition.reference);
      }
    }
  }
  const auto editor=Text(s,"EDID");
  auto editorKey=editor;
  if(!editorKey.empty()) { for(auto& c:editorKey)c=char(std::tolower((unsigned char)c));d.formNames[editorKey]=id; }
  if(t=="ACTI"&&U(Find(s,"WNAM")))d.waterSources[id]=U(Find(s,"WNAM"));
  if(t=="WATR"&&U(Find(s,"XNAM")))d.waterSpells[id]=U(Find(s,"XNAM"));
  if(t=="GMST"){
    const auto v=Find(s,"DATA");if(!v||v->n!=4)return;
    const float value=editor.empty()?0:editor[0]=='i'?float(int32_t(U(v))):fo3esm::ReadF32(v->p);
    if(!std::isfinite(value))return;
    if(editor.rfind("fSpeech",0)==0||editor.rfind("fDisp",0)==0||
       editor.rfind("iSpeechChallengeDifficulty",0)==0||editor.rfind("iXPRewardSpeechChallenge",0)==0)
      d.speechSettings[editor]=value;
    else if(editor=="fSayOncePerDayInfoTimer"&&value>=0)d.sayOncePerDayHours=value;
    else if(editor=="iXPRewardDiscoverMapMarker"&&value>=0&&value<=1000000)d.discoveryXP=uint32_t(value);
    else if(editor=="iMapMarkerRevealDistance"&&value>0)d.discoveryRadius=value;
    else if(editor=="iMapMarkerVisibleDistance"&&value>0)d.markerVisibleDistance=value;
    else if(editor=="fMoveBaseSpeed"&&value>0)d.travelWalkSpeed=value;
    else if(editor=="fHostileActorExteriorDistance"&&value>0)d.hostileExteriorDistance=value;
    else if(editor=="fHostileActorInteriorDistance"&&value>0)d.hostileInteriorDistance=value;
    else if(editor=="fWorldMapMinZoom"&&value>0)d.worldZoomMin=value;
    else if(editor=="fWorldMapMaxZoom"&&value>0)d.worldZoomMax=value;
    else if(editor=="fLocalMapMinZoom"&&value>0)d.localZoomMin=value;
    else if(editor=="fLocalMapMaxZoom"&&value>0)d.localZoomMax=value;
  }
  else if(t=="AVIF"){
    // These are the original Fallout3.esm actor-value record EDIDs;
    // do not infer illustration filenames from English UI labels.
    static constexpr std::array<const char*,14> skillEdids{
      "AVBarter","AVBigGuns","AVEnergyWeapons","AVExplosives",
      "AVLockpick","AVMedicine","AVMeleeWeapons","AVRepair",
      "AVScience","AVSmallGuns","AVSneak","AVSpeech",nullptr,"AVUnarmed"
    };
    for(size_t i=0;i<skillEdids.size();++i)
      if(skillEdids[i]&&editor==skillEdids[i]){
        d.skills[i]={Text(s,"FULL"),Text(s,"DESC"),Text(s,"ICON")};
        break;
      }
    static constexpr std::array<const char*,7> specialEdids{
      "AVStrength","AVPerception","AVEndurance","AVCharisma",
      "AVIntelligence","AVAgility","AVLuck"
    };
    for(size_t i=0;i<specialEdids.size();++i)
      if(editor==specialEdids[i]){
        d.special[i]={Text(s,"FULL"),Text(s,"DESC"),Text(s,"ICON")};
        break;
      }
  }
  else if(t=="TERM") {
    Terminal terminal;terminal.name=Text(s,"FULL");terminal.description=Text(s,"DESC");terminal.model=Text(s,"MODL");
    terminal.password=U(Find(s,"PNAM"));terminal.sound=U(Find(s,"SNAM"));terminal.script=U(Find(s,"SCRI"));
    const auto data=Find(s,"DNAM");terminal.valid=data&&(data->n==3||data->n==4);
    if(terminal.valid){terminal.difficulty=data->p[0];terminal.flags=data->p[1];terminal.server=data->p[2];
      terminal.valid=terminal.difficulty<=5&&terminal.server<10;}
    TerminalEntry* entry=nullptr;
    for(const auto& v:s){
      if(v.type=="ITXT"){terminal.entries.emplace_back();entry=&terminal.entries.back();entry->text=fo3esm::ZString(v.p,v.n);continue;}
      if(!entry)continue;
      if(v.type=="RNAM")entry->result=fo3esm::ZString(v.p,v.n);
      else if(v.type=="ANAM"){if(v.n!=1)terminal.valid=false;else entry->flags=v.p[0];}
      else if(v.type=="INAM")entry->note=U(&v);
      else if(v.type=="TNAM")entry->submenu=U(&v);
      else if(v.type=="CTDA"){if(v.n!=20&&v.n!=24&&v.n!=28)terminal.valid=false;else entry->conditions.push_back(Cond(v));}
      else if(v.type=="SCHR"||v.type=="SCDA"||v.type=="SCTX"||v.type=="SCRO"||v.type=="SCRV"||v.type=="SLSD"||v.type=="SCVR"){
        auto& r=entry->script;r.records.push_back({v.type,std::vector<uint8_t>(v.p,v.p+v.n)});
        if(v.type=="SCHR")r.header.assign(v.p,v.p+v.n);
        if(v.type=="SCDA")r.compiled.assign(v.p,v.p+v.n);
        if(v.type=="SCTX")r.source=fo3esm::ZString(v.p,v.n);
        if((v.type=="SCRO"||v.type=="SCRV")&&v.n==4)r.references.push_back(U(&v));
      }
    }
    d.terminals[id]=std::move(terminal);
  }
  else if(t=="FLST") {for(auto& v:s)if(v.type=="LNAM"&&v.n==4)d.formLists[id].push_back(U(&v));}
  else if(t=="RACE"){
    auto voices=Find(s,"VTCK");if(voices&&voices->n>=8)d.raceVoices[id]={U(voices),U(voices,4)};
    auto data=Find(s,"DATA");if(data&&data->n==36&&(U(data,32)&4))d.childRaces.insert(id);
    if(data&&data->n==36&&(U(data,32)&1)&&!(U(data,32)&4)){
      auto& race=d.appearance.races[id];
      race.name=Text(s,"FULL");
      if(const auto* hair=Find(s,"DNAM");hair&&hair->n==8)race.defaultHair={U(hair),U(hair,4)};
      for(const auto& sub:s){
        if(sub.type=="HNAM"||sub.type=="ENAM"){
          auto& options=sub.type=="HNAM"?race.hair:race.eyes;
          for(uint32_t offset=0;offset+4<=sub.n;offset+=4)options.push_back(U(&sub,offset));
        }
      }
      const auto clamp=[&](const char* name){
        const auto* value=Find(s,name);
        return value&&value->n==4?fo3esm::ReadF32(value->p):0.f;
      };
      race.shapeClamp=clamp("PNAM");race.textureClamp=clamp("UNAM");
    }
    d.raceAges[id]={U(Find(s,"YNAM")),U(Find(s,"ONAM"))};
    if(data&&data->n==36){const float male=fo3esm::ReadF32(data->p+16),female=fo3esm::ReadF32(data->p+20);
      if(std::isfinite(male)&&std::isfinite(female)&&male>0&&female>0&&male<=10&&female<=10)d.raceHeights[id]={male,female};}
    bool body=false;size_t sex=0;uint32_t slot=UINT32_MAX;
    for(const auto& v:s){
      if(v.type=="NAM0"||v.type=="HNAM"||v.type=="ENAM")body=false;
      else if(v.type=="NAM1"){body=true;slot=UINT32_MAX;}
      else if(v.type=="MNAM"&&body){sex=0;slot=UINT32_MAX;}
      else if(v.type=="FNAM"&&body){sex=1;slot=UINT32_MAX;}
      else if(v.type=="INDX"&&v.n==4)slot=U(&v);
      else if(v.type=="MODL"&&body&&slot<3)d.raceBodyModels[id][sex][slot]=fo3esm::ZString(v.p,v.n);
    }
  }
  else if(t=="HAIR"||t=="EYES"||t=="HDPT"){
    const auto* data=Find(s,"DATA");
    if(data&&data->n==1&&(data->p[0]&1)){
      auto& options=t=="HAIR"?d.appearance.hair:t=="EYES"?d.appearance.eyes:d.appearance.beards;
      auto name=Text(s,"FULL");
      options[id]={name.empty()?editor:std::move(name),data->p[0]};
    }
  }
  else if(t=="FURN") {auto& f=d.furniture[id];f.model=Text(s,"MODL");f.editor=editor;auto m=Find(s,"MNAM");f.markers=U(m);f.valid=m&&m->n==4&&!f.model.empty();}
  else if(t=="IDLE") { d.idleModels[id]=Text(s,"MODL");d.idleParents[id]=U(Find(s,"ANAM")); for(const auto& v:s)if(v.type=="CTDA")d.idleConditions[id].push_back(Cond(v)); }
  else if(t=="TERM") {d.terminalBases.insert(id);}
  else if(t=="ANIO") {const auto idle=U(Find(s,"DATA"));if(idle)d.idleAnimationObjects.insert(idle);}
  else if(t=="IDLM") {
    auto& m=d.idleMarkers[id];const auto f=Find(s,"IDLF"),c=Find(s,"IDLC"),timer=Find(s,"IDLT"),a=Find(s,"IDLA");
    if(f&&f->n==1&&c&&(c->n==1||c->n==4)&&timer&&timer->n==4&&a&&a->n==uint32_t(c->p[0])*4){
      m.flags=f->p[0];m.timer=fo3esm::ReadF32(timer->p);m.valid=std::isfinite(m.timer)&&m.timer>=0&&(m.flags&~5u)==0;
      for(uint32_t off=0;off<a->n;off+=4)m.animations.push_back(U(a,off));
    }
  }
  else if (t == "RADS") {
    const auto data = Find(s, "DATA");
    if (data && data->n == 8)
      d.radiationStages[id] = {U(data), U(data, 4)};
  } else if (t == "DOOR")
    d.doorBases.insert(id);
  else if (t == "WRLD") {
    World w;
    w.name = Text(s, "FULL");
    w.image = Text(s, "ICON");
    w.parent = U(Find(s, "WNAM"));
    auto f = Find(s, "PNAM");
    if (f && f->n >= 2)
      w.parentFlags = fo3esm::ReadU16(f->p);
    auto m = Find(s, "MNAM");
    if (m && m->n == 16) {
      w.width = int32_t(U(m));
      w.height = int32_t(U(m, 4));
      w.nwX = int16_t(fo3esm::ReadU16(m->p + 8));
      w.nwY = int16_t(fo3esm::ReadU16(m->p + 10));
      w.seX = int16_t(fo3esm::ReadU16(m->p + 12));
      w.seY = int16_t(fo3esm::ReadU16(m->p + 14));
      w.valid = w.seX >= w.nwX && w.nwY >= w.seY && w.width > 0 && w.height > 0;
    }
    auto o = Find(s, "ONAM");
    if (o && o->n == 12) {
      w.scale = fo3esm::ReadF32(o->p);
      w.offsetX = fo3esm::ReadF32(o->p + 4);
      w.offsetY = fo3esm::ReadF32(o->p + 8);
    }
    const auto lo=Find(s,"NAM0"),hi=Find(s,"NAM9");
    if(lo&&hi&&lo->n==8&&hi->n==8){
      w.centreX=(fo3esm::ReadF32(lo->p)+fo3esm::ReadF32(hi->p))*.5f;
      w.centreY=(fo3esm::ReadF32(lo->p+4)+fo3esm::ReadF32(hi->p+4))*.5f;
    }
    f = Find(s, "DATA");
    if (f && f->n)
      w.flags = f->p[0];
    w.valid = w.valid && std::isfinite(w.scale) && w.scale >= 0 && std::isfinite(w.centreX) && std::isfinite(w.centreY) && std::isfinite(w.offsetX) && std::isfinite(w.offsetY);
    d.worlds[id] = std::move(w);
  } else if (t == "CELL") {
    d.cellWorlds[id] = world;
    if(!editorKey.empty())d.cellEditors.emplace(id,std::move(editorKey));
    if(auto grid=Find(s,"XCLC");grid&&grid->n>=8){
      const int32_t x=int32_t(U(grid)),y=int32_t(U(grid,4));
      d.cellGrids[id]={x,y};
      if(world)d.exteriorCells[{world,x,y}]=id;
    }
  }
  else if (t == "REFR" || t == "ACHR" || t == "ACRE") {
    auto p = Place(flags, s, cell, world);
    p.linkedReference=U(Find(s,"XLKR"));
    if(auto xtel=Find(s,"XTEL");xtel&&xtel->n>=28)p.teleportRef=U(xtel);
    if(auto primitive=Find(s,"XPRM")){
      TriggerPrimitive trigger;
      if(primitive->n==32){
        trigger.kind=fo3esm::ReadU32(primitive->p+28);
        trigger.valid=trigger.kind==1||trigger.kind==2;
        for(size_t i=0;i<3;++i){trigger.bounds[i]=fo3esm::ReadF32(primitive->p+4*i);
          trigger.valid=trigger.valid&&std::isfinite(trigger.bounds[i])&&trigger.bounds[i]>0;}
      }
      d.triggerPrimitives.emplace(id,trigger);
    }
    if(auto wait=Find(s,"XPRD");wait&&wait->n==4)p.patrolWait=fo3esm::ReadF32(wait->p);
    p.patrolAction=U(Find(s,"INAM"))||U(Find(s,"TNAM"));
    for(const auto& v:s)if((v.type=="SCDA"&&v.n)||(v.type=="SCTX"&&v.n>1))p.patrolAction=true;
    if(t=="ACHR"||t=="ACRE"||(t=="REFR"&&d.dialogueActors.count(p.base))) d.referenceScripts[id]={editor,p.base};
    if (p.base == 0x10 && Find(s, "XMRK")) {
      Marker m;
      static_cast<Placement &>(m) = p;
      m.name = Text(s, "FULL");
      if(auto radius=Find(s,"XRDS");radius&&radius->n==4){const float r=fo3esm::ReadF32(radius->p);if(std::isfinite(r)&&r>0)m.radius=r;}
      auto f = Find(s, "FNAM");
      if (f && f->n)
        m.mapFlags = f->p[0];
      f = Find(s, "TNAM");
      if (f && f->n)
        m.type = f->p[0];
      d.markers[id] = std::move(m);
    }
    auto r = Find(s, "XRDO");
    if (r && r->n == 16) {
      Transmitter x;
      static_cast<Placement &>(x) = p;
      x.radius = fo3esm::ReadF32(r->p);
      x.range = U(r, 4);
      x.staticPercent = fo3esm::ReadF32(r->p + 8);
      x.position = U(r, 12);
      x.reference=id;
      d.transmitters[id] = x;
    } // Retain only quest targets after finalization.
    d.targets[id] = p;
  } else if (t == "QUST") {
    Quest q;
    q.name = Text(s, "FULL");
    q.editor = Text(s, "EDID");
    q.icon = Text(s, "ICON");
    q.script = U(Find(s, "SCRI"));
    auto v = Find(s, "DATA");
    if (v && v->n >= 2) {
      q.flags = v->p[0];
      q.priority = v->p[1];
      q.scriptDelay=(v->n>=8&&!(q.flags&16))?fo3esm::ReadF32(v->p+4):5.f;
      if(q.scriptDelay==0)q.scriptDelay=5.f; // supplied FALLOUT.INI default
      if(!std::isfinite(q.scriptDelay)||q.scriptDelay<0)q.diagnostics.push_back("Invalid quest script delay");
    }
    if(!v||v->n<2)q.diagnostics.push_back("QUST "+std::to_string(id)+" malformed DATA");
    Stage *stage = nullptr;
    StageItem *item=nullptr;
    Objective *obj = nullptr;
    ObjectiveTarget *target=nullptr;
    auto invalid=[&](const Sub& a){q.diagnostics.push_back("QUST "+std::to_string(id)+" malformed/orphan "+a.type);};
    for (auto &a : s) {
      if (a.type == "INDX") {
        if(a.n!=2){invalid(a);stage=nullptr;}else {
          auto index=fo3esm::ReadU16(a.p);
          if(q.stages.count(index))invalid(a);
          q.stageOrder.push_back(index);stage=&q.stages[index];
        }
        obj=nullptr;item=nullptr;target=nullptr;
      } else if (a.type == "QOBJ") {
        if(a.n!=4){invalid(a);obj=nullptr;}else {
          auto index=U(&a);if(q.objectives.count(index))invalid(a);
          q.objectiveOrder.push_back(index);obj=&q.objectives[index];
        }
        stage=nullptr;item=nullptr;target=nullptr;
      } else if (a.type == "QSDT") {
        if(!stage||a.n!=1){invalid(a);item=nullptr;}else {
          stage->items.push_back({});item=&stage->items.back();item->flags=a.p[0];stage->flags|=item->flags;
        }
      } else if (a.type == "NNAM" && obj) obj->text=fo3esm::ZString(a.p,a.n);
      else if (a.type == "QSTA") {
        if(!obj||a.n!=8){invalid(a);target=nullptr;}else {
          obj->targets.push_back(U(&a));obj->targetItems.push_back({});target=&obj->targetItems.back();
          target->reference=U(&a);target->metadata.assign(a.p+4,a.p+a.n);
        }
      } else if (a.type == "CNAM") {
        if(!item)invalid(a);else {item->log=fo3esm::ZString(a.p,a.n);stage->logs.push_back(item->log);}
      } else if(a.type=="CTDA") {
        if(a.n!=20&&a.n!=24&&a.n!=28){invalid(a);continue;}
        if(obj){if(!target)invalid(a);else {target->conditions.push_back(Cond(a));obj->conditionalTargets=true;}}
        else if(stage){if(!item)invalid(a);else {item->conditions.push_back(Cond(a));stage->conditional=true;}}
        else q.conditions.push_back(Cond(a));
      } else if(a.type=="SCHR"||a.type=="SCDA"||a.type=="SCTX"||a.type=="SCRO"||a.type=="SCRV"||a.type=="SLSD"||a.type=="SCVR") {
        if(!item){invalid(a);continue;}
        auto& r=item->result;
        if(a.type=="SCHR"){if(a.n!=20)invalid(a);r.header.assign(a.p,a.p+a.n);}
        else if(a.type=="SCDA"){r.compiled.assign(a.p,a.p+a.n);stage->scripted|=a.n!=0;}
        else if(a.type=="SCTX"){r.source=fo3esm::ZString(a.p,a.n);stage->scripted|=!r.source.empty();}
        else if(a.type=="SCRO"||a.type=="SCRV"){if(a.n!=4)invalid(a);else r.references.push_back(U(&a));}
        // Retain every script subrecord, including reference kind and local metadata.
        r.records.push_back({a.type,std::vector<uint8_t>(a.p,a.p+a.n)});
      }
    }
    d.questNames[q.editor] = id;
    d.quests[id] = std::move(q);
  } else if (t == "MESG") {
    MessageDefinition message;
    message.title=Text(s,"FULL");
    message.text=Text(s,"DESC");
    for(const auto& sub:s)if(sub.type=="ITXT")message.buttons.push_back(fo3esm::ZString(sub.p,sub.n));
    message.displayFlags=U(Find(s,"DNAM"));
    message.displaySeconds=U(Find(s,"TNAM"));
    d.messages[id]=std::move(message);
  } else if (t == "PERK") {
    Perk p;
    p.name = Text(s, "FULL");
    p.description = Text(s, "DESC");
    p.icon = Text(s, "ICON");
    auto a = Find(s, "DATA");
    if (a && a->n >= 4) {
      p.minLevel = a->p[1];
      p.ranks = a->p[2];
      p.playable = a->p[3] != 0; // Original level-up selection DATA flag
      p.hidden = a->n > 4 && a->p[4];
    }
    PerkEffect *e = nullptr;
    uint8_t tab = 0;
    for (auto &v : s) {
      if (v.type == "PRKE" && v.n == 3) {
        tab=0;
        p.effects.push_back({});
        e = &p.effects.back();
        e->type = v.p[0];
        e->rank = v.p[1];
        e->priority = v.p[2];
      } else if (v.type == "PRKF")
        e = nullptr;
      else if (v.type == "CTDA" && !e)
        p.prerequisites.push_back(Cond(v));
      else if (e) {
        if (v.type == "DATA") {
          if (e->type == 0 && v.n == 8) {
            e->form = U(&v);
            e->stage = v.p[4];
          } else if (e->type == 1 && v.n == 4)
            e->form = U(&v);
          else if (e->type == 2 && v.n == 3) {
            e->entryPoint = v.p[0];
            e->function = v.p[1];
          }
        } else if (v.type == "PRKC" && v.n)
          tab = v.p[0];
        else if (v.type == "CTDA")
          e->conditions[tab].push_back(Cond(v));
        else if (v.type == "EPFT" && v.n)
          e->parameterType = v.p[0];
        else if (v.type == "EPF2")
          e->actionLabel=fo3esm::ZString(v.p,v.n);
        else if (v.type == "EPFD")
          e->parameters.assign(v.p, v.p + v.n);
        else if (v.type == "SCDA" && v.n)
          e->scripted = true;
      }
    }
    d.perks[id] = std::move(p);
  } else if (t == "NOTE") {
    Note n;
    for(const auto& link:s)if(link.type=="ONAM"&&link.n==4)d.noteQuests[id].push_back(U(&link));
    n.name = Text(s, "FULL");
    n.icon = Text(s, "ICON");
    n.image = Text(s, "XNAM");
    auto a = Find(s, "DATA");
    if (a && a->n)
      n.type = a->p[0];
    if (n.type == 1)
      n.text = Text(s, "TNAM");
    if (n.type == 0)
      n.sound = U(Find(s, "SNAM"));
    if (n.type == 3) {
      n.topic = U(Find(s, "TNAM"));
      n.npc = U(Find(s, "SNAM"));
    }
    d.notes[id] = std::move(n);
  } else if (t == "ALCH" || t == "INGR") {
    Ingestible a;
    const auto* data=Find(s,"ENIT");
    if(data&&data->n>=8)a.flags=data->p[4];
    if(t=="ALCH"&&data&&data->n>=20){
      a.withdrawal=U(data,8);
      a.addictionChance=fo3esm::ReadF32(data->p+12);
      a.sound=U(data,16);
    }
    a.effects=Effects(s);
    d.aid[id]=std::move(a);
  } else if(t=="EFSH"){
    const auto* params=Find(s,"DATA");
    if(params&&params->n>=224){
      auto& shader=d.effectShaders[id];
      shader={Text(s,"ICON"),Text(s,"ICO2"),Text(s,"NAM7"),U(params,244),params->p[0]};
      if(params->n>=304){
        shader.addonFadeIn=fo3esm::ReadF32(params->p+284);
        shader.addonStartScale=fo3esm::ReadF32(params->p+292);
        shader.addonScaleIn=fo3esm::ReadF32(params->p+300);
      }
    }
  } else if(t=="DEBR"){
    auto& models=d.debrisModels[id];
    for(const auto& part:s)if(part.type=="DATA"&&part.n>=3&&part.p[part.n-2]==0){
      const std::string path(reinterpret_cast<const char*>(part.p+1),part.n-3);
      if(path.find(char(0))==std::string::npos)models.push_back({path,part.p[0],part.p[part.n-1]});
    }
  } else if(t=="ENCH"){
    const auto* header=Find(s,"ENIT");
    if(header && header->n==16)
      d.enchantments[id]={U(header),U(header,4),U(header,8),header->p[12],Effects(s)};
  } else if(t=="SPEL"){
    d.effectSpells[id]={Text(s,"FULL"),Effects(s)};
  } else if (t == "MGEF") {
    auto a = Find(s, "DATA");
    if(a&&a->n>=72)
      d.magic[id]={U(a),U(a,64),U(a,68),U(a,8),U(a,16),0,Text(s,"FULL")};
  } else if (t == "TACT" && (flags & 0x20000)) {
    d.stations[id] = {Text(s, "FULL"), U(Find(s, "VNAM")), U(Find(s, "SNAM"))};
  } else if (t == "SOUN") {
    auto path = Text(s, "FNAM");
    std::replace(path.begin(), path.end(), '\\', '/');
    std::transform(path.begin(), path.end(), path.begin(),
                   [](unsigned char c) { return char(std::tolower(c)); });
    if (!path.empty() && path.rfind("sound/", 0) != 0)
      path = "sound/" + path;
    d.sounds[id] = std::move(path);
  } else if (t == "VTYP")
    d.voices[id] = Text(s, "EDID");
  else if (t == "NPC_" || t == "CREA" || t == "TACT") {
    d.npcVoices[id] = U(Find(s, t=="TACT"?"VNAM":"VTCK"));
    ActorDefinition actor;actor.editor=editor;actor.name=Text(s,"FULL");actor.talkingActivator=t=="TACT";actor.creature=t=="CREA";
    if(auto bounds=Find(s,"OBND");bounds&&bounds->n==12&&t!="TACT")
      for(size_t i=0;i<6;++i)actor.objectBounds[i]=int16_t(fo3esm::ReadU16(bounds->p+2*i));
    if(t=="CREA"){
      actor.bodyParts=U(Find(s,"PNAM"));
      const auto* data=Find(s,"DATA");
      if(data&&data->n)actor.creatureType=data->p[0];
    }
    actor.race=U(Find(s,"RNAM"));actor.actorClass=U(Find(s,"CNAM"));actor.voice=d.npcVoices[id];
    actor.script=U(Find(s,"SCRI"));actor.templateActor=U(Find(s,"TPLT"));
    actor.female=(U(Find(s,"ACBS"))&1)!=0;
    auto acbs=Find(s,"ACBS");if(acbs&&acbs->n>=24){actor.templateFlags=fo3esm::ReadU16(acbs->p+22);actor.karma=fo3esm::ReadF32(acbs->p+16);actor.disposition=int16_t(fo3esm::ReadU16(acbs->p+20));}
    actor.combatStyle=U(Find(s,"ZNAM"));
    for(auto& v:s) {
      if(v.type=="SNAM"&&v.n>=5)actor.factions[U(&v)]=int8_t(v.p[4]);
      if(v.type=="PKID"&&v.n==4)actor.packages.push_back(U(&v));
      if(v.type=="AIDT")actor.aiData.assign(v.p,v.p+v.n);
    }
    d.dialogueActors[id]=std::move(actor);
    if(t=="NPC_"&&(U(acbs)&4)){
      auto& preset=d.appearance.presets[id];
      preset.editor=editor;preset.female=(U(acbs)&1)!=0;
      auto& appearance=preset.appearance;
      appearance.race=U(Find(s,"RNAM"));appearance.preset=id;
      appearance.hair=U(Find(s,"HNAM"));appearance.eyes=U(Find(s,"ENAM"));
      if(const auto* color=Find(s,"HCLR");color&&color->n>=3)
        std::copy_n(color->p,3,appearance.color.begin());
      for(const auto& part:s)if(part.type=="PNAM"&&part.n==4)preset.parts.push_back(U(&part));
    }
    if (id == 7)
      d.playerFemale = (U(Find(s, "ACBS")) & 1) != 0;
  } else if (t == "PACK") {
    PackageDefinition package;
    package.editor=editor;
    if(const auto* idle=Find(s,"IDLA");idle&&idle->n%4==0)for(uint32_t n=0;n<idle->n;n+=4)package.idleAnimations.push_back(U(idle,n));
    if(auto data=Find(s,"PKDT");data&&data->n>=8) {
      package.flags=U(data);
      package.type=data->p[4];
      package.behaviorFlags=fo3esm::ReadU16(data->p+6);
      if(data->n>=10) package.typeFlags=fo3esm::ReadU16(data->p+8);
    }
    auto location=[&](const Sub* v,PackageLocation& out){
      if(!v||v->n<12)return;
      out.type=U(v);out.value=U(v,4);out.radius=static_cast<int32_t>(U(v,8));out.valid=true;
    };
    location(Find(s,"PLDT"),package.location);
    location(Find(s,"PLD2"),package.location2);
    location(Find(s,"PTDT"),package.target);
    location(Find(s,"PTD2"),package.target2);
    if(auto dialogue=Find(s,"PKDD")){
      package.dialogueValid=dialogue->n==12||dialogue->n==16||dialogue->n==20||dialogue->n==24;
      if(package.dialogueValid){
        const float fov=fo3esm::ReadF32(dialogue->p);package.dialogueTopic=U(dialogue,4);package.dialogueFlags=U(dialogue,8);
        package.dialogueType=dialogue->n>=20?U(dialogue,16):0;
        package.dialogueValid=std::isfinite(fov)&&fov>=0&&fov<=360&&package.dialogueType<=1&&(package.dialogueFlags&~0x101u)==0;
      }
    }
    if(auto style=Find(s,"CNAM")){package.combatStyleValid=style->n==4;if(package.combatStyleValid)package.combatStyle=U(style);}
    if(auto repeat=Find(s,"PKPT");repeat&&repeat->n)package.patrolRepeat=repeat->p[0]!=0;
    if(auto distance=Find(s,"PKE2");distance&&distance->n==4){package.escortDistance=U(distance);package.escortDistanceValid=true;}
    if(auto schedule=Find(s,"PSDT");schedule&&schedule->n==8) {
      package.schedule.month=static_cast<int8_t>(schedule->p[0]);
      package.schedule.weekday=static_cast<int8_t>(schedule->p[1]);
      package.schedule.date=schedule->p[2];
      package.schedule.hour=static_cast<int8_t>(schedule->p[3]);
      package.schedule.duration=static_cast<int32_t>(U(schedule,4));
      package.schedule.valid=true;
    }
    // Keep each procedure fragment, idle and spoken topic on its own phase.
    int event=-1;
    for(auto& v:s) {
      if(v.type=="POBA"){event=0;continue;}
      if(v.type=="POEA"){event=1;continue;}
      if(v.type=="POCA"){event=2;continue;}
      if(v.type=="CTDA")package.conditions.push_back(Cond(v));
      else if((v.type=="INAM"||v.type=="TNAM")&&v.n==4){
        const auto form=U(&v);
        if(event>=0)(v.type=="INAM"?package.procedureIdles:package.procedureTopics)[event]=form;
        else if(form)package.procedureActions=true;
      }
      else if(v.type=="SCHR"||v.type=="SCDA"||v.type=="SCTX"||v.type=="SCRO"||v.type=="SCRV"||v.type=="SLSD"||v.type=="SCVR"){
        if(event<0){
          const bool executable=(v.type=="SCDA"&&v.n)||(v.type=="SCTX"&&v.n>1);
          package.scripted|=executable;
          package.otherProcedureScript|=executable||v.type=="SCRO"||v.type=="SCRV"||v.type=="SLSD"||v.type=="SCVR";
          // Legacy empty SCHR headers alone are not executable actions.
          continue;
        }
        auto& result=package.procedureScripts[event];
        result.records.push_back({v.type,std::vector<uint8_t>(v.p,v.p+v.n)});
        if(v.type=="SCHR")result.header.assign(v.p,v.p+v.n);
        if(v.type=="SCDA"){result.compiled.assign(v.p,v.p+v.n);package.scripted|=v.n!=0;}
        if(v.type=="SCTX"){result.source+=fo3esm::ZString(v.p,v.n);package.scripted|=v.n>1;}
        if(v.type=="SCRO"&&v.n==4)result.references.push_back(U(&v));
      }
    }
    package.onBeginScript=package.procedureScripts[0].source;
    d.packages[id]=std::move(package);
  } else if (t == "DIAL") {
    auto name = Text(s, "EDID");
    d.topicNames[id] = name;
    Topic entry;entry.editor=name;entry.text=Text(s,"FULL");
    auto data=Find(s,"DATA");if(data&&data->n)entry.type=data->p[0];
    if(data&&data->n>=2)entry.flags=data->p[1];
    auto priority=Find(s,"PNAM");if(priority&&priority->n==4)entry.priority=fo3esm::ReadF32(priority->p);
    for(auto& v:s)if(v.type=="QSTI"&&v.n==4)entry.quests.push_back(U(&v));
    d.dialogueTopics[id]=std::move(entry);
    if (name == "RadioHello")
      d.radioHello = id;
  } else if (t == "SCPT") {
    Script script;
    uint32_t index = 0;
    for (auto &a : s) {
      if(a.type=="SCTX")script.source=fo3esm::ZString(a.p,a.n);
      if(a.type=="SCDA")script.compiled.assign(a.p,a.p+a.n);
      if(a.type=="SCHR")script.header.assign(a.p,a.p+a.n);
      if((a.type=="SCRO"||a.type=="SCRV")&&a.n==4)script.references.push_back(U(&a));
      script.records.push_back({a.type,std::vector<uint8_t>(a.p,a.p+a.n)});
      if (a.type == "SLSD" && a.n >= 4)
        index = U(&a);
      if (a.type == "SCVR")
        script.variables[index] = fo3esm::ZString(a.p, a.n);
    }
    d.scripts[id] = std::move(script);
  } else if (t == "INFO") {
    Info i;
    i.id = id;
    i.topic = U(Find(s,"TPIC"));if(!i.topic)i.topic=topic;
    i.recordFlags=flags;i.previous=U(Find(s,"PNAM"));i.prompt=Text(s,"RNAM");
    i.challenge=U(Find(s,"KNAM"));i.challengeValue=U(Find(s,"DNAM"));
    i.quest = U(Find(s, "QSTI"));
    i.speaker = U(Find(s, "ANAM"));
    auto a = Find(s, "DATA");
    if (a && a->n >= 3) {
      i.type = a->p[0];
      i.flags = a->p[2];i.nextSpeaker=a->p[1];if(a->n>=4)i.flags2=a->p[3];
    }
    bool compiled = false, source = false;
    ResultScript* result=&i.begin;
    for (auto &v : s) {
      // Preserve fragment-local script fields before decoding. NEXT switches
      // ownership below; SCRO and SCRV must remain distinct raw evidence.
      if(v.type=="SCHR"||v.type=="SCDA"||v.type=="SCTX"||v.type=="SCRO"||
         v.type=="SCRV"||v.type=="SLSD"||v.type=="SCVR")
        result->records.push_back({v.type,std::vector<uint8_t>(v.p,v.p+v.n)});
      if (v.type == "TRDT" && v.n >= 16) {
        Response r;r.sound=U(&v,16);r.number=v.p[12];r.emotion=U(&v);r.emotionValue=int32_t(U(&v,4));
        if(v.n>=21)r.flags=v.p[20];
        i.responses.push_back(std::move(r));
      }
      else if (v.type == "NAM1" && !i.responses.empty())
        i.responses.back().text = fo3esm::ZString(v.p, v.n);
      else if (v.type == "CTDA")
        i.conditions.push_back(Cond(v));
      else if (v.type == "TCLT" && v.n == 4)
        i.links.push_back(U(&v));
      else if(v.type=="NAME"&&v.n==4)i.addedTopics.push_back(U(&v));
      else if(v.type=="TCLF"&&v.n==4)i.linksFrom.push_back(U(&v));
      else if(v.type=="NAM2"&&!i.responses.empty())i.responses.back().notes=fo3esm::ZString(v.p,v.n);
      else if(v.type=="NAM3"&&!i.responses.empty())i.responses.back().edits=fo3esm::ZString(v.p,v.n);
      else if(v.type=="SNAM"&&!i.responses.empty())i.responses.back().speakerAnimation=U(&v);
      else if(v.type=="LNAM"&&!i.responses.empty())i.responses.back().listenerAnimation=U(&v);
      else if(v.type=="NEXT")result=&i.end;
      else if(v.type=="SCHR")result->header.assign(v.p,v.p+v.n);
      else if(v.type=="SCRO"&&v.n==4)result->references.push_back(U(&v));
      else if (v.type == "SCDA" && v.n) {
        compiled = true;result->compiled.assign(v.p,v.p+v.n);
      }
      else if (v.type == "SCTX" && v.n) {
        source = true;
        i.scripts.push_back(fo3esm::ZString(v.p, v.n));result->source=i.scripts.back();
      }
    }
    i.compiledOnly = compiled && !source;
    i.compiledOnly=(!i.begin.compiled.empty()&&i.begin.source.empty())||(!i.end.compiled.empty()&&i.end.source.empty());
    d.topics[i.topic].push_back(std::move(i));
  }
}
void Finalize(Definitions &d) {
  // INFO editor ordering is a PNAM predecessor relation, not FormID order.
  // Prepare it once. Radio keeps its existing authored playlist ordering.
  for(auto& topic:d.topics) {
    auto type=d.dialogueTopics.find(topic.first);
    if(type==d.dialogueTopics.end()||(type->second.type!=0&&type->second.type!=2&&type->second.type!=3&&type->second.type!=4))continue;
    auto& infos=topic.second;std::unordered_map<uint32_t,size_t> index;
    for(size_t i=0;i<infos.size();++i)index[infos[i].id]=i;
    std::vector<std::vector<size_t>> children(infos.size());std::vector<size_t> indegree(infos.size());
    for(size_t i=0;i<infos.size();++i){auto prev=index.find(infos[i].previous);if(prev!=index.end()){children[prev->second].push_back(i);++indegree[i];}}
    std::priority_queue<size_t,std::vector<size_t>,std::greater<size_t>> ready;
    for(size_t i=0;i<infos.size();++i)if(!indegree[i])ready.push(i);
    std::vector<size_t> order;order.reserve(infos.size());
    while(!ready.empty()){auto i=ready.top();ready.pop();order.push_back(i);for(auto next:children[i])if(!--indegree[next])ready.push(next);}
    if(order.size()==infos.size()){std::vector<Info> sorted;sorted.reserve(infos.size());for(auto i:order)sorted.push_back(std::move(infos[i]));infos=std::move(sorted);}
    else infos.clear(); // Cyclic authored order is unusable, never guessed.
  }
  // PNAM is the authored Previous INFO relationship, not FormID order.
  // Keep the existing radio sequencing policy separate from normal dialogue.
  for(auto& topic:d.topics) {
    auto td=d.dialogueTopics.find(topic.first);if(td==d.dialogueTopics.end()||td->second.type==7)continue;
    auto& infos=topic.second;std::unordered_map<uint32_t,size_t> indices;
    std::unordered_map<uint32_t,std::vector<size_t>> following;
    for(size_t i=0;i<infos.size();++i)indices[infos[i].id]=i;
    for(size_t i=0;i<infos.size();++i)if(infos[i].previous&&indices.count(infos[i].previous))following[infos[i].previous].push_back(i);
    std::vector<size_t> order,stack;std::vector<bool> visited(infos.size(),false);
    auto chain=[&](size_t first){stack.push_back(first);while(!stack.empty()){
      const auto i=stack.back();stack.pop_back();if(visited[i])continue;visited[i]=true;order.push_back(i);
      auto next=following.find(infos[i].id);if(next!=following.end())for(auto n=next->second.rbegin();n!=next->second.rend();++n)stack.push_back(*n);
    }};
    for(size_t i=0;i<infos.size();++i)if(!infos[i].previous||!indices.count(infos[i].previous))chain(i);
    // Malformed cyclic ordering cannot participate in a canonical dialogue.
    for(size_t i=0;i<infos.size();++i)if(!visited[i])infos[i].orderValid=false;
    for(size_t i=0;i<infos.size();++i)if(!visited[i])chain(i);
    std::vector<Info> sorted;sorted.reserve(infos.size());for(auto i:order)sorted.push_back(std::move(infos[i]));infos=std::move(sorted);
  }
  d.greetings.clear();d.topLevelTopics.clear();
  for(auto& t:d.dialogueTopics) {
    if(t.second.editor=="GREETING")d.greetings.push_back(t.first);
    if(t.second.type==0&&(t.second.flags&2))d.topLevelTopics.push_back(t.first);
  }
  std::sort(d.topLevelTopics.begin(),d.topLevelTopics.end(),[&](auto a,auto b){
    if(d.dialogueTopics.at(a).priority!=d.dialogueTopics.at(b).priority)return d.dialogueTopics.at(a).priority>d.dialogueTopics.at(b).priority;
    return a<b;
  });
  // Compile bounded authored chains once, before reference pruning.
  const auto compile=[&](uint32_t start,std::vector<PatrolPoint>& points,bool& circular,std::string& error) {
    points.clear();circular=false;error.clear();uint32_t ref=start;std::unordered_set<uint32_t> visited;
    while(ref) {
      if(!visited.insert(ref).second){if(ref==start)circular=true;else error="Patrol chain loops into an intermediate marker";break;}
      if(visited.size()>256){error="Patrol chain exceeds bounded marker count";break;}
      const auto i=d.targets.find(ref);
      if(i==d.targets.end()){error="Patrol marker unavailable";break;}
      const auto& marker=i->second;
      if(marker.patrolAction||!std::isfinite(marker.patrolWait)||marker.patrolWait<0){error="Patrol marker action/script or invalid wait unsupported";break;}
      if(!points.empty()&&(marker.cell!=points.front().placement.cell||marker.world!=points.front().placement.world)){error="Patrol requires cell traversal";break;}
      points.push_back({ref,marker});ref=marker.linkedReference;
    }
    if(points.empty()&&error.empty())error="Patrol has no markers";
    if(!error.empty())points.clear();
  };
  d.actorPatrols.clear();d.actorPatrolUnsupported.clear();d.actorPatrolCircular.clear();
  for(auto& entry:d.packages) {
    auto& p=entry.second;if(p.type!=13)continue;
    p.patrol.clear();p.patrolCircular=false;p.patrolUnsupported.clear();
    if(p.location.valid&&p.location.type==0)compile(p.location.value,p.patrol,p.patrolCircular,p.patrolUnsupported);
    else if(p.location.valid&&p.location.type==6) {
      // Linked Ref is the actor's XLKR, not the unused PLDT value. Resolve
      // only actual actor PKID lists (including authored template inheritance).
      for(const auto& actor:d.referenceScripts) {
        const auto* def=ActorCategory(d,actor.second.second,16);
        if(!def||std::find(def->packages.begin(),def->packages.end(),entry.first)==def->packages.end())continue;
        const uint64_t key=(uint64_t(actor.first)<<32)|entry.first;bool circular=false;std::string error;
        const auto placement=d.targets.find(actor.first);
        compile(placement==d.targets.end()?0:placement->second.linkedReference,d.actorPatrols[key],circular,error);
        if(circular)d.actorPatrolCircular.insert(key);
        if(!error.empty())d.actorPatrolUnsupported[key]=error;
      }
    } else p.patrolUnsupported="Patrol starting location resolver unsupported";
  }
  std::unordered_set<uint32_t> retain=d.scriptReferencedForms;
  // Trigger dispatch and radio state require placements independently of
  // quest navigation. Their invisible volumes/transmitters are real residents.
  for(const auto& trigger:d.triggerPrimitives)retain.insert(trigger.first);
  for(const auto& transmitter:d.transmitters)retain.insert(transmitter.first);
  for(auto& actor:d.referenceScripts)retain.insert(actor.first);
  for(const auto& object:d.objectReferenceScripts){
    const auto placed=d.targets.find(object.first);
    if(placed==d.targets.end())continue;
    // An unnamed activator still has a position and cell when its own
    // OnActivate or GameMode script refers to the calling object.
    retain.insert(object.first);
    if(placed->second.linkedReference)retain.insert(placed->second.linkedReference);
  }
  for(const auto& route:d.actorPatrols)for(const auto& point:route.second)retain.insert(point.reference);
  for(const auto& entry:d.packages) {
    const auto keep=[&](const PackageLocation& location) {
      if(location.valid&&(location.type==0u||location.type==6u)&&location.value)
        retain.insert(location.value);
    };
    keep(entry.second.location);keep(entry.second.location2);
    for(const auto& point:entry.second.patrol)retain.insert(point.reference);
    if(entry.second.target.valid&&entry.second.target.type==0)retain.insert(entry.second.target.value);
    if(entry.second.target2.valid&&entry.second.target2.type==0)retain.insert(entry.second.target2.value);
  }
  for (auto &p : d.targets)
    if(d.dialogueActors.count(p.second.base)||d.furniture.count(p.second.base)||d.idleMarkers.count(p.second.base)||d.terminals.count(p.second.base))retain.insert(p.first);
  for (auto &p : d.targets)
    if (d.doorBases.count(p.second.base)) {
      d.doors[p.second.cell].push_back(p.second);
      // The XTEL graph and npc door permission checker both require this
      // authored REFR after quest-target pruning. A valid DOOR must never
      // become unreachable only because it is not a quest objective.
      retain.insert(p.first);
    }
  for (auto &q : d.quests)
    for (auto &o : q.second.objectives)
      for (auto id : o.second.targets)
        retain.insert(id);
  for (auto &t : d.transmitters)
    if (t.second.position)
      retain.insert(t.second.position);
  for(const auto& entry:d.transmitters){
    const auto& transmitter=entry.second;
    if(transmitter.range!=3||transmitter.world||!transmitter.cell)continue;
    auto [cached,inserted]=d.linkedRadioCells.try_emplace(transmitter.cell);
    if(!inserted)continue;
    auto& visited=cached->second;
    visited.insert(transmitter.cell);
    std::queue<uint32_t> pending;pending.push(transmitter.cell);
    while(!pending.empty()){
      const auto doors=d.doors.find(pending.front());pending.pop();
      if(doors==d.doors.end())continue;
      for(const auto& door:doors->second){
        const auto other=d.targets.find(door.teleportRef);
        if(other==d.targets.end()||other->second.world||!other->second.cell)continue;
        const auto cell=other->second.cell;
        if(visited.insert(cell).second)pending.push(cell);
      }
    }
  }
  for (auto &t : d.targets)
    if (t.second.parent)
      retain.insert(t.second.parent);
  // Run-on-linked-reference conditions also need the physical endpoint of XLKR.
  std::vector<uint32_t> linkedTargets;
  for(const auto id:retain){
    const auto placed=d.targets.find(id);
    if(placed!=d.targets.end()&&placed->second.linkedReference)
      linkedTargets.push_back(placed->second.linkedReference);
  }
  retain.insert(linkedTargets.begin(),linkedTargets.end());
  for (auto i = d.targets.begin(); i != d.targets.end();)
    if (!retain.count(i->first))
      i = d.targets.erase(i);
    else
      ++i;
}
bool InCell(const Definitions& d,uint32_t current,uint32_t prefix) {
  if(!current||!prefix)return false;
  if(current==prefix)return true;
  const auto actual=d.cellEditors.find(current),expected=d.cellEditors.find(prefix);
  return actual!=d.cellEditors.end()&&expected!=d.cellEditors.end()&&
         actual->second.compare(0,expected->second.size(),expected->second)==0;
}
std::vector<std::string> BroadcastAudio(const Definitions &d, const Info &i,
                                        uint32_t voice) {
  std::vector<std::string> paths;
  if (i.speaker) {
    auto v = d.npcVoices.find(i.speaker);
    if (v != d.npcVoices.end())
      voice = v->second;
  }
  for (auto &r : i.responses) {
    auto s = d.sounds.find(r.sound);
    auto path = s != d.sounds.end() ? s->second : VoicePath(d, i, r, voice);
    if (path.empty())
      return {};
    paths.push_back(path);
  }
  return paths;
}
std::vector<NoteSegment> NoteSegments(const Definitions &d, uint32_t id) {
  std::vector<NoteSegment> segments;
  auto n = d.notes.find(id);
  if (n == d.notes.end())
    return segments;
  auto sound = d.sounds.find(n->second.sound);
  if (n->second.type == 0 && sound != d.sounds.end())
    segments.push_back({0,{sound->second}});
  if (n->second.type == 3) {
    auto v = d.npcVoices.find(n->second.npc);
    auto infos = d.topics.find(n->second.topic);
    if (v == d.npcVoices.end() || infos == d.topics.end())
      return segments;
    for (auto &i : infos->second) {
      bool eligible = true;
      for (auto &c : i.conditions) {
        float value = 0;
        if (c.run != 0 || (c.flags & 5)) {
          eligible = false;
          break;
        }
        if (c.function == 72)
          value = n->second.npc == c.a;
        else if (c.function == 131)
          value = uint32_t(d.playerFemale) == c.a;
        else {
          eligible = false;
          break;
        }
        bool pass = false;
        switch (c.flags >> 5) {
        case 0:
          pass = value == c.value;
          break;
        case 1:
          pass = value != c.value;
          break;
        default:
          break;
        }
        if (!pass) {
          eligible = false;
          break;
        }
      }
      if (!eligible)
        continue; // Authored note topic is fixed; no world
                  // quest conditions are executed here.
      auto paths=BroadcastAudio(d,i,v->second);
      if(!paths.empty())segments.push_back({i.id,std::move(paths)});
    }
  }
  return segments;
}
std::vector<std::string> NoteAudio(const Definitions& d,uint32_t note){
  std::vector<std::string> paths;
  for(auto& segment:NoteSegments(d,note))
    paths.insert(paths.end(),segment.paths.begin(),segment.paths.end());
  return paths;
}
} // namespace fo3pipdata

namespace fo3pipdata {
void FinalizeLevelledCategories(Definitions& d,const fo3weapon::Definitions& records) {
  d.invariantActorCategories.clear();
  // Only resolve categories needed by resident AI. Every variant must inherit
  // the SAME original source record, rather than picking a random variant.
  for(uint16_t category:{4,8,16})for(const auto& list:records.levelledActors) {
    std::unordered_set<uint32_t> visiting;unsigned budget=0;
    std::function<uint32_t(uint32_t,unsigned)> source=[&](uint32_t id,unsigned depth)->uint32_t {
      if(depth>=16||budget++>=65536||!visiting.insert(id).second)return 0;
      uint32_t result=0;const auto npc=d.dialogueActors.find(id);
      if(npc!=d.dialogueActors.end())result=npc->second.templateActor&&(npc->second.templateFlags&category)?source(npc->second.templateActor,depth+1):id;
      else {
        const auto l=records.levelledActors.find(id);
        if(l!=records.levelledActors.end()&&l->second.valid&&!l->second.chanceNone&&!l->second.chanceGlobal&&l->second.flags<=1) {
          for(const auto& entry:l->second.entries) {
            if(entry.level!=1||entry.count!=1){result=0;break;}
            const auto at=source(entry.actor,depth+1);
            if(!at||(result&&result!=at)){result=0;break;}
            result=at;
          }
        }
      }
      visiting.erase(id);return result;
    };
    if(const auto id=source(list.first,0))d.invariantActorCategories[(uint64_t(list.first)<<16)|category]=id;
  }
}
const ActorDefinition* ActorCategory(const Definitions& d,uint32_t base,uint16_t category,const std::function<uint32_t(uint32_t)>& select) {
  std::array<uint32_t,16> seen{};size_t depth=0;
  while(base&&depth<seen.size()) {
    if(std::find(seen.begin(),seen.begin()+depth,base)!=seen.begin()+depth)return nullptr;
    seen[depth++]=base;
    auto actor=d.dialogueActors.find(base);if(actor==d.dialogueActors.end()){
      if(select){base=select(base);if(!base)return nullptr;continue;}
      const auto shared=d.invariantActorCategories.find((uint64_t(base)<<16)|category);
      if(shared==d.invariantActorCategories.end())return nullptr;
      base=shared->second;continue;
    }
    if(actor->second.templateActor&&(actor->second.templateFlags&category))base=actor->second.templateActor;
    else return &actor->second;
  }
  return nullptr;
}
uint32_t ActorVoice(const Definitions& d,uint32_t base) {
  const auto* actor=ActorCategory(d,base,1);if(!actor)return 0;
  if(actor->voice)return actor->voice;
  auto race=d.raceVoices.find(actor->race);return race==d.raceVoices.end()?0:race->second[actor->female?1:0];
}
}
