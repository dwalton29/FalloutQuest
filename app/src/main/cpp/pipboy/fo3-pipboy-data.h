#include <functional>
#pragma once
#include <cstdint>
#include <array>
#include <map>
#include <tuple>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "../npc/fo3-character-appearance.h"
namespace fo3pipdata {
struct Condition {
  uint8_t flags = 0;
  uint16_t function = 0;
  float value = 0;
  uint32_t a = 0, b = 0, run = 0, reference = 0;
};
struct Point {
  float x = 0, y = 0;
};
struct World {
  std::string name, image;
  uint32_t parent = 0;
  uint16_t parentFlags = 0;
  int32_t width = 0, height = 0;
  int16_t nwX = 0, nwY = 0, seX = 0, seY = 0;
  float scale = 1, offsetX = 0, offsetY = 0;
  float centreX=0,centreY=0; // NAM0/NAM9 midpoint, in game units.
  uint8_t flags = 0;
  bool valid = false;
  // Fallout3.exe 00946172..00946197 maps the playable rectangle into
  // the authored image: 104/1024 border, 816/1024 content extent.
  static constexpr float Border=104.f/1024.f,Content=816.f/1024.f;
  Point ToMapPoint(float x,float y)const{
    const float factor=scale==0?1:scale;
    return {(x-centreX)*factor+centreX+offsetX,(y-centreY)*factor+centreY+offsetY};
  }
  Point Project(float x, float y) const {
    const auto p=ToMapPoint(x,y);
    // MNAM identifies whole corner cells, not their two lower-left vertices.
    return {Border+Content*(p.x/4096.f-nwX)/float(seX-nwX+1),
            Border+Content*(float(nwY+1)-p.y/4096.f)/float(nwY-seY+1)};
  }
  Point Unproject(Point p) const {
    const float x=(nwX+(p.x-Border)/Content*(seX-nwX+1))*4096.f;
    const float y=(nwY+1-(p.y-Border)/Content*(nwY-seY+1))*4096.f;
    const float factor=scale==0?1:scale;
    return {(x-centreX-offsetX)/factor+centreX,(y-centreY-offsetY)/factor+centreY};
  }
};
struct Placement {
  uint32_t base = 0, cell = 0, world = 0, flags = 0, parent = 0;
  bool opposite = false;
  bool openByDefault=false;
  uint32_t linkedReference=0;
  float patrolWait=0;
  bool patrolAction=false;
  float x = 0, y = 0, z = 0;
  float rx=0,ry=0,rz=0,scale=1;
  uint32_t owner=0, teleportRef=0;
};
struct TriggerPrimitive {
  std::array<float,3> bounds{};
  uint32_t kind=0; // original XPRM: 1 box, 2 sphere
  bool valid=false;
  bool modelSpace=false;
  std::array<float,3> center{};
  std::array<float,9> axes{1,0,0,0,1,0,0,0,1};
};
struct Marker : Placement {
  std::string name;
  uint8_t type = 0, mapFlags = 0;
  float radius=0; // Optional authored XRDS override.
};
struct ResultScript {
  std::string source;
  std::vector<uint8_t> compiled, header;
  std::vector<uint32_t> references;
  std::vector<std::pair<std::string,std::vector<uint8_t>>> records;
};
struct TerminalEntry {
  std::string text,result;
  uint8_t flags=0;
  uint32_t note=0,submenu=0;
  std::vector<Condition> conditions;
  ResultScript script;
};
struct Terminal {
  std::string name,description,model;
  uint32_t password=0,sound=0,script=0;
  uint8_t difficulty=5,flags=0,server=0;
  bool valid=false;
  std::vector<TerminalEntry> entries;
};
struct ObjectiveTarget {
  uint32_t reference=0;
  std::vector<uint8_t> metadata;
  std::vector<Condition> conditions;
};
struct StageItem {
  uint8_t flags=0;
  std::string log;
  std::vector<Condition> conditions;
  ResultScript result;
};
struct Objective {
  std::string text;
  std::vector<uint32_t> targets;
  bool conditionalTargets = false;
  std::vector<ObjectiveTarget> targetItems;
};
struct Stage {
  std::vector<StageItem> items;
  uint8_t flags = 0;
  std::vector<std::string> logs;
  bool scripted = false, conditional = false;
};
struct Quest {
  std::string name, editor, icon;
  uint32_t script = 0;
  uint8_t flags = 0, priority = 0;
  std::vector<uint16_t> stageOrder;
  std::vector<uint32_t> objectiveOrder;
  std::vector<std::string> diagnostics;
  std::unordered_map<uint16_t, Stage> stages;
  std::unordered_map<uint32_t, Objective> objectives;
  std::vector<Condition> conditions;
  float scriptDelay=5.f; // Supplied FALLOUT.INI default; ESM DATA can override.
};
struct PerkEffect {
  uint8_t type = 0, rank = 0, priority = 0, stage = 0, entryPoint = 0,
          function = 0, parameterType = 0;
  uint32_t form = 0;
  std::vector<uint8_t> parameters;
  std::unordered_map<uint8_t, std::vector<Condition>> conditions;
  bool scripted = false;
  std::string actionLabel{};
};
struct Perk {
  std::string name, description, icon;
  uint8_t ranks = 0, minLevel = 0;
  // Vanilla PERK DATA flags: this is a level-up choice, not merely a
  // hidden/quest-awarded effect. Both properties are independent.
  bool hidden = false, playable = false;
  // Top-level CTDAs are level-up prerequisites; PRKE-local CTDAs
  // remain attached to their individual effects.
  std::vector<Condition> prerequisites;
  std::vector<PerkEffect> effects;
};
struct Note {
  std::string name, text, icon, image;
  uint8_t type = 0;
  uint32_t sound = 0, npc = 0, topic = 0;
};
struct Effect {
  uint32_t id = 0, magnitude = 0, area = 0, duration = 0, range = 0, av = 0;
  std::vector<Condition> conditions;
};
struct Magic {
  uint32_t flags = 0, archetype = 0, av = 0, script = 0;
  uint32_t resistance = UINT32_MAX, temporaryPerk = 0;
  std::string name;
};
struct Ingestible {
  std::vector<Effect> effects;
  uint32_t flags = 0, withdrawal = 0, sound = 0;
  float addictionChance = 0;
};
struct EffectShader {
  std::string fillTexture,particleTexture,holesTexture;
  uint32_t addon=0;
  uint8_t flags=0;
  float addonFadeIn=0,addonStartScale=1,addonScaleIn=0;
};
struct DebrisModel {std::string path;uint8_t percentage=0,flags=0;};
struct Enchantment {
  uint32_t type=0,charge=0,cost=0;
  uint8_t flags=0;
  std::vector<Effect> effects;
};
struct EffectSpell {
  std::string name;
  std::vector<Effect> effects;
};
// Engine-defined EFID for UMON, with no MGEF record in Fallout3.esm.
inline constexpr uint32_t UsageMonitorEffect=0x14f;
inline constexpr uint32_t IngestibleMedicine=4;
inline constexpr uint32_t MagicRecover=2, MagicDetrimental=4;
inline constexpr uint32_t MagicValue=0, MagicScript=1, MagicChameleon=12, MagicStimpak=34;
struct Topic {
  std::string editor, text;
  uint8_t type=0, flags=0;
  float priority=50;
  std::vector<uint32_t> quests;
};
struct ActorDefinition {
  std::array<int16_t,6> objectBounds{};
  uint32_t bodyParts=0; // CREA PNAM, resolved with the original traits template.
  std::string editor, name;
  uint32_t race=0, actorClass=0, voice=0, script=0, templateActor=0,combatStyle=0;
  float karma=0;int16_t disposition=0;
  uint16_t templateFlags=0;
  bool female=false,talkingActivator=false,creature=false;
  uint8_t creatureType=255;
  std::unordered_map<uint32_t,int8_t> factions;
  std::vector<uint32_t> packages;
  std::vector<uint8_t> aiData;
};
struct PackageLocation {
  uint32_t type=0xffffffffu,value=0;
  int32_t radius=0;
  bool valid=false;
};
struct PackageSchedule {
  int8_t month=-1,weekday=-1,hour=-1;
  uint8_t date=0;
  int32_t duration=0;
  bool valid=false;
};
struct PatrolPoint { uint32_t reference=0; Placement placement; };
struct PackageDefinition {
  std::vector<uint32_t> idleAnimations;
  std::string editor;
  uint32_t flags=0,combatStyle=0;
  uint32_t dialogueTopic=0,dialogueType=0,dialogueFlags=0;
  bool dialogueValid=true;
  bool combatStyleValid=true;
  uint8_t type=0xff;
  uint16_t behaviorFlags=0,typeFlags=0;
  PackageLocation location,location2,target,target2;
  PackageSchedule schedule;
  bool patrolRepeat=true,patrolCircular=false;
  uint32_t escortDistance=0;bool escortDistanceValid=false;
  std::vector<PatrolPoint> patrol;
  std::string patrolUnsupported;
  std::vector<Condition> conditions;
  bool scripted=false,procedureActions=false,otherProcedureScript=false;
  // Legacy source view; execution uses the complete procedure fragments below.
  std::string onBeginScript;
  std::array<ResultScript,3> procedureScripts; // POBA, POEA, POCA
  std::array<uint32_t,3> procedureIdles{};
  std::array<uint32_t,3> procedureTopics{};
};
struct Response {
  Response()=default;
  Response(uint32_t s,uint8_t n,std::string t):sound(s),number(n),text(std::move(t)){}
  uint32_t sound = 0;
  uint8_t number = 0;
  std::string text;
  uint32_t emotion=0, speakerAnimation=0, listenerAnimation=0;
  int32_t emotionValue=0;
  uint8_t flags=0;
  std::string notes, edits;
};
struct Info {
  uint32_t id = 0, topic = 0, quest = 0, speaker = 0;
  uint8_t type = 0, flags = 0;
  std::vector<Condition> conditions;
  std::vector<Response> responses;
  std::vector<uint32_t> links;
  std::vector<std::string> scripts;
  bool compiledOnly = false, orderValid=true;
  uint32_t previous=0, challenge=0, challengeValue=0, recordFlags=0;
  uint8_t nextSpeaker=0, flags2=0;
  std::string prompt;
  std::vector<uint32_t> addedTopics, linksFrom;
  ResultScript begin, end;
};
struct MessageDefinition {
  std::string title, text;
  std::vector<std::string> buttons;
  uint32_t displayFlags = 0;
  uint32_t displaySeconds = 0;
};
struct Station {
  std::string name;
  uint32_t voice = 0, sound = 0;
};
struct Transmitter : Placement {
  uint32_t reference=0;
  float radius = 0, staticPercent = 0;
  uint32_t range = 0, position = 0;
};
struct Script : ResultScript {
  std::unordered_map<uint32_t, std::string> variables;
};
struct RadiationStage {
  uint32_t threshold = 0, spell = 0;
};
struct FurnitureDefinition { std::string model,editor; uint32_t markers=0; bool valid=false; };
struct IdleMarkerDefinition { uint8_t flags=0; float timer=0; bool valid=false; std::vector<uint32_t> animations; };
struct SkillPresentation { std::string name,description,icon; };
struct Definitions {
  std::unordered_map<uint32_t,Terminal> terminals;
  // Scripted non-actor placements have numeric locals too. Keep them separate
  // from referenceScripts, whose iteration is the original actor census.
  std::unordered_map<uint32_t,TriggerPrimitive> triggerPrimitives;
  std::unordered_map<uint32_t,std::pair<uint32_t,uint32_t>> objectReferenceScripts; // script,base
  // Original AVIF skill descriptions and ICON paths, indexed by player
  // actor-value skill slot 32..45, including the unused slot at 44.
  std::array<SkillPresentation,14> skills{};
  std::array<SkillPresentation,7> special{};
  std::unordered_map<uint32_t,IdleMarkerDefinition> idleMarkers;
  std::unordered_map<uint32_t,std::vector<Condition>> idleConditions;
  std::unordered_map<uint32_t,uint32_t> idleParents;
  std::unordered_set<uint32_t> idleAnimationObjects;
  std::unordered_map<uint32_t,FurnitureDefinition> furniture;
  std::unordered_set<uint32_t> terminalBases;
  std::unordered_set<uint32_t> childRaces;
  std::unordered_map<uint32_t,std::array<uint32_t,2>> raceAges; // younger, older
  std::unordered_map<uint32_t,std::array<float,2>> raceHeights;
  std::unordered_map<uint32_t, RadiationStage> radiationStages;
  std::unordered_map<uint32_t, World> worlds;
  std::unordered_set<uint32_t> doorBases;
  std::unordered_map<uint32_t, std::vector<Placement>> doors;
  std::unordered_map<uint32_t, Marker> markers;
  std::unordered_map<uint32_t,uint32_t> waterSources,waterSpells; // ACTI.WNAM -> WATR.XNAM -> SPEL
  std::unordered_map<uint32_t, Placement> targets;
  std::unordered_map<uint32_t, Quest> quests;
  std::unordered_map<uint32_t, Perk> perks;
  std::unordered_map<uint32_t, Note> notes;
  std::unordered_map<uint32_t,std::vector<uint32_t>> noteQuests;
  std::unordered_map<uint32_t, MessageDefinition> messages;
  std::unordered_map<uint32_t, Ingestible> aid;
  std::unordered_map<uint32_t, Magic> magic;
  std::unordered_map<uint32_t, Enchantment> enchantments;
  std::unordered_map<uint32_t, EffectShader> effectShaders;
  std::unordered_map<uint32_t, std::vector<DebrisModel>> debrisModels;
  std::unordered_map<uint32_t, EffectSpell> effectSpells;
  std::unordered_map<uint32_t, Station> stations;
  std::unordered_map<uint32_t, Transmitter> transmitters;
  std::unordered_map<uint32_t, std::vector<Info>> topics;
  std::unordered_map<uint32_t, std::string> topicNames, voices, sounds;
  std::unordered_map<uint32_t, uint32_t> npcVoices, cellWorlds;
  std::unordered_map<uint32_t, std::string> cellEditors;
  std::unordered_map<uint32_t, std::unordered_set<uint32_t>> linkedRadioCells;
  std::unordered_map<uint32_t,std::array<int32_t,2>> cellGrids;
  std::map<std::tuple<uint32_t,int32_t,int32_t>,uint32_t> exteriorCells;
  std::unordered_map<uint32_t, Script> scripts;
  std::unordered_set<uint32_t> scriptReferencedForms; // Script operands and GetDistance references survive placement pruning.
  std::unordered_map<std::string, uint32_t> questNames;
  bool playerFemale = false;
  fo3character::Catalog appearance;
  std::unordered_map<uint32_t,std::array<std::array<std::string,3>,2>> raceBodyModels;
  std::unordered_map<uint32_t,std::vector<uint32_t>> formLists;
  std::unordered_map<uint32_t,std::array<uint32_t,2>> raceVoices;
  std::unordered_map<uint32_t,Topic> dialogueTopics;
  std::unordered_map<uint32_t,ActorDefinition> dialogueActors;
  std::unordered_map<uint64_t,uint32_t> invariantActorCategories;
  std::unordered_map<uint32_t,PackageDefinition> packages;
  std::unordered_map<uint64_t,std::vector<PatrolPoint>> actorPatrols;
  std::unordered_map<uint64_t,std::string> actorPatrolUnsupported;
  std::unordered_set<uint64_t> actorPatrolCircular;
  std::unordered_map<uint32_t,std::pair<std::string,uint32_t>> referenceScripts;
  std::unordered_map<std::string,uint32_t> formNames;
  std::unordered_map<uint32_t,std::string> idleModels;
  std::vector<uint32_t> greetings, topLevelTopics;
  uint32_t radioHello = 0;
  // Recovered Fallout3.exe Setting defaults; ESM GMSTs override these.
  float sayOncePerDayHours=12; // Fallout3.exe fSayOncePerDayInfoTimer default.
  std::unordered_map<std::string,float> speechSettings;
  float discoveryRadius = 1000, markerVisibleDistance=20000;
  float travelWalkSpeed=85,hostileExteriorDistance=3000,hostileInteriorDistance=2000;
  uint32_t discoveryXP=10;
  float worldZoomMin=.75f,worldZoomMax=5.f,localZoomMin=.1f,localZoomMax=.9f;
};
bool Relevant(const std::string &type);
void Decode(Definitions &, const std::string &, uint32_t id, uint32_t flags,
            const std::vector<uint8_t> &payload, uint32_t cell, uint32_t world,
            uint32_t topic);
void Finalize(Definitions &);
bool InCell(const Definitions &, uint32_t current, uint32_t prefix);
struct NoteSegment { uint32_t info; std::vector<std::string> paths; };
std::vector<NoteSegment> NoteSegments(const Definitions&,uint32_t note);
std::vector<std::string> NoteAudio(const Definitions &, uint32_t note);
} // namespace fo3pipdata

namespace fo3weapon {struct Definitions;}
namespace fo3pipdata {void FinalizeLevelledCategories(Definitions&,const fo3weapon::Definitions&);}

namespace fo3pipdata {
std::string VoicePath(const Definitions &, const Info &, const Response &, uint32_t voice);
uint32_t ActorVoice(const Definitions &,uint32_t base);
const ActorDefinition* ActorCategory(const Definitions&,uint32_t base,uint16_t category,const std::function<uint32_t(uint32_t)>& select={});
}
