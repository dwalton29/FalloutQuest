#include <cassert>
#include "world/interaction/fo3-transfer-menu.h"
#include "world/interaction/fo3-shoulder-zone.h"
#include "ui/interaction/fo3-item-notifications.h"
#include "player/fo3-player-state.h"
#include "npc/fo3-npc-state.h"
#include "dialogue/fo3-dialogue-panel.h"
// Reproduce the Android platform far macro that caused the native build
// failure.
#define far
#include "world/interaction/fo3-interaction-ray.h"
#undef far
#include "world/interaction/fo3-interaction.h"
#include "world/interaction/fo3-loot-cursor.h"
#include "world/fo3-resident-interaction.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <unistd.h>
namespace fo3audio {
int pickups = 0, opens = 0, closes = 0, scrolls = 0,karmaSounds=0;
void SoundEvent(uint32_t) {}
void NamedSound(const std::string& name) {if(name=="UIKarmaDown"||name=="UIKarmaUp")++karmaSounds;}
void Pickup(uint32_t) { ++pickups; }
void Open(uint32_t) { ++opens; }
void Close(uint32_t) { ++closes; }
void Scroll() { ++scrolls; }
} // namespace fo3audio
#include "world/interaction/fo3-door-activation.h"
using fo3player::Reference;
constexpr float FO3_UNITS_PER_METRE=70;
bool Q2016InvertAffine(const float* matrix,float* out) {
  // The synthetic scene uses identity placements.
  std::copy_n(matrix,16,out);
  return true;
}
struct Vec3 {
  float x, y, z;
};
struct GpuObject {
  bool nonvisualResident=false,scriptVisible=true,scriptAnimated=false;
  float q2400DoorTransform[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
  std::shared_ptr<const std::vector<fo3interaction::Point>> interactionTriangles;
  std::shared_ptr<const fo3doorpick::Bounds> doorActivation;
  float q2016PlacementMatrix[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
  bool q220LooseObject = true;
  bool q2400SwingDoor = false;
  std::string baseRecordType;
  uint32_t refFormId = 10, baseFormId = 100;
  float minX = -.1f, maxX = .1f, minY = -.1f, maxY = .1f, minZ = -1.1f,
        maxZ = -.9f;
  float q220DynamicTransform[16]{1, 0, 0, 0, 0, 1, 0, 0,
                                 0, 0, 1, 0, 0, 0, 0, 1};
};
bool gSceneReady = true, loading = false, occluded = false, doorPresent = false;
bool doorLocalSwing = false, doorOpen = false, doorPromptAvailable = true;
int promptQueries=0;
std::unique_ptr<fo3player::Session> gPlayerSession;
std::vector<GpuObject> gObjects;
struct Grab {
  uint32_t refFormId = 0;
};
Grab gQ220Grab[2];
std::unordered_map<uint32_t, int> gQ223DynamicBodies;
void RetireFo3LooseBody(uint32_t reference){gQ223DynamicBodies.erase(reference);}
std::unordered_set<uint32_t> removedCollision;
int flushes = 0, doorActivations = 0;
bool IsFo3LoadingVisible() { return loading; }
Vec3 Q220TransformPoint(const float *m, Vec3 p) {
  return {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12],
          m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13],
          m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]};
}
bool QueryDoorInternalQ1700(float, float, float, float, float, float,
                            Fo3DoorAimQ1700 *out) {
  *out = {};
  if (!doorPresent)
    return false;
  out->valid = true;
  out->sourceDoorRef = 20;
  out->localSwing = doorLocalSwing;
  out->open = doorOpen;
  out->distance = 2;
  return true;
}
bool ActivateDoorInternalQ1700(float, float, float, float, float, float) {
  ++doorActivations;
  return true;
}
bool HasFo3InteractionOccluder(float, float, float, float, float, float, float,
                               uint32_t) {
  return occluded;
}
uint32_t GetFo3DoorDestinationCellQ1840(uint32_t){return 0;}
bool GetFo3NamedDoorPromptQ1840(uint32_t,const std::string&,char*,size_t){return false;}
bool GetFo3DoorPromptQ1840(uint32_t, char *p, size_t n) {
  ++promptQueries;
  if (!doorPromptAvailable) return false;
  std::snprintf(p, n, "Open Door");
  return true;
}
void SetFo3CollectedCollisionRefs(const std::unordered_set<uint32_t> &r) {
  removedCollision = r;
}
void RefreshFo3RemovedCollisionRefs(){SetFo3CollectedCollisionRefs(gPlayerSession->player.Snapshot().collected);}
void FlushFo3PlayerState() { ++flushes; }
#define Q6H_LOGI(...) ((void)0)
#define Q6H_LOGW(...) ((void)0)
bool dialogueFocus=false,pipFocus=false;uint32_t talked=0;
bool Fo3DialogueFocus(){return dialogueFocus;}
bool dialogueResultOwner=false;
bool Fo3DialogueResultOwnsAdmission(){return dialogueResultOwner;}
bool Fo3PipboyFocus(){return pipFocus;}
struct ActorTarget {
  struct {uint32_t refFormId=0;std::string fullName;} source;
  std::array<float,3> lo{},hi{};
  bool eligible=true;
};
std::vector<ActorTarget> gQ230NpcActors;
bool Q230LiveBounds(const ActorTarget& actor,std::array<float,3>& lo,std::array<float,3>& hi){lo=actor.lo;hi=actor.hi;return true;}
bool DialogueCanStart(ActorTarget& actor){return actor.eligible;}
bool StartFo3Dialogue(uint32_t actor){talked=actor;dialogueFocus=true;return true;}
bool lockpickFocus=false,lockpickLatch=false;
bool Fo3TerminalFocus(){return false;}
bool Fo3TerminalInputBlocked(){return false;}
bool BeginFo3Terminal(uint32_t){return false;}
bool Fo3LockpickFocus(){return lockpickFocus;}
bool Fo3LockpickInputBlocked(){return lockpickFocus||lockpickLatch;}
bool barterFocus=false;
bool Fo3BarterFocus(){return barterFocus;}
bool BeginFo3Lockpick(uint32_t){return false;}
bool exchangeRecoveryFailed=false;
bool frameReserved=false,forcePendingActivation=false;
bool Fo3ResidentFrameBlocked(){return frameReserved||exchangeRecoveryFailed;}
// The interaction host harness does not instantiate Android's GL/EGL resident
// owner. Preserve the legacy synchronous event behaviour for non-world tests;
// native Pending/Ready/Execute is source-guarded separately.
fo3player::ScriptEventResult DispatchFo3ScriptedActivation(
        uint32_t ref,uint32_t activator,std::string& error) {
    if(!gPlayerSession){error="Player unavailable";return fo3player::ScriptEventResult::Unsupported;}
    // The real native bridge reserves an asynchronous scene owner. The host
    // harness can model Pending without claiming an immediate script commit.
    if(forcePendingActivation)return fo3player::ScriptEventResult::Pending;
    auto& player=gPlayerSession->player;
    if(!player.HasReferenceEvent(ref,"OnActivate")&&!player.HasNativeActivation(ref))return fo3player::ScriptEventResult::NoHandler;
    auto plan=player.PrepareActivationTransaction(ref,activator,error);
    return plan&&player.CommitScriptTransaction(*plan)?fo3player::ScriptEventResult::Executed:fo3player::ScriptEventResult::Unsupported;
}
static uint32_t testSeat=0,testSeated=0;static bool seatAllowed=true,seatBlocked=false;static int seatRequests=0;
bool Fo3PlayerSeatBlocked(){return seatBlocked;}
uint32_t Fo3PlayerSeatReference(){return testSeated;}
bool HasFo3PlayerSeat(uint32_t ref){return ref&&ref==testSeat;}
bool CanFo3PlayerSit(uint32_t ref){return HasFo3PlayerSeat(ref)&&seatAllowed;}
bool BeginFo3PlayerSit(uint32_t ref){if(!CanFo3PlayerSit(ref))return false;++seatRequests;return true;}
#ifndef FQ_PLAYTEST
#define FQ_PLAYTEST 1
#endif
#include "world/interaction/fo3-interaction-runtime.inc"
struct {bool active=false;} gSceneLoad;
uint32_t gExteriorWorldspaceQ1890=0;
std::unordered_map<uint32_t,int> gQ2400InteriorDoors;
std::unordered_set<uint32_t> gFo3RetainedSwitches;
std::array<fo3shoulder::Gesture,2> gShoulderGesture;
namespace weaponruntime {bool held=false,support=false,magazine=false,charging=false;}
fo3transfer::Menu gTransfer;
#include "world/fo3-resident-interaction-runtime.inc"
void Check(bool ok, const char *why) {
  if (!ok)
    throw std::runtime_error(why);
}
int main() {
  // A diagonal crosses a linear number of cells, including both corner
  // neighbours. Check the same coverage backwards and on grid boundaries.
  for(float sign:{-1.f,1.f}){
    int count=0;bool crossed[41][41]{};
    const float from=sign>0?-30:30,to=-from;
    assert(!fo3interaction::SightCells(from,from,to,to,1.5f,[&](int x,int z){
      ++count;crossed[x+20][z+20]=true;return false;
    }));
    assert(count<130);
    for(int i=0;i<40;++i)assert(crossed[i][i]&&crossed[i+1][i]&&crossed[i][i+1]);
  }
  assert(fo3interaction::SightCells(-1.5f,0,-1.5f,-15,1.5f,[](int x,int z){return x==-1&&z==-5;}));

  try {
    fo3player::Catalog c;
    fo3player::Item item;
    item.formId = 100;
    item.name = "Authored Item";
    item.maxCondition = 100;
    item.weight = 2;
    c.items[100] = item;
    Reference ref;
    ref.base = 100;
    ref.count = 3;
    ref.condition = .4f;
    c.references[10] = ref;
    ref = {};
    ref.base = 200;
    c.references[20] = ref;
    gPlayerSession = std::make_unique<fo3player::Session>(c);
    gObjects.push_back({});
    fo3notify::Notifications().Clear();
    fo3shoulder::MouthHold mouth;
    Check(!mouth.Update(true,0) && !mouth.Update(true,.10) && !mouth.Update(false,.11),
          "passing the mouth does not consume food");
    for (double now : {1., 1.1, 1.2, 1.3})
        Check(!mouth.Update(true,now), "mouth hold waits for continuous contact");
    Check(mouth.Update(true,1.36) && !mouth.Update(true,1.4), "one consumption per hold");
    Check(!mouth.Update(true,2.), "tracking interruption restarts the hold");
    // The physical gesture calls the very same runtime transaction as A.
    fo3shoulder::Zone zone;zone.ready=true;zone.shoulder={.2f,1.4f,0};
    fo3shoulder::Gesture gesture;
    const fo3shoulder::Point inside{.2f,1.4f,.09f},outside{.2f,1.4f,-.4f};
    auto step=[&](int hand,bool tracked,fo3shoulder::Point p,float grip,double now) {
        bool intent=gesture.Update(hand,10,tracked,!gPlayerSession->saveBlocked &&
            gPlayerSession->player.CanPickup(10),grip,zone,p,now);
        return intent && CollectFo3WorldReference(10);
    };
    Check(!gesture.Update(0,10,true,true,1,zone,inside,1) && gesture.Update(0,10,false,true,0,zone,inside,1.2),"left shoulder release survives brief tracking loss");
    Check(!step(1,true,outside,1,3) && !step(1,true,outside,0,4),"outside release preserves drop path");
    Check(!step(1,true,inside,1,5) && !step(1,true,outside,1,5.1) && !step(1,true,inside,0,5.2),"leave before release cancels intent");
    gesture.Reset();
    Check(!step(1,true,inside,0,6) && !gesture.armed,
          "entering shoulder volume with released grip cannot arm");
    gesture.Reset();step(1,true,inside,1,7);
    Check(!step(1,false,inside,0,7.4) && !step(1,true,inside,0,7.5),"tracking loss disarms before reacquisition");
    gesture.Reset();gPlayerSession->saveBlocked=true;
    Check(!step(1,true,inside,1,8) && !step(1,true,inside,0,9),"blocked save prevents physical stow");
    gPlayerSession->saveBlocked=false;
    gQ220Grab[1].refFormId=10;gQ223DynamicBodies[10]=1;
    gesture.Reset();step(1,true,inside,1,10);step(1,true,inside,1,10.1);
    Check(step(1,true,inside,0,10.2),"armed right release collects held reference");
    Check(gPlayerSession->player.IsCollected(10) && !gQ220Grab[1].refFormId &&
        gQ223DynamicBodies.empty() && removedCollision.count(10),"physical transfer retires grab physics and collision");
    Check(fo3audio::pickups==1 && flushes==1 && fo3notify::Notifications().Size()==1,"one audio flush and notification");
    const auto& physicalStack=gPlayerSession->player.Snapshot().inventory.front();
    Check(physicalStack.count==3 && std::fabs(physicalStack.condition-.4f)<1e-5,"physical quantity and condition preserved");
    Check(!CollectFo3WorldReference(10) && fo3audio::pickups==1 && fo3notify::Notifications().Size()==1,"cannot collect or notify twice");
    // Restart fixture for existing A-button/containers/door tests.
    gPlayerSession=std::make_unique<fo3player::Session>(c);
    fo3audio::pickups=flushes=0;removedCollision.clear();fo3notify::Notifications().Clear();
    doorPresent = true;
    Fo3InteractionTarget t;
    auto query = [&] { return QueryFo3Interaction(0, 0, 0, 0, 0, -2, t); };
    auto activate = [&] { return ActivateFo3Interaction(0, 0, 0, 0, 0, -1); };
    Check(query() && t.reference == 10 && t.allowed &&
              std::strcmp(t.prompt.data(), "Take Authored Item") == 0,
          "nearest item beats farther door");
    occluded = true;
    Check(!query() && !activate(),
          "collision blocker hides and prevents activation");
    occluded = false;
    loading = true;
    Check(!query() && !activate(), "loading blocks interaction");
    loading = false;
    gPlayerSession->saveBlocked = true;
    Check(query() && !t.allowed && !activate(),
          "preserved invalid save blocks pickup");
    gPlayerSession->saveBlocked = false;
    gObjects[0].q220DynamicTransform[12] = 1;
    Check(query() && !t.pickup, "moved item leaves original ray");
    gObjects[0].q220DynamicTransform[12] = 0;
    gQ220Grab[0].refFormId = 10;
    gQ223DynamicBodies[10] = 1;
    Check(!activate() && gPlayerSession->player.IsCollected(10),
          "pickup does not request VR origin reset");
    Check(flushes == 1 && removedCollision.count(10) &&
              gQ220Grab[0].refFormId == 0 && gQ223DynamicBodies.empty(),
          "pickup retires physics/grab and flushes state");
    Check(fo3audio::pickups == 1,
          "successful pickup emits exactly one authored effect");
    const auto &stack = gPlayerSession->player.Snapshot().inventory.front();
    Check(stack.count == 3 && stack.condition == .4f,
          "authored quantities and condition");
    Check(query() && !t.pickup && activate() && doorActivations == 1,
          "collected item no longer targets; XTEL door queues");
    const int doorOpenAudio = fo3audio::opens;
    const int doorCloseAudio = fo3audio::closes;
    const int queriesBeforeSwing=promptQueries;
    doorLocalSwing = true;
    doorPromptAvailable = false;
    doorOpen = false;
    Check(query() && t.door.localSwing && !t.door.open &&
              std::strcmp(t.prompt.data(),"Open Door")==0,
          "ordinary interior door gets local Open prompt");
    Check(!activate() && doorActivations == 2 &&
              fo3audio::opens == doorOpenAudio + 1,
          "local opening does not request VR-origin reset");
    doorOpen = true;
    Check(query() && t.door.open &&
              std::strcmp(t.prompt.data(),"Close Door")==0,
          "open interior door gets Close prompt");
    Check(!activate() && doorActivations == 3 &&
              fo3audio::closes == doorCloseAudio + 1,
          "local closing uses authored close effect");
    Check(promptQueries==queriesBeforeSwing,"swing aiming never asks for teleport metadata");
    doorLocalSwing = false;
    doorOpen = false;
    doorPromptAvailable = true;
    Check(gPlayerSession->player.Snapshot().inventory.front().count == 3,
          "repeat activation does not duplicate item");
    c.references[10].owner = 99;
    gPlayerSession = std::make_unique<fo3player::Session>(c);
    Check(query() && t.pickup && !t.allowed && !activate(),
          "owned item blocks action and does not activate door behind it");
    // Valid original-format owner: A, physical shoulder commit and prompt share legality.
    c.pipboy.dialogueActors[99].karma=0;c.theftKarma=-5;
    c.strings["sKarmaMinorLost"]="You've lost Karma!";
    c.strings["sKarmaMinorLostImage"]="Interface/Icons/PipboyImages_small/Karma icons/glow_karma_bad.dds";
    gPlayerSession = std::make_unique<fo3player::Session>(c);
    Check(query()&&t.allowed&&t.crime&&std::string(t.prompt.data())=="Steal "+c.items.at(100).name,
          "NPC-owned property has red Steal prompt");
    const auto notificationsBeforeTheft=fo3notify::Notifications();
    fo3notify::Notifications().Clear();const auto soundCount=fo3audio::karmaSounds;
    Check(CollectFo3WorldReference(10)&&gPlayerSession->player.Snapshot().karma==-5,
          "physical shoulder commit uses theft transaction");
    DeliverFo3ScriptSounds();
    Check(fo3audio::karmaSounds==soundCount+1&&fo3notify::Notifications().Size()==2,
          "one item and original Karma notification plus sound");
    DeliverFo3ScriptSounds();
    Check(fo3audio::karmaSounds==soundCount+1&&!CollectFo3WorldReference(10),
          "held input and repeated frames cannot replay feedback");
    Check(query()&&!t.crime,"prompt returns to legal target immediately");
    fo3notify::Notifications()=notificationsBeforeTheft;
    c.references[20].owner = 99;
    gPlayerSession = std::make_unique<fo3player::Session>(c);
    Check(gPlayerSession->player.CanOpenDoor(20), "owned unlocked door permits entry");
    c.references[20].locked = true;
    c.references[20].key = 300;
    fo3player::Item key;
    key.kind = fo3player::ItemKind::Key;
    key.formId = 300;
    c.items[300] = key;
    gPlayerSession = std::make_unique<fo3player::Session>(c);
    gObjects.clear();
    Check(query() && !t.allowed && !activate(),
          "locked door does not teleport without key");
    Check(gPlayerSession->player.Add(300, 1) && query() && t.allowed &&
              activate(),
          "authored key permits door");
    c.scriptedBases.insert(200);
    gPlayerSession = std::make_unique<fo3player::Session>(c);
    Check(!gPlayerSession->player.CanOpenDoor(20),
          "scripted door not bypassed");
    c.defaultActivationDoors.insert(200);
    gPlayerSession = std::make_unique<fo3player::Session>(c);
    Check(gPlayerSession->player.Add(300,1) && gPlayerSession->player.CanOpenDoor(20), "verified activation script accepts authored key");
    auto scriptedDoor=c;scriptedDoor.doorBases.insert(200);scriptedDoor.defaultActivationDoors.clear();scriptedDoor.eventBaseScripts[200]=201;
    scriptedDoor.pipboy.scripts[201].source="Begin OnActivate\nActivate player\nEnd";
    scriptedDoor.eventPrograms[201]=fo3script::ParseEvents(scriptedDoor.pipboy.scripts[201]);
    gPlayerSession=std::make_unique<fo3player::Session>(scriptedDoor);
    Check(gPlayerSession->player.Add(300,1)&&!gPlayerSession->player.CanOpenDoor(20),"key does not bypass script gate");
    Check(query()&&t.scripted&&t.allowed&&t.door.valid,"key admits original scripted-door OnActivate");
    const auto beforeScriptDoor=doorActivations;
    Check(!activate()&&doorActivations==beforeScriptDoor&&!gPlayerSession->player.GetLock(20).locked,"A unlocks and dispatches source before default door action");
    fo3script::Action doorAction;Check(gPlayerSession->player.PollScriptAction(doorAction)&&doorAction.kind==fo3script::ActionKind::DefaultActivate&&doorAction.reference==20,"scripted keyed door delegates its real default action");
    c.references[20].locked=false;
    gPlayerSession = std::make_unique<fo3player::Session>(c);
    Check(gPlayerSession->player.CanOpenDoor(20), "Brass Lantern passthrough permits unlocked entry");
    for (const auto kind : {fo3player::ItemKind::Ingredient,fo3player::ItemKind::Note}) {
      c.references[10].owner=0; c.items[100].kind=kind;
      gPlayerSession = std::make_unique<fo3player::Session>(c);
      gObjects.push_back({});gObjects.back().q220LooseObject=false;
      Check(query() && t.pickup && t.allowed, "catalog item targets without loose physics flag");
      gObjects.clear();
    }
    fo3player::Container box;
    box.name = "Authored Box";
    box.entries.push_back({100, 0, 4, 1, .5f, true});
    auto second = item;
    second.formId = 101;
    second.name = "Second Item";
    c.items[101] = second;
    box.entries.push_back({101, 0, 2, 1, 1, false});
    c.containers[400] = box;
    fo3player::Reference boxRef;
    boxRef.base = 400;
    c.references[40] = boxRef;
    gPlayerSession = std::make_unique<fo3player::Session>(c);
    GpuObject object;
    object.q220LooseObject = false;
    object.refFormId = 40;
    object.baseFormId = 400;
    gObjects.push_back(object);
    Check(query() && t.container && !t.pickup && t.allowed,
          "container joins nearest right-hand targets");
    const int audioOpens = fo3audio::opens, audioPickups = fo3audio::pickups,
              audioCloses = fo3audio::closes;
    UpdateFo3LootSelection(t, 0, 1);
    Check(GetFo3LootPanel().reference == 40 &&
              GetFo3LootPanel().rows.size() == 2,
          "floating rows contain authored stacks");
    Check(fo3audio::opens == audioOpens + 1, "container aim opens once");
    UpdateFo3LootSelection(t, -1, 1.1);
    Check(GetFo3LootPanel().selected == 1,
          "right stick down selects next loot row");
    const auto previousDoors = doorActivations;
    Check(!activate() && doorActivations == previousDoors &&
              GetFo3LootPanel().rows.size() == 1,
          "A takes selected stack without teleport or submenu");
    Check(!gPlayerSession->player.IsCollected(40) &&
              !removedCollision.count(40),
          "container stays in world after looting");
    Check(fo3audio::pickups == audioPickups + 1 &&
              fo3audio::opens == audioOpens + 1 && fo3audio::scrolls == 1,
          "loot transfer and selection sound without reopening");
    UpdateFo3LootSelection({}, 0, 2);
    Check(fo3audio::closes == audioCloses + 1, "aim loss closes once");
    Check(!GetFo3LootPanel().reference, "aim loss closes loot list");
    Check(!activate() && GetFo3LootPanel().rows.empty(),
          "activation without current selection cannot loot stale row");
    {
      auto fixture=c;fixture.items[101].kind=fo3player::ItemKind::Weapon;
      fo3player::Player player(fixture);Check(player.PrepareContainer(40),"transfer fixture");
      Check(player.Add(101,3,1)&&player.Add(101,1,.5f),"seed distinct weapon instances");
      fo3transfer::Menu menu;menu.reference=40;menu.Refresh(player);
      menu.Input(player,0,0,false,false,false,0,1,0);
      Check(menu.Active().rows.size()==2&&menu.Active().rows[0].count==3,"stack identical copies and separate condition");
      const auto ids=menu.Active().rows[0].ids;
      Check(!player.TransferContainerItems(40,true,ids,4)&&player.ItemCount(101)==4,"stale quantity rolls back");
      menu.Input(player,1,0,true,false,false,0,0,0);
      menu.Input(player,2,0,false,false,false,0,0,0);
      menu.Input(player,3,-1,false,false,false,0,0,0);
      Check(menu.Input(player,4,0,true,false,false,0,0,0)&&player.ItemCount(101)==2,"deposit selected quantity");
      std::string error;
      Check(player.Save("/tmp/fq-transfer.fqps",error),"save partial transfer");
      fo3player::Player loaded(fixture);
      Check(loaded.Restore("/tmp/fq-transfer.fqps",error)&&loaded.ItemCount(101)==2&&
            loaded.TransferContainerItems(40,false,{ids[0],ids[1]},2),"saved container retains transferred instances");
      Check(player.TransferContainerItems(40,false,{ids[0],ids[1]},2)&&player.ItemCount(101)==4,"withdraw the same instances");
      Check(player.Snapshot().inventory.back().id==ids[1],"weapon identity preserved");
      menu.Input(player,4.5,0,false,false,false,0,0,0);
      Check(menu.Input(player,5,0,false,false,true,0,0,0) && !menu.reference &&
            player.ContainerContents(40)->empty(),"X takes remaining container items and closes");
    }
    fo3loot::Cursor cursor;
    cursor.Target(40, 10);
    cursor.Scroll(-1, 1, 10);
    Check(cursor.selected == 0,
          "entering a target with held stick waits for neutral");
    cursor.Scroll(0, 1, 10);
    cursor.Scroll(-1, 1.1, 10);
    cursor.Scroll(-1, 1.2, 10);
    Check(cursor.selected == 1, "scroll debounces held input");
    cursor.Scroll(-1, 1.46, 10);
    Check(cursor.selected == 2, "held scroll repeats after delay");
    cursor.Target(41, 1);
    Check(cursor.selected == 0 && !cursor.armed,
          "new container resets selection and neutral guard");
    float distance = 0;
    using namespace fo3interaction;
    Check(Box({0, 0, 0}, {0, 0, -1}, {-.1f, -.1f, -1.1f}, {.1f, .1f, -.9f}, 3,
              distance) &&
              std::fabs(distance - .9f) < 1e-5f,
          "slab distance");
    Check(!Box({NAN, 0, 0}, {0, 0, -1}, {-1, -1, -1}, {1, 1, 1}, 3, distance),
          "nonfinite ray rejected");
    Check(Triangle({0, 0, 0}, {0, 0, -1}, {-1, -1, -1}, {1, -1, -1}, {0, 1, -1},
                   2),
          "wall occludes");
    Check(!Triangle({0, 0, 0}, {0, 0, -1}, {-1, -1, -1}, {1, -1, -1},
                    {0, 1, -1}, .5f),
          "wall behind target does not occlude");
    Check(fo3notify::Notifications().Size()==2,"A pickup and container transfer share item-added notifications");
    // Native container SCRI runs on A, then its Activate delegates to loot.
    // Holding the ray on it must never run the script or expose rows early.
    auto scriptedBox=c;scriptedBox.containers[400].script=401;
    scriptedBox.eventBaseScripts[400]=401;scriptedBox.references[40].locked=true;
    scriptedBox.references[40].key=300;scriptedBox.references[40].lockFlags=4;
    scriptedBox.pipboy.scripts[401].source="Begin OnActivate\nif IsActionRef player == 1\nActivate player\nRewardKarma 3\nendif\nEnd";
    scriptedBox.eventPrograms[401]=fo3script::ParseEvents(scriptedBox.pipboy.scripts[401]);
    gPlayerSession=std::make_unique<fo3player::Session>(scriptedBox);auto& boxed=gPlayerSession->player;
    Check(boxed.Add(300,1),"real key acquired");
    Check(query()&&t.container&&t.scripted&&t.allowed,"key permits scripted-container activation target");
    UpdateFo3LootSelection(t,0,3);Check(!GetFo3LootPanel().reference&&!boxed.CanLootContainer(40)&&boxed.Snapshot().karma==0,"aim cannot bypass source activation");
    Check(!activate()&&!boxed.GetLock(40).locked&&boxed.ItemCount(300)==1&&boxed.Snapshot().karma==3,"A unlocks with reusable key and executes script");
    fo3script::Action defaultAction;Check(boxed.PollScriptAction(defaultAction)&&defaultAction.kind==fo3script::ActionKind::DefaultActivate&&defaultAction.reference==40,"source default action delivered");
    Check(boxed.OpenScriptContainer(defaultAction.reference),"normal action opens container");
    Check(query()&&t.container&&!t.scripted&&t.allowed,"delegated loot uses same interaction path");
    UpdateFo3LootSelection(t,0,4);Check(GetFo3LootPanel().rows.size()==2,"authored loot rows after activation");
    Check(!activate()&&boxed.Snapshot().karma==3,"loot A does not reexecute OnActivate");
    UpdateFo3LootSelection({},0,5);Check(!boxed.CanLootContainer(40),"aim loss closes script-authorized loot");
    auto npcCatalog=c;
    npcCatalog.pipboy.targets[80].base=800;npcCatalog.pipboy.targets[81].base=800;
    npcCatalog.weapons.actors[800].health=100;
    gPlayerSession=std::make_unique<fo3player::Session>(npcCatalog);
    gObjects.clear();doorPresent=false;occluded=false;loading=false;
    gQ230NpcActors={{{80,"Authored NPC"},{-.2f,-.2f,-2.1f},{.2f,.2f,-1.9f},true},
                    {{81,"Near NPC"},{-.2f,-.2f,-1.1f},{.2f,.2f,-.9f},true}};
    Fo3InteractionTarget talk;
    Check(QueryFo3Interaction(0,0,0,0,0,-1,talk)&&talk.talk&&talk.reference==81,"nearest living NPC wins");
    Check(std::string(talk.prompt.data())=="Talk Near NPC","Talk uses authored FULL name");
    occluded=true;Check(!QueryFo3Interaction(0,0,0,0,0,-1,talk),"NPC behind wall rejected");occluded=false;
    Check(!ActivateFo3Interaction(0,0,0,0,0,-1)&&talked==81,"Talk never queues camera/door transition");
    Check(!QueryFo3Interaction(0,0,0,0,0,-1,talk),"dialogue owns interaction focus");dialogueFocus=false;
    npcCatalog.initial.actorDamage[81]=100;gPlayerSession=std::make_unique<fo3player::Session>(npcCatalog);
    Check(QueryFo3Interaction(0,0,0,0,0,-1,talk)&&talk.reference==80,"dead NPC cannot Talk");
    gQ230NpcActors[0].eligible=false;Check(!QueryFo3Interaction(0,0,0,0,0,-1,talk),"empty/unsupported greeting cannot target");

    // Real ACTI bridge and modal-input latch, including original CRLF source.
    auto scripted=c;scripted.references[10].owner=0;
    scripted.eventBaseScripts[100]=102;
    scripted.pipboy.formNames["testmessage"]=500;
    scripted.pipboy.messages[500].title="Authored title";
    scripted.pipboy.messages[500].text="Authored description";
    scripted.pipboy.messages[500].buttons={"Cancel","Other choice"};
    scripted.pipboy.scripts[102].source="Begin OnActivate\r\nShowMessage TestMessage\r\nEnd\r\nBegin GameMode\r\nif GetButtonPressed == 0\r\nRewardKarma 7\r\nendif\r\nEnd\r\n";
    scripted.eventPrograms[102]=fo3script::ParseEvents(scripted.pipboy.scripts[102]);
    gPlayerSession=std::make_unique<fo3player::Session>(scripted);
    gQ230NpcActors.clear();gObjects={GpuObject{}};gObjects[0].baseRecordType="ACTI";
    occluded=true;Check(!ActivateFo3Interaction(0,0,0,0,0,-1)&&gPlayerSession->player.PendingScriptMessageCount()==0,"occlusion prevents scripted activation");
    occluded=false;
    forcePendingActivation=true;
    const auto pendingFlushes=flushes;
    Check(!ActivateFo3Interaction(0,0,0,0,0,-1)&&
          gPlayerSession->player.PendingScriptMessageCount()==0&&
          flushes==pendingFlushes,
          "pending ACTI is not reported or saved as successfully executed");
    forcePendingActivation=false;
    Check(!ActivateFo3Interaction(0,0,0,0,0,-1)&&gPlayerSession->player.PendingScriptMessageCount()==1,"ACTI queues authored menu without door transition");
    UpdateFo3ScriptMessage(100,0,true,false,true);Check(Fo3ScriptMessageFocus(),"message acquires focus");
    UpdateFo3ScriptMessage(101,0,true,false,true);Check(Fo3ScriptMessageFocus(),"held opening A does not select");
    gPlayerSession->player.PumpReferenceGameMode(.25,{10});Check(gPlayerSession->player.Snapshot().karma==0,"opening press delivers no menu button");
    UpdateFo3ScriptMessage(102,0,false,false,true);
    UpdateFo3ScriptMessage(103,0,true,false,true);Check(!Fo3ScriptMessageFocus(),"new A selects authored row");
    gPlayerSession->player.PumpReferenceGameMode(.25,{10});Check(gPlayerSession->player.Snapshot().karma==7,"button consumed by original GameMode");
    gPlayerSession->player.PumpReferenceGameMode(.25,{10});Check(gPlayerSession->player.Snapshot().karma==7,"selected button does not repeat");
    // Model-bearing ACTIs restored as enabled must use the saved state, not
    // their immutable initial-disabled bit, for ray targeting and activation.
    auto dormant=scripted;dormant.references[10].flags|=0x800;
    gPlayerSession=std::make_unique<fo3player::Session>(dormant);std::string worldError;
    Fo3InteractionTarget restoredTarget;
    Check(!QueryFo3Interaction(0,0,0,0,0,-1,restoredTarget),"disabled ACTI is not a target");
    Check(gPlayerSession->player.StageReferenceEnable(10,true,worldError),"stage original reference enable state");
    Check(QueryFo3Interaction(0,0,0,0,0,-1,restoredTarget)&&restoredTarget.scripted&&restoredTarget.allowed,"enabled ACTI uses saved state for interaction");
    gObjects[0].nonvisualResident=true;
    gObjects[0].scriptVisible=false;
    Check(!query(),"nonvisual activator without an authored volume cannot be picked");
    gObjects[0].doorActivation=std::make_shared<fo3doorpick::Bounds>(
        fo3doorpick::Bounds{{-15,-15,-85},{15,15,-65},true});
    Check(query() && t.reference==10 && t.scripted && t.allowed,"aim hits enabled effect activator's authored volume");
    Check(!QueryFo3Interaction(1,0,0,0,0,-1,restoredTarget),"ray outside effect volume misses");
    Check(gPlayerSession->player.StageReferenceEnable(10,false,worldError),"restore disabled state");
    Check(!QueryFo3Interaction(0,0,0,0,0,-1,restoredTarget),"disabled state prevents stale object targeting");
    // Real runtime preflight reads these UI/physics registries without clearing
    // or lazily populating them. Keep the new v210+ barter focus independent.
    using Hazard=fo3scene::ResidentInteractionHazard;
    fo3player::Catalog admissionCatalog;
    for(uint32_t id=1000;id<1010;++id)admissionCatalog.references[id].base=id+1000;
    admissionCatalog.actorPlacements[1001]={};
    admissionCatalog.actorInventories[2002]={};
    admissionCatalog.items[2003]={};
    admissionCatalog.pipboy.furniture[2004]={};
    admissionCatalog.initial.collected.insert(1005);
    gPlayerSession=std::make_unique<fo3player::Session>(admissionCatalog);
    gObjects.clear();gQ230NpcActors.clear();gQ223DynamicBodies.clear();
    for(auto& hand:gQ220Grab)hand={};
    gLootPanel.reference=0;gScriptMessagePanel.visible=false;dialogueFocus=pipFocus=false;
    loading=false;gSceneReady=true;
    const auto revision=gPlayerSession->player.Revision();
    Check(CaptureFo3ResidentInteractionActivity().Idle(),"idle runtime admits preflight");
    gExteriorWorldspaceQ1890=2;weaponruntime::held=true;
    Check(CaptureFo3SceneRefreshActivity().Idle()&&!CaptureFo3ResidentInteractionActivity().Idle(),
        "an exterior full refresh preserves a held weapon and keeps the partial exchange interior-only");
    weaponruntime::charging=true;Check(!CaptureFo3SceneRefreshActivity().Idle(),"wait for weapon manipulation");
    weaponruntime::charging=false;weaponruntime::held=false;gExteriorWorldspaceQ1890=0;
    Check(Fo3ResidentInteractionHazard(1000)==Hazard::None,"static identity has no transient hazard");
    ActorTarget resident;resident.source.refFormId=1000;gQ230NpcActors.push_back(resident);
    Check(Fo3ResidentInteractionHazard(1000)==Hazard::Actor,"resident actor registry is independently guarded");gQ230NpcActors.clear();
    Check(Fo3ResidentInteractionHazard(9999)==Hazard::UnknownReference,"unknown reference rejects");
    Check(Fo3ResidentInteractionHazard(1001)==Hazard::Actor,"unloaded authored actor rejects");
    Check(Fo3ResidentInteractionHazard(1002)==Hazard::Actor,"actor base rejects without resident visual");
    Check(Fo3ResidentInteractionHazard(1003)==Hazard::LooseObject,"incoming pickup rejects before body creation");
    Check(Fo3ResidentInteractionHazard(1004)==Hazard::Furniture,"incoming furniture rejects before residency");
    Check(Fo3ResidentInteractionHazard(1005)==Hazard::CollectedObject,"collected resource stays excluded");
    gQ220Grab[0].refFormId=1006;
    Check(Fo3ResidentInteractionHazard(1006)==Hazard::HeldObject&&gQ220Grab[0].refFormId==1006,"held object rejected without releasing hand");
    gQ223DynamicBodies[1007]=1;
    Check(Fo3ResidentInteractionHazard(1007)==Hazard::LooseObject&&gQ223DynamicBodies.count(1007),"sleeping/moving loose-body ownership rejects");
    gQ2400InteriorDoors[1008]=1;
    Check(Fo3ResidentInteractionHazard(1008)==Hazard::SwingDoor&&gQ2400InteriorDoors.count(1008),"local door state remains untouched");
    gFo3RetainedSwitches.insert(1009);
    Check(Fo3ResidentInteractionHazard(1009)==Hazard::RetainedSwitch,"retained radio owns its collision update");
    gFo3RetainedSwitches.clear();
    GpuObject local;local.refFormId=1009;local.q220LooseObject=false;local.q2400SwingDoor=true;gObjects.push_back(local);
    Check(Fo3ResidentInteractionHazard(1009)==Hazard::SwingDoor,"uncached live swing door rejects");
    gObjects.back().q2400SwingDoor=false;gObjects.back().q220LooseObject=true;
    Check(Fo3ResidentInteractionHazard(1009)==Hazard::LooseObject,"loose visual rejects before lazy body creation");
    gObjects.back().q220LooseObject=false;gObjects.back().baseRecordType="FURN";
    Check(Fo3ResidentInteractionHazard(1009)==Hazard::Furniture,"live furniture visual independently rejects");
    auto flagReject=[&](bool& flag){flag=true;Check(!CaptureFo3ResidentInteractionActivity().Idle()&&flag,"modal/physical focus rejects without mutation");flag=false;};
    dialogueFocus=dialogueResultOwner=true;
    Check(CaptureFo3ResidentInteractionActivity().Idle(),"finished dialogue can admit only its owned world result");
    barterFocus=true;Check(!CaptureFo3ResidentInteractionActivity().Idle(),"finished result does not waive another menu");barterFocus=false;
    dialogueFocus=dialogueResultOwner=false;
    flagReject(dialogueFocus);flagReject(pipFocus);flagReject(barterFocus);
    flagReject(lockpickFocus);flagReject(lockpickLatch);
    flagReject(gScriptMessagePanel.visible);flagReject(gPlayerSession->saveBlocked);
    flagReject(weaponruntime::held);flagReject(weaponruntime::support);
    flagReject(weaponruntime::magazine);flagReject(weaponruntime::charging);
    flagReject(gSceneLoad.active);flagReject(loading);
    gLootPanel.reference=1000;Check(!CaptureFo3ResidentInteractionActivity().Idle()&&gLootPanel.reference==1000,"loot panel is not dismissed by preflight");gLootPanel.reference=0;
    gShoulderGesture[1].reference=1006;Check(!CaptureFo3ResidentInteractionActivity().Idle()&&gShoulderGesture[1].reference==1006,"shoulder transfer remains armed");gShoulderGesture={};
    gExteriorWorldspaceQ1890=1;Check(!CaptureFo3ResidentInteractionActivity().Idle(),"exterior interaction admission stays unsupported");gExteriorWorldspaceQ1890=0;
    gSceneReady=false;Check(!CaptureFo3ResidentInteractionActivity().Idle(),"unready scene rejects without starting work");gSceneReady=true;
    auto guard=fo3scene::ResidentInteractionAdmission::Prepare(1,{1000},CaptureFo3ResidentInteractionActivity(),Fo3ResidentInteractionHazard);
    Check(bool(guard),"unaffected transient registries do not block static scope");
    barterFocus=true;
    Check(guard->Current(1,CaptureFo3ResidentInteractionActivity(),Fo3ResidentInteractionHazard)==fo3scene::ResidentInteractionAdmissionResult::Busy&&barterFocus,"barter opened after preparation invalidates commit admission");barterFocus=false;
    gQ223DynamicBodies[1000]=1;
    Check(guard->Current(1,CaptureFo3ResidentInteractionActivity(),Fo3ResidentInteractionHazard)==fo3scene::ResidentInteractionAdmissionResult::UnsupportedReference,"late loose-body creation invalidates admission");gQ223DynamicBodies.erase(1000);
    Check(gPlayerSession->player.Revision()==revision,"preflight does not change Player revision");
    Check(gPlayerSession->player.QueueScriptSound(77),"queue effect before recovery failure");
    exchangeRecoveryFailed=true;DeliverFo3ScriptSounds();
    uint32_t preservedSound=0;
    Check(gPlayerSession->player.PollScriptSound(preservedSound)&&preservedSound==77,"failed recovery blocks queued effect delivery");
    exchangeRecoveryFailed=false;
    Check(gPlayerSession->player.QueueScriptSound(77),"queue effect before frame reservation");
    const auto reservedRevision=gPlayerSession->player.Revision();
    frameReserved=true;DeliverFo3ScriptSounds();
    Fo3InteractionTarget reservedTarget;
    Check(!QueryFo3Interaction(0,0,0,0,0,-1,reservedTarget)&&!reservedTarget.reference,
        "reserved frame excludes targeting and lazy interaction cache work");
    Check(!ActivateFo3Interaction(0,0,0,0,0,-1)&&!CollectFo3WorldReference(1000),
        "reserved frame rejects activation and physical inventory transfer");
    Check(gPlayerSession->player.Revision()==reservedRevision,"reserved interaction leaves canonical state unchanged");
    Check(gPlayerSession->player.PollScriptSound(preservedSound)&&preservedSound==77,
        "reservation leaves effect queued until release");
    frameReserved=false;
    gObjects.clear();gQ230NpcActors.clear();doorPresent=false;testSeat=700;seatRequests=0;seatAllowed=true;testSeated=0;
    fo3player::Catalog seats;seats.initial.baseHealth=100;seats.initial.special.fill(5);Reference chair;chair.base=701;seats.references[700]=chair;seats.pipboy.targets[700].base=701;seats.pipboy.targets[700].cell=1;seats.pipboy.furniture[701]={};seats.eventBaseNames[701]="Office Chair";
    constexpr uint32_t mq04=0x14e8a;
    auto& quest=seats.pipboy.quests[mq04];
    quest.editor="MQ04";quest.stages[75].items.emplace_back();
    quest.stages[200].items.emplace_back();quest.stages[200].items[0].flags=1;
    seats.pipboy.messages[702]={"Question","First question",{"One","Two"},1};seats.pipboy.messages[703]={"Question","Another question",{"One","Two"},1};
    gPlayerSession=std::make_unique<fo3player::Session>(seats);gObjects.push_back({});auto& seatObject=gObjects.back();seatObject.baseRecordType="FURN";seatObject.baseFormId=701;seatObject.refFormId=700;seatObject.minX=seatObject.minY=-.5f;seatObject.maxX=seatObject.maxY=.5f;seatObject.minZ=-2;seatObject.maxZ=-1;
    Check(query()&&t.furniture&&!t.pickup&&t.allowed&&std::string(t.prompt.data())=="Sit Office Chair","original FURN is a Sit target rather than an inventory item");
    seatObject.scriptAnimated=true;
    seatObject.interactionTriangles=std::make_shared<const std::vector<fo3interaction::Point>>(
        std::initializer_list<fo3interaction::Point>{{.2f,-.5f,-1},{.5f,-.5f,-1},{.5f,.5f,-1}});
    Check(!query(),"ray through hollow animated bounds misses the shell");
    seatObject.q2400DoorTransform[12]=-.4f;
    Check(query()&&t.reference==700,"ray hits the moved surface");
    seatObject.scriptVisible=false;Check(!query(),"invisible animated shape cannot intercept activation");
    seatObject.scriptVisible=true;
    activate();Check(seatRequests==1,"A dispatches seating through the actual interaction path");seatAllowed=false;Check(query()&&!t.allowed,"occupied furniture cannot sit");activate();Check(seatRequests==1,"blocked seat cannot activate");
    seatAllowed=true;testSeated=700;gObjects.clear();Check(query()&&t.furniture&&std::string(t.prompt.data())=="Stand Office Chair","seated empty ray exposes stand action");seatBlocked=true;Check(!query(),"blink transition blocks double activation");seatBlocked=false;testSeat=testSeated=0;
    auto& named=gPlayerSession->player;
    Check(named.StartQuest(mq04)&&named.SetQuestStage(mq04,75),"Vault 112 return");
    UpdateFo3ScriptMessage(0,0,false,false,true);
    Check(!gScriptMessagePanel.visible,"no notice on simulation exit");
    dialogueFocus=true;
    Check(named.SetQuestStage(mq04,200),"James completes MQ04");
    const auto questRevision=named.Revision();
    UpdateFo3ScriptMessage(.1,0,true,false,true);
    Check(!gScriptMessagePanel.visible,"wait for goodbye");
    dialogueFocus=false;
    UpdateFo3ScriptMessage(.2,0,true,false,true);
    Check(gScriptMessagePanel.visible&&gScriptMessagePanel.choices==std::vector<std::string>{"OK"}&&
          gScriptMessagePanel.subtitle=="The rest of the main quest will be available in the following playtest.","playtest message");
    UpdateFo3ScriptMessage(.3,0,true,false,true);
    Check(gScriptMessagePanel.visible,"held button cannot dismiss notice");
    UpdateFo3ScriptMessage(.4,0,false,false,true);
    UpdateFo3ScriptMessage(.5,0,true,false,true);
    UpdateFo3ScriptMessage(.6,0,false,false,true);
    Check(!gScriptMessagePanel.visible&&named.Revision()==questRevision,"dismiss once without modifying game state");
    Check(named.SetPlayerControls(127,false)&&named.OpenPlayerNameMenu(700),"script requests name with gameplay controls disabled");
    Check(Fo3PlayerNameFocus()&&Fo3ScriptMessageFocus()&&!CaptureFo3ResidentInteractionActivity().Idle(),"pending name is a real modal/residency barrier");
    Check(!query(),"name entry excludes world targeting");
    const float trackedHead[4]{0,1.6f,0,0};const int savesBeforeName=flushes;
    UpdateFo3PlayerName(0,0,0,true,false,true,trackedHead);
    Check(named.Snapshot().nameDraft.empty(),"opening A press cannot type into name menu");
    UpdateFo3PlayerName(.1,0,0,false,false,true,trackedHead);UpdateFo3PlayerName(.2,0,0,false,false,true,trackedHead);
    UpdateFo3PlayerName(.3,0,0,true,false,true,trackedHead);
    Check(named.Snapshot().nameDraft=="A"&&flushes>savesBeforeName,"native adapter edits and saves the canonical draft");
    UpdateFo3PlayerName(.4,0,0,false,false,false,trackedHead);UpdateFo3PlayerName(.5,0,0,true,false,true,trackedHead);
    Check(named.Snapshot().nameDraft=="A","tracking restoration cannot repeat held A");
    UpdateFo3PlayerName(.6,0,0,false,false,true,trackedHead);UpdateFo3PlayerName(.7,0,0,false,false,true,trackedHead);
    gPlayerNameEntry.cursor.selected=2;UpdateFo3PlayerName(.8,0,0,true,false,true,trackedHead);
    Check(named.PlayerName()=="A"&&!Fo3PlayerNameFocus()&&!gPlayerNameKeyboard.visible,"Done confirms and releases modal state");
    Check(named.OpenSpecialBook(700,40)&&Fo3SpecialBookFocus()&&Fo3ScriptMessageFocus(),"SPECIAL book owns modal gameplay input");
    Check(!query()&&!CaptureFo3ResidentInteractionActivity().Idle(),"SPECIAL book blocks world/resident interactions");
    UpdateFo3SpecialBook(1,0,0,true,false,true,trackedHead);Check(named.SpecialBookRemaining()==5,"book opening press ignored");
    UpdateFo3SpecialBook(1.1,0,0,false,false,true,trackedHead);UpdateFo3SpecialBook(1.2,0,0,false,false,true,trackedHead);
    const int savedBeforeBook=flushes;UpdateFo3SpecialBook(1.3,0,0,true,false,true,trackedHead);
    Check(named.Snapshot().specialDraft[0]==6&&named.Snapshot().special[0]==5&&flushes>savedBeforeBook,"book controller edits and saves draft without spending canonical stats");
    for(unsigned i=0;i<4;++i)Check(named.AdjustSpecialBook(i+1,1),"spend remaining points");
    UpdateFo3SpecialBook(1.4,0,0,false,false,true,trackedHead);gSpecialBookEntry.cursor.selected=7;
    UpdateFo3SpecialBook(1.5,0,0,true,false,true,trackedHead);
    Check(!Fo3SpecialBookFocus()&&!gSpecialBookPanel.visible&&named.Snapshot().special[0]==6,"book Done commits and releases focus");
    Check(named.OpenTagSkills(700,3,false)&&Fo3TagSkillsFocus()&&Fo3ScriptMessageFocus()&&!query()&&!CaptureFo3ResidentInteractionActivity().Idle(),"tag selection blocks world actions and resident publication");
    UpdateFo3TagSkills(2,0,true,false,true,trackedHead);Check(named.TagSkillsRemaining()==3&&gTagSkillsPanel.choices.size()==14,"tag opening input does not select");
    UpdateFo3TagSkills(2.1,0,false,false,true,trackedHead);UpdateFo3TagSkills(2.2,0,true,false,true,trackedHead);Check(named.TagSkillsRemaining()==2,"tag controller selects draft skill");
    const auto menuSave="/tmp/fq-native-menus-"+std::to_string(getpid());std::string menuError;Check(named.Save(menuSave,menuError),"save native tag draft");gTagSkillsEntry.cursor.selected=13;
    Check(named.Restore(menuSave,menuError),"restore native tag draft");UpdateFo3TagSkills(2.3,0,true,false,true,trackedHead);
    Check(gTagSkillsEntry.cursor.selected==0&&named.TagSkillsRemaining()==2,"restored tag menu resets controller edges and keeps draft");
    Check(named.ToggleTagSkill(1)&&named.ToggleTagSkill(13),"finish distinct tag selections");UpdateFo3TagSkills(2.4,0,false,false,true,trackedHead);gTagSkillsEntry.cursor.selected=13;
    UpdateFo3TagSkills(2.5,0,true,false,true,trackedHead);Check(!Fo3TagSkillsFocus()&&!gTagSkillsPanel.visible&&named.IsPlayerTagSkill(45),"tag Done commits Unarmed and releases native panel");
    Check(named.QueueScriptMessage(702,0,false,700),"queue original message identity");UpdateFo3ScriptMessage(3,0,true,false,true);Check(named.Save(menuSave,menuError),"save displayed question");
    UpdateFo3ScriptMessage(3.1,0,false,false,true);UpdateFo3ScriptMessage(3.2,0,true,false,true);Check(!gScriptMessagePanel.visible,"answer original question");
    Check(named.Restore(menuSave,menuError),"restore displayed question");gScriptMessagePanel.visible=true;gScriptMessagePanel.subtitle="stale presentation";
    UpdateFo3ScriptMessage(3.3,0,true,false,true);Check(gScriptMessagePanel.subtitle=="First question"&&gScriptMessagePanel.visible&&!named.PendingScriptMessageCount(),"restore replaces stale panel with one canonical prompt");
    UpdateFo3ScriptMessage(3.4,0,true,false,true);Check(gScriptMessagePanel.visible,"held restore A does not answer");
    UpdateFo3ScriptMessage(3.5,0,false,false,true);UpdateFo3ScriptMessage(3.6,0,true,false,true);Check(!gScriptMessagePanel.visible,"restored question accepts fresh answer");std::remove(menuSave.c_str());

    auto collectible=c;collectible.initial.baseHealth=100;collectible.initial.special.fill(5);
    collectible.items[100].script=102;collectible.items[100].questItem=true;
    collectible.eventBaseScripts[100]=102;
    collectible.pipboy.scripts[102].source=
        "Begin OnActivate\nif IsActionRef player == 1\nPlayer.ModAv Strength 1\nActivate\n"
        "ModPCMiscStat \"Bobbleheads Found\", 1\nendif\nEnd";
    collectible.eventPrograms[102]=fo3script::ParseEvents(collectible.pipboy.scripts[102]);
    gPlayerSession=std::make_unique<fo3player::Session>(collectible);
    gObjects={GpuObject{}};gObjects.front().baseRecordType="MISC";
    auto& collector=gPlayerSession->player;
    Check(query()&&t.pickup&&t.allowed&&std::string(t.prompt.data())=="Take Authored Item","scripted collectible is a Take target");
    activate();
    Check(collector.IsCollected(10)&&collector.ItemCount(100)==3&&collector.Snapshot().special[0]==6&&
          collector.Snapshot().pipboy.bobbleheadsFound==1,"A runs native pickup and script effects together");
    Check(!CollectFo3WorldReference(10)&&collector.Snapshot().pipboy.bobbleheadsFound==1,"collected item cannot repeat its script");
    auto switches=c;switches.references[10].base=700;switches.activatorBases.insert(700);
    switches.eventBaseNames[700]="Switch";switches.activationChildren[10].push_back({20,.5f});
    gPlayerSession=std::make_unique<fo3player::Session>(switches);
    gObjects={GpuObject{}};gObjects.front().baseFormId=700;gObjects.front().baseRecordType="ACTI";
    Check(query()&&t.scripted&&t.allowed&&!t.pickup&&std::string(t.prompt.data())=="Activate Switch","native activation-parent switch is targetable without SCRI");
    activate();fo3script::Action activation;
    Check(gPlayerSession->player.PollScriptAction(activation)&&activation.kind==fo3script::ActionKind::ActivationParents&&activation.reference==10,"A commits native switch activation");
    std::cout << "Interaction runtime tests passed\n";
    return 0;
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
