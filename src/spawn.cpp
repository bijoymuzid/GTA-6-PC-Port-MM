// Drop100K 2.0 spawning layer - items and vehicles through the game's own natives (ViceHook).
// Task 4a: bookkeeping for the item give (script program, task-type token, strong-handle lookup).
//          Nothing in this part calls a native or writes memory; every raw read is inside __try/__except.
// Task 4b: giveItem (pin, call, poll, unpin).   Task 5a: init (native check), vehicles.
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
bool     gPlayerNative = false;    // set by init: every native the heal feature needs exists
bool     gVehicleFxNative = false; // set by init: every native the repair/clean features need exists
bool     gClockNative = false;     // set by init: every native the time feature needs exists
bool     gWeatherNative = false;   // set by init: every native the weather feature needs exists
bool     gWantedNative = false;    // wanted pack (clear/set/never): every native exists
bool     gWeaponNative = false;    // weapons pack (infinite ammo/explosive/one-shot): every native exists
bool     gVehToolsNative = false;  // vehicle tools pack: every native exists
bool     gStaminaNative = false;   // unlimited stamina: every native exists
bool     gItemInitDone = false;    // init() ran (the native check needs the script fiber)
bool     gItemOff    = false;      // item give disabled itself (fault); the rest of the menu keeps working
uint64_t gLastAction = 0;          // GetTickCount64() of the last give/spawn (2-second cooldown)

uint64_t gCacheProg   = 0;         // token cache: (program, hash) -> token, filled once per session
uint64_t gCacheHash   = 0;
uint32_t gCacheToken  = 0;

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

