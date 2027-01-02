#include "data/fo3-bsa-archive.h"
#include "ui/title/fo3-title-layout.h"
#include "ui/title/fo3-title-save-pose.h"
#include <cassert>
#include "ui/title/startup-pointer.h"
#include <fstream>
#include <iostream>
#include <unistd.h>
using namespace fo3title;
static void Navigation() {
  Model m;
  auto silent = [](const char *) {};
  assert(m.Input(true, false, 0, 0, 1, true, silent) == Model::Action::None);
  m.Input(false, false, 0, 0, 2, true, silent);
  assert(m.neutral);
  assert(m.Input(true, false, 0, 0, 3, true, silent) == Model::Action::None);
  assert(m.page == Model::Page::Notice);
  m.Back();
  m.saves = {{"old.fqps", "Old", 1}, {"new.fqps", "New", 2}};
  m.Input(false, false, 0, 0, 4, true, silent);
  assert(m.Input(true, false, 0, 0, 5, true, silent) ==
         Model::Action::Continue);
  assert(m.loadPath == "old.fqps");
  assert(m.Input(true, false, 0, 0, 6, true, silent) == Model::Action::None);
  m.Input(true, false, 0, 0, 7, false, silent);
  assert(!m.neutral);
  assert(m.Input(true, false, 0, 0, 8, true, silent) == Model::Action::None);
  m.Input(false, false, 0, 0, 9, true, silent);
  m.selected = 1;
  m.Confirm();
  assert(m.page == Model::Page::ConfirmNew);
  m.selected = 1;
  m.Confirm();
  assert(m.page == Model::Page::Main);
  m.selected = 1;
  m.Confirm();
  assert(m.Confirm() == Model::Action::NewGame);
  m.Go(Model::Page::Audio);
  for (int i = 0; i < 50; ++i)
    m.Adjust(-1);
  assert(m.volume[0] == 0);
  for (int i = 0; i < 50; ++i)
    m.Adjust(1);
  assert(m.volume[0] == 1);
  m.selected = 4;
  assert(m.Confirm() == Model::Action::Volume);
  assert(m.volume[1] == .3f);
  m.Go(Model::Page::Load);
  m.selected = 1;
  assert(m.Confirm() == Model::Action::Continue);
  assert(m.loadPath == "new.fqps");
  m.Go(Model::Page::Main);
  m.selected = 5;
  m.Confirm();
  assert(m.selected == 1);
  assert(m.Confirm() == Model::Action::None);
}
static void Persistence() {
  char pattern[] = "/tmp/fq-title-XXXXXX";
  const char *root = mkdtemp(pattern);
  assert(root);
  {
    using namespace fqsettings;
    assert(options[GuidedAmmo]);
    assert(options[Rest] && options[Wait] && options[Travel]);
    assert(!options[General] && options[Dialogue] && std::abs(Gamma()-.76f)<.0001f);
    assert(SaveArrival(true) && SaveArrival(false));
    options.Adjust(Travel,-1);
    assert(!SaveArrival(true) && SaveArrival(false));
    for(int i=0;i<Count;++i)if(i!=Travel)options.Adjust(Key(i),-1);
    assert(options.Save(root));
    Preferences restored;
    assert(restored.Load(root) && restored.values==options.values);
    const std::string cfg=std::string(root)+"/menu-settings.cfg";
    std::ofstream(cfg)<<"FQMENU 1 2 1 0 1 16 10 8 0 1 0 1 1 0";
    assert(!restored.Load(root) && restored.values==options.values);
    std::ofstream(cfg)<<"FQMENU 1 2 1 0 1 16 10 2 0 1 0 1 1 1";
    assert(restored.Load(root)&&restored[GuidedAmmo]&&restored[Seated]&&!restored[Wait]&&restored[Hud]==2);
    std::ofstream(cfg)<<"FQMENU 2 2 1 0 1 16 10 2 0 1 0 1 1 1 0";
    assert(restored.Load(root)&&!restored[GuidedAmmo]&&!restored[ButtonReload]&&restored[Seated]);
    restored.Adjust(ButtonReload,1);
    assert(restored.Label(ButtonReload)=="Reload Mode: Press B");
    assert(restored.Save(root));
    Preferences again;
    assert(again.Load(root)&&!again[GuidedAmmo]&&again.values==restored.values);
    unlink(cfg.c_str());
    options=Preferences{};
    assert(DamageScale(true,false)==1 && DamageScale(false,true)==1);
    options.Adjust(Difficulty,1);
    assert(DamageScale(true,false)==.75f && DamageScale(false,true)==1.5f);
    assert(DamageScale(false,false)==1);
    bool latch=false;
    options.Adjust(Turning,-1);
    for(int i=1;i<=3;++i){
      assert(std::abs(TurnDelta(1,.01f,false,latch)+.2617994f*i)<1e-5f);
      assert(TurnDelta(1,.01f,false,latch)==0);
      TurnDelta(0,.01f,false,latch);
      options.Adjust(Turning,1);
    }
    assert(TurnDelta(1,.01f,true,latch)==0 && TurnDelta(1,.01f,false,latch)==0);
    TurnDelta(0,.01f,false,latch);
    float angle=0;
    for(int i=0;i<100;++i)angle+=TurnDelta(-1,.01f,false,latch);
    assert(std::abs(angle-1.5707963f)<.0001f && vignette>.99f);
    options.Adjust(Vignette,1);
    for(int i=0;i<30;++i)TurnDelta(-1,.01f,false,latch);
    assert(!vignette);
    options=Preferences{};
  }
  auto save = std::string(root) + "/player-state.fqps";
  {
    std::ofstream f(save, std::ios::binary);
    f.write("FQPS1234567890123456", 20);
  }
  auto entries = Saves(root);
  assert(entries.size() == 1 && entries[0].path == save);
  auto newPath = NewPath(root, 123);
  assert(newPath != save);
  {
    std::ofstream f(newPath);
    f << "separate state";
  }
  assert(NewPath(root, 123) != newPath);
  assert(Saves(root).size() == 2);
  Pose p{0x123, 0x3c, 12, 34, 56, .8f, true}, out;
  assert(WritePose(save, p));
  assert(ReadPose(save, out));
  fqpreview::Clock timer;
  timer.Restore(save,false);
  assert(timer.partial && timer.elapsed==0);
  timer.Restore(save,true);
  timer.Tick(1,true);timer.Tick(11,true);timer.Tick(21,false);
  timer.Tick(41,true);timer.Tick(46,true);
  assert(!timer.partial && timer.elapsed==15);
  fqpreview::Details d;
  assert(fqpreview::Time(d)=="Play Time: --");
  assert(SaveIdentity(save,d.id));
  d.level=8;d.number=59;d.seconds=15;
  assert(fqpreview::Commit(save,".preview",d));
  timer.Restore(save,false);
  assert(!timer.partial && timer.elapsed==15 && timer.last<0);
  assert(fqpreview::Location("",0x3c,"Wasteland")=="The Capital Wasteland");
  assert(fqpreview::Location("Vault 101",0x3c,"Wasteland")=="Vault 101");
  assert(fqpreview::Level(1,-250)=="Level 1: Vault Delinquent");
  assert(fqpreview::Level(1,250)=="Level 1: Vault Guardian");
  assert(fqpreview::Level(1,249)!=fqpreview::Level(1,250));
  fqpreview::Queue({save,d,4});
  fqpreview::Frame(4,false);
  assert(!fqpreview::Requested());
  fqpreview::Frame(5,true);
  assert(!fqpreview::Requested());
  fqpreview::Queue({save,d,5});
  fqpreview::Frame(5,true);
  assert(fqpreview::Requested());
  auto shot=fqpreview::Take();
  assert(!fqpreview::Requested());
  std::vector<uint8_t> rgb(fqpreview::Pixels*3,5);
  rgb[0]=128;
  assert(fqpreview::WriteImage(shot,rgb));
  auto rgba=fqpreview::Image(save,d);
  assert(rgba.size()==fqpreview::Pixels*4 && rgba[0]==128 && rgba[1]==5 && rgba[3]==255);
  ++d.number;
  d.partial=1;
  assert(fqpreview::Commit(save,".preview",d));
  assert(!fqpreview::WriteImage(shot,rgb) && fqpreview::Image(save,d).empty());
  assert(fqpreview::WriteImage({save,d,6},rgb));
  timer.Restore(save,false);
  assert(timer.partial && timer.elapsed==15);
  assert(truncate((save+".thumbnail").c_str(),sizeof(d)+12)==0);
  assert(fqpreview::Image(save,d).empty() && ReadPose(save,out));
  assert(fqpreview::WriteImage({save,d,6},rgb));
  assert(out.cell == p.cell && out.x == p.x && out.z == p.z);
  // Changing the canonical save invalidates an older arrival even if a crash
  // occurs between the two atomic replacements. It must never teleport into
  // a location from a different revision/playthrough.
  {
    std::fstream f(save, std::ios::in | std::ios::out | std::ios::binary);
    f.seekp(16);
    f.put('X');
  }
  assert(!ReadPose(save, out));
  assert(!fqpreview::Read(save,d) && fqpreview::Image(save,d).empty());
  assert(!fqpreview::Commit(save,".preview",d));
  assert(fqpreview::Display(0)==0 && fqpreview::Display(1)==255);
  Model m;
  m.volume = {.5f, .2f, .7f, .8f};
  assert(WriteVolumes(m, root));
  Model loaded;
  ReadVolumes(loaded, root);
  assert(std::abs(loaded.volume[3] - .8f) < .001f);
  {
    std::ofstream f(std::string(root) + "/menu-audio.cfg");
    f << "nan 1 1 1";
  }
  auto before = loaded.volume;
  ReadVolumes(loaded, root);
  assert(loaded.volume == before);
  for (const auto &name : {save, save + ".arrival", save + ".preview", save + ".thumbnail", newPath,
                           std::string(root) + "/menu-audio.cfg"})
    std::remove(name.c_str());
  rmdir(root);
}
static void Original(const char *path) {
  fo3assets::BsaArchive archive(path);
  fo3menu::Layout l;
  l.width = 1280;
  l.height = 960;
  auto read = [&](const std::string &p, std::string &out) {
    std::vector<uint8_t> b;
    if (!archive.Read(p, b))
      return false;
    out.assign(b.begin(), b.end());
    return true;
  };
  assert(l.Load("menus\\options\\start_menu.xml", read));
  l.measure = [](int, const std::string &text, float width) {
    return fo3menu::Box{
        0, 0, std::min(float(text.size() * 16), width > 0 ? width : 100000.f),
        32};
  };
  l.imageSize = [](const std::string &, const std::string &) {
    return fo3menu::Box{0, 0, 256, 64};
  };
  Model m;
  m.saves = {{"a.fqps", "Current game", 1}};
  fo3vrheight::Settings height;
  m.vr.vrSettings=&height;
  for (auto page :
       {Model::Page::Main, Model::Page::Load, Model::Page::Settings,
        Model::Page::Gameplay, Model::Page::Display, Model::Page::VrSettings,
        Model::Page::Audio, Model::Page::Controls, Model::Page::ConfirmNew,
        Model::Page::ConfirmQuit, Model::Page::Notice, Model::Page::Credits}) {
    m.Go(page);
    m.notice = "Load failed";
    m.credits = {"Original credits"};
    Bind(l, m);
    auto draw = l.Paint();
    if(page==Model::Page::Gameplay || page==Model::Page::Display || page==Model::Page::VrSettings){
      auto key=page==Model::Page::Gameplay?fqsettings::Travel:
               page==Model::Page::Display?fqsettings::General:fqsettings::ButtonReload;
      assert(std::any_of(draw.begin(),draw.end(),[&](const auto& d){
        return d.text==fqsettings::options.Label(key) && d.alpha>0 && d.box.y>=0 && d.box.y<740;
      }));
    }
    bool text = false, title = false;
    for (const auto &d : draw) {
      if (d.type == "text" && !d.text.empty())
        text = true;
      if (d.file.find("main_title.dds") != std::string::npos)
        title = true;
    }
    if (!text) {
      std::cerr << "No text for page " << int(page) << "\n";
      assert(false);
    }
    assert(l.N("pause_background", "visible") == 0);
    assert(l.N("main_press_start", "visible") == 0);
    assert(l.Unsupported().empty());
    if(page==Model::Page::ConfirmNew){
      bool warning=false;
      for(const auto& d:draw)if(d.node==l.Find("confirm_warning"))warning=d.alpha>0&&d.clip.w>0&&d.clip.h>0;
      assert(warning);
    }
    if (page == Model::Page::Main)
      assert(title);
  }
  // Repeat bindings cannot accumulate dynamic rows; all entries remain in
  // the viewport, and selecting long lists scrolls the authored highlight.
  m.Go(Model::Page::Load);
  for (int i = 0; i < 30; ++i)
    m.saves.push_back({"slot", "Game " + std::to_string(i), i});
  m.selected = 25;
  Bind(l, m);
  auto count = l.Nodes().size();
  auto& d=m.saves[m.selected].details;
  d.level=10;d.karma=250;d.seconds=691658;d.number=12;
  std::snprintf(d.name,sizeof(d.name),"Jonesy");
  Bind(l,m,true);
  int visible=0,details=0;
  for(const auto& draw:l.Paint()){
    if(draw.text=="Jonesy" || draw.text=="Level 10: Exemplar" || draw.text=="Play Time: 192.07.38"){
      assert(draw.box.y>=367 && draw.box.y<=449 && draw.alpha>0);
      ++details;
    }
    if(draw.file==PreviewImage){assert(draw.box.y==79 && draw.box.h==288);++details;}
    if(draw.text.rfind("Game ",0)==0 && draw.box.y>=500 && draw.box.y<740){assert(draw.clip.h>0);++visible;}
  }
  assert(visible==5 && details==4 && l.N("saveload_container","height")==240);
  m.paused=true;m.saving=true;
  m.selected=0;
  m.saves.insert(m.saves.begin(),Save{});
  m.saves[1].manual=true;m.saves[1].displayNumber=9;
  Bind(l,m);
  bool create=false,number=false;
  for(const auto& draw:l.Paint()){
    if(draw.text=="[NEW SAVE]")create=draw.box.y==513 && draw.alpha>0;
    if(draw.text=="#9")number=draw.box.y==561 && draw.alpha>0;
    assert(draw.file!=PreviewImage);
  }
  assert(l.N("saveload_container","height")==192);
  assert(create && number && l.Unsupported().empty() && !l.N("main_title","visible"));
  m.saves.erase(m.saves.begin());m.saving=false;m.paused=false;
  m.selected=24;
  Bind(l, m);
  assert(count == l.Nodes().size());
  assert(l.N(l.Find("lb_scrollbar", l.Find("saveload_container")),
             "_current_value") > 0);
}
static void AimSelection() {
  using namespace fqstartup;
  struct Pose {
    struct { float x, y, z, w; } orientation;
    struct { float x, y, z; } position;
  };
  auto panel=fo3loadingpose::Anchor(0,1.55f,0,0,0,0,1);
  Pose p{{0,0,0,1},{0,1.55f,0}};
  auto hit=Project(Page::Games,panel,p);
  assert(hit.inside && hit.target==Target::None); // Gap between games.
  p.position.x=(350-640)*PixelMetres;
  hit=Project(Page::Games,panel,p);
  assert(hit.target==Target::Fallout && std::abs(hit.x-350)<.01f);
  p.position.y=1.55f-(740-400)*PixelMetres;
  assert(Project(Page::Games,panel,p).target==Target::FalloutHelp);
  p.position.y=1.55f;
  p.orientation={0,1,0,0};
  assert(!Project(Page::Games,panel,p).inside); // Pointed away.
  p.position.z=-3;
  p.orientation={0,0,0,1};
  assert(!Project(Page::Games,panel,p).inside); // Behind the panel.
  // Recenter after turning 90 degrees, with a translated headset and controller.
  const float q=std::sqrt(.5f);
  auto turned=fo3loadingpose::Anchor(1,1.5f,2,0,q,0,q);
  Pose rotated{{0,q,0,q},{1,1.5f,2-(930-640)*PixelMetres}};
  auto other=Project(Page::Games,turned,rotated);
  assert(other.target==Target::Vegas && std::abs(other.x-930)<.01f);
  assert(TargetAt(Page::Recovery,390,680)==Target::Primary);
  assert(TargetAt(Page::Guide,920,680)==Target::Back);
  assert(TargetAt(Page::Games,930,720)==Target::VegasHelp);
  assert(TargetAt(Page::Games,930,85)==Target::None);

  State s;
  s.Go(Page::Games);
  s.drawn=true;
  Pointers ptr;
  auto press=[&](Hit left,Hit right,float l,float r,bool tracked=true) {
    bool a=false,b=false;
    float y=0;
    ptr.Input(s,{left,right},{tracked,tracked},{l,r},a,b,y);
    return s.Tick(1,true,a,b,0,y,State::Access|State::Ready);
  };
  press(hit,other,1,1); // Held when opening.
  assert(s.page==Page::Games);
  press(hit,other,0,0);
  press(hit,other,0,1);
  assert(s.selected==1 && s.page==Page::Guide);
  s.Go(Page::Games);s.drawn=true;
  ptr.Reset();
  press({},hit,0,0);
  press({},{},0,1);
  press({},hit,0,1);
  assert(s.page==Page::Games); // Dragging while pressed never confirms.
  press(hit,{},0,0);
  press(hit,{},0,0,false);
  press(hit,{},1,0);
  assert(s.page==Page::Games); // Tracking loss requires a fresh release.
  press(hit,{},0,0);
  assert(press(hit,other,1,0)==Action::Scan && s.selected==0);

  // Help links are distinct from the play targets, even on a ready install.
  auto tap=[&](Target target) {
    ptr.Reset();
    s.drawn=true;
    Hit h{0,0,true,target};
    press({},h,0,0);
    return press({},h,0,1);
  };
  s.Go(Page::Games);
  assert(tap(Target::FalloutHelp)==Action::None && s.page==Page::Guide);
  assert(tap(Target::Primary)==Action::Scan && s.page==Page::Guide);
  assert(tap(Target::Back)==Action::None && s.page==Page::Games);
  s.Go(Page::Recovery);
  assert(tap(Target::Primary)==Action::Scan && s.page==Page::Checking);
}

