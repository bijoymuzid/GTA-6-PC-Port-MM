// Drop100K - ViceHook plugin. F8 (edge-triggered, story mode) fills the BuckMe bank to its safe
// limit; F7 lowers an over-limit (frozen) account. Registration, key handling and the script loop live
// here; the money logic is in wallet.h.
#include <windows.h>
#include <cstdint>
#include <atomic>
#include <cstdio>
#include <string>

#include "main.h"       // ViceHook SDK (pulls in types.h)
#include "wallet.h"

namespace {
constexpr const char* kVersion = "1.1";

std::atomic<bool> gKeyDown{false};   // F8 state as last reported by ViceHook (written on the script thread)
std::atomic<bool> gFixDown{false};  // F7 state (same pattern as F8)
HMODULE gModule = nullptr;           // our own module handle, for scriptRegister/scriptUnregister

// ViceHook only delivers keys while the game window has focus, which is what we want.
// Handler is ScriptHookV-style: isUpNow == 0 means the key went down (or repeats while held).
void onKey(DWORD key, WORD /*repeats*/, BYTE /*scanCode*/, BOOL /*isExtended*/, BOOL /*isWithAlt*/,
           BOOL /*wasDownBefore*/, BOOL isUpNow) {
  if (key == VK_F8) gKeyDown.store(isUpNow == FALSE);
  if (key == VK_F7) gFixDown.store(isUpNow == FALSE);
}

void scriptMain() {
  static bool prevDown = false;
  static bool prevFixDown = false;
  for (;;) {
    WAIT(0);
    const bool down = gKeyDown.load();
    const bool edge = down && !prevDown;
    prevDown = down;
    const bool fixDown = gFixDown.load();
    const bool fixEdge = fixDown && !prevFixDown;
    prevFixDown = fixDown;

    const auto action = wallet::decide(edge, fixEdge, wallet::game::enabled(), wallet::game::playerInfoValid());
    if (action != wallet::Action::None) {
      std::string reason;
      long long moved = 0;
      if (action == wallet::Action::AddToBank) moved = wallet::game::fillBank(reason);      // Task 3b
      if (action == wallet::Action::FixBank) moved = wallet::game::fixBank(reason);          // Task 3b
      if (moved > 0) {
        std::string msg = (action == wallet::Action::FixBank) ? std::string("-") : std::string("+");
        msg += wallet::formatMoney(moved);
        msg += " BuckMe";
        showNotification(msg.c_str());
      } else if (action != wallet::Action::None) {
        showNotification(("Drop100K: " + reason).c_str());
      }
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
