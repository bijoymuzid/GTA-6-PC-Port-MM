// Offline tests for the pure functions in wallet.h. No SDK, no game.
// Prints PASS/FAIL per case; the exit code is the number of failures.
#include <cstdio>
#include <algorithm>
#include <cstring>

#include "wallet.h"
#include "menu.h"
#include "items.h"
#include "vehicles.h"

static int fails = 0;

static void check(bool ok, const char* name) {
  std::printf("%s %s\n", ok ? "PASS" : "FAIL", name);
  if (!ok) ++fails;
}

static int countLines(const menu::Model& m) { return int(menu::lines(m).size()); }

int main() {
  check(wallet::clampAdd(5000, 100000) == 100000, "clampAdd(5000, 100000) == 100000");
  check(wallet::clampAdd(999999999, 100000) == 0, "clampAdd(999999999, 100000) == 0");
  check(wallet::clampAdd(999950000, 100000) == 49999, "clampAdd(999950000, 100000) == 49999");
  check(wallet::clampAdd(0, 100000) == 100000, "clampAdd(0, 100000) == 100000");
  check(wallet::clampAdd(5000, 100000, 20000) == 15000, "clampAdd(5000, 100000, 20000) == 15000");
  check(wallet::formatMoney(100000) == "+$100,000", "formatMoney(100000) == +$100,000");
  check(wallet::formatMoney(49999) == "+$49,999", "formatMoney(49999) == +$49,999");
  check(wallet::formatMoney(0) == "+$0", "formatMoney(0) == +$0");
  // Task 1a: F8 fill maths and the over-limit test (default target is Silver $90,000 total now)
  check(wallet::fillAmount(1263) == 88737 && wallet::fillAmount(1263, wallet::kStandardSafeTarget) == 13637,
        "fillAmount(1263) Silver default == 88737; Standard target == 13637");
  check(wallet::fillAmount(90000) == 0 && wallet::fillAmount(101263) == 0
            && wallet::fillAmount(14900, wallet::kStandardSafeTarget) == 0,
        "fillAmount at/over target == 0 (Silver 90000, Standard 14900)");
  check(wallet::fillAmount(0) == 90000 && wallet::fillAmount(0, wallet::kStandardSafeTarget) == 14900,
        "fillAmount(0) == 90000 Silver; == 14900 Standard");
  check(wallet::fillAmount(-5) == 0, "fillAmount(-5) == 0");
  check(wallet::isOverLimit(101263) && wallet::isOverLimit(90001) && !wallet::isOverLimit(90000)
            && wallet::isOverLimit(14901, wallet::kStandardSafeTarget) && !wallet::isOverLimit(14900, wallet::kStandardSafeTarget),
        "isOverLimit: Silver default 90000 and Standard 14900 boundaries");
  // Custom add: clamped so checking + add never passes the target (money stays usable, not frozen)
  check(wallet::addAmount(14900, 50000) == 50000 && wallet::addAmount(80000, 50000) == 10000
            && wallet::addAmount(90000, 1000) == 0 && wallet::addAmount(5000, 0) == 0 && wallet::addAmount(5000, -100) == 0,
        "addAmount: exact under target, clamped at 90000, 0 at/over target or bad amount");
  check(wallet::addAmount(10000, 50000, wallet::kStandardSafeTarget) == 4900,
        "addAmount Standard target: (10000,50000) clamped to 4900 (total 14900)");
  // Task 1b: F7 fix maths and the new decide
  check(wallet::fixAmount(101263) == 91263, "fixAmount(101263) == 91263");
  check(wallet::fixAmount(10000) == 0 && wallet::fixAmount(500) == 0,
        "fixAmount(10000) == 0 && fixAmount(500) == 0");
  check(wallet::decide(true, false, true, true) == wallet::Action::AddToBank
            && wallet::decide(false, true, true, true) == wallet::Action::FixBank,
        "decide(true,false,true,true) == AddToBank && decide(false,true,true,true) == FixBank");
  check(wallet::decide(true, true, true, true) == wallet::Action::FixBank, "decide(true,true,true,true) == FixBank");
  check(wallet::decide(true, false, false, true) == wallet::Action::None
            && wallet::decide(false, true, true, false) == wallet::Action::None,
        "decide(true,false,false,true) == None && decide(false,true,true,false) == None");
  // Task 1a: menu state machine, part 1
  {
    menu::Model m; menu::Decision d;
    menu::press(m, menu::Key::Toggle, d);
    const bool opened = m.screen == menu::Screen::Root;
    menu::press(m, menu::Key::Toggle, d);
    check(opened && m.screen == menu::Screen::Closed, "Closed+Toggle -> Root; Root+Toggle -> Closed");
  }
  {
    menu::Model m; menu::Decision d; m.screen = menu::Screen::Root;
    menu::press(m, menu::Key::Down, d);
    const bool one = m.rootIndex == 1;
    for (int i = 0; i < 6; ++i) menu::press(m, menu::Key::Down, d);
    check(one && m.rootIndex == 0, "Root+Down -> 1; +Down x6 -> 0 (wrap through all seven)");
  }
  {
    menu::Model m; menu::Decision d; m.screen = menu::Screen::Root;
    menu::press(m, menu::Key::Confirm, d);
    const bool cats = m.screen == menu::Screen::Categories;
    menu::press(m, menu::Key::Confirm, d);
    const bool items0 = m.screen == menu::Screen::Items && m.itemIndex == 0;
    const int n = items::countInCategory(0);
    menu::press(m, menu::Key::Right, d);
    const int want = (n == 0) ? 0 : std::min(menu::kRowsPerPage, n - 1);
    check(cats && items0 && m.itemIndex == want, "Root+Confirm -> Categories; +Confirm -> Items(0); +Right -> min(8, n-1)");
  }
  {
    menu::Model m; menu::Decision d; m.screen = menu::Screen::Root;
    menu::press(m, menu::Key::Confirm, d);   // Root -> Categories (catIndex reset to 0 = Weapons)
    menu::press(m, menu::Key::Down, d);      // -> Ammo
    menu::press(m, menu::Key::Down, d);      // -> Commodities (2 rows in the minimal table)
    menu::press(m, menu::Key::Confirm, d);   // -> Items
    menu::press(m, menu::Key::Confirm, d);   // -> Quantity
    const bool qty = m.screen == menu::Screen::Quantity;
    menu::press(m, menu::Key::Right, d);
    const bool five = menu::kQuantities[m.qtyIndex] == 5;
    for (int i = 0; i < 3; ++i) menu::press(m, menu::Key::Right, d);
    const bool wrapped = m.qtyIndex == 0;
    menu::press(m, menu::Key::Confirm, d);
    check(qty && five && wrapped && m.screen == menu::Screen::Done && d.action == menu::Action::GiveItem
              && d.quantity == 1 && d.itemIndex == items::absoluteIndex(int(items::Category::Commodities), 0),
          "Items+Confirm -> Quantity; +Right -> 5; +Right x3 -> qtyIndex 0; +Confirm -> GiveItem x1");
  }
  {
    menu::Model m; menu::Decision d; m.screen = menu::Screen::Root; m.rootIndex = 2;
    menu::press(m, menu::Key::Confirm, d);
    const bool buck = m.screen == menu::Screen::BuckMe && m.buckmeIndex == 0;
    const auto BL = menu::lines(m);
    const bool rows = BL.size() == 4 && BL[0].text == "Fill to $90,000 (Silver)" && BL[0].selected
                      && BL[1].text == "Fill to $14,900 (Standard)" && BL[2].text == "Add custom amount..."
                      && BL[3].text == "Fix a frozen account";
    menu::press(m, menu::Key::Confirm, d);   // row 0: Silver fill (default)
    const bool silver = d.action == menu::Action::FillBank && d.bankTarget == wallet::kSilverSafeTarget
                        && m.screen == menu::Screen::Closed;
    m.screen = menu::Screen::Root; m.rootIndex = 2; menu::press(m, menu::Key::Confirm, d);
    m.buckmeIndex = 1; menu::press(m, menu::Key::Confirm, d);   // row 1: Standard fill
    const bool standard = d.action == menu::Action::FillBank && d.bankTarget == wallet::kStandardSafeTarget
                          && m.screen == menu::Screen::Closed;
    m.screen = menu::Screen::Root; m.rootIndex = 2; menu::press(m, menu::Key::Confirm, d);
    m.buckmeIndex = 2; menu::press(m, menu::Key::Confirm, d);   // row 2: custom amount screen
    const bool customScreen = m.screen == menu::Screen::BuckMeAmount && m.buckmeAmtIndex == 0;
    menu::press(m, menu::Key::Right, d);   // $1,000 -> $5,000
    const auto AL = menu::lines(m);
    const bool amtRow = m.buckmeAmtIndex == 1 && AL.size() == 2 && AL[1].text == "Amount: $5,000" && AL[1].selected;
    menu::press(m, menu::Key::Confirm, d);
    const bool custom = d.action == menu::Action::AddCustomBank && d.bankAmount == 5000
                        && d.bankTarget == wallet::kSilverSafeTarget && m.screen == menu::Screen::Closed;
    m.screen = menu::Screen::Root; m.rootIndex = 2; menu::press(m, menu::Key::Confirm, d);
    m.buckmeIndex = 2; menu::press(m, menu::Key::Confirm, d);
    menu::press(m, menu::Key::Back, d);
    const bool customBack = m.screen == menu::Screen::BuckMe;
    m.buckmeIndex = 3; menu::press(m, menu::Key::Confirm, d);   // row 3: Fix
    const bool fixed = d.action == menu::Action::FixBank && m.screen == menu::Screen::Closed;
    menu::Model r; r.screen = menu::Screen::Root; r.rootIndex = 0;
    const auto L = menu::lines(r);
    check(buck && rows && silver && standard && customScreen && amtRow && custom && customBack && fixed
              && L.size() == 7 && L[0].selected && !L[1].selected,
          "BuckMe: Silver/Standard fills, custom $5,000 add (Silver ceiling), Back, Fix; Root lines() = 7 rows");
  }
  // Task 1b: Vehicles screen, Done screen, paging rows
  {
    menu::Model m; menu::Decision d; m.screen = menu::Screen::Root; m.rootIndex = 1;
    menu::press(m, menu::Key::Confirm, d);
    const bool veh = m.screen == menu::Screen::Vehicles && m.vehKind == 0 && m.vehIndex == 0;
    menu::press(m, menu::Key::Right, d);
    const bool bike = m.vehKind == 1;
    menu::press(m, menu::Key::Right, d);
    check(veh && bike && m.vehKind == 0, "Root(1)+Confirm -> Vehicles kind 0 idx 0; +Right -> bike; +Right -> car");
  }
  {
    menu::Model m; menu::Decision d; m.screen = menu::Screen::Vehicles; m.vehKind = 0; m.vehIndex = 0;
    menu::press(m, menu::Key::Down, d);
    const bool one = m.vehIndex == 1;
    // Wrap: Down once per row of the kind lands back on the first row.
    for (int i = 1; i < vehicles::countOfKind(0); ++i) menu::press(m, menu::Key::Down, d);
    const bool wrapped = m.vehIndex == 0;
    m.vehIndex = 0;
    menu::press(m, menu::Key::Confirm, d);
    check(one && wrapped && d.action == menu::Action::SpawnVehicle
              && d.vehicleIndex == vehicles::absoluteIndex(0, 0) && m.screen == menu::Screen::Done,
          "Vehicles+Down -> 1; +Down x(count-1) -> 0 (wrap); Confirm -> SpawnVehicle(abs 0,0), Done");
  }
  {
    menu::Model m; menu::Decision d; m.screen = menu::Screen::Done;
    menu::press(m, menu::Key::Up, d);
    const bool closed = m.screen == menu::Screen::Closed;
    menu::Model r; menu::Decision rd; r.screen = menu::Screen::Root; r.rootIndex = 2;
    menu::press(r, menu::Key::Confirm, rd);
    check(closed && rd.action == menu::Action::None && r.screen == menu::Screen::BuckMe,
          "Done+Up -> Closed; Root(2)+Confirm -> BuckMe, no action");
  }
  {
    menu::Model m; m.screen = menu::Screen::Items; m.catIndex = int(items::Category::Weapons); m.itemIndex = 0;
    auto L = menu::lines(m);
    const bool first = L.size() == 9 && L[8].text == "page 1 of 2" && L[8].selected == false
                      && L[8].tone == menu::Tone::Mist;
    menu::Decision d;
    menu::press(m, menu::Key::Right, d);
    L = menu::lines(m);
    // page 2 of 2: 4 item rows + 1 page row = 5 rows
    const bool second = m.itemIndex == 8 && L.size() == 5 && L[4].text == "page 2 of 2";
    check(first && second, "Items paging: Weapons(12 rows) -> 9 rows 'page 1 of 2'; Right -> itemIndex 8, 5 rows 'page 2 of 2'");
  }
  // Task 2: the real data tables
  check(items::kCount == 62, "items::kCount == 62");
  {
    bool ok = true;
    for (int i = 0; i < items::kCount; ++i) {
      if (items::hash(i) == 0) ok = false;
      if (items::indexOf(items::hash(i)) != i) ok = false;   // hashes are unique: the lookup is the inverse
      if (i + 1 < items::kCount && items::kList[i].cat == items::kList[i + 1].cat
          && !(std::strcmp(items::label(i), items::label(i + 1)) < 0)) ok = false;
    }
    check(ok, "all item hashes non-zero; labels strcmp-sorted (unique) inside each category");
  }
  check(items::countInCategory(int(items::Category::Commodities)) == 2
            && items::countInCategory(int(items::Category::Weapons)) == 12
            && items::countInCategory(int(items::Category::Ammo)) == 10
            && items::countInCategory(int(items::Category::Consumables)) == 38
            && items::hash(items::absoluteIndex(int(items::Category::Commodities), 0)) == 0x1447376B,
        "counts 2/12/10/38; absoluteIndex(Commodities,0) is Acid 0x1447376B");
  {
    bool ok = vehicles::countOfKind(0) == 6 && vehicles::countOfKind(1) == 4;
    for (int i = 0; i < vehicles::kCount; ++i) {
      if (vehicles::modelKey(i) == 0) ok = false;
      if (std::strstr(vehicles::label(i), "placeholder") != nullptr) ok = false;
      for (int j = i + 1; j < vehicles::kCount; ++j)
        if (vehicles::modelKey(i) == vehicles::modelKey(j)) ok = false;
    }
    check(ok, "vehicles: 6 cars, 4 bikes, keys distinct, no placeholders");
  }
  {
    const vehicles::Known* b = vehicles::find(0x4892BE1F9E76DE37ull);
    const vehicles::Known* t = vehicles::find(0xBBE573F0B7DA49A8ull);
    check(b && std::strcmp(b->name, "banshee") == 0 && t && t->motorcycle
              && vehicles::find(0x6B13B6B43F959856ull) == nullptr,
          "vehicles::find: banshee named, Double-T is a motorcycle, the player key is no vehicle");
  }
  {
    vehicles::gFound.clear();
    const int before = vehicles::countOfKind(0);
    const bool added = vehicles::addFound(0x6D2E53BDC0867BE1ull);      // burrito (car in the tsv)
    const bool again = vehicles::addFound(0x6D2E53BDC0867BE1ull);
    const int after = vehicles::countOfKind(0);
    const int last = vehicles::absoluteIndex(0, after - 1);
    check(added && !again && vehicles::known(0x4892BE1F9E76DE37ull) && after == before + 1
              && std::strcmp(vehicles::label(last), "burrito") == 0,
          "vehicles::addFound: adds burrito once, not twice, as the last car");
    vehicles::gFound.clear();
  }
  // ---- 2.1 menu (PLAN.md Tasks 1 and 3) --------------------------------------------------------------
  check(menu::lines(menu::Model{}).empty(), "Closed screen draws no lines");
  {   // (a)
    menu::Model m;
    check(menu::title(m) == "DROP100K" && std::strcmp(menu::kAuthor, "Bijoy") == 0
              && std::strcmp(menu::kVersion, "2.1") == 0,
          "2.1: title is DROP100K, author is Bijoy, version is 2.1");
  }
  {   // (b)
    menu::Model m; m.screen = menu::Screen::Root;
    const auto L = menu::lines(m);
    bool hints = false;
    for (const auto& r : L)
      hints = hints || r.text.find("Backspace") != std::string::npos || r.text.find("F8") != std::string::npos;
    check(L.size() == 7 && L[0].text == "Items" && L[0].selected && L[2].text == "BuckMe" && L[3].text == "Extras"
              && L[4].text == "Wanted" && L[5].text == "Weapons" && L[6].text == "Vehicle" && !hints,
          "2.1: Root body = Items, Vehicles, BuckMe, Extras, Wanted, Weapons, Vehicle; no hint text inside the rows");
  }
  {   // (c)
    menu::Model m; m.screen = menu::Screen::Items; m.catIndex = 0;
    const auto L = menu::lines(m);
    const bool weapons = L.size() == 9 && L[8].text == "page 1 of 2" && L[8].tone == menu::Tone::Mist;
    m.catIndex = int(items::Category::Commodities);
    const auto C = menu::lines(m);
    bool page = false;
    for (const auto& r : C) page = page || r.text.rfind("page", 0) == 0;
    check(weapons && C.size() == 2 && !page, "2.1: Items page row only when a category has more than 8 rows");
  }
  {   // (d)
    menu::Model m; m.screen = menu::Screen::Vehicles; m.vehKind = 0;
    const int cars = countLines(m);
    m.vehKind = 1;
    const int bikes = countLines(m);
    check(cars == 6 && bikes == 4, "2.1: Vehicles body = 6 cars or 4 bikes, no page row");
  }
  {   // (e)
    menu::Model m; m.screen = menu::Screen::Quantity; m.catIndex = int(items::Category::Commodities); m.itemIndex = 0;
    const auto L = menu::lines(m);
    check(L.size() == 2 && L[0].text == "Acid" && !L[0].selected && L[1].text == "Amount: 1" && L[1].selected,
          "2.1: Quantity body = the item, then 'Amount: 1' selected");
  }
  {   // (f)
    menu::Model m; m.screen = menu::Screen::Done; m.doneText = "+5 Crystal"; m.doneTone = menu::Tone::Good;
    const bool good = menu::lines(m).size() == 1 && menu::lines(m)[0].tone == menu::Tone::Good
                      && menu::lines(m)[0].text == "+5 Crystal";
    m.doneText = "items off: mod disabled"; m.doneTone = menu::Tone::Bad;
    const bool bad = menu::lines(m)[0].tone == menu::Tone::Bad;
    m.doneText = "wait..."; m.doneTone = menu::Tone::Mist;
    const bool wait = menu::lines(m)[0].tone == menu::Tone::Mist;
    check(good && bad && wait, "2.1: Done body = one row carrying the tone the action set (Good / Bad / Mist)");
  }
  {   // (g)
    menu::Model m;
    const bool closed = menu::hint(m) == "";
    m.screen = menu::Screen::Done;
    const bool done = menu::hint(m) == "any key to close";
    m.screen = menu::Screen::Root;
    const bool root = menu::hint(m).rfind("Up/Down move", 0) == 0;
    m.screen = menu::Screen::Items;
    const bool items = menu::hint(m).find("Left/Right page") != std::string::npos;
    check(closed && done && root && items, "2.1: hint per screen (empty closed, 'any key to close' on Done, keys elsewhere)");
  }
  {   // Extras screen (Tasks 6b/6c)
    menu::Model m; menu::Decision d; m.screen = menu::Screen::Root; m.rootIndex = 3;
    menu::press(m, menu::Key::Confirm, d);
    const bool opened = m.screen == menu::Screen::Extras && m.extrasIndex == 0;
    menu::press(m, menu::Key::Up, d);
    const bool wrapped = m.extrasIndex == 12;
    menu::press(m, menu::Key::Back, d);
    check(opened && wrapped && m.screen == menu::Screen::Root, "Extras: Root[3] opens it, Up wraps 0->12, Back returns to Root");
  }
  {
    menu::Model m; menu::Decision d; m.screen = menu::Screen::Extras; m.extrasIndex = 1;
    menu::press(m, menu::Key::Confirm, d);
    const bool on = d.action == menu::Action::GodModeToggle && d.flag && m.godOn;
    menu::press(m, menu::Key::Confirm, d);
    const bool off = d.action == menu::Action::GodModeToggle && !d.flag && !m.godOn;
    m.extrasIndex = 5; menu::press(m, menu::Key::Confirm, d);
    const bool lock = d.action == menu::Action::LockVehicle && d.flag && m.vehLocked;
    m.extrasIndex = 6; menu::press(m, menu::Key::Confirm, d);
    const bool boost = d.action == menu::Action::BoostVehicle && d.flag && m.boosted;
    m.extrasIndex = 10; menu::press(m, menu::Key::Confirm, d);
    const bool freeze = d.action == menu::Action::FreezeTimeToggle && d.flag && m.frozenTime;
    m.extrasIndex = 12; menu::press(m, menu::Key::Confirm, d);
    const bool stamina = d.action == menu::Action::UnlimitedStaminaToggle && d.flag && m.staminaOn;
    check(on && off && lock && boost && freeze && stamina, "Extras toggles: God/Lock/Boost/Freeze/Stamina flip state and set Decision.flag");
  }
  {
    menu::Model m; m.screen = menu::Screen::Extras;
    auto L = menu::lines(m);
    const bool eleven = L.size() == 13 && L[1].text == "God mode: off" && L[10].text == "Freeze time: off" && L[11].text == "Set morning"
                        && L[12].text == "Unlimited stamina: off";
    m.godOn = true; m.frozenTime = true; m.staminaOn = true;
    L = menu::lines(m);
    const bool labels = L[1].text == "God mode: on" && L[10].text == "Freeze time: on" && L[3].text == "Repair my vehicle"
                        && L[12].text == "Unlimited stamina: on";
    check(eleven && labels, "Extras body = 13 rows; God/Freeze/Stamina row text follows toggle state");
  }
  {
    menu::Model m; m.screen = menu::Screen::Extras;
    const bool hint = menu::hint(m) == "Up/Down move   Enter choose   Backspace back";
    menu::Decision d2; menu::press(m, menu::Key::Down, d2);
    check(hint && m.extrasIndex == 1, "Extras hint names move/choose/back; Down moves selection");
  }
  {   // Wanted/Weapons/Vehicle packs: screens, toggles, stars, engine power
    menu::Model m; menu::Decision d; m.screen = menu::Screen::Root; m.rootIndex = 4;
    menu::press(m, menu::Key::Confirm, d);
    const bool wantedOpen = m.screen == menu::Screen::Wanted && m.wantedIndex == 0;
    menu::press(m, menu::Key::Down, d);
    menu::press(m, menu::Key::Confirm, d);   // Never wanted toggle on
    const bool never = d.action == menu::Action::NeverWantedToggle && d.flag && m.neverWantedOn && m.screen == menu::Screen::Closed;
    m.screen = menu::Screen::Root; m.rootIndex = 4; menu::press(m, menu::Key::Confirm, d);
    m.wantedIndex = 2; menu::press(m, menu::Key::Confirm, d);
    const bool lvlScreen = m.screen == menu::Screen::WantedLevel && m.wantedLevelIndex == 2;
    menu::press(m, menu::Key::Right, d);   // 2 -> 3 stars
    const auto WL = menu::lines(m);
    const bool lvlRow = WL.size() == 2 && WL[1].text == "Stars: 3" && WL[1].selected;
    menu::press(m, menu::Key::Confirm, d);
    const bool lvl = d.action == menu::Action::SetWantedLevel && d.quantity == 3 && m.screen == menu::Screen::Closed;
    m.screen = menu::Screen::Root; m.rootIndex = 5; menu::press(m, menu::Key::Confirm, d);
    const bool wepOpen = m.screen == menu::Screen::Weapons && m.weaponsIndex == 0;
    menu::press(m, menu::Key::Confirm, d);   // Infinite ammo on
    const bool inf = d.action == menu::Action::InfiniteAmmoToggle && d.flag && m.infAmmoOn;
    m.screen = menu::Screen::Root; m.rootIndex = 6; menu::press(m, menu::Key::Confirm, d);
    const bool vehOpen = m.screen == menu::Screen::VehTools && m.vehToolsIndex == 0;
    m.vehToolsIndex = 1; menu::press(m, menu::Key::Right, d);   // power x1 -> x5
    const auto VL = menu::lines(m);
    const bool powRow = VL.size() == 6 && VL[1].text == "Engine power: x5" && VL[1].selected;
    menu::press(m, menu::Key::Confirm, d);
    const bool pow = d.action == menu::Action::SetEnginePower && d.power == 5.0f && m.screen == menu::Screen::Closed;
    m.screen = menu::Screen::Root; m.rootIndex = 6; menu::press(m, menu::Key::Confirm, d);
    m.vehToolsIndex = 3; menu::press(m, menu::Key::Confirm, d);
    const bool tyres = d.action == menu::Action::FixTyres && m.screen == menu::Screen::Closed;
    check(wantedOpen && never && lvlScreen && lvlRow && lvl && wepOpen && inf && vehOpen && powRow && pow && tyres,
          "Packs: Wanted never/set-stars, Weapons infinite-ammo toggle, Vehicle power x5 + fix tyres");
  }
  return fails;
}
