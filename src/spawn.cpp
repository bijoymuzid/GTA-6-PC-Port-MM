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
#include <string>

#include "main.h"      // ViceHook SDK
#include "wallet.h"    // wallet::game::enabled()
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

}  // namespace

// ---- Task 3 stubs (replaced by Tasks 4b / 5a) -----------------------------------------------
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

}  // namespace spawn
