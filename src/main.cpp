// Drop100K - ViceHook plugin. F8 (edge-triggered, story mode) adds $100,000 to the BuckMe bank.
// Registration, key handling and the script loop live here; the money logic is in wallet.h.
#include <windows.h>
#include <cstdint>
#include <atomic>
#include <string>

#include "main.h"       // ViceHook SDK (pulls in types.h)
#include "wallet.h"

namespace {
std::atomic<bool> gKeyDown{false};   // F8 state as last reported by ViceHook (written on the script thread)
HMODULE gModule = nullptr;           // our own module handle, for scriptRegister/scriptUnregister

// ViceHook only delivers keys while the game window has focus, which is what we want.
// Handler is ScriptHookV-style: isUpNow == 0 means the key went down (or repeats while held).
void onKey(DWORD key, WORD /*repeats*/, BYTE /*scanCode*/, BOOL /*isExtended*/, BOOL /*isWithAlt*/,
           BOOL /*wasDownBefore*/, BOOL isUpNow) {
  if (key == VK_F8) gKeyDown.store(isUpNow == FALSE);
}

void scriptMain() {
  static bool prevDown = false;
  for (;;) {
    WAIT(0);
    const bool down = gKeyDown.load();
    const bool edge = down && !prevDown;
    prevDown = down;

    const auto action = wallet::decide(edge, true, true);
    if (action == wallet::Action::AddToBank) {
      showNotification("Drop100K: not wired yet");   // Task 4b step 7 / Task 5 swap this for the real call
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
