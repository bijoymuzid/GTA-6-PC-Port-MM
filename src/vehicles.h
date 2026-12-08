// Minimal vehicle table for Task 1b (PLACEHOLDERS). Task 2 replaces the rows with the keys the user read
// in game (docs\VEHICLES.md, Task 0b). The key below is the example value printed by the ViceHook SDK
// README (line 107) - it is NOT a verified model key for any specific car or bike.
#pragma once
#include <cstdint>
namespace vehicles {
  enum class Kind { Car, Motorcycle };
  struct Entry { const char* label; uint64_t modelKey; Kind kind; };
  static const Entry kList[] = {
      {"Car (placeholder)", 0x6B13B6B43F959856ull, Kind::Car},
      {"Car (placeholder) 2", 0x6B13B6B43F959856ull, Kind::Car},
      {"Motorcycle (placeholder)", 0x6B13B6B43F959856ull, Kind::Motorcycle},
      {"Motorcycle (placeholder) 2", 0x6B13B6B43F959856ull, Kind::Motorcycle},
  };
  static const int kCount = int(sizeof(kList) / sizeof(kList[0]));
  inline int countOfKind(int kind) {                 // kind: 0 Car, 1 Motorcycle
    int n = 0;
    for (int i = 0; i < kCount; ++i)
      if (int(kList[i].kind) == kind) ++n;
    return n;
  }
  inline int absoluteIndex(int kind, int n) {        // index into kList of the n-th row of that kind (-1 when none)
    int seen = 0;
    for (int i = 0; i < kCount; ++i) {
      if (int(kList[i].kind) != kind) continue;
      if (seen == n) return i;
      ++seen;
    }
    return -1;
  }
  inline const char* label(int abs) { return (abs >= 0 && abs < kCount) ? kList[abs].label : ""; }
  inline uint64_t modelKey(int abs) { return (abs >= 0 && abs < kCount) ? kList[abs].modelKey : 0ull; }
}
