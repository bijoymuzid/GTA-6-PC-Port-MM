// Drop100K 2.0 spawning layer (items and vehicles). Implemented in spawn.cpp, which is built into the
// Drop100K plugin only (it needs the ViceHook SDK and the game). Every function may be called from the
// script fiber only (natives); each one leaves the reason for a `false` in `result`.
#pragma once
#include <cstdint>
#include <string>
namespace spawn {
  // Checks every native each feature needs (called once, from the script fiber). false = a feature is
  // off; why then holds one line "Drop100K: <items|vehicles> off: native <id> missing; ..." to be logged.
  bool init(char* why, int whyLen);
  bool giveItem(uint32_t hash, int count, std::string& result);        // true = count rose by `count`
  bool spawnVehicle(int vehiclesAbsIndex, std::string& result);        // true = vehicle created
  bool healPlayer(std::string& result);                                // true = health set to max
  bool repairVehicle(std::string& result);                             // true = current vehicle repaired
  bool cleanVehicle(std::string& result);                              // true = current vehicle dirt cleared
  bool setDay(std::string& result);                                    // true = clock set to noon
  bool setNight(std::string& result);                                  // true = clock set to 23:00
  bool setMorning(std::string& result);                                // true = clock set to 08:00
  bool setGodMode(bool on, std::string& result);                       // true = invincible flag applied
  bool clearWanted(std::string& result);                               // true = wanted-clear applied (effect judged in-game)
  bool clearWeather(std::string& result);                              // true = weather cleared
  bool setFrozenTime(bool on, std::string& result);                    // true = clock pause flag applied
  bool setVehicleLocked(bool on, std::string& result);                 // true = door-lock state applied (current vehicle)
  bool setVehicleBoost(bool on, std::string& result);                  // true = top-speed multiplier applied (current vehicle)
  int  spawnedCount();
  // Adds the vehicle the player sits in to the Vehicles list when it is not there yet (Task 8b).
  // true = a row was added (and a notification shown). Call once per frame, menu closed.
  bool watchPlayerVehicle();
}
