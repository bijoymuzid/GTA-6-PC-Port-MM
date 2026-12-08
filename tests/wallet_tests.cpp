// Offline tests for the pure functions in wallet.h. No SDK, no game.
// Prints PASS/FAIL per case; the exit code is the number of failures.
#include <cstdio>

#include "wallet.h"

static int fails = 0;

static void check(bool ok, const char* name) {
  std::printf("%s %s\n", ok ? "PASS" : "FAIL", name);
  if (!ok) ++fails;
}

int main() {
  check(wallet::clampAdd(5000, 100000) == 100000, "clampAdd(5000, 100000) == 100000");
  check(wallet::clampAdd(999999999, 100000) == 0, "clampAdd(999999999, 100000) == 0");
  check(wallet::clampAdd(999950000, 100000) == 49999, "clampAdd(999950000, 100000) == 49999");
  check(wallet::clampAdd(0, 100000) == 100000, "clampAdd(0, 100000) == 100000");
  check(wallet::clampAdd(5000, 100000, 20000) == 15000, "clampAdd(5000, 100000, 20000) == 15000");
  check(wallet::decide(true, true, true) == wallet::Action::AddToBank, "decide(true, true, true) == AddToBank");
  check(wallet::decide(false, true, true) == wallet::Action::None, "decide(false, true, true) == None");
  check(wallet::decide(true, false, true) == wallet::Action::None, "decide(true, false, true) == None");
  check(wallet::decide(true, true, false) == wallet::Action::None, "decide(true, true, false) == None");
  check(wallet::formatMoney(100000) == "+$100,000", "formatMoney(100000) == +$100,000");
  check(wallet::formatMoney(49999) == "+$49,999", "formatMoney(49999) == +$49,999");
  check(wallet::formatMoney(0) == "+$0", "formatMoney(0) == +$0");
  return fails;
}