// Copies n bytes from game memory (guarded; false when unreadable or on a fault).
bool rd(uint64_t p, void* out, size_t n) {
  if (p == 0 || n == 0 || !readable(p, n)) return false;
  __try {
    std::memcpy(out, reinterpret_cast<void*>(p), n);
    return true;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

uint64_t gScriptCtx = 0;         // the script context the program came from (for the log line)

// Diagnostic: one line per step of currentProgram() so a failure says which read was empty or faulted.
// Values are kept in plain integers because __try functions may hold no C++ object.
uint64_t gDiagTls = 0, gDiagBlock = 0, gDiagCtx = 0, gDiagFn = 0, gDiagProg = 0;
int      gDiagStep = 0;   // 1 tls, 2 block, 3 ctx, 4 fn, 5 call done; negative = fault at that step
void logProgramDiag() {
  char line[260];
  std::snprintf(line, sizeof(line),
                "Drop100K: program diag: step %d tls 0x%llX block 0x%llX ctx 0x%llX fn 0x%llX prog 0x%llX",
                gDiagStep, static_cast<unsigned long long>(gDiagTls), static_cast<unsigned long long>(gDiagBlock),
                static_cast<unsigned long long>(gDiagCtx), static_cast<unsigned long long>(gDiagFn),
                static_cast<unsigned long long>(gDiagProg));
  line[sizeof(line) - 1] = '\0';
  logLine(line);
}

// Reads the script context (block +0x1478) and the heap context (block +0x1470) of a TLS block candidate.
// Both must be non-null and the context's vtable and method [4] must lie inside the game image.
bool readContexts(uint64_t block, uint64_t& ctx, uint64_t& heap, uint64_t& fn) {
  ctx = 0; heap = 0; fn = 0;
  if (block == 0 || !rd(block + 0x1470, &heap, 8) || !rd(block + 0x1478, &ctx, 8)) return false;
  if (ctx == 0 || heap == 0) return false;
  const uint8_t* base = static_cast<const uint8_t*>(getGameBase());
  const uint8_t* end = base + 0x20000000ull;
  uint64_t vtable = 0;
  if (!rd(ctx, &vtable, 8) || vtable == 0) return false;
  if (!rd(vtable + 4 * 8, &fn, 8) || fn == 0) return false;
  const uint8_t* f = reinterpret_cast<const uint8_t*>(fn);
  return f >= base && f < end;
}

// Diagnostic: the TLS array entries (gs:[0x58] + 8*slot, slots 0..63) whose block has a script or heap
// context, one line in total, so the real layout can be read from ViceHook.log.
void logTlsScan(uint64_t tls) {
  char line[700];
  int used = std::snprintf(line, sizeof(line), "Drop100K: tls scan (gs:[0x58]=0x%llX):",
                           static_cast<unsigned long long>(tls));
  for (int slot = 0; slot < 64 && used >= 0 && used < static_cast<int>(sizeof(line)) - 80; ++slot) {
    uint64_t block = 0, ctx = 0, heap = 0, fn = 0;
    if (!rd(tls + 8ull * static_cast<unsigned>(slot), &block, 8) || block == 0) continue;
    if (!rd(block + 0x1478, &ctx, 8) || !rd(block + 0x1470, &heap, 8)) continue;
    if (ctx == 0 && heap == 0) continue;
    used += std::snprintf(line + used, sizeof(line) - static_cast<size_t>(used), " [%d] block 0x%llX ctx 0x%llX heap 0x%llX fn 0x%llX;",
                          slot, static_cast<unsigned long long>(block), static_cast<unsigned long long>(ctx),
                          static_cast<unsigned long long>(heap), static_cast<unsigned long long>(fn));
  }
  line[sizeof(line) - 1] = '\0';
  logLine(line);
}

int gTlsArrayOff = -1;   // TLS slot (index into the gs:[0x58] array) that holds the game's block (-1 = not found yet)

// The program of the current script thread, as the task builder (game RVA 0x192D3C0) finds it: it reads the
// game's TLS array from gs:[0x58] (redirected by the emulator's thunk), takes slot 0, the script context at
// block +0x1478, and calls the context's virtual method [4] to get the program. Which array the thunk
// redirects to is found from evidence, not assumed: the candidates are gs:[0x58] itself (what the game's
// code reads) and gs:[0x58] + 0x80 (VIctory's redirection); a candidate counts only when it validates.
// Returns 0 when no candidate validates or anything is unreadable.
uint64_t currentProgram() {
  gScriptCtx = 0;
  gDiagStep = 0; gDiagTls = 0; gDiagBlock = 0; gDiagCtx = 0; gDiagFn = 0; gDiagProg = 0;
  __try {
    gDiagTls = __readgsqword(0x58);
    if (gDiagTls == 0) { gDiagStep = 1; logProgramDiag(); return 0; }
    // The game's TLS slot is whatever index the emulator gave the mapped image (14 under larp in one run,
    // 16 under VIctory): found by scanning, not assumed - the way ViceHook's own spawn code finds it.
    int slot = gTlsArrayOff;
    bool found = false;
    if (slot < 0) {
      for (int i = 0; i < 64 && !found; ++i) {
        uint64_t block = 0, ctx = 0, heap = 0, fn = 0;
        if (!rd(gDiagTls + 8ull * static_cast<unsigned>(i), &block, 8) || !readContexts(block, ctx, heap, fn)) continue;
        gDiagBlock = block; gDiagCtx = ctx; gDiagFn = fn; found = true; slot = i;
      }
    } else {
      uint64_t block = 0, ctx = 0, heap = 0, fn = 0;
      if (rd(gDiagTls + 8ull * static_cast<unsigned>(slot), &block, 8) && readContexts(block, ctx, heap, fn)) {
        gDiagBlock = block; gDiagCtx = ctx; gDiagFn = fn; found = true;
      } else {
        slot = -1;   // the cached slot stopped answering: scan again next time
      }
    }
    gTlsArrayOff = slot;
    if (found) {
      static int loggedSlot = -2;   // the slot is logged when it is first found or changes
      if (loggedSlot != slot) {
        loggedSlot = slot;
        char sl[80];
        std::snprintf(sl, sizeof(sl), "Drop100K: game TLS slot is %d (ctx 0x%llX)", slot, static_cast<unsigned long long>(gDiagCtx));
        sl[sizeof(sl) - 1] = 0;
        logLine(sl);
      }
    }
    if (!found) {
      gDiagStep = 3;
      logTlsScan(gDiagTls);
      logProgramDiag();
      return 0;
    }
    using ProgramFn = uint64_t(__fastcall*)(uint64_t);
    gDiagProg = reinterpret_cast<ProgramFn>(gDiagFn)(gDiagCtx);
    gDiagStep = 5;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    gDiagStep = -gDiagStep;
    logProgramDiag();
    return 0;
  }
  if (gDiagProg == 0) logProgramDiag();
  gScriptCtx = gDiagCtx;
  return gDiagProg;
}

// A type range of a program: tokens base..end-1 live in `mod`'s records. 24 bytes, as the game stores them.
struct Range { uint64_t mod; uint64_t x; uint32_t base; uint32_t end; };

// Strong-handle lookup used to poll a pinned task (the GC moves the object and updates the slot): heap context
// at TLS block +0x1470, slots at +0x1610, stride read from +0x161C, slot = (handle >> 4) & 0xFFFFFF, value =
// object | 1 << 56. Verified in game by spawnlab (lines 148-159). Returns the object address or 0.
uint64_t resolveStrong(uint32_t handle) {
  __try {
    const uint64_t tls = __readgsqword(0x58);
    if (tls == 0) return 0;
    const uint64_t off = (gTlsArrayOff >= 0) ? 8ull * static_cast<unsigned>(gTlsArrayOff) : 0x70ull;   // slot 14 = larp's
    uint64_t block = 0;
    if (!rd(tls + off, &block, 8) || block == 0) return 0;
    uint64_t ctx = 0;
    if (!rd(block + 0x1470, &ctx, 8) || ctx == 0) return 0;
    uint64_t slots = 0;
    uint32_t stride = 0;
    if (!rd(ctx + 0x1610, &slots, 8) || !rd(ctx + 0x161C, &stride, 4)) return 0;
    if (slots == 0 || stride == 0) return 0;
    uint64_t v = 0;
    if (!rd(slots + ((static_cast<uint64_t>(handle) >> 4) & 0xFFFFFFull) * static_cast<uint64_t>(stride), &v, 8)) return 0;
    return v & 0x00FFFFFFFFFFFFFFull;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return 0;
  }
}

// The program's token for a type, found by the type's hash (record +0x10). Tokens are per program: each range's
// token is its base plus the record's index. Spawnlab lines 126-143, plus a guard on absurd range sizes.
uint32_t tokenFor(uint64_t prog, uint64_t typeHash) {
  if (prog == 0) return 0;
  if (gCacheProg == prog && gCacheHash == typeHash) return gCacheToken;
  uint64_t tab = 0;
  uint32_t count = 0;
  if (!rd(prog + 0x148, &tab, 8) || !rd(prog + 0x144, &count, 4)) return 0;
  static uint8_t buf[136 * 4096];
  uint32_t token = 0;
  for (uint32_t i = 0; i < count && i < 64 && token == 0; ++i) {
    Range e;
    uint64_t recs = 0;
    if (!rd(tab + i * 24ull, &e, 24) || !rd(e.mod + 0x30, &recs, 8)) continue;
    if (e.end < e.base || e.end - e.base > 1000000u) continue;
    for (uint32_t first = e.base; first < e.end && token == 0; first += 4096) {
      const uint32_t n = (e.end - first < 4096) ? (e.end - first) : 4096u;
      if (!rd(recs + (first - e.base) * 136ull, buf, static_cast<size_t>(n) * 136ull)) break;
      for (uint32_t k = 0; k < n; ++k) {
        if (*reinterpret_cast<uint64_t*>(buf + static_cast<size_t>(k) * 136 + 0x10) == typeHash) { token = first + k; break; }
      }
    }
  }
  if (token != 0) { gCacheProg = prog; gCacheHash = typeHash; gCacheToken = token; }
  return token;
}

// One diagnostic line with the program's type ranges, logged when no range holds the give type:
// "Drop100K: type ranges: [0] tokens 0..29307 module 0x... records 0x...; [1] ..." (truncated safely).
void logTypeRanges(uint64_t prog) {
  char line[700];
  int used = std::snprintf(line, sizeof(line), "Drop100K: type ranges:");
  uint64_t tab = 0;
  uint32_t count = 0;
  if (!rd(prog + 0x148, &tab, 8) || !rd(prog + 0x144, &count, 4)) {
    logLine("Drop100K: type ranges: program table unreadable");
    return;
  }
  for (uint32_t i = 0; i < count && i < 64; ++i) {
    Range e;
    uint64_t recs = 0;
    if (!rd(tab + i * 24ull, &e, 24)) continue;
    rd(e.mod + 0x30, &recs, 8);
    if (used < 0 || used >= static_cast<int>(sizeof(line)) - 96) break;
    used += std::snprintf(line + used, sizeof(line) - static_cast<size_t>(used), " [%u] tokens %u..%u module 0x%llX records 0x%llX;",
                         static_cast<unsigned>(i), static_cast<unsigned>(e.base), static_cast<unsigned>(e.end ? e.end - 1 : 0),
                         static_cast<unsigned long long>(e.mod), static_cast<unsigned long long>(recs));
  }
  line[sizeof(line) - 1] = '\0';
  logLine(line);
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
  // Diagnostic: the ped and the inventory id the count was read from (no raw game calls here).
  {
    char d[160];
    std::snprintf(d, sizeof(d), "Drop100K: give diag: ped %016llX:%016llX inv %d before %d",
                  static_cast<unsigned long long>(ped.a), static_cast<unsigned long long>(ped.b), inv, before);
    d[sizeof(d) - 1] = '\0';
    logLine(d);
  }

  // Task-type token of the running script program.
  const uint64_t prog = currentProgram();
  char line[160];
  if (prog != 0) {
    std::snprintf(line, sizeof(line), "Drop100K: program at %p (ctx %p)", reinterpret_cast<void*>(prog), reinterpret_cast<void*>(gScriptCtx));
    line[sizeof(line) - 1] = '\0';
    logLine(line);
  }
  const uint32_t token = tokenFor(prog, kGiveTypeHash);
  if (token == 0) {
    gItemOff = true;
    if (prog != 0) logTypeRanges(prog);
    result = (prog == 0) ? "items off: script program not found" : "items off: task type not found";
    return false;
  }

  // The give: a weak task object comes back (Entity is pushed as two cells by vh::invoke).
  // Cell layout, read from the native's handler (game RVA 0x192DA80, which gets the cells after the ped):
  //   block +0x00 guid (2 cells), +0x10 item hash, +0x14 named-item id (0), +0x18 count mode (0 = the item's
  //   default stack x count), +0x1C count, +0x20 reason, +0x24 second reason, +0x28 landing (2 = store, skips the
  //   room check), +0x2C what to do when there is no room (0 = refuse), then the token.
  // The SDK wrapper takes the block as Any cells: guid lo, guid hi, hash, mode|count<<32, reason, landing.
  const uint64_t modeCount = (static_cast<uint64_t>(static_cast<uint32_t>(count)) << 32) | 0ull;        // mode 0
  const uint64_t landingNoRoom = (0ull << 32) | 2ull;                                                  // landing 2, no-room 0
  const Any task = WEAPON::VI_GIVE_ITEM_TO_PED_ASYNC(ped, (Any)0, (Any)0, (Any)hash, modeCount,
                                             kGiveReason, landingNoRoom, (Any)0, static_cast<int>(token));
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
  {
    char pinLine[128];
    std::snprintf(pinLine, sizeof(pinLine), "Drop100K: pin handle 0x%08X, task %p", static_cast<unsigned>(holder[0]),
                  reinterpret_cast<void*>(task));
    pinLine[sizeof(pinLine) - 1] = '\0';
    logLine(pinLine);
  }

  // Poll: status is byte 2 of the qword at task+0x10; 5 = done, other >= 5 = refused.
  int status = 0;
  bool finished = false;
  for (int frame = 0; frame < kGiveFrames; ++frame) {
    const uint64_t at = resolveStrong(static_cast<uint32_t>(holder[0]));
    status = taskStatus(at);
    if (status >= 5) { finished = true; break; }
    WAIT(0);
  }
  // A task that never reached status 5 is never unpinned: releasing an unfinished task crashed the game
  // (Kerosene / spawnlab). The one kept strong handle is harmless; the item give turns itself off instead.
  if (!finished) {
    char stuck[128];
    gItemOff = true;
    std::snprintf(stuck, sizeof(stuck), "Drop100K: items off: task did not finish (status %d) - pin kept", status);
    stuck[sizeof(stuck) - 1] = '\0';
    logLine(stuck);
    result = "items off: task did not finish";
    return false;
  }
  // Unpin exactly once, here - after the task reached status >= 5.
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

// The found-vehicles file beside the plugin: <folder of Drop100K.asi>\Drop100K.vehicles. Empty when unknown.
void vehiclesFilePath(char* out, size_t n) {
  out[0] = '\0';
  HMODULE self = nullptr;
  if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                          reinterpret_cast<LPCWSTR>(&vehiclesFilePath), &self)) return;
  wchar_t w[MAX_PATH] = {0};
  const DWORD len = GetModuleFileNameW(self, w, MAX_PATH);
  if (len == 0 || len >= MAX_PATH) return;
  for (DWORD i = len; i > 0; --i) {
    if (w[i - 1] == L'\\') { w[i] = 0; break; }
  }
  char narrow[MAX_PATH] = {0};
  if (WideCharToMultiByte(CP_ACP, 0, w, -1, narrow, MAX_PATH, nullptr, nullptr) == 0) return;
  std::snprintf(out, n, "%sDrop100K.vehicles", narrow);
}

// Loads the saved vehicle keys (one 16-hex-digit key per line) into the Vehicles list. Logged once.
void loadSavedVehicles() {
  char path[MAX_PATH];
  vehiclesFilePath(path, sizeof(path));
  const size_t before = vehicles::gFound.size();
  if (!vehicles::loadFound(path)) return;   // no file yet: nothing was ever added
  char line[160];
  std::snprintf(line, sizeof(line), "Drop100K: vehicles loaded: %u saved row(s) from Drop100K.vehicles",
                static_cast<unsigned>(vehicles::gFound.size() - before));
  line[sizeof(line) - 1] = '\0';
  logLine(line);
}

bool init(char* why, int whyLen) {
  if (why != nullptr && whyLen > 0) why[0] = '\0';
  gItemNative = true;
  gVehNative = true;
  gPlayerNative = true;
  gVehicleFxNative = true;
  gClockNative = true;
  gWeatherNative = true;
  gWantedNative = true;
  gWeaponNative = true;
  gVehToolsNative = true;
  gStaminaNative = true;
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
      {0xFE1F80AD8D9CCCDAull, "vehicles", &gVehNative},    // SET_VEHICLE_ON_GROUND_PROPERLY
      {0xE5D157829F6B52FEull, "vehicles", &gVehNative},    // GET_VEHICLE_PED_IS_USING (auto-add)
      {0x6471F11FF69D8A77ull, "player", &gPlayerNative},   // PLAYER_PED_ID
      {0x158C3F087DC97878ull, "player", &gPlayerNative},   // GET_ENTITY_HEALTH
      {0x92E8F3C3EA28A89Full, "player", &gPlayerNative},   // GET_ENTITY_MAX_HEALTH
      {0x742054EA53D89812ull, "player", &gPlayerNative},   // SET_ENTITY_HEALTH
      {0xE5D157829F6B52FEull, "vehiclefx", &gVehicleFxNative}, // GET_VEHICLE_PED_IS_USING
      {0x562E51A9867EED7Dull, "vehiclefx", &gVehicleFxNative}, // SET_VEHICLE_FIXED
      {0x116EA2F58A73CB9Full, "vehiclefx", &gVehicleFxNative}, // SET_VEHICLE_DIRT_LEVEL
      {0x04D21127C5AD3A60ull, "clock", &gClockNative},     // SET_CLOCK_TIME
      {0x3BD903475A3C78C9ull, "player", &gPlayerNative},   // SET_ENTITY_INVINCIBLE
      {0x6D738559B1B46693ull, "wanted", &gWantedNative},   // CLEAR_PLAYER_WANTED_LEVEL (ped form proven live 2026-12-11)
      {0xF6740262543ACD06ull, "wanted", &gWantedNative},   // GET_PLAYER_WANTED_LEVEL
      {0xB7E09B7422A029FEull, "wanted", &gWantedNative},   // GET_WANTED_SCORE
      {0x88C97E5E37D82C5Full, "wanted", &gWantedNative},   // VI_RAISE_PLAYER_WANTED_LEVEL
      {0x3CDC5451252F7504ull, "wanted", &gWantedNative},   // SET_POLICE_IGNORE_PLAYER
      {0xC6E004E4798B2EC7ull, "wanted", &gWantedNative},   // _SET_DISABLE_PLAYER_WANTED_LEVEL
      {0x494358BE0455E1F9ull, "weapons", &gWeaponNative},  // SET_PED_INFINITE_AMMO_CLIP
      {0xB97496400434A90Cull, "weapons", &gWeaponNative},  // explosive-ammo candidate (unnamed Entity,bool; handler beside infinite-ammo)
      {0xDC4745A9D456E737ull, "weapons", &gWeaponNative},  // _SET_PED_HEADSHOT_DAMAGE_MULTIPLIER
      {0xAD41E5E73182066Bull, "vehtools", &gVehToolsNative},  // SET_VEHICLE_CHEAT_POWER_INCREASE
      {0xE96DF8FD94B93678ull, "vehtools", &gVehToolsNative},  // SET_VEHICLE_TYRE_FIXED
      {0x0522993D57192214ull, "vehtools", &gVehToolsNative},  // IS_VEHICLE_TYRE_BURST
      {0xCAEF901A142F5B16ull, "vehtools", &gVehToolsNative},  // SET_VEHICLE_TYRES_CAN_BURST
      {0x187C68171888220Cull, "vehtools", &gVehToolsNative},  // GET_NUMBER_OF_VEHICLE_DOORS
      {0x5B98DBEDAAF31C6Dull, "vehtools", &gVehToolsNative},  // SET_VEHICLE_DOOR_OPEN
      {0xE02F15F695C3DB46ull, "vehtools", &gVehToolsNative},  // SET_VEHICLE_DOOR_SHUT (individual)
      {0x3465D18749B305EBull, "vehtools", &gVehToolsNative},  // SET_VEHICLE_ENGINE_ON
      {0xFE1F80AD8D9CCCDAull, "vehtools", &gVehToolsNative},  // SET_VEHICLE_ON_GROUND_PROPERLY
      {0x0121BBE16337CEB2ull, "vehtools", &gVehToolsNative},  // SET_ENTITY_ROTATION
      {0x91D0AAF83DCF226Aull, "vehtools", &gVehToolsNative},  // GET_ENTITY_HEADING
      {0xC3856EF8851E6EEBull, "vehtools", &gVehToolsNative},  // IS_VEHICLE_DOOR_FULLY_OPEN
      {0x3BD903475A3C78C9ull, "vehtools", &gVehToolsNative},  // SET_ENTITY_INVINCIBLE (vehicle god)
      {0x76C5574A88A5E358ull, "stamina", &gStaminaNative},   // _GET_PED_STAMINA
      {0x49EC11AA34BD501Dull, "stamina", &gStaminaNative},   // _GET_PED_MAX_STAMINA
      {0xA65F76A47DA0922Aull, "stamina", &gStaminaNative},   // _GET_STAMINA_DEPLETION_MULTIPLIER
      {0x09CB540F1897814Dull, "stamina", &gStaminaNative},   // _GET_STAMINA_RECHARGE_MULTIPLIER
      {0x7A276DB410A5C2DDull, "stamina", &gStaminaNative},   // _SET_STAMINA_DEPLETION_MULTIPLIER
      {0xC5754B5BCBA36066ull, "stamina", &gStaminaNative},   // _SET_STAMINA_RECHARGE_MULTIPLIER
      {0x76405DE098A97F2Full, "stamina", &gStaminaNative},   // _RESTORE_PED_STAMINA
      {0xECE1B51627A201A3ull, "weatherfx", &gWeatherNative}, // CLEAR_WEATHER_TYPE_PERSIST
      {0x6D40C881B2E5A6F3ull, "clock", &gClockNative},     // PAUSE_CLOCK
      {0xF8A2AA2669087595ull, "vehiclefx", &gVehicleFxNative}, // SET_VEHICLE_DOORS_LOCKED
      {0x8B353295CA526C73ull, "vehiclefx", &gVehicleFxNative}, // MODIFY_VEHICLE_TOP_SPEED
  };
  bool allOk = true;
  for (const Need& n : needs) {
    if (nativeExists(n.id)) continue;
    *n.flag = false;
    allOk = false;
    noteMissing(why, whyLen, n.feature, n.id);
  }
  loadSavedVehicles();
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
  if (absIndex < 0 || absIndex >= vehicles::kCount + int(vehicles::gFound.size())) {
    result = "vehicles off: bad index";
    return false;
  }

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

// ---- Auto-add the vehicle the player sits in (Task 8b) ------------------------------------------
// Runs every frame while the menu is closed. The model key is read raw (64-bit): the generated
// GET_ENTITY_MODEL wrapper returns a 32-bit Hash and would cut the key.
bool watchPlayerVehicle() {
  if (!wallet::game::enabled() || !gVehNative || !gItemInitDone) return false;
  const Entity player = PLAYER::PLAYER_PED_ID();
  const Entity veh = PED::GET_VEHICLE_PED_IS_USING(player, FALSE);
  if (!veh.valid() || !ENTITY::DOES_ENTITY_EXIST(veh)) return false;
  const uint64_t key = vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, veh);   // GET_ENTITY_MODEL (raw)
  if (key == 0 || vehicles::known(key)) return false;
  if (!vehicles::addFound(key)) return false;
  const vehicles::Entry& e = vehicles::gFound.back();
  {
    char path[MAX_PATH];
    vehiclesFilePath(path, sizeof(path));
    vehicles::saveFound(path, key);   // kept across reloads and restarts
  }
  char line[180];
  std::snprintf(line, sizeof(line), "Drop100K: vehicle added: %s 0x%016llX", e.label,
                static_cast<unsigned long long>(key));
  line[sizeof(line) - 1] = '\0';
  logLine(line);
  std::string note = std::string("Vehicles: added ") + e.label;
  showNotification(note.c_str());
  return true;
}

