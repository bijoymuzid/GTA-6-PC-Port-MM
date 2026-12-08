// Drop100K 2.0 spawning layer (items and vehicles). Implemented in spawn.cpp, which is built into the
// Drop100K plugin only (it needs the ViceHook SDK and the game). Every function may be called from the
// script fiber only (natives); each one leaves the reason for a `false` in `result`.
#pragma once
#include <cstdint>
#include <string>
namespace spawn {
  bool init(char* why, int whyLen);               // checks natives; false = a feature is off (why says which)
  bool giveItem(uint32_t hash, int count, std::string& result);        // true = count rose by `count`
  bool spawnVehicle(int vehiclesAbsIndex, std::string& result);        // true = vehicle created
  int  removeSpawned(std::string& result);                             // number deleted
  int  spawnedCount();
}
