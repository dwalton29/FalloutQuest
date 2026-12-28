// One resident NPC-to-NPC HELLO response sequence, with original INFO results.
// Uses the existing
// dialogue voice channel only when the player dialogue owns nothing.
// No inferred quest results, generated words or synthetic animation assets.
namespace {
struct Q230NpcChatSession {
  uint32_t speaker=0,listener=0,info=0,package=0,token=0,serial=0;
  double began=0;
  bool Active()const{return speaker&&listener&&token;}
};
Q230NpcChatSession gQ230NpcChat;
fo3dialogue::Session gQ230AuthoredNpcChat;
fo3dialogue::Panel gAmbientSubtitle;
void SetAmbientSubtitle(const std::string& text){
  gAmbientSubtitle.visible=!text.empty();
  gAmbientSubtitle.subtitle=text;
  ++gAmbientSubtitle.revision;
}
}
static fo3dialogue::Context Q230ChatContext(const Q230ActorVisual& speaker,
                                           const Q230ActorVisual& listener){
  fo3dialogue::Context ctx;ctx.player=&gPlayerSession->player;
  const auto a=Q240GamePosition(speaker),b=Q240GamePosition(listener);
  ctx.speaker={speaker.source.refFormId,speaker.source.baseFormId,
    gCurrentCellFormId,gExteriorWorldspaceQ1890,speaker.aiPackage,
    a[0],a[1],a[2],false,speaker.runtime.packageKnown};
  ctx.target={listener.source.refFormId,listener.source.baseFormId,
    gCurrentCellFormId,gExteriorWorldspaceQ1890,listener.aiPackage,
    b[0],b[1],b[2],false,listener.runtime.packageKnown};
  return ctx;
}
static uint32_t Q230HelloTopic(){
  for(const auto& topic:gPlayerSession->player.Definitions().pipboy.dialogueTopics)if(topic.second.editor=="HELLO"&&topic.second.type==1)return topic.first;
  return 0;
}
static void Q230PrepareNpcChat(fo3dialogue::Session& session){
  ConfigureFo3DialogueSession(session);
}
static bool Q230ChatEligible(const Q230ActorVisual& initiator,uint32_t reference,uint32_t package) {
  if(!gPlayerSession||gPlayerSession->saveBlocked||IsFo3LoadingVisible())return false;
  const auto& definitions=gPlayerSession->player.Definitions().pipboy;
  const auto definition=definitions.packages.find(package);
  const bool say=definition!=definitions.packages.end()&&definition->second.dialogueType==1;
  if(say){
    if(!definition->second.dialogueValid)return false;
    const auto completed=gPlayerSession->player.Snapshot().actorPackageEvents.find(initiator.source.refFormId);
    if(completed!=gPlayerSession->player.Snapshot().actorPackageEvents.end()&&completed->second==std::make_pair(package,true))return false;
    if(!initiator.runtime.CanTalk())return false;
    auto context=DialogueContext(initiator);context.talking=true;context.speaker.package=package;context.speaker.packageKnown=true;
    if(reference!=fo3player::PlayerRef){const auto* partner=DialogueActor(reference);if(!partner||partner->runtime.offScene||!partner->runtime.Alive())return false;context=Q230ChatContext(initiator,*partner);context.talking=true;}
    fo3dialogue::Session candidate;Q230PrepareNpcChat(candidate);
    return candidate.Resolve(definition->second.dialogueTopic?definition->second.dialogueTopic:Q230HelloTopic(),context)!=nullptr;
  }
  if(definition!=definitions.packages.end()&&definition->second.dialogueTopic){
    if(definition->second.dialogueType!=0||!definition->second.dialogueValid||!initiator.runtime.CanTalk())return false;
    const auto completed=gPlayerSession->player.Snapshot().actorPackageEvents.find(initiator.source.refFormId);
    if(completed!=gPlayerSession->player.Snapshot().actorPackageEvents.end()&&completed->second==std::make_pair(package,true))return false;
    auto context=DialogueContext(initiator);context.talking=true;context.speaker.package=package;context.speaker.packageKnown=true;
    if(!fo3dialogue::ReferenceContext(gPlayerSession->player,reference,context.target))return false;
    if(reference!=fo3player::PlayerRef&&!context.target.proxy){const auto* partner=DialogueActor(reference);if(!partner||partner->runtime.offScene||!partner->runtime.CanTalk())return false;}
    fo3dialogue::Session candidate;Q230PrepareNpcChat(candidate);return candidate.Resolve(definition->second.dialogueTopic,context)!=nullptr;
  }
  if(reference==fo3player::PlayerRef){
    if(!initiator.runtime.CanTalk()||(initiator.source.creature&&!(initiator.source.actorBaseFlags&0x200000u))||
       gPlayerSession->player.ActorHealth(initiator.source.refFormId)<=0)return false;
    if(!package&&initiator.runtime.furniture.Active())return false;
    auto context=DialogueContext(initiator);
    if(package){context.speaker.package=package;context.speaker.packageKnown=true;}
    fo3dialogue::Session candidate;Q230PrepareNpcChat(candidate);
    return candidate.CanStart(context);
  }
  const auto* partner=DialogueActor(reference);
  if(!partner||partner->runtime.offScene||!partner->runtime.CanTalk()||
     partner->runtime.dialogue||
     partner->runtime.activity==fo3npc::Activity::Combat||
     !initiator.runtime.CanTalk()||(!package&&initiator.runtime.furniture.Active())||
     partner->rigs.empty()||initiator.rigs.empty())return false;
  auto context=Q230ChatContext(initiator,*partner);context.talking=true;
  if(package){context.speaker.package=package;context.speaker.packageKnown=true;}
  fo3dialogue::Session candidate;Q230PrepareNpcChat(candidate);
  return candidate.Resolve(Q230HelloTopic(),context)!=nullptr;
}
static void Q230ChatStop(const char* reason) {
  if(!gQ230NpcChat.Active())return;
  SetAmbientSubtitle({});
  gQ230AuthoredNpcChat.End(reason);
  const auto speaker=gQ230NpcChat.speaker,listener=gQ230NpcChat.listener;
  if(auto* actor=DialogueActor(speaker)){
    actor->runtime.EndDialogue();
    actor->runtime.packageRetryAfter[gQ230NpcChat.package]=gDialogueTime+6.;
    actor->lastFrame=UINT64_MAX;
  }
  if(auto* actor=DialogueActor(listener)){
    actor->runtime.EndDialogue();actor->lastFrame=UINT64_MAX;
  }
  fo3audio::DialogueStop();
  Q6H_LOGI("NPC CHAT END speaker=%08X listener=%08X info=%08X reason=%s",
     speaker,listener,gQ230NpcChat.info,reason);
  const uint32_t serial=gQ230NpcChat.serial;
  gQ230NpcChat={};gQ230NpcChat.serial=serial;
}
static bool Q230ChatBegin(uint32_t speaker,uint32_t listener,double now) {
  if(gQ230NpcChat.Active()||!gPlayerSession||gDialogue.Active()||Fo3PipboyFocus())return false;
  auto* initiator=DialogueActor(speaker);
  if(initiator){const auto& definitions=gPlayerSession->player.Definitions().pipboy;const auto definition=definitions.packages.find(initiator->aiPackage);
    if(definition!=definitions.packages.end()&&(definition->second.dialogueType==1||definition->second.dialogueTopic)){
      if(!Q230ChatEligible(*initiator,listener,initiator->aiPackage))return false;
      if(listener==fo3player::PlayerRef&&definition->second.dialogueType==0)
        return StartFo3Dialogue(speaker,definition->second.dialogueTopic);
      const bool say=definition->second.dialogueType==1;
      if(!say&&gPlayerSession->player.AnyScriptActorTalking())return false;
      if(gPlayerSession->player.ScriptActorTalking(speaker))return false;
      return gPlayerSession->player.QueueScriptSpeech(speaker,definition->second.dialogueTopic?definition->second.dialogueTopic:Q230HelloTopic(),listener,!say,say&&listener==fo3player::PlayerRef,initiator->aiPackage);
    }
  }
  if(gPlayerSession->player.AnyScriptActorTalking())return false;
  if(listener==fo3player::PlayerRef){
    auto* actor=DialogueActor(speaker);
    if(!actor||actor->runtime.furniture.Active()||!Q230ChatEligible(*actor,listener,actor->aiPackage)||
       !StartFo3Dialogue(speaker,0,fo3dialogue::GreetingInitiator::Actor))return false;
    const auto& scripted=gPlayerSession->player.Snapshot().scriptPackages;
    const auto list=scripted.find(speaker);
    if(list!=scripted.end()&&std::find(list->second.begin(),list->second.end(),actor->aiPackage)!=list->second.end())
      gPlayerSession->player.ScriptPackage(speaker,actor->aiPackage,false);
    return true;
  }
  auto* a=DialogueActor(speaker);auto* b=DialogueActor(listener);
  if(!a||!b||!Q230ChatEligible(*a,listener))return false;
  auto context=Q230ChatContext(*a,*b);context.talking=true;
  Q230PrepareNpcChat(gQ230AuthoredNpcChat);
  if(!gQ230AuthoredNpcChat.StartTopic(Q230HelloTopic(),context,gPlayerSession->player))return false;
  const uint32_t serial=(gQ230NpcChat.serial+1u)&0xffffu;
  const uint32_t token=0x20000000u|serial;
  if(!a->runtime.CanTalk()||!b->runtime.CanTalk())return false;
  a->runtime.BeginDialogue();b->runtime.BeginDialogue();
  if(!a->runtime.dialogue||!b->runtime.dialogue){
    a->runtime.EndDialogue();b->runtime.EndDialogue();return false;
  }
  a->runtime.speaking=true;b->runtime.speaking=false;
  a->lastFrame=b->lastFrame=UINT64_MAX;
  gQ230NpcChat={speaker,listener,gQ230AuthoredNpcChat.info,a->aiPackage,token,serial,now};
  Q6H_LOGI("NPC CHAT BEGIN speaker=%08X listener=%08X package=%08X info=%08X token=%u text=%s",
    speaker,listener,a->aiPackage,gQ230AuthoredNpcChat.info,token,gQ230AuthoredNpcChat.Subtitle(gPlayerSession->player.Definitions().pipboy).c_str());
  fo3audio::DialogueGain(.7f);
  SetAmbientSubtitle(gQ230AuthoredNpcChat.Subtitle(gPlayerSession->player.Definitions().pipboy));
  fo3audio::Dialogue(gQ230AuthoredNpcChat.Audio(gPlayerSession->player.Definitions().pipboy),token);
  return true;
}
static void Q230ChatTick(double now) {
  static double nextScan=0,nextRemark=0;
  static std::unordered_map<uint32_t,double> greeted;
  if(!gQ230NpcChat.Active()){
    if(now<nextScan)return;nextScan=now+.5;
    if(now<nextRemark||!gPlayerSession||gPlayerSession->saveBlocked||gDialogue.Active()||
       gPlayerSession->player.AnyScriptActorTalking()||IsFo3LoadingVisible()||Fo3PipboyFocus())return;
    for(auto& actor:gQ230NpcActors){
      const auto ref=actor.source.refFormId;
      if(actor.runtime.offScene||!actor.runtime.CanTalk()||actor.runtime.dialogue||actor.rigs.empty()||
         actor.runtime.activity==fo3npc::Activity::Combat)continue;
      const float distance=std::hypot(actor.runtime.position[0]-gQ210Head[0],actor.runtime.position[2]-gQ210Head[2]);
      if(distance>2.5f||now<greeted[ref])continue;
      if(HasFo3InteractionOccluder(gQ210Head[0],gQ210Head[1],gQ210Head[2],
          actor.runtime.position[0]-gQ210Head[0],actor.runtime.position[1]+1-gQ210Head[1],
          actor.runtime.position[2]-gQ210Head[2],1,ref))continue;
      auto line=fo3npcchat::SelectHello(gPlayerSession->player.Definitions().pipboy,
        gPlayerSession->player,DialogueContext(actor));
      greeted[ref]=now+30;
      if(!line.Valid())continue;
      const uint32_t serial=(gQ230NpcChat.serial+1u)&0xffffu;
      gQ230NpcChat={ref,0x14,line.info,actor.aiPackage,0x20000000u|serial,serial,now};
      nextRemark=now+8;fo3audio::DialogueGain(1.f/std::max(1.f,distance*.5f));
      SetAmbientSubtitle(line.subtitle);
      fo3audio::Dialogue(line.audio,gQ230NpcChat.token);return;
    }
    return;
  }
  if(gQ230NpcChat.listener==0x14){
    const auto* speaker=DialogueActor(gQ230NpcChat.speaker);
    const auto done=fo3audio::DialogueCompletion();
    if(!speaker||!gPlayerSession||gDialogue.Active()||IsFo3LoadingVisible()||Fo3PipboyFocus()||
       speaker->runtime.activity==fo3npc::Activity::Combat||!speaker->runtime.Alive()||
       now-gQ230NpcChat.began>30||(done&&uint32_t(done>>1)==gQ230NpcChat.token))Q230ChatStop("ambient completion/interruption");
    return;
  }
  auto* a=DialogueActor(gQ230NpcChat.speaker);
  auto* b=DialogueActor(gQ230NpcChat.listener);
  if(!gPlayerSession||gPlayerSession->saveBlocked||IsFo3LoadingVisible()||
     Fo3PipboyFocus()||gDialogue.Active()||!a||!b||!a->runtime.dialogue||
     !b->runtime.dialogue||!a->runtime.Alive()||!b->runtime.Alive()||
     !a->runtime.CanTalk()||!b->runtime.CanTalk()||
     a->runtime.activity==fo3npc::Activity::Combat||
     b->runtime.activity==fo3npc::Activity::Combat||a->runtime.offScene||
     b->runtime.offScene){
    Q230ChatStop("actor/state interruption");return;
  }
  const float dx=a->runtime.position[0]-b->runtime.position[0],
              dz=a->runtime.position[2]-b->runtime.position[2];
  if(std::hypot(dx,dz)>fo3npc::DialoguePolicy::LeaveRange||
     now-gQ230NpcChat.began>30.){
    Q230ChatStop("separation/audio timeout");return;
  }
  Q230DialogueResponseAnimation(*a,gQ230AuthoredNpcChat);
  auto context=Q230ChatContext(*a,*b);context.talking=true;
  bool advanced=false;
  if(gQ230AuthoredNpcChat.phase==fo3dialogue::Phase::Results){
    advanced=gQ230AuthoredNpcChat.ResumeResults(context,gPlayerSession->player);
    if(gQ230AuthoredNpcChat.phase==fo3dialogue::Phase::Results)return;
  }else{
    const uint64_t done=fo3audio::DialogueCompletion();
    if(!done||uint32_t(done>>1)!=gQ230NpcChat.token)return;
    if(!(done&1u)){Q230ChatStop("voice unavailable");return;}
    advanced=gQ230AuthoredNpcChat.AudioDone(gQ230AuthoredNpcChat.audioToken,true,context,gPlayerSession->player);
    if(gQ230AuthoredNpcChat.phase==fo3dialogue::Phase::Results)return;
  }
  if(advanced){
    gQ230NpcChat.token=0x20000000u|((++gQ230NpcChat.serial)&0xffffu);
    SetAmbientSubtitle(gQ230AuthoredNpcChat.Subtitle(gPlayerSession->player.Definitions().pipboy));
    fo3audio::Dialogue(gQ230AuthoredNpcChat.Audio(gPlayerSession->player.Definitions().pipboy),gQ230NpcChat.token);return;
  }
  FlushFo3PlayerState();Q230ChatStop("authored audio and INFO results completed");
}
static bool Q230ChatSpeaking(uint32_t reference) {
  return gQ230NpcChat.Active()&&gQ230NpcChat.speaker==reference;
}
static fo3face::Weights Q230ChatWeights(uint32_t reference) {
  fo3face::Weights result{};
  if(!Q230ChatSpeaking(reference))return result;
  auto face=fo3audio::DialogueFace(gQ230NpcChat.token);
  if(face.lip)result=fo3face::Sample(*face.lip,face.seconds);
  return result;
}
static bool Q230ChatLook(uint32_t reference,std::array<float,3>& position) {
  if(!gQ230NpcChat.Active())return false;
  const uint32_t partner=reference==gQ230NpcChat.speaker?gQ230NpcChat.listener:
                         reference==gQ230NpcChat.listener?gQ230NpcChat.speaker:0;
  auto* target=partner?DialogueActor(partner):nullptr;
  if(!target)return false;
  position=target->runtime.position;return true;
}