// ---- Extras (Tier 1): heal, repair, clean, set time. Independent of wallet signatures (Decision 21). ----
bool healPlayer(std::string& result) {
  if (!gPlayerNative) { result = "heal off: a native is missing"; return false; }
  const Entity ped = PLAYER::PLAYER_PED_ID();
  if (!ped.valid() || !ENTITY::DOES_ENTITY_EXIST(ped)) { result = "heal off: player not found"; return false; }
  const int before = ENTITY::GET_ENTITY_HEALTH(ped);
  const int mx = ENTITY::GET_ENTITY_MAX_HEALTH(ped, FALSE);
  ENTITY::SET_ENTITY_HEALTH(ped, mx, ped, FALSE, FALSE);
  const int after = ENTITY::GET_ENTITY_HEALTH(ped);
  char line[128];
  std::snprintf(line, sizeof(line), "Drop100K: heal %d -> %d (max %d)", before, after, mx);
  line[sizeof(line) - 1] = '\0';
  logLine(line);
  result = "healed";
  return true;
}

bool repairVehicle(std::string& result) {
  if (!gVehicleFxNative) { result = "repair off: a native is missing"; return false; }
  const Entity veh = PED::GET_VEHICLE_PED_IS_USING(PLAYER::PLAYER_PED_ID(), FALSE);
  if (!veh.valid() || !ENTITY::DOES_ENTITY_EXIST(veh)) { result = "repair off: not in a vehicle"; return false; }
  VEHICLE::SET_VEHICLE_FIXED(veh);
  logLine("Drop100K: vehicle repaired");
  result = "vehicle repaired";
  return true;
}