static void Launcher() {
  using namespace fqstartup;
  State s;
  double now = 0;
  auto tick = [&](bool a=false, bool b=false, float x=0, float y=0, int flags=State::Access | State::Ready) {
    now += .05;
    s.drawn = true;
    return s.Tick(now, true, a, b, x, y, flags);
  };
  tick(true);
  assert(s.page == Page::Logo); // Held during boot.
  tick();
  tick(true,false,0,0,State::Busy);
  assert(s.page == Page::Logo);
  tick(); tick(true);
  assert(s.page == Page::Games && tick(true) == Action::None);
  tick(); tick(false,false,1);
  assert(s.selected == 1);
  tick(); tick(true);
  assert(s.page == Page::Guide); // New Vegas never inherits the Fallout 3 ready flag.
  tick();
  assert(tick(true,false,0,0,0) == Action::Access);
  tick(); tick(false,true);
  tick(); tick(false,false,-1);
  tick(); tick(true,false,0,0,State::Access);
  assert(s.page == Page::Guide);
  tick(); assert(tick(true) == Action::Scan);
  tick(); tick(false,true);
  tick(); assert(tick(true) == Action::Scan);
  assert(tick(false,false,0,0,State::Busy) == Action::None);
  tick(false,false,0,0,State::Access);
  assert(s.page == Page::Guide); // Files removed just before play.
  tick(); tick(false,true);
  tick(); assert(tick(true) == Action::Scan);
  assert(tick() == Action::Open);
  s.Opening();
  s.Failed(now); s.Failed(now+1); s.Failed(now+2);
  assert(s.page == Page::Recovery);
  tick(); assert(tick(true) == Action::Scan);
  assert(tick() == Action::Open);
  s.Opening();
  assert(!s.drawn && s.recenter && !s.attempts);
  s = {};
  for (int i=0; i<55; ++i) tick();
  assert(s.page == Page::Name && s.Fade()>0);
  s.Suspend(); now += 20; tick();
  assert(s.page == Page::Name);
  for (int i=0; i<55; ++i) tick();
  assert(s.page == Page::Games);
}
int main(int argc, char **argv) {
  AimSelection();
  Launcher();
  Navigation();
  Persistence();
  if (argc > 1)
    Original(argv[1]);
  std::cout << "Title menu checks passed\n";
}
