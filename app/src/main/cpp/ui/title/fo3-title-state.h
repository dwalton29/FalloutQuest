#include "../../fo3-build.h"
#pragma once
#include "../../fo3-settings.h"
#include "fo3-manual-slots.h"
#include "player/fo3-vr-height.h"
#include <functional>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <cstdlib>
#include <dirent.h>
#include <string>
#include <sys/stat.h>
#include <vector>

namespace fo3title {
inline constexpr const char *SaveRoot =
    FQ_PRIVATE_ROOT "/files";
struct Save {
  std::string path, label;
  int64_t modified = 0;
  fqpreview::Details details{};
  uint32_t displayNumber = 0;
  bool manual = false;
};
// Keep the original single save discoverable. New games get independent files;
// starting one never renames, truncates or deletes an existing playthrough.
inline std::vector<Save> Saves(const std::string &root) {
  std::vector<Save> result;
  DIR *dir = opendir(root.c_str());
  if (!dir)
    return result;
  while (auto *entry = readdir(dir)) {
    std::string name = entry->d_name;
    auto path = root + "/" + name;
    const bool manual=!fo3slots::AutoName(name);
    if(manual){
      fo3slots::Slot slot;
      if(!fo3slots::Read(path,slot))continue;
      path=slot.path;
    }
    struct stat st{};
    if (stat(path.c_str(), &st) != 0 || !S_ISREG(st.st_mode))
      continue;
    struct stat pose{};
    if(!stat((path+".arrival").c_str(),&pose) && pose.st_mtime>=st.st_mtime)st=pose;
    char date[64]{};
    std::tm tm{};
    localtime_r(&st.st_mtime, &tm);
    std::strftime(date, sizeof(date), "%d %b %Y %H:%M", &tm);
    result.push_back(
        {path,
         std::string(name == "player-state.fqps" ? "Current game - "
                                                 : "Game - ") +
             date,
         int64_t(st.st_mtime)*1000000000LL+st.st_mtim.tv_nsec});
    result.back().manual=manual;
    if(manual)result.back().displayNumber=uint32_t(std::strtoul(name.c_str()+7,nullptr,10));
  }
  closedir(dir);
  for (auto& save : result)
    if (fqpreview::Read(save.path,save.details))
      fqpreview::latest = std::max(fqpreview::latest,save.details.number);
  std::sort(result.begin(), result.end(), [](const Save &a, const Save &b) {
    if(a.modified!=b.modified)return a.modified>b.modified;
    if(a.details.number!=b.details.number)return a.details.number>b.details.number;
    return a.path>b.path;
  });
  // Old playthroughs have no original counter. Number those chronologically.
  uint32_t ordinal = 0;
  for (auto it=result.rbegin(); it!=result.rend(); ++it)
    if(!it->manual)it->displayNumber = it->details.number ? it->details.number : ++ordinal;
  fqpreview::latest = std::max(fqpreview::latest,ordinal);
  return result;
}
inline std::string NewPath(const std::string &root, uint64_t stamp) {
  for (unsigned i = 0; i < 10000; ++i) {
    auto p = root + "/playthrough-" + std::to_string(stamp) + "-" +
             std::to_string(i) + ".fqps";
    struct stat s{};
    if (stat(p.c_str(), &s) != 0)
      return p;
  }
  return {};
}
struct VrOptions {
  fo3vrheight::Settings* vrSettings=nullptr;
  std::function<bool()> calibrateHeight,resetHeight,saveVrSettings;
};
struct Model {
  VrOptions vr;
  std::vector<std::string> choices;
  std::string heading, feedback;
  bool canSave=true;
  enum class Page {
    Main,
    Load,
    Settings,
    Gameplay,
    Display,
    Audio,
    VrSettings,
    Panel,
    Prompt,
    Controls,
    ConfirmNew,
    ConfirmQuit,
    Notice,
    Credits
  };
  enum class Action { None, Continue, NewGame, Quit, Recenter, Preferences, Volume };
  Page page = Page::Main;
  size_t selected = 0, creditsPage = 0;
  uint64_t revision = 0;
  std::vector<Save> saves;
  std::vector<std::string> credits;
  std::array<float, 4> volume{1, .3f, 1, 1};
  std::string notice, loadPath;
  bool paused=false, saving=false;
  bool open = true, neutral = false, aDown = false, bDown = false;
  int axisY = 0, axisX = 0;
  double repeatY = 0, repeatX = 0;
  size_t Count() const {
    switch (page) {
    case Page::Main:
      return paused?(FqDebugMenu?8:7):6;
    case Page::Load:
      return saves.size();
    case Page::Display:
    case Page::Settings:
      return 6;
    case Page::Gameplay:
      return 4;
    case Page::Panel:
      return choices.size();
    case Page::VrSettings:
      return vr.vrSettings ? 5 + (fqsettings::Count - fqsettings::Turning) : 1;
    case Page::Audio:
      return 5;
    case Page::Controls:
    case Page::Notice:
      return 1;
    case Page::Credits:
      return 3;
    default:
      return 2;
    }
  }
  void Go(Page next) {
    feedback.clear();
    page = next;
    selected = 0;
    ++revision;
  }
  void Notice(std::string text) {
    notice = std::move(text);
    Go(Page::Notice);
  }
  void Move(int d) {
    const auto n = Count();
    if (n) {
      selected = (selected + n + d) % n;
      ++revision;
    }
  }
  void Back() {
    if (paused && page == Page::Notice) { Go(Page::Settings); return; }
    const auto from = page;
    if (from == Page::Gameplay || from == Page::Display || from == Page::Audio || from == Page::Controls || from == Page::VrSettings) {
      Go(Page::Settings);
      selected = from == Page::Gameplay ? 0 : from == Page::Display ? 1 :
                 from == Page::Audio ? 2 : from == Page::Controls ? 3 : 4;
    } else {
      Go(Page::Main);
      if (from == Page::Settings) selected = 3;
      if (from == Page::Load) selected = 2;
    }
  }
  Action Adjust(int d) {
    if (page==Page::Gameplay || page==Page::Display || (page==Page::VrSettings && selected>=5)) {
      if(selected>=Count())return Action::None;
      const auto start=page==Page::Gameplay?fqsettings::Difficulty:
                       page==Page::Display?fqsettings::Brightness:fqsettings::Turning;
      fqsettings::options.Adjust(fqsettings::Key(start+selected-(page==Page::VrSettings?5:0)),d);
      feedback.clear();
      ++revision;
      return Action::Preferences;
    }
    if (page == Page::VrSettings && vr.vrSettings) {
      auto& v = *vr.vrSettings;
      if (selected == 0)
        v.adjustment = std::clamp(int(std::round(v.adjustment*100))+d,-50,50)/100.f;
      else if (selected == 2)
        v.physicalCrouch = !v.physicalCrouch;
      else if (selected == 3)
        v.crouchDrop = std::clamp(int(std::round(v.crouchDrop*100))+d,15,50)/100.f;
      else return Action::None;
      feedback = vr.saveVrSettings && !vr.saveVrSettings() ? "Could not save VR settings" : "";
      ++revision;
      return Action::None;
    }
    if (page != Page::Audio || selected >= 4)
      return Action::None;
    volume[selected] = std::clamp(volume[selected] + d * .05f, 0.f, 1.f);
    ++revision;
    return Action::Volume;
  }
  Action Confirm() {
    switch (page) {
    case Page::Main:
      switch (selected) {
      case 0:
        if (saves.empty()) {
          Notice("No saved games are available.");
          break;
        }
        loadPath = saves.front().path;
        return Action::Continue;
      case 1:
        Go(Page::ConfirmNew);
        break;
      case 2:
        if (saves.empty())
          Notice("No saved games are available.");
        else
          Go(Page::Load);
        break;
      case 3:
        Go(Page::Settings);
        break;
      case 4:
        if (credits.empty())
          Notice("Install the original Data/Credits.txt to view the credits.");
        else
          Go(Page::Credits);
        break;
      case 5:
        Go(Page::ConfirmQuit);
        selected = 1;
        break;
      }
      break;
    case Page::Load:
      if (selected < saves.size()) {
        loadPath = saves[selected].path;
        return Action::Continue;
      }
      break;
    case Page::Settings: {
      constexpr Page pages[]{Page::Gameplay,Page::Display,Page::Audio,Page::Controls,Page::VrSettings};
      if(selected>=5)return Action::Recenter;
      Go(pages[selected]);
      break;
    }
    case Page::Gameplay:
    case Page::Display:
      return Adjust(1);
    case Page::VrSettings:
      if (!vr.vrSettings) Back();
      else if (fqsettings::options[fqsettings::Seated] && (selected == 1 || selected == 4)) {
        feedback="Switch to Standing before calibration.";
        ++revision;
      } else if (selected == 1 || selected == 4) {
        const bool reset = selected == 4;
        auto& apply = reset ? vr.resetHeight : vr.calibrateHeight;
        const bool ok = apply && apply();
        feedback = ok ? (reset ? "Standing view reset" : "Standing height calibrated")
                      : "Stand upright with headset tracking available";
        if (ok && vr.saveVrSettings && !vr.saveVrSettings())
          feedback = "Could not save VR settings";
        ++revision;
      } else return Adjust(1);
      break;
    case Page::Audio:
      if (selected == 4) {
        volume = {1, .3f, 1, 1};
        ++revision;
        return Action::Volume;
      }
      break;
    case Page::ConfirmNew:
      if (selected == 0)
        return Action::NewGame;
      Go(Page::Main);
      break;
    case Page::ConfirmQuit:
      if (selected == 0)
        return Action::Quit;
      Go(Page::Main);
      break;
    case Page::Credits:
      if (selected == 2)
        Go(Page::Main);
      else {
        if (selected == 0 && creditsPage)
          --creditsPage;
        if (selected == 1 && (creditsPage + 1) * 12 < credits.size())
          ++creditsPage;
        ++revision;
      }
      break;
    default:
      Back();
      break;
    }
    return Action::None;
  }
  // Focus loss and first opening require a real neutral sample. Edges cannot
  // leak into gameplay or confirm twice while a button is held.
  template <class FocusSound>
  Action Input(bool a, bool b, float x, float y, double now, bool focused,
               FocusSound sound) {
    bool ae = a && !aDown, be = b && !bDown;
    aDown = a;
    bDown = b;
    if (!focused) {
      neutral = false;
      axisY = axisX = 0;
      return Action::None;
    }
    if (!neutral) {
      if (!a && !b && std::abs(x) < .25f && std::abs(y) < .25f)
        neutral = true;
      return Action::None;
    }
    auto step = [&](float value, int &old, double &repeat) {
      int d = value > .65f ? 1 : value < -.65f ? -1 : 0;
      if (!d) {
        old = 0;
        return 0;
      }
      if (old != d || now >= repeat) {
        repeat = now + (old != d ? .35 : .12);
        old = d;
        return d;
      }
      return 0;
    };
    if (int d = step(y, axisY, repeatY)) {
      Move(-d);
      sound("UIMenuFocus");
    }
    Action action = Action::None;
    if (int d = step(x, axisX, repeatX)) {
      const auto before = revision;
      action = Adjust(d);
      if (revision != before)
        sound("UIMenuPrevNext");
    }
    if (be) {
      Back();
      sound("UIMenuCancel");
    } else if (ae) {
      action = Confirm();
      sound("UIMenuOK");
    }
    return action;
  }
};
inline void ReadVolumes(Model &m, const std::string &root) {
  if (FILE *f = std::fopen((root + "/menu-audio.cfg").c_str(), "r")) {
    std::array<float, 4> v{};
    bool ok = std::fscanf(f, "%f %f %f %f", &v[0], &v[1], &v[2], &v[3]) == 4;
    std::fclose(f);
    if (ok && std::all_of(v.begin(), v.end(), [](float n) {
          return std::isfinite(n) && n >= 0 && n <= 1;
        }))
      m.volume = v;
  }
}
inline bool WriteVolumes(const Model &m, const std::string &root) {
  auto path = root + "/menu-audio.cfg", tmp = path + ".tmp";
  FILE *f = std::fopen(tmp.c_str(), "w");
  if (!f)
    return false;
  bool ok = std::fprintf(f, "%.3f %.3f %.3f %.3f\n", m.volume[0], m.volume[1],
                         m.volume[2], m.volume[3]) > 0;
  if (std::fclose(f) != 0)
    ok = false;
  if (ok)
    ok = std::rename(tmp.c_str(), path.c_str()) == 0;
  if (!ok)
    std::remove(tmp.c_str());
  return ok;
}
} // namespace fo3title