bool cleanVehicle(std::string& result) {
  if (!gVehicleFxNative) { result = "clean off: a native is missing"; return false; }
  const Entity veh = PED::GET_VEHICLE_PED_IS_USING(PLAYER::PLAYER_PED_ID(), FALSE);
  if (!veh.valid() || !ENTITY::DOES_ENTITY_EXIST(veh)) { result = "clean off: not in a vehicle"; return false; }
  VEHICLE::SET_VEHICLE_DIRT_LEVEL(veh, 0.0f);
  logLine("Drop100K: vehicle cleaned");
  result = "vehicle cleaned";
  return true;
}

static bool setTimeOfDay(int hour, std::string& result) {
  if (!gClockNative) { result = "time off: a native is missing"; return false; }
  CLOCK::SET_CLOCK_TIME(hour, 0, 0, FALSE);
  char line[96];
  std::snprintf(line, sizeof(line), "Drop100K: time set to %02d:00", hour);
  line[sizeof(line) - 1] = '\0';
  logLine(line);
  result = (hour == 12) ? "time set to noon" : (hour == 8) ? "time set to morning" : "time set to midnight";
  return true;
}

bool setDay(std::string& result) { return setTimeOfDay(12, result); }
bool setNight(std::string& result) { return setTimeOfDay(23, result); }
bool setMorning(std::string& result) { return setTimeOfDay(8, result); }

