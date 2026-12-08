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
  return fails;
}
