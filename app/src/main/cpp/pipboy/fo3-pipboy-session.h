#pragma once
#include "fo3-pipboy-data.h"
namespace fo3pipdata {
enum class Completion : uint8_t { Active, Complete, Failed };
struct ObjectiveState {
  bool displayed = false;
  Completion status = Completion::Active;
};
struct QuestState {
  uint16_t stage = 0;
  bool running = true;
  bool announced = false; // First player-visible objective, independent of StartQuest.
  std::vector<std::pair<uint16_t,uint32_t>> journal;
  Completion status = Completion::Active;
  std::unordered_set<uint16_t> stages;
  std::unordered_map<uint32_t, ObjectiveState> objectives;
};
// The saved FormID names a root WRLD or an interior CELL. They share a
// namespace, so a local marker and its raw game coordinates fit the same save.
inline bool WaypointSpace(const Definitions& d,uint32_t id){
  auto cell=d.cellWorlds.find(id);
  return !id||d.worlds.count(id)||(cell!=d.cellWorlds.end()&&!cell->second);
}
struct Waypoint {
  uint32_t world = 0;
  Point point;
};
struct Location {
  uint32_t cell=0,world=0;
  float x=0,y=0,facing=0;
};
struct SessionState {
  std::unordered_map<uint32_t, uint8_t> perks;
  std::unordered_map<uint32_t, QuestState> quests;
  std::unordered_set<uint32_t> discovered;
  std::unordered_set<uint32_t> revealed,travelEnabled;
  bool fastTravelEnabled=true;
  Location lastExterior;
  Waypoint waypoint;
  uint32_t selectedQuest = 0, tunedRadio = 0;
  std::unordered_set<uint32_t> silentRadios;
  // Runtime-observed counters. Original General label comes from GMST/exe.
  uint32_t aidUsed = 0, bobbleheadsFound = 0;
  std::unordered_set<uint32_t> devoured;
  std::unordered_map<uint32_t,float> paralysis;
  uint32_t robotsDisabled=0,sandmanKills=0;
  std::unordered_set<uint32_t> readNotes,knownStations;
  std::array<uint32_t,8> hotkeys{};
  uint32_t stimpaksUsed=0,itemsRepaired=0;
  bool light=false;
  float radiation = 0;
  std::unordered_set<uint32_t> talkedActors, knownTopics;
  std::unordered_set<uint64_t> saidInfos; // actor reference + INFO (Say Once is per actor)
  std::unordered_map<uint64_t,float> dialogueVariables;
  std::unordered_map<uint64_t,uint32_t> referenceVariables;
  std::unordered_map<uint32_t,float> mutableGlobals;
};
void EncodeState(const SessionState &, std::vector<uint8_t> &);
bool DecodeState(SessionState &, const Definitions &, const uint8_t *, size_t,
                 std::string &);
} // namespace fo3pipdata