// ---- Extras (Tier 2, experimental): god, wanted, weather, freeze, lock, boost. Effects judged in-game (Task 6i). ----
bool setGodMode(bool on, std::string& result) {
  if (!gPlayerNative) { result = "god off: a native is missing"; return false; }
  const Entity ped = PLAYER::PLAYER_PED_ID();
  if (!ped.valid() || !ENTITY::DOES_ENTITY_EXIST(ped)) { result = "god off: player not found"; return false; }
  ENTITY::SET_ENTITY_INVINCIBLE(ped, on ? TRUE : FALSE);
  logLine(on ? "Drop100K: god mode on" : "Drop100K: god mode off");
  result = on ? "god mode on" : "god mode off";
  return true;
}

// ---- Wanted pack: clear (read back), set level, never wanted. Ped form proven live 2026-12-11:
// GET_PLAYER_WANTED_LEVEL(me)=2 while (0)=0; CLEAR(me) took level 2->0 and score 400->0, still 0 after 3 s.
bool clearWanted(std::string& result) {
  if (!gWantedNative) { result = "wanted off: a native is missing"; return false; }
  const Entity ped = PLAYER::PLAYER_PED_ID();
  if (!ped.valid() || !ENTITY::DOES_ENTITY_EXIST(ped)) { result = "wanted off: player not found"; return false; }
  const int before = PLAYER::GET_PLAYER_WANTED_LEVEL(ped);
  const int scoreBefore = LAW::GET_WANTED_SCORE(ped);
  PLAYER::CLEAR_PLAYER_WANTED_LEVEL(ped);
  const int after = PLAYER::GET_PLAYER_WANTED_LEVEL(ped);
  const int scoreAfter = LAW::GET_WANTED_SCORE(ped);
  char line[128];
  std::snprintf(line, sizeof(line), "Drop100K: wanted %d -> %d (score %d -> %d)", before, after, scoreBefore, scoreAfter);
  line[sizeof(line) - 1] = '\0';
  logLine(line);
  if (after == 0) { result = "wanted cleared"; return true; }
  result = "wanted still " + std::to_string(after);
  return false;
}

