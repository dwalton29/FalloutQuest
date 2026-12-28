#include "ui/interaction/fo3-item-notifications.h"
#include "player/fo3-stack-group.h"
#include "ui/chargen/fo3-name-entry.h"
#include "ui/chargen/fo3-special-book.h"
#include "ui/chargen/fo3-tag-skills.h"

#include "dialogue/fo3-dialogue-panel.h"
// The interaction test binary intentionally compiles without the headset
// level-up module. Production binds this pointer to its canonical menu state.
inline const bool* gFo3LevelUpFocusFlag=nullptr;
inline bool Fo3LevelUpFocus() {
    return gFo3LevelUpFocusFlag&&*gFo3LevelUpFocusFlag;
}
bool Fo3ScriptMessageFocus();
bool BeginFo3Lockpick(uint32_t reference);

bool IsFo3ReferenceEnabled(const fo3player::Player& player,uint32_t reference) {
    bool disabled=false;std::string error;
    return player.ReferenceDisabled(reference,disabled,error)&&!disabled;
}

void NotifyFo3ItemTransfer(uint32_t base,int32_t count) {
    const auto& catalog=gPlayerSession->player.Definitions();
    const auto item=catalog.items.find(base);
    if(item==catalog.items.end()) return;
    auto setting=[&](const char* key,const char* fallback) {
        const auto it=catalog.strings.find(key);
        return it==catalog.strings.end() ? std::string(fallback) : it->second;
    };
    fo3notify::Notifications().Enqueue(fo3notify::ItemText(item->second.name,count,
        setting("sAddItemtoInventory","added"),setting("sPlural","(s)")));
    fo3audio::Pickup(base);
    FlushFo3PlayerState();
    Q6H_LOGI("ITEM ADDED HUD: base=%08X count=%d queued=%zu",base,count,fo3notify::Notifications().Size());
}

// Render-thread transaction shared by A-button and physical shoulder release.
bool CollectFo3WorldReference(uint32_t reference) {
    if(Fo3ResidentFrameBlocked())return false;
    if(!gSceneReady || IsFo3LoadingVisible() || !gPlayerSession || gPlayerSession->saveBlocked) return false;
    auto& player=gPlayerSession->player;
    const bool scripted=player.CanActivatePlacedItem(reference);
    if(!scripted&&!player.CanPickup(reference)) return false;
    const auto ref=player.Definitions().references.at(reference);
    if(scripted){
        for(const auto& hand:gQ220Grab)if(hand.refFormId==reference)return false;
        std::string error;
        const auto result=DispatchFo3ScriptedActivation(reference,fo3player::PlayerRef,error);
        if(result!=fo3player::ScriptEventResult::Executed){
            if(result==fo3player::ScriptEventResult::Unsupported)
                Q6H_LOGW("SCRIPT ITEM ACTIVATE FAILED: ref=%08X reason=%s",reference,error.c_str());
            return false;
        }
        FlushFo3PlayerState();
        if(!player.IsCollected(reference)&&IsFo3ReferenceEnabled(player,reference))return false;
    }else if(!player.Pickup(reference))return false;
    RetireFo3LooseBody(reference);
    for(auto& hand:gQ220Grab) if(hand.refFormId==reference) hand={};
    gQ223DynamicBodies.erase(reference);
    RefreshFo3RemovedCollisionRefs();
    if(!scripted)NotifyFo3ItemTransfer(ref.base,ref.count);
    Q6H_LOGI("ITEM PICKUP: reference=%08X base=%08X count=%d condition=%.3f weight=%.2f stacks=%zu",reference,ref.base,ref.count,ref.condition,
        player.InventoryWeight(),player.Snapshot().inventory.size());
    return true;
}

