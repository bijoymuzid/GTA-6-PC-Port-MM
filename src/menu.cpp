// Drop100K 2.0 menu: the pure state machine (no SDK, no game). main.cpp feeds edge-triggered key presses
// and draws the lines; the item and vehicle tables come from items.h / vehicles.h.
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "menu.h"
#include "items.h"
#include "vehicles.h"

namespace menu {
  namespace {
    // Moves an index by +/- 1 inside 0..n-1 with wrap; stays 0 when there is nothing to move among.
    int stepWrap(int index, int delta, int n) {
      if (n <= 0) return 0;
      return ((index + delta) % n + n) % n;
    }
    // "$90,000" for a BuckMe amount row (amounts are never negative here).
    std::string moneyText(long long amount) {
      const std::string digits = std::to_string(amount);
      std::string out = "$";
      for (size_t i = 0; i < digits.size(); ++i) {
        if (i > 0 && (digits.size() - i) % 3 == 0) out.push_back(',');
        out.push_back(digits[i]);
      }
      return out;
    }
  }  // namespace

  void press(Model& m, Key k, Decision& d) {
    if (k == Key::Toggle) {
      m.screen = (m.screen == Screen::Closed) ? Screen::Root : Screen::Closed;
      return;
    }
    switch (m.screen) {
      case Screen::Closed:
        break;
      case Screen::Root:
        if (k == Key::Up) m.rootIndex = stepWrap(m.rootIndex, -1, 7);
        else if (k == Key::Down) m.rootIndex = stepWrap(m.rootIndex, +1, 7);
        else if (k == Key::Confirm) {
          switch (m.rootIndex) {
            case 0: m.catIndex = 0; m.screen = Screen::Categories; break;
            case 1: m.vehIndex = 0; m.screen = Screen::Vehicles; break;
            case 2: m.screen = Screen::BuckMe; break;
            case 3: m.extrasIndex = 0; m.screen = Screen::Extras; break;
            case 4: m.wantedIndex = 0; m.screen = Screen::Wanted; break;
            case 5: m.weaponsIndex = 0; m.screen = Screen::Weapons; break;
            case 6: m.vehToolsIndex = 0; m.screen = Screen::VehTools; break;
            default: break;
          }
        }
        break;
      case Screen::Categories: {
        const int n = items::kCategoryCount;
        if (k == Key::Up) m.catIndex = stepWrap(m.catIndex, -1, n);
        else if (k == Key::Down) m.catIndex = stepWrap(m.catIndex, +1, n);
        else if (k == Key::Confirm) { m.itemIndex = 0; m.screen = Screen::Items; }
        else if (k == Key::Back) m.screen = Screen::Root;
        break;
      }
      case Screen::Items: {
        const int n = items::countInCategory(m.catIndex);
        if (k == Key::Up) m.itemIndex = stepWrap(m.itemIndex, -1, n);
        else if (k == Key::Down) m.itemIndex = stepWrap(m.itemIndex, +1, n);
        else if (k == Key::Left || k == Key::Right) {
          const int delta = (k == Key::Right) ? kRowsPerPage : -kRowsPerPage;
          m.itemIndex = std::clamp(m.itemIndex + delta, 0, std::max(0, n - 1));
        } else if (k == Key::Confirm && n > 0) { m.qtyIndex = 0; m.screen = Screen::Quantity; }
        else if (k == Key::Back) m.screen = Screen::Categories;
        break;
      }
      case Screen::Quantity: {
        constexpr int n = int(sizeof(kQuantities) / sizeof(kQuantities[0]));
        if (k == Key::Left) m.qtyIndex = stepWrap(m.qtyIndex, -1, n);
        else if (k == Key::Right) m.qtyIndex = stepWrap(m.qtyIndex, +1, n);
        else if (k == Key::Confirm) {
          const int abs = items::absoluteIndex(m.catIndex, m.itemIndex);
          d.action = Action::GiveItem;
          d.itemIndex = abs;
          d.quantity = kQuantities[m.qtyIndex];
          m.screen = Screen::Done;
          m.doneText = "..."; m.doneTone = Tone::Mist;
        } else if (k == Key::Back) m.screen = Screen::Items;
        break;
      }
      case Screen::Vehicles: {
        const int n = vehicles::countOfKind(m.vehKind);
        if (k == Key::Left || k == Key::Right) { m.vehKind = 1 - m.vehKind; m.vehIndex = 0; }
        else if (k == Key::Up) m.vehIndex = stepWrap(m.vehIndex, -1, n);
        else if (k == Key::Down) m.vehIndex = stepWrap(m.vehIndex, +1, n);
        else if (k == Key::Confirm && n > 0) {
          d.action = Action::SpawnVehicle;
          d.itemIndex = -1;
          d.quantity = 0;
          d.vehicleIndex = vehicles::absoluteIndex(m.vehKind, m.vehIndex);
          m.screen = Screen::Done;
          m.doneText = "spawning..."; m.doneTone = Tone::Mist;
        } else if (k == Key::Back) m.screen = Screen::Root;
        break;
      }
      case Screen::BuckMe:
        if (k == Key::Up) m.buckmeIndex = stepWrap(m.buckmeIndex, -1, 4);
        else if (k == Key::Down) m.buckmeIndex = stepWrap(m.buckmeIndex, +1, 4);
        else if (k == Key::Confirm) {
          if (m.buckmeIndex == 0) { d.action = Action::FillBank; d.bankTarget = 90000; m.screen = Screen::Closed; }
          else if (m.buckmeIndex == 1) { d.action = Action::FillBank; d.bankTarget = 14900; m.screen = Screen::Closed; }
          else if (m.buckmeIndex == 2) { m.buckmeAmtIndex = 0; m.screen = Screen::BuckMeAmount; }
          else { d.action = Action::FixBank; m.screen = Screen::Closed; }
        } else if (k == Key::Back) m.screen = Screen::Root;
        break;
      case Screen::BuckMeAmount: {
        constexpr int n = int(sizeof(kBuckMeAmounts) / sizeof(kBuckMeAmounts[0]));
        if (k == Key::Left) m.buckmeAmtIndex = stepWrap(m.buckmeAmtIndex, -1, n);
        else if (k == Key::Right) m.buckmeAmtIndex = stepWrap(m.buckmeAmtIndex, +1, n);
        else if (k == Key::Confirm) {
          d.action = Action::AddCustomBank;
          d.bankAmount = kBuckMeAmounts[m.buckmeAmtIndex];
          d.bankTarget = 90000;   // Silver ceiling: the wallet clamps so the total never passes it
          m.screen = Screen::Closed;
        } else if (k == Key::Back) m.screen = Screen::BuckMe;
        break;
      }
      case Screen::Extras: {
        constexpr int n = 13;
        if (k == Key::Up) m.extrasIndex = stepWrap(m.extrasIndex, -1, n);
        else if (k == Key::Down) m.extrasIndex = stepWrap(m.extrasIndex, +1, n);
        else if (k == Key::Confirm) {
          switch (m.extrasIndex) {
            case 0: d.action = Action::HealPlayer; break;
            case 1: m.godOn = !m.godOn; d.flag = m.godOn; d.action = Action::GodModeToggle; break;
            case 2: d.action = Action::ClearWanted; break;
            case 3: d.action = Action::RepairVehicle; break;
            case 4: d.action = Action::CleanVehicle; break;
            case 5: m.vehLocked = !m.vehLocked; d.flag = m.vehLocked; d.action = Action::LockVehicle; break;
            case 6: m.boosted = !m.boosted; d.flag = m.boosted; d.action = Action::BoostVehicle; break;
            case 7: d.action = Action::SetDay; break;
            case 8: d.action = Action::SetNight; break;
            case 9: d.action = Action::ClearWeather; break;
            case 10: m.frozenTime = !m.frozenTime; d.flag = m.frozenTime; d.action = Action::FreezeTimeToggle; break;
            case 11: d.action = Action::SetMorning; break;
            case 12: m.staminaOn = !m.staminaOn; d.flag = m.staminaOn; d.action = Action::UnlimitedStaminaToggle; break;
            default: break;
          }
        } else if (k == Key::Back) m.screen = Screen::Root;
        break;
      }
      case Screen::Wanted:
        if (k == Key::Up) m.wantedIndex = stepWrap(m.wantedIndex, -1, 3);
        else if (k == Key::Down) m.wantedIndex = stepWrap(m.wantedIndex, +1, 3);
        else if (k == Key::Confirm) {
          if (m.wantedIndex == 0) { d.action = Action::ClearWanted; m.screen = Screen::Closed; }
          else if (m.wantedIndex == 1) { m.neverWantedOn = !m.neverWantedOn; d.flag = m.neverWantedOn; d.action = Action::NeverWantedToggle; m.screen = Screen::Closed; }
          else m.screen = Screen::WantedLevel;
        } else if (k == Key::Back) m.screen = Screen::Root;
        break;
      case Screen::WantedLevel:
        if (k == Key::Left) m.wantedLevelIndex = stepWrap(m.wantedLevelIndex, -1, 7);
        else if (k == Key::Right) m.wantedLevelIndex = stepWrap(m.wantedLevelIndex, +1, 7);
        else if (k == Key::Confirm) { d.action = Action::SetWantedLevel; d.quantity = m.wantedLevelIndex; m.screen = Screen::Closed; }
        else if (k == Key::Back) m.screen = Screen::Wanted;
        break;
      case Screen::Weapons:
        if (k == Key::Up) m.weaponsIndex = stepWrap(m.weaponsIndex, -1, 3);
        else if (k == Key::Down) m.weaponsIndex = stepWrap(m.weaponsIndex, +1, 3);
        else if (k == Key::Confirm) {
          switch (m.weaponsIndex) {
            case 0: m.infAmmoOn = !m.infAmmoOn; d.flag = m.infAmmoOn; d.action = Action::InfiniteAmmoToggle; break;
            case 1: m.explosiveOn = !m.explosiveOn; d.flag = m.explosiveOn; d.action = Action::ExplosiveAmmoToggle; break;
            case 2: m.oneShotOn = !m.oneShotOn; d.flag = m.oneShotOn; d.action = Action::OneShotToggle; break;
            default: break;
          }
          m.screen = Screen::Closed;
        } else if (k == Key::Back) m.screen = Screen::Root;
        break;
      case Screen::VehTools: {
        constexpr int n = 6;
        constexpr int np = int(sizeof(kEnginePowers) / sizeof(kEnginePowers[0]));
        if (k == Key::Up) m.vehToolsIndex = stepWrap(m.vehToolsIndex, -1, n);
        else if (k == Key::Down) m.vehToolsIndex = stepWrap(m.vehToolsIndex, +1, n);
        else if ((k == Key::Left || k == Key::Right) && m.vehToolsIndex == 1) {
          m.enginePowerIndex = stepWrap(m.enginePowerIndex, (k == Key::Right) ? +1 : -1, np);
        } else if (k == Key::Confirm) {
          switch (m.vehToolsIndex) {
            case 0: m.vehGodOn = !m.vehGodOn; d.flag = m.vehGodOn; d.action = Action::VehicleGodToggle; break;
            case 1: d.power = kEnginePowers[m.enginePowerIndex]; d.action = Action::SetEnginePower; break;
            case 2: d.action = Action::FlipVehicle; break;
            case 3: d.action = Action::FixTyres; break;
            case 4: m.doorsOpenOn = !m.doorsOpenOn; d.flag = m.doorsOpenOn; d.action = Action::DoorsToggle; break;
            case 5: m.engineOn = !m.engineOn; d.flag = m.engineOn; d.action = Action::EngineToggle; break;
            default: break;
          }
          m.screen = Screen::Closed;
        } else if (k == Key::Back) m.screen = Screen::Root;
        break;
      }
      case Screen::Done:
        m.screen = Screen::Closed;   // any key closes
        break;
      default:
        break;
    }
  }