bool setWantedLevel(int level, std::string& result) {
  if (level <= 0) return clearWanted(result);
  if (!gWantedNative) { result = "wanted off: a native is missing"; return false; }
  const Entity ped = PLAYER::PLAYER_PED_ID();
  if (!ped.valid() || !ENTITY::DOES_ENTITY_EXIST(ped)) { result = "wanted off: player not found"; return false; }
  const int before = PLAYER::GET_PLAYER_WANTED_LEVEL(ped);
  PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL(ped, level);   // game daemon applies it (a beat later, when the wanted system is active)
  char line[96];
  std::snprintf(line, sizeof(line), "Drop100K: wanted raise to %d requested (was %d)", level, before);
  line[sizeof(line) - 1] = '\0';
  logLine(line);
  result = "wanted level " + std::to_string(level);
  return true;
}

bool setNeverWanted(bool on, std::string& result) {
  if (!gWantedNative) { result = "wanted off: a native is missing"; return false; }
  const Entity ped = PLAYER::PLAYER_PED_ID();
  if (!ped.valid() || !ENTITY::DOES_ENTITY_EXIST(ped)) { result = "wanted off: player not found"; return false; }
  PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(ped, on ? TRUE : FALSE);
  PLAYER::SET_POLICE_IGNORE_PLAYER(ped, on ? TRUE : FALSE);
  logLine(on ? "Drop100K: never wanted on" : "Drop100K: never wanted off");
  result = on ? "never wanted on" : "never wanted off";
  return true;
}

// ---- Weapons pack: infinite ammo clip (corroborated), explosive ammo (unnamed candidate beside
// the infinite-ammo handler, judged in-game), one-shot headshots (headshot damage multiplier). ----
bool setInfiniteAmmo(bool on, std::string& result) {
  if (!gWeaponNative) { result = "ammo off: a native is missing"; return false; }
  const Entity ped = PLAYER::PLAYER_PED_ID();
  if (!ped.valid() || !ENTITY::DOES_ENTITY_EXIST(ped)) { result = "ammo off: player not found"; return false; }
  WEAPON::SET_PED_INFINITE_AMMO_CLIP(ped, on ? TRUE : FALSE);
  logLine(on ? "Drop100K: infinite ammo on" : "Drop100K: infinite ammo off");
  result = on ? "infinite ammo on" : "infinite ammo off";
  return true;
}

bool setExplosiveAmmo(bool on, std::string& result) {
  if (!gWeaponNative) { result = "explosive off: a native is missing"; return false; }
  const Entity ped = PLAYER::PLAYER_PED_ID();
  if (!ped.valid() || !ENTITY::DOES_ENTITY_EXIST(ped)) { result = "explosive off: player not found"; return false; }
  vh::invoke<void>(0xB97496400434A90Cull, ped, on ? TRUE : FALSE);   // unnamed (entity,bool) candidate; this-frame, re-applied by applyToggles
  logLine(on ? "Drop100K: explosive bullets on" : "Drop100K: explosive bullets off");
  result = on ? "explosive bullets on" : "explosive bullets off";
  return true;
}

