// Drop100K 2.0 spawning layer - Task 3 stubs. Tasks 4a/4b/5a replace the bodies with the game layer.
#include "spawn.h"

namespace spawn {
  bool init(char* why, int whyLen) {
    if (why != nullptr && whyLen > 0) {
      int i = 0;
      const char* text = "Drop100K: spawn layer not wired";
      for (; i + 1 < whyLen && text[i] != '\0'; ++i) why[i] = text[i];
      why[i] = '\0';
    }
    return false;
  }
  bool giveItem(uint32_t, int, std::string& result) { result = "not wired"; return false; }
  bool spawnVehicle(int, std::string& result) { result = "not wired"; return false; }
  int removeSpawned(std::string& result) { result = "not wired"; return 0; }
  int spawnedCount() { return 0; }
}
