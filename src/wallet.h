#pragma once
#include <cstdint>
#include <string>
namespace wallet {
  constexpr long long kBankCap = 999999999LL;
  constexpr long long kStandardSafeTarget = 14900LL;  // Standard ($15,000 cap, Ch.1) minus $100 margin (TOTAL bank: checking+savings)
  constexpr long long kSilverSafeTarget   = 90000LL;  // Silver ($100,000 cap, Ch.2) minus $10,000 headroom for pending payouts (TOTAL bank)
  constexpr long long kSafeTarget = kSilverSafeTarget;  // default fill target (Bijoy is Silver now; Standard row stays in the menu)
  constexpr long long kFixTarget  = 10000LL;   // where F7 leaves a frozen/over-limit account (below every tier cap, so it always cures)
  // F8: amount to ADD so that checking reaches target (0 when checking >= target).
  long long fillAmount(long long checking, long long target = kSafeTarget, long long perPress = 100000LL);
  // Custom add: amount that can be added without checking going over target (clamped to the room left).
  long long addAmount(long long checking, long long amount, long long target = kSafeTarget);
  // true when checking is over target: the account is (or is about to be) frozen.
  bool isOverLimit(long long checking, long long limit = kSafeTarget);
  // Returns the amount that can actually be added so current+amount <= cap (never negative).
  long long clampAdd(long long current, long long amount, long long cap = kBankCap);
  enum class Action { None, AddToBank, FixBank };
  // F7: amount to TAKE so that checking reaches target (0 when checking <= target).
  long long fixAmount(long long checking, long long target = kFixTarget);
  // addEdge = F8 went down this frame; fixEdge = F7 went down this frame; enabled = feature not
  // disabled; inStory = player info valid. Fix wins when both keys go down in one frame.
  Action decide(bool addEdge, bool fixEdge, bool enabled, bool inStory);
  // Formats "+$100,000" / "+$50,000" with thousands separators.
  std::string formatMoney(long long amount);
}

#ifdef MONEY_MOD_GAME
// Game access layer (ViceHook build only). Every call into the game is guarded; on any failure the
// feature disables itself for the session (see disable) and never crashes the game on purpose.
namespace wallet::game {
  bool init();                        // finds the game module by PE timestamp and checks all signatures
  bool enabled();                     // false once disable() was called
  void disable(const char* why);      // logs "Drop100K: disabled: <why>" and turns the feature off
  bool playerInfoValid();            // true in story mode with a player (player-info pointer non-null)
  long long bankBalance();           // game's bank getter, -1 when it faulted
  long long addBank(long long amount, std::string& reason);   // returns what was added (0 = nothing; see reason)
  long long fillBank(std::string& reason, long long target = kSafeTarget);   // F8/menu: fill checking to target; returns what moved (0 = nothing)
  long long addCustomBank(long long amount, std::string& reason, long long target = kSafeTarget);  // menu custom add, clamped so checking+savings stays under target; returns what moved (0 = nothing)
  long long fixBank(std::string& reason);    // F7: lower checking to wallet::kFixTarget; returns what moved (0 = nothing)
}
#endif  // MONEY_MOD_GAME