bool setOneShot(bool on, std::string& result) {
  if (!gWeaponNative) { result = "one-shot off: a native is missing"; return false; }
  const Entity ped = PLAYER::PLAYER_PED_ID();
  if (!ped.valid() || !ENTITY::DOES_ENTITY_EXIST(ped)) { result = "one-shot off: player not found"; return false; }
  PED::_SET_PED_HEADSHOT_DAMAGE_MULTIPLIER(ped, on ? 100000.0f : 1.0f);
  logLine(on ? "Drop100K: one-shot headshots on" : "Drop100K: one-shot headshots off");
  result = on ? "one-shot headshots on" : "one-shot headshots off";
  return true;
}

// ---- Vehicle tools pack: indestructible, cheat power, flip, tyres, doors, engine. ----
bool setVehicleGod(bool on, std::string& result) {
  if (!gVehToolsNative) { result = "vehicle off: a native is missing"; return false; }
  const Entity veh = PED::GET_VEHICLE_PED_IS_USING(PLAYER::PLAYER_PED_ID(), FALSE);
  if (!veh.valid() || !ENTITY::DOES_ENTITY_EXIST(veh)) { result = "vehicle off: not in a vehicle"; return false; }
  ENTITY::SET_ENTITY_INVINCIBLE(veh, on ? TRUE : FALSE);
  logLine(on ? "Drop100K: vehicle indestructible on" : "Drop100K: vehicle indestructible off");
  result = on ? "indestructible on" : "indestructible off";
  return true;
}

bool setEnginePower(float power, std::string& result) {
  if (!gVehToolsNative) { result = "power off: a native is missing"; return false; }
  const Entity veh = PED::GET_VEHICLE_PED_IS_USING(PLAYER::PLAYER_PED_ID(), FALSE);
  if (!veh.valid() || !ENTITY::DOES_ENTITY_EXIST(veh)) { result = "power off: not in a vehicle"; return false; }
  VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE(veh, power);
  char line[96];
  std::snprintf(line, sizeof(line), "Drop100K: engine power x%.0f applied", static_cast<double>(power));
  line[sizeof(line) - 1] = '\0';
  logLine(line);
  result = "engine power x" + std::to_string(int(power));
  return true;
}

bool flipVehicle(std::string& result) {
  if (!gVehToolsNative) { result = "flip off: a native is missing"; return false; }
  const Entity veh = PED::GET_VEHICLE_PED_IS_USING(PLAYER::PLAYER_PED_ID(), FALSE);
  if (!veh.valid() || !ENTITY::DOES_ENTITY_EXIST(veh)) { result = "flip off: not in a vehicle"; return false; }
  const float heading = ENTITY::GET_ENTITY_HEADING(veh);
  const BOOL upright = VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(veh, TRUE, 0, FALSE);
  ENTITY::SET_ENTITY_ROTATION(veh, Vector3{0.0f, 0.0f, heading}, 1, TRUE);
  char line[96];
  std::snprintf(line, sizeof(line), "Drop100K: flip upright (on-ground returned %d)", upright ? 1 : 0);
  line[sizeof(line) - 1] = '\0';
  logLine(line);
  result = "vehicle upright";
  return true;
}

bool fixTyres(std::string& result) {
  if (!gVehToolsNative) { result = "tyres off: a native is missing"; return false; }
  const Entity veh = PED::GET_VEHICLE_PED_IS_USING(PLAYER::PLAYER_PED_ID(), FALSE);
  if (!veh.valid() || !ENTITY::DOES_ENTITY_EXIST(veh)) { result = "tyres off: not in a vehicle"; return false; }
  VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(veh, FALSE);
  int burst = 0;
  for (int i = 0; i < 4; ++i) {
    VEHICLE::SET_VEHICLE_TYRE_FIXED(veh, i);
    if (VEHICLE::IS_VEHICLE_TYRE_BURST(veh, i, FALSE)) ++burst;
  }
  char line[96];
  std::snprintf(line, sizeof(line), "Drop100K: tyres fixed (%d still burst)", burst);
  line[sizeof(line) - 1] = '\0';
  logLine(line);
  result = (burst == 0) ? "tyres fixed" : "tyres still burst";
  return burst == 0;
}

bool setVehicleDoors(bool open, std::string& result) {
  if (!gVehToolsNative) { result = "doors off: a native is missing"; return false; }
  const Entity veh = PED::GET_VEHICLE_PED_IS_USING(PLAYER::PLAYER_PED_ID(), FALSE);
  if (!veh.valid() || !ENTITY::DOES_ENTITY_EXIST(veh)) { result = "doors off: not in a vehicle"; return false; }
  const int n = VEHICLE::GET_NUMBER_OF_VEHICLE_DOORS(veh);
  const int count = (n > 0 && n < 16) ? n : 6;
  if (open) {
    for (int i = 0; i < count; ++i) VEHICLE::SET_VEHICLE_DOOR_OPEN(veh, i, FALSE, TRUE);
  } else {
    for (int i = 0; i < count; ++i) VEHICLE::SET_VEHICLE_DOOR_SHUT(veh, i, FALSE);
  }
  const BOOL door0Open = VEHICLE::IS_VEHICLE_DOOR_FULLY_OPEN(veh, 0);
  char line[96];
  std::snprintf(line, sizeof(line), "Drop100K: doors %s (%d doors, door0 fully-open=%d)",
                open ? "opened" : "shut", count, door0Open ? 1 : 0);
  line[sizeof(line) - 1] = '\0';
  logLine(line);
  result = open ? "doors open" : "doors shut";
  return true;
}

bool setVehicleEngine(bool on, std::string& result) {
  if (!gVehToolsNative) { result = "engine off: a native is missing"; return false; }
  const Entity veh = PED::GET_VEHICLE_PED_IS_USING(PLAYER::PLAYER_PED_ID(), FALSE);
  if (!veh.valid() || !ENTITY::DOES_ENTITY_EXIST(veh)) { result = "engine off: not in a vehicle"; return false; }
  VEHICLE::SET_VEHICLE_ENGINE_ON(veh, on ? TRUE : FALSE, TRUE, FALSE);
  logLine(on ? "Drop100K: engine on" : "Drop100K: engine off");
  result = on ? "engine on" : "engine off";
  return true;
}

