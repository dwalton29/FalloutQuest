#pragma once
#include <cmath>
#include "video/fo3-movie-request.h"
#include "player/fo3-player-scale.h"
#include "fo3-corpse-pose.h"
#include "fo3-sneak-defaults.h"

#include "pipboy/fo3-pipboy-session.h"
#include "player/fo3-experience.h"
#include "player/fo3-paged-state.h"
#include "scripting/fo3-event-scripts.h"
#include "scripting/fo3-script-actions.h"
#include "scripting/fo3-script-imagespace.h"
#include "world/fo3-reference-state.h"
#include "world/fo3-cell-traversal.h"
#include "weapons/fo3-weapon-data.h"
#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace fo3script {class CompileCache;}
namespace fo3player {
constexpr uint32_t PlayerBase = 0x7u;
constexpr uint32_t PlayerRef = 0x14u;
enum class Special : uint8_t {
  Strength,
  Perception,
  Endurance,
  Charisma,
  Intelligence,
  Agility,
  Luck
};
// DNAM order; Throwing is an unused original slot, not New Vegas Survival.
enum class Skill : uint8_t {
  Barter,
  BigGuns,
  EnergyWeapons,
  Explosives,
  Lockpick,
  Medicine,
  MeleeWeapons,
  Repair,
  Science,
  SmallGuns,
  Sneak,
  Speech,
  Throwing,
  Unarmed
};
enum class ItemKind : uint8_t {
  Weapon,
  Armour,
  Ammo,
  Aid,
  Ingredient,
  Misc,
  Key,
  Book,
  Note
};

struct Item {
  fo3weapon::Definition weapon;
  uint32_t formId = 0, recordFlags = 0, bipedMask = 0, script = 0,
           enchantment = 0;
  ItemKind kind = ItemKind::Misc;
  std::string editorId, name, model, femaleModel, icon, femaleIcon,shortName;
  int32_t value = 0, maxCondition = 0;
  float weight = 0;
  uint8_t ingestibleFlags=0;
  int32_t equipType=-1;
  int8_t bookSkill=-1;
  bool playable = true, questItem = false, cannotDrop = false,
       valueKnown = true, powerArmor = false;
  uint32_t repairList=0;
  std::string groundModel{};
};
// Original XOWN/XRNK or COED owner + rank/global union. A missing owner
// inherits CELL ownership. A null owner is not an ownership exemption.
struct OwnershipData {
  uint32_t owner=0, global=0;
  int32_t rank=0;
  bool explicitOwner=false, valid=true;
};
enum class OwnershipKind { Unowned, Player, NPC, Faction, Unknown };
struct OwnershipResult {
  OwnershipData data;
  OwnershipKind kind=OwnershipKind::Unowned;
  uint32_t cell=0;
  bool inherited=false, permitted=true, known=true, karmaEligible=false;
  bool Theft() const {return known && !permitted;}
};
enum class CrimeAction : uint8_t { Take, PickLock, ForceLock, Hack };
struct TheftEvent {
  CrimeAction action=CrimeAction::Take;
  uint32_t reference=0,item=0,container=0,owner=0,player=PlayerRef,cell=0,world=0;
  int32_t count=0;
  float karmaDelta=0;
  std::array<float,3> position{};
  bool positionKnown=false;
  // No fabricated witness/detection result; later crime perception consumes this.
};
struct KarmaEvent {float amount=0,requested=0;};
struct ItemScriptInstance {
  uint32_t reference=0;
  std::map<uint32_t,float> numbers;
  std::map<uint32_t,uint32_t> references;
};
struct Stack {
  uint64_t id = 0;
  uint32_t formId = 0;
  int32_t count = 0;
  float condition =
      1; // normalized instance condition, never merged across conditions
  bool equipped = false;
  uint16_t loadedRounds = 0;
  bool needsAction = false;
  OwnershipData ownership{};
  bool equipmentLocked=false;
  std::shared_ptr<const ItemScriptInstance> scriptInstance{};
};
struct WorldWeapon {
  Stack instance;
  fo3weapon::WorldPose pose;
};
struct Rules {
  // Fallout3.exe settings used by the actor knockback calculation.
  float knockbackAgilBase=1.f,knockbackAgilMult=-.008f,knockbackDamageBase=50.f,knockbackDamageMult=10.f;
  float healthEnduranceMult = 0, healthEnduranceOffset = 0, healthLevelMult = 0;
  float apBase = 0, apMult = 0, carryBase = 0, carryMult = 0;
  float skillPrimaryMult=2,skillLuckMult=.5f; // Verified native fAVDSkill defaults.
  float medicineBase=1,medicineMult=.5f,addictionThreshold=70;
  float radEnduranceMult=2,radEnduranceOffset=-1;
  float tagSkillBonus=15; // fAVDTagSkillBonus.
};
enum class LockChange : uint8_t { Locked, Key, Picked, Forced, Broken, ScriptUnlocked };
struct LockOverride { LockChange change=LockChange::Locked; uint8_t level=0,forceFailures=0; bool rewarded=false; };
struct LockInfo { bool known=false,locked=false,broken=false,leveled=false; uint8_t level=0,flags=0,forceFailures=0; uint32_t key=0; };
enum class PickAccess { Ready, Unlocked, Unsupported, RequiresKey, Skill, NoPins, Broken };
struct Reference {
  uint32_t base = 0, flags = 0, owner = 0, key = 0, cell = 0;
  int32_t count = 1;
  float condition = 1;
  bool locked = false, valid = true;
  OwnershipData ownership{};
  uint8_t lockLevel=0,lockFlags=0;
  std::array<uint8_t,8> lockMetadata{};
};
struct LootEntry {
  uint32_t form = 0, owner = 0;
  int32_t count = 1;
  uint16_t level = 1;
  float condition = 1;
  bool extra = false;
  uint32_t ownerParameter=0;
};
struct Container {
  std::string name;
  uint32_t script = 0;
  bool valid = true, respawns = false;
  std::vector<LootEntry> entries;
};
struct LootList {
  uint8_t flags = 0, chanceNone = 0;
  uint32_t global = 0;
  bool valid = true;
  std::vector<LootEntry> entries;
};
// Scene-independent game coordinates. Nonresident actors freeze here rather
// than moving through unavailable geometry. No tracking/render pointers.
struct RagdollPush {
  std::array<float,3> originOffset{}; // OpenXR metres from actor origin at the instruction.
  float speed=0;
  bool operator==(const RagdollPush& other)const{return originOffset==other.originOffset&&speed==other.speed;}
};
struct ActorState {
  uint32_t cell=0,world=0,package=0,sequence=0,hostile=0;
  std::array<float,3> position{};
  float yaw=0,packageWaitSeconds=0; // OpenXR scene yaw for actor poses.
  uint64_t equippedWeapon=0;
  bool dead=false, alert=false, weaponLocked=false, revivedAuthoredCorpse=false;
  std::shared_ptr<const CorpsePose> corpse;
};
enum class QuestNoticeKind : uint8_t { Added, Updated, Completed };
struct ScriptItemNotice {uint32_t form=0;int32_t count=0;};
struct QuestNotice { uint32_t quest=0; QuestNoticeKind kind=QuestNoticeKind::Updated; };
struct ExperienceNotice {
  uint32_t amount=0,total=0;
  bool levelUp=false;
  uint16_t committedLevel=1;
  uint32_t thresholdStart=0,thresholdEnd=200;
};
struct ScriptMessage {
  uint32_t form=0, owner=0;
  std::string title,text;
  std::vector<std::string> buttons;
  float argument=0;bool hasArgument=false;
  uint32_t notificationSeconds=0;
};
struct MerchantVisit {uint32_t day=0;float hour=0;};
struct PlayerMove {
  uint32_t marker=0,cell=0,world=0;
  std::array<float,3> position{},rotation{};
  bool pending=false;
};
struct ActiveAid {
  uint32_t source=0,index=0;
  float magnitude=0;
  double remaining=0;
};
inline constexpr size_t MaxActiveAid=1024;
struct ShaderPlayback {float elapsed=0,duration=-1;uint32_t variantSeed=0;};
struct PlacedBlastHit {uint32_t explosion=0,target=0;float distance=0;};
struct PlacedEffect {uint32_t target=0,enchantment=0,index=0;float remaining=0,magnitude=0;};
struct State {
  bool inCharGen=false,locationSpecificLoadScreens=false;
  float playerScale=1;
  uint32_t playerRace=0;
  bool playerToddler=false,autoDisplayObjectives=false;
  fo3movie::Request movie;
  uint8_t playerSex=2; // 2 inherits the original NPC_ player record.
  std::string playerName,nameDraft;
  uint32_t nameMenuOwner=0;
  uint32_t appearanceMenuOwner=0,specialMenuOwner=0,specialMenuTotal=0;
  fo3character::Appearance appearance,appearanceDraft;
  std::array<uint8_t,7> specialDraft{};
  std::array<uint8_t,4> taggedSkills{{255,255,255,255}}; // DNAM skill indices, 255 empty.
  std::array<uint8_t,14> tagBonuses{}; // Applied grant, retained across capped/replaced tags.
  uint32_t tagMenuOwner=0,tagMenuTotal=0;
  uint16_t tagDraft=0;
  bool additionalSpecial=false,additionalTags=false;
  uint64_t scriptRandom=0; // Zero until the first committed scripted draw.
  uint32_t noActivationSound=0;
  PlayerMove playerMove;
  fo3pipdata::SessionState pipboy;
  std::array<uint8_t, 7> special{};
  std::array<uint8_t, 14> skills{}, skillOffsets{};
  uint16_t level = 1;
  int32_t baseHealth = 0;
  float karma = 0, healthDamage = 0, apSpent = 0;
  // Damage modifiers: head, torso, left/right arm, left/right leg.
  std::array<float,6> bodyDamage{};
  std::vector<ActiveAid> activeAid;
  std::unordered_set<uint32_t> addictions;
  uint8_t disabledControls=0;
  std::unordered_set<uint32_t> restrainedActors;
  std::unordered_set<uint32_t> ignoredCrimeActors;
  std::unordered_map<uint32_t,uint32_t> talkingActivators;
  std::unordered_map<uint64_t,double> dailyPackages;
  // One authoritative 24-hour clock shared by lighting and authored AI PACKs.
  // GameDaysPassed tracks midnight boundaries; dated calendar gates remain unsupported.
  float gameHour = 12.0f;
  uint32_t gameDaysPassed = 0;
  uint32_t gameYear=2277,gameMonth=7,gameDay=17; // Original GLOB default: 17 August 2277 (GameMonth 0-based).
  uint16_t debugPerkPoints=0; // Development selection budget; saved only when nonzero.
  uint32_t experience=0; // Canonical earned XP; level-up allocation remains a separate subsystem.
  std::unordered_map<uint32_t,LockOverride> locks;
  std::unordered_map<uint32_t,std::array<float,10>> actorVariables;
  std::unordered_map<uint64_t,uint8_t> factionRelations;
  // Effective reference memberships, copied from the resolved Factions template
  // on first edit. An empty map records removal of every original membership.
  std::unordered_map<uint32_t,std::unordered_map<uint32_t,int8_t>> actorFactions;
  // Last adopted package and whether its real procedure completed. Keeps actor
  // OnPackage callbacks one-shot across scene retirement and save/reload.
  std::unordered_map<uint32_t,std::pair<uint32_t,bool>> actorPackageEvents;
  std::unordered_map<uint32_t,bool> essentialFlags;
  std::unordered_map<uint64_t,float> dailySaidInfos;
  std::unordered_map<uint32_t,std::vector<uint32_t>> scriptPackages;
  std::unordered_map<uint32_t,float> questScriptDelays;
  std::unordered_map<uint64_t,float> actorAIValues; // reference + original actor-value ID
  std::unordered_map<uint32_t,uint16_t> actorSpawnLevels;
  std::unordered_map<uint64_t,uint32_t> actorTemplateChoices;
  // Accumulated object damage, keyed by the original placed reference.
  std::unordered_map<uint32_t,float> objectDamage;
  uint64_t damageModelRevision=0; // Render cache generation, rebuilt on restore.
  std::unordered_map<uint32_t,bool> doorStates; // Script/activation open targets, not animation phases.
  // Staged world state. Script Enable/Disable stays unavailable until scene
  // publication is integrated; this overlay is never a success-only command.
  std::unordered_map<uint32_t,bool> referenceEnabled;
  uint64_t referenceStateRevision=0;
  uint64_t nextStackId = 1;
  std::vector<Stack> inventory;
  std::unordered_set<uint32_t> collected;
  // Per-save SetQuestObject overrides; original ESM item metadata remains immutable.
  std::unordered_map<uint32_t,bool> questObjectFlags;
  std::unordered_map<uint32_t, std::vector<Stack>> containers;
  std::unordered_map<uint32_t,MerchantVisit> merchantVisits;
  // Actor reference -> stock chest; zero removes the authored XMRC link.
  std::map<uint32_t,uint32_t> merchantContainerOverrides;
  std::unordered_map<uint32_t,int32_t> actorDispositionModifiers;
  std::unordered_map<uint32_t,uint32_t> cellNameMessages; // CELL -> original MESG FULL
  std::unordered_set<uint32_t> achievements; // local authored events, no platform unlock
  std::vector<WorldWeapon> worldWeapons;
  bool developmentWeaponGranted = false;
  std::unordered_map<uint32_t,float> actorKnockouts;
  std::unordered_map<uint32_t,uint32_t> actorKillers;
  // Scene-axis velocity changes waiting for the actor's articulated physics rig.
  std::map<uint32_t,std::vector<RagdollPush>> ragdollPushes;
  std::map<std::pair<uint32_t,uint32_t>,ShaderPlayback> magicShaders;
  std::map<uint32_t,uint32_t> combatStyleOverrides;
  std::set<uint32_t> playerTeammates;
  // REFR/ACHR/ACRE and CELL FormIDs share one namespace. Zero clears direct ownership.
  std::map<uint32_t,uint32_t> ownerOverrides;
  std::vector<PlacedEffect> placedEffects;
  std::vector<PlacedBlastHit> placedBlastHits;
  std::unordered_set<uint32_t> unconsciousActors,ghostActors;
  std::unordered_map<uint32_t,float> actorDamage;
  std::unordered_map<uint64_t,float> actorLimbDamage; // REFR and BPTD part type -> fraction lost.
  PagedStateMap<ActorState> actors;
};
struct CellOwnership {OwnershipData data;uint8_t flags=0;std::string editor,name;};
// Sparse immutable XESP graph, independent of Pip-Boy target pruning.
struct EnableParent {uint32_t reference=0;uint8_t flags=0;bool valid=true;};
struct RepairOffer {
  uint64_t stack=0;
  uint32_t form=0;
  float condition=0;
  int32_t count=0,price=0;
  bool operator==(const RepairOffer& b) const {
    return stack==b.stack&&form==b.form&&condition==b.condition&&count==b.count&&price==b.price;
  }
};
struct RepairSession {
  const void* owner=nullptr;
  uint32_t actor=0;
  float target=0;
  std::vector<RepairOffer> offers;
  int64_t total=0;
};
struct BarterRequest {uint32_t actor=0;int discount=0;};
struct BarterSelection {uint64_t stack=0;int32_t count=0;bool buying=false;};
struct BarterSession {
  uint32_t actor=0,container=0;int discount=0;
  const void* owner=nullptr;uint8_t skill=0;
  std::unordered_map<uint32_t,uint8_t> perks;
  std::vector<Stack> player,merchant;
  std::vector<BarterSelection> selections;
};
struct ExplosionDefinition {
  // Fallout3.exe 0x5bde70 is shared by the actor hit and image-space paths.
  static float RadialFraction(float distance,float range){
    if(!std::isfinite(distance)||!std::isfinite(range)||distance<0||range<=0||distance>=range)return 0;
    const float ratio=distance/range;
    return 1.f-ratio*ratio;
  }
  float PlacedHitDamage(float distance,const fo3weapon::Definitions& rules)const{
    // A script-placed EXPL starts with condition 1 (0x8424e2).
    return damage*(rules.conditionBase+rules.conditionMult)*RadialFraction(distance,radius);
  }
  std::string model;
  float force=0,damage=0,radius=0,imageRadius=0,radiation=0,radiationTime=0,radiationRadius=0;
  uint32_t light=0,sound=0,flags=0,impactData=0,sound2=0,imageModifier=0,placedObject=0,enchantment=0;
};
struct DestructionStage {
  uint8_t healthPercent=0,index=0,modelStage=0,flags=0;
  uint32_t selfDamage=0,explosion=0,debris=0,debrisCount=0;
  std::string model;
};
struct DestructibleDefinition {
  uint32_t health=0;
  std::vector<DestructionStage> stages;
};
struct Catalog {
  std::array<float,4> pipLight{}; // LIGH colour and radius in game units
  bool goreDisabled=false;
  std::unordered_map<uint32_t,ExplosionDefinition> explosions;
  std::unordered_map<uint32_t,DestructibleDefinition> destructibles;
  // Complete XTEL records, keyed by placed source door.
  std::unordered_map<uint32_t, Fo3DoorTeleport> doorTeleports;
  fo3weapon::Definitions weapons;
  std::unordered_map<uint32_t,uint32_t> merchantContainers,merchantServices;
  std::unordered_map<std::string,float> barterSettings;
  uint32_t screenBloodMaxCount=0;
  uint32_t merchantRespawnHours=72; // Fallout3.exe iHoursToRespawnCell default.
  std::unordered_set<uint32_t> encounterZoneReferences;
  // Immutable original ACHR census. This is a source data catalogue, not a
  // request to build actor visuals or simulate every world CELL.
  std::unordered_map<uint32_t,fo3pipdata::Placement> actorPlacements;
  fo3pipdata::Definitions pipboy;
  // Derived once when the Player freezes its catalogue; never stores pointers
  // into copyable/sortable INFO vectors. A zero topic marks an invalid identity.
  std::unordered_map<uint32_t,std::pair<uint32_t,size_t>> dialogueInfos;
  std::unordered_map<uint32_t, Item> items;
  std::unordered_map<uint32_t, Reference> references;
  std::unordered_map<uint32_t,EnableParent> enableParents;
  // Authored base SCRI associations (actor/activator/door/other object).
  std::unordered_map<uint32_t,uint32_t> eventBaseScripts;
  std::unordered_set<uint32_t> deferredBases; // CREA has no resident visual/physics adapter yet.
  std::unordered_map<uint32_t,fo3script::ImageModifier> imageModifiers;
  std::unordered_map<uint32_t,std::string> eventBaseNames;
  std::unordered_map<uint32_t,fo3script::EventProgram> eventPrograms;
  std::unordered_set<uint32_t> messageActivatorBases;
  std::unordered_map<uint32_t,std::vector<uint32_t>> actorTriggerVolumes;
  // Unfiltered handlers can inspect GetActionRef inside their bodies.
  // The FormID is the owning worldspace outdoors and CELL indoors.
  std::unordered_map<uint32_t,std::vector<uint32_t>> unfilteredActorTriggersBySpace,gameModeObjectsBySpace;
  std::vector<uint32_t> gameModeActors;
  std::unordered_set<uint32_t> doorBases, activatorBases, authoredCorpseBases;
  bool AuthoredCorpse(uint32_t reference) const {
    const auto actor=actorPlacements.find(reference);
    return actor!=actorPlacements.end()&&authoredCorpseBases.count(actor->second.base);
  }
  bool HasOpenState(uint32_t base) const {
    return doorBases.count(base)||activatorBases.count(base);
  }
  std::unordered_set<uint32_t> scriptedBases;
  std::unordered_set<uint32_t> defaultActivationDoors; // verified script passthroughs
  struct ActivationChild {uint32_t reference=0;float delay=0;};
  std::unordered_map<uint32_t,std::vector<ActivationChild>> activationChildren;
  std::unordered_set<uint32_t> parentActivateOnly;
  std::unordered_map<std::string, std::string> strings;
  std::unordered_map<uint32_t, Container> containers;
  std::unordered_map<uint32_t, Container> actorInventories;
  std::unordered_map<uint32_t, LootList> lootLists;
  std::unordered_map<uint32_t, float> globals;
  std::unordered_map<uint32_t,CellOwnership> cellOwnership;
  std::unordered_map<uint32_t,uint32_t> factionFlags;
  float theftKarma=0;
  uint32_t bobbyPin=0,infiltrator=0;
  std::unordered_map<std::string,float> lockSettings;
  uint32_t xpBumpBase = fo3experience::VanillaXPBump; // ESM iXPBumpBase GMST
  int32_t levelSkillPointsBase=11,levelSkillPointsInterval=1; // Original GMSTs
  // FO3 executable defaults; optional GMST overrides. Not FNV reputation.
  float evilMaxKarma=-250;
  int32_t karmaMajorThreshold=250;
  float gameTimeScale = 30.0f; // Fallout 3 TimeScale GLOB, default 30 game min / real min.
  std::unordered_map<std::string,float> sneakSettings=fo3sneak::NativeSettings();
  float essentialDeathTime=10.f,essentialRecoverFraction=.3f;
  float nearCombatMusicRadius=2500.f;
  float destructionSourceImpulseScale=150.f;
  float npcRunMultiplier = 1.0f; // Optional original fMoveRunMult GMST; do not invent.
  float npcBaseSpeed = 0.f; // Original fMoveBaseSpeed, in game units/second.
  // Optional original GMSTs. Missing data disables the added morale/range policy.
  std::unordered_map<std::string,float> npcCombatSettings;
  uint32_t hourGlobal=0,dayGlobal=0,monthGlobal=0,yearGlobal=0,daysPassedGlobal=0,timeScaleGlobal=0;
  int32_t lootLevelDifference = 0;
  Rules rules;
  State initial;
  uint32_t fingerprint = 0;
  uint32_t worldFingerprint = 0;
  uint32_t lootFingerprint = 0;
};
// All-or-nothing, single-master Fallout3.esm loader. No plugins, scripts or
// save import.
using TriggerModelLoader=std::function<bool(const std::string&,fo3pipdata::TriggerPrimitive&)>;
bool LoadCatalog(const std::string &esmPath, Catalog &out, std::string &error,const TriggerModelLoader& loadTrigger={});

struct ActorCensusReport {
  size_t authored=0,registered=0,alreadyTracked=0,disabledOrConditional=0;
  size_t unsupportedBase=0,unsupportedPlacement=0,limitReached=0;
};
enum class ScriptEventResult : uint8_t { NoHandler, Executed, Unsupported, Pending };
class Player;
class ScriptTransactionPlan;
enum class ScriptProgramKind : uint8_t {UnboundResult,QuestStageItem,ReferenceEvent,DialogueInfo,TerminalEntry,PackageResult,InventoryEvent};
enum class DialogueScriptPhase : uint8_t {Begin,End,Both};
enum class ScriptProgramCapture : uint8_t {None,EnteredPrograms};
struct ScriptProgramOrigin {
  ScriptProgramKind kind=ScriptProgramKind::UnboundResult;
  uint32_t record=0,item=0,sourceLine=0,topic=0,filterForm=0;
  uint16_t stage=0;
  uint32_t inventoryBase=0;uint64_t inventoryStack=0;
  std::string event;
};
// Immutable evidence of entered programs, not authority to admit world changes.
// Unbound dialogue bodies deliberately have no invented INFO form identity.
struct ScriptVariableBinding {
  uint32_t owner=0,script=0,index=0,base=0;
  bool quest=false;
  std::string ownerName,variableName;
  bool referenceSlot=false;
  bool operator==(const ScriptVariableBinding& b) const noexcept {
    return owner==b.owner&&script==b.script&&index==b.index&&base==b.base&&quest==b.quest&&
      referenceSlot==b.referenceSlot&&ownerName==b.ownerName&&variableName==b.variableName;
  }
};
struct ScriptExecution {
  static constexpr uint32_t NoParent=UINT32_MAX;
  ScriptProgramOrigin origin;
  uint32_t owner=0,activator=0,localScript=0;
  uint32_t terminalLinkedReference=0;
  // Entry-order parent index and the inherited implicit reference used by
  // distance/button/message operations. These are not the quest local owner.
  uint32_t parent=NoParent,reference=0;
  fo3pipdata::ResultScript program,container;
  // Decoded authored gate metadata, not condition outcomes or read ownership.
  // QUST entries retain item conditions; INFOs also retain their parent gates.
  uint32_t owningQuest=0; // INFO QSTI only
  std::vector<fo3pipdata::Condition> conditions,questConditions;
  // Canonical index order; preserves decoded names rather than map iteration.
  std::vector<std::pair<uint32_t,std::string>> localVariables;
  // Successful command-compiler form-name lookups, in lookup order (including
  // unreachable commands). Not expression or qualified-variable read evidence.
  std::vector<std::pair<uint32_t,std::string>> commandForms;
  // Successful form-name lookups in the all-expression preflight, in lookup
  // order. This is binding identity, not runtime read values or branch outcomes.
  std::vector<std::pair<uint32_t,std::string>> expressionForms;
  std::vector<ScriptVariableBinding> commandVariables,expressionVariables;
  // Successful bare NumericLocalKey lookups. Owner/script come from this entry;
  // pairs retain the resolved slot and normalized token in lookup order.
  std::vector<std::pair<uint32_t,std::string>> commandLocals,expressionLocals;
  // One indexed binding per CTDA 53/79 in authored list order. ownerName is
  // empty: these conditions use FormIDs, not editor-name resolution. These
  // describe potential gate dependencies, not evaluated reads or outcomes.
  std::vector<ScriptVariableBinding> conditionVariables,questConditionVariables;
  // Potential CTDA 74 and flags&4 dependencies, ordered value query then
  // comparison per condition. Each pair is (FormID, immutable catalog-default
  // float bits), never a mutable runtime value or a condition outcome.
  std::vector<std::pair<uint32_t,uint32_t>> conditionGlobals,questConditionGlobals;
  // Successful compiled global assignment targets and expression-preflight
  // global lookups, using the same immutable default-bit representation.
  std::vector<std::pair<uint32_t,uint32_t>> commandGlobals,expressionGlobals;
};
struct ReferenceEnableChange { uint32_t reference=0; bool enabled=false; };
// Owned reference-only input for the future scene coordinator. It neither runs
// scripts nor publishes world resources. Workers capture the immutable snapshots,
// never this render-thread-owned plan or mutable Player state.
class ReferenceEnablePlan {
public:
  ReferenceEnablePlan(const ReferenceEnablePlan&)=delete;
  ReferenceEnablePlan& operator=(const ReferenceEnablePlan&)=delete;
  bool HasChanges() const { return changed_; }
  const std::vector<uint32_t>& AffectedReferences() const { return affected_; }
  std::shared_ptr<const fo3world::ReferenceStateSnapshot> CandidateSnapshot() const { return candidate_; }
  std::shared_ptr<const fo3world::ReferenceStateSnapshot> RollbackSnapshot() const { return rollback_; }
private:
  friend class Player;
  ReferenceEnablePlan()=default;
  enum class Phase : uint8_t { Prepared, Applied, RolledBack };
  const Player* owner_=nullptr;
  std::shared_ptr<const uint8_t> ownerIdentity_;
  uint64_t expectedRevision_=0,expectedReferenceRevision_=0;
  bool changed_=false;
  Phase phase_=Phase::Prepared;
  std::unordered_map<uint32_t,bool> roots_;
  std::vector<uint32_t> affected_;
  std::shared_ptr<const fo3world::ReferenceStateSnapshot> candidate_,rollback_;
};
class Player {
public:
  explicit Player(Catalog catalog);
  // Idempotent, bounded source-record registration; only initial/root state,
  // never replaces an existing actor's saved cell, health or package.
  ActorCensusReport RegisterOriginalActors();
  const Catalog &Definitions() const { return *catalog_; }
  std::shared_ptr<const Catalog> SharedDefinitions() const { return catalog_; }
  const State &Snapshot() const { return state_; }
  fo3experience::Progress ExperienceProgress() const {
    auto progress=fo3experience::Evaluate(state_.level,state_.experience,catalog_->xpBumpBase);
    if(state_.inCharGen)progress.ready=false;
    return progress;
  }
  float MaxHealth() const;
  float Health() const;
  bool ActorValue(uint32_t reference,uint32_t value,float& result) const;
  bool PermanentActorValue(uint32_t reference,uint32_t value,float& result) const;
  bool ChangeActorValueDamage(uint32_t reference,uint32_t value,float amount,bool restore);
  float HealthPercentage(uint32_t reference) const;
  bool SetPlayerControls(uint32_t mask,bool enable);
  bool SetIgnoreCrime(uint32_t reference,bool ignored);
  bool SetTalkingActivatorActor(uint32_t reference,uint32_t actor);
  bool CanStartDailyPackage(uint32_t reference,uint32_t package)const;
  bool RecordDailyPackage(uint32_t reference,uint32_t package);
  uint32_t TalkingActivatorActor(uint32_t reference)const{const auto i=state_.talkingActivators.find(reference);return i==state_.talkingActivators.end()?0:i->second;}
  bool GetIgnoreCrime(uint32_t reference,bool& ignored)const;
  bool PlayerFemale()const{return state_.playerSex<2?state_.playerSex==1:catalog_->pipboy.playerFemale;}
  uint32_t PlayerRace()const;
  float PlayerTrackingScale()const;
  bool SetPlayerScale(float scale);
  bool AgePlayerRace(int steps);
  bool SetPlayerToddler(bool enabled);
  bool SetAutoDisplayObjectives(bool enabled,uint32_t owner);
  bool KillQuestUpdates();
  bool PlayMovie(uint32_t owner,const std::string& path,uint8_t flags);
  bool CompleteMovie(uint64_t serial);
  std::string PlayerName()const;
  std::string PlayerBodyModel(unsigned slot)const;
  bool SetPlayerSex(bool female);
  bool OpenPlayerNameMenu(uint32_t owner);
  bool EditPlayerName(const std::string& draft);
  bool ConfirmPlayerName();
  bool OpenAppearanceMenu(uint32_t owner);
  fo3character::Appearance AppearanceDraft() const;
  bool EditAppearance(const fo3character::Appearance& draft);
  bool ConfirmAppearance();
  bool OpenSpecialBook(uint32_t owner,uint32_t total);
  bool AdjustSpecialBook(unsigned attribute,int delta);
  bool ConfirmSpecialBook();
  int SpecialBookRemaining()const;
  bool SetCharacterGeneration(bool enabled);
  bool SetNoActivationSound(uint32_t sound);
  bool SetLocationSpecificLoadScreens(bool enabled);
  void AcknowledgePlayerMove();
  double ScriptRuntimeSeconds()const{return scriptRuntimeSeconds_;}
  std::unique_ptr<ScriptTransactionPlan> PrepareNewGameTransaction(uint32_t quest,std::string& error) const;
  bool PlayerControlDisabled(unsigned bit)const{return bit<7&&(state_.disabledControls&(1u<<bit));}
  bool SetRestrained(uint32_t reference,bool restrained);
  bool Restrained(uint32_t reference)const{return state_.restrainedActors.count(reference)!=0;}
  float MaxActionPoints() const;
  float ActionPoints() const;
  float CarryCapacity() const;
  double InventoryWeight() const;
  bool Overencumbered() const { return InventoryWeight() > CarryCapacity(); }
  uint32_t CurrentFurniture()const{return furnitureRef_;}
  uint8_t SittingState()const{return sittingState_;}
  uint8_t FurnitureMarker()const{return furnitureMarker_;}
  void SetFurnitureUse(uint32_t ref,uint8_t marker,uint8_t state){if(!state){ref=0;marker=0;}if(ref!=furnitureRef_||marker!=furnitureMarker_||state!=sittingState_){furnitureRef_=ref;furnitureMarker_=marker;sittingState_=state;++revision_;}}
  void SetScriptActorFurniture(uint32_t actor,uint32_t ref,uint8_t marker,uint8_t state);
  void ClearScriptActorFurniture();
  bool ScriptFurniture(uint32_t actor,uint32_t& ref,uint8_t& marker,uint8_t& state)const;
  bool SetPlayerTagSkill(uint32_t actorValue,unsigned slot);
  bool IsPlayerTagSkill(uint32_t actorValue)const;
  bool OpenTagSkills(uint32_t owner,uint32_t total,bool showExisting);
  int TagSkillsRemaining()const;
  bool ToggleTagSkill(unsigned skill);
  bool ConfirmTagSkills();
  bool IsSneaking()const{return sneaking_;}
  void SetSneaking(bool value){if(value!=sneaking_){sneaking_=value;++revision_;}}
  uint64_t Revision() const { return revision_; }
  // Mutable player attributes are authoritative save state, not ESM edits.
  // SPECIAL 1..10, base skill ratings 0..100 (including unused Throwing slot).
  bool SetPlayerAttributes(const std::array<uint8_t,7>& special,
                           const std::array<uint8_t,14>& skills);
  // Complete one pending advancement atomically. Unsupported perk effects
  // are never silently granted as nonfunctional levels.
  bool CommitLevelUp(const std::array<uint8_t,14>& chosenSkills,
                     uint32_t perkForm, int intenseSpecial=-1);
  // Only expose level-up choices whose game effects are actually implemented.
  bool LevelUpPerkSupported(uint32_t perkForm) const;
  bool CanSelectPerk(uint32_t id,const std::array<uint8_t,14>& chosen) const;
  bool HasPerk(const char* editor) const;
  float PerkModifier(uint32_t av) const {return PerkModifier(state_,av);}
  float ConditionalPerkModifier(uint32_t av) const {return PerkModifier(state_,av)-PerkModifier(state_,av,true);}
  float CombatPerkValue(uint8_t entry,float base,const fo3weapon::Definition& weapon,
                        uint32_t form=0,uint32_t target=0,int part=-1)const;
  float CriticalBonus(uint32_t form,uint32_t target,float roll,bool vats=false) const;
  unsigned VatsPerkChance(unsigned chance,const fo3weapon::Definition& weapon,int part,unsigned hits)const;
  int LevelSkillBudget() const;
  int LevelSkillValue(unsigned slot,int allocated) const;
  enum class SneakAction { None, Devour, Deactivate, Murder };
  SneakAction PerkAction(uint32_t reference)const;
  std::string PerkActionName(SneakAction action)const;
  bool UsePerkAction(uint32_t reference,SneakAction action);
  bool ParalyzingPalm(uint32_t reference,float roll);
  float PerkSetting(const char* key,float fallback)const;
  bool DrinkWater(uint32_t reference);
  // Persisted motion/procedure progress still dirties saves, but is sampled
  // by AI's cadence rather than invalidating every actor's conditions per step.
  uint64_t PackageRevision() const { return revision_ - actorPoseRevisions_; }
  // The caller owns pause/loading policy; this mutates only canonical game time.
  bool AdvanceGameClock(double realSeconds);
  bool AdvanceGameHours(double hours);
  // Mutable engine GLOB values must not resolve through immutable ESM defaults.
  bool GlobalValue(uint32_t form,float& value) const;
  // Invalid requests are atomic no-ops. Removal respects quest/cannot-drop
  // flags.
  bool RecordDialogue(uint32_t actor,uint32_t info,const std::vector<uint32_t>& topics,bool playerConversation=true,uint32_t dailyInfo=0);
  bool CanSayDailyInfo(uint32_t actor,uint32_t info)const;
  bool SetDialogueVariable(uint64_t key,float value);
  uint32_t ActorVoice(uint32_t reference)const;
  bool RealizeActor(uint32_t reference);
  uint32_t ActorTemplate(uint32_t reference,uint32_t list)const;
  const fo3weapon::Definitions::Actor* ActorStatistics(uint32_t reference)const;
  const fo3pipdata::ActorDefinition* ActorCategory(uint32_t reference,uint16_t category)const;
  bool ActorVariable(uint32_t reference,uint32_t slot,float& value) const;
  bool SetActorVariable(uint32_t reference,uint32_t slot,float value);
  bool KillActor(uint32_t reference,uint32_t killer=0);
  bool IsActorKiller(uint32_t victim,uint32_t killer,float& result)const;
  bool ResurrectActor(uint32_t reference);
  bool SetActorCombatStyle(uint32_t reference,uint32_t style);
  bool SetPlayerTeammate(uint32_t reference,bool enabled);
  bool IsPlayerTeammate(uint32_t reference)const{return state_.playerTeammates.count(reference)!=0;}
  bool FollowsPlayerSneak(uint32_t reference)const{return IsSneaking()&&IsPlayerTeammate(reference);}
  bool SetActorGhost(uint32_t reference,bool ghost);
  bool ActorGhost(uint32_t reference)const{return state_.ghostActors.count(reference)!=0;}
  bool SetActorUnconscious(uint32_t reference,bool value);
  bool ActorUnconscious(uint32_t reference)const{return state_.unconsciousActors.count(reference)!=0||state_.pipboy.paralysis.count(reference)!=0;}
  bool ActorKnockedOut(uint32_t reference)const{return state_.actorKnockouts.count(reference)!=0;}
  void AdvanceActorRecovery(double seconds);
  bool SetActorAlert(uint32_t reference,bool alert);
  bool ScriptEquipActorItem(uint32_t reference,uint32_t form,bool locked);
  bool ScriptEquippedItem(uint32_t actor,uint32_t form,bool& equipped)const;
  int32_t ScriptItemCount(uint32_t reference,uint32_t form) const;
  bool ScriptActorDetectedPlayer(uint32_t reference) const {return scriptDetection_.count(reference)!=0;}
  void SetScriptActorDetectedPlayer(uint32_t reference,bool detected){
    if(detected)scriptDetection_.insert(reference);else scriptDetection_.erase(reference);
  }
  void ClearScriptActorDetection(){scriptDetection_.clear();}
  bool ScriptIdlePlaying(uint32_t actor) const;
  void SetScriptPlayingIdles(std::unordered_set<uint32_t> actors){
    if(actors!=scriptPlayingIdles_){scriptPlayingIdles_=std::move(actors);++scriptEffectRevision_;}
  }
  void SetScriptActorProcedures(std::unordered_map<uint32_t,uint8_t> procedures){
    if(procedures!=scriptActorProcedures_){scriptActorProcedures_=std::move(procedures);++scriptEffectRevision_;}
  }
  bool ScriptActorProcedure(uint32_t reference,float& value)const{
    const auto it=scriptActorProcedures_.find(reference);
    if(it==scriptActorProcedures_.end())return false;
    value=it->second;return true;
  }
  bool AnyScriptActorTalking()const{return !scriptTalking_.empty();}
  bool ScriptActorTalking(uint32_t reference)const{return scriptTalking_.count(reference)!=0;}
  void SetScriptActorTalking(uint32_t reference,bool talking){if(talking)scriptTalking_.insert(reference);else scriptTalking_.erase(reference);}

