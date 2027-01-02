#include "player/fo3-vr-tracking.h"
#include "ui/pipboy/fo3-pipboy-assets.h"
#include "ui/pipboy/fo3-pipboy-state.h"
#include <cassert>
#include <iostream>
using namespace fo3pip;
static fo3player::Player Player() {
  fo3player::Catalog c;
  fo3player::Item w;
  w.formId = 1;
  w.name = "Weapon";
  w.kind = fo3player::ItemKind::Weapon;
  c.items[1] = w;
  fo3player::Item misc;
  misc.formId = 2;
  misc.name = "Abraxo Cleaner";
  c.items[2] = misc;
  return fo3player::Player(std::move(c));
}
int main() {
  assert(MenuAssetValid("menus\\main\\map_menu.xml",
                        R"(<menu name="MapMenu"><id> &pipboymenu; </id>)"));
  assert(!MenuAssetValid("menus\\main\\map_menu.xml", "&pipboy;"));
  const View good{true, true, .4f, 1, 1};
  Activation a;
  auto down = good;
  down.raised = false;
  a.Step(down, 0);
  assert(a.phase == Phase::Dormant); // 1
  auto away = good;
  away.facing = -1;
  a.Step(away, 0);
  assert(!a.Focus()); // 2
  auto far = good;
  far.distance = 1;
  a.Step(far, 0);
  assert(a.phase == Phase::Dormant); // 3
  a.Step(good, 1);
  assert(a.phase == Phase::Candidate); // 4
  a.Step(good, 1.151);
  assert(a.Focus()); // 5
  auto jitter = good;
  jitter.distance = .7f;
  jitter.facing = .65f;
  jitter.cone = .7f;
  a.Step(jitter, 2);
  assert(a.Focus()); // 6
  a.Step(away, 3);
  assert(!a.Focus());
  a.Step(good, 4);
  a.Step(good, 4.2);
  a.Step(down, 5);
  assert(!a.Focus()); // 7
  a.Step(good, 6);
  a.Step(good, 6.2);
  a.Step({}, 7);
  assert(!a.Focus()); // 8
  a.Step(good,8,true);a.Step(good,8.2,true);
  assert(a.Focus()&&!a.expanded);
  a.Step(good,8.3,false);a.Step(good,8.4,true);
  assert(a.Focus()&&a.expanded);
  a.Step(down,8.5,true);a.Step({},8.6,false);
  assert(a.Focus()&&a.expanded);
  a.Step(good,8.7,true);
  assert(a.Focus()&&!a.expanded);
  a.Step(good,8.8,false);a.Step(good,8.9,true);
  a.Step(down,9,false);a.Step(down,9.1,true);
  assert(!a.Focus()&&!a.expanded);
  a.Step(good,10);a.Step(good,10.2);a.Step(good,10.3,true);
  assert(a.expanded);
  a.Step(good,10.4,false,false);
  assert(!a.Focus()&&!a.expanded);
  {
    fo3player::Catalog catalog;
    auto &visible=catalog.pipboy.quests[10];visible.name="Visible quest";visible.objectiveOrder={1};visible.objectives[1].text="Objective";
    auto &internal=catalog.pipboy.quests[11];internal.objectiveOrder={1};internal.objectives[1].text="Internal objective";
    catalog.pipboy.quests[12].name="Not in journal yet";
    fo3player::Player quests(std::move(catalog));
    assert(quests.StartQuest(10)&&quests.StartQuest(11)&&quests.StartQuest(12));
    assert(quests.SetObjective(10,1,true,fo3pipdata::Completion::Active));
    assert(quests.SetObjective(11,1,true,fo3pipdata::Completion::Active));
    Menu journal;journal.tab=Tab::Data;journal.page=2;journal.Refresh(quests);
    assert(journal.rows.size()==1&&journal.rows[0]==10);
    assert(quests.SetObjective(10,1,false,fo3pipdata::Completion::Complete));
    journal.Refresh(quests);assert(journal.rows.size()==1&&journal.rows[0]==10);
  }
  {
    auto copies=Player();Menu items;items.tab=Tab::Items;
    assert(copies.Add(1,3));items.Refresh(copies);
    assert(items.rows.size()==1&&items.inventoryCounts.at(items.rows.front())==3);
    const auto representative=items.rows.front();
    assert(copies.Equip(representative));items.Refresh(copies);
    assert(items.rows.size()==2&&items.inventoryCounts.at(representative)==1);
  }
  auto p = Player();
  Menu m;
  assert(m.BeginFrame(1));
  assert(!m.BeginFrame(1)); // 9
  assert(!m.BeginFrame(1));
  assert(m.BeginFrame(2)); // 10 stereo cannot advance
  m.Invoke(Action::NextTab, p);
  m.Refresh(p);
  auto n = m.rebuilds;
  p.Add(1, 1);
  m.Refresh(p);
  assert(m.rebuilds == n + 1 && m.rows.size() == 1); // 11
  n = m.rebuilds;
  for (int i = 0; i < 100; ++i)
    m.Refresh(p);
  assert(n == m.rebuilds); // 12
  for (int i = 0; i < 100; ++i)
    m.Invoke(Action::Down, p);
  assert(m.selected == 0); // 13
  assert(m.Invoke(Action::Accept, p));
  assert(p.Snapshot().inventory[0].equipped);
  assert(m.Invoke(Action::Accept, p));
  assert(!p.Snapshot().inventory[0].equipped); // 14
  Input input;
  int actions = 0;
  auto action = [&](Action) { ++actions; };
  input.Step(true, 0, 0, false, false, 1, action);
  assert(!input.WorldA(true)); // 15
  input.Step(false, 0, 0, false, false, 2, action);
  assert(input.WorldA(true)); // 16
  m.dirty = true;
  assert(!m.NeedsRedraw(false));
  assert(m.NeedsRedraw(true));
  m.dirty = false;
  assert(!m.NeedsRedraw(true)); // 18
  input.Step(true, .8f, 0, true, false, 3, action);
  input.Step(true, .8f, 0, true, false, 3.1, action);
  assert(actions == 0);
  input.Step(false, .8f, 0, true, false, 4, action);
  assert(!input.WorldA(true));
  input.Step(false, 0, 0, false, false, 4.1, action);
  assert(input.WorldA(true));
  auto view =
      Measure(true, {0, 1.3f, -.4f}, {0, 0, 1}, {0, 1.5f, 0}, {0, 0, -1},
              {0, 1.3f, -.4f}, {-.2f, 1.4f, 0}, {0, 1.35f, -.4f}, true);
  assert(Enter(view));
  // The production XR flag extraction -> selection -> view -> activation path.
  for (bool rightTracked : {false, true}) {
    (void)rightTracked;
    auto tracked = fo3vr::LocationTracking(15, 3, 12);
    fo3vr::PipboyTracking tracking;
    bool available = tracking.Step(true, false, true, tracked, tracked, {}, 0);
    auto presented =
        Measure(available, {0, 1.3f, -.4f}, {0, 0, 1}, {0, 1.5f, 0}, {0, 0, -1},
                {0, 1.3f, -.4f}, {-.2f, 1.4f, 0}, {0, .9f, -.4f}, true);
    Activation physical;
    physical.Step(presented, 0);
    physical.Step(presented, .151);
    assert(physical.Focus()); // low hand pivot does not veto a raised screen
    presented.valid =
        tracking.Step(true, false, true, tracked, {true, false}, tracked, .2);
    physical.Step(presented, .2);
    assert(physical.Focus());
    presented.valid =
        tracking.Step(true, false, true, tracked, {true, false}, {}, .39);
    physical.Step(presented, .39);
    assert(physical.Focus());
    presented.valid =
        tracking.Step(true, false, true, tracked, {true, false}, {}, .41);
    physical.Step(presented, .41);
    assert(!physical.Focus());
  }
  // Right stick/A/B -> production menu actions, rather than direct Invoke
  // tests alone. Entering focus requires neutral; world A remains consumed.
  {
    fo3player::Catalog catalog;
    fo3player::Item item;
    item.formId = 1;
    item.name = "A";
    item.kind = fo3player::ItemKind::Weapon;
    catalog.items[1] = item;
    item.formId = 3;
    item.name = "B";
    catalog.items[3] = item;
    fo3player::Player player(std::move(catalog));
    player.Add(1, 1);
    player.Add(3, 1);
    Menu menu;
    menu.Refresh(player);
    Input controls;
    double now = 10;
    auto invoke = [&](Action action) { menu.Invoke(action, player); };
    auto step = [&](float x, float y, bool a, bool b, float grip = 0) {
      now += .02;
      controls.Step(true, x, y, a, b, grip, now, menu.MapInteraction(), invoke);
    };
    auto neutral = [&]() { step(0, 0, false, false); };
    neutral();
    assert(menu.tab == Tab::Stats);
    step(0, 0, false, false, 1);
    assert(menu.tab == Tab::Items);
    for (int i = 0; i < 100; ++i)
      step(0, 0, false, false, 1);
    assert(menu.tab == Tab::Items);
    neutral();
    step(0, 0, false, false, 1);
    assert(menu.tab == Tab::Data);
    neutral();
    step(0, 0, false, false, 1);
    assert(menu.tab == Tab::Stats);
    neutral();
    step(1, 0, false, false);
    assert(menu.tab == Tab::Stats && menu.page == 1);
    for (int i = 0; i < 100; ++i)
      step(1, 0, false, false);
    assert(menu.page == 1);
    neutral();
    step(-1, 0, false, false);
    assert(menu.page == 0);
    neutral();
    step(0, 0, false, false, 1);
    assert(menu.tab == Tab::Items);
    neutral();
    step(0, 0, true, false);
    assert(player.Snapshot().inventory[0].equipped);
    assert(!controls.WorldA(true));
    neutral();
    step(0, 0, true, false);
    assert(!player.Snapshot().inventory[0].equipped);
    neutral();
    step(0, -1, false, false);
    assert(menu.selected == 1);
    neutral();
    step(0, 0, true, false);
    assert(player.Snapshot().inventory[1].equipped);
    neutral();
    step(0, 0, false, false, 1);
    assert(menu.tab == Tab::Data && menu.page == 0);
    neutral();
    step(0, 0, true, false);
    assert(menu.MapInteraction());
    neutral();
    menu.map.centre = {.5f, .5f};
    menu.Pan(.5f, .5f, .1f);
    assert(menu.map.centre.x > .5f && menu.map.centre.y < .5f);
    step(1, 0, false, false);
    assert(menu.page == 0);
    neutral();
    step(0, 0, false, true);
    assert(!menu.MapInteraction());
    neutral();
    step(1, 0, false, false);
    assert(menu.page == 1);
    neutral();
    // Closing while A held cannot trigger world A; release restores it.
    controls.Step(false, 0, 0, true, false, ++now, invoke);
    assert(!controls.WorldA(true));
    controls.Step(false, 0, 0, false, false, ++now, invoke);
    assert(controls.WorldA(true));
  }
  // Ordinary oblique screen presentation has a broad entry region and a
  // wider stay region, with the existing temporal intentionality preserved.
  for (float facing : {0.f, 30.f, 55.f})
    for (float cone : {0.f, 25.f, 50.f}) {
      auto oblique = view;
      oblique.facing = std::cos(facing * 3.14159265f / 180);
      oblique.cone = std::cos(cone * 3.14159265f / 180);
      assert(Enter(oblique));
    }
  auto torsoLag =
      Measure(true, {0, 1.3f, -.4f}, {0, 0, 1}, {0, 1.5f, 0}, {0, 0, -1},
              {0, 1.3f, .5f}, {-.2f, 1.4f, 0}, {0, 1.35f, .5f}, true);
  assert(Enter(torsoLag));
  auto behind =
      Measure(true, {0, 1.3f, .4f}, {0, 0, -1}, {0, 1.5f, 0}, {0, 0, -1},
              {0, 1.3f, .4f}, {-.2f, 1.4f, 0}, {0, 1.35f, .4f}, true);
  assert(!Enter(behind));
  m.Invoke(Action::Back, p);
  for (int i = 0; i < 3; ++i)
    m.Invoke(Action::NextPage, p);
  assert(m.page == 3);
  p.Add(2, 2);
  m.Refresh(p);
  assert(m.rows.size() == 1);
  assert(Menu::Stack(p, m.rows[0])->count == 2);
  std::cout << "Pip-Boy pose, hysteresis, stereo, revision, canonical equip "
               "and focus tests passed\n";
}
