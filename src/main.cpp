// Drop100K 2.0 - ViceHook plugin. F8 opens the menu (Items, Vehicles, BuckMe, Remove spawned vehicles);
// F7 (instant, menu closed) lowers an over-limit (frozen) account. Registration, key handling, drawing
// and the script loop live here; the money logic is in wallet.h, the menu state machine in menu.h, the
// spawning layer in spawn.h.
#include <windows.h>
#include <cstdint>
#include <atomic>
#include <cstdio>
#include <string>

#include "main.h"       // ViceHook SDK (pulls in types.h)
#include "wallet.h"
#include "menu.h"
#include "items.h"
#include "vehicles.h"
#include "spawn.h"

namespace {
constexpr const char* kVersion = "2.0";

// A menu key press that went down this frame, waiting for the script fiber (0 = none, else (int)menu::Key + 1).
std::atomic<int> gPendingKey{0};
std::atomic<bool> gFixDown{false};  // F7 state (as last reported by ViceHook)
menu::Model gModel;                 // the menu; read and written on the script thread only
HMODULE gModule = nullptr;           // our own module handle, for scriptRegister/scriptUnregister

// ViceHook only delivers keys while the game window has focus, which is what we want.
// Handler is ScriptHookV-style: isUpNow == 0 means the key went down (or repeats while held).
// Menu keys are stored as an edge only (first down of a press); if one is already waiting it is kept.
void onKey(DWORD key, WORD /*repeats*/, BYTE /*scanCode*/, BOOL /*isExtended*/, BOOL /*isWithAlt*/,
           BOOL wasDownBefore, BOOL isUpNow) {
  if (key == VK_F7) gFixDown.store(isUpNow == FALSE);
  if (wasDownBefore != FALSE || isUpNow != FALSE) return;   // repeats and releases are not menu presses
  int pending = 0;
  switch (key) {
    case VK_F8: pending = int(menu::Key::Toggle) + 1; break;
    case VK_UP: pending = int(menu::Key::Up) + 1; break;
    case VK_DOWN: pending = int(menu::Key::Down) + 1; break;
    case VK_LEFT: pending = int(menu::Key::Left) + 1; break;
    case VK_RIGHT: pending = int(menu::Key::Right) + 1; break;
    case VK_RETURN: pending = int(menu::Key::Confirm) + 1; break;
    case VK_BACK: pending = int(menu::Key::Back) + 1; break;
    default: return;
  }
  int expected = 0;
  gPendingKey.compare_exchange_strong(expected, pending);   // keep the first key of the frame
}

// The money actions of the menu (Fill / Fix) share the notification code with the F7 key.
void runWalletAction(wallet::Action action) {
  std::string reason;
  long long moved = 0;
  if (action == wallet::Action::AddToBank) moved = wallet::game::fillBank(reason);
  else if (action == wallet::Action::FixBank) moved = wallet::game::fixBank(reason);
  else return;
  if (moved > 0) {
    std::string msg = (action == wallet::Action::FixBank) ? std::string("-") : std::string("+");
    msg += wallet::formatMoney(moved);
    msg += " BuckMe";
    showNotification(msg.c_str());
  } else {
    showNotification(("Drop100K: " + reason).c_str());
  }
}

// Runs what the menu confirmed. Item and vehicle spawns write their own result text into the Done screen.
void handleDecision(const menu::Decision& d) {
  switch (d.action) {
    case menu::Action::GiveItem:
      spawn::giveItem(items::hash(d.itemIndex), d.quantity, gModel.doneText);
      break;
    case menu::Action::SpawnVehicle:
      spawn::spawnVehicle(d.vehicleIndex, gModel.doneText);
      break;
    case menu::Action::RemoveVehicles: {
      std::string r;
      const int removed = spawn::removeSpawned(r);
      showNotification((std::to_string(removed) + " removed").c_str());
      break;
    }
    case menu::Action::FillBank: runWalletAction(wallet::Action::AddToBank); break;
    case menu::Action::FixBank: runWalletAction(wallet::Action::FixBank); break;
    case menu::Action::None:
    default:
      break;
  }
}

// The menu panel: a dark rect, one row per line, a highlight bar behind the selected row.
void drawMenu(const menu::Model& m) {
  const auto L = menu::lines(m);
  if (L.empty()) return;
  const float rowH = 0.034f;
  drawRect(0.30f, 0.22f, 0.40f, 0.06f + rowH * static_cast<float>(L.size()), 0x101010C8u);
  for (size_t i = 0; i < L.size(); ++i) {
    const std::string& text = L[i].text;
    const float y = 0.25f + rowH * static_cast<float>(i);
    uint32_t color = 0xE0E0E0FFu;
    float size = 0.019f;
    if (i == 0) {                       // title
      color = 0xFFFFFFFFu;
      size = 0.022f;
    } else if (L[i].selected) {           // selected row: bar + amber text with a marker
      drawRect(0.31f, y - 0.004f, 0.38f, 0.028f, 0x30FFFFFFu);
      color = 0xFFE0A0FFu;
    } else if (text.find("Backspace") != std::string::npos || text.find("F8") != std::string::npos
               || text.find("page") != std::string::npos) {
      color = 0xA0A0A0FFu;              // hint and page lines
    }
    const std::string line = L[i].selected ? ("> " + text) : text;
    drawText(line.c_str(), 0.32f, y, size, color, 0);
  }
}

void scriptMain() {
  static bool prevFixDown = false;
  static bool spawnInitDone = false;
  for (;;) {
    WAIT(0);
    // The native check needs the script thread current (natives are script-fiber only), so it runs on
    // the first frame rather than in DllMain. It logs one line and only when a feature is off.
    if (!spawnInitDone) {
      spawnInitDone = true;
      char why[128];
      if (!spawn::init(why, sizeof(why))) logLine(why);
    }
    // One menu key per frame (the first that went down).
    const int pending = gPendingKey.exchange(0);
    if (pending != 0) {
      menu::Decision d{};
      menu::press(gModel, static_cast<menu::Key>(pending - 1), d);
      handleDecision(d);
    }
    // F7: instant fix (unchanged from 1.1).
    const bool fixDown = gFixDown.load();
    const bool fixEdge = fixDown && !prevFixDown;
    prevFixDown = fixDown;
    const auto action = wallet::decide(false, fixEdge, wallet::game::enabled(), wallet::game::playerInfoValid());
    if (action != wallet::Action::None) runWalletAction(action);
    // The vehicle the player sits in joins the Vehicles list once (Task 8b); only while the menu is closed.
    if (gModel.screen == menu::Screen::Closed) spawn::watchPlayerVehicle();
    // While the menu is open the game does not get the keys, and the menu is drawn (after the decision
    // ran, so the Done screen shows the final text on the same frame).
    if (gModel.screen != menu::Screen::Closed) {
      blockGameInput(VH_BLOCK_KEYBOARD);
      drawMenu(gModel);
    }
  }
}
}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
  switch (reason) {
    case DLL_PROCESS_ATTACH:
      gModule = module;
      DisableThreadLibraryCalls(module);
      scriptRegister(module, scriptMain);
      wallet::game::init();          // build check + signature checks; logs the result and may disable
      {
        // ViceHook found the game module by its debug record; init() checked it is build 6AF783D4.
        char line[160];
        std::snprintf(line, sizeof(line), "Drop100K %s: game build %08lX found at %p (%s)", kVersion,
                      static_cast<unsigned long>(getGameVersion()), getGameBase(),
                      wallet::game::enabled() ? "enabled" : "disabled");
        line[sizeof(line) - 1] = '\0';
        logLine(line);
      }
      keyboardHandlerRegister(onKey);
      break;
    case DLL_PROCESS_DETACH:
      if (gModule != nullptr) scriptUnregister(gModule);
      break;
    default:
      break;
  }
  return TRUE;
}
