#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
namespace menu {
  enum class Screen { Closed, Root, Categories, Items, Quantity, Vehicles, BuckMe, Done };
  enum class Key { None, Up, Down, Left, Right, Confirm, Back, Toggle };
  enum class Action { None, GiveItem, SpawnVehicle, RemoveVehicles, FillBank, FixBank };
  struct Model {
    Screen screen = Screen::Closed;
    int rootIndex = 0;     // 0 Items, 1 Vehicles, 2 BuckMe, 3 Remove spawned vehicles
    int catIndex = 0;      // index into items::kCategories
    int itemIndex = 0;     // index inside the category (0..countInCategory-1)
    int qtyIndex = 0;      // 0..3 -> {1,5,10,25}
    int vehIndex = 0;      // index inside the vehicle kind (0..countOfKind-1)
    int vehKind = 0;       // 0 = Car, 1 = Motorcycle
    int buckmeIndex = 0;   // 0 Fill, 1 Fix
    std::string doneText;
  };
  constexpr int kQuantities[4] = {1, 5, 10, 25};
  constexpr int kRowsPerPage = 8;
  struct Decision { Action action = Action::None; int itemIndex = -1; int quantity = 0; int vehicleIndex = -1; };
  // Applies one key press (the caller passes edges only). Fills d when an action is confirmed.
  void press(Model& m, Key k, Decision& d);
  // First row index of the page that holds `index` (pages of kRowsPerPage).
  constexpr int pageStart(int index) { return (index / kRowsPerPage) * kRowsPerPage; }
  // The lines to draw for the current screen: {text, selected}. Tables are read through items.h / vehicles.h.
  std::vector<std::pair<std::string, bool>> lines(const Model& m);
}
