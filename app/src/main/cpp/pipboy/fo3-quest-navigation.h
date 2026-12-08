#pragma once
#include <algorithm>
#include <cmath>
#include "player/fo3-player-state.h"
#include "dialogue/fo3-dialogue-conditions.h"
#include "fo3-map-runtime.h"
namespace fo3pipdata {
// The Dupont exterior contains two streets separated by impassable rubble.
// MQ02 selects the station gate for the whole worldspace. On the GNR side,
// guide the player to the north entrance of the connecting car tunnel first.
inline uint32_t MuseumApproachMarker(const fo3player::Player& player,const Location& pc,
                                     const Quest& quest,uint32_t objective,uint32_t reference){
  constexpr uint32_t stationGate=0x0001B89D,northTunnelDoor=0x00033CB1;
  if(reference!=stationGate||objective!=10||quest.editor!="MQ02")return reference;
  const auto& placements=player.Definitions().pipboy.targets;
  const auto tunnel=placements.find(northTunnelDoor);
  const auto& gate=placements.at(stationGate);
  if(tunnel==placements.end()||!pc.world||pc.world!=gate.world)return reference;
  const auto& door=tunnel->second;
  if(door.world!=pc.world||!door.teleportRef)return reference;
  if(std::hypot(pc.x-door.x,pc.y-door.y)>=std::hypot(pc.x-gate.x,pc.y-gate.y))return reference;
  bool disabled=false;
  std::string error;
  if(!player.ReferenceDisabled(northTunnelDoor,disabled,error)||disabled||player.GetLock(northTunnelDoor).locked)return reference;
  return northTunnelDoor;
}
inline std::vector<uint32_t> NavigationTargets(const fo3player::Player& player,std::unordered_map<uint32_t,bool>* ignoresLocks=nullptr){
  std::vector<uint32_t> out;const auto& d=player.Definitions().pipboy;const auto& state=player.Snapshot().pipboy;
  const auto saved=state.quests.find(state.selectedQuest);if(saved==state.quests.end()||saved->second.status!=Completion::Active)return out;
  const auto quest=d.quests.find(saved->first);if(quest==d.quests.end())return out;
  Location pc;if(!player.ScriptReferenceLocation(fo3player::PlayerRef,pc))return out;
  fo3dialogue::Context ctx;ctx.player=&player;ctx.speaker={fo3player::PlayerRef,fo3player::PlayerBase,pc.cell,pc.world,0,pc.x,pc.y,player.ScriptPlayerHeight(),false,false};
  for(const auto& row:saved->second.objectives){if(!row.second.displayed||row.second.status!=Completion::Active)continue;const auto objective=quest->second.objectives.find(row.first);if(objective==quest->second.objectives.end())continue;
    const auto& def=objective->second;
    if(def.targetItems.empty()){if(!def.conditionalTargets)for(auto id:def.targets)if(d.targets.count(id))out.push_back(id);continue;}
    for(const auto& target:def.targetItems){const auto placed=d.targets.find(target.reference);if(placed==d.targets.end())continue;
      const auto& p=placed->second;ctx.target={target.reference,p.base,p.cell,p.world,0,p.x,p.y,p.z,false,false};std::string error;
      if(fo3dialogue::Conditions(target.conditions,ctx,error)&&error.empty()){
        const auto marker=MuseumApproachMarker(player,pc,quest->second,row.first,target.reference);
        out.push_back(marker);
        if(ignoresLocks)(*ignoresLocks)[marker]|=!target.metadata.empty()&&(target.metadata[0]&1u);
      }
    }
  }
  std::sort(out.begin(),out.end());out.erase(std::unique(out.begin(),out.end()),out.end());return out;
}
}