// Included after loose-object transforms: all operations run on the render thread.
bool QueryFo3Interaction(float ox, float oy, float oz, float dx, float dy,
                         float dz, Fo3InteractionTarget &target) {
    target = {};
    if(Fo3ResidentFrameBlocked())return false;
    if (Fo3PlayerSeatBlocked() || !gSceneReady || IsFo3LoadingVisible() || Fo3DialogueFocus() || Fo3PipboyFocus() || Fo3ScriptMessageFocus() || Fo3LevelUpFocus() || Fo3LockpickFocus() || Fo3TerminalInputBlocked() || !gPlayerSession) return false;
    const float length = std::sqrt(dx*dx+dy*dy+dz*dz);
    if (!std::isfinite(length) || length < 1e-5f ||
        !std::isfinite(ox) || !std::isfinite(oy) || !std::isfinite(oz)) return false;
    dx /= length; dy /= length; dz /= length;
    auto& player = gPlayerSession->player;
    if(player.PlayerControlDisabled(0))return false;
    const auto& catalog = player.Definitions();
    float best = 3.001f;
    Fo3DoorAimQ1700 door;
    if (QueryDoorInternalQ1700(ox,oy,oz,dx,dy,dz,&door) && IsFo3ReferenceEnabled(player,door.sourceDoorRef)) {
        best = door.distance;
        target.reference = door.sourceDoorRef;
        target.door = door;
        target.scripted=player.HasReferenceEvent(target.reference,"OnActivate");
        target.allowed = target.scripted?player.CanScriptActivateDoor(target.reference):player.CanOpenDoor(target.reference);
    }
    for (const auto& object : gObjects) {
        const bool container=catalog.containers.count(object.baseFormId)!=0;
        const bool water=catalog.pipboy.waterSources.count(object.baseFormId)!=0;
        const bool terminal=catalog.pipboy.terminals.count(object.baseFormId)!=0;
        const bool furniture=catalog.pipboy.furniture.count(object.baseFormId)!=0&&HasFo3PlayerSeat(object.refFormId);
        const bool item=catalog.items.count(object.baseFormId)!=0;
        // Scripted activators use their original ACTI SCRI rather than being
        // treated as pickup items or a fabricated FalloutQuest interaction.
        const bool scripted=(object.baseRecordType=="ACTI" || object.baseRecordType=="TACT" || container || furniture) &&
            (player.HasReferenceEvent(object.refFormId,"OnActivate")||player.HasNativeActivation(object.refFormId));
        // Inventory eligibility comes from the item catalog, independently
        // of whether the physics runtime supports this loose-object type.
        const bool effectVolume=scripted && object.nonvisualResident && object.doorActivation;
        if ((!effectVolume && (object.nonvisualResident || !object.scriptVisible)) || player.IsCollected(object.refFormId) ||
            (!container && !terminal && !furniture && !scripted && !item && !water) ||
            !IsFo3ReferenceEnabled(player,object.refFormId)) continue;
        fo3interaction::Point lo{1e30f,1e30f,1e30f}, hi{-1e30f,-1e30f,-1e30f};
        float distance;
        bool intersects=false;
        if (effectVolume) {
            float inverse[16]{};
            intersects=Q2016InvertAffine(object.q2016PlacementMatrix,inverse) &&
                fo3doorpick::Ray(*object.doorActivation,inverse,FO3_UNITS_PER_METRE,{ox,oy,oz},{dx,dy,dz},best,distance);
        } else {
            for (int corner=0;corner<8;++corner) {
                const auto p = Q220TransformPoint(object.scriptAnimated?object.q2400DoorTransform:object.q220DynamicTransform,
                    Vec3{corner&1 ? object.maxX : object.minX,
                         corner&2 ? object.maxY : object.minY,
                         corner&4 ? object.maxZ : object.minZ});
                lo[0]=std::min(lo[0],p.x); hi[0]=std::max(hi[0],p.x);
                lo[1]=std::min(lo[1],p.y); hi[1]=std::max(hi[1],p.y);
                lo[2]=std::min(lo[2],p.z); hi[2]=std::max(hi[2],p.z);
            }
            // Small VR aiming tolerance, separate from authored mesh geometry.
            for (int i=0;i<3;++i) {lo[i]-=0.015f;hi[i]+=0.015f;}
            intersects=fo3interaction::Box({ox,oy,oz},{dx,dy,dz},lo,hi,3,distance);
        }
        if (intersects && distance<best) {
            if(object.interactionTriangles){
                distance=best;
                bool hit=false;
                const auto& vertices=*object.interactionTriangles;
                auto posed=[&](const fo3interaction::Point& p){
                    auto v=Q220TransformPoint(object.q2400DoorTransform,{p[0],p[1],p[2]});
                    return fo3interaction::Point{v.x,v.y,v.z};
                };
                for(size_t i=0;i+2<vertices.size();i+=3)
                    if(fo3interaction::Surface({ox,oy,oz},{dx,dy,dz},posed(vertices[i]),posed(vertices[i+1]),posed(vertices[i+2]),distance))hit=true;
                if(!hit||distance>=best)continue;
            }
            const bool dispatchScript=scripted&&(!container||!player.CanLootContainer(object.refFormId));
            best=distance; target.reference=object.refFormId; target.pickup=item&&!container&&!terminal&&!furniture;target.terminal=terminal;target.furniture=furniture;
            target.container=container;target.scripted=dispatchScript;target.drink=water&&!dispatchScript;
            const float panelDistance=std::max(0.0f,distance-.15f);
            target.anchor={ox+dx*panelDistance,oy+dy*panelDistance+.22f,oz+dz*panelDistance};
            target.allowed=!gPlayerSession->saveBlocked &&
                (furniture&&!dispatchScript?CanFo3PlayerSit(target.reference):(dispatchScript||terminal||water) ? (IsFo3ReferenceEnabled(player,target.reference)&&
                    (!catalog.parentActivateOnly.count(target.reference)||player.IsActivationParent(target.reference,fo3player::PlayerRef))&&
                    (!container||player.CanScriptActivateContainer(target.reference)))
                  : (container ? player.CanLootContainer(target.reference) :
                    player.CanPickup(target.reference)||player.CanActivatePlacedItem(target.reference)));
            target.door={};
        }
    }
    for(auto& actor:gQ230NpcActors) {
        if(actor.source.fullName.empty())continue;
        const bool corpse=player.ActorHealth(actor.source.refFormId)==0&&player.CanLootContainer(actor.source.refFormId);
        if(player.ActorHealth(actor.source.refFormId)<=0&&!corpse)continue;
        const auto action=player.PerkAction(actor.source.refFormId);
        const bool alternate=action!=fo3player::Player::SneakAction::None&&!corpse;
        std::array<float,3> lo,hi;float distance=0;
        if(Q230LiveBounds(actor,lo,hi)&&fo3interaction::Box({ox,oy,oz},{dx,dy,dz},lo,hi,fo3npc::DialoguePolicy::TalkRange,distance)&&distance<best&&(corpse||alternate||DialogueCanStart(actor))) {
            best=distance;target={};target.reference=actor.source.refFormId;target.talk=!corpse;target.container=corpse;target.allowed=true;
            target.anchor={ox+dx*distance,oy+dy*distance+.22f,oz+dz*distance};
            if(alternate)std::snprintf(target.prompt.data(),target.prompt.size(),"%s %s",
                player.PerkActionName(action).c_str(),actor.source.fullName.c_str());
            else std::snprintf(target.prompt.data(),target.prompt.size(),corpse?"%s":"Talk %s",actor.source.fullName.c_str());
        }
    }
    if(!target.reference&&Fo3PlayerSeatReference()){
        target.reference=Fo3PlayerSeatReference();target.furniture=true;target.allowed=CanFo3PlayerSit(target.reference);best=.4f;
        target.anchor={ox+dx*.4f,oy+dy*.4f+.15f,oz+dz*.4f};
    }
    if (!target.reference || HasFo3InteractionOccluder(ox,oy,oz,dx,dy,dz,best,target.reference)) {
        target={}; return false;
    }
    target.distance=best;
    if(target.talk)return true;
    const auto ownership=player.ResolveOwnership(target.reference);
    target.crime=ownership.Theft();
    if(target.door.valid)target.crime=player.DoorInteractionCrime(target.reference);
    if (target.container&&catalog.pipboy.targets.count(target.reference)&&catalog.actorInventories.count(catalog.pipboy.targets.at(target.reference).base))return true;
    if(target.drink){
        const auto ref=catalog.references.find(target.reference);
        if(ref==catalog.references.end())return false;
        const auto label=catalog.eventBaseNames.find(ref->second.base);
        std::snprintf(target.prompt.data(),target.prompt.size(),"Drink%s%s",label==catalog.eventBaseNames.end()?"":" ",
            label==catalog.eventBaseNames.end()?"":label->second.c_str());
    }else if(target.furniture&&!target.scripted){
        target.crime=false;
        const auto& names=catalog.eventBaseNames;const auto ref=catalog.references.find(target.reference);
        const auto name=ref==catalog.references.end()?names.end():names.find(ref->second.base);
        std::snprintf(target.prompt.data(),target.prompt.size(),"%s%s%s",Fo3PlayerSeatReference()==target.reference?"Stand":"Sit",name==names.end()?"":" ",name==names.end()?"":name->second.c_str());
    } else if(target.terminal){
        std::snprintf(target.prompt.data(),target.prompt.size(),"Access %s",catalog.pipboy.terminals.at(catalog.references.at(target.reference).base).name.c_str());
    } else if (target.container) {
        const auto& ref=catalog.references.at(target.reference);
        const auto& container=catalog.containers.at(ref.base);
        std::snprintf(target.prompt.data(),target.prompt.size(),"%s%s",
            player.GetLock(target.reference).locked&&!target.allowed ? "Locked " : "Open ",container.name.c_str());
    } else if(target.scripted&&!target.door.valid) {
        const auto ref=catalog.references.find(target.reference);
        if(ref==catalog.references.end()){target={};return false;}
        const auto name=catalog.eventBaseNames.find(ref->second.base);
        const auto label=name==catalog.eventBaseNames.end()?"":name->second.c_str();
        std::snprintf(target.prompt.data(),target.prompt.size(),"Activate %s",label);
    } else if (target.pickup) {
        const auto& ref=catalog.references.find(target.reference);
        if (ref==catalog.references.end()) {target={};return false;}
        const auto& item=catalog.items.at(ref->second.base);
        if (item.name.empty()) {target={};return false;}
        // Vanilla English action labels are present in the supplied Fallout3.exe.
        const char* action = target.allowed ? "Take " : "Unavailable ";
        if(target.allowed&&target.crime)action="Steal ";
        else if (!target.allowed && item.script) action = "Scripted ";
        std::snprintf(target.prompt.data(),target.prompt.size(),"%s%s",action,item.name.c_str());
    } else {
        if (target.door.localSwing) {
            const auto ref=catalog.references.find(target.reference);
            const auto name=ref==catalog.references.end()?catalog.eventBaseNames.end():catalog.eventBaseNames.find(ref->second.base);
            const char* label=name==catalog.eventBaseNames.end()||name->second.empty()?"Door":name->second.c_str();
            std::snprintf(target.prompt.data(),target.prompt.size(),"%s %s",target.door.open?"Close":"Open",label);
        } else if (!GetFo3DoorPromptQ1840(target.reference,target.prompt.data(),target.prompt.size())) {
            std::snprintf(target.prompt.data(),target.prompt.size(),"%s Door",
                target.door.localSwing && target.door.open ? "Close" : "Open");
        }
        if(!player.Snapshot().cellNameMessages.empty()){
            const auto cell=GetFo3DoorDestinationCellQ1840(target.reference);
            if(player.Snapshot().cellNameMessages.count(cell))
                GetFo3NamedDoorPromptQ1840(target.reference,player.CellFullName(cell),target.prompt.data(),target.prompt.size());
        }
        if (!target.allowed) {
            const auto ref=catalog.references.find(target.reference);
            if (ref!=catalog.references.end() && player.GetLock(target.reference).locked)
                std::snprintf(target.prompt.data(),target.prompt.size(),"Locked");
        }
    }
    return true;
}


