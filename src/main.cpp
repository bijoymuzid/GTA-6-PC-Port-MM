// Drop100K 2.0 - ViceHook plugin. F8 opens the menu (Items, Vehicles, BuckMe);
// F7 (instant, menu closed) lowers an over-limit (frozen) account. Registration, key handling, drawing
// and the script loop live here; the money logic is in wallet.h, the menu state machine in menu.h, the
// spawning layer in spawn.h.
#include <windows.h>
#include <cstdint>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>

#include "main.h"       // ViceHook SDK (pulls in types.h)
#include "wallet.h"
#include "menu.h"
#include "items.h"
#include "vehicles.h"
#include "spawn.h"

namespace {
constexpr const char* kVersion = menu::kVersion;   // "2.1"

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

// The money actions of the menu (Fill / Fix / custom add) share the notification code with the F7 key.
// customAmount > 0 = add that much (clamped under bankTarget); 0 = fill to bankTarget.
void runWalletAction(wallet::Action action, long long bankTarget = wallet::kSafeTarget, long long customAmount = 0) {
  std::string reason;
  long long moved = 0;
  if (action == wallet::Action::AddToBank)
    moved = customAmount > 0 ? wallet::game::addCustomBank(customAmount, reason, bankTarget)
                             : wallet::game::fillBank(reason, bankTarget);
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
      gModel.doneTone = spawn::giveItem(items::hash(d.itemIndex), d.quantity, gModel.doneText)
                            ? menu::Tone::Good
                            : (gModel.doneText == "wait..." ? menu::Tone::Mist : menu::Tone::Bad);
      break;
    case menu::Action::SpawnVehicle:
      gModel.doneTone = spawn::spawnVehicle(d.vehicleIndex, gModel.doneText)
                            ? menu::Tone::Good
                            : (gModel.doneText == "wait..." ? menu::Tone::Mist : menu::Tone::Bad);
      break;
    case menu::Action::HealPlayer: { std::string r; spawn::healPlayer(r); showNotification(r.c_str()); break; }
    case menu::Action::RepairVehicle: { std::string r; spawn::repairVehicle(r); showNotification(r.c_str()); break; }
    case menu::Action::CleanVehicle: { std::string r; spawn::cleanVehicle(r); showNotification(r.c_str()); break; }
    case menu::Action::SetDay: { std::string r; spawn::setDay(r); showNotification(r.c_str()); break; }
    case menu::Action::SetNight: { std::string r; spawn::setNight(r); showNotification(r.c_str()); break; }
    case menu::Action::SetMorning: { std::string r; spawn::setMorning(r); showNotification(r.c_str()); break; }
    case menu::Action::GodModeToggle: { std::string r; spawn::setGodMode(d.flag, r); showNotification(r.c_str()); break; }
    case menu::Action::ClearWanted: { std::string r; spawn::clearWanted(r); showNotification(r.c_str()); break; }
    case menu::Action::NeverWantedToggle: { std::string r; spawn::setNeverWanted(d.flag, r); showNotification(r.c_str()); break; }
    case menu::Action::SetWantedLevel: { std::string r; spawn::setWantedLevel(d.quantity, r); showNotification(r.c_str()); break; }
    case menu::Action::InfiniteAmmoToggle: { std::string r; spawn::setInfiniteAmmo(d.flag, r); showNotification(r.c_str()); break; }
    case menu::Action::ExplosiveAmmoToggle: { std::string r; spawn::setExplosiveAmmo(d.flag, r); showNotification(r.c_str()); break; }
    case menu::Action::OneShotToggle: { std::string r; spawn::setOneShot(d.flag, r); showNotification(r.c_str()); break; }
    case menu::Action::VehicleGodToggle: { std::string r; spawn::setVehicleGod(d.flag, r); showNotification(r.c_str()); break; }
    case menu::Action::SetEnginePower: { std::string r; spawn::setEnginePower(d.power, r); showNotification(r.c_str()); break; }
    case menu::Action::FlipVehicle: { std::string r; spawn::flipVehicle(r); showNotification(r.c_str()); break; }
    case menu::Action::FixTyres: { std::string r; spawn::fixTyres(r); showNotification(r.c_str()); break; }
    case menu::Action::DoorsToggle: { std::string r; spawn::setVehicleDoors(d.flag, r); showNotification(r.c_str()); break; }
    case menu::Action::EngineToggle: { std::string r; spawn::setVehicleEngine(d.flag, r); showNotification(r.c_str()); break; }
    case menu::Action::LockVehicle: { std::string r; spawn::setVehicleLocked(d.flag, r); showNotification(r.c_str()); break; }
    case menu::Action::BoostVehicle: { std::string r; spawn::setVehicleBoost(d.flag, r); showNotification(r.c_str()); break; }
    case menu::Action::ClearWeather: { std::string r; spawn::clearWeather(r); showNotification(r.c_str()); break; }
    case menu::Action::FreezeTimeToggle: { std::string r; spawn::setFrozenTime(d.flag, r); showNotification(r.c_str()); break; }
    case menu::Action::UnlimitedStaminaToggle: { std::string r; spawn::setUnlimitedStamina(d.flag, r); showNotification(r.c_str()); break; }
    case menu::Action::FillBank: runWalletAction(wallet::Action::AddToBank, d.bankTarget); break;
    case menu::Action::AddCustomBank: runWalletAction(wallet::Action::AddToBank, d.bankTarget, d.bankAmount); break;
    case menu::Action::FixBank: runWalletAction(wallet::Action::FixBank); break;
    case menu::Action::None:
    default:
      break;
  }
}

