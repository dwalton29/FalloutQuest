#pragma once
#include "player/fo3-stack-group.h"
#include "ui/menu/fo3-barter-controls.h"
#include "world/interaction/fo3-loot-cursor.h"
#include <array>
#include <map>

namespace fo3transfer {
struct Row {
  fo3player::Stack stack;
  std::vector<uint64_t> ids;
  int32_t count = 0;
  bool allowed = false, crime = false;
};
struct Pane {
  std::vector<Row> rows;
  fo3loot::Cursor cursor;
  int filter = -1;
};
struct Menu {
  uint32_t reference = 0;
  bool depositing = false, leftDown = false, rightDown = false;
  int quantity = 0;
  uint64_t revision = UINT64_MAX, displayRevision = 0;
  std::array<float,3> anchor{};
  Pane panes[2];
  std::string name, status;
  fo3loot::Cursor amountCursor, horizontalCursor;
  Pane& Active() { return panes[depositing ? 0 : 1]; }
  void Refresh(const fo3player::Player& player) {
    revision = player.Revision();
    for (int side = 0; side < 2; ++side) {
      auto& pane = panes[side];
      pane.rows.clear();
      const auto* inventory = side ? player.ContainerContents(reference) : &player.Snapshot().inventory;
      std::map<fo3player::InventoryGroupKey,size_t> groups;
      if (inventory) for (const auto& stack : *inventory) {
        const auto& item = player.Definitions().items.at(stack.formId);
        if (!item.playable || item.name.empty() || !fo3barter::InCategory(item,pane.filter)) continue;
        const auto entry = groups.emplace(fo3player::InventoryGroup(stack),pane.rows.size());
        if (entry.second) {
          Row row;
          row.stack = stack;
          row.allowed = side ? player.CanTakeContainerStack(reference,stack.id) : player.CanStoreContainerStack(reference,stack);
          row.crime = side && player.ContainerStackOwnership(reference,stack.id).Theft();
          pane.rows.push_back(std::move(row));
        }
        auto& row = pane.rows[entry.first->second];
        row.ids.push_back(stack.id);
        row.count += std::min(INT32_MAX-row.count,stack.count);
      }
      const auto& items = player.Definitions().items;
      std::stable_sort(pane.rows.begin(),pane.rows.end(),[&](const Row& a,const Row& b) {
        return items.at(a.stack.formId).name < items.at(b.stack.formId).name;
      });
      pane.cursor.Target(reference,pane.rows.size());
    }
    ++displayRevision;
  }
  bool Input(fo3player::Player& player,double time,float stick,bool a,bool b,bool x,
             float horizontal,float leftTrigger,float rightTrigger) {
    if (!player.CanLootContainer(reference)) { reference=0; return false; }
    const bool left = leftTrigger>.5f, right = rightTrigger>.5f;
    const bool switchLeft = left && !leftDown, switchRight = right && !rightDown;
    leftDown=left; rightDown=right;
    if (b) {
      if (quantity) { quantity=0; ++displayRevision; } else reference=0;
      return false;
    }
    if (revision!=player.Revision()) {
      auto& pane=Active();
      Row previous=pane.rows.empty()?Row{}:pane.rows[pane.cursor.selected];
      Refresh(player);
      if (pane.rows.empty() || pane.rows[pane.cursor.selected].ids!=previous.ids ||
          pane.rows[pane.cursor.selected].count!=previous.count) { quantity=0; return false; }
    }
    if (!quantity && (switchLeft || switchRight)) {
      depositing=switchLeft; status.clear(); ++displayRevision;
      return false;
    }
    auto& pane=Active();
    if (!quantity) {
      if (x) {
        if (player.TakeAllContainerItems(reference)) { reference=0; return true; }
        return false;
      }
      horizontalCursor.selected=1;
      horizontalCursor.Scroll(-horizontal,time,3);
      if (horizontalCursor.selected!=1) {
        pane.filter=(pane.filter+1+int(horizontalCursor.selected)-1+6)%6-1;
        pane.cursor={}; Refresh(player); return false;
      }
      const auto selected=pane.cursor.selected;
      pane.cursor.Scroll(stick,time,pane.rows.size());
      if (selected!=pane.cursor.selected) ++displayRevision;
    }
    if (pane.rows.empty()) return false;
    const auto& row=pane.rows[pane.cursor.selected];
    if (quantity) {
      if (x) amountCursor.selected=amountCursor.selected?0:size_t(row.count-1);
      amountCursor.Scroll(std::fabs(horizontal)>.3f?-horizontal:-stick,time,row.count);
      quantity=int(amountCursor.selected)+1;
    }
    if (!a || !row.allowed) return false;
    if (!quantity && row.count>1) {
      quantity=row.count; amountCursor={}; amountCursor.Target(reference,row.count);
      amountCursor.selected=row.count-1; return false;
    }
    const bool done=player.TransferContainerItems(reference,depositing,row.ids,quantity?quantity:1);
    quantity=0; status=done?"":"Cannot transfer item"; Refresh(player); return done;
  }
};
}