  bool ExecuteDialogueResult(const fo3pipdata::ResultScript& script,std::string& error,uint32_t speaker=0);
  // Evaluate against a private Player candidate sharing the immutable catalogue.
  // No live state/queues/callbacks change during preparation or previews.
  std::unique_ptr<ScriptTransactionPlan> PrepareDialogueTransaction(
      const fo3pipdata::ResultScript& begin,const fo3pipdata::ResultScript& end,std::string& error,uint32_t speaker=0,
      ScriptProgramCapture capture=ScriptProgramCapture::None) const;
  // Resolve the bodies from this Player's immutable canonical INFO catalogue.
  // Identity evidence only: this does not evaluate dialogue eligibility.
  std::unique_ptr<ScriptTransactionPlan> PrepareDialogueInfoTransaction(
      uint32_t topic,uint32_t info,DialogueScriptPhase phase,std::string& error,uint32_t speaker=0,
      ScriptProgramCapture capture=ScriptProgramCapture::None) const;
  std::unique_ptr<ScriptTransactionPlan> PrepareQuestStageTransaction(
      uint32_t quest,uint16_t stage,std::string& error,ScriptProgramCapture capture=ScriptProgramCapture::None) const;
  std::unique_ptr<ScriptTransactionPlan> PrepareReferenceEventTransaction(
      uint32_t reference,const char* event,uint32_t activator,std::string& error,
      ScriptProgramCapture capture=ScriptProgramCapture::None,uint32_t filterForm=0) const;
  bool IsActivationParent(uint32_t child,uint32_t parent) const;
  bool HasNativeActivation(uint32_t reference) const;
  std::unique_ptr<ScriptTransactionPlan> PrepareActivationTransaction(
      uint32_t reference,uint32_t activator,std::string& error,unsigned depth=0) const;
  bool PackageEventNeeded(uint32_t reference,uint32_t package,bool completed) const;
  std::unique_ptr<ScriptTransactionPlan> PreparePackageEventTransaction(
      uint32_t reference,uint32_t package,bool completed,std::string& error,
      ScriptProgramCapture capture=ScriptProgramCapture::None) const;
  bool CanCommitScriptTransaction(const ScriptTransactionPlan& plan) const noexcept;
  bool CanRollbackScriptTransaction(const ScriptTransactionPlan& plan) const noexcept;
  bool CanFinalizeScriptTransaction(const ScriptTransactionPlan& plan,bool committed) const noexcept;
  bool CommitScriptTransaction(ScriptTransactionPlan& plan) noexcept;
  bool RollbackScriptTransaction(ScriptTransactionPlan& plan) noexcept;

