#pragma once
#include <cstdint>
#include <string>
namespace wallet {
  constexpr long long kBankCap = 999999999LL;
  // Returns the amount that can actually be added so current+amount <= cap (never negative).
  long long clampAdd(long long current, long long amount, long long cap = kBankCap);
  enum class Action { None, AddToBank };
  // keyEdge = F8 went down this frame; enabled = feature not disabled; inStory = player info valid.
  Action decide(bool keyEdge, bool enabled, bool inStory);
  // Formats "+$100,000" / "+$50,000" with thousands separators.
  std::string formatMoney(long long amount);
}
