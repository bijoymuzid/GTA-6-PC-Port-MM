// Drop100K 2.0 item catalogue - the 62 rows of docs\ITEMS.md (decided by the planner; read-only data).
// Order: Commodities, Weapons, Ammo, Consumables; inside a category sorted by strcmp on the label
// (Task 2 test 2). Labels are plain ASCII for the overlay font: "Pißwasser" is written "Pisswasser"
// and "Rainé Water" is written "Raine Water". `confirmed` is true only after Task 7 saw the give in game.
#pragma once
#include <cstdint>
namespace items {
  enum class Category { Weapons, Ammo, Commodities, Consumables, Other, kCount };
  struct Entry { const char* label; uint32_t hash; Category cat; bool confirmed; };
  static const Entry kList[] = {
      {"Acid", 0x1447376B, Category::Commodities, true},
      {"Crystal", 0x446B2FFD, Category::Commodities, true},
      {"Combat MG", 0x25A22ED2, Category::Weapons, false},
      {"DRX", 0xB20F551E, Category::Weapons, false},
      {"Duke 1922", 0x3CA840BD, Category::Weapons, false},
      {"Duke 556", 0xCA5732BE, Category::Weapons, false},
      {"ES9", 0xC4EEF685, Category::Weapons, false},
      {"Hawk & Little .38", 0x7DDB40FE, Category::Weapons, false},
      {"Hunting Knife", 0xC3885855, Category::Weapons, false},
      {"K17", 0x8926A49B, Category::Weapons, false},
      {"KZ-59", 0x74890579, Category::Weapons, false},
      {"Nipper .38", 0xB4728725, Category::Weapons, false},
      {"Pump Shotgun", 0x5E3316E5, Category::Weapons, false},
      {"WCR1", 0xA286D3BA, Category::Weapons, false},
      {"Assault Rifle Ammo", 0x0D05319F, Category::Ammo, false},
      {"Frag Grenade", 0x2144350E, Category::Ammo, false},
      {"Machine Gun Ammo", 0x6AA1343F, Category::Ammo, false},
      {"Pistol Ammo", 0x743D4F54, Category::Ammo, false},
      {"Revolver Ammo", 0x64356159, Category::Ammo, false},
      {"SMG Ammo", 0x6C7D23B8, Category::Ammo, false},
      {"Shotgun Ammo", 0x90083D3B, Category::Ammo, false},
      {"Small Game Rifle Ammo", 0x0FBFDA6F, Category::Ammo, false},
      {"Sniper Rifle Ammo", 0x4C98087B, Category::Ammo, false},
      {"Tactical Rifle Ammo", 0x7BCB8955, Category::Ammo, false},
      {"Adrenaline", 0x11B52F05, Category::Consumables, false},
      {"Angel-Os", 0x8C89F165, Category::Consumables, false},
      {"Apple", 0xF7680B7A, Category::Consumables, false},
      {"Barracho Beer", 0x9A004546, Category::Consumables, false},
      {"Blitz Berry Smoothie", 0x24E8FFC5, Category::Consumables, false},
      {"Blitz Green Smoothie", 0xB6332257, Category::Consumables, false},
      {"Bocadillos Chips", 0x590FF684, Category::Consumables, false},
      {"CBD Soda", 0x40E3C482, Category::Consumables, false},
      {"Candybox Milk Chocolate", 0x016F1802, Category::Consumables, false},
      {"Cigarettes", 0x3C9C3511, Category::Consumables, false},
      {"Coffee", 0xEB2F2D22, Category::Consumables, false},
      {"Dreich Pilsner", 0xA3E67035, Category::Consumables, false},
      {"Driip Vape", 0xDBECA8C0, Category::Consumables, false},
      {"Flaming O's Chili Chips", 0xC2AF49A0, Category::Consumables, false},
      {"Fuel Tank Protein Bar", 0x2BEDA44A, Category::Consumables, false},
      {"Joint", 0xA1DE5A95, Category::Consumables, false},
      {"Lavazas Beer", 0xA8B4C17A, Category::Consumables, false},
      {"Logger Beer", 0x1B00D542, Category::Consumables, false},
      {"Mac and Cheese", 0x5CFD3336, Category::Consumables, false},
      {"Macizo Cigar", 0x2C9435B6, Category::Consumables, false},
      {"Meteorite Bar", 0x306775F6, Category::Consumables, false},
      {"Muesli", 0x36E74621, Category::Consumables, false},
      {"Patriot Beer", 0x367DE062, Category::Consumables, false},
      {"Pindayho Beer", 0x644970A6, Category::Consumables, false},
      {"Pisswasser Can", 0x6CE9804C, Category::Consumables, false},
      {"Pisswasser Pilsner", 0xF6267653, Category::Consumables, false},
      {"Protein Shake", 0x559C7B9F, Category::Consumables, false},
      {"Pure Manifestick", 0x38586BE1, Category::Consumables, false},
      {"Quads Chips", 0xE4679774, Category::Consumables, false},
      {"Raine Water", 0x69BC5388, Category::Consumables, false},
      {"Red: Crimson Harlot", 0x2E232A99, Category::Consumables, false},
      {"Sandwich", 0xB34B51F9, Category::Consumables, false},
      {"Sprunk Fuel Soda", 0xF1141769, Category::Consumables, false},
      {"Sprunk Soda", 0x3F9C09B6, Category::Consumables, false},
      {"Throb Protein Bar", 0xFB46C2FD, Category::Consumables, false},
      {"Vitality Manifestick", 0x06210773, Category::Consumables, false},
      {"Zombix", 0x2D06662E, Category::Consumables, false},
      {"eCola Soda", 0x74D97430, Category::Consumables, false},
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
  inline int indexOf(uint32_t h) {             // kList index of the row with this hash (-1 when none)
    for (int i = 0; i < kCount; ++i)
      if (kList[i].hash == h) return i;
    return -1;
  }
}