  std::string title(const Model&) { return "DROP100K"; }

  std::string hint(const Model& m) {
    switch (m.screen) {
      case Screen::Root:       return "Up/Down move   Enter choose   F8 close";
      case Screen::Categories: return "Enter choose  Backspace back";
      case Screen::Items:      return "Left/Right page  Enter choose  Backspace back";
      case Screen::Quantity:   return "Left/Right amount  Enter give  Backspace back";
      case Screen::Vehicles:   return "Left/Right car or bike  Enter spawn  Backspace back";
      case Screen::BuckMe:     return "Up/Down move   Enter choose   Backspace back";
      case Screen::BuckMeAmount: return "Left/Right amount  Enter add  Backspace back";
      case Screen::Extras:     return "Up/Down move   Enter choose   Backspace back";
      case Screen::Wanted:     return "Up/Down move   Enter choose   Backspace back";
      case Screen::WantedLevel: return "Left/Right stars  Enter set  Backspace back";
      case Screen::Weapons:    return "Up/Down move   Enter choose   Backspace back";
      case Screen::VehTools:   return "Up/Down move   Enter choose   Backspace back";
      case Screen::Done:       return "any key to close";
      case Screen::Closed:
      default:                 return "";
    }
  }

  std::vector<Row> lines(const Model& m) {
    std::vector<Row> L;
    switch (m.screen) {
      case Screen::Closed:
        break;   // nothing to draw
      case Screen::Root:
        L.push_back({"Items", m.rootIndex == 0});
        L.push_back({"Vehicles", m.rootIndex == 1});
        L.push_back({"BuckMe", m.rootIndex == 2});
        L.push_back({"Extras", m.rootIndex == 3});
        L.push_back({"Wanted", m.rootIndex == 4});
        L.push_back({"Weapons", m.rootIndex == 5});
        L.push_back({"Vehicle", m.rootIndex == 6});
        break;
      case Screen::Categories:
        for (int c = 0; c < items::kCategoryCount; ++c)
          L.push_back({items::categoryName(c), c == m.catIndex});
        break;
      case Screen::Items: {
        const int n = items::countInCategory(m.catIndex);
        const int start = pageStart(m.itemIndex);
        const int end = std::min(start + kRowsPerPage, n);
        for (int i = start; i < end; ++i)
          L.push_back({items::label(items::absoluteIndex(m.catIndex, i)), i == m.itemIndex});
        if (n > kRowsPerPage)
          L.push_back({"page " + std::to_string(start / kRowsPerPage + 1) + " of "
                       + std::to_string((n + kRowsPerPage - 1) / kRowsPerPage), false, Tone::Mist});
        break;
      }
      case Screen::Quantity: {
        const int abs = items::absoluteIndex(m.catIndex, m.itemIndex);
        L.push_back({items::label(abs), false});
        L.push_back({"Amount: " + std::to_string(kQuantities[m.qtyIndex]), true});
        break;
      }
      case Screen::Vehicles: {
        const int n = vehicles::countOfKind(m.vehKind);
        const int start = pageStart(m.vehIndex);
        const int end = std::min(start + kRowsPerPage, n);
        for (int i = start; i < end; ++i)
          L.push_back({vehicles::label(vehicles::absoluteIndex(m.vehKind, i)), i == m.vehIndex});
        if (n > kRowsPerPage)
          L.push_back({"page " + std::to_string(start / kRowsPerPage + 1) + " of "
                       + std::to_string((n + kRowsPerPage - 1) / kRowsPerPage), false, Tone::Mist});
        break;
      }
      case Screen::BuckMe:
        L.push_back({"Fill to $90,000 (Silver)", m.buckmeIndex == 0});
        L.push_back({"Fill to $14,900 (Standard)", m.buckmeIndex == 1});
        L.push_back({"Add custom amount...", m.buckmeIndex == 2});
        L.push_back({"Fix a frozen account", m.buckmeIndex == 3});
        break;
      case Screen::BuckMeAmount:
        L.push_back({"Add to BuckMe", false});
        L.push_back({"Amount: " + moneyText(kBuckMeAmounts[m.buckmeAmtIndex]), true});
        break;
      case Screen::Extras: {
        const std::string labels[13] = {"Heal me",
            std::string("God mode: ") + (m.godOn ? "on" : "off"), "Clear wanted level", "Repair my vehicle",
            "Clean my vehicle", "Lock my vehicle", "Boost my vehicle", "Set noon", "Set midnight",
            "Clear weather", std::string("Freeze time: ") + (m.frozenTime ? "on" : "off"), "Set morning",
            std::string("Unlimited stamina: ") + (m.staminaOn ? "on" : "off")};
        for (int i = 0; i < 13; ++i) L.push_back({labels[i], m.extrasIndex == i});
        break;
      }
      case Screen::Wanted:
        L.push_back({"Clear wanted level", m.wantedIndex == 0});
        L.push_back({std::string("Never wanted: ") + (m.neverWantedOn ? "on" : "off"), m.wantedIndex == 1});
        L.push_back({"Set wanted level...", m.wantedIndex == 2});
        break;
      case Screen::WantedLevel:
        L.push_back({"Wanted level", false});
        L.push_back({"Stars: " + std::to_string(m.wantedLevelIndex), true});
        break;
      case Screen::Weapons:
        L.push_back({std::string("Infinite ammo: ") + (m.infAmmoOn ? "on" : "off"), m.weaponsIndex == 0});
        L.push_back({std::string("Explosive bullets: ") + (m.explosiveOn ? "on" : "off"), m.weaponsIndex == 1});
        L.push_back({std::string("One-shot kills: ") + (m.oneShotOn ? "on" : "off"), m.weaponsIndex == 2});
        break;
      case Screen::VehTools: {
        const std::string power = std::to_string(int(kEnginePowers[m.enginePowerIndex]));
        L.push_back({std::string("Indestructible: ") + (m.vehGodOn ? "on" : "off"), m.vehToolsIndex == 0});
        L.push_back({"Engine power: x" + power, m.vehToolsIndex == 1});
        L.push_back({"Flip vehicle upright", m.vehToolsIndex == 2});
        L.push_back({"Fix tyres", m.vehToolsIndex == 3});
        L.push_back({m.doorsOpenOn ? "Close all doors" : "Open all doors", m.vehToolsIndex == 4});
        L.push_back({std::string("Engine: ") + (m.engineOn ? "on" : "off"), m.vehToolsIndex == 5});
        break;
      }
      case Screen::Done:
        L.push_back({m.doneText, false, m.doneTone});
        break;
      default:
        break;
    }
    return L;
  }
}  // namespace menu
