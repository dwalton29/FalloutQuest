// Render-thread actions. Freeze the collision support point at pause entry.
// A headset lean or a turn while reading the menu must not move a save.
fo3title::Pose pausePose_{};
fo3title::Pose CurrentSavePose() {
    const float scale=Fo3PlayerTrackingScale();
    const auto support=RotateYaw({supportAnchor_.x*scale,0,supportAnchor_.z*scale},playerYaw_);
    return {gCurrentCellFormId,gExteriorWorldspaceQ1890,
            gSceneCenterXQ1730+(playerPosition_.x+support.x)*FO3_UNITS_PER_METRE_Q715,
            gSceneCenterYQ1730-(playerPosition_.z+support.z-SCENE_FORWARD)*FO3_UNITS_PER_METRE_Q715,
            gSceneFloorZQ1730+playerPosition_.y*FO3_UNITS_PER_METRE_Q715,
            -gQ210Head[3],true};
}
bool CanSaveHere() {
    return Fo3PauseMutationAllowed() && !Fo3PlayerDead() && !gPlayerSeat.Active() &&
        !Fo3MovieFocus() && !Fo3VatsFocus() && !Fo3DialogueFocus() && !Fo3BarterFocus() &&
        !Fo3PipboyFocus() && !Fo3TerminalFocus() && !Fo3LockpickFocus() &&
        !Fo3ScriptMessageFocus() && !Fo3LevelUpFocus() && !Fo3AppearanceFocus() &&
        !Fo3SpecialBookFocus() && !Fo3TagSkillsFocus() && !Fo3PlayerNameFocus() &&
        !gPlayerSession->player.Snapshot().playerMove.pending && !gFo3CheckpointPath.empty();
}
void LeavePauseForScene() {
    CancelFo3Vats();
    ResetFo3Pipboy();
    CancelFo3NotePlayback();
    gPipMenu=fo3pip::Menu{};
    EndFo3Dialogue("pause menu");
    Q230ChatStop("pause menu");
    CancelFo3Lockpick();
    CancelFo3Terminal();
    ShutdownFo3Movie();
    ResetFo3LevelUpDraftAfterDebug();
    gScriptMessagePanel={};
    gLootPanel={};
    gLootCursor.Target(0,0);
    gTransfer={};
    doorAimActiveQ1700_=false;
    fo3notify::Notifications().Clear();
    fo3audio::StopDialogueLane(0);
    fo3audio::StopDialogueLane(1);
    gFo3PauseMenu.Close();
    gFo3PauseOpen=false;
    gFo3PauseNeutral=false;
    spacewarpHistory_.Reset();
    supportAnchor_.ready=false;
    death_={};
}
bool NearAvailableBed(const fo3player::Player& player)const{
    const auto& scene=gPlayerSeat.scene;
    if(!scene || !scene->reservations)return false;
    for(const auto& slot:scene->slots){
        if(!slot.sleep || !slot.reference)continue;
        const auto& p=slot.placement;
        if(std::hypot(p.x-pausePose_.x,p.y-pausePose_.y,p.z-pausePose_.z)>140.f ||
           scene->reservations->owners.count(fo3furniture::ReservationKey(slot.reference,slot.seat)) ||
           !IsFo3ReferenceEnabled(player,slot.reference))continue;
        const auto owner=player.ResolveOwnership(slot.reference);
        if(owner.known && owner.permitted)return true;
    }
    return false;
}
void ApplyPauseRequest() {
    auto& pause=gFo3PauseMenu;
    using Request=fo3debug::Menu::Request;
    const auto action=pause.request;
    pause.request=Request::None;
    if(!Fo3PauseMutationAllowed() || Fo3PlayerDead())return;
    if(action==Request::Wait || action==Request::Rest){
        const bool rest=action==Request::Rest;
        if(!CanSaveHere() || !pausePose_.valid || Fo3PlayerInCombat()){
            pause.Result("You cannot wait or rest right now.");return;
        }
        auto& player=gPlayerSession->player;
        if(rest && !NearAvailableBed(player)){
            pause.Result("Stand beside an available bed to rest.");return;
        }
        if(pause.duration<1 || pause.duration>24 || !player.AdvanceGameHours(pause.duration)){
            pause.Result("Could not advance time.");return;
        }
        if(rest)player.RestoreHealth(player.MaxHealth());
        const bool save=fqsettings::options[rest?fqsettings::Rest:fqsettings::Wait];
        const bool saved=save && WriteFo3Checkpoint(pausePose_);
        pause.Close();
        gFo3PauseOpen=false;
        gFo3PauseNeutral=false;
        fo3notify::Notifications().Enqueue(save?(saved?"Autosave successful.":"Autosave failed."):
                                            (rest?"Rest complete.":"Wait complete."));
        return;
    }
    if(action==Request::Quit){
        if(!QuiesceFo3ResidentForSceneChange()){pause.Result("World still busy. Try again.");return;}
        LeavePauseForScene();
        DiscardFo3PendingCellTransitionQ74();
        DiscardFo3ResidentGpuStage();
        DiscardFo3ResidentVisualPlan();
        DiscardFo3ResidentLightPlan();
        DiscardFo3ResidentDoorInteractionPlan();
        fo3worldscript::ResetSpeech();
        fo3worldfx::Clear();
        fo3bloodui::Clear();
        WeaponShutdown();
        gPlayerSeat.Reset();
        gFo3WeaponSyncPending=false;
        gSceneReady=false;
        gExteriorStreamingActiveQ1890=false;
        gSceneLoad.bootAttempted=false;
        Q230ResetNpcArrivals();
        Q230DeleteNpcActors();
        Q74DeleteGpuObjects(gObjects);
        Q210DeletePlayerBody();
        gQ210PlayerBodyAttempted=false;
        fo3worldscript::registryPlayer=nullptr;
        gFo3ReferenceState.reset();
        gFo3ScenePublication.Publish(nullptr);
        gPlayerSession.reset();
        gFo3CheckpointPath.clear();
        gFo3StartupPath.clear();
        gFo3StartupNew=false;
        gFo3StartupQuest=0;
        gFo3StartupError.clear();
        fqpreview::Queue({});
        gFo3Title.open=true;
        gFo3TitleMenuDown=false;
        gFo3Title.neutral=false;
        gFo3Title.loadPath.clear();
        gFo3Title.saves=fo3title::Saves(fo3title::SaveRoot);
        BeginLegacyTitles();
        gFo3Title.Go(fo3title::Model::Page::Main);
        fo3titleui::Recenter();
        startup_.state.Opening();
        fo3audio::Context(fo3audio::TitleCell,true);
        FQ_LOGI("PAUSE quit to title");
        return;
    }
    if(pause.files.selected>=pause.files.saves.size())return;
    const auto& slot=pause.files.saves[pause.files.selected];
    if(action==Request::Load){
        const std::string path=slot.path;
        if(path.empty() || fo3slots::Checkpoint(path).empty() ||
           !BeginFo3SceneLoad({},true,false,path)){
            pause.Result("Unable to start loading. Current game retained.");
            return;
        }
        LeavePauseForScene();
        FQ_LOGI("PAUSE load requested");
        return;
    }
    if(action!=Request::Save)return;
    if(!pause.canSave || !CanSaveHere() || (!slot.path.empty() && !slot.manual)){
        pause.Result("You cannot save right now.");
        return;
    }
    FlushFo3PlayerState();
    std::string committed,error;
    const bool ok=fo3slots::Save(gFo3CheckpointPath,slot.path,pausePose_,Fo3SaveDetails(pausePose_),
        gSceneLoad.generation,[&](const std::string& path){
            return gPlayerSession->player.Save(path,error);
        },committed);
    if(!ok){
        FQ_LOGI("PAUSE save failed: %s",error.c_str());
        pause.Result("Save failed. Existing saves retained.");
        return;
    }
    // Death resumes this snapshot until a later checkpoint succeeds. The
    // checkpoint writer always switches back to the playthrough's AUTO path.
    gPlayerSession->savePath=committed;
    gPlayerSession->savedRevision=UINT64_MAX;
    pause.Close();
    gFo3PauseOpen=false;
    gFo3PauseNeutral=false;
    fo3notify::Notifications().Enqueue("Save successful.");
    FQ_LOGI("PAUSE save successful cell=%08X world=%08X",pausePose_.cell,pausePose_.world);
}
