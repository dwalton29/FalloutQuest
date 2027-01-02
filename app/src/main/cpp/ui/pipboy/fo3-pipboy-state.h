#pragma once
#include "player/fo3-stack-group.h"
// Physical device policy and canonical player view. No XR, GL, or asset I/O.
#include "pipboy/fo3-map-runtime.h"
#include "pipboy/fo3-quest-navigation.h"
#include "player/fo3-player-state.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>
namespace fo3pip {
struct V {
  float x = 0, y = 0, z = 0;
};
inline V Sub(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline float Dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float Length(V a) { return std::sqrt(Dot(a, a)); }
inline V Unit(V a) {
  float n = Length(a);
  return n > 1e-6f ? V{a.x / n, a.y / n, a.z / n} : V{};
}
struct View {
  bool valid = false, raised = false;
  float distance = 0, facing = -1, cone = -1;
  bool keepRaised = false;
};
inline View Measure(bool valid, V screen, V normal, V head, V forward,
                    V screenBody, V shoulderBody, V /*handBody*/, bool solved) {
  View v;
  v.distance = Length(Sub(head, screen));
  v.facing = Dot(Unit(normal), Unit(Sub(head, screen)));
  v.cone = Dot(Unit(forward), Unit(Sub(screen, head)));
  // The physical screen alone establishes raising; hand pivot height is
  // redundant and can veto a correctly presented display during wrist flex.
  // Body-root axes: +Y up, -Z forward. Shoulder/solved hand determine arm
  // placement; head rotation is used only by the view cone above.
  // Height establishes the intentional wrist-raise gesture. Do not gate on
  // torso-root Z: the head-facing/view-cone tests already prove the physical
  // screen is in front of the user, while inferred torso yaw can legitimately
  // lag a real upper-body turn.
  v.raised = screenBody.y > shoulderBody.y - .25f;
  v.keepRaised = screenBody.y > shoulderBody.y - .35f;
  v.valid = valid && solved && std::isfinite(v.distance) &&
            std::isfinite(v.facing) && std::isfinite(v.cone);
  return v;
}
inline bool Enter(const View &v) {
  // Physical-wrist UI should tolerate the natural few degrees of controller
  // and elbow variation produced while looking down at the display.
  return v.valid && v.raised && v.distance >= .16f && v.distance <= .72f &&
         v.facing >= .5f && v.cone >= .5735764f;
}
inline bool Stay(const View &v) {
  return v.valid && (v.raised || v.keepRaised) && v.distance >= .12f &&
         v.distance <= .85f && v.facing >= .3420201f && v.cone >= .4226183f;
}
enum class Phase { Dormant, Candidate, Active };
struct Activation {
  Phase phase = Phase::Dormant;
  double began = 0;
  bool expanded = false, stickHeld = false;
  bool Focus() const { return phase == Phase::Active; }
  void Reset() {
    phase = Phase::Dormant;
    began = 0;
    expanded = false;
    // Require a release after tracking loss or a modal transition.
    stickHeld = true;
  }
  bool Step(const View &v, double now, bool stickDown=false, bool panelAllowed=true) {
    bool old = Focus();
    const bool click = stickDown && !stickHeld;
    stickHeld = stickDown;
    if (!panelAllowed || !std::isfinite(now)) {
      Reset();
      return old;
    }
    if (old && click) expanded = !expanded;
    // A wrist raise is required to open. Once projected, the hand can rest
    // below the tracking volume without closing a live selection or prompt.
    if (expanded) return false;
    if (!v.valid) {
      Reset();
      return old;
    }
    if (phase == Phase::Active) {
      if (!Stay(v))
        Reset();
    } else if (!Enter(v))
      Reset();
    else if (phase == Phase::Dormant) {
      phase = Phase::Candidate;
      began = now;
    } else if (now >= began + .15)
      phase = Phase::Active;
    return old != Focus();
  }
};
enum class Action {
  NextTab,
  PreviousTab,
  PreviousPage,
  NextPage,
  Up,
  Down,
  Accept,
  Alternate,
  Secondary,
  Shortcut,
  Back
};
enum class Tab { Stats, Items, Data };
inline int Category(fo3player::ItemKind kind) {
  using K = fo3player::ItemKind;
  switch (kind) {
  case K::Weapon:
    return 0;
  case K::Armour:
    return 1;
  case K::Aid:
  case K::Ingredient:
    return 2;
  case K::Ammo:
    return 4;
  default:
    return 3;
  }
}
inline bool Consumable(const fo3player::Item& item){
  return item.kind==fo3player::ItemKind::Aid||item.kind==fo3player::ItemKind::Ingredient||item.bookSkill>=0;
}
inline bool Equippable(const fo3player::Item &i) {
  return i.playable && (i.kind == fo3player::ItemKind::Weapon ||
                        (i.kind == fo3player::ItemKind::Armour && i.bipedMask));
}
// Menu content must not rebuild for every actor pose or sub-second clock
// update. Hash only values presented by these pages; map context dirties itself.
inline uint64_t PresentationRevision(const fo3player::Player &p) {
  const auto &s = p.Snapshot();
  const auto &b = s.pipboy;
  uint64_t h = 1469598103934665603ull;
  auto add = [&](uint64_t value) { h = (h ^ value) * 1099511628211ull; };
  auto real = [&](float value) {
    uint32_t bits = 0;
    std::memcpy(&bits, &value, 4);
    add(bits);
  };
  add(s.level);
  add(s.gameYear);add(s.gameMonth);add(s.gameDay);add(uint32_t(s.gameHour*60));
  add(s.experience);
  add(s.baseHealth);
  real(s.healthDamage);
  real(s.apSpent);
  real(s.karma);
  real(b.radiation);
  for (auto value : s.special)
    add(value);
  for (auto value : s.skills)
    add(value);
  for (auto value : s.skillOffsets)
    add(value);
  for (const auto &item : s.inventory) {
    add(item.id);
    add(item.formId);
    add(item.count);
    add(item.equipped);
    add(item.loadedRounds);add(item.needsAction);add(item.equipmentLocked);
    add(item.ownership.owner);add(item.ownership.global);add(item.ownership.rank);
    add(item.ownership.explicitOwner);add(item.ownership.valid);add(bool(item.scriptInstance));
    real(item.condition);
  }
  for (const auto &perk : b.perks) {
    add(perk.first);
    add(perk.second);
  }
  for (const auto &q : b.quests) {
    add(q.first);
    add(q.second.stage);
    add(uint8_t(q.second.status));
    add(q.second.announced);
    for (const auto &objective : q.second.objectives) {
      add(objective.first);
      add(objective.second.displayed);
      add(uint8_t(objective.second.status));
    }
  }
  for (auto marker : b.discovered)
    add(marker);
  for (auto marker : b.revealed)
    add(marker);
  add(b.selectedQuest);
  add(b.tunedRadio);
  add(b.aidUsed);add(b.stimpaksUsed);add(b.itemsRepaired);add(b.bobbleheadsFound);
  add(b.devoured.size());add(b.sandmanKills);add(b.robotsDisabled);add(b.light);
  add(b.readNotes.size());add(b.knownStations.size());
  for(auto id:b.hotkeys)add(id);
  for(float damage:s.bodyDamage)real(damage);
  for(const auto& effect:s.activeAid){
    add(effect.source);add(effect.index);real(effect.magnitude);
  }
  for(auto spell:s.addictions)add(spell);
  add(b.waypoint.world);
  real(b.waypoint.point.x);
  real(b.waypoint.point.y);
  return h;
}
struct Menu {
  bool radioSignal=false;
  float radioPhase=0;
  double radioUpdated=0;
  Tab tab = Tab::Stats;
  int page = 0,statusMode=0;
  static constexpr int GeneralRows=11;
  enum class Mode { Browse, Limb, Drop, Repair, Assign, Quick };
  Mode mode=Mode::Browse;
  int option=0;
  uint64_t pending=0;
  bool questNotes=false,keyring=false;
  uint64_t keyRow=0;
  std::vector<uint64_t> donors;
  fo3weapon::WorldPose dropPose{};
  bool dropReady=false;
  std::string hoveredDoor;
  uint32_t aidSound=0;
  void CancelPrompt(){
    mode=Mode::Browse;option=0;pending=0;donors.clear();actionError.clear();
  }
  size_t selected = 0;
  bool inPage = false, dirty = true;
  size_t textScroll = 0;
  uint32_t playingNote = 0, selectedMarker = 0, travelRequest=0, travelMarker=0;
  bool travelPrompt=false;
  float worldZoom=1,localZoom=1;
  std::vector<uint32_t> stations;
  fo3pipdata::MapContext map;
  float localX = 0, localY = 0;
  std::string actionError;
  uint64_t revision = UINT64_MAX, lastFrame = UINT64_MAX;
  unsigned rebuilds = 0;
  // IDs only: stacks, quantities, equipment and conditions remain in Player.
  std::vector<uint64_t> rows;
  std::map<uint64_t,int64_t> inventoryCounts;
  void Refresh(const fo3player::Player &player) {
    const auto contentRevision=PresentationRevision(player);
    if (revision == contentRevision)
      return;
    revision = contentRevision;
    dirty = true;
    ++rebuilds;
    RebuildRows(player);
  }
  void RebuildRows(const fo3player::Player &p) {
    uint64_t keep = selected < rows.size() ? rows[selected] : 0;
    rows.clear();inventoryCounts.clear();keyRow=0;
    std::map<fo3player::InventoryGroupKey,uint64_t> groups;
    if (tab == Tab::Items)
      for (const auto &s : p.Snapshot().inventory) {
        auto i = p.Definitions().items.find(s.formId);
        if (s.count > 0 && i != p.Definitions().items.end() &&
            i->second.playable && i->second.kind != fo3player::ItemKind::Note &&
            (Consumable(i->second)?2:Category(i->second.kind)) == page){
          if(page==3){
            if(i->second.kind==fo3player::ItemKind::Key){
              if(!keyring){
                if(!keyRow){keyRow=s.id;rows.push_back(s.id);}
                inventoryCounts[keyRow]+=s.count;continue;
              }
            }else if(keyring)continue;
          }
          auto group=groups.emplace(fo3player::InventoryGroup(s),s.id);
          if(group.second)rows.push_back(s.id);
          inventoryCounts[group.first->second]+=s.count;
        }
      }
    if (tab == Tab::Stats && page == 3)
      for (auto &i : p.Snapshot().pipboy.perks)
        if (!p.Definitions().pipboy.perks.at(i.first).hidden)
          rows.push_back(i.first);
    if (tab == Tab::Data && page == 2)
      for (auto &i : p.Snapshot().pipboy.quests) {
        auto def=p.Definitions().pipboy.quests.find(i.first);
        if(def==p.Definitions().pipboy.quests.end()||def->second.name.find_first_not_of(" \r\n\t")==std::string::npos)continue;
        bool journal=i.second.announced;for(const auto &objective:i.second.objectives)journal|=objective.second.displayed;
        if(journal)rows.push_back(i.first);
      }
    if (tab == Tab::Data && page == 3)
      for (auto &i : p.Snapshot().inventory)
        if (p.Definitions().pipboy.notes.count(i.formId) &&
            std::find(rows.begin(), rows.end(), i.formId) == rows.end()){
          const auto& links=p.Definitions().pipboy.noteQuests;
          const auto qs=links.find(i.formId);
          if(!questNotes||(qs!=links.end()&&std::find(qs->second.begin(),qs->second.end(),
              p.Snapshot().pipboy.selectedQuest)!=qs->second.end()))rows.push_back(i.formId);
        }
    if(tab==Tab::Data&&page==4){
      std::unordered_set<uint32_t> bases;
      auto station=[&](uint32_t id){
        const auto& defs=p.Definitions().pipboy;
        auto t=defs.transmitters.find(id);
        if(t!=defs.transmitters.end()&&defs.stations.count(t->second.base)&&bases.insert(t->second.base).second)
          rows.push_back(id);
      };
      for(auto id:stations)station(id);
      for(auto id:p.Snapshot().pipboy.knownStations)station(id);
    }
    auto name = [&](uint64_t id) -> std::string {
      if (tab == Tab::Items) {
        auto stack = Stack(p, id);
        return p.Definitions().items.at(stack->formId).name;
      }
      if (tab == Tab::Stats)
        return p.Definitions().pipboy.perks.at(id).name;
      if (page == 2)
        return p.Definitions().pipboy.quests.at(id).name;
      if (page == 3)
        return p.Definitions().pipboy.notes.at(id).name;
      return p.Definitions()
          .pipboy.stations.at(p.Definitions().pipboy.transmitters.at(id).base)
          .name;
    };
    std::stable_sort(rows.begin(), rows.end(), [&](auto a, auto b) {
      if(tab==Tab::Data&&page==2){
        const auto& q=p.Snapshot().pipboy.quests;
        const bool x=q.at(a).status==fo3pipdata::Completion::Active,y=q.at(b).status==fo3pipdata::Completion::Active;
        if(x!=y)return x;
      }
      auto x = name(a), y = name(b);
      return x == y ? a < b : x < y;
    });
    auto it = std::find(rows.begin(), rows.end(), keep);
    selected =
        it != rows.end()
            ? size_t(it - rows.begin())
            : std::min(selected, rows.empty() ? size_t(0) : rows.size() - 1);
  }
  static const fo3player::Stack *Stack(const fo3player::Player &p,
                                       uint64_t id) {
    for (const auto &s : p.Snapshot().inventory)
      if (s.id == id)
        return &s;
    return nullptr;
  }
  bool BeginFrame(uint64_t frame) {
    if (lastFrame == frame)
      return false;
    lastFrame = frame;
    return true;
  }
  bool MapInteraction() const { return tab == Tab::Data && page < 2 && inPage; }
  void FocusMapMarker(const fo3player::Player& p){
    selectedMarker=0;hoveredDoor.clear();
    if(tab==Tab::Data&&page==0&&map.local){
      const auto& defs=p.Definitions().pipboy;
      auto doors=defs.doors.find(map.location.cell);
      float nearest=.04f/map.zoom;
      if(doors!=defs.doors.end())for(const auto& door:doors->second){
        if(!fo3pipdata::Enabled(defs,door))continue;
        auto point=map.local->Project((door.x-map.localOrigin.x)/70.f,(door.y-map.localOrigin.y)/70.f-map.sceneForward);
        const auto distance=std::hypot(point.x-map.centre.x,point.y-map.centre.y);
        const auto dest=defs.targets.find(door.teleportRef);
        if(distance<nearest&&dest!=defs.targets.end()){
          nearest=distance;hoveredDoor=p.CellFullName(dest->second.cell);
        }
      }
    }
    if(tab!=Tab::Data||page!=1||!map.mapWorld)return;
    const auto& d=p.Definitions().pipboy;const auto world=d.worlds.find(map.mapWorld);if(world==d.worlds.end())return;
    const float aspect=std::max(.01f,float(world->second.width)/std::max(1,world->second.height));
    float closest=32*32;
    for(const auto& entry:d.markers){const auto& m=entry.second;
      if(fo3pipdata::MapWorld(d,m.world)!=map.mapWorld||!p.MapMarkerEnabled(entry.first)||!fo3pipdata::MarkerVisible(m,entry.first,p.Snapshot().pipboy))continue;
      const auto point=fo3pipdata::MapProject(d,m.world,m.x,m.y);
      const float dx=(point.x-map.centre.x)*870*map.zoom,dy=(point.y-map.centre.y)*870*map.zoom/aspect,dist=dx*dx+dy*dy;
      if(dist<closest||(dist==closest&&entry.first<selectedMarker)){closest=dist;selectedMarker=entry.first;}
    }
  }
  void Zoom(float direction,float seconds,const fo3pipdata::Definitions& d){
    if(!MapInteraction()||travelPrompt||std::fabs(direction)<.18f||!std::isfinite(direction)||!std::isfinite(seconds)||seconds<=0)return;
    const float lo=page==1?d.worldZoomMin:1.f,hi=page==1?d.worldZoomMax:d.localZoomMax/d.localZoomMin;
    if(!std::isfinite(lo)||!std::isfinite(hi)||lo<=0||hi<lo)return;
    const float next=std::clamp(map.zoom*std::exp(direction*seconds*1.5f),lo,hi);
    if(next!=map.zoom){map.zoom=next;(page==1?worldZoom:localZoom)=next;dirty=true;}
  }
  void Pan(float x, float y, float seconds) {
    if (!MapInteraction()||travelPrompt)
      return;
    if (std::max(std::fabs(x), std::fabs(y)) < .18f)
      return;
    actionError.clear();
    float dx = x * seconds * .35f / map.zoom,
          dy = -y * seconds * .35f / map.zoom;
    map.centre.x = std::clamp(map.centre.x + dx, 0.f, 1.f);
    map.centre.y = std::clamp(map.centre.y + dy, 0.f, 1.f);
    dirty = true;
  }
  uint32_t Form(const fo3player::Player& p,const char* name)const{
    const auto& forms=p.Definitions().pipboy.formNames;
    auto it=forms.find(name);return it==forms.end()?0:it->second;
  }
  bool Dose(fo3player::Player& p,const char* name,int limb=-1){
    const auto form=Form(p,name);
    for(const auto& s:p.Snapshot().inventory)if(s.formId==form&&s.count>0){
      const auto& aid=p.Definitions().pipboy.aid;
      if(aid.count(form))aidSound=aid.at(form).sound;
      if(!p.Use(s.id,&actionError,limb))return false;
      CancelPrompt();Refresh(p);return true;
    }
    actionError="None available.";return false;
  }
  bool UseShortcut(fo3player::Player& p,unsigned slot){
    if(slot>=8)return false;
    const auto form=p.Snapshot().pipboy.hotkeys[slot];
    if(!form||!p.Definitions().items.count(form))return false;
    const auto& item=p.Definitions().items.at(form);
    const fo3player::Stack* best=nullptr;
    for(const auto& s:p.Snapshot().inventory)if(s.formId==form&&(!best||s.equipped||(!best->equipped&&s.condition>best->condition)))best=&s;
    if(!best)return false;
    if(Consumable(item))return p.Use(best->id,&actionError);
    return Equippable(item)&&(best->equipped?p.Unequip(best->id):p.Equip(best->id));
  }
  bool Invoke(Action a, fo3player::Player &p) {
    bool mutation = false;
    dirty = true;
    actionError.clear();aidSound=0;
    if(mode!=Mode::Browse){
      if(a==Action::Back){CancelPrompt();return false;}
      const auto* item=Stack(p,pending);
      const int limit=mode==Mode::Limb?6:mode==Mode::Repair?int(donors.size()):
        mode==Mode::Drop?(item?item->count:0):8;
      if(!limit||(mode!=Mode::Limb&&mode!=Mode::Quick&&!item)){CancelPrompt();return false;}
      const int step=a==Action::Down?1:a==Action::Up?-1:a==Action::NextPage?10:a==Action::PreviousPage?-10:0;
      option=mode==Mode::Drop?int(std::clamp(int64_t(option)+step,int64_t(0),int64_t(limit-1))):
        (option+limit+(step>0?1:step<0?-1:0))%limit;
      if(a!=Action::Accept)return false;
      if(mode==Mode::Limb)return Dose(p,"stimpak",option);
      if(mode==Mode::Repair)mutation=p.CombineGear(pending,donors[option]);
      if(mode==Mode::Drop)mutation=dropReady&&p.DropPipItem(pending,option+1,dropPose);
      if(mode==Mode::Assign)mutation=p.BindHotkey(option,item->formId);
      if(mode==Mode::Quick)mutation=UseShortcut(p,option);
      CancelPrompt();
      if(mutation)Refresh(p);else actionError="Action unavailable.";
      return mutation;
    }
    if(a==Action::Secondary&&tab!=Tab::Items)return p.TogglePipLight();
    if(a==Action::Shortcut||a==Action::Secondary||a==Action::Alternate){
      if(tab==Tab::Stats&&page==0&&a==Action::Alternate){
        if(statusMode==1)return Dose(p,"radx");
        if(statusMode==0){
          const auto& limbs=p.Snapshot().bodyDamage;
          option=int(std::max_element(limbs.begin(),limbs.end())-limbs.begin());
          if(!p.ItemCount(Form(p,"stimpak")))actionError="No Stimpaks.";
          else if(!limbs[option])actionError="All limbs healthy.";
          else mode=Mode::Limb;
        }
      }else if(tab==Tab::Items&&selected<rows.size()&&rows[selected]!=keyRow){
        const auto* item=Stack(p,rows[selected]);if(!item)return false;
        const auto& def=p.Definitions().items.at(item->formId);
        pending=item->id;option=0;
        if(a==Action::Shortcut){
          if(Equippable(def)||Consumable(def))mode=Mode::Assign;
        }else if(a==Action::Secondary){
          donors.clear();
          for(const auto& other:p.Snapshot().inventory)
            if(p.RepairResult(pending,other.id)>0)donors.push_back(other.id);
          if(donors.empty())actionError="No suitable repair items.";
          else mode=Mode::Repair;
        }else if(!def.cannotDrop&&!def.questItem&&!item->equipmentLocked&&!p.IsQuestObject(item->formId)&&
                 !def.script&&!item->scriptInstance&&!item->ownership.explicitOwner&&!def.groundModel.empty())mode=Mode::Drop;
        else actionError="This item cannot be dropped.";
      }else if(tab==Tab::Data&&page==3){
        questNotes=!questNotes;inPage=false;textScroll=selected=0;RebuildRows(p);
      }else if(tab==Tab::Data&&page==2&&selected<rows.size()){
        const auto id=uint32_t(rows[selected]);
        if(!p.SelectQuest(id))return false;
        page=1;inPage=true;map.zoom=worldZoom;map.centre=map.player;
        for(auto ref:fo3pipdata::NavigationTargets(p)){
          fo3pipdata::Location loc;if(!p.ScriptReferenceLocation(ref,loc))continue;
          if(!loc.world)loc=fo3pipdata::ExteriorEntrance(p.Definitions().pipboy,loc.cell,loc.x,loc.y);
          if(loc.world){map.centre=fo3pipdata::MapProject(p.Definitions().pipboy,loc.world,loc.x,loc.y);break;}
        }
        RebuildRows(p);return true;
      }else if(MapInteraction()&&!travelPrompt&&p.Snapshot().pipboy.waypoint.world){
        return p.SetWaypoint(0,0,0);
      }
      return false;
    }
    if(a==Action::NextTab||a==Action::PreviousTab||a==Action::NextPage||a==Action::PreviousPage)keyring=false;
    if (a == Action::NextTab || a == Action::PreviousTab) {
      tab = Tab((int(tab) + (a == Action::NextTab ? 1 : 2)) % 3);
      page = 0;map.zoom=localZoom;
      selected = 0;
      inPage = false;travelPrompt=false;travelMarker=0;
      textScroll = 0;
      RebuildRows(p);
    } else if (a == Action::NextPage || a == Action::PreviousPage) {
      if (!MapInteraction()) {
        page = (page + (a == Action::NextPage ? 1 : 4)) % 5;
        selected = 0;
        textScroll = 0;
        inPage = false;
        RebuildRows(p);
        map.centre = map.player;map.zoom=page==1?worldZoom:localZoom;
      }
    } else if (a == Action::Back) {
      if(keyring){keyring=false;RebuildRows(p);return false;}
      if(travelPrompt){travelPrompt=false;travelMarker=0;return false;}
      inPage = false;
      textScroll = 0;
    } else if (a == Action::Up || a == Action::Down) {
      int delta = a == Action::Up ? -1 : 1;
      if(tab==Tab::Stats&&page==0&&!(statusMode==2&&inPage)){statusMode=(statusMode+delta+3)%3;textScroll=0;}
      else if(tab==Tab::Stats&&page==0&&statusMode==2){
        if(delta<0&&textScroll)--textScroll;
        if(delta>0)++textScroll;
      }
      else if (page == 3 && inPage && (tab == Tab::Data || tab == Tab::Stats)) {
        if (delta < 0 && textScroll)
          --textScroll;
        if (delta > 0)
          ++textScroll;
      } else if (tab == Tab::Data && page == 2 && inPage) {
        if (delta < 0 && textScroll)
          --textScroll;
        if (delta > 0)
          ++textScroll;
      } else {
        size_t count = rows.size();
        if (tab == Tab::Stats)
          count = page == 1 ? 7 : page == 2 ? 13 : page == 4 ? GeneralRows : count;
        if (delta < 0 && selected)
          --selected;
        if (delta > 0 && selected + 1 < count)
          ++selected;
      }
    } else if (a == Action::Accept) {
      if(tab==Tab::Stats&&page==0){
        if(statusMode==0)return Dose(p,"stimpak");
        if(statusMode==1)return Dose(p,"radaway");
        inPage=!inPage;textScroll=0;
      }else if (tab == Tab::Data && page < 2) {
        if (!inPage)
          inPage = true;
        else if(page==0&&map.local&&(map.location.world||map.location.cell)){
          const auto& l=*map.local;
          const float wx=map.localOrigin.x+70*(l.minX+map.centre.x*(l.maxX-l.minX));
          const float wy=map.localOrigin.y+70*(l.maxY-map.centre.y*(l.maxY-l.minY)+map.sceneForward);
          const auto& d=p.Definitions().pipboy;
          if(!map.location.world)mutation=p.SetWaypoint(map.location.cell,wx,wy);
          else if(const auto root=fo3pipdata::MapWorld(d,map.location.world)){
            const auto pt=fo3pipdata::WorldPoint(d,map.location.world,wx,wy);
            mutation=p.SetWaypoint(root,pt.x,pt.y);
          }
        }else if (page == 1 && map.mapWorld) {
          if(travelPrompt){
            if(p.CanFastTravel(travelMarker,map.location.cell,map.location.world,actionError))travelRequest=travelMarker;
            travelPrompt=false;travelMarker=0;
          }else if(selectedMarker){
            if(p.CanFastTravel(selectedMarker,map.location.cell,map.location.world,actionError)){travelPrompt=true;travelMarker=selectedMarker;}
          }else{
            auto w=p.Definitions().pipboy.worlds.find(map.mapWorld);
            if(w!=p.Definitions().pipboy.worlds.end()){
              const auto v=w->second.Unproject(map.centre);const auto old=p.Snapshot().pipboy.waypoint;
              mutation=old.world==map.mapWorld&&std::hypot(old.point.x-v.x,old.point.y-v.y)<1?p.SetWaypoint(0,0,0):p.SetWaypoint(map.mapWorld,v.x,v.y);
            }
          }
        }
      } else if (tab == Tab::Items && selected < rows.size()) {
        if(keyRow&&rows[selected]==keyRow){keyring=true;selected=0;RebuildRows(p);return false;}
        auto s = Stack(p, rows[selected]);
        if (s) {
          auto &i = p.Definitions().items.at(s->formId);
          if (Equippable(i))
            mutation = s->equipped ? p.Unequip(s->id) : p.Equip(s->id);
          else if (Consumable(i)) {
            mutation = p.Use(s->id,&actionError);
          }
        }
      } else if (tab == Tab::Data && page == 4 && selected < rows.size()) {
        auto id = uint32_t(rows[selected]);
        if(p.Snapshot().pipboy.tunedRadio!=id&&std::find(stations.begin(),stations.end(),id)==stations.end()){
          actionError="Out of range.";return false;
        }
        mutation = p.TuneRadio(p.Snapshot().pipboy.tunedRadio == id ? 0 : id);
      } else if (tab == Tab::Data && page == 2 && selected < rows.size()) {
        inPage = true;
        auto id=uint32_t(rows[selected]);
        mutation = p.SelectQuest(p.Snapshot().pipboy.selectedQuest==id?0:id);
      } else if (tab == Tab::Data && page == 3 && selected < rows.size()) {
        if (!inPage) {
          inPage = true;
          textScroll = 0;
          auto id = uint32_t(rows[selected]);
          mutation=p.ReadPipNote(id);
          auto &n = p.Definitions().pipboy.notes.at(id);
          if (n.type == 0 || n.type == 3)
            playingNote = id;
        } else {
          auto id = uint32_t(rows[selected]);
          auto &n = p.Definitions().pipboy.notes.at(id);
          if (n.type == 0 || n.type == 3)
            playingNote = playingNote == id ? 0 : id;
        }
      } else
        inPage = true;
    }
    if (mutation)
      Refresh(p);
    return mutation;
  }
  bool NeedsRedraw(bool focus) const { return dirty && focus; }
};
// Edges require neutral after focus transitions. A held during closing cannot
// fall through to a world door/pickup; stick releases cannot snap-turn.
struct Input {
  bool focus = false, aLatch = false, bLatch = false, stickLatch = false,
       gripLatch = false, worldBlocked = false, mapMode = false;
  double repeat = 0;
  template <class Invoke>
  void Step(bool owns, float x, float y, bool a, bool b, double now,
            Invoke invoke) {
    Step(owns, x, y, a, b, 0, now, false, invoke);
  }
  template <class Invoke>
  void Step(bool owns, float x, float y, bool a, bool b, float grip, double now,
            bool map, Invoke invoke) {
    if (owns != focus) {
      focus = owns;
      mapMode = map;
      aLatch = a;
      bLatch = b;
      stickLatch = std::max(std::fabs(x), std::fabs(y)) > .30f;
      gripLatch = grip > .30f;
      worldBlocked = a;
      repeat = now + .35;
      return;
    }
    if (!a)
      worldBlocked = false;
    if (!focus)
      return;
    if (mapMode != map) {
      mapMode = map;
      stickLatch = std::max(std::fabs(x), std::fabs(y)) > .30f;
      repeat = now + .35;
    }
    if (grip < .30f)
      gripLatch = false;
    if (grip > .70f && !gripLatch) {
      gripLatch = true;
      invoke(Action::NextTab);
    }
    if (a && !aLatch)
      invoke(Action::Accept);
    if (b && !bLatch)
      invoke(Action::Back);
    aLatch = a;
    bLatch = b;
    float strength = std::max(std::fabs(x), std::fabs(y));
    if (strength < .30f) {
      stickLatch = false;
      return;
    }
    if (map || strength < .65f)
      return;
    bool horizontal = std::fabs(x) > std::fabs(y);
    if (!stickLatch || (!horizontal && now >= repeat)) {
      bool first = !stickLatch;
      stickLatch = true;
      repeat = now + (first ? .35 : .15);
      invoke(horizontal ? (x > 0 ? Action::NextPage : Action::PreviousPage)
                        : (y > 0 ? Action::Up : Action::Down));
    }
  }
  bool WorldA(bool down) const { return down && !focus && !worldBlocked; }
};
} // namespace fo3pip
