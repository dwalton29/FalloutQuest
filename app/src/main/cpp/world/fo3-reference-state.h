#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>

namespace fo3world {
enum class ReferenceEnableState : uint8_t { Disabled, Enabled, Unavailable };
// Value-only scene-worker input. It owns its data and never references Player,
// mutable save state, scene objects, GL resources or a thread-local callback.
struct ReferenceStateSnapshot {
  uint64_t revision=0;
  std::unordered_map<uint32_t,ReferenceEnableState> states;
  std::unordered_map<uint32_t,std::string> modelOverrides;
  std::unordered_map<uint32_t,uint8_t> modelStages;
  uint64_t damageModelRevision=0;
  const std::string& Model(uint32_t reference,const std::string& original) const {
    const auto found=modelOverrides.find(reference);
    return found==modelOverrides.end()?original:found->second;
  }
  int ModelStage(uint32_t reference) const {
    const auto found=modelStages.find(reference);
    return found==modelStages.end()?-1:found->second;
  }
  bool Enabled(uint32_t reference,bool authoredEnabled) const {
    const auto found=states.find(reference);
    return found==states.end()?authoredEnabled:found->second==ReferenceEnableState::Enabled;
  }
};
} // namespace fo3world
