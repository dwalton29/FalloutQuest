#pragma once
#include "fo3-barter-controls.h"
#include "world/interaction/fo3-transfer-menu.h"
#include "fo3-menu-appearance-layout.h"
#include "fo3-menu-appearance-renderer.h"
#include "fo3-menu-renderer.h"
#include "fo3-menu-special-book.h"
#include "pipboy/fo3-quest-route.h"
#include "ui/pipboy/fo3-pipboy-state.h"
namespace fo3menuui {
struct Document {
  fo3menu::Layout layout;
  Surface surface;
  bool attempted = false, ready = false, warnedIncomplete = false;
  uint64_t revision = UINT64_MAX;
  size_t selection = SIZE_MAX;
  std::string noticeKey;
  bool Ensure(const char *path, float w = 1024, float h = 768) {
    if (attempted)
      return ready;
    attempted = true;
    layout.width = w;
    layout.height = h;
    Measure(layout);
    ready = layout.Load(path, Read);
    if (!ready)
      __android_log_print(ANDROID_LOG_ERROR, "FalloutQuest",
                          "AUTHORED MENU failed path=%s reason=%s", path,
                          layout.Error().c_str());
    return ready;
  }
  void Build() {
    const bool complete = surface.Build(layout);
    if ((!complete || !layout.Unsupported().empty()) && !warnedIncomplete) {
      warnedIncomplete = true;
      __android_log_print(ANDROID_LOG_WARN, "FalloutQuest",
                          "AUTHORED MENU incomplete assets=%d unsupported=%zu",
                          !complete, layout.Unsupported().size());
    }
  }
  void Begin(const fo3player::Player &p) {
    layout.Reset();
    Strings(layout, p);
    layout.Set(layout.Globals(), "_Has360Controller", 1.);
    // VR readability: retain the authored backdrop geometry and black art,
    // increasing its opacity for a world-space panel over bright terrain.
    if (layout.width > 1024)
      layout.Set(layout.Globals(), "_background_fill_alpha", 160.);
  }
};
inline Document &PipDocument(int tab) {
  static Document docs[3];
  return docs[tab];
}
inline Document &NameDocument() {static Document d;return d;}
inline Document &AppearanceDocument() {static Document d;return d;}
inline Document &DialogueDocument() {
  static Document d;
  return d;
}
inline Document &BarterDocument() {
  static Document d;
  return d;
}
inline std::string Number(double n) {
  char text[48];
  std::snprintf(text, sizeof(text), "%.0f", n);
  return text;
}
inline std::string Decimal(double n) {
  char text[48];
  std::snprintf(text, sizeof(text), "%.1f", n);
  std::string value = text;
  if (value.size() > 2 && value.substr(value.size() - 2) == ".0")
    value.resize(value.size() - 2);
  return value;
}
inline std::string Label(const fo3player::Player &p, const std::string &key) {
  return Setting(p, key);
}
inline Document &QuantityDocument() {
  static Document d;
  return d;
}
inline Document &MessageDocument() {
  static Document d;
  return d;
}
inline void BindMessage(Document &doc, const fo3player::Player &p,
                        const std::string &title, const std::string &text,
                        const std::vector<std::string> &choices,
                        size_t selected) {
  doc.Begin(p);
  auto &l = doc.layout;
  l.Set("MM_Title", "string", title);
  l.Set("MM_Title", "visible", double(!title.empty()));
  l.Set("MM_MessageText", "string", text);
  const auto min = l.N(l.Root(), "_MinMenuWidth"),
             max = l.N(l.Root(), "_MaxMenuWidth"),
             buffer = l.N(l.Root(), "_horbuf");
  float width = l.measure(2, text, max - buffer * 2).w + buffer * 2;
  width = std::max(width, l.measure(6, title, max - buffer * 2).w + buffer * 2);
  for (const auto &choice : choices)
    width =
        std::max(width, l.measure(2, choice, max - buffer * 2).w + buffer * 2);
  l.Set("MM_MainRect", "width", std::clamp(width, min, max));
  l.Set("MM_ButtonList", "width", std::clamp(width, min, max) - buffer * 2);
  std::vector<Row> rows;
  for (const auto &choice : choices)
    rows.push_back({choice, "", false, false});
  auto ids = List(l, "MM_ButtonList", "MM_ButtonTemplate", rows, selected);
  float height = 0;
  for (auto row : ids)
    height += l.N(row, "height");
  l.Set("MM_ButtonList", "height", std::min(height, 420.f));
  ListScrollFix(l, l.Find("MM_ButtonList"), selected);
  doc.Build();
}
inline uint64_t TextKey(const std::string &text,
                        uint64_t h = 1469598103934665603ull) {
  for (unsigned char c : text)
    h = (h ^ c) * 1099511628211ull;
  return (h ^ 255u) * 1099511628211ull;
}
inline uint64_t PanelKey(const fo3dialogue::Panel &panel) {
  auto key = TextKey(panel.subtitle, TextKey(panel.title));
  for (const auto &choice : panel.choices)
    key = TextKey(choice, key);
  return key ^ panel.revision;
}
inline void Message(const float *mvp, const fo3dialogue::Panel &panel,
                    const fo3player::Player &p) {
  auto &doc = MessageDocument();
  if (!doc.Ensure("menus\\message_menu.xml", 1280, 1024))
    return;
  const auto key = PanelKey(panel);
  if (doc.revision != key || doc.selection != panel.selected) {
    doc.layout.width = 1280;
    doc.layout.height = 1024;
    BindMessage(doc, p, panel.title, panel.subtitle, panel.choices,
                panel.selected);
    doc.revision = key;
    doc.selection = panel.selected;
  }
  World(doc.surface, doc.layout, mvp);
}
inline void PlayerName(const float* mvp,const fo3player::Player& p,bool confirmSelected){
  auto& doc=NameDocument();if(!doc.Ensure("menus\\dialog\\texteditmenu.xml",1280,1024))return;
  const auto key=TextKey(p.Snapshot().nameDraft)^p.Revision();
  if(doc.revision!=key||doc.selection!=size_t(confirmSelected)){
    doc.Begin(p);auto& l=doc.layout;l.Set(l.Root(),"alpha",255.);
    l.Set("textedit_text","string",p.Snapshot().nameDraft+"_");
    // The controller field holds a whole name on one line inside the authored frame.
    l.Set("textedit_text","wrapwidth",l.N(l.Find("TEM_MainRect"),"width")-64.);
    l.Set("textedit_button_ok","mouseover",double(confirmSelected));
    doc.Build();doc.revision=key;doc.selection=confirmSelected;
  }
  World(doc.surface,doc.layout,mvp);
}
inline void Appearance(const float* mvp,const fo3chargen::Menu& menu,
                       const std::vector<fo3character::Control>& controls,
                       const fo3player::Player& p,GLuint portrait,
                       const std::array<float,4>& uv){
  auto& doc=AppearanceDocument();
  if(!doc.Ensure("menus\\chargen\\race_sex_menu.xml",1280,1080))return;
  const auto key=(p.Revision()<<8)|unsigned(menu.page);
  if(doc.revision!=key||doc.selection!=menu.cursor.selected){
    const auto label=[&](const char* id){return Setting(p,id);};
    doc.Begin(p);
    fo3menu::BindAppearance(doc.layout,menu.Title(label),menu.Rows(p,controls,label),
                           menu.cursor.selected,menu.Stage());
    doc.Build();doc.revision=key;doc.selection=menu.cursor.selected;
  }
  const auto lcd=doc.layout.Bounds(doc.layout.Find("RSM_Background"));
  auto& frame=AppearanceFrame();
  if(!frame.attempted&&!frame.Ensure(lcd))
    __android_log_print(ANDROID_LOG_WARN,"FalloutQuest","GENE PROJECTION original frame unavailable");
  if(frame.ready)frame.Draw(mvp,doc.surface,menu.Stage(),portrait,uv);
  else if(lcd.w>0&&lcd.h>0)WorldRegion(doc.surface,mvp,lcd,.0016f);
}
inline void Notice(const float *mvp, const std::string &text,
                   const fo3player::Player &p, bool world,
                   const std::vector<std::string> &choices = {}) {
  if (text.empty())
    return;
  auto &doc = MessageDocument();
  if (!doc.Ensure("menus\\message_menu.xml"))
    return;
  const float width = world ? 1280 : 1024, height = world ? 1024 : 768;
  std::string key = text;
  for (const auto &choice : choices)
    key += '\n' + choice;
  if (doc.revision != UINT64_MAX || doc.noticeKey != key ||
      doc.layout.width != width || doc.layout.height != height) {
    doc.layout.width = width;
    doc.layout.height = height;
    BindMessage(doc, p, "", text, choices, choices.empty() ? SIZE_MAX : 0);
    doc.revision = UINT64_MAX;
    doc.noticeKey = key;
  }
  if (world)
    World(doc.surface, doc.layout, mvp);
  else
    doc.surface.Render(mvp);
}
inline void Card(fo3menu::Layout &l, int parent, const char *name,
                 const std::string &value, bool visible = true) {
  auto id = l.Find(name, parent);
  l.Set(id, "_Value", value);
  l.Set(id, "visible", double(visible));
}
inline std::string AidMagnitude(const fo3pipdata::Magic& magic,float magnitude){
  if(!magnitude||magic.archetype==fo3pipdata::MagicScript)return {};
  const bool harmful=(magic.flags&fo3pipdata::MagicDetrimental)!=0;
  return std::string(harmful!=(magic.av==54)?"-":"+")+Number(magnitude);
}
inline std::string AidEffectText(const fo3player::Player& p,uint32_t form){
  std::vector<fo3player::Player::AidEffect> effects;
  if(!p.AidEffects(form,effects))return {};
  const auto& data=p.Definitions().pipboy;
  const auto& source=data.aid.at(form);
  std::string result;
  for(const auto& applied:effects){
    const auto& effect=source.effects[applied.index];
    const auto magic=data.magic.find(effect.id);
    if(magic==data.magic.end()||(magic->second.archetype==fo3pipdata::MagicScript&&!magic->second.temporaryPerk))continue;
    const auto& m=magic->second;
    std::string label=m.name;
    if(m.av==16&&m.archetype!=fo3pipdata::MagicScript)label=Label(p,"sHitPointsShort");
    else if(m.av==54)label=Label(p,"sStatsRADAbbrev");
    else if(m.av>=5&&m.av<=11&&!data.special[m.av-5].name.empty())label=data.special[m.av-5].name;
    if(label.empty())continue;
    if(!result.empty())result+=", ";
    result+=label;
    const auto magnitude=AidMagnitude(m,applied.magnitude);
    if(!magnitude.empty())result+=" "+magnitude;
  }
  return result;
}
inline std::string PipModifier(const fo3player::Player& p,uint32_t av,float amount){
  const auto& d=p.Definitions().pipboy;
  std::string label;
  if(av>=5&&av<=11)label=d.special[av-5].name;
  else if(av>=32&&av<=45)label=d.skills[av-32].name;
  else switch(av){
    case 12:label="AP";break;case 13:label="Carry Weight";break;
    case 14:label="Critical Chance";break;case 16:label="HP";break;
    case 18:label="DR";break;case 20:label="Rad Resist";break;
    case 52:label="Fire Resist";break;case 56:label="Unarmed Damage";break;default:return {};
  }
  return label+" "+(amount>0?"+":"")+Decimal(amount);
}
inline void StatsAidEffects(fo3menu::Layout& l,const fo3player::Player& p,size_t offset){
  const auto& state=p.Snapshot();
  const auto& data=p.Definitions().pipboy;
  const int list=l.Find("stats_effects_container");
  std::vector<std::pair<std::string,std::string>> rows;
  for(const auto& active:state.activeAid){
    const auto& effect=data.aid.at(active.source).effects[active.index];
    const auto magic=data.magic.find(effect.id);
    if(magic!=data.magic.end())
      rows.emplace_back(p.Definitions().items.at(active.source).name,
                        magic->second.name+" "+AidMagnitude(magic->second,active.magnitude));
  }
  auto addSpell=[&](uint32_t id){
    auto spell=data.effectSpells.find(id);
    if(spell==data.effectSpells.end())return;
    auto count=rows.size();
    for(auto& effect:spell->second.effects){
      auto magic=data.magic.find(effect.id);
      if(magic==data.magic.end())continue;
      auto text=PipModifier(p,effect.av,(magic->second.flags&fo3pipdata::MagicDetrimental?-1.f:1.f)*effect.magnitude);
      if(!text.empty())rows.emplace_back(spell->second.name,text);
    }
    if(count==rows.size())rows.emplace_back(spell->second.name,"");
  };
  for(auto spell:state.addictions)if(p.WithdrawalActive(spell))addSpell(spell);
  addSpell(p.RadiationSickness());
  for(auto& stack:state.inventory)if(stack.equipped&&stack.condition>0){
    const auto& item=p.Definitions().items.at(stack.formId);
    for(uint32_t av=5;av<=56;++av)if(auto boost=p.ArmourBonus(item,av)){
      auto text=PipModifier(p,av,boost);
      if(!text.empty())rows.emplace_back(item.name,text);
    }
  }
  for(unsigned av=5;av<=56;++av){
    const auto delta=p.ConditionalPerkModifier(av);
    if(delta){
      auto text=PipModifier(p,av,delta);
      if(!text.empty())rows.emplace_back("Perks",text);
    }
  }
  const char* injuries[]={"Head","Torso","Left Arm","Right Arm","Left Leg","Right Leg"};
  for(int i=0;i<6;++i)if(state.bodyDamage[i]>=100)
    rows.emplace_back(std::string("Crippled ")+injuries[i],i==0?"Perception -4":i==1?"Stagger":i<4?"Reduced accuracy":"Reduced speed");
  std::sort(rows.begin(),rows.end());
  l.Set("stats_no_effects","visible",double(rows.empty()));
  if(rows.empty())return;
  const size_t limit=6;
  const size_t first=std::min(offset,rows.size()>limit?rows.size()-limit:0);
  for(size_t i=first;i<std::min(first+limit,rows.size());++i){
    const int id=l.Instantiate("stats_effects_template",list);
    l.Set(id,"listindex",double(i-first));
    l.Set(id,"y",double((i-first)*56));
    l.Set(id,"width",l.N(list,"width")-40.);
    l.Set(id,"user0",rows[i].first);
    l.Set(id,"user1",rows[i].second);
  }
}
inline void ItemCards(fo3menu::Layout &l, int parent,
                      const fo3player::Player &p,
                      const fo3player::Stack *stack) {
  for (const auto *name :
       {"WeightInfo", "ValueInfo", "ConditionInfo", "DPSInfo",
        "DamageResistInfo", "AmmoInfo", "EffectsInfo"})
    l.Set(l.Find(name, parent), "visible", 0.);
  if (!stack)
    return;
  auto found = p.Definitions().items.find(stack->formId);
  if (found == p.Definitions().items.end())
    return;
  const auto &item = found->second;
  Card(l, parent, "WeightInfo", Decimal(item.weight));
  if(fo3pip::Consumable(item)){
    const auto effects=item.bookSkill>=0?
        p.Definitions().pipboy.skills[size_t(item.bookSkill)].name+" +"+Number(p.AidEntryPoint(11,1)):
        AidEffectText(p,item.formId);
    Card(l,parent,"EffectsInfo",effects,!effects.empty());
  }
  if(item.kind==fo3player::ItemKind::Armour){
    std::string effects;
    for(uint32_t av=5;av<=56;++av)if(auto boost=p.ArmourBonus(item,av)){
      auto text=PipModifier(p,av,boost);
      if(text.empty())continue;
      if(!effects.empty())effects+=", ";
      effects+=text;
    }
    Card(l,parent,"EffectsInfo",effects,!effects.empty());
  }
  Card(l, parent, "ValueInfo", Number(item.value), item.valueKnown);
  Card(l, parent, "ConditionInfo", "", item.maxCondition > 0);
  l.Set(l.Find("ConditionInfo", parent), "user5", stack->condition);
  auto armour = p.Definitions().weapons.armourDR.find(item.formId);
  if (armour != p.Definitions().weapons.armourDR.end())
    Card(l, parent, "DamageResistInfo", Number(armour->second));
  if (item.kind == fo3player::ItemKind::Weapon)
    Card(l, parent, "DPSInfo", Number(p.WeaponDamage(*stack)));
  if (item.weapon.Firearm()) {
    const auto ammo = p.Definitions().items.find(item.weapon.ammo);
    if (ammo != p.Definitions().items.end()) {
      l.Set(l.Find("AmmoInfo", parent), "_Title",
            ammo->second.shortName.empty() ? ammo->second.name
                                           : ammo->second.shortName);
      Card(l, parent, "AmmoInfo",
           Number(stack->loadedRounds) + "/" +
               Number(p.AmmoReserve(item.weapon.ammo)));
    }
  }
}
inline std::vector<Row> InventoryRows(const fo3player::Player &p,
                                      const fo3pip::Menu& menu) {
  std::vector<Row> rows;
  for (auto id : menu.rows) {
    const auto *s = fo3pip::Menu::Stack(p, id);
    if (!s)
      continue;
    const auto &item = p.Definitions().items.at(s->formId);
    rows.push_back(
        {(id==menu.keyRow?std::string("Keyring"):item.name) +
             (menu.inventoryCounts.at(id) > 1 ? " (" + std::to_string(menu.inventoryCounts.at(id)) + ")" : ""),
         "", s->equipped, false});
  }
  return rows;
}
inline std::string TimeDate(const fo3player::Player &p) {
  const auto &s = p.Snapshot();
  const int hour = int(s.gameHour), minute = int((s.gameHour - hour) * 60);
  char text[64];
  // Original date formatter 009A70F2..009A7105, MapMenu 0094F698..0094F6AE.
  std::snprintf(text, sizeof(text), "%02d.%02d.%02d, %d:%02d",
                int(s.gameMonth + 1), int(s.gameDay), int(s.gameYear % 100),
                hour, minute);
  return text;
}
inline const char *MapIcon(uint8_t type) {
  static const char *names[]{
      "undiscovered",     "city",   "settlement", "encampment",
      "natural_landmark", "cave",   "factory",    "monument",
      "military",         "office", "ruins_town", "ruins_urban",
      "ruins_sewer",      "metro",  "vault"};
  return names[std::min(size_t(type), size_t(14))];
}
inline void Map(fo3menu::Layout &l, fo3pip::Menu &menu,
                const fo3player::Player &p, GLuint localTexture) {
  auto &map = menu.map;
  const auto &d = p.Definitions().pipboy;
  const bool world = menu.page == 1;
  const std::string prefix = world ? "MM_WorldMap" : "MM_LocalMap";
  int parent = l.Find(prefix + "_ParentImage");
  auto viewport = l.Bounds(l.Find(prefix + "_ClipWindow"));
  float width = 256, height = 256;
  std::string image;
  if (world && d.worlds.count(map.mapWorld)) {
    const auto &def = d.worlds.at(map.mapWorld);
    image = def.image;
    width = def.width;
    height = def.height;
  } else if (!world && map.local && localTexture) {
    image = "__local_map";
    Shared().dynamicImages[image] = localTexture;
    const auto aspect = (map.local->maxX - map.local->minX) /
                        (map.local->maxY - map.local->minY);
    height = width / std::max(.01f, aspect);
  }
  l.Set(parent, "visible", double(!image.empty()));
  l.Set(parent, "filename", image);
  l.Set(parent, "filewidth", width);
  l.Set(parent, "fileheight", height);
  // VR map zoom/pan policy supplies native values. The viewport, marker art,
  // selected enlargement, marker offsets and clamping come from original XML.
  const float scale = viewport.w * map.zoom / std::max(1.f, width);
  l.Set(parent, "_Magnification", scale);
  l.Set(parent, "x", viewport.w * .5f - map.centre.x * width * scale);
  l.Set(parent, "y", viewport.h * .5f - map.centre.y * height * scale);
  l.Set(parent, "user0", 30.);
  l.Set(parent, "user1", 30.);
  l.Set(parent, "user2", 28.);
  auto marker = [&](const std::string &type, fo3pipdata::Point point,
                    const std::string &path, bool selected = false) {
    if (type != "LocalMapQuestMarkerTemplate") {
      const float x = viewport.w * .5f +
                      (point.x - map.centre.x) * width * scale,
                  y = viewport.h * .5f +
                      (point.y - map.centre.y) * height * scale;
      if (x < -64 || y < -64 || x > viewport.w + 64 || y > viewport.h + 64)
        return -1;
    }
    int node = l.Instantiate(type, parent);
    l.Set(node, "_x", point.x);
    l.Set(node, "_y", point.y);
    l.Set(node, "filename", path);
    l.Set(node, "_selected", double(selected));
    return node;
  };
  if (world) {
    for (const auto &entry : d.markers) {
      const auto &m = entry.second;
      if (fo3pipdata::MapWorld(d, m.world) != map.mapWorld ||
          !p.MapMarkerEnabled(entry.first) ||
          !fo3pipdata::MarkerVisible(m, entry.first, p.Snapshot().pipboy))
        continue;
      auto point = fo3pipdata::MapProject(d, m.world, m.x, m.y);
      auto path =
          std::string("Interface\\Icons\\World Map\\icon_map_") +
          MapIcon(fo3pipdata::MarkerKnown(m, entry.first, p.Snapshot().pipboy)
                      ? m.type
                      : 0) +
          ".dds";
      marker("MapMarkerTemplate", point, path,
             menu.selectedMarker == entry.first);
    }
    if (map.mapWorld && d.worlds.count(map.mapWorld) &&
        p.Snapshot().pipboy.waypoint.world == map.mapWorld) {
      const auto &w = p.Snapshot().pipboy.waypoint;
      marker("WaypointTemplate",
             d.worlds.at(map.mapWorld).Project(w.point.x, w.point.y),
             "Interface\\Worldmap\\waypoint_node.dds");
    }
    for (auto reference : fo3pipdata::NavigationTargets(p)) {
      fo3pipdata::Location target;
      if (!p.ScriptReferenceLocation(reference, target))
        continue;
      if (!target.world)
        target =
            fo3pipdata::ExteriorEntrance(d, target.cell, target.x, target.y);
      if (fo3pipdata::MapWorld(d, target.world) == map.mapWorld)
        marker("WorldMapQuestMarkerTemplate",
               fo3pipdata::MapProject(d, target.world, target.x, target.y),
               "Interface\\HUD\\glow_hud_compass_objective_marker.dds");
    }
  } else if (map.local) {
    auto project = [&](float x, float y) {
      return map.local->Project((x - map.localOrigin.x) / 70.f,
                                (y - map.localOrigin.y) / 70.f -
                                    map.sceneForward);
    };
    const auto& pin=p.Snapshot().pipboy.waypoint;
    if(pin.world&&!map.location.world&&pin.world==map.location.cell)
      marker("WaypointTemplate",project(pin.point.x,pin.point.y),"Interface\\Worldmap\\waypoint_node.dds");
    if(pin.world&&map.location.world&&pin.world==fo3pipdata::MapWorld(d,map.location.world)){
      // Invert the child-world scale and offsets used by WorldPoint.
      auto zero=fo3pipdata::WorldPoint(d,map.location.world,0,0);
      auto axis=fo3pipdata::WorldPoint(d,map.location.world,4096,4096);
      if(axis.x!=zero.x&&axis.y!=zero.y)
        marker("WaypointTemplate",project(4096*(pin.point.x-zero.x)/(axis.x-zero.x),
            4096*(pin.point.y-zero.y)/(axis.y-zero.y)),"Interface\\Worldmap\\waypoint_node.dds");
    }
    auto doors = d.doors.find(map.location.cell);
    if (doors != d.doors.end())
      for (const auto &door : doors->second) {
        if (fo3pipdata::Enabled(d, door))
          marker("MapMarkerTemplate", project(door.x, door.y),
                 "Interface\\Icons\\Local Map\\icon_local_door.dds");
      }
    static thread_local fo3questroute::Navigator route;
    std::unordered_map<uint32_t, bool> flags;
    for (auto reference : fo3pipdata::NavigationTargets(p, &flags)) {
      auto target = route.Toward(p, map.location, reference, flags[reference]);
      if (target.valid)
        marker("LocalMapQuestMarkerTemplate",
               project(target.point.x, target.point.y),
               "Interface\\HUD\\glow_hud_compass_objective_marker.dds");
    }
  }
  // Player arrow uses the existing canonical coordinate/facing measurement.
  int cursor = l.Find(prefix + "Cursor");
  l.Set(cursor, "visible", double(map.playerKnown));
  auto pos = l.Bounds(parent);
  auto clip = l.Bounds(l.Find(prefix + "_ClipWindow"));
  l.Set(cursor, "x", pos.x - clip.x + map.player.x * pos.w - 14);
  l.Set(cursor, "y", pos.y - clip.y + map.player.y * pos.h - 14);
  l.Set(cursor, "width", 28.);
  l.Set(cursor, "height", 28.);
  l.Set(cursor, "_rotation", map.location.facing);
  if (menu.selectedMarker && d.markers.count(menu.selectedMarker))
    l.Set("MM_Headline_LocationInfo", "string",
          d.markers.at(menu.selectedMarker).name);
}
inline bool Pipboy(fo3pip::Menu &menu, const fo3player::Player &p,
                   const float *mvp, GLuint localTexture = 0) {
  const char *paths[]{"menus\\main\\stats_menu.xml",
                      "menus\\main\\inventory_menu.xml",
                      "menus\\main\\map_menu.xml"};
  auto &doc = PipDocument(int(menu.tab));
  if (!doc.Ensure(paths[int(menu.tab)]))
    return false;
  doc.surface.pipboy=true;
  const bool animatedRadio = menu.tab == fo3pip::Tab::Data && menu.page == 4;
  uint64_t radioKey = fo3pip::PresentationRevision(p) ^
                      uint64_t(menu.selected << 8) ^
                      uint64_t(menu.radioSignal) ^ 0x524144494full;
  for (auto id : menu.rows)
    radioKey = (radioKey ^ id) * 1099511628211ull;
  if (animatedRadio && doc.revision == radioKey) {
    doc.surface.Animate(menu.radioPhase);
    doc.surface.Render(mvp);
    Notice(mvp, menu.actionError, p, false);
    return true;
  }
  doc.Begin(p);
  auto &l = doc.layout;
  const auto &state = p.Snapshot();
  const auto &d = p.Definitions().pipboy;
  if (menu.tab == fo3pip::Tab::Items) {
    l.Set("IM_Headline_PlayerWGInfo", "_Value",
          Decimal(p.InventoryWeight()) + "/" + Number(p.CarryCapacity()));
    l.Set("IM_Headline_PlayerHPInfo", "_Value",
          Number(p.Health()) + "/" + Number(p.MaxHealth()));
    l.Set("IM_Headline_PlayerDRInfo", "_Value",
          Number(p.DamageResistance(fo3player::PlayerRef)));
    l.Set("IM_Headline_PlayerCapsInfo", "_Value", Number(p.ItemCount(0xf)));
    l.Set(l.Root(), "_EquippableItem", 0.);
    auto rows = InventoryRows(p, menu);
    auto ids = List(l, "IM_InventoryList", "IM_InventoryListTemplate", rows,
                    menu.selected);
    for (size_t i = 0; i < ids.size(); ++i) {
      auto marker = l.Find("IM_Template_ItemMarker", ids[i]);
      l.Set(marker, "visible", double(rows[i].equipped));
    }
    const fo3player::Stack *stack =
        menu.selected < menu.rows.size()
            ? fo3pip::Menu::Stack(p, menu.rows[menu.selected])
            : nullptr;
    ItemCards(l, l.Find("IM_ItemInfoRect"), p, stack);
    if (stack) {
      const auto &item = p.Definitions().items.at(stack->formId);
      l.Set("IM_ItemIcon", "visible", double(!item.icon.empty()));
      l.Set("IM_ItemIcon", "filename", item.icon);
      l.Set("IM_EquipButton", "string",
            Label(p, fo3pip::Consumable(item)
                         ? "sInventoryUse"
                     : stack->equipped ? "sInventoryUnequip"
                                       : "sInventoryEquip"));
      l.Set("IM_EquipButton", "target",
            double(fo3pip::Equippable(item) ||
                   fo3pip::Consumable(item)));
      l.Set(l.Root(), "_EquippableItem",
            double(fo3pip::Equippable(item) ||
                   fo3pip::Consumable(item)));
    }
    Tabs(l, "IM_Tabline",
         {Label(p, "sInventoryWeapons"), Label(p, "sInventoryApparel"),
          Label(p, "sInventoryAid"), Label(p, "sInventoryMisc"),
          Label(p, "sInventoryAmmoTab")},
         menu.page);
    using Mode=fo3pip::Menu::Mode;
    const auto* def=stack?&p.Definitions().items.at(stack->formId):nullptr;
    const bool key=stack&&stack->id==menu.keyRow;
    if(key){
      l.Set("IM_ItemIcon","filename","Interface\\Icons\\PipboyImages\\Items\\item_keyring.dds");
      l.Set("IM_ItemIcon","visible",1.);
      l.Set("IM_EquipButton","string","Open");
      l.Set("IM_EquipButton","target",1.);
      ItemCards(l,l.Find("IM_ItemInfoRect"),p,nullptr);
    }
    const bool use=def&&(fo3pip::Equippable(*def)||fo3pip::Consumable(*def));
    const bool repair=def&&def->repairList&&stack->condition<1;
    const bool drop=def&&!key&&!def->cannotDrop&&!def->questItem&&!def->script&&!stack->equipmentLocked&&
        !stack->scriptInstance&&!stack->ownership.explicitOwner&&!def->groundModel.empty()&&!p.IsQuestObject(stack->formId);
    l.Set("IM_EquipButton","visible",double(key||use));
    l.Set("IM_DropButton","visible",double(drop));
    l.Set("IM_DropButton","target",double(drop));
    l.Set("IM_DropButton","string","X  Drop");
    l.Set("IM_RepairButton","visible",double(repair));
    l.Set("IM_RepairButton","target",double(repair));
    l.Set("IM_RepairButton","string","Y  Repair");
    l.Set("IM_HotkeyButton","visible",double(use));
    l.Set("IM_HotkeyButton","string","RT  Hotkey");
    if(menu.mode==Mode::Quick||menu.mode==Mode::Assign){
      l.Set("IM_HotKeyWheel","visible",1.);
      l.Set("IM_ItemIcon","visible",0.);
      l.Set("IM_ItemInfoRect","visible",0.);
      l.Set("IM_HotKeyWheel","_SelectedHotkey",double(menu.option));
      for(int slot=0;slot<8;++slot){
        const auto form=state.pipboy.hotkeys[slot];
        const auto item=p.Definitions().items.find(form);
        const bool has=item!=p.Definitions().items.end()&&p.ItemCount(form)>0;
        const auto name="HK_Item_"+std::to_string(slot);
        l.Set(name,"_HotKeyAssigned",double(has));
        if(has)l.Set(name,"_HotKeyIcon",item->second.icon);
        if(slot==menu.option)l.Set("IM_HotKeyWheel","_SelectedText",
            std::string(menu.mode==Mode::Quick?"Use  ":"Assign  ")+Number(slot+1)+"  "+(has?item->second.name:"Empty"));
      }
      l.Set("IM_HotkeyIcon","filename",def&&menu.mode==Mode::Assign?def->icon:"");
    }
  } else if (menu.tab == fo3pip::Tab::Stats) {
    l.Set(l.Root(), "user0", double(menu.page));
    l.Set("stats_status_container", "user0", double(menu.statusMode));
    l.Set(l.Root(), "user1", state.pipboy.radiation);
    l.Set(l.Root(), "_rads", Number(state.pipboy.radiation));
    double maxRads = 0;
    for (const auto &stage : d.radiationStages)
      maxRads = std::max(maxRads, double(stage.second.threshold));
    l.Set(l.Root(), "user2", maxRads);

    l.Set(l.Root(), "user5", Number(p.Health()) + "/" + Number(p.MaxHealth()));
    l.Set(l.Root(), "user6",
          Number(p.ActionPoints()) + "/" + Number(p.MaxActionPoints()));
    l.Set(l.Root(), "user7",
          Number(state.experience) + "/" +
              Number(p.ExperienceProgress().nextThreshold));
    l.Set(l.Root(), "user8", double(state.level));
    std::vector<Row> rows;
    std::string list;
    std::string description, icon;
    if (menu.page == 1 || menu.page == 2) {
      bool special = menu.page == 1;
      list = special ? "stats_special_container" : "stats_skills_container";
      for (size_t index = 0; index < (special ? 7u : 13u); ++index) {
        size_t av = !special && index == 12 ? 13 : index;
        const auto &source = special ? d.special[av] : d.skills[av];
        rows.push_back({source.name,
                        Number(special ? p.EffectiveSpecial(av) : p.EffectiveSkill(av)),
                        false, false});
        if (index == menu.selected) {
          description = source.description;
          icon = source.icon;
        }
      }
    } else if (menu.page == 3) {
      list = "stats_perks_container";
      for (size_t i = 0; i < menu.rows.size(); ++i) {
        auto id = uint32_t(menu.rows[i]);
        auto found = d.perks.find(id);
        if (found == d.perks.end())
          continue;
        const auto &perk = found->second;
        rows.push_back(
            {perk.name, Number(state.pipboy.perks.at(id)), false, false});
        if (i == menu.selected) {
          description = perk.description;
          icon = perk.icon;
        }
      }
    } else if (menu.page == 4) {
      list = "stats_general_container";
      const auto& b=state.pipboy;
      auto stat=[&](const char* name,size_t count){rows.push_back({name,Number(count),false,false});};
      stat("Quests Completed",std::count_if(b.quests.begin(),b.quests.end(),[](auto& q){return q.second.status==fo3pipdata::Completion::Complete;}));
      stat("Locations Discovered",b.discovered.size());
      size_t npcs=0,creatures=0;
      for(auto& kill:state.actorKillers)if(kill.second==fo3player::PlayerRef){
        auto actor=p.ActorCategory(kill.first,1);
        if(actor)(actor->creature?creatures:npcs)++;
      }
      stat("People Killed",npcs);stat("Creatures Killed",creatures);
      stat("Locks Picked",std::count_if(state.locks.begin(),state.locks.end(),[](auto& entry){return entry.second.change==fo3player::LockChange::Picked;}));
      stat("Stimpaks Taken",b.stimpaksUsed);stat("Items Repaired",b.itemsRepaired);
      stat("Bobbleheads Found",b.bobbleheadsFound);stat("Corpses Eaten",b.devoured.size());
      stat("Robots Disabled",b.robotsDisabled);stat("Sandman Kills",b.sandmanKills);
      const int rank=state.karma>=p.PerkSetting("fAlignVeryGoodMinKarma",750)?4:
          state.karma>=p.PerkSetting("fAlignGoodMinKarma",250)?3:
          state.karma<=p.PerkSetting("fAlignVeryEvilMaxKarma",-750)?0:
          state.karma<=p.PerkSetting("fAlignEvilMaxKarma",-250)?1:2;
      const char* names[]={"Very Evil","Evil","Neutral","Good","Very Good"};
      const char* images[]={"evil","bad","neutral","good","saintly"};
      l.Set("stats_karma_alignment","string",names[rank]);
      l.Set("stats_karma_image","filename",std::string("Interface\\Icons\\PipboyImages\\Karma icons\\karma_")+images[rank]+".dds");
      auto title=std::string("sKarmicTitle")+(rank<2?"Evil":rank>2?"Good":"Neutral")+
        (state.level<10?"0":"")+Number(state.level);
      l.Set("stats_karma_title","string",Label(p,title));
    }
    if (!list.empty()){
      auto ids=List(l,list,"stats_list_template",rows,menu.selected);
      if(menu.page==1||menu.page==2)for(size_t i=0;i<ids.size();++i){
        const auto index=i==12?13:i;
        float delta=menu.page==1?p.EffectiveSpecial(index)-state.special[index]:p.EffectiveSkill(index)-state.skills[index];
        l.Set(ids[i],"user0",double(delta!=0));
        l.Set(ids[i],"user2",delta>0?"(+)":"(-)");
      }
    }
    l.Set("stats_description", "string", description);
    l.Set("stats_icon", "filename", icon);
    l.Set("stats_icon", "visible", double(!icon.empty()));
    l.Set("stats_description_scrollbar", "_current_value",
          double(menu.textScroll));
    // Bind the authored limb art and condition meters to the player damage AVs.
    if (menu.page == 0) {
      const char *tiles[]{"head",     "torso",   "leftarm",
                          "rightarm", "leftleg", "rightleg"};
      const char *files[]{"head",      "torso",    "left_arm",
                          "right_arm", "left_leg", "right_leg"};
      for (int i = 0; i < 6; ++i) {
        std::string name = std::string("stats_player_") + tiles[i];
        l.Set(name, "filename",
              std::string("Interface\\Stats\\") + files[i] + (state.bodyDamage[i]>=100?"_broken.dds":".dds"));
        if(menu.mode==fo3pip::Menu::Mode::Limb){
          l.Set(name,"alpha",menu.option==i?255.:96.);
          l.Set(name+"_pct_meter","alpha",menu.option==i?255.:96.);
        }
        l.Set(name+"_pct_meter","_Value",1.f-state.bodyDamage[size_t(i)]/100.f);
      }
      l.Set("stats_player_face","visible",1.);
      const int face=std::clamp(1+int((1-p.Health()/std::max(1.f,p.MaxHealth()))*10),1,10);
      l.Set("stats_player_face","filename",std::string("Interface\\Stats\\face_")+(face<10?"0":"")+Number(face)+".dds");
      l.Set("stats_player_name","string",p.PlayerName());
      auto button=[&](const char* id,const char* key,const char* editor){
        const auto form=menu.Form(p,editor);
        const int count=form?p.ItemCount(form):0;
        const auto it=p.Definitions().items.find(form);
        if(it==p.Definitions().items.end()){l.Set(id,"visible",0.);return;}
        l.Set(id,"string",std::string(key)+"  "+it->second.name+" ("+Number(count)+")");
        l.Set(id,"target",double(count>0));l.Set(id,"_line_alpha",count?255.:128.);
      };
      button("stats_stimpak_button","A","stimpak");
      button("stats_radaway_button","A","radaway");
      button("stats_radx_button","X","radx");
      l.Set("stats_healing_mode","visible",double(menu.statusMode==0));
      l.Set("stats_healing_mode","string","X  Limbs");
      if(menu.mode==fo3pip::Menu::Mode::Limb){
        const char* names[]={"Head","Torso","Left Arm","Right Arm","Left Leg","Right Leg"};
        l.Set("stats_healing_mode","string",std::string("B  Back"));
        l.Set("stats_player_name","string",std::string(names[menu.option])+"  "+Number(100-state.bodyDamage[menu.option])+"%    A  Treat");
      }
      if(menu.statusMode==2)StatsAidEffects(l,p,menu.textScroll);
      if(menu.statusMode==1){
        float resistance=0;
        p.ActorValue(fo3player::PlayerRef,20,resistance);
        l.Set("stats_rad_resist_level","string",Number(resistance)+"%");
      }
    }

  } else {
    l.Set("MM_Headline_TimeDateInfo", "string", TimeDate(p));
    l.Set("MM_Headline_LocationInfo", "string",
          p.CellFullName(menu.map.location.cell));
    Tabs(l, "MM_Tabline",
         {Label(p, "sLocalMapTabText"), Label(p, "sWorldMapTabText"),
          Label(p, "sQuestsTabText"), Label(p, "sNotesTabText"),
          Label(p, "sCommsTabText")},
         menu.page);
    if (menu.page < 2)
      Map(l, menu, p, localTexture);
    std::vector<Row> rows;
    std::string list = menu.page == 2   ? "MM_QuestsList"
                       : menu.page == 3 ? "MM_NotesList"
                                        : "MM_RadioStationList";
    for (auto value : menu.rows) {
      auto id = uint32_t(value);
      if (menu.page == 2 && d.quests.count(id))
        rows.push_back({d.quests.at(id).name, "", false,
                        state.pipboy.selectedQuest == id});
      else if (menu.page == 3 && d.notes.count(id))
        rows.push_back(
            {d.notes.at(id).name, "", false, menu.playingNote == id});
      else if (menu.page == 4 && d.transmitters.count(id))
        rows.push_back({d.stations.at(d.transmitters.at(id).base).name, "",
                        false, state.pipboy.tunedRadio == id});
    }
    if (menu.page >= 2) {
      auto ids = List(l, list, "MM_ListMarkerTemplate", rows, menu.selected);
      for (size_t i = 0; i < ids.size(); ++i) {
        const auto id=uint32_t(menu.rows[i]);
        if ((menu.page==2&&state.pipboy.quests.at(id).status!=fo3pipdata::Completion::Active)||
            (menu.page==3&&state.pipboy.readNotes.count(id))||
            (menu.page==4&&std::find(menu.stations.begin(),menu.stations.end(),id)==menu.stations.end()))
          l.Set(ids[i], "_TextAlpha", 128.);
        l.Set(ids[i], "_selected", double(rows[i].marked));
        l.Set(ids[i], "_ShowEmptyMarker", 1.);
      }
    }
    std::string text, image;
    int type = 0;
    if (menu.selected < menu.rows.size()) {
      auto id = uint32_t(menu.rows[menu.selected]);
      if (menu.page == 2 && d.quests.count(id) &&
          state.pipboy.quests.count(id)) {
        std::vector<Row> objectives;
        std::vector<bool> finished;
        for (bool past:{false,true})for (auto index : d.quests.at(id).objectiveOrder) {
          auto o = state.pipboy.quests.at(id).objectives.find(index);
          if (o == state.pipboy.quests.at(id).objectives.end() ||
              !o->second.displayed)
            continue;
          const bool done = o->second.status != fo3pipdata::Completion::Active;
          if(done!=past)continue;
          objectives.push_back(
              {d.quests.at(id).objectives.at(index).text, "", false, done});
          finished.push_back(done);
        }
        const size_t skip=std::min(menu.textScroll,objectives.empty()?size_t(0):objectives.size()-1);
        objectives.erase(objectives.begin(),objectives.begin()+skip);
        finished.erase(finished.begin(),finished.begin()+skip);
        auto ids = List(l, "MM_QuestObjectivesList", "MM_ListMarkerTemplate",
                        objectives, SIZE_MAX);
        for (size_t i = 0; i < ids.size(); ++i) {
          l.Set(ids[i], "_TextAlpha", finished[i] ? 128. : 255.);
          l.Set(ids[i], "_ShowEmptyMarker", 1.);
          l.Set(ids[i], "_selected", double(finished[i]));
        }
        type = 4;
      } else if (menu.page == 3 && d.notes.count(id)) {
        const auto &note = d.notes.at(id);
        if (note.type == 1) {
          text = note.text;
          type = 1;
        } else if (note.type == 2) {
          image = note.image;
          type = 2;
        } else
          type = 3;
      }
    }
    if(menu.page==3)l.Set("MM_ButtonX","string",menu.questNotes?"X  All Notes":"X  Active Quest Notes");
    if(menu.page==2)l.Set("MM_ButtonX","string","X  Show on Map");
    if(menu.page==0&&!menu.hoveredDoor.empty())l.Set("MM_Headline_LocationInfo","string",menu.hoveredDoor);
    l.Set("MM_DataText", "string", text);
    l.Set("MM_DataImage", "filename", image);
    l.Set("MM_TextScrollbar", "_current_value", double(menu.textScroll));
    l.Set("MM_DataRect", "visible", double(type != 0));
    l.Set("MM_DataRect", "_ItemType", double(type));
    if (menu.page == 4) {
      l.Set("MM_Waveform", "filename", "Interface\\Radio Wave\\wave.dds");
      l.Set("MM_Waveform", "visible", double(menu.radioSignal));
    }
  }
  doc.Build();
  doc.revision = animatedRadio ? radioKey : UINT64_MAX;
  if (animatedRadio)
    doc.surface.Animate(menu.radioPhase);
  doc.surface.Render(mvp);
  using Mode=fo3pip::Menu::Mode;
  const auto* target=menu.Stack(p,menu.pending);
  if(menu.mode==Mode::Drop&&target){
    Notice(mvp,"Drop "+p.Definitions().items.at(target->formId).name+"?\n"+
        Number(menu.option+1)+" / "+Number(target->count)+"\nA  Drop     B  Cancel",p,false);
  }else if(menu.mode==Mode::Repair&&target&&size_t(menu.option)<menu.donors.size()){
    const auto* part=menu.Stack(p,menu.donors[menu.option]);
    if(part)Notice(mvp,"Repair "+p.Definitions().items.at(target->formId).name+"\n"+
      Number(100*target->condition)+"%  >  "+Number(100*p.RepairResult(target->id,part->id))+"%\nUse "+
      p.Definitions().items.at(part->formId).name+" ("+Number(100*part->condition)+"%)\n"+
      Number(menu.option+1)+" / "+Number(menu.donors.size())+"     A  Repair     B  Cancel",p,false);
  }else if (menu.travelPrompt && d.markers.count(menu.travelMarker))
    Notice(mvp,
           Label(p, "sTravelQuestion") + "\n" +
               d.markers.at(menu.travelMarker).name + "?",
           p, false, {Label(p, "sYes"), Label(p, "sNo")});
  else
    Notice(mvp, menu.actionError, p, false);
  return true;
}
inline void Conversation(const float *mvp, const fo3dialogue::Panel &panel,
                         const fo3player::Player &p,bool subtitles=true) {
  auto &doc = DialogueDocument();
  if (!doc.Ensure("menus\\dialog\\dialog_menu.xml", 1280, 1024))
    return;
  const auto key = PanelKey(panel) ^ (uint64_t(subtitles)<<63);
  if (doc.revision != key || doc.selection != panel.selected) {
    doc.Begin(p);
    auto &l = doc.layout;
    l.Set(l.Root(), "_DialogVisible", 1.);
    l.Set(l.Root(), "_ShowingText", double(panel.choices.empty()));
    l.Set("DM_CenterHeight", "y", l.height * .5);
    l.Set("DM_SpeakerText", "x", l.width * .5);
    l.Set("DM_SpeakerText", "justify", 1.);
    l.Set("DM_SpeakerNameLabel", "string", panel.title);
    l.Set("DM_SpeakerText", "string", subtitles?panel.subtitle:std::string{});
    std::vector<Row> rows;
    for (const auto &choice : panel.choices)
      rows.push_back({choice, "", false, false});
    List(l, "DM_TopicList", "DM_TopicTemplate", rows, panel.selected);
    float total = 0;
    int list = l.Find("DM_TopicList");
    for (auto c : l.Nodes()[list].children)
      if (l.Nodes()[c].dynamic)
        total += l.N(c, "height");
    l.Set(list, "height",
          std::max(l.N(l.Root(), "_MinListHeight"),
                   std::min(total, l.height * .4f)));
    ListScrollFix(l, list, panel.selected);
    doc.Build();
    doc.revision = key;
    doc.selection = panel.selected;
  }
  World(doc.surface, doc.layout, mvp);
}
inline void Quantity(const float* mvp, const fo3player::Player& p, int maximum, int amount) {
    auto &q = QuantityDocument();
    if (q.Ensure("menus\\quantity_menu.xml", 1280, 1024)) {
      const auto key = (uint64_t(maximum) << 32) | uint32_t(amount);
      if (q.revision != key) {
        q.Begin(p);
        q.layout.Set("QM_AmountMeter", "user0", double(maximum));
        q.layout.Set("QM_AmountMeter", "user2", double(amount));
        q.Build();
        q.revision = key;
      }
      World(q.surface, q.layout, mvp);
    }
}

inline Document& ContainerDocument() { static Document doc; return doc; }

inline void Container(const float* mvp, const fo3player::Player& p, const fo3transfer::Menu& menu) {
  auto& doc = ContainerDocument();
  if (!doc.Ensure("menus\\container_menu.xml",1280,1024)) return;
  const int active = menu.depositing ? 0 : 1;
  const auto& focused = menu.panes[active];
  const auto* selected = focused.cursor.selected < focused.rows.size()
      ? &focused.rows[focused.cursor.selected] : nullptr;
  if (doc.revision != menu.displayRevision) {
    doc.Begin(p);
    auto& l = doc.layout;
    const char* categories[]{"sInventoryItems","sInventoryWeapons","sInventoryApparel",
                             "sInventoryAid","sInventoryMisc","sInventoryAmmoTab"};
    l.Set(l.Root(), "_IsContainerListSelected", double(active));
    l.Set("CM_Items_TitleButton","filename","general_button_lt.dds");
    l.Set("CM_Container_TitleButton","filename","general_button_rt.dds");
    for (int side=0; side<2; ++side) {
      const auto& pane=menu.panes[side];
      l.Set(side?"CM_ContainerTitle":"CM_ItemsTitle","string",
            side && pane.filter<0 ? menu.name : Label(p,categories[pane.filter+1]));
      std::vector<Row> rows;
      for (const auto& row : pane.rows) {
        auto text = p.Definitions().items.at(row.stack.formId).name;
        if (row.count>1) text+=" ("+Number(row.count)+")";
        if (row.crime) text+=" [steal]";
        rows.push_back({text,"",row.stack.equipped,false});
      }
      auto ids=List(l,side?"CM_Container_InventoryList":"CM_Items_InventoryList",
                    "CM_list_template",rows,side==active?pane.cursor.selected:SIZE_MAX);
      for (size_t i=0; i<ids.size(); ++i) {
        l.Set(l.Find("CM_list_template_ItemMarker",ids[i]),"visible",double(rows[i].equipped));
        if (!pane.rows[i].allowed) l.Set(l.Find("ListItemText",ids[i]),"alpha",80.);
      }
    }
    l.Set("CM_Items_CapsLabel","string",Number(p.ItemCount(0xf)));
    ItemCards(l,l.Find("CM_ItemData"),p,selected?&selected->stack:nullptr);
    const auto icon=selected?p.Definitions().items.at(selected->stack.formId).icon:std::string{};
    l.Set("CM_ItemIcon","filename",icon);
    l.Set("CM_ItemIcon","visible",double(!icon.empty()));
    l.Set("CM_ArrowIcon","filename",menu.depositing?"Interface\\Shared\\Arrow\\right.dds":"Interface\\Shared\\Arrow\\left.dds");
    l.Set("CM_ArrowIcon","visible",double(selected && selected->allowed));
    doc.Build();
    doc.revision=menu.displayRevision;
  }
  World(doc.surface,doc.layout,mvp);
  if (menu.quantity && selected) Quantity(mvp,p,selected->count,menu.quantity);
  else Notice(mvp,menu.status,p,true);
}
inline void Barter(const float *mvp, const fo3player::Player &p,
                   const fo3player::BarterSession &session, bool buying,
                   size_t selected, uint64_t revision,
                   const std::string &status,
                   const fo3barter::Controls &controls = {}) {
  auto &doc = BarterDocument();
  if (!doc.Ensure("menus\\barter_menu.xml", 1280, 1024))
    return;
  // Session counters restart on reopening. Include canonical snapshot content
  // so another merchant (or a restocked inventory) never reuses the previous
  // list.
  uint64_t key = TextKey(status) ^ revision ^ session.actor ^ uint64_t(buying) ^
                 uint64_t(selected << 1);
  key ^= uint64_t(controls.filters[0] + 1) << 40;
  key ^= uint64_t(controls.filters[1] + 1) << 44;
  key = TextKey(Number(session.skill) + ":" + Number(session.discount), key);
  for (const auto *inventory : {&session.player, &session.merchant})
    for (const auto &stack : *inventory)
      key = TextKey(Number(stack.id) + ":" + Number(stack.formId) + ":" +
                        Number(stack.count) + ":" +
                        fo3menu::Value(stack.condition).text + ":" +
                        Number(stack.equipped),
                    key);
  for (const auto &choice : session.selections)
    key = TextKey(Number(choice.stack) + ":" + Number(choice.count) + ":" +
                      Number(choice.buying),
                  key);
  if (doc.revision != key) {
    doc.Begin(p);
    auto &l = doc.layout;
    l.Set(l.Root(), "_IsContainerListSelected", double(buying));
    const auto reference = p.Definitions().references.find(session.actor);
    std::string merchant;
    if (reference != p.Definitions().references.end()) {
      auto npc =
          p.Definitions().pipboy.dialogueActors.find(reference->second.base);
      if (npc != p.Definitions().pipboy.dialogueActors.end())
        merchant = npc->second.name;
    }
    l.Set("BM_ContainerTitle", "string", merchant);
    const char *categories[]{"sInventoryItems",   "sInventoryWeapons",
                             "sInventoryApparel", "sInventoryAid",
                             "sInventoryMisc",    "sInventoryAmmoTab"};
    l.Set("BM_ItemsTitle", "string",
          Label(p, categories[controls.filters[0] + 1]));
    l.Set("BM_ContainerTitle", "string",
          controls.filters[1] < 0
              ? merchant
              : Label(p, categories[controls.filters[1] + 1]));
    l.Set("BM_Items_TitleButton", "filename", "general_button_lt.dds");
    l.Set("BM_Container_TitleButton", "filename", "general_button_rt.dds");
    const fo3player::Stack *focused = nullptr;
    for (bool side : {false, true}) {
      const auto &inventory = side ? session.merchant : session.player;
      std::vector<Row> rows;
      std::vector<const fo3player::Stack *> stacks;
      int64_t caps = 0;
      for (const auto &stack : inventory) {
        if (stack.formId == 0xf)
          caps += stack.count;
        float price = 0;
        if (!fo3barter::InCategory(p.Definitions().items.at(stack.formId),
                                   controls.filters[side]) ||
            !p.BarterItemAllowed(session.actor, stack) ||
            !p.BarterPrice(stack, side, session.discount, price))
          continue;
        int32_t pending = 0;
        for (const auto &choice : session.selections)
          if (choice.buying == side && choice.stack == stack.id)
            pending = choice.count;
        const auto &item = p.Definitions().items.at(stack.formId);
        rows.push_back(
            {item.name +
                 (stack.count > 1 ? " (" + Number(stack.count) + ")" : ""),
             Decimal(price), stack.equipped, pending > 0});
        stacks.push_back(&stack);
      }
      List(l, side ? "BM_Container_InventoryList" : "BM_Items_InventoryList",
           "BM_list_template", rows, side == buying ? selected : SIZE_MAX);
      l.Set(side ? "BM_Container_CapsLabel" : "BM_Items_CapsLabel", "string",
            Number(caps));
      if (side == buying && selected < stacks.size())
        focused = stacks[selected];
    }
    int64_t net = 0;
    std::string reason;
    p.BarterBalance(session, net, reason);
    l.Set("BM_CapsFlow", "_Value", Number(std::abs(net)));
    l.Set(l.Root(), "_ArrowDirection", net < 0 ? 2. : 1.);
    l.Set("BM_CapsFlow", "visible", double(net != 0));
    l.Set("BM_ButtonX", "_box_visible", double(!session.selections.empty()));
    ItemCards(l, l.Find("BM_ItemData"), p, focused);
    if (focused) {
      float price = 0;
      if (p.BarterPrice(*focused, buying, session.discount, price))
        Card(l, l.Find("BM_ItemData"), "ValueInfo", Decimal(price));
    }

    if (focused) {
      const auto &item = p.Definitions().items.at(focused->formId);
      l.Set("BM_ItemIcon", "filename", item.icon);
      l.Set("BM_ItemIcon", "visible", double(!item.icon.empty()));
    }
    // Transaction feedback uses the original amount field. Original A/B footer
    // remains in place and the canonical confirmation/control path is
    // unchanged.
    if (!status.empty())
      l.Set("BM_TransactionAmount", "string", status);
    doc.Build();
    doc.revision = key;
  }
  World(doc.surface, doc.layout, mvp);
  if (controls.Editing())
    Quantity(mvp,p,controls.maximum,controls.quantity);
  else
    Notice(mvp, status, p, true);
}
inline void Shutdown() {
  for (int i = 0; i < 3; ++i) {
    auto &d = PipDocument(i);
    d.surface.Shutdown();
    d = {};
  }
  for (auto *d : {&DialogueDocument(), &BarterDocument(), &ContainerDocument(), &MessageDocument(),
                  &QuantityDocument(), &NameDocument(), &AppearanceDocument()}) {
    d->surface.Shutdown();
    *d = {};
  }
  AppearanceFrame().Shutdown();
  BookFrame().Shutdown();
  Shared().Shutdown();
}

} // namespace fo3menuui
