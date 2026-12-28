namespace {
void ApplyMenuSetting(fo3title::Model& model,fo3title::Model::Action action) {
  using A=fo3title::Model::Action;
  if(action == A::Preferences) {
    if(!fqsettings::options.Save(fo3title::SaveRoot))
      model.feedback="Could not save settings.";
  } else if (action == A::Volume) {
    gFo3Title.volume=model.volume;
    fo3audio::Volumes(gFo3Title.volume);
    if (!fo3title::WriteVolumes(gFo3Title, fo3title::SaveRoot))
      model.Notice("Could not save audio settings.");
  } else if (action == A::Recenter)
    fo3titleui::Recenter();
}
bool gFo3TitleInitialized = false, gFo3TitleMenuDown = false;
std::future<std::vector<fo3title::Save>> legacyTitles;
void BeginLegacyTitles() {
  const auto& saves = gFo3Title.saves;
  if (std::none_of(saves.begin(), saves.end(), [](const auto& s){return !s.details.number;}))
    return;
  try {
    legacyTitles = std::async(std::launch::async, [list=saves, master=std::string(fo3assets::FalloutMasterPath())]() mutable {
      struct Entry { fo3title::Pose pose{}; uint32_t message=0; };
      std::vector<Entry> entries(list.size());
      fqpreview::Names names;
      for(size_t i=0; i<list.size(); ++i) {
        auto& s=list[i];
        if(s.details.number)continue;
        auto& e=entries[i];
        fo3title::ReadPose(s.path,e.pose);
        if(!fqpreview::Legacy(s.path,s.details,e.pose.cell,e.message))continue;
        for(auto id:{e.pose.cell,e.pose.world,e.message})if(id)names[id]="";
      }
      if(!names.empty())fqpreview::Resolve(master,names);
      for(size_t i=0; i<list.size(); ++i) {
        auto& d=list[i].details;
        if(d.number || !d.level)continue;
        if(!d.name[0])std::snprintf(d.name,sizeof(d.name),"Player");
        const auto& e=entries[i];
        const auto& cell=names[e.message].empty()?names[e.pose.cell]:names[e.message];
        const auto location=fqpreview::Location(cell,e.pose.world,names[e.pose.world]);
        std::snprintf(d.location,sizeof(d.location),"%s",location.c_str());
      }
      return std::move(list);
    });
  } catch(const std::exception& e) {
    Q6H_LOGE("Load details unavailable: %s",e.what());
  }
}
void InitializeFo3Title() {
  if (gFo3TitleInitialized)
    return;
  gFo3TitleInitialized = true;
  gFo3Title.saves = fo3title::Saves(fo3title::SaveRoot);
  BeginLegacyTitles();
  fqsettings::options.Load(fo3title::SaveRoot);
  fo3title::ReadVolumes(gFo3Title, fo3title::SaveRoot);
  fo3audio::Volumes(gFo3Title.volume);
  auto path =
      fo3audio::FindAudioFile(fo3assets::FalloutDataPath(""), "Credits.txt");
  if (!path.empty())
    if (FILE *f = std::fopen(path.c_str(), "rb")) {
      char line[1024];
      while (gFo3Title.credits.size() < 10000 &&
             std::fgets(line, sizeof(line), f)) {
        auto s = fo3menu::Trim(line);
        if (!s.empty())
          gFo3Title.credits.push_back(s);
      }
      std::fclose(f);
    }
  for (const char *s :
       {"UIMenuFocus", "UIMenuOK", "UIMenuCancel", "UIMenuPrevNext", "MUSDeath"})
    fo3audio::PreloadSound(s);
}
void PollLegacyTitles() {
  if(legacyTitles.valid() && legacyTitles.wait_for(std::chrono::seconds(0))==std::future_status::ready){
    try {
      auto list=legacyTitles.get();
      auto& current=gFo3Title.saves;
      if(std::equal(list.begin(),list.end(),current.begin(),current.end(),[](const auto& a,const auto& b){
           return a.path==b.path && a.modified==b.modified;
         })){
        current=std::move(list);
        ++gFo3Title.revision;
      }
    } catch(const std::exception& e) {
      Q6H_LOGE("Load details unavailable: %s",e.what());
    }
  }
}
std::vector<fo3title::Save> PauseSaveList(){
  PollLegacyTitles();
  auto saves=fo3title::Saves(fo3title::SaveRoot);
  for(auto& slot:saves)if(!slot.details.number){
    for(const auto& old:gFo3Title.saves)
      if(slot.path==old.path && slot.modified==old.modified){slot.details=old.details;break;}
  }
  return saves;
}
void UpdateFo3Title(bool menu, bool a, bool b, float x, float y, double now,
                    bool focused, bool &quit) {
  if (!gFo3Title.open)
    return;
  InitializeFo3Title();
  PollLegacyTitles();
  if (menu && !gFo3TitleMenuDown && focused)
    fo3titleui::Recenter();
  gFo3TitleMenuDown = menu;
  const auto action = gFo3Title.Input(
      a, b, x, y, now, focused, [](const char *s) { fo3audio::NamedSound(s); });
  using A = fo3title::Model::Action;
  ApplyMenuSetting(gFo3Title,action);
  if (action == A::Quit) {
    quit = true;
  } else if (action == A::Continue || action == A::NewGame) {
    gFo3StartupQuest=0;
    gFo3StartupNew = action == A::NewGame;
    gFo3StartupError.clear();
    if(gFo3StartupNew){
      std::string source;
      if(!fo3newgame::FindQuest(fo3assets::FalloutDataRoot(),gFo3StartupQuest,source,gFo3StartupError)){
        gFo3Title.Notice(gFo3StartupError);return;
      }
      Q6H_LOGI("NEW GAME CONFIG: source=%s quest=%08X",source.c_str(),gFo3StartupQuest);
    }
    gFo3StartupPath = gFo3StartupNew
                          ? fo3title::NewPath(fo3title::SaveRoot,
                                              uint64_t(std::time(nullptr)))
                          : gFo3Title.loadPath;
    if (gFo3StartupPath.empty()) {
      gFo3Title.Notice("Could not allocate a save file.");
      return;
    }
    gFo3Title.open = false;
    gSceneLoad.bootAttempted = false;
    gFo3Title.neutral = false;
    BeginFo3Loading(0, 0);
  }
}
} // namespace
