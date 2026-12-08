// Minimal item table for Tasks 1a/1b (to be REPLACED by Task 2 with the 62-row catalogue from docs\ITEMS.md).
//   - the two items confirmed by an in-game give (Acid, Crystal)
//   - 12 TEMP rows in Weapons so the paging test (Task 1b, test 4) has a 2-page category; Task 2 deletes them.
#pragma once
#include <cstdint>
namespace items {
  enum class Category { Weapons, Ammo, Commodities, Consumables, Other, kCount };
  struct Entry { const char* label; uint32_t hash; Category cat; bool confirmed; };
  static const Entry kList[] = {
      // TEMP rows (Task 1b only; not real items)
      {"TEMP 01", 0x00000001u, Category::Weapons, false},
      {"TEMP 02", 0x00000002u, Category::Weapons, false},
      {"TEMP 03", 0x00000003u, Category::Weapons, false},
      {"TEMP 04", 0x00000004u, Category::Weapons, false},
      {"TEMP 05", 0x00000005u, Category::Weapons, false},
      {"TEMP 06", 0x00000006u, Category::Weapons, false},
      {"TEMP 07", 0x00000007u, Category::Weapons, false},
      {"TEMP 08", 0x00000008u, Category::Weapons, false},
      {"TEMP 09", 0x00000009u, Category::Weapons, false},
      {"TEMP 10", 0x0000000Au, Category::Weapons, false},
      {"TEMP 11", 0x0000000Bu, Category::Weapons, false},
      {"TEMP 12", 0x0000000Cu, Category::Weapons, false},
      // confirmed rows
      {"Acid", 0x1447376B, Category::Commodities, true},
      {"Crystal", 0x446B2FFD, Category::Commodities, true},
  };
  static const int kCount = int(sizeof(kList) / sizeof(kList[0]));
  constexpr int kCategoryCount = int(Category::kCount);
  inline const char* categoryName(int c) {   // "Weapons", "Ammo", "Commodities", "Consumables", "Other"
    switch (c) {
      case int(Category::Weapons): return "Weapons";
      case int(Category::Ammo): return "Ammo";
      case int(Category::Commodities): return "Commodities";
      case int(Category::Consumables): return "Consumables";
      default: return "Other";
    }
  }
  inline int countInCategory(int c) {         // rows whose cat == c
    int n = 0;
    for (int i = 0; i < kCount; ++i)
      if (int(kList[i].cat) == c) ++n;
    return n;
  }
  inline int absoluteIndex(int c, int n) {    // kList index of the n-th row of category c (-1 when none)
    int seen = 0;
    for (int i = 0; i < kCount; ++i) {
      if (int(kList[i].cat) != c) continue;
      if (seen == n) return i;
      ++seen;
    }
    return -1;
  }
  inline const char* label(int abs) { return (abs >= 0 && abs < kCount) ? kList[abs].label : ""; }
  inline uint32_t hash(int abs) { return (abs >= 0 && abs < kCount) ? kList[abs].hash : 0u; }
}