fo3dialogue::Panel gScriptMessagePanel;
fo3loot::Cursor gScriptMessageCursor;
uint32_t gScriptMessageOwner=0;
uint64_t gScriptMessageSequence=1000000;
bool gScriptMessageLastA=false,gScriptMessageLastB=false;
fo3name::Model gPlayerNameEntry;
fo3dialogue::Panel gPlayerNameKeyboard;
bool Fo3PlayerNameFocus(){return gPlayerSession&&gPlayerSession->player.Snapshot().nameMenuOwner!=0;}
fo3special::Model gSpecialBookEntry;
fo3dialogue::Panel gSpecialBookPanel;
bool Fo3SpecialBookFocus(){return gPlayerSession&&gPlayerSession->player.Snapshot().specialMenuOwner!=0;}
fo3tagmenu::Model gTagSkillsEntry;
fo3dialogue::Panel gTagSkillsPanel;
bool Fo3TagSkillsFocus(){return gPlayerSession&&gPlayerSession->player.Snapshot().tagMenuOwner!=0;}
bool Fo3MovieFocus(){return gPlayerSession&&gPlayerSession->player.Snapshot().movie.owner!=0;}
bool Fo3ScriptMessageFocus(){return Fo3MovieFocus()||gScriptMessagePanel.visible||Fo3PlayerNameFocus()||Fo3SpecialBookFocus()||Fo3TagSkillsFocus()||(gPlayerSession&&gPlayerSession->player.Snapshot().appearanceMenuOwner);}
void UpdateFo3TagSkills(double now,float y,bool a,bool b,bool focused,const float* head){
    if(!gPlayerSession||gPlayerSession->saveBlocked||IsFo3LoadingVisible())return;
    auto& player=gPlayerSession->player;
    static const fo3player::Player* previous=nullptr;static uint64_t generation=UINT64_MAX;
    if(previous!=&player||generation!=player.ScriptRuntimeGeneration()){gTagSkillsEntry={};gTagSkillsPanel={};previous=&player;generation=player.ScriptRuntimeGeneration();}
    const auto owner=player.Snapshot().tagMenuOwner;
    if(!owner&&!gTagSkillsEntry.owner)return;
    if(owner&&owner!=gTagSkillsEntry.owner){gTagSkillsPanel={};const float yaw=head[3];gTagSkillsPanel.yaw=yaw;
        gTagSkillsPanel.anchor={head[0]-std::sin(yaw)*1.5f,head[1]+.12f,head[2]-std::cos(yaw)*1.5f};}
    const auto before=gTagSkillsEntry.revision;const auto result=gTagSkillsEntry.Step(player,now,y,a,b,focused);
    gTagSkillsPanel.visible=player.Snapshot().tagMenuOwner!=0;
    const auto title=player.Definitions().strings.find("sTagSkills");gTagSkillsPanel.title=title==player.Definitions().strings.end()?"Tag Skills":title->second;
    gTagSkillsPanel.subtitle="Selections remaining: "+std::to_string(player.TagSkillsRemaining())+". A: select or clear.";
    gTagSkillsPanel.choices=gTagSkillsEntry.Choices(player);gTagSkillsPanel.selected=gTagSkillsEntry.cursor.selected;
    gTagSkillsPanel.revision=player.Revision()+gTagSkillsEntry.revision;
    if(result!=fo3tagmenu::Model::Result::None){fo3audio::NamedSound("UIMenuOK");FlushFo3PlayerState();}
    else if(gTagSkillsEntry.revision!=before)fo3audio::Scroll();
}
void UpdateFo3SpecialBook(double now,float x,float y,bool a,bool b,bool focused,const float* head,
    const fo3special::BookTiming* book=nullptr,bool left=false,bool right=false,bool finish=false){
    if(!gPlayerSession||gPlayerSession->saveBlocked||IsFo3LoadingVisible())return;
    auto& player=gPlayerSession->player;const auto owner=player.Snapshot().specialMenuOwner;
    static const fo3player::Player* previous=nullptr;
    static uint64_t generation=0;
    if(previous!=&player||generation!=player.ScriptRuntimeGeneration()){
        gSpecialBookEntry={};gSpecialBookPanel={};previous=&player;generation=player.ScriptRuntimeGeneration();
    }
    if(!owner&&!gSpecialBookEntry.owner)return;
    if(owner&&owner!=gSpecialBookEntry.owner){
        gSpecialBookPanel={};const float yaw=head[3];gSpecialBookPanel.yaw=yaw;
        gSpecialBookPanel.anchor={head[0]-std::sin(yaw)*1.5f,head[1]+.12f,head[2]-std::cos(yaw)*1.5f};
    }
    const auto before=gSpecialBookEntry.revision;
    const auto result=gSpecialBookEntry.Step(player,now,x,y,a,b,focused,book,left,right,finish);
    gSpecialBookPanel.visible=player.Snapshot().specialMenuOwner!=0;
    if(!gSpecialBookEntry.authored){
        gSpecialBookPanel.title="You're S.P.E.C.I.A.L.!";
        gSpecialBookPanel.subtitle="Points remaining: "+std::to_string(player.SpecialBookRemaining())+". Left/right or A/B: adjust.";
        gSpecialBookPanel.choices=gSpecialBookEntry.Choices(player);gSpecialBookPanel.selected=gSpecialBookEntry.cursor.selected;
        gSpecialBookPanel.revision=player.Revision()+gSpecialBookEntry.revision;
    }
    using Result=fo3special::Model::Result;
    if(result==Result::Turned)fo3audio::NamedSound("OBJBookSpecialPageTurn");
    else if(result==Result::Edited||result==Result::Confirmed){
        fo3audio::NamedSound(gSpecialBookEntry.authored&&result==Result::Edited?"OBJBookSpecialNumber":"UIMenuOK");
        FlushFo3PlayerState();
    }else if(gSpecialBookEntry.revision!=before){
        if(gSpecialBookEntry.authored)fo3audio::NamedSound("OBJBookSpecialFocus");else fo3audio::Scroll();
    }
}
void UpdateFo3PlayerName(double now,float x,float y,bool a,bool b,bool focused,const float* head){
    if(!gPlayerSession||gPlayerSession->saveBlocked||IsFo3LoadingVisible())return;
    auto& player=gPlayerSession->player;const auto owner=player.Snapshot().nameMenuOwner;
    if(!owner&&!gPlayerNameEntry.owner)return;
    if(owner&&gPlayerNameEntry.owner!=owner){
        gPlayerNameKeyboard={};const float yaw=head[3];gPlayerNameKeyboard.yaw=yaw;
        gPlayerNameKeyboard.anchor={head[0]-std::sin(yaw)*1.5f,head[1]-.35f,head[2]-std::cos(yaw)*1.5f};
    }
    const auto before=gPlayerNameEntry.revision;
    const auto result=gPlayerNameEntry.Step(player,now,x,y,a,b,focused);
    gPlayerNameKeyboard.visible=player.Snapshot().nameMenuOwner!=0;
    gPlayerNameKeyboard.subtitle="Left/right: choose a character. A: add. B: delete.";
    gPlayerNameKeyboard.choices=gPlayerNameEntry.Choices();gPlayerNameKeyboard.selected=gPlayerNameEntry.cursor.selected;
    gPlayerNameKeyboard.revision=player.Revision()+gPlayerNameEntry.revision;
    if(result!=fo3name::Model::Result::None){fo3audio::NamedSound("UIMenuOK");FlushFo3PlayerState();}
    else if(gPlayerNameEntry.revision!=before)fo3audio::Scroll();
}

