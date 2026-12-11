// Drop100K - money logic. The pure part (no SDK, no game memory) is testable offline
// through money_tests.exe; the game access layer lives in the MONEY_MOD_GAME block.
#include "wallet.h"

namespace wallet {

long long clampAdd(long long current, long long amount, long long cap) {
  if (amount <= 0 || current < 0) return 0;
  const long long room = cap - current;        // may be negative when already over the cap
  if (room <= 0) return 0;
  return amount < room ? amount : room;
}

long long fillAmount(long long checking, long long target, long long perPress) {
  if (checking < 0) return 0;
  if (checking >= target) return 0;
  const long long room = target - checking;
  return room < perPress ? room : perPress;
}

long long addAmount(long long checking, long long amount, long long target) {
  if (checking < 0 || amount <= 0) return 0;
  if (checking >= target) return 0;
  const long long room = target - checking;   // never let checking + amount pass the (under-cap) target
  return amount < room ? amount : room;
}

bool isOverLimit(long long checking, long long limit) {
  return checking > limit;
}

long long fixAmount(long long checking, long long target) {
  if (checking <= target) return 0;
  return clampAdd(0, checking - target, 1000000000000LL);   // guards absurd values only
}

Action decide(bool addEdge, bool fixEdge, bool enabled, bool inStory) {
  if (!enabled || !inStory) return Action::None;
  if (fixEdge) return Action::FixBank;   // fix wins if both keys go down in one frame
  if (addEdge) return Action::AddToBank;
  return Action::None;
}

std::string formatMoney(long long amount) {
  const bool negative = amount < 0;
  unsigned long long v = negative ? static_cast<unsigned long long>(-(amount + 1)) + 1ULL
                                  : static_cast<unsigned long long>(amount);
  std::string digits;
  do {
    digits.push_back(static_cast<char>('0' + (v % 10ULL)));
    v /= 10ULL;
  } while (v != 0ULL);
  std::string out = negative ? "-$" : "+$";
  // A comma goes before a digit when a non-zero multiple of 3 digits remain to its right
  // (separators are anchored from the right: 49999 -> 49,999).
  for (size_t pos = 0; pos < digits.size(); ++pos) {
    const size_t remaining = digits.size() - pos;   // digits to the right of this one, inclusive
    if (pos > 0 && remaining % 3 == 0) out.push_back(',');
    out.push_back(digits[remaining - 1]);
  }
  return out;
}

}  // namespace wallet

#ifdef MONEY_MOD_GAME
// ---- Game access layer: build check and signature checks (Task 4) ---------------------
// Every read of game memory is inside __try/__except; functions that use __try hold no C++ objects
// with destructors (plain ints and char arrays only), so nothing here can throw or unwind.
#include <windows.h>
#include <psapi.h>
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "main.h"   // ViceHook SDK (logLine)
#include "sigs.h"

