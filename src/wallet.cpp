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

Action decide(bool keyEdge, bool enabled, bool inStory) {
  if (keyEdge && enabled && inStory) return Action::AddToBank;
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
#include <cstdio>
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
}  // namespace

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
