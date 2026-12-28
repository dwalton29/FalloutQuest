// End-to-end checks against the player's own unmodified Fallout3.esm.
#include "ui/pipboy/fo3-pipboy-state.h"
#include "ui/interaction/fo3-compass-state.h"
#include <cassert>
#include <cstdio>
#include <iostream>
#include <unistd.h>
using namespace fo3player;
int main(int argc,char** argv){
  if(argc!=2)return 2;
  auto c=std::make_shared<Catalog>();
  std::string error;
  if(!LoadCatalog(argv[1],*c,error)){std::cerr<<error<<"\n";return 1;}
  c->initial.inCharGen=false;
  Session session(c);
  auto& p=session.player;
  auto form=[&](const char* name){return c->pipboy.formNames.at(name);};
  auto stack=[&](uint32_t id,float condition=1.f){
    for(const auto& s:p.Snapshot().inventory)
      if(s.formId==id&&s.condition==condition)return s.id;
    return uint64_t(0);
  };
  const auto stim=form("stimpak"),gun=form("weap10mmpistol");
  assert(c->pipLight[3]==768&&p.Add(stim,6)&&p.Add(form("radaway"),1));
  assert(p.ChangeActorValueDamage(PlayerRef,25,100,false));
  assert(p.ChangeActorValueDamage(PlayerRef,27,60,false));
  assert(p.ChangeActorValueDamage(PlayerRef,54,450,false));
  assert(p.DamageHealth(60));
  float hp=p.Health();
  int count=p.ItemCount(stim);
  fo3pip::Menu menu;
  using fo3pip::Action;
  menu.Refresh(p);
  menu.Invoke(Action::Alternate,p);
  assert(menu.Invoke(Action::Accept,p));
  assert(p.Snapshot().bodyDamage[0]<100&&p.Snapshot().bodyDamage[2]==60);
  assert(p.Health()==hp&&p.ItemCount(stim)==count-1);
  assert(!p.Use(stack(stim),nullptr,3)&&p.ItemCount(stim)==count-1);
  assert(p.BindHotkey(3,stim)&&p.BindHotkey(4,stim)&&menu.UseShortcut(p,4));
  assert(!p.Snapshot().pipboy.hotkeys[3]&&p.Health()>hp&&p.Snapshot().bodyDamage[2]<60);
  assert(p.Use(stack(form("radaway")))&&p.Snapshot().pipboy.radiation<450);
  assert(p.ChangeActorValueDamage(PlayerRef,29,100,false)&&p.LegSpeed()<1);
  assert(p.Add(gun,1,.2f)&&p.Add(gun,1,.1f));
  auto target=stack(gun,.2f),donor=stack(gun,.1f);
  assert(!p.CombineGear(target,stack(stim)));
  assert(p.CombineGear(target,donor)&&!stack(gun,.2f)&&!stack(gun,.1f));
  assert(menu.Invoke(Action::Secondary,p));
  fo3weapon::WorldPose pose;
  pose.world=0x3c;
  assert(p.DropPipItem(stack(stim),2,pose));
  auto drop=p.Snapshot().worldWeapons.back().instance.id;
  auto interior=std::find_if(c->pipboy.cellWorlds.begin(),c->pipboy.cellWorlds.end(),
      [](const auto& entry){return entry.first&&!entry.second;});
  assert(interior!=c->pipboy.cellWorlds.end()&&p.SetWaypoint(interior->first,10,40));
  auto path="/tmp/pipboy-"+std::to_string(getpid())+".fqps";
  assert(p.Save(path,error)&&p.Restore(path,error));
  std::remove(path.c_str());
  const auto& ui=p.Snapshot().pipboy;
  assert(ui.waypoint.world==interior->first);
  auto frame=fo3compass::Build(p,{interior->first,0,0,0,0},0);
  assert(!frame.icons.empty()&&frame.icons.back().kind==fo3compass::Kind::Waypoint);
  assert(p.SetWaypoint(0,0,0));
  assert(ui.hotkeys[4]==stim&&ui.light&&ui.itemsRepaired==1&&ui.stimpaksUsed==2);
  assert(p.PickupWorldWeapon(drop)&&p.ItemCount(stim)==count-2&&!p.PickupWorldWeapon(drop));
  assert(p.RestInBed(1)&&p.LegSpeed()==1);
  for(auto damage:p.Snapshot().bodyDamage)assert(damage==0);
  std::cout<<"Pip-Boy master integration passed\n";
}