namespace wallet::game {
namespace {
uint8_t* gBase = nullptr;          // mapped game image (found by PE timestamp in init)
bool     gEnabled = true;         // false once disable() ran; written from inside __except paths only via disable()
char     gReason[128] = {0};     // why the feature is disabled (plain array: safe inside __try functions)

// logLine takes a plain string; this formats first (never called from inside __try).
void logf(const char* fmt, ...) {
  char buf[256];
  va_list ap;
  va_start(ap, fmt);
  std::vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  buf[sizeof(buf) - 1] = '\0';
  logLine(buf);
}

// PE timestamp of a mapped image, or 0 when the headers are unreadable/invalid.
DWORD moduleTimestamp(uint8_t* base) {
  __try {
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
    return nt->FileHeader.TimeDateStamp;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return 0;
  }
}

bool verifySignatures() {
  for (size_t i = 0; i < kSigCount; ++i) {
    bool ok = false;
    __try {
      ok = std::memcmp(gBase + kSigs[i].rva, kSigs[i].bytes, 12) == 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
      ok = false;
    }
    if (!ok) {
      char why[128];
      std::snprintf(why, sizeof(why), "code mismatch at %s", kSigs[i].name);
      why[sizeof(why) - 1] = '\0';
      disable(why);
      return false;
    }
  }
  logLine("Drop100K: 11/11 signatures ok");
  return true;
}

// ---- Game functions (RVAs from the module base; every one is signature-checked by init) -------------
using balance_fn = int64_t (*)();                                      // 0x00B7C910 bank, 0x00B7C990 stash, 0x00B7C9E0 cash, 0x00B7CA30 total
using ready_fn   = uint32_t (*)(uint32_t id, uint64_t storage);        // 0x00129270
using currency_fn = void* (*)(uint32_t currency_hash);                 // 0x03338D40
using for_each_fn = void (*)(uint8_t* ped, void* definition, void* callback);  // 0x02EB7360
using lookup_fn   = uint8_t* (*)(uint8_t* items, uint16_t count, uint32_t type_hash, uint32_t variant);  // 0x02EB6CA0
using entity_fn   = uint8_t* (*)(uint32_t handle);                     // 0x050AB0D0 (handle is 32-bit)
using hud_fn      = void (*)(int64_t total, int64_t cash, int64_t stash, int64_t bank);  // 0x00B7CA60

// Callback object the game's inventory for-each calls (layout verbatim from the MIT source).
// The alignas(16) makes the compiler pad 0x68 -> 0x70 (C4324); the pad is written out so /W4 stays clean.
#pragma pack(push, 16)
struct alignas(16) game_callback { void* payload[10]; void* invoke; void* copy; void* destroy; void* pad_[1]; };
#pragma pack(pop)
static_assert(offsetof(game_callback, invoke) == 0x50 && offsetof(game_callback, destroy) == 0x60);
static_assert(sizeof(game_callback) == 0x70, "0x68 bytes of members, padded to 0x70 by the 16-byte alignment");

struct money_scan { lookup_fn lookup; uint32_t count; uint8_t* items[8]; };

constexpr uint32_t kItemTypeCash     = 0x7C407083u;   // inventory item type "currency_cash"
constexpr uint32_t kCurrencyBank     = 0x545AA73Au;   // BuckMe bank container (never the wallet, 0x96F2DE61)
constexpr uintptr_t kRvaPlayerInfo   = 0x0AB56E38u;   // global: uint8_t* info; ped handle at info+0x9C
constexpr uintptr_t kRvaEntityFromHandle = 0x050AB0D0u;
constexpr uintptr_t kRvaInventoryReady = 0x00129270u;
constexpr uintptr_t kRvaCurrencyDef    = 0x03338D40u;
constexpr uintptr_t kRvaForEach        = 0x02EB7360u;
constexpr uintptr_t kRvaItemLookup     = 0x02EB6CA0u;
constexpr uintptr_t kRvaCallbackCopy   = 0x008D04C0u;
constexpr uintptr_t kRvaCallbackDestroy = 0x00004380u;
constexpr uintptr_t kRvaBankGetter     = 0x00B7C910u;
constexpr uintptr_t kRvaStashGetter    = 0x00B7C990u;
constexpr uintptr_t kRvaCashGetter     = 0x00B7C9E0u;
constexpr uintptr_t kRvaTotalGetter    = 0x00B7CA30u;
constexpr uintptr_t kRvaHudWalletUpdated = 0x00B7CA60u;

// Called by the game for each element of the container; returns 1 to continue. Runs inside
// findBankItems' __try. element+0x08 = item list pointer, element+0x10 = item count.
int32_t collect_bank_item(void* payload, uint8_t* element, uint32_t variant) {
  auto* scan = *static_cast<money_scan**>(payload);
  uint8_t* list = *reinterpret_cast<uint8_t**>(element + 0x08);
  uint16_t count = *reinterpret_cast<uint16_t*>(element + 0x10);
  uint8_t* item = scan->lookup(list, count, kItemTypeCash, variant);
  if (item != nullptr && scan->count < 8) scan->items[scan->count++] = item;
  return 1;
}

// 0 ok, 1 no player, 2 not ready, 3 fault. One __try around the whole body, no C++ objects inside.
int findBankItems(money_scan& out) {
  __try {
    uint8_t* info = *reinterpret_cast<uint8_t**>(gBase + kRvaPlayerInfo);
    if (info == nullptr) return 1;
    const uint32_t handle = *reinterpret_cast<uint32_t*>(info + 0x9C);
    uint8_t* ped = reinterpret_cast<entity_fn>(gBase + kRvaEntityFromHandle)(handle);
    if (ped == nullptr) return 1;
    const uint32_t id = *reinterpret_cast<uint32_t*>(ped + 0x0C);
    const uint64_t storage = *reinterpret_cast<uint64_t*>(ped + 0x10);
    if (reinterpret_cast<ready_fn>(gBase + kRvaInventoryReady)(id, storage) == 0) return 2;
    void* def = reinterpret_cast<currency_fn>(gBase + kRvaCurrencyDef)(kCurrencyBank);
    if (def == nullptr) return 2;
    game_callback cb{};
    cb.payload[0] = &out;
    cb.invoke = reinterpret_cast<void*>(&collect_bank_item);
    cb.copy = gBase + kRvaCallbackCopy;
    cb.destroy = gBase + kRvaCallbackDestroy;
    reinterpret_cast<for_each_fn>(gBase + kRvaForEach)(ped, def, &cb);
    return 0;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return 3;
  }
}

// item+0x38 -> definition (+0x08 type hash), item+0x18 -> int64 quantity.
bool validateItem(uint8_t* item, int64_t& qty) {
  __try {
    uint8_t* def = *reinterpret_cast<uint8_t**>(item + 0x38);
    if (def == nullptr) return false;
    const uint32_t type = *reinterpret_cast<uint32_t*>(def + 0x08);
    if (type != kItemTypeCash) return false;
    qty = *reinterpret_cast<int64_t*>(item + 0x18);
    return qty >= 0 && qty <= 1000000000000LL;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

// Writes the quantity and reads it back; false when the value was not kept or the access faulted.
bool writeQty(uint8_t* item, int64_t value) {
  __try {
    *reinterpret_cast<int64_t*>(item + 0x18) = value;
    return *reinterpret_cast<int64_t*>(item + 0x18) == value;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

int64_t callGetter(uintptr_t rva) {
  __try {
    return reinterpret_cast<balance_fn>(gBase + rva)();
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return -1;
  }
}

// Re-reads the four getters and posts the game's "wallet updated" HUD message. A fault is logged only.
void postHudUpdated() {
  const int64_t bank = callGetter(kRvaBankGetter);
  const int64_t stash = callGetter(kRvaStashGetter);
  const int64_t cash = callGetter(kRvaCashGetter);
  const int64_t total = callGetter(kRvaTotalGetter);
  if (bank < 0 || stash < 0 || cash < 0 || total < 0) {
    logLine("Drop100K: HUD update skipped (a getter faulted)");
    return;
  }
  __try {
    reinterpret_cast<hud_fn>(gBase + kRvaHudWalletUpdated)(total, cash, stash, bank);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    logLine("Drop100K: HUD update faulted (balance is still correct)");
  }
}

int64_t gLastBefore = 0;   // for the per-press log line
int64_t gLastAfter = 0;
}  // namespace

long long bankBalance() {
  if (gBase == nullptr) return -1;
  return callGetter(kRvaBankGetter);
}

bool playerInfoValid() {
  if (gBase == nullptr) return false;
  __try {
    return *reinterpret_cast<uint8_t**>(gBase + kRvaPlayerInfo) != nullptr;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    return false;
  }
}

// The method itself (may use std::string, so it holds no __try; the guarded parts are the helpers above).
// Positive delta = add, negative delta = take. The caller does the limit maths (fillAmount / fixAmount);
// this only performs the write on the first stack (BuckMe checking) and confirms it through the getter.
static long long changeBankImpl(long long delta, std::string& reason) {
  if (!enabled()) { reason = std::string("disabled: ") + gReason; return 0; }
  const int64_t before = bankBalance();
  gLastBefore = before;
  gLastAfter = before;
  if (before < 0) { disable("bank getter faulted"); reason = gReason; return 0; }

  money_scan scan{};
  scan.lookup = reinterpret_cast<lookup_fn>(gBase + kRvaItemLookup);
  const int rc = findBankItems(scan);
  if (rc == 3) { disable("inventory walk faulted"); reason = gReason; return 0; }
  if (rc) { reason = rc == 1 ? "no player ped" : "inventory not ready"; return 0; }
  if (scan.count == 0) { reason = "no cash item in bank"; return 0; }

  uint8_t* item = scan.items[0];   // first stack = BuckMe; the second stack (savings) is never touched
  int64_t qty = 0;
  if (!validateItem(item, qty)) { reason = "bank item failed validation"; return 0; }   // no disable: next press retries

  const int64_t newQty = qty + delta;
  if (newQty < 0) { reason = "would go below zero"; return 0; }   // guard; the maths in Task 1b prevents this
  if (!writeQty(item, newQty)) { disable("write not kept"); reason = gReason; return 0; }
  postHudUpdated();

  const int64_t after = bankBalance();
  gLastAfter = after;
  const int64_t moved = after - before;
  if (delta < 0 && moved >= 0) { reason = "bank did not change"; return 0; }
  if (delta > 0 && moved <= 0) { reason = "bank did not change"; return 0; }
  return std::llabs(moved);
}

long long changeBank(long long delta, std::string& reason) {
  const long long moved = changeBankImpl(delta, reason);
  if (moved > 0) logf("Drop100K: %s%lld BuckMe (before %lld after %lld)", delta < 0 ? "-" : "+", moved, gLastBefore, gLastAfter);
  else           logf("Drop100K: nothing: %s", reason.c_str());
  return moved;
}

// Both bank stacks in one walk: items[0] = BuckMe checking, items[1] = Family Savings (0 when absent).
// The tier limit / frozen state tracks the TOTAL (checking+savings), proven 2026-12-11: filling checking
// alone to $99,900 with ~$14,880 savings took the total to $114,780 and ATM withdraws refused until a
// save reload rebuilt the banking script's cached state. Targets therefore apply to the total.
bool stacksQuantity(std::string& reason, int64_t& checking, int64_t& savings) {
  checking = 0;
  savings = 0;
  if (!enabled()) { reason = std::string("disabled: ") + gReason; return false; }

  money_scan scan{};
  scan.lookup = reinterpret_cast<lookup_fn>(gBase + kRvaItemLookup);
  const int rc = findBankItems(scan);
  if (rc == 3) { disable("inventory walk faulted"); reason = gReason; return false; }
  if (rc) { reason = rc == 1 ? "no player ped" : "inventory not ready"; return false; }
  if (scan.count == 0) { reason = "no cash item in bank"; return false; }

  if (!validateItem(scan.items[0], checking)) { reason = "bank item failed validation"; return false; }
  if (scan.count > 1 && !validateItem(scan.items[1], savings)) { reason = "bank item failed validation"; return false; }
  return true;
}

// Stack-0 quantity (BuckMe checking) - NOT the getter, which sums Family Savings too.
int64_t firstStackQuantity(std::string& reason) {
  int64_t checking = 0;
  int64_t savings = 0;
  if (!stacksQuantity(reason, checking, savings)) return -1;
  return checking;
}

// F8/menu fill: fill so checking+savings reaches target (Silver $90,000 total by default, Standard
// $14,900 total from the menu; see stacksQuantity). Returns what moved (0 = nothing; reason says why).
long long fillBank(std::string& reason, long long target) {
  if (!enabled()) { reason = std::string("disabled: ") + gReason; return 0; }
  if (target <= 0) target = kSafeTarget;
  int64_t checking = 0;
  int64_t savings = 0;
  if (!stacksQuantity(reason, checking, savings)) return 0;   // reason already set
  const int64_t total = checking + savings;
  if (total > target) { reason = "over the safe limit - press F7 to fix"; return 0; }
  const long long add = fillAmount(checking, target - savings);
  if (add == 0) { reason = "BuckMe is at its safe limit (" + formatMoney(target).substr(1) + " total)"; return 0; }
  return changeBank(+add, reason);
}

// Menu custom add: add the requested amount, clamped so checking+savings never passes target (see fillBank).
long long addCustomBank(long long amount, std::string& reason, long long target) {
  if (!enabled()) { reason = std::string("disabled: ") + gReason; return 0; }
  if (target <= 0) target = kSafeTarget;
  int64_t checking = 0;
  int64_t savings = 0;
  if (!stacksQuantity(reason, checking, savings)) return 0;   // reason already set
  const int64_t total = checking + savings;
  if (total > target) { reason = "over the safe limit - press F7 to fix"; return 0; }
  const long long add = addAmount(checking, amount, target - savings);
  if (add == 0) { reason = "BuckMe is at its safe limit (" + formatMoney(target).substr(1) + " total)"; return 0; }
  return changeBank(+add, reason);
}

// F7: lower checking to wallet::kFixTarget (unfreezes an over-limit account).
long long fixBank(std::string& reason) {
  if (!enabled()) { reason = std::string("disabled: ") + gReason; return 0; }
  const int64_t checking = firstStackQuantity(reason);
  if (checking < 0) return 0;   // reason already set
  const long long take = fixAmount(checking);
  if (take == 0) { reason = "BuckMe is already fine (" + std::to_string(checking) + ")"; return 0; }
  return changeBank(-take, reason);
}

void disable(const char* why) {
  gEnabled = false;
  std::snprintf(gReason, sizeof(gReason), "%s", why ? why : "unknown");
  gReason[sizeof(gReason) - 1] = '\0';
  logf("Drop100K: disabled: %s", gReason);
}

bool enabled() { return gEnabled; }

bool init() {
  HMODULE mods[2048];
  DWORD needed = 0;
  if (!EnumProcessModulesEx(GetCurrentProcess(), mods, sizeof(mods), &needed, LIST_MODULES_ALL)) {
    disable("EnumProcessModules failed");
    return false;
  }
  const DWORD count = needed / sizeof(HMODULE);
  const DWORD n = count < 2048 ? count : 2048;
  for (DWORD i = 0; i < n; ++i) {
    MODULEINFO mi{};
    if (!GetModuleInformation(GetCurrentProcess(), mods[i], &mi, sizeof(mi))) continue;
    auto* base = static_cast<uint8_t*>(mi.lpBaseOfDll);
    if (moduleTimestamp(base) == 0x6AF783D4u) {   // build 1.0.2.1 only
      gBase = base;
      break;
    }
  }
  if (gBase == nullptr) {
    disable("game module (build 6AF783D4) not found");
    return false;
  }
  return verifySignatures();
}
}  // namespace wallet::game
#endif  // MONEY_MOD_GAME