  // Event scripts dispatch through the same bounded transactional interpreter.
  // A rejected event does not roll back the preceding physical hit/activation.
  ScriptEventResult DispatchReferenceEvent(uint32_t reference,const char* event,
                                            uint32_t activator,std::string& error,uint32_t filterForm=0);
  bool HasReferenceEvent(uint32_t reference,const char* event) const;
  void PumpQuestGameMode(double realSeconds);
  void PumpReferenceGameMode(double realSeconds,const std::vector<uint32_t>& resident);
  // Native shared 4 Hz quest/reference scheduler. Only a reference-changing
  // prepared plan is handed to the resident-world coordinator. The caller
  // must own it until committed, rolled back or cancelled. Never run a second
  // evaluation to capture provenance.
  void AppendResidentGameModeReferences(std::vector<uint32_t>& refs)const;
  struct GameModeWork {unsigned quests=0,references=0,readOnly=0,transactions=0;};
  const GameModeWork& LastGameModeWork()const{return gameModeWork_;}
  bool PumpWorldAwareGameMode(double realSeconds,const std::vector<uint32_t>& resident,
      const std::function<bool(std::unique_ptr<ScriptTransactionPlan>)>& reserveWorld,bool menuMode=false);
  void SetScriptPlayerLocation(float x,float y,float z,uint32_t cell,uint32_t world,float triggerRadius=0,const std::array<float,3>* actorOrigin=nullptr);
  void SetScriptPlayerHeading(float sceneYaw);
  bool ScriptHeadingAngle(uint32_t reference,uint32_t target,float& degrees) const;
  bool ScriptDistance(float& distance) const;
  float ScriptPlayerHeight()const{return scriptPlayerActorOrigin_[2];}
  uint32_t ScriptActivator() const { return scriptActivator_; }
  uint32_t ScriptReference() const { return scriptReference_; }
  int ScriptButton() const;
  float DrawScriptRandomPercent()const;
  int32_t ItemCount(uint32_t form) const;
  bool ScriptRemoveItem(uint32_t form,int32_t count,uint32_t receiver=PlayerRef);
  bool ScriptAddItem(uint32_t receiver,uint32_t form,int32_t count,bool silent=false,float condition=1);
  bool ScriptRemoveAllItems(uint32_t source=PlayerRef,uint32_t destination=0,bool keepOwnership=false,bool silent=false);
  bool ScriptEquipItem(uint32_t form,bool equip,bool lock=false);
  bool IsQuestObject(uint32_t form) const;
  bool SetQuestObject(uint32_t form,bool quest);
  bool RewardKarma(float amount);
  bool RewardExperience(uint32_t amount);
  bool PreviewExperienceAward(uint32_t amount,uint32_t& earned) const;
  bool DebugReachNextLevel();
  bool DebugSetTime(int hour,int minute);
  bool DebugSetPerkPoints(int points);
  bool DebugSetPerkRank(uint32_t perk,int rank);
  bool CompleteAllObjectives(uint32_t quest);
  bool SetCellFullName(uint32_t cell,uint32_t message);
  std::string CellFullName(uint32_t cell) const;
  bool AddAchievement(uint32_t id);
  uint32_t ScriptReferenceCell(uint32_t reference) const;
  bool ScriptInSameCell(uint32_t reference,bool& result,std::string& error,uint32_t target=PlayerRef) const;
  bool ReevaluatePackage(uint32_t reference);
  // Returns false for an unknown/deleted reference or malformed/cyclic graph.
  bool ReferenceDisabled(uint32_t reference,bool& disabled,std::string& error) const;
  bool StageReferenceEnable(uint32_t reference,bool enabled,std::string& error);
  fo3world::ReferenceStateSnapshot CaptureReferenceState() const;
  // Pure planning: validate the entire ordered batch and precompute both sparse
  // projections without changing live state/revisions, save data or effect queues.
  std::unique_ptr<ReferenceEnablePlan> PrepareReferenceEnablePlan(
      const std::vector<ReferenceEnableChange>& changes,std::string& error) const;
  bool CanCommitReferenceEnablePlan(const ReferenceEnablePlan& plan) const noexcept;
  // Reference overlay only. The outer scene coordinator must preflight/exchange
  // every affected resource before calling this; source handlers stay unavailable.
  // Publication and immediate rollback allocate nothing. A newer Player mutation
  // rejects a stale plan. Rollback restores values but advances revisions to avoid
  // re-admitting work from an earlier publication. Destroying a plan finalizes it.
  bool CommitReferenceEnablePlan(ReferenceEnablePlan& plan) noexcept;
  bool RollbackReferenceEnablePlan(ReferenceEnablePlan& plan) noexcept;
  bool QueueScriptMessage(uint32_t form,float argument,bool hasArgument,uint32_t owner);
  uint64_t ScriptRuntimeGeneration() const {return scriptRuntimeGeneration_;}
  void SetScriptRuntimeClock(double now,double elapsed);
  void SetScriptAnimationRegistry(std::shared_ptr<const fo3script::AnimationRegistry> registry);
  const fo3script::AnimationRun* ScriptAnimation(uint32_t reference) const {
    const auto it=scriptAnimations_.find(reference);
    return it==scriptAnimations_.end()?nullptr:&it->second;
  }
  bool ScriptAnimationPlaying(uint32_t reference,bool& playing,const std::string& group={}) const;
  bool QueueScriptPlayGroup(uint32_t reference,const std::string& group,uint32_t flags);
  void FinishScriptAnimation(uint32_t reference,const std::string& group);
  bool QueueScriptAction(fo3script::Action action);
  bool QueueExplosion(uint32_t reference,uint32_t form,std::string* error=nullptr);
  // Health phase of a script-placed explosion on one observed target; the
  // caller owns enchantment delivery and the resulting script events.
  bool ApplyPlacedExplosionHealthHit(uint32_t source,uint32_t explosion,uint32_t target,
                                     bool lineOfSight,float& applied);
  const DestructionStage* ObjectDamageStage(uint32_t reference,bool requireModel=false) const;
  bool DamageDestructible(uint32_t reference,float amount);
  bool QueueWeaponHit(uint32_t reference,uint32_t attacker,uint32_t weapon);
  std::unique_ptr<ScriptTransactionPlan> PrepareWeaponHitTransaction(uint32_t reference,uint32_t attacker,uint32_t weapon,
      std::string& error,ScriptProgramCapture capture=ScriptProgramCapture::None) const;
  bool QueueScriptSpeech(uint32_t reference,uint32_t topic,uint32_t target,bool conversation=false,bool forceSubtitle=false,uint32_t package=0,bool noTargetLook=false);
  bool PollScriptAction(fo3script::Action& action);
  double ScriptSecondsPassed() const {return scriptElapsedSeconds_;}
  std::vector<std::pair<uint32_t,bool>> ScriptTriggerChanges() const;
  std::vector<std::pair<uint32_t,bool>> ScriptActorTriggerChanges(
      uint32_t actor,uint32_t cell,uint32_t world,const std::array<float,3>& position,float yaw=0)const;
  std::vector<uint32_t> ScriptOccupiedTriggers() const;
  void AcknowledgeScriptTrigger(uint32_t reference,bool inside,uint32_t actor=PlayerRef);
  bool QueueScriptSound(uint32_t form);
  bool PollScriptMessage(ScriptMessage& out);
  bool PollQuestNotice(QuestNotice& out);
  bool PollExperienceNotice(ExperienceNotice& out);
  bool PollScriptItemNotice(ScriptItemNotice& out);
  size_t PendingScriptMessageCount() const {return pendingScriptMessages_.size();}
  bool SubmitScriptMessageButton(uint32_t owner,int index);
  bool PollScriptSound(uint32_t& out);
  void SetInventoryScriptPublisher(std::function<bool(std::unique_ptr<ScriptTransactionPlan>)> publisher){
    inventoryScriptPublisher_=std::move(publisher);
  }
  void SetScriptEventDiagnostic(std::function<void(const std::string&)> diagnostic) {
    eventDiagnostic_=std::move(diagnostic);
  }
  std::unique_ptr<ScriptTransactionPlan> PrepareActorActivation(uint32_t reference,uint32_t activator,
      bool& requestsTalk,std::string& error) const;
  bool PreviewDialogueResult(const fo3pipdata::ResultScript&,std::string&,uint32_t speaker=0) const;
  bool PreviewDialogueResults(const fo3pipdata::ResultScript&,const fo3pipdata::ResultScript&,std::string&,uint32_t speaker=0) const;
  bool ExecuteQuestStage(uint32_t,uint16_t,std::string&);
  bool StopQuest(uint32_t);
  bool SetGlobalValue(uint32_t,float);
  bool GrantPerk(uint32_t id, uint8_t rank);
  bool StartQuest(uint32_t id);
  bool SetQuestStage(uint32_t id,uint16_t stage);
  bool SetObjective(uint32_t id,uint32_t index,bool displayed,fo3pipdata::Completion status);
  bool FinishQuest(uint32_t id,fo3pipdata::Completion status);
  bool SelectQuest(uint32_t id);
  bool Discover(uint32_t id); // Legacy programmatic knowledge, no exploration reward.
  bool ExploreLocation(uint32_t id);
  size_t TrackLocations(uint32_t world,float x,float y,float z);
  bool RevealMapMarker(uint32_t id,bool travel);
  bool MapMarkerEnabled(uint32_t id) const;
  bool PollLocationNotice(uint32_t& id);
  bool TrackExteriorLocation(fo3pipdata::Location location);
  size_t DebugUnlockLocations();
  bool SetFastTravelEnabled(bool enabled);
  bool CanFastTravel(uint32_t marker,uint32_t cell,uint32_t world,std::string& reason) const;
  bool SetWaypoint(uint32_t world,float x,float y);
  bool TuneRadio(uint32_t reference);
  struct AidEffect {
    uint32_t index=0;
    float magnitude=0,seconds=0;
  };
  bool AidEffects(uint32_t form,std::vector<AidEffect>& effects,std::string* reason=nullptr) const;
  float AidModifier(uint32_t actorValue) const { return AidModifier(state_,actorValue); }
  float EffectiveSpecial(unsigned index) const { return EffectiveSpecial(state_,index); }
  float EffectiveSkill(unsigned index) const;
  float AidEntryPoint(uint8_t entryPoint,float value) const;
  uint32_t RadiationSickness() const;
  bool WithdrawalActive(uint32_t spell) const;
  bool SetAddiction(uint32_t spell,bool enabled);
  bool DispelIngestible(uint32_t source);
  void AdvanceAid(double seconds);
  bool BeginPlacedEnchantment(uint32_t enchantment,uint32_t target,std::string& error);
  bool AdvancePlacedEffects(double seconds,std::string& error);
  bool CanUse(uint64_t stack,std::string* reason=nullptr) const;
  bool Use(uint64_t stack,std::string* reason=nullptr,int limb=-1);
  float ArmourBonus(const Item&,uint32_t av)const;
  float LegSpeed()const;
  float ArmSpread()const;
  void DamageLimb(unsigned region,float hpLost,float weaponMult);
  bool RestInBed(unsigned hours);
  bool ReadPipNote(uint32_t id);
  void LearnStations(const std::vector<uint32_t>& stations);
  bool BindHotkey(unsigned slot,uint32_t form);
  bool TogglePipLight();
  float RepairResult(uint64_t target,uint64_t donor)const;
  bool CombineGear(uint64_t target,uint64_t donor);
  bool DropPipItem(uint64_t stack,int count,const fo3weapon::WorldPose& pose);
  bool Add(uint32_t formId, int32_t count, float condition = 1);
  bool Remove(uint64_t stackId, int32_t count);
  bool Equip(uint64_t stackId,bool scripted=false);
  bool Unequip(uint64_t stackId);
  const Stack *Weapon(uint64_t id) const;
  const Stack *EquippedGrenade() const;
  bool ThrowEquippedGrenade(uint64_t id);
  const Stack *EquippedWeapon() const;
  int32_t AmmoReserve(uint32_t ammo) const;
  bool PickupWeapon(uint32_t reference);
  bool DropWeapon(uint64_t id, const fo3weapon::WorldPose &pose);
  bool PickupWorldWeapon(uint64_t id);
  bool UpdateWorldWeapon(uint64_t id, const fo3weapon::WorldPose &pose);
  bool FireWeapon(uint64_t id);
  bool FireVatsRound(uint64_t id,float actionPoints);
  bool CanReloadWeapon(uint64_t id) const;
  bool ReloadWeapon(uint64_t id);
  bool EjectMagazine(uint64_t id);
  bool LoadMagazine(uint64_t id);
  bool LoadWeaponCarton(uint64_t instance);
  bool InsertWeaponAmmo(uint64_t instance,bool individual);
  bool ChamberWeapon(uint64_t id);
  // Explicit development bootstrap; runtime enables only when presentation is ready.
  bool BootstrapDevelopmentWeapon();
  float WeaponDamage(uint64_t instance) const;
  float WeaponDamage(const Stack& instance) const;
  float ActorHealth(uint32_t reference) const;
  bool ActorDeathState(uint32_t reference,bool& dead) const;
  bool ResetActorHealth(uint32_t reference);
  bool SetFactionRelation(uint32_t from,uint32_t to,bool ally,bool firstFlag=false,bool secondFlag=false);
  const std::unordered_map<uint32_t,int8_t>* ActorFactions(uint32_t reference) const;
  int ActorFactionRank(uint32_t reference,uint32_t faction) const;
  bool SetActorFactionRank(uint32_t reference,uint32_t faction,int rank,bool remove=false);
  bool SetEssential(uint32_t actorBase,bool essential);
  bool SetQuestScriptDelay(uint32_t quest,float delay);
  float QuestScriptDelay(uint32_t quest) const;
  bool ActorAIValue(uint32_t reference,uint32_t valueId,float& value) const;
  bool SetActorAIValue(uint32_t reference,uint32_t valueId,float value);
  bool WeaponHit(uint64_t instance,uint32_t target,float fraction=1);
  bool ApplyWeaponHit(uint32_t base,uint32_t target,float damage);
  bool ApplyAttack(uint32_t attacker,uint32_t weapon,uint32_t target,float damage,
                   const fo3weapon::BodyPart* part=nullptr,bool provoke=true,bool targetInCombat=false);
  const std::vector<fo3weapon::BodyPart>* ActorBodyParts(uint32_t reference) const;
  float ActorLimbCondition(uint32_t reference,uint8_t part) const;
  bool Essential(uint32_t reference) const;
  bool PrepareActorInventory(uint32_t reference);
  bool EquipActorWeapon(uint32_t reference,uint64_t instance);
  bool FireActorWeapon(uint32_t reference,uint64_t instance);
  bool ReloadActorWeapon(uint32_t reference,uint64_t instance);
  const Stack* ActorWeapon(uint32_t reference) const;
  float ActorWeaponDamage(uint32_t reference) const;
  float ActorUnarmedDamage(uint32_t reference) const;
  float DamageResistance(uint32_t reference) const;
  bool UpdateActor(uint32_t reference,const ActorState& state);
  bool AcceptRagdollPush(uint32_t reference,const CorpsePose& pose);
  bool SetCorpsePose(uint32_t reference,const CorpsePose& pose);
  bool MoveActorTo(uint32_t reference,uint32_t destination,const std::array<float,3>& offset);
  uint64_t ScriptActorMoveEpoch(uint32_t reference) const {const auto i=scriptActorMoves_.find(reference);return i==scriptActorMoves_.end()?0:i->second;}
  bool SetActorHostile(uint32_t reference,uint32_t target);
  bool StopActorCombat(uint32_t reference,bool targetingActor=false);
  bool DoorInteractionCrime(uint32_t reference) const;
  bool ScriptReferenceLocation(uint32_t reference,fo3pipdata::Location& location,float* height=nullptr) const;
  bool ScriptPackage(uint32_t reference,uint32_t package,bool add);
  bool ChangeScriptOwnership(uint32_t target,uint32_t owner,bool cell);
  bool ScriptIsOwner(uint32_t reference,uint32_t owner,float& result) const;
  OwnershipResult ResolveOwnership(uint32_t reference, const OwnershipData* item=nullptr) const;
  OwnershipResult ContainerStackOwnership(uint32_t reference,uint64_t stack) const;
  void BeginContainerInteraction(uint32_t reference);
  void EndContainerInteraction();
  bool PollTheftEvent(TheftEvent& out);
  bool PollKarmaEvent(KarmaEvent& out);
  bool CanPickup(uint32_t reference) const;
  bool CanActivatePlacedItem(uint32_t reference) const;
  bool Pickup(uint32_t reference);
  bool PlacedFoodOrDrink(uint32_t reference) const;
  bool ConsumeHeldFood(uint32_t reference);
  LockInfo GetLock(uint32_t reference) const;
  int LockRequirement(uint32_t reference) const;
  PickAccess CanPickLock(uint32_t reference) const;
  int ForceLockChance(uint32_t reference) const;
  bool UnlockByKey(uint32_t reference);
  bool CompleteLockpick(uint32_t reference,bool forced=false);
  int TerminalRequirement(uint32_t reference) const;
  bool CanHackTerminal(uint32_t reference) const;
  bool TerminalPassword(uint32_t reference) const;
  bool CompleteTerminalHack(uint32_t reference);
  bool FailTerminalHack(uint32_t reference);
  bool OpenTerminalPassword(uint32_t reference);
  std::unique_ptr<ScriptTransactionPlan> PrepareTerminalTransaction(
      uint32_t reference,uint32_t menu,size_t entry,std::string& error,
      ScriptProgramCapture capture=ScriptProgramCapture::None) const;
  bool ForceLock(uint32_t reference,uint32_t roll);
  bool BreakBobbyPin(uint32_t reference);
  bool ScriptLock(uint32_t reference,int level);
  bool ScriptUnlock(uint32_t reference);
  bool ScriptDoorState(uint32_t reference,bool open);
  int ScriptOpenState(uint32_t reference) const;
  bool QueueTerminalBack(uint32_t reference);
  bool PollTerminalBack(uint32_t& reference);
  float LockSetting(const std::string& key,float fallback) const;
  bool CanOpenDoor(uint32_t reference) const;
  bool CanActorOpenDoor(uint32_t actor,uint32_t reference) const;
  bool CanScriptActivateDoor(uint32_t reference,uint32_t actor=PlayerRef) const;
  bool CanScriptActivateContainer(uint32_t reference) const;
  bool OpenScriptContainer(uint32_t reference);
  bool QueueScriptDefaultActivate(uint32_t reference,uint32_t activator);
  bool CanLootContainer(uint32_t reference) const;
  bool PrepareContainer(uint32_t reference);
  uint32_t MerchantContainer(uint32_t actor) const;
  bool SetMerchantContainer(uint32_t actor,uint32_t chest);
  bool MerchantAvailable(uint32_t actor) const;
  bool OpenBarter(uint32_t actor,int discount,BarterSession& out);
  bool BarterItemAllowed(uint32_t actor,const Stack& item) const;
  bool BarterPrice(const Stack& item,bool buying,int discount,float& out) const;
  bool BarterBalance(const BarterSession&,int64_t& net,std::string& error) const;
  bool ConfirmBarter(BarterSession&,std::string& error);
  bool QueueRepair(uint32_t actor);
  bool PollRepair(uint32_t& actor);
  bool OpenRepair(uint32_t actor,RepairSession& out) const;
  // A zero stack selects the displayed Repair All quote.
  bool ConfirmRepair(const RepairSession& quote,uint64_t stack,std::string& error);
  bool QueueBarter(uint32_t actor,int discount);
  bool ModActorDisposition(uint32_t actor,int32_t amount);
  bool PollBarter(BarterRequest& out);
  const std::vector<Stack> *ContainerContents(uint32_t reference) const;
  bool CanTakeContainerStack(uint32_t reference, uint64_t stack) const;
  bool CanStoreContainerStack(uint32_t reference,const Stack& stack) const;
  bool TakeAllContainerItems(uint32_t reference);
  bool TransferContainerItems(uint32_t reference,bool depositing,const std::vector<uint64_t>& stacks,int32_t count);
  bool TakeContainerStack(uint32_t reference, uint64_t stack);
  bool IsCollected(uint32_t reference) const {
    return state_.collected.count(reference) != 0;
  }
  bool DamageHealth(float amount);
  bool RestoreHealth(float amount);
  bool SpendActionPoints(float amount);
  bool RestoreActionPoints(float amount);
  // Versioned Quest state, NOT a Bethesda .fos. Restore never partially changes
  // state.
  bool Save(const std::string &path, std::string &error) const;
  bool Restore(const std::string &path, std::string &error);

private:
  uint32_t OwnershipBase(uint32_t form) const;
  OwnershipData DirectOwnership(uint32_t form) const;
  bool TransferWeaponAmmo(uint64_t instance,const fo3weapon::Definition&,int32_t capacity,bool ready);
  friend bool LoadCatalog(const std::string&,Catalog&,std::string&,const TriggerModelLoader&);
  friend struct Session;
  explicit Player(std::shared_ptr<const Catalog> catalog);
  struct ScriptCandidateTag {};
  std::function<bool(std::unique_ptr<ScriptTransactionPlan>)> inventoryScriptPublisher_;
  bool inventoryEventCandidate_=false;
  unsigned inventoryEventDepth_=0;
  bool DispatchEquipmentEvent(uint64_t stack,uint32_t form,const char* event);
  bool RunEquipmentEvent(uint64_t stack,uint32_t script,const char* event,std::string& error);
  bool MakeScriptMessage(uint32_t form,float argument,bool hasArgument,uint32_t owner,ScriptMessage& out)const;
  Player(const Player& source,ScriptCandidateTag);
  std::unique_ptr<ScriptTransactionPlan> PrepareScriptTransaction(
      const std::function<bool(Player&,std::string&)>& execute,std::string& error,bool capturePrograms=false) const;
  void SwapScriptPayload(Player& other) noexcept;
  bool ScriptPlanContextMatches(const ScriptTransactionPlan& plan) const noexcept;
  bool RunSourceEventDirect(uint32_t scriptId,const char* event,uint32_t owner,
                            uint32_t activator,std::string& error,uint32_t filterForm=0,bool* requestsTalk=nullptr,uint32_t inventoryBase=0,uint64_t inventoryStack=0,bool gatesOnly=false);
  bool CanOpenDoorImpl(uint32_t actor,uint32_t reference,bool sourceDelegated) const;
  bool ReferenceDisabledWith(const std::unordered_map<uint32_t,bool>& roots,
                            uint32_t reference,bool& disabled,std::string& error) const;
  bool StageReferenceEnableIn(std::unordered_map<uint32_t,bool>& roots,
                             uint32_t reference,bool enabled,bool& changed,std::string& error) const;
  fo3world::ReferenceStateSnapshot CaptureReferenceStateWith(
      const std::unordered_map<uint32_t,bool>& roots,uint64_t revision) const;
  std::shared_ptr<const uint8_t> referencePlanIdentity_=std::make_shared<const uint8_t>(0);
  void CommitTheft(uint32_t reference,uint32_t item,int32_t count,uint32_t container,const OwnershipResult& ownership);
  bool StartPlacedEffectsDirect(uint32_t enchantment,uint32_t target,std::string& reason);
  bool ApplyPlacedHealthAtDistance(const PlacedBlastHit& hit,float& applied);
  bool ResolvePlacedBlastHit(const PlacedBlastHit& hit,std::string& error,bool deliverDeath);
  bool RunSourceEvent(uint32_t scriptId,const char* event,uint32_t owner,
                      uint32_t activator,std::string& error,uint32_t filterForm=0);
  void LogScriptEventError(uint32_t scriptId,const char* event,const std::string& error);
  bool PrepareInventory(uint32_t reference,bool actor);
  bool ExpandLoot(const std::vector<LootEntry>& entries,uint32_t seed,
                  std::vector<Stack>& contents,uint64_t& nextId) const;
  bool AddScriptItem(uint32_t form,int32_t count,bool silent=false,float condition=1);
  void TouchMerchantCells(uint32_t cell);
  bool ValidMerchantLink(uint32_t actor,uint32_t chest) const;
  bool RestockMerchant(uint32_t chest);
  bool MigrateWeaponInstances(State &state) const;
  bool ValidateAidState(const State& state) const;
  void PerkDeathLoot(uint32_t reference);
  bool PerkReward(State& next,uint32_t id,int choice)const;
  float PerkModifier(const State&,uint32_t av,bool permanentOnly=false) const;
  float AidModifier(const State&,uint32_t actorValue) const;
  bool CanPickupPlacedItem(uint32_t reference,bool scripted) const;
  bool PickupPlacedItem(uint32_t reference,bool scripted);
  bool ModifyActorValue(uint32_t reference,uint32_t value,int delta);
  std::array<uint8_t,14> SkillsForSpecial(const std::array<uint8_t,7>& special) const;
  float EffectiveSpecial(const State&,unsigned index) const;
  uint32_t RadiationSickness(float rads) const;
  bool WithdrawalActive(const State&,uint32_t spell) const;
  void ClampAidResources();
  bool RunScript(const fo3pipdata::ResultScript&,uint32_t owner,unsigned depth,unsigned& budget,std::string&,uint32_t scriptId=0,ScriptProgramOrigin origin={},bool* requestsTalk=nullptr,bool gatesOnly=false);
  bool SourceEventCompileReady(uint32_t,const char*,uint32_t,uint32_t,std::string&) const;
  bool RunQuestStage(uint32_t,uint16_t,unsigned depth,unsigned& budget,std::string&);
  bool EnsureQuestInstance(uint32_t);
  std::shared_ptr<const Catalog> catalog_;
  mutable State state_;
  uint64_t scriptRandomInitial_=1;
  mutable uint64_t revision_ = 0;
  uint32_t furnitureRef_=0;uint8_t furnitureMarker_=0,sittingState_=0; // Transient physical furniture use.
  bool sneaking_=false; // Tracking/input state; recomputed rather than serialized.
  uint64_t actorPoseRevisions_ = 0;
  std::unordered_map<uint32_t,uint64_t> scriptActorMoves_; // Native pose invalidation, not save authority.
  double questScriptAccumulator_=0,referenceScriptAccumulator_=0;
  GameModeWork gameModeWork_{};
  double questScriptClock_=0;
  std::unordered_map<uint32_t,double> questScriptLastTicks_;
  // Q230: authored GameMode script ownership is immutable for a Player's ESM
  // catalog. Cache IDs only; execution eligibility is still sampled live.
  mutable bool q230GameModeQuestIndexReady_=false;
  mutable std::vector<uint32_t> q230GameModeQuestIds_;
  uint32_t scriptActivator_=0,scriptReference_=0,scriptPlayerCell_=0,scriptPlayerWorld_=0;
  std::array<float,3> scriptPlayerPosition_{},scriptPlayerActorOrigin_{};
  float scriptPlayerTriggerRadius_=0;
  bool scriptPlayerPositionKnown_=false;
  float scriptPlayerHeading_=0;
  bool scriptPlayerHeadingKnown_=false;
  uint64_t scriptEffectRevision_=0;
  std::unordered_map<uint32_t,std::array<uint32_t,3>> scriptFurniture_;
  uint64_t scriptFurnitureRevision_=0;
  std::vector<ScriptExecution>* scriptTrace_=nullptr; // Private preparation only; never published/swapped.
  uint32_t scriptTraceParent_=ScriptExecution::NoParent;
  unsigned scriptActivationDepth_=0;
  size_t scriptTraceBytes_=0;
  mutable std::shared_ptr<fo3script::CompileCache> scriptCompileCache_;
  std::unordered_map<uint32_t,int> scriptButtons_;
  std::unordered_map<uint32_t,uint8_t> scriptActorProcedures_;
  std::unordered_set<uint32_t> scriptDetection_, scriptTalking_, scriptPlayingIdles_;
  std::vector<fo3script::Action> pendingScriptActions_;
  std::shared_ptr<const fo3script::AnimationRegistry> scriptAnimationDefinitions_;
  std::unordered_map<uint32_t,fo3script::AnimationRun> scriptAnimations_;
  std::unordered_set<uint32_t> scriptInsideTriggers_;
  std::unordered_map<uint32_t,std::unordered_set<uint32_t>> scriptActorInsideTriggers_;
  std::unordered_map<uint32_t,std::vector<double>> friendlyPlayerHits_;
  double scriptRuntimeSeconds_=0,scriptElapsedSeconds_=0;
  uint64_t scriptRuntimeGeneration_=0;
  std::vector<ScriptMessage> pendingScriptMessages_;
  std::vector<ScriptMessage> scriptPrompts_; // Button prompts remain owned until an answer commits.
  std::vector<QuestNotice> pendingQuestNotices_;
  std::vector<ExperienceNotice> pendingExperienceNotices_;
  std::vector<uint32_t> pendingLocationNotices_;
  std::vector<ScriptItemNotice> pendingScriptItems_;
  std::vector<uint32_t> pendingScriptSounds_,pendingTerminalBack_;
  std::vector<BarterRequest> pendingBarters_;
  std::vector<uint32_t> pendingRepairs_;
  std::vector<KarmaEvent> pendingKarmaEvents_;
  std::vector<TheftEvent> pendingTheftEvents_;
  uint32_t scriptOpenedContainer_=0; // transient delegation, cleared on leave/load
  uint32_t containerInteraction_=0;
  bool containerKarmaCommitted_=false;
  std::function<void(const std::string&)> eventDiagnostic_;
  std::unordered_set<std::string> reportedScriptEvents_;
};

// Candidate state is read-only; queued effects become visible only on commit.
// All preparation/publication belongs to the render thread. Workers receive
// owned reference snapshots, not the candidate Player or this mutable plan.
class ScriptTransactionPlan {
public:
  ScriptTransactionPlan(const ScriptTransactionPlan&)=delete;
  ScriptTransactionPlan& operator=(const ScriptTransactionPlan&)=delete;
  // Valid only while prepared; applied plans instead hold the displaced payload.
  const Player* CandidatePlayer() const {return phase_==Phase::Prepared?candidate_.get():nullptr;}
  const State* CandidateState() const {return phase_==Phase::Prepared?&candidate_->Snapshot():nullptr;}
  bool HasReferenceChanges() const {return references_&&references_->HasChanges();}
  std::shared_ptr<const fo3world::ReferenceStateSnapshot> CandidateReferences() const {
    return references_?references_->CandidateSnapshot():nullptr;
  }
  std::shared_ptr<const fo3world::ReferenceStateSnapshot> RollbackReferences() const {
    return references_?references_->RollbackSnapshot():nullptr;
  }
  const std::vector<uint32_t>& AffectedReferences() const {
    return references_?references_->AffectedReferences():emptyAffected_;
  }
  const std::vector<ScriptExecution>& ExecutedScripts() const noexcept {return executions_;}
  bool HasProgramProvenance() const noexcept {return programsCaptured_;}
private:
  friend class Player;
  ScriptTransactionPlan()=default;
  enum class Phase : uint8_t {Prepared,Applied,RolledBack};
  Phase phase_=Phase::Prepared;
  const Player* owner_=nullptr;
  std::shared_ptr<const uint8_t> ownerIdentity_;
  uint64_t expectedRevision_=0,expectedEffects_=0;
  std::unique_ptr<Player> candidate_;
  std::unique_ptr<ReferenceEnablePlan> references_;
  std::vector<uint32_t> emptyAffected_;
  std::vector<ScriptExecution> executions_;
  bool programsCaptured_=false;
};

// Native integration owns one session for the application, across CELL/GL
// lifetimes. Access and mutations belong to the render thread; initial loading
// belongs to its worker.
struct Session {
  explicit Session(Catalog catalog) : player(std::move(catalog)) {}
  explicit Session(std::shared_ptr<const Catalog> catalog) : player(std::move(catalog)) {}
  Player player;
  std::string savePath;
  bool saveBlocked = false;
  uint64_t savedRevision = UINT64_MAX;
  bool Flush(std::string &error);
};
} // namespace fo3player

// Null until the first scene publishes. No mutable global state exposed to
// workers.
fo3player::Session *GetFo3PlayerSession();
