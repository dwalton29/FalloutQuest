#pragma once
#include "fo3-title-state.h"
#include "fo3-karma-label.h"
#include "ui/menu/fo3-menu-layout.h"
#include "ui/menu/fo3-menu-strings.h"
namespace fo3title {
inline std::string Label(const std::string &key) {
  auto i = fo3menu::StringDefaults().find(key);
  return i == fo3menu::StringDefaults().end() ? key : i->second;
}
// Native bindings for StartMenu's source-defined dynamic list and warning
// slots. Geometry, text styling, highlights and scrolling remain in the
// original XML.
inline constexpr const char* PreviewImage="FQSavePreview";
inline void Bind(fo3menu::Layout &l, const Model &m, bool hasImage=false) {
  l.Reset();
  l.strings = [](const std::string &key) -> fo3menu::Value {
    return Label(key);
  };
  l.Set(l.Globals(), "_Has360Controller", 0.);
  l.Set(l.Root(), "alpha", 255.);
  l.Set(l.Root(), "user0", 0.);
  l.Set(l.Root(), "user5", 0.);
  for (const char *name :
       {"pause_background", "main_press_start", "main_version",
        "saveload_screenshot", "saveload_playername", "saveload_playerlevel",
        "saveload_playtime", "main_device_button", "main_defaults_button",
        "main_back_button", "settings_container", "options_container",
        "saveload_container", "confirm_container"})
    l.Set(name, "visible", 0.);
  l.Set("main_title", "visible", m.paused?0.:1.);
  l.Set("main_title", "alpha", 255.);
  using Page = Model::Page;
  const float height=l.N(l.Root(),"_item_height");
  std::vector<std::string> root={Label("sContinue"),Label(m.paused?"sSave":"sNew"),
    Label("sLoad"),Label("sSettings"),m.paused?Label("sQuit"):"Credits",m.paused?"Debug":Label("sQuit")};
  if(m.paused){
    if(!FqDebugMenu)root.pop_back();
    root.push_back("Wait");root.push_back("Rest");
  }
  if(m.paused && m.page==Page::Main && m.choices.size()==root.size())root=m.choices;
  std::vector<std::string> labels;
  std::string question,message;
  const bool settings=m.page==Page::Settings || m.page==Page::Gameplay || m.page==Page::Display || m.page==Page::Audio ||
      m.page==Page::VrSettings || m.page==Page::Controls;
  switch (m.page) {
  case Page::Main:
    labels=root;
    break;
  case Page::Load:
    if (m.selected < m.saves.size()) {
      const auto& detail = m.saves[m.selected].details;
      const int list = l.Find("saveload_container");
      l.Set(list,"visible",1.);
      l.Set(list,"_alpha",255.);
      l.Set(list,"_enabled",1.);
      // list_box.xml clips its children. The original engine supplies the
      // viewport height after StartMenu resolves title vs in-game row count.
      const size_t rows=std::clamp(int(l.N(list,"_number_of_visible_items")),1,8);
      l.Set(list,"height",double(rows)*height);
      const size_t first=m.selected<rows?0:m.selected+1-rows;
      const double scroll=double(first)*height;
      const int bar=l.Find("lb_scrollbar",list);
      l.Set(bar,"_current_value",scroll);
      l.Set(bar,"_total_height",height*double(m.saves.size()));
      l.Set(bar,"_number_of_items",double(m.saves.size()));
      l.Set(list,"_scroll_delta",1.);
      l.Set(list,"_selected_height",height);
      l.Set(list,"_highlight_y",double(m.selected-first)*height);
      for(size_t i=first;i<std::min(first+rows,m.saves.size());++i){
        const auto& save=m.saves[i];
        const bool create=m.saving && i==0;
        int row=l.Instantiate(create?"lb_newsave_template":"lb_saveload_template",list);
        if(create)l.Set(row,"string",std::string("[NEW SAVE]"));
        else {
          l.Set(row,"user0",save.manual?"#"+std::to_string(save.displayNumber):std::string("AUTO"));
          l.Set(row,"user1",save.details.location[0]?std::string(save.details.location):save.label);
        }
        l.Set(row,"listindex",double(i));
        l.Set(row,"_y",double(i)*height);
        l.Set(row,"_enabled",1.);
        l.Set(row,"_selected",double(i==m.selected));
        l.Set(row,"mouseover",double(i==m.selected));
      }
      l.Set("saveload_screenshot","filename",std::string(PreviewImage));
      l.Set("saveload_screenshot","width",512.);
      l.Set("saveload_screenshot","height",288.);
      l.Set("saveload_screenshot","visible",double(hasImage));
      for(auto name:{"saveload_playername","saveload_playerlevel","saveload_playtime"})
        l.Set(name,"visible",double(detail.level!=0));
      l.Set("saveload_playername","string",std::string(detail.name));
      l.Set("saveload_playerlevel","string",fqpreview::Level(detail.level,detail.karma));
      l.Set("saveload_playtime","string",fqpreview::Time(detail));
    }
    break;
  case Page::Settings:
    labels={"Gameplay","Display",Label("sAudio"),Label("sControls"),"VR","Recenter"};
    break;
  case Page::Gameplay:
  case Page::Display: {
    const int first=m.page==Page::Gameplay?fqsettings::Difficulty:fqsettings::Brightness;
    for(size_t i=0;i<m.Count();++i)
      labels.push_back(fqsettings::options.Label(fqsettings::Key(first+i)));
    message=m.feedback;
    break;
  }
  case Page::VrSettings: {
    const auto* v=m.vr.vrSettings;
    if(!v){labels={Label("sBack")};message="Tracking settings unavailable";break;}
    char text[96];
    std::snprintf(text,sizeof text,"Height adjustment: %+.0f cm",v->adjustment*100);
    labels.push_back(text);
    std::snprintf(text,sizeof text,"Calibrate standing height (%.0f cm)",v->standing*100);
    labels.push_back(text);
    labels.push_back(std::string("Physical crouching: ")+(v->physicalCrouch?"On":"Off"));
    std::snprintf(text,sizeof text,"Crouch detection drop: %.0f cm",v->crouchDrop*100);
    labels.push_back(text);
    labels.push_back("Reset to standing height");
    for(int i=fqsettings::Turning;i<fqsettings::Count;++i)
      labels.push_back(fqsettings::options.Label(fqsettings::Key(i)));
    message=m.feedback;
    if(message.empty() && m.selected==5+(fqsettings::GuidedAmmo-fqsettings::Turning))
      message="Show reload steps and highlight where to reach.";
    else if(message.empty() && m.selected==5+(fqsettings::ButtonReload-fqsettings::Turning))
      message="Choose hands-on reloading or press B to reload.";
    else if(message.empty() && fqsettings::options[fqsettings::Seated])
      message="Physical crouching is disabled while seated.";
    else if(message.empty() && m.selected==1)message="Stand upright before calibrating.";
    break;
  }
  case Page::Panel:
  case Page::Prompt:
    labels=m.choices;question=m.heading;message=m.notice;
    break;
  case Page::Audio: {
    const char *names[] = {"sMasterVolume", "sMusicVolume", "sEffectsVolume",
                           "sVoiceVolume"};
    for (size_t i = 0; i < 4; ++i)
      labels.push_back(Label(names[i]) + ": " +
                       std::to_string(int(m.volume[i] * 100 + .5f)) + "%");
    labels.push_back(Label("sDefaults"));
    break;
  }
  case Page::Controls:
    message = "Right stick: select / adjust\nA: confirm    B: back\n" +
        std::string(m.paused?"Menu: resume":"Menu: recenter");
    labels = {Label("sBack")};
    break;
  case Page::ConfirmNew:
    question = "Start a new game?";
    message = "Your existing saves will be kept.\nCharacter creation and the childhood sequence are still in development.";
    labels = {Label("sYes"), Label("sNo")};
    break;
  case Page::ConfirmQuit:
    question = "Return to game selection?";
    labels = {Label("sYes"), Label("sNo")};
    break;
  case Page::Notice:
    message = m.notice;
    labels = {Label("sBack")};
    break;
  case Page::Credits:
    for (size_t i = m.creditsPage * 12;
         i < std::min(m.credits.size(), (m.creditsPage + 1) * 12); ++i)
      message += m.credits[i] + "\n";
    labels = {"Previous", "Next", Label("sBack")};
    break;
  }
  auto rows=[&](const char* name,const std::vector<std::string>& items,
                size_t selected,double width,bool active,bool main){
    const int parent=l.Find(name);
    const size_t count=std::min<size_t>(items.size(),10);
    const size_t first=selected<count?0:selected+1-count;
    l.Set(parent,"visible",1.);
    l.Set(parent,"alpha",255.);
    l.Set(parent,"_alpha",255.);
    l.Set(parent,"_enabled",double(active));
    l.Set(parent,"width",width);
    // Leave a margin below the ten VR rows on the original 768px canvas.
    if(!main && active && m.page==Page::VrSettings)
      l.Set(parent,"y",720.-count*height);
    l.Set(parent,"height",double(count)*height);
    l.Set(parent,"_number_of_visible_items",double(count));
    l.Set(parent,"_highlight_y",double(selected-first)*height);
    l.Set(parent,"_selected_height",height);
    l.Set(parent,"_scroll_delta",1.);
    const int bar=l.Find("lb_scrollbar",parent);
    l.Set(bar,"_current_value",double(first)*height);
    l.Set(bar,"_total_height",double(items.size())*height);
    l.Set(bar,"_number_of_items",double(items.size()));
    for(size_t i=first;i<std::min(first+count,items.size());++i){
      const int row=l.Instantiate("lb_item_template",parent);
      const bool disabled=main && (m.paused ? i==1 && !m.canSave :
                                                (i==0 || i==2) && m.saves.empty());
      l.Set(row,"string",items[i]);
      l.Set(row,"listindex",double(i));
      l.Set(row,"_y",double(i)*height);
      l.Set(row,"_enabled",double(!disabled));
      l.Set(row,"_selected",double(i==selected));
      l.Set(row,"mouseover",double(i==selected));
    }
  };
  if(settings || m.page==Page::Load){
    rows("main_container",root,settings?3:m.saving?1:2,230.,false,true);
    if(settings)rows("settings_container",labels,m.selected,m.page==Page::VrSettings?790.:650.,true,false);
  }else{
    rows("main_container",labels,m.selected,m.page==Page::Panel?1000.:230.,true,m.page==Page::Main);
  }
  if(!question.empty() || !message.empty()){
    // Authored question and warning tiles share one clip window. Keep long
    // debug descriptions above their list and help above the settings column.
    const bool header=m.page==Page::Panel || settings;
    const double width=header?1080.:810.;
    l.Set("confirm_container","visible",1.);
    l.Set("confirm_container","alpha",255.);
    l.Set("confirm_container","_alpha",255.);
    l.Set("confirm_container","x",header?100.:80.);
    l.Set("confirm_container","y",header?20.:m.page==Page::Credits?110.:336.);
    l.Set("confirm_container","width",width);
    l.Set("confirm_container","height",header?215.:720.);
    l.Set("confirm_question","visible",double(!question.empty()));
    l.Set("confirm_question","string",question);
    l.Set("confirm_question","x",width-12);
    l.Set("confirm_question","y",0.);
    l.Set("confirm_warning","visible",double(!message.empty()));
    l.Set("confirm_warning","string",message);
    l.Set("confirm_warning","x",0.);
    l.Set("confirm_warning","y",question.empty()?0.:height);
    l.Set("confirm_warning","wrapwidth",width);
    l.Set("main_title","visible",0.);
  }
}
} // namespace fo3title