// Unlimited stamina (forms proven live 2026-12-11: depletion 1->0, recharge 1->10, restored 1/1).
bool setUnlimitedStamina(bool on, std::string& result) {
  if (!gStaminaNative) { result = "stamina off: a native is missing"; return false; }
  const Entity ped = PLAYER::PLAYER_PED_ID();
  if (!ped.valid() || !ENTITY::DOES_ENTITY_EXIST(ped)) { result = "stamina off: player not found"; return false; }
  const float before = PED::_GET_PED_STAMINA(ped);
  if (on) {
    PED::_SET_STAMINA_DEPLETION_MULTIPLIER(ped, 0.0f);
    PED::_SET_STAMINA_RECHARGE_MULTIPLIER(ped, 10.0f);
    PED::_RESTORE_PED_STAMINA(ped, PED::_GET_PED_MAX_STAMINA(ped));
  } else {
    PED::_SET_STAMINA_DEPLETION_MULTIPLIER(ped, 1.0f);
    PED::_SET_STAMINA_RECHARGE_MULTIPLIER(ped, 1.0f);
  }
  const float after = PED::_GET_PED_STAMINA(ped);
  const float depl = PED::_GET_STAMINA_DEPLETION_MULTIPLIER(ped);
  const float rech = PED::_GET_STAMINA_RECHARGE_MULTIPLIER(ped);
  char line[128];
  std::snprintf(line, sizeof(line), "Drop100K: stamina %s (%.1f -> %.1f, depletion x%.0f recharge x%.0f)",
                on ? "on" : "off", static_cast<double>(before), static_cast<double>(after),
                static_cast<double>(depl), static_cast<double>(rech));
  line[sizeof(line) - 1] = '\0';
  logLine(line);
  result = on ? "unlimited stamina on" : "unlimited stamina off";
  return true;
}

// Per-frame re-apply for toggles the game's scripts reset (explosive ammo is this-frame by design).
void applyToggles(bool neverWanted, bool infAmmo, bool explosive, bool oneShot, bool vehGod, bool unlimitedStamina) {
  if (!neverWanted && !infAmmo && !explosive && !oneShot && !vehGod && !unlimitedStamina) return;
  const Entity ped = PLAYER::PLAYER_PED_ID();
  if (!ped.valid() || !ENTITY::DOES_ENTITY_EXIST(ped)) return;
  if (neverWanted && gWantedNative) {
    PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(ped, TRUE);
    PLAYER::SET_POLICE_IGNORE_PLAYER(ped, TRUE);
  }
  if (infAmmo && gWeaponNative) WEAPON::SET_PED_INFINITE_AMMO_CLIP(ped, TRUE);
  if (explosive && gWeaponNative) vh::invoke<void>(0xB97496400434A90Cull, ped, TRUE);
  if (oneShot && gWeaponNative) PED::_SET_PED_HEADSHOT_DAMAGE_MULTIPLIER(ped, 100000.0f);
  if (unlimitedStamina && gStaminaNative) {
    PED::_SET_STAMINA_DEPLETION_MULTIPLIER(ped, 0.0f);
    PED::_SET_STAMINA_RECHARGE_MULTIPLIER(ped, 10.0f);
  }
  if (vehGod && gVehToolsNative) {
    const Entity veh = PED::GET_VEHICLE_PED_IS_USING(ped, FALSE);
    if (veh.valid() && ENTITY::DOES_ENTITY_EXIST(veh)) ENTITY::SET_ENTITY_INVINCIBLE(veh, TRUE);
  }
}

bool clearWeather(std::string& result) {
  if (!gWeatherNative) { result = "weather off: a native is missing"; return false; }
  MISC::CLEAR_WEATHER_TYPE_PERSIST();
  logLine("Drop100K: weather cleared");
  result = "weather cleared";
  return true;
}

bool setFrozenTime(bool on, std::string& result) {
  if (!gClockNative) { result = "time off: a native is missing"; return false; }
  CLOCK::PAUSE_CLOCK(on ? TRUE : FALSE, FALSE);
  logLine(on ? "Drop100K: time frozen" : "Drop100K: time unfrozen");
  result = on ? "time frozen" : "time unfrozen";
  return true;
}

bool setVehicleLocked(bool on, std::string& result) {
  if (!gVehicleFxNative) { result = "doors off: a native is missing"; return false; }
  const Entity veh = PED::GET_VEHICLE_PED_IS_USING(PLAYER::PLAYER_PED_ID(), FALSE);
  if (!veh.valid() || !ENTITY::DOES_ENTITY_EXIST(veh)) { result = "doors off: not in a vehicle"; return false; }
  VEHICLE::SET_VEHICLE_DOORS_LOCKED(veh, on ? 2 : 1);
  logLine(on ? "Drop100K: doors locked" : "Drop100K: doors unlocked");
  result = on ? "doors locked" : "doors unlocked";
  return true;
}

bool setVehicleBoost(bool on, std::string& result) {
  if (!gVehicleFxNative) { result = "boost off: a native is missing"; return false; }
  const Entity veh = PED::GET_VEHICLE_PED_IS_USING(PLAYER::PLAYER_PED_ID(), FALSE);
  if (!veh.valid() || !ENTITY::DOES_ENTITY_EXIST(veh)) { result = "boost off: not in a vehicle"; return false; }
  VEHICLE::MODIFY_VEHICLE_TOP_SPEED(veh, on ? 1.5f : 1.0f);
  logLine(on ? "Drop100K: boost on" : "Drop100K: boost off");
  result = on ? "boost on" : "boost off";
  return true;
}

}  // namespace spawn
