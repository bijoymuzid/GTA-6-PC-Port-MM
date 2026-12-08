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
  check(wallet::formatMoney(100000) == "+$100,000", "formatMoney(100000) == +$100,000");
  check(wallet::formatMoney(49999) == "+$49,999", "formatMoney(49999) == +$49,999");
  check(wallet::formatMoney(0) == "+$0", "formatMoney(0) == +$0");
  // Task 1a: F8 fill maths and the over-limit test
  check(wallet::fillAmount(1263) == 13637, "fillAmount(1263) == 13637");
  check(wallet::fillAmount(14900) == 0 && wallet::fillAmount(101263) == 0,
        "fillAmount(14900) == 0 && fillAmount(101263) == 0");
  check(wallet::fillAmount(0) == 14900, "fillAmount(0) == 14900");
  check(wallet::fillAmount(-5) == 0, "fillAmount(-5) == 0");
  check(wallet::isOverLimit(101263) && wallet::isOverLimit(14901) && !wallet::isOverLimit(14900),
        "isOverLimit(101263) && isOverLimit(14901) && !isOverLimit(14900)");
  // Task 1b: F7 fix maths and the new decide
  check(wallet::fixAmount(101263) == 91263, "fixAmount(101263) == 91263");
  check(wallet::fixAmount(10000) == 0 && wallet::fixAmount(500) == 0,
        "fixAmount(10000) == 0 && fixAmount(500) == 0");
  check(wallet::decide(true, false, true, true) == wallet::Action::AddToBank
            && wallet::decide(false, true, true, true) == wallet::Action::FixBank,
        "decide(true,false,true,true) == AddToBank && decide(false,true,true,true) == FixBank");
  check(wallet::decide(true, true, true, true) == wallet::Action::FixBank, "decide(true,true,true,true) == FixBank");
  check(wallet::decide(true, false, false, true) == wallet::Action::None
            && wallet::decide(false, true, true, false) == wallet::Action::None,
        "decide(true,false,false,true) == None && decide(false,true,true,false) == None");
  return fails;
}
