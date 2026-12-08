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
// ---- Game access layer (filled in by Tasks 4 and 4b) ----------------------
#endif  // MONEY_MOD_GAME