void UpdateFo3ScriptMessage(double now,float scroll,bool pressA,bool pressB,bool focused) {
    const bool a=pressA&&!gScriptMessageLastA,b=pressB&&!gScriptMessageLastB;
    gScriptMessageLastA=pressA;gScriptMessageLastB=pressB;
    if(!gPlayerSession||gPlayerSession->saveBlocked||IsFo3LoadingVisible()) {
        gScriptMessagePanel.visible=false;gScriptMessageOwner=0;return;
    }
    auto& player=gPlayerSession->player;
    static const fo3player::Player* previous=nullptr;static uint64_t generation=UINT64_MAX;
    const bool newSession=previous!=&player||generation!=player.ScriptRuntimeGeneration();
    if(newSession){
        gScriptMessagePanel={};gScriptMessageOwner=0;gScriptMessageCursor={};previous=&player;generation=player.ScriptRuntimeGeneration();
    }
#ifdef FQ_PLAYTEST
    // A local UI event only. Both of James's departures complete MQ04 at 200.
    // Loading an already-completed character must not replay the notice.
    static bool armed=false, pending=false, showing=false;
    if(newSession)armed=pending=showing=false;
    const auto& quests=player.Snapshot().pipboy.quests;
    const auto mq04=quests.find(0x00014e8a);
    if(mq04==quests.end() || mq04->second.status==fo3pipdata::Completion::Failed){
        armed=pending=false;
    }else if(mq04->second.status==fo3pipdata::Completion::Active){
        armed=true;
        pending=false;
    }else if(armed && mq04->second.stage==200){
        armed=false;
        pending=true;
    }
#endif
    if(Fo3MovieFocus()||Fo3PlayerNameFocus()||Fo3SpecialBookFocus()||Fo3TagSkillsFocus()||player.Snapshot().appearanceMenuOwner)return;
    if(!gScriptMessagePanel.visible){
        if(Fo3LevelUpFocus())return; // Defer authored messages until level-up closes.
        fo3player::ScriptMessage request;
#ifdef FQ_PLAYTEST
        showing=false;
        if(!player.PollScriptMessage(request)){
            if(!pending || !focused || !gSceneReady || Fo3DialogueFocus() || Fo3PipboyFocus() ||
               Fo3BarterFocus() || Fo3LockpickFocus() || Fo3TerminalInputBlocked())return;
            request.text="The rest of the main quest will be available in the following playtest.";
            request.buttons={"OK"};
            showing=true;
        }
#else
        if(!player.PollScriptMessage(request))return;
#endif
        if(request.notificationSeconds){
            fo3notify::Notifications().Enqueue(request.text,{},request.notificationSeconds);
            return;
        }
        Q6H_LOGI("SCRIPT MESSAGE PRESENT: form=%08X owner=%08X buttons=%zu remaining=%zu",request.form,request.owner,request.buttons.size(),player.PendingScriptMessageCount());
        gScriptMessageOwner=request.owner;
        gScriptMessagePanel.title=std::move(request.title);
        gScriptMessagePanel.subtitle=std::move(request.text);
        gScriptMessagePanel.choices=std::move(request.buttons);
        gScriptMessagePanel.selected=0;
        gScriptMessagePanel.visible=true;
        gScriptMessagePanel.revision=++gScriptMessageSequence;
        gScriptMessageCursor.Target(0,0);
        gScriptMessageCursor.Target(request.owner,gScriptMessagePanel.choices.size());
        fo3audio::NamedSound("UIMenuOK");
        return; // Never accept the same A press which opened the menu.
    }
    if(!focused)return;
    auto& panel=gScriptMessagePanel;
    gScriptMessageCursor.Target(gScriptMessageOwner,panel.choices.size());
    if(!panel.choices.empty()){
        const auto before=gScriptMessageCursor.selected;
        gScriptMessageCursor.Scroll(scroll,now,panel.choices.size());
        if(before!=gScriptMessageCursor.selected)fo3audio::Scroll();
        panel.selected=gScriptMessageCursor.selected;
    }
    if(a||b){
#ifdef FQ_PLAYTEST
        if(showing){
            // Never submit a synthetic result to a waiting game script.
            showing=pending=false;
            panel.visible=false;
            gScriptMessageOwner=0;
            fo3audio::NamedSound("UIMenuOK");
            return;
        }
#endif
        if(panel.choices.empty()){
            panel.visible=false;gScriptMessageOwner=0;fo3audio::NamedSound("UIMenuOK");
        } else {
            // No generic Escape-to-button mapping is authored by MESG.
            // Multi-choice messages require an explicit A selection.
            if(a){
                const int index=int(panel.selected);
                if(player.SubmitScriptMessageButton(gScriptMessageOwner,index)){
                    panel.visible=false;gScriptMessageOwner=0;
                    fo3audio::NamedSound("UIMenuOK");
                }
            }
        }
    }
}
void DeliverFo3ScriptSounds(){
    if(!gPlayerSession||Fo3ResidentFrameBlocked())return;
    uint32_t location=0;
    while(gPlayerSession->player.PollLocationNotice(location)){
      const auto& definitions=gPlayerSession->player.Definitions();const auto m=definitions.pipboy.markers.find(location);
      if(m==definitions.pipboy.markers.end())continue;
      const auto heading=definitions.strings.find("sDiscoveredText");
      fo3notify::Notifications().Enqueue((heading==definitions.strings.end()?std::string("You have discovered"):heading->second)+" "+m->second.name,
          "Interface\\Icons\\Message Icons\\glow_message_map.dds");
    }
    fo3player::QuestNotice notice;
    auto& player=gPlayerSession->player;
    while(player.PollQuestNotice(notice)) {
        const auto& def=player.Definitions();const auto quest=def.pipboy.quests.find(notice.quest);
        if(quest==def.pipboy.quests.end())continue;
        const bool added=notice.kind==fo3player::QuestNoticeKind::Added;
        const bool complete=notice.kind==fo3player::QuestNoticeKind::Completed;
        const auto key=added?"sQuestAddedText":complete?"sQuestCompletedText":"sQuestUpdatedText";
        const auto heading=def.strings.find(key);
        // Original executable's English defaults, overridden by authored GMST.
        std::string text=(heading==def.strings.end()?std::string(added?"Quest added":complete?"Quest completed":"Quest updated"):heading->second)+"\n"+quest->second.name;
        if(player.Snapshot().autoDisplayObjectives&&player.Snapshot().pipboy.selectedQuest==notice.quest){
            const auto instance=player.Snapshot().pipboy.quests.find(notice.quest);
            if(instance!=player.Snapshot().pipboy.quests.end())for(const auto& objective:instance->second.objectives){
                const auto authored=quest->second.objectives.find(objective.first);
                if(objective.second.displayed&&objective.second.status==fo3pipdata::Completion::Active&&authored!=quest->second.objectives.end()&&!authored->second.text.empty())text+="\n"+authored->second.text;
            }
        }
        fo3notify::Notifications().EnqueueQuest(text,added?"UIPopUpQuestNew":complete?"UIPopUpQuestComplete":"UIQuestUpdate");
        Q6H_LOGI("QUEST FANFARE: quest=%08X kind=%d queued=%zu",notice.quest,int(notice.kind),fo3notify::Notifications().Size());
    }
    // Original XP and level-up SOUN editor IDs resolve through the active
    // Fallout 3 audio catalogue, never hardcoded WAV substitutes. XP notices
    // are emitted only for committed rewards and discarded on failed scripts.
    fo3player::ExperienceNotice xp;
    while(player.PollExperienceNotice(xp)) {
        const auto& strings=player.Definitions().strings;
        const auto label=strings.find("sStatsXP");
        const auto level=strings.find("sLevelUp");
        std::string text="+"+std::to_string(xp.amount)+" "+
            (label==strings.end()?std::string("XP"):label->second);
        if(xp.levelUp)text+="\n"+
            (level==strings.end()?std::string("LEVEL UP"):level->second);
        fo3notify::ExperienceMeter meter;
        meter.valid=true;
        meter.previous=xp.total>=xp.amount?xp.total-xp.amount:0;
        meter.total=xp.total;
        // Use the immutable reward-time level and threshold snapshot.
        // Deferred HUD messages must not shift when the player levels later.
        meter.level=xp.committedLevel;
        meter.thresholdStart=xp.thresholdStart;
        meter.thresholdEnd=xp.thresholdEnd;
        fo3notify::Notifications().EnqueueExperience(
            text,xp.levelUp?"UILevelUp":"UIPopUpExperienceUp",meter);
        Q6H_LOGI("XP HUD: awarded=%u total=%u levelThreshold=%d",
                 xp.amount,xp.total,int(xp.levelUp));
    }
    fo3player::ScriptItemNotice item;
    while(player.PollScriptItemNotice(item))NotifyFo3ItemTransfer(item.form,item.count);
    uint32_t sound=0;
    while(gPlayerSession->player.PollScriptSound(sound))fo3audio::SoundEvent(sound);
    // Once per logical frame, never in either eye renderer. Script previews
    // and failed scripts truncate this same queue at their rollback boundary.
    fo3player::KarmaEvent event;
    const auto& strings=gPlayerSession->player.Definitions().strings;
    while(gPlayerSession->player.PollKarmaEvent(event)){
        const bool gain=event.requested>0;
        const auto threshold=gPlayerSession->player.Definitions().karmaMajorThreshold;
        // Original Fallout3.exe 0x8C2B30: positive >= threshold, negative < -threshold.
        const bool major=gain?event.amount>=threshold:event.amount<-threshold;
        const std::string key=std::string("sKarma")+(major?"Major":"Minor")+(gain?"Gained":"Lost");
        const auto text=strings.find(key);
        const auto icon=strings.find(key+"Image");
        if(text!=strings.end())fo3notify::Notifications().Enqueue(text->second,icon==strings.end()?"":icon->second);
        fo3audio::NamedSound(gain?"UIKarmaUp":"UIKarmaDown");
    }
    fo3player::TheftEvent theft;
    while(gPlayerSession->player.PollTheftEvent(theft)){
        Q6H_LOGI("THEFT COMMITTED: ref=%08X item=%08X owner=%08X container=%08X count=%d karma=%.1f witness=unresolved",
            theft.reference,theft.item,theft.owner,theft.container,theft.count,theft.karmaDelta);
    }
}
fo3loot::Cursor gLootCursor;
Fo3LootPanel gLootPanel;
uint64_t gLootPanelRevision=UINT64_MAX;
const Fo3LootPanel& GetFo3LootPanel() {return gLootPanel;}
void UpdateFo3LootSelection(const Fo3InteractionTarget& target,float stickY,double time) {
    const bool valid=target.container && !target.scripted && target.allowed && gPlayerSession && !IsFo3LoadingVisible();
    const auto previousReference=gLootPanel.reference;
    if (previousReference && (!valid || previousReference!=target.reference) && gPlayerSession) {
        const auto ref=gPlayerSession->player.Definitions().references.find(previousReference);
        if (ref!=gPlayerSession->player.Definitions().references.end()) fo3audio::Close(ref->second.base);
    }
    if (!valid) {
        if(gPlayerSession)gPlayerSession->player.EndContainerInteraction();
        gLootPanel.reference=0;gLootPanel.rows.clear();gLootPanel.title.clear();
        gLootCursor.Target(0,0);return;
    }
    auto& player=gPlayerSession->player;
    const auto revision=player.Revision();
    if (!player.PrepareContainer(target.reference)) {
        if (previousReference==target.reference) fo3audio::Close(player.Definitions().references.at(target.reference).base);
        gLootPanel.reference=0;gLootPanel.rows.clear();gLootCursor.Target(0,0);return;
    }
    if(previousReference!=target.reference){if(previousReference)player.EndContainerInteraction();player.BeginContainerInteraction(target.reference);}
    if (revision!=player.Revision()) FlushFo3PlayerState();
    const auto& catalog=player.Definitions();
    if (gLootPanel.reference!=target.reference || gLootPanelRevision!=player.Revision()) {
        gLootPanel.rows.clear();
        const auto base=catalog.references.at(target.reference).base;
        gLootPanel.title=catalog.actorInventories.count(base)?catalog.actorInventories.at(base).name:catalog.containers.at(base).name;
        std::map<fo3player::InventoryGroupKey,size_t> groups;
        for (const auto& stack:*player.ContainerContents(target.reference)) {
            const auto& item=catalog.items.at(stack.formId);
            if(!item.playable||item.name.empty())continue;
            const auto group=groups.emplace(fo3player::InventoryGroup(stack),gLootPanel.rows.size());
            if(group.second)gLootPanel.rows.push_back({stack.id,item.name,0,
                player.CanTakeContainerStack(target.reference,stack.id),player.ContainerStackOwnership(target.reference,stack.id).Theft()});
            auto& row=gLootPanel.rows[group.first->second];
            row.instances.push_back(stack.id);row.count+=std::min(INT32_MAX-row.count,stack.count);
        }
        const auto action=player.PerkAction(target.reference);
        if(action==fo3player::Player::SneakAction::Devour)
            gLootPanel.rows.push_back({0,player.PerkActionName(action),1,true,true});
        gLootPanelRevision=player.Revision();
    }
    if (previousReference!=target.reference) fo3audio::Open(catalog.references.at(target.reference).base);
    gLootPanel.reference=target.reference;gLootPanel.anchor=target.anchor;gLootPanel.crime=target.crime;
    gLootCursor.Target(target.reference,gLootPanel.rows.size());
    const auto previousSelection=gLootCursor.selected;
    gLootCursor.Scroll(stickY,time,gLootPanel.rows.size());
    if (previousSelection!=gLootCursor.selected) fo3audio::Scroll();
    gLootPanel.selected=gLootCursor.selected;
}

