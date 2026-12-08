// Drop100K 2.0 spawning layer - items and vehicles through the game's own natives (ViceHook).
// Task 4a: bookkeeping for the item give (script program, task-type token, strong-handle lookup).
//          Nothing in this part calls a native or writes memory; every raw read is inside __try/__except.
// Task 4b: giveItem (pin, call, poll, unpin).   Task 5a: init (native check), vehicles, removeSpawned.
//
// Functions that use __try hold no C++ object with a destructor (plain integers only); std::string results
// are filled in after the guarded part.
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "main.h"      // ViceHook SDK
#include "natives.h"   // native wrappers (vh::invoke)
#include "wallet.h"    // wallet::game::enabled()
#include "items.h"     // items::label (the Done text)
#include "vehicles.h"  // vehicles::modelKey / label
#include "spawn.h"

namespace spawn {
namespace {

// ---- Constants (build 1.0.2.1 only; wallet::game::init() verified the build before anything here runs) ----
constexpr uintptr_t  kRvaPin        = 0x381A110;             // engine helper: pin a weak task handle
constexpr uintptr_t  kRvaUnpin      = 0x205D410;             // engine helper: release the pin
constexpr uint64_t   kGiveTypeHash  = 0xB160382E3F59FF92ull; // task-type hash item gives work with (vehicle type)
constexpr int        kGiveFrames    = 90;                     // max frames to wait for the task to finish
constexpr uint64_t   kGiveReason    = 0xE4DF46D5ull << 32;    // reason cell of the give call

// ---- State (file-static; the plugin is reloaded as a whole, so a hot reload starts clean) ----
bool     gItemNative = false;      // set by init: every native the item give needs exists
bool     gVehNative  = false;      // set by init: every native the vehicle feature needs exists
bool     gItemInitDone = false;    // init() ran (the native check needs the script fiber)
bool     gItemOff    = false;      // item give disabled itself (fault); the rest of the menu keeps working
uint64_t gLastAction = 0;          // GetTickCount64() of the last give/spawn (2-second cooldown)

uint64_t gCacheProg   = 0;         // token cache: (program, hash) -> token, filled once per session
uint64_t gCacheHash   = 0;
uint32_t gCacheToken  = 0;
int      gProgramSlot = -1;        // TLS slot that yielded the program (for the log line)

// Probes the first and the last byte of [ptr, ptr + bytes): true when both are readable.
bool readable(uint64_t ptr, uint64_t bytes) {
  if (ptr == 0 || bytes == 0) return false;
  __try {
    volatile const uint8_t* p = reinterpret_cast<volatile const uint8_t*>(ptr);
    const uint8_t a = p[0];
    const uint8_t b = p[bytes - 1];
    return a != b || a == b;   // both volatile reads above are the probe; this only uses them
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

// The program of the current script thread: TLS (gs:[0x58]) -> game TLS block -> thread -> program.
// Layout from Kerosene's currentProgram(); every read in __try. The block is looked up in the game's TLS
// slots tls+0x80+8*slot (0..63); the first block whose thread has a program pointer inside the game image
// wins. Returns 0 when nothing was found (giveItem then reports "script program not found").
uint64_t currentProgram() {
  uint8_t* base = static_cast<uint8_t*>(getGameBase());
  __try {
    const uint64_t tls = __readgsqword(0x58);
    if (tls == 0) return 0;
    for (int slot = 0; slot < 64; ++slot) {
      const uint64_t block = *reinterpret_cast<uint64_t*>(tls + 0x80 + 8ull * static_cast<unsigned>(slot));
      if (block == 0) continue;
      const uint64_t thread = *reinterpret_cast<uint64_t*>(block + 0x00);
      if (thread == 0) continue;
      const uint64_t prog = *reinterpret_cast<uint64_t*>(thread + 0x10);
      if (prog == 0) continue;
      if (reinterpret_cast<uint8_t*>(prog) >= base && reinterpret_cast<uint8_t*>(prog) < base + 0x20000000ull) {
        gProgramSlot = slot;
        return prog;
      }
    }
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return 0;
  }
  return 0;
}

// Strong-handle lookup Kerosene uses to poll a pinned task: heap context at TLS block +0x1470, slots at
// +0x1610, stride +0x161C, slot = (handle >> 4) & 0xFFFFFF, object = value & 0x00FFFFFFFFFFFFFF.
// Returns the object address or 0 when unreadable.
uint64_t resolveStrong(uint32_t handle) {
  __try {
    const uint64_t tls = __readgsqword(0x58);
    if (tls == 0) return 0;
    const uint64_t block = *reinterpret_cast<uint64_t*>(tls + 0x80);
    if (block == 0) return 0;
    const uint64_t ctx = *reinterpret_cast<uint64_t*>(block + 0x1470);
    if (ctx == 0) return 0;
    const uint64_t slot = (static_cast<uint64_t>(handle) >> 4) & 0xFFFFFFull;
    const uint64_t value = *reinterpret_cast<uint64_t*>(ctx + 0x1610 + slot * 0x161Cull);
    return value & 0x00FFFFFFFFFFFFFFull;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return 0;
  }
}

// One type-table entry walk step, guarded: reads count (max 64) and the entry's base and token.
// Returns false when the table or the entry is unreadable.
bool readEntry(uint64_t prog, int index, uint64_t& base, uint32_t& token) {
  __try {
    const uint32_t count = *reinterpret_cast<uint32_t*>(prog + 0x144);
    if (static_cast<uint32_t>(index) >= count || index >= 64) return false;
    const uint64_t entry = prog + 0x148 + 24ull * static_cast<unsigned>(index);
    base  = *reinterpret_cast<uint64_t*>(entry + 0x10);
    token = *reinterpret_cast<uint32_t*>(entry + 0x14);
    return base != 0;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

// Scans one entry's records (136 bytes each, hash at +0x10, records pointer at base+0x30) for the hash, in
// blocks of 1024, at most 200000 records. Returns the record's hash match (true = found).
bool scanRecords(uint64_t base, uint64_t typeHash, bool& found) {
  found = false;
  __try {
    const uint64_t records = *reinterpret_cast<uint64_t*>(base + 0x30);
    if (records == 0) return true;   // nothing to scan, no fault
    for (uint64_t done = 0; done < 200000ull && !found; ) {
      // One block of up to 1024 records; a fault anywhere ends the scan (returns false).
      for (uint64_t i = 0; i < 1024ull && done < 200000ull; ++i, ++done) {
        const uint64_t hash = *reinterpret_cast<uint64_t*>(records + done * 136ull + 0x10);
        if (hash == typeHash) { found = true; break; }
      }
    }
    return true;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

// Token of `typeHash` in the program's type table (0 when not found). Cached once per session.
uint32_t tokenFor(uint64_t prog, uint64_t typeHash) {
  if (prog == 0) return 0;
  if (gCacheProg == prog && gCacheHash == typeHash) return gCacheToken;
  uint32_t token = 0;
  for (int index = 0; index < 64 && token == 0; ++index) {
    uint64_t base = 0;
    uint32_t candidate = 0;
    if (!readEntry(prog, index, base, candidate)) break;
    bool found = false;
    if (!scanRecords(base, typeHash, found)) break;
    if (found) token = candidate;
  }
  gCacheProg = prog;
  gCacheHash = typeHash;
  gCacheToken = token;
  return token;
}

// The engine pin helper (RVA kRvaPin): holder is a 4-cell out block, task the weak task object.
// Guarded: a fault here is the fault that disables the item give.
bool callPin(uint64_t* holder, uint64_t task) {
  __try {
    auto* fn = reinterpret_cast<void(*)(void*, void*)>(static_cast<uint8_t*>(getGameBase()) + kRvaPin);
    fn(holder, reinterpret_cast<void*>(task));
    return true;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

// The engine unpin helper (RVA kRvaUnpin). Always called exactly once after the poll loop.
void callUnpin(uint64_t* holder) {
  __try {
    auto* fn = reinterpret_cast<void(*)(void*, void*)>(static_cast<uint8_t*>(getGameBase()) + kRvaUnpin);
    fn(holder, nullptr);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    logLine("Drop100K: items off: unpin faulted");
  }
}

// Status byte of a pinned task (byte 2 of the qword at object+0x10); 0 when the object is unreadable.
int taskStatus(uint64_t at) {
  __try {
    if (at == 0) return 0;
    return static_cast<int>(((*reinterpret_cast<const uint64_t*>(at + 0x10)) >> 16) & 0xFFu);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return 0;
  }
}

}  // namespace

// ---- Item give (Task 4b) -----------------------------------------------------------------------
// True when the inventory count of `hash` rose. result carries the Done-screen text ("+N <label>",
// "refused ...", "items off: ..."). A fault anywhere sets gItemOff and disables only this feature.
bool giveItem(uint32_t hash, int count, std::string& result) {
  if (!wallet::game::enabled()) { result = "items off: mod disabled"; return false; }
  if (!gItemNative) { result = gItemInitDone ? "items off: a native is missing" : "items off: not ready yet"; return false; }
  if (gItemOff) { result = "items off (faulted earlier this session)"; return false; }
  const uint64_t now = GetTickCount64();
  if (now - gLastAction < 2000ull) { result = "wait..."; return false; }

  // Before-count (natives; init() checked they exist).
  const Entity ped = PLAYER::PLAYER_PED_ID();
  const int inv = INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(ped);
  const int before = INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, hash, FALSE);

  // Task-type token of the running script program.
  const uint64_t prog = currentProgram();
  char line[160];
  if (prog != 0) {
    std::snprintf(line, sizeof(line), "Drop100K: program at %p (tls slot %d)", reinterpret_cast<void*>(prog), gProgramSlot);
    line[sizeof(line) - 1] = '\0';
    logLine(line);
  }
  const uint32_t token = tokenFor(prog, kGiveTypeHash);
  if (token == 0) {
    gItemOff = true;
    result = (prog == 0) ? "items off: script program not found" : "items off: task type not found";
    return false;
  }

  // The give: a weak task object comes back (Entity is pushed as two cells by vh::invoke).
  const Any task = WEAPON::VI_GIVE_ITEM_TO_PED_ASYNC(ped, (Any)0, (Any)0, (Any)hash,
                                             static_cast<uint64_t>(static_cast<uint32_t>(count)) | 0xFFFFFFFF00000000ull,
                                             kGiveReason, (Any)2, (Any)0, static_cast<int>(token));
  gLastAction = GetTickCount64();

  // Pin it so the engine keeps the task alive while we poll.
  uint64_t holder[4] = {0, 0, 0, 0};
  if (task == 0 || !readable(task, 0x40)) {
    result = "items off: no task came back";
    gItemOff = true;
    return false;
  }
  if (!callPin(holder, task) || (static_cast<uint32_t>(holder[0]) == 0)) {
    gItemOff = true;
    result = "items off: pin failed";
    return false;
  }

  // Poll: status is byte 2 of the qword at task+0x10; 5 = done, other >= 5 = refused.
  int status = 0;
  for (int frame = 0; frame < kGiveFrames; ++frame) {
    const uint64_t at = resolveStrong(static_cast<uint32_t>(holder[0]));
    status = taskStatus(at);
    if (status >= 5) break;
    WAIT(0);
  }
  // Unpin always, exactly once, here - after the poll, never before the task reached status >= 5
  // on its own (releasing early crashed the game in Kerosene's tests).
  callUnpin(holder);

  const int after = INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, hash, FALSE);
  std::snprintf(line, sizeof(line), "Drop100K: give %08X x%d: before %d after %d (status %u)", hash, count, before, after,
                static_cast<unsigned>(status));
  line[sizeof(line) - 1] = '\0';
  logLine(line);

  if (after > before) {
    const int abs = items::indexOf(hash);
    result = std::string("+") + std::to_string(after - before) + " "
            + ((abs >= 0) ? items::label(abs) : std::to_string(hash));
    return true;
  }
  if (status >= 6) { result = std::string("refused (status ") + std::to_string(status) + ")"; return false; }
  result = (after == before) ? "refused: count unchanged" : "refused";
  return false;
}

// ---- Native check, vehicles, remove (Task 5a) ------------------------------------------------
// Appends "Drop100K: <feature> off: native <id> missing" to why, one line per missing native separated by
// "; " so the whole buffer is one log line (logLine adds the line break itself).
void noteMissing(char* why, int whyLen, const char* feature, uint64_t id) {
  if (why == nullptr || whyLen <= 0) return;
  char line[128];
  std::snprintf(line, sizeof(line), "%sDrop100K: %s off: native %016llX missing",
                (why[0] != '\0') ? "; " : "", feature, static_cast<unsigned long long>(id));
  line[sizeof(line) - 1] = '\0';
  const size_t used = std::strlen(why);
  if (used >= static_cast<size_t>(whyLen)) return;
  std::snprintf(why + used, static_cast<size_t>(whyLen) - used, "%s", line);
}

bool init(char* why, int whyLen) {
  if (why != nullptr && whyLen > 0) why[0] = '\0';
  gItemNative = true;
  gVehNative = true;
  struct Need { uint64_t id; const char* feature; bool* flag; };
  const Need needs[] = {
      {0x6471F11FF69D8A77ull, "items",    &gItemNative},   // PLAYER_PED_ID
      {0x5C09919CEC2DCB5Dull, "items",    &gItemNative},   // _INVENTORY_GET_INVENTORY_ID_FROM_PED
      {0x0368842118780FA2ull, "items",    &gItemNative},   // _INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID
      {0xF6B90B9A3B4F8493ull, "items",    &gItemNative},   // VI_GIVE_ITEM_TO_PED_ASYNC
      {0x6471F11FF69D8A77ull, "vehicles", &gVehNative},    // PLAYER_PED_ID
      {0x6C660BB25792A0F9ull, "vehicles", &gVehNative},    // GET_ENTITY_COORDS
      {0xA44F6468DBED263Full, "vehicles", &gVehNative},    // GET_ENTITY_FORWARD_VECTOR
      {0x91D0AAF83DCF226Aull, "vehicles", &gVehNative},    // GET_ENTITY_HEADING
      {0xD1F0E9882BD42914ull, "vehicles", &gVehNative},    // DOES_ENTITY_EXIST
      {0x9C8175D8D69C4A3Eull, "vehicles", &gVehNative},    // GET_DRIVER_OF_VEHICLE
      {0x73B58F071DF56F62ull, "vehicles", &gVehNative},    // DELETE_VEHICLE
      {0xFE1F80AD8D9CCCDAull, "vehicles", &gVehNative},    // SET_VEHICLE_ON_GROUND_PROPERLY
  };
  bool allOk = true;
  for (const Need& n : needs) {
    if (nativeExists(n.id)) continue;
    *n.flag = false;
    allOk = false;
    noteMissing(why, whyLen, n.feature, n.id);
  }
  gItemInitDone = true;
  if (allOk) logLine("Drop100K: natives ok (items, vehicles)");
  return allOk;
}

// Tracked vehicles (at most kMaxSpawned). Destroyed ones drop out when the count is read.
constexpr size_t kMaxSpawned = 10;
std::vector<Vehicle> gSpawned;

int spawnedCount() {
  size_t kept = 0;
  for (size_t i = 0; i < gSpawned.size(); ++i) {
    if (ENTITY::DOES_ENTITY_EXIST(gSpawned[i])) gSpawned[kept++] = gSpawned[i];
  }
  gSpawned.resize(kept);
  return static_cast<int>(gSpawned.size());
}

bool spawnVehicle(int absIndex, std::string& result) {
  if (!wallet::game::enabled()) { result = "vehicles off: mod disabled"; return false; }
  if (!gVehNative) { result = gItemInitDone ? "vehicles off: a native is missing" : "vehicles off: not ready yet"; return false; }
  const uint64_t now = GetTickCount64();
  if (now - gLastAction < 2000ull) { result = "wait..."; return false; }
  if (spawnedCount() >= static_cast<int>(kMaxSpawned)) { result = "10 spawned - remove some first"; return false; }
  if (absIndex < 0 || absIndex >= vehicles::kCount) { result = "vehicles off: bad index"; return false; }

  // 6 m in front of the player, at the player's height, heading = the player's heading (radians).
  const Entity player = PLAYER::PLAYER_PED_ID();
  Vector3 p = ENTITY::GET_ENTITY_COORDS(player, TRUE);
  const Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(player);
  p.x += f.x * 6.0f;
  p.y += f.y * 6.0f;
  const float heading = ENTITY::GET_ENTITY_HEADING(player);

  Vehicle out{};
  if (!::spawnVehicle(vehicles::modelKey(absIndex), p, heading, &out)) {
    result = "the game refused (see ViceHook.log)";
    return false;
  }
  gLastAction = GetTickCount64();
  VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(out, TRUE, 0, FALSE);
  gSpawned.push_back(out);
  char line[160];
  std::snprintf(line, sizeof(line), "Drop100K: spawn %s -> spawned %d", vehicles::label(absIndex), spawnedCount());
  line[sizeof(line) - 1] = '\0';
  logLine(line);
  result = std::string("+") + vehicles::label(absIndex);
  return true;
}

// Deletes only tracked vehicles whose driver seat is empty; the one the player sits in is kept.
int removeSpawned(std::string& result) {
  int removed = 0;
  int kept = 0;
  for (size_t i = 0; i < gSpawned.size(); ++i) {
    const Vehicle v = gSpawned[i];
    if (!ENTITY::DOES_ENTITY_EXIST(v)) continue;   // already gone: neither removed nor kept
    const Entity driver = VEHICLE::GET_DRIVER_OF_VEHICLE(v);
    if (driver.valid()) { ++kept; continue; }
    // DELETE_VEHICLE: its generated wrapper is typed (Any) - one cell - while every corroborated
    // vehicle native (GET_DRIVER_OF_VEHICLE, EXPLODE_VEHICLE) takes the 16-byte Entity (two cells).
    // The Entity is pushed as two cells here, which is the SDK's documented way to pass an entity.
    vh::invoke<void>(0x73B58F071DF56F62ull, v);
    ++removed;
  }
  gSpawned.clear();
  char line[128];
  std::snprintf(line, sizeof(line), "Drop100K: removed %d spawned vehicle(s), kept %d", removed, kept);
  line[sizeof(line) - 1] = '\0';
  logLine(line);
  result = std::to_string(removed);
  return removed;
}

}  // namespace spawn
