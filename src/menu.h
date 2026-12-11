#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
namespace menu {
  enum class Screen { Closed, Root, Categories, Items, Quantity, Vehicles, BuckMe, BuckMeAmount, Extras, Wanted, WantedLevel, Weapons, VehTools, Done };
  enum class Key { None, Up, Down, Left, Right, Confirm, Back, Toggle };
  enum class Action { None, GiveItem, SpawnVehicle, FillBank, FixBank, HealPlayer, GodModeToggle, ClearWanted,
                      RepairVehicle, CleanVehicle, LockVehicle, BoostVehicle, SetDay, SetNight, ClearWeather,
                      FreezeTimeToggle, SetMorning, AddCustomBank, NeverWantedToggle, SetWantedLevel,
                      InfiniteAmmoToggle, ExplosiveAmmoToggle, OneShotToggle, VehicleGodToggle, SetEnginePower,
                      FlipVehicle, FixTyres, DoorsToggle, EngineToggle, UnlimitedStaminaToggle };
  // 2.1: printed in the header of every screen and by the installer.
  constexpr const char* kVersion = "2.1";
  constexpr const char* kAuthor = "Bijoy";
  // 2.1 palette, 0xRRGGBBAA (see PLAN.md Decision 3).
  constexpr uint32_t kInk = 0x0B1020C8u;       // panel ground
  constexpr uint32_t kInkDeep = 0x070B16E6u;   // header and footer bands
  constexpr uint32_t kPaper = 0xF4F1EAFFu;     // primary text
  constexpr uint32_t kMist = 0xA9B4C2FFu;      // secondary text, hints, author
  constexpr uint32_t kSunriseA = 0x2E88A6FFu;  // accent teal (left 60 % of the top bar, selection bar)
  constexpr uint32_t kSunriseB = 0xB25E00FFu;  // accent orange (right 40 % of the top bar)
  constexpr uint32_t kGood = 0x5BD7A0FFu;      // "OK"
  constexpr uint32_t kBad = 0xFF6B6BFFu;       // "FAIL"
  // 2.1: the colour role of a row (main.cpp picks the drawText colour).
  enum class Tone { Paper, Mist, Good, Bad };
  struct Model {
    Screen screen = Screen::Closed;
    int rootIndex = 0;     // 0 Items, 1 Vehicles, 2 BuckMe, 3 Extras, 4 Wanted, 5 Weapons, 6 Vehicle
    int catIndex = 0;      // index into items::kCategories
    int itemIndex = 0;     // index inside the category (0..countInCategory-1)
    int qtyIndex = 0;      // 0..3 -> {1,5,10,25}
    int vehIndex = 0;      // index inside the vehicle kind (0..countOfKind-1)
    int vehKind = 0;       // 0 = Car, 1 = Motorcycle
    int buckmeIndex = 0;   // 0 Fill Silver, 1 Fill Standard, 2 Add custom amount, 3 Fix
    int buckmeAmtIndex = 0;  // index into kBuckMeAmounts on the BuckMeAmount screen
    int extrasIndex = 0;   // 0..12 (see lines() Extras rows)
    int wantedIndex = 0;   // 0 Clear, 1 Never wanted, 2 Set wanted level...
    int wantedLevelIndex = 2;  // 0..6 stars on the WantedLevel screen
    int weaponsIndex = 0;  // 0..2 (see lines() Weapons rows)
    int vehToolsIndex = 0; // 0..5 (see lines() VehTools rows)
    int enginePowerIndex = 0;  // index into kEnginePowers
    bool neverWantedOn = false;
    bool infAmmoOn = false;
    bool explosiveOn = false;
    bool oneShotOn = false;
    bool vehGodOn = false;
    bool doorsOpenOn = false;
    bool engineOn = false;
    bool staminaOn = false;
    bool godOn = false;
    bool vehLocked = false;
    bool boosted = false;
    bool frozenTime = false;
    std::string doneText;
    Tone doneTone = Tone::Mist;   // 2.1: set by whoever ran the action (true -> Good, false -> Bad)
  };
  constexpr int kQuantities[4] = {1, 5, 10, 25};
  // Custom BuckMe adds (Left/Right cycles these); the wallet clamps the real add under the Silver target.
  constexpr long long kBuckMeAmounts[7] = {1000, 5000, 10000, 25000, 50000, 75000, 85000};
  // Vehicle cheat-power multipliers (Left/Right on the VehTools engine row cycles these; Enter applies).
  constexpr float kEnginePowers[5] = {1.0f, 5.0f, 10.0f, 25.0f, 50.0f};
  constexpr int kRowsPerPage = 8;
  // 2.1: one body row of a screen. Title, author and hint lines are not rows (see title() / hint()).
  struct Row { std::string text; bool selected = false; Tone tone = Tone::Paper; };
  struct Decision { Action action = Action::None; int itemIndex = -1; int quantity = 0; int vehicleIndex = -1;
                    bool flag = false; long long bankTarget = 90000; long long bankAmount = 0; float power = 1.0f; };   // quantity = stars for SetWantedLevel; power = engine multiplier; flag = toggle target
  // Applies one key press (the caller passes edges only). Fills d when an action is confirmed.
  void press(Model& m, Key k, Decision& d);
  // First row index of the page that holds `index` (pages of kRowsPerPage).
  constexpr int pageStart(int index) { return (index / kRowsPerPage) * kRowsPerPage; }
  // The body rows of the current screen (no title, author or hint line). Tables are read through items.h / vehicles.h.
  std::vector<Row> lines(const Model& m);
  // The header title: "DROP100K" on every open screen.
  std::string title(const Model& m);
  // The key hint shown in the footer of the current screen ("" when closed).
  std::string hint(const Model& m);
}