bool ActivateFo3Interaction(float ox,float oy,float oz,float dx,float dy,float dz) {
    Fo3InteractionTarget target;
    if (!QueryFo3Interaction(ox,oy,oz,dx,dy,dz,target)) return false;
    if(target.terminal){BeginFo3Terminal(target.reference);return false;}
    if(target.scripted){
        const auto& catalog=gPlayerSession->player.Definitions();
        const auto ref=catalog.references.find(target.reference);
        const auto script=ref==catalog.references.end()?catalog.eventBaseScripts.end():catalog.eventBaseScripts.find(ref->second.base);
        Q6H_LOGI("SCRIPT ACTIVATE REQUEST: reference=%08X script=%08X allowed=%d",target.reference,script==catalog.eventBaseScripts.end()?0:script->second,target.allowed);
        (void)script;
    }
    if(!target.allowed){
        if(gPlayerSession&&gPlayerSession->player.GetLock(target.reference).locked){BeginFo3Lockpick(target.reference);return false;}
        // Deliver a scripted door's event even when its default action is
        // unavailable. Item activation must pass pickup eligibility.
        if(gPlayerSession && !gPlayerSession->saveBlocked && !target.talk &&
           !target.container && !target.pickup &&
           gPlayerSession->player.HasReferenceEvent(target.reference,"OnActivate")){
            const auto& refs=gPlayerSession->player.Definitions().references;
            const auto ref=refs.find(target.reference);
            if(ref!=refs.end() && ref->second.valid && !gPlayerSession->player.GetLock(target.reference).locked &&
               IsFo3ReferenceEnabled(gPlayerSession->player,target.reference)){
                std::string error;
                const auto event=DispatchFo3ScriptedActivation(
                    target.reference,fo3player::PlayerRef,error);
                if(event==fo3player::ScriptEventResult::Unsupported)
                    Q6H_LOGW("SCRIPT ACTIVATE REJECTED: ref=%08X reason=%s",
                        target.reference,error.c_str());
            }
        }
        return false;
    }
    if(!target.talk&&!target.pickup&&gPlayerSession->player.GetLock(target.reference).locked){
        if(gPlayerSession->player.UnlockByKey(target.reference)){FlushFo3PlayerState();if(target.container&&!target.scripted)return false;}
    }
    if(target.drink){
        if(gPlayerSession->player.DrinkWater(target.reference))FlushFo3PlayerState();
        return false;
    }
    if(target.talk){
        auto& player=gPlayerSession->player;
        const auto action=player.PerkAction(target.reference);
        if(action!=fo3player::Player::SneakAction::None){
            if(player.UsePerkAction(target.reference,action))FlushFo3PlayerState();
        }else StartFo3Dialogue(target.reference);
        return false;
    }
    if(target.scripted){
        std::string error;
        const auto status=DispatchFo3ScriptedActivation(
            target.reference,fo3player::PlayerRef,error);
        if(status==fo3player::ScriptEventResult::Pending){
            Q6H_LOGI("SCRIPT ACTIVATE PENDING: reference=%08X source=OnActivate",target.reference);
            return false;
        }
        // No synthesized follow-up, message panel, or door activation. The
        // source script must complete successfully to change gameplay state.
        if(status==fo3player::ScriptEventResult::Executed) {
            Q6H_LOGI("SCRIPT ACTIVATE: reference=%08X status=%d queued=%zu source=OnActivate",target.reference,int(status),gPlayerSession->player.PendingScriptMessageCount());
            FlushFo3PlayerState();
        }
        if(status!=fo3player::ScriptEventResult::Executed)
            Q6H_LOGW("SCRIPT ACTIVATE FAILED: reference=%08X status=%d queued=%zu reason=%s",target.reference,int(status),gPlayerSession->player.PendingScriptMessageCount(),error.c_str());
        return false;
    }
    if(target.furniture){BeginFo3PlayerSit(target.reference);return false;}
    if (target.container) {
        // Selection comes from this frame's target; never use a previous container.
        if (gLootPanel.reference!=target.reference || gLootPanel.rows.empty()) return false;
        const auto& row=gLootPanel.rows[gLootPanel.selected];
        if(!row.stack){
            if(gPlayerSession->player.UsePerkAction(target.reference,fo3player::Player::SneakAction::Devour)){
                FlushFo3PlayerState();UpdateFo3LootSelection(target,NAN,0);
            }
            return false;
        }
        uint32_t base=0;
        int32_t count=0;
        for (const auto& stack:*gPlayerSession->player.ContainerContents(target.reference))
            if (stack.id==row.stack) {base=stack.formId;count=row.count;}
        if (row.allowed && gPlayerSession->player.TransferContainerItems(target.reference,false,row.instances,count)) {
            if(gPlayerSession->player.ActorHealth(target.reference)==0)Q6H_LOGI("NPC LOOT actor=%08X item=%08X count=%d",target.reference,base,count);
            NotifyFo3ItemTransfer(base,count);
            UpdateFo3LootSelection(target,NAN,0);
        }
        return false;
    }
    if (!target.pickup) {
        const bool localSwing=target.door.localSwing;
        const bool wasOpen=target.door.open;
        const bool activated=ActivateDoorInternalQ1700(ox,oy,oz,dx,dy,dz);
        if (activated) {
            const auto ref=gPlayerSession->player.Definitions().references.find(target.reference);
            if (ref!=gPlayerSession->player.Definitions().references.end()) {
                if(localSwing && wasOpen) fo3audio::Close(ref->second.base);
                else fo3audio::Open(ref->second.base);
            }
        }
        // Only XTEL doors reset the VR origin. A local swing activation is
        // successful but remains in this CELL.
        return activated && !localSwing;
    }
    CollectFo3WorldReference(target.reference);
    return false;
}
