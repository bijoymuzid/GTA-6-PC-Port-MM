// Vehicle table for Task 3 of PLAN.md - keys from docs\reference\vehicles-runtime.tsv (read from the running
// game 1.0.2.1 under larp); each row is confirmed or deleted by Task 8. Do not spawn a row before Task 8
// confirmed it.
#pragma once
#include <cstdint>
namespace vehicles {
  enum class Kind { Car, Motorcycle };
  struct Entry { const char* label; uint64_t modelKey; Kind kind; };
  static const Entry kList[] = {
      {"Banshee", 0x4892BE1F9E76DE37ull, Kind::Car},
      {"Dominator", 0x01A1AE9AB2380F78ull, Kind::Car},
      {"Comet S2", 0xF061C09618DF81F2ull, Kind::Car},
      {"Baller", 0xAC66DA55BED1EB5Full, Kind::Car},
      {"Buffalo", 0x4A107770FE63D53Aull, Kind::Car},
      {"Blista (1985)", 0x2C2AED8CDC208C27ull, Kind::Car},
      {"Double-T", 0xBBE573F0B7DA49A8ull, Kind::Motorcycle},
      {"Carbon RS", 0x736D06980A834213ull, Kind::Motorcycle},
      {"FCR 1000", 0xC7F646CD87F9A2F4ull, Kind::Motorcycle},
      {"Esskey", 0x87B6C9B709DD0B2Full, Kind::Motorcycle},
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
