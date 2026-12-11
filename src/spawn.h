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
  bool clearWanted(std::string& result);                               // true = wanted level read back 0 after the clear
  bool setWantedLevel(int level, std::string& result);                 // 0 = clear; >0 = VI_RAISE to level (applied by the game daemon)
  bool setNeverWanted(bool on, std::string& result);                   // police-ignore + wanted-disable applied/released
  bool setInfiniteAmmo(bool on, std::string& result);
  bool setExplosiveAmmo(bool on, std::string& result);
  bool setOneShot(bool on, std::string& result);
  bool setVehicleGod(bool on, std::string& result);                    // invincible flag on the current vehicle
  bool setEnginePower(float power, std::string& result);               // SET_VEHICLE_CHEAT_POWER_INCREASE on current vehicle
  bool flipVehicle(std::string& result);                               // upright the current vehicle
  bool fixTyres(std::string& result);                                  // fix all burst tyres on the current vehicle (read back)
  bool setVehicleDoors(bool open, std::string& result);                // open/shut every door of the current vehicle
  bool setVehicleEngine(bool on, std::string& result);
  bool setUnlimitedStamina(bool on, std::string& result);              // depletion x0 + recharge x10 (read back); off restores x1/x1
  // Re-applies active toggle natives for this frame (the game's scripts reset some each tick).
  void applyToggles(bool neverWanted, bool infAmmo, bool explosive, bool oneShot, bool vehGod, bool unlimitedStamina);
  bool clearWeather(std::string& result);                              // true = weather cleared
  bool setFrozenTime(bool on, std::string& result);                    // true = clock pause flag applied
  bool setVehicleLocked(bool on, std::string& result);                 // true = door-lock state applied (current vehicle)
  bool setVehicleBoost(bool on, std::string& result);                  // true = top-speed multiplier applied (current vehicle)
  int  spawnedCount();
  // Adds the vehicle the player sits in to the Vehicles list when it is not there yet (Task 8b).
  // true = a row was added (and a notification shown). Call once per frame, menu closed.
  bool watchPlayerVehicle();
}