// The menu panel (2.1 "Vice paper"): navy ground, a teal-to-orange bar on top, a header band with the title,
// the version and the author, the body rows, and a footer band with the key hint. Everything is in window
// fractions (ViceHook overlay); the layout scales with the window.
void drawMenu(const menu::Model& m) {
  const auto L = menu::lines(m);
  if (L.empty()) return;
  constexpr float panelX = 0.285f, panelW = 0.43f, pad = 0.018f;
  constexpr float barH = 0.008f, headH = 0.085f, rowH = 0.036f, hintH = 0.032f;
  constexpr float titleSize = 0.030f, authSize = 0.015f, rowSize = 0.020f, hintSize = 0.0145f, doneSize = 0.028f;
  const float panelY = (m.screen == menu::Screen::Done) ? 0.34f : 0.16f;
  const float panelH = barH + headH + rowH * static_cast<float>(L.size() + (m.screen == menu::Screen::Done ? 1 : 0)) + hintH;

  drawRect(panelX, panelY, panelW, panelH, menu::kInk);
  drawRect(panelX, panelY + barH, panelW, headH, menu::kInkDeep);
  drawRect(panelX, panelY, panelW * 0.6f, barH, menu::kSunriseA);
  drawRect(panelX + panelW * 0.6f, panelY, panelW * 0.4f, barH, menu::kSunriseB);
  drawRect(panelX, panelY + panelH - hintH, panelW, hintH, menu::kInkDeep);

  drawText(menu::title(m).c_str(), panelX + pad, panelY + barH + 0.012f, titleSize, menu::kPaper, 0);
  drawText(menu::kVersion, panelX + panelW - pad, panelY + barH + 0.020f, authSize, menu::kMist, 2);
  drawText(menu::kAuthor, panelX + pad, panelY + barH + headH - 0.022f, authSize, menu::kMist, 0);

  for (size_t i = 0; i < L.size(); ++i) {
    const menu::Row& row = L[i];
    const float y = panelY + barH + headH + rowH * static_cast<float>(i);
    if (row.selected) drawRect(panelX + 0.006f, y + 0.004f, panelW - 0.012f, rowH - 0.008f, 0x2E88A64Du);
    if (m.screen == menu::Screen::Done) {
      const char* word = (row.tone == menu::Tone::Good) ? "OK" : (row.tone == menu::Tone::Bad) ? "FAIL" : "WAIT";
      const uint32_t color = (row.tone == menu::Tone::Good) ? menu::kGood
                             : (row.tone == menu::Tone::Bad) ? menu::kBad : menu::kMist;
      drawText(word, panelX + pad, y, doneSize, color, 0);
      drawText(row.text.c_str(), panelX + pad, y + rowH, rowSize, menu::kPaper, 0);
    } else if (row.tone == menu::Tone::Mist) {
      drawText(row.text.c_str(), panelX + pad, y + 0.008f, authSize, menu::kMist, 0);
    } else {
      drawText(row.text.c_str(), panelX + pad, y, rowSize, menu::kPaper, 0);
    }
  }
  drawText(menu::hint(m).c_str(), panelX + pad, panelY + panelH - hintH + 0.009f, hintSize, menu::kMist, 0);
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
    // Re-apply active pack toggles the game's scripts tend to reset (never wanted, ammo, vehicle god).
    spawn::applyToggles(gModel.neverWantedOn, gModel.infAmmoOn, gModel.explosiveOn, gModel.oneShotOn, gModel.vehGodOn, gModel.staminaOn);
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
