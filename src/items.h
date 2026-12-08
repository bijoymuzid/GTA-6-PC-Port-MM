// Minimal item table for Task 1a (the two items confirmed by an in-game give). Task 2 replaces this file
// with the full 62-row catalogue from docs\ITEMS.md and moves the three functions here.
#pragma once
#include <cstdint>
namespace items {
  enum class Category { Weapons, Ammo, Commodities, Consumables, Other, kCount };
  struct Entry { const char* label; uint32_t hash; Category cat; bool confirmed; };
  static const Entry kList[] = {
      {"Acid", 0x1447376B, Category::Commodities, true},
      {"Crystal", 0x446B2FFD, Category::Commodities, true},
  };
  static const int kCount = int(sizeof(kList) / sizeof(kList[0]));
  constexpr int kCategoryCount = int(Category::kCount);
  inline const char* categoryName(int c);      // "Weapons", "Ammo", "Commodities", "Consumables", "Other"
  inline int countInCategory(int c);            // rows whose cat == c
  inline int absoluteIndex(int c, int n);       // kList index of the n-th row of category c (-1 when none)
  inline const char* label(int abs);            // kList[abs].label
  inline uint32_t hash(int abs);                // kList[abs].hash
}
