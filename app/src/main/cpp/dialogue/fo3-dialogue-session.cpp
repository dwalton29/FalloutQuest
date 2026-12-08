#include "fo3-dialogue-session.h"
#include "fo3-dialogue-selection.h"
#include "fo3-dialogue-info-policy.h"
#include <algorithm>
#include <cstdio>
#include <cmath>
namespace fo3dialogue {
static std::string Id(uint32_t id){char b[16];std::snprintf(b,sizeof(b),"%08X",id);return b;}
static bool GoodbyeTopic(const fo3pipdata::Definitions& d,uint32_t topic){
  const auto found=d.dialogueTopics.find(topic);return found!=d.dialogueTopics.end()&&found->second.editor=="GOODBYE";
}
static constexpr const char* SpeechDifficulty[]={"VeryEasy","Easy","Average","Hard","VeryHard"};
static float SpeechSetting(const fo3pipdata::Definitions& d,const std::string& name,float fallback){
  const auto setting=d.speechSettings.find(name);
  return setting==d.speechSettings.end()?fallback:setting->second;
}
static float SpeechChance(const fo3pipdata::Info& info,const Context& ctx){
  const auto& p=*ctx.player;const auto& d=p.Definitions().pipboy;
  const auto setting=[&](const char* name,float fallback){return SpeechSetting(d,name,fallback);};
  const auto* traits=p.ActorCategory(ctx.speaker.reference,1);
  const auto* ai=p.ActorCategory(ctx.speaker.reference,8);
  const float responsibility=ai&&ai->aiData.size()>3?ai->aiData[3]:50.f;
  float disposition=traits?traits->disposition:0.f;
  if(const auto delta=p.Snapshot().actorDispositionModifiers.find(ctx.speaker.reference);
     delta!=p.Snapshot().actorDispositionModifiers.end())disposition+=delta->second;
  const float charisma=(p.EffectiveSpecial(3)-setting("fDispTargetCharOffset",5))*setting("fDispTargetCharMult",10)+setting("fDispTargetCharBase",0);
  const float karma=(responsibility*setting("fDispActorRespMult",1)+setting("fDispActorRespBase",-50))*
    (p.Snapshot().karma*setting("fDispTargetKarmaMult",.002f));
  const float drawn=ctx.weaponDrawn?setting("fDispTargetWeaponBase",-10):0;
  const float reaction=1+(disposition+charisma+karma+drawn-setting("fSpeechChallengeDispositionBase",30))*
    setting("fSpeechChallengeDispositionMultiplier",1)/100;
  const float skill=1+(p.EffectiveSkill(size_t(fo3player::Skill::Speech))-setting("fSpeechChallengeSpeechBase",50))*
    setting("fSpeechChallengeMultiplier",2)/100;
  const auto tier=info.challengeValue-1;
  constexpr float difficulty[]={10,40,55,70,80};
  const float penalty=SpeechSetting(d,std::string("iSpeechChallengeDifficulty")+SpeechDifficulty[tier],difficulty[tier]);
  const float chance=std::clamp(std::max(0.f,reaction)*std::max(0.f,skill)*(100-penalty)/100,0.f,1.f);
  return chance>=setting("fSpeechAutoSuccessThreshold",.9f)?1.f:chance;
}
const fo3pipdata::Info* Session::Current(const fo3pipdata::Definitions& d)const {
  auto t=d.topics.find(topic);if(t==d.topics.end())return nullptr;
  for(auto& i:t->second)if(i.id==info)return &i;
  return nullptr;
}
bool Session::Eligible(const fo3pipdata::Info& i,const Context& ctx)const {
  return EligibleInfo(i,ctx,diagnostic,previewReferences);
}
const fo3pipdata::Info* Session::Resolve(uint32_t id,const Context& ctx,bool draw)const {
  return ResolveTopicInfo(id,ctx,[&](const auto& info){return Eligible(info,ctx);},draw?&random:nullptr);
}
const fo3pipdata::Info* Session::ResolveChoice(uint32_t id,const Context& ctx,bool draw)const {
  return ResolveTopicInfo(id,ctx,[&](const auto& info){return EligibleInfo(info,ctx,diagnostic,previewReferences,true);},draw?&random:nullptr);
}
bool Session::CanStart(const Context& ctx)const {
  if(!ctx.player||ctx.speaker.proxy||ctx.player->ActorHealth(ctx.speaker.reference)<=0||ctx.speaker.combat)return false;
  for(auto t:ctx.player->Definitions().pipboy.greetings)if(Resolve(t,ctx))return true;
  return false;
}
bool Session::CanActivate(const Context& ctx)const {
  if(!ctx.player)return false;
  if(!ctx.player->HasReferenceEvent(ctx.speaker.reference,"OnActivate"))return CanStart(ctx);
  bool requestsTalk=false;std::string error;
  auto plan=ctx.player->PrepareActorActivation(ctx.speaker.reference,ctx.target.reference,requestsTalk,error);
  if(!plan||!requestsTalk)return false;
  if(plan->HasReferenceChanges()&&(!previewReferences||!previewReferences(*ctx.player,*plan,error)))return false;
  Context activated=ctx;activated.player=plan->CandidatePlayer();
  return CanStart(activated);
}
static bool ScriptSpeakerAlive(const Context& ctx,const fo3player::Player& p){
  const auto health=p.ActorHealth(ctx.speaker.reference);if(health>=0)return health>0;
  const auto& d=p.Definitions();const auto r=d.references.find(ctx.speaker.reference);
  const auto speaker=d.pipboy.dialogueActors.find(ctx.speaker.base);
  bool disabled=true;std::string error;
  return r!=d.references.end()&&r->second.valid&&r->second.base==ctx.speaker.base&&
      speaker!=d.pipboy.dialogueActors.end()&&speaker->second.talkingActivator&&
      p.ReferenceDisabled(ctx.speaker.reference,disabled,error)&&!disabled;
}
bool Session::StartTopic(uint32_t requested,const Context& ctx,fo3player::Player& p,bool conversation){
  if(Active()||!ctx.player||(conversation&&ctx.speaker.combat)||!ScriptSpeakerAlive(ctx,p))return false;
  scriptedTopic=true;linkedConversation=conversation;
  const auto* chosen=Resolve(requested,ctx,true);if(!chosen)return false;
  actor=ctx.speaker.reference;proxy=ctx.speaker.proxy;base=ctx.speaker.base;voice=p.ActorVoice(actor);if(!voice)voice=fo3pipdata::ActorVoice(p.Definitions().pipboy,base);
  return Enter(*chosen,ctx,p);
}
bool Session::StartSelectedTopic(uint32_t requested,uint32_t selected,const Context& ctx,fo3player::Player& p,bool conversation){
  if(Active()||!ctx.player||(conversation&&ctx.speaker.combat)||!ScriptSpeakerAlive(ctx,p))return false;
  const auto topic=p.Definitions().pipboy.topics.find(requested);if(topic==p.Definitions().pipboy.topics.end())return false;
  const auto chosen=std::find_if(topic->second.begin(),topic->second.end(),[&](const auto& i){return i.id==selected;});
  if(chosen==topic->second.end()||!SupportedInfoStructure(*chosen)||(chosen->flags&0x80)||(chosen->speaker&&chosen->speaker!=ctx.speaker.base))return false;
  // Conditions were bound transactionally at the original Say command, before
  // later script assignments. Revalidate result capability at audio admission.
  std::string error;auto plan=p.PrepareDialogueInfoTransaction(requested,selected,fo3player::DialogueScriptPhase::Both,error,ctx.speaker.reference);
  if(!plan||(plan->HasReferenceChanges()&&(!previewReferences||!previewReferences(p,*plan,error))))return false;
  scriptedTopic=true;linkedConversation=conversation;actor=ctx.speaker.reference;proxy=ctx.speaker.proxy;base=ctx.speaker.base;voice=p.ActorVoice(actor);if(!voice)voice=fo3pipdata::ActorVoice(p.Definitions().pipboy,base);
  return Enter(*chosen,ctx,p);
}
bool Session::Start(const Context& ctx,fo3player::Player& p,GreetingInitiator initiator) {
  scriptedTopic=false;
  if(Active()||!ctx.player||ctx.speaker.proxy||ctx.speaker.combat||p.ActorHealth(ctx.speaker.reference)<=0)return false;
  if(initiator==GreetingInitiator::Player&&p.HasReferenceEvent(ctx.speaker.reference,"OnActivate")){
    bool requestsTalk=false;std::string error;
    auto plan=p.PrepareActorActivation(ctx.speaker.reference,ctx.target.reference,requestsTalk,error);
    if(!plan){if(diagnostic)diagnostic("DIALOGUE ACTIVATION actor="+Id(ctx.speaker.reference)+" "+error);return false;}
    if(plan->HasReferenceChanges()){
      if(!publishReferences||!publishReferences(p,*plan,error))return false;
    }else if(!p.CommitScriptTransaction(*plan))return false;
    if(!requestsTalk)return false;
  }
  // OnActivate can change local variables used by the next GREETING. Resolve
  // against the resulting state, not the pre-activation eligibility snapshot.
  if(!CanStart(ctx))return false;
  interruption.clear();const float dx=ctx.speaker.x-ctx.target.x,dy=ctx.speaker.y-ctx.target.y,dz=ctx.speaker.z-ctx.target.z;
  startDistanceGameUnits=std::sqrt(dx*dx+dy*dy+dz*dz);
  startDistance=std::sqrt((ctx.speaker.x-ctx.target.x)*(ctx.speaker.x-ctx.target.x)+(ctx.speaker.y-ctx.target.y)*(ctx.speaker.y-ctx.target.y)+(ctx.speaker.z-ctx.target.z)*(ctx.speaker.z-ctx.target.z))/100.f;endReason.clear();
  actor=ctx.speaker.reference;proxy=ctx.speaker.proxy;base=ctx.speaker.base;voice=p.ActorVoice(actor);if(!voice)voice=fo3pipdata::ActorVoice(p.Definitions().pipboy,base);
  for(auto t:p.Definitions().pipboy.greetings)if(auto i=Resolve(t,ctx,true))return Enter(*i,ctx,p);
  return false;
}
bool Session::Execute(const fo3pipdata::Info& i,fo3player::DialogueScriptPhase phase,fo3player::Player& p,std::string& error) {
  auto plan=p.PrepareDialogueInfoTransaction(i.topic,i.id,phase,error,actor,fo3player::ScriptProgramCapture::EnteredPrograms);
  if(!plan)return false;
  if(plan->HasReferenceChanges()){
    if(publishReferences&&publishReferences(p,*plan,error))return true;
    // A rejected scene queue may already have rolled its logical commit back.
    // Deferred preparation needs a fresh candidate bound to that restored state.
    if(!p.CanCommitScriptTransaction(*plan)){
      plan=p.PrepareDialogueInfoTransaction(i.topic,i.id,phase,error,actor,fo3player::ScriptProgramCapture::EnteredPrograms);
      if(!plan)return false;
    }
    if(phase==fo3player::DialogueScriptPhase::End&&deferEndResult&&endResultStatus){
      if(readyForEndResult&&!readyForEndResult()){this->phase=Phase::Results;return false;}
      this->phase=Phase::Results;
      resultTicket=deferEndResult(std::move(plan),error);
      if(resultTicket)return false;
      this->phase=Phase::Speaking;
    }
    error="world mutation requires resident coordinator";return false;
  }
  if(p.CommitScriptTransaction(*plan))return true;
  error="dialogue transaction changed before publication";return false;
}
bool Session::Enter(const fo3pipdata::Info& i,const Context&,fo3player::Player& p) {
  infoCompleted=false;
  std::string error;if(!Execute(i,fo3player::DialogueScriptPhase::Begin,p,error)){if(diagnostic)diagnostic("DIALOGUE UNSUPPORTED SCRIPT info="+Id(i.id)+" "+error);End("result rejected");return false;}
  if(diagnostic&&!i.begin.source.empty())diagnostic("DIALOGUE RESULT info="+Id(i.id)+" phase=begin");
  topic=i.topic;info=i.id;response=selected=0;choices.clear();phase=Phase::Speaking;++audioToken;
  if(diagnostic)diagnostic("DIALOGUE INFO actor="+Id(actor)+" base="+Id(base)+" topic="+Id(topic)+" info="+Id(info)+" voice="+Id(voice));
  return true;
}
bool Session::Choose(size_t index,const Context& ctx,fo3player::Player& p) {
  if(phase!=Phase::Choices||index>=choices.size())return false;
  const auto& choice=choices[index];
  const auto t=choice.topic;
  if(GoodbyeTopic(p.Definitions().pipboy,t)){
    const auto& replies=p.Definitions().pipboy.topics.at(t);
    for(const auto& reply:replies)
      if(reply.id==choice.info&&Eligible(reply,ctx))return Enter(reply,ctx,p);
    return false;
  }
  auto i=ResolveChoice(t,ctx,true);if(!i)return false;
  if(diagnostic)diagnostic("DIALOGUE CHOICE actor="+Id(actor)+" topic="+Id(t)+" index="+std::to_string(index));
  if(i->flags&0x80){
    const auto& d=p.Definitions().pipboy;
    const float chance=SpeechChance(*i,ctx);
    const bool success=std::generate_canonical<float,24>(random)<chance;
    const auto failure=d.formNames.find("speechchallengefailure");
    const auto* answer=success?i:nullptr;
    if(!success&&failure!=d.formNames.end()){
      answer=ResolveTopicInfo(failure->second,ctx,[&](const auto& candidate){
        return candidate.quest==i->quest&&Eligible(candidate,ctx);
      },&random);
      if(!answer)answer=Resolve(failure->second,ctx,true);
    }
    if(answer&&!Enter(*answer,ctx,p))return false;
    p.RecordDialogue(actor,i->id,{});
    if(success){
      constexpr float xp[]={5,10,20,30,50};
      const auto tier=i->challengeValue-1;
      const float reward=SpeechSetting(d,std::string("iXPRewardSpeechChallenge")+SpeechDifficulty[tier],xp[tier]);
      if(reward>0&&reward<=1000000)p.RewardExperience(uint32_t(reward));
    }else if(!answer)BuildChoices(ctx);
    return true;
  }
  return Enter(*i,ctx,p);
}
bool Session::RequestGoodbye(const Context& ctx,fo3player::Player& p){
  if(!Active()||scriptedTopic)return false;
  // A pending result still owns this dialogue. Repeated exit input must not
  // drop its transaction, or restart an already speaking farewell.
  if(phase==Phase::Results||GoodbyeTopic(p.Definitions().pipboy,topic))return true;
  if(phase==Phase::Choices){
    for(size_t index=0;index<choices.size();++index)
      if(GoodbyeTopic(p.Definitions().pipboy,choices[index].topic))return Choose(index,ctx,p);
  }
  const auto& names=p.Definitions().pipboy.formNames;
  const auto farewell=names.find("goodbye");
  if(farewell!=names.end())
    if(const auto* line=Resolve(farewell->second,ctx,true))return Enter(*line,ctx,p);
  return false;
}
void Session::BuildChoices(const Context& ctx) {
  choices.clear();const auto& d=ctx.player->Definitions().pipboy;auto i=Current(d);if(!i)return;
  auto topics=i->links;
  if(topics.empty()){
    topics=d.topLevelTopics;
    for(auto t:ctx.player->Snapshot().pipboy.knownTopics)topics.push_back(t);
    const auto farewell=d.formNames.find("goodbye");
    if(farewell!=d.formNames.end())topics.push_back(farewell->second);
  }
  std::unordered_set<uint32_t> seen;
  for(auto t:topics) {
    auto td=d.dialogueTopics.find(t);if(td==d.dialogueTopics.end()||!seen.insert(t).second)continue;
    const bool farewell=GoodbyeTopic(d,t);
    if(td->second.type!=0&&!farewell)continue;
    auto chosen=farewell?Resolve(t,ctx,true):ResolveChoice(t,ctx);if(!chosen)continue;
    const auto& text=chosen->prompt.empty()?td->second.text:chosen->prompt;
    if(text.empty())continue;
    if(chosen->flags&0x80){
      const auto chance=int(SpeechChance(*chosen,ctx)*100.f+.5f);
      const auto& speech=d.skills[size_t(fo3player::Skill::Speech)].name;
      choices.push_back({t,chosen->id,"["+(speech.empty()?std::string("Speech"):speech)+", "+std::to_string(chance)+"%] "+text});
    }else choices.push_back({t,chosen->id,text});
  }
  selected=0;
}
bool Session::AudioDone(uint32_t token,bool success,const Context& ctx,fo3player::Player& p) {
  if(phase!=Phase::Speaking||token!=audioToken)return false;
  if(!success&&diagnostic)diagnostic("DIALOGUE VOICE UNAVAILABLE actor="+Id(actor)+" info="+Id(info)+" response="+std::to_string(response)+" continuing without audio");
  auto i=Current(p.Definitions().pipboy);if(!i){End("INFO missing");return false;}
  if(++response<i->responses.size()){++audioToken;return true;}
  if(diagnostic)diagnostic("DIALOGUE TRANSITION info="+Id(i->id)+" stage=end-result");
  std::string error;if(!Execute(*i,fo3player::DialogueScriptPhase::End,p,error)){if(phase==Phase::Results)return true;if(diagnostic)diagnostic("DIALOGUE UNSUPPORTED SCRIPT info="+Id(i->id)+" "+error);End("end result rejected");return false;}
  if(diagnostic&&!i->end.source.empty())diagnostic("DIALOGUE RESULT info="+Id(i->id)+" phase=end");
  return FinishInfo(*i,ctx,p);
}
bool Session::ResumeResults(const Context& ctx,fo3player::Player& p){
  if(phase!=Phase::Results||!endResultStatus)return false;
  if(!resultTicket){
    if(readyForEndResult&&!readyForEndResult())return false;
    const auto* line=Current(p.Definitions().pipboy);if(!line){End("INFO missing while waiting for world resources");return false;}
    std::string error;
    if(Execute(*line,fo3player::DialogueScriptPhase::End,p,error))return FinishInfo(*line,ctx,p);
    if(!resultTicket){End("world result admission failed");return false;}
    return false;
  }
  const int status=endResultStatus(resultTicket);if(!status)return false;
  resultTicket=0;
  const auto* line=Current(p.Definitions().pipboy);if(!line){End("INFO missing after world result");return false;}
  if(status<0){
    std::string error;
    auto plan=recoverEndResult?p.PrepareDialogueInfoTransaction(
        line->topic,line->id,fo3player::DialogueScriptPhase::End,error,actor):nullptr;
    if(!plan||!recoverEndResult(p,*plan,error)){End("world result publication failed");return false;}
  }
  return FinishInfo(*line,ctx,p);
}
bool Session::FinishInfo(const fo3pipdata::Info& line,const Context& ctx,fo3player::Player& p){
  infoCompleted=true;
  const auto* i=&line;
  p.RecordDialogue(actor,(i->flags&4)?i->id:0,i->addedTopics,!scriptedTopic&&ctx.target.reference==fo3player::PlayerRef,(i->flags2&1u)?i->id:0);
  if(scriptedTopic){
    if(linkedConversation&&!(i->flags&1)&&!i->links.empty()){
      auto next=ctx;if(i->nextSpeaker==0)std::swap(next.speaker,next.target);
      if(next.speaker.reference!=fo3player::PlayerRef&&ScriptSpeakerAlive(next,p)){
        for(auto link:i->links)if(const auto* line=Resolve(link,next,true)){
          actor=next.speaker.reference;proxy=next.speaker.proxy;base=next.speaker.base;voice=p.ActorVoice(actor);if(!voice)voice=fo3pipdata::ActorVoice(p.Definitions().pipboy,base);
          return Enter(*line,next,p);
        }
      }
    }
    End("scripted INFO completed");return false;
  }
  if((i->flags&1)||GoodbyeTopic(p.Definitions().pipboy,i->topic)){End("authored goodbye");return false;}
  phase=Phase::Choices;BuildChoices(ctx);return false;
}
std::string Session::Audio(const fo3pipdata::Definitions& d)const {
  auto i=Current(d);if(phase!=Phase::Speaking||!i||response>=i->responses.size())return {};
  auto& r=i->responses[response];auto sound=d.sounds.find(r.sound);
  return sound!=d.sounds.end()?sound->second:fo3pipdata::VoicePath(d,*i,r,voice);
}
std::string Session::Subtitle(const fo3pipdata::Definitions& d)const {
  auto i=Current(d);return phase==Phase::Speaking&&i&&response<i->responses.size()?i->responses[response].text:"";
}
void Session::End(const std::string& reason) {
  if(Active()&&diagnostic)diagnostic("DIALOGUE END actor="+Id(actor)+" info="+Id(info)+" reason="+reason);
  resultTicket=0;linkedConversation=false;interruption=reason;phase=Phase::Inactive;actor=base=topic=info=voice=proxy=0;response=selected=0;choices.clear();++audioToken;
}
}
