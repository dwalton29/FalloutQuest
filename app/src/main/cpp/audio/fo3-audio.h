#pragma once
#include "pipboy/fo3-radio-runtime.h"
#include "fo3-audio-catalog.h"
#include <cstdint>
#include <array>
#include <jni.h>
#include <memory>
#include <string>
#include "fo3-dialogue-face.h"
namespace fo3audio {
void UpdateListener(Listener listener);
// Catalog outlives the audio worker (application session). Mutations are copied
// into bounded queue messages; worker never reads mutable Player state.
// Token-isolated actor speech. Completion includes asset/decode failures; no timers.
void Dialogue(const std::string& request,uint32_t token);
void DialogueStop();
void ScriptDialogue(const std::string& request,uint32_t token,unsigned lane,bool intercom);
void StopDialogueLane(unsigned lane);
uint64_t TakeDialogueLane(unsigned lane);
void DialogueGain(float gain);
uint64_t DialogueCompletion();
void DialogueDone(uint32_t token,bool success);
DialogueFaceSample DialogueFace(uint32_t token);
void Radio(uint32_t transmitter, std::shared_ptr<const fo3pipdata::Definitions> definitions,
           const fo3pipdata::SessionState &state);
uint32_t TakeFinishedNote();
uint32_t Note(uint32_t note, const std::vector<std::string> &paths);
void RadioState(const fo3pipdata::SessionState &state);
void RadioConversation(uint32_t transmitter,uint32_t topic,const fo3pipdata::SessionState& state);
uint32_t PlayingNote();
void BroadcastDone(int channel, uint32_t generation);
void Start(JavaVM *vm, jobject activity);
void Shutdown();
inline constexpr uint32_t TitleCell=0xfffffffeu;
inline constexpr uint32_t DeathCell=0xfffffffdu;
void Context(uint32_t cell, bool focused, bool combat=false);
void Movie(uint8_t flags); // World mute/music pause; zero restores ordinary audio.
void Volumes(const std::array<float,4>& values);
void Pickup(uint32_t base);
void Open(uint32_t base);
void Close(uint32_t base);
void Scroll();
void SoundEvent(uint32_t soundForm);
void VoiceEffect(const std::string& request);
void Gunshot(uint32_t form,float distance,float pan);
void SoundAt(uint32_t soundForm,float distance,float pan);
void PreloadSound(uint32_t soundForm);
void PreloadSound(const std::string& editorId);
void MenuLoop(const std::string& editorId); // Dedicated UI loop, empty stops.
void NamedSound(const std::string &editorId);
void LoadingSound(const std::string& editorId);
void StopLoadingSound();
// Returns the original action index on a contact; -1 on frames without a step.
int AdvancePlayerFootsteps(float distance,float dt,bool enabled,bool sneaking=false);
void Footstep(uint32_t material,unsigned action);
} // namespace fo3audio
