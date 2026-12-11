Drop100K 2.1 - F8 menu mod for GTA VI (Xbox Series build 1.0.2.1) under larp-amd - made by Bijoy
=====================================================================================

WHAT IT DOES
  In story mode:
  - F8 menu -> BuckMe -> Fill to $90,000 total (Silver): fills BuckMe checking up to $90,000 total
    (Silver cap $100,000 minus $10,000 headroom; savings counts toward the total).
    Example: balance $1,263 -> adds $88,737 -> $90,000 total.
  - Fill to $14,900 (Standard) keeps the old Standard-safe fill ($15,000 cap minus $100).
  - Add custom amount...: Left/Right picks $1,000 / $5,000 / $10,000 / $25,000 / $50,000 /
    $75,000 / $85,000, Enter adds it - clamped so your total never passes $90,000 total, so the
    money stays usable and cannot freeze the account.
  - Press F7 once: lowers BuckMe checking to $10,000. Use it when the account is frozen
    (over its limit): it removes the excess and the account works again.
    Example: balance $101,263 -> F7 takes $91,263 -> $10,000. Notification: "-$91,263 BuckMe".
  - One press = one action. Holding the key does not repeat (edge-triggered).
  - No config file. The keys are fixed (F8 / F7).
  - The money is in the BANK (BuckMe), not pocket cash. It shows in the pause menu, the
    BuckMe app and at an ATM, and shops that charge BuckMe spend from it.

  THE MENU (2.1)
  F8 opens the menu: Items, Vehicles, BuckMe, Remove spawned vehicles. Up/Down move, Enter choose,
  Backspace back, Left/Right page or switch. F7 stays the instant fix. The header of every screen shows
  the author: Bijoy. The result screen (Done) shows OK / FAIL / WAIT before the result text.

  WHY $90,000 total / $14,900 AND NOT $100,000 ANY MORE
  BuckMe checking has an account limit that depends on story progress:
     Standard   $15,000     (Chapter 1)
     Silver    $100,000     (Chapter 2)
     Gold      $500,000     (Chapter 3)
     Black   $2,000,000     (Chapter 4)
  The limit only goes up through story missions. When the checking balance is OVER the
  limit the game freezes the account: no ATM, no BuckMe deposits or payments, no
  "pending" payouts. Drop100K 1.0 added $100,000 per press and froze accounts this way.
  Each fill target is its tier limit minus $100, and custom adds are clamped under
  $90,000 total, so the money stays spendable. Pick the row for your tier (Silver from
  Chapter 2). F7 is the cure for a save that is already frozen.
  (The real limit for your save is printed as "Account Limit" on the ATM Deposit screen.)
  Note: F7 is also larp's first-person key. Pressing F7 fixes the account AND toggles that
  larp setting; press F7 a second time (or use larp's F10 menu) to switch it back off.
  That second press says "Drop100K: BuckMe is already fine (10000)" - which is correct.

  NOTIFICATIONS
    +$13,637 BuckMe                              F8 filled the account
    -$91,263 BuckMe                              F7 lowered a frozen account
    Drop100K: over the safe limit - press F7 to fix   F8 on a frozen account (nothing added)
    Drop100K: BuckMe is at its safe limit ($90,000 total)   fill/custom at the Silver target (nothing added)
    Drop100K: BuckMe is at its safe limit ($14,900)   Standard fill at its target (nothing added)
    Drop100K: BuckMe is already fine ($X)             F7 on an account under $10,000

HOW TO INSTALL (the game folder is never modified)
  1. Double-click Drop100K-Setup.exe. It finds your larp folder by itself (the one with series-x.cmd
     and bin\larp.exe) and installs Drop100K.asi + ViceHook.dll into its mods\ folder. Close the game
     first. Uninstall: Windows Settings > Apps > Drop100K (or the uninstaller in %LOCALAPPDATA%\Drop100K).
  2. Manual copy still works:
        copy dist\Drop100K.asi "D:\New folder\New folder\mods\"
        copy SDK\bin\ViceHook.dll      "D:\New folder\New folder\mods\"
  larp loads every .dll/.asi in its mods\ folder at startup. ViceHook.dll is the script hook
  (0.3.2, MIT) that loads Drop100K.asi; Drop100K alone does nothing.

HOW TO RUN
  Exactly as before: double-click series-x.cmd. No launch-script changes are needed.
  Load a story save, press F8 (or F7 for a frozen account).

KILL SWITCH (mods off, nothing deleted)
  In a command prompt, before starting the game:
         set LARP_NO_MODS=1
         series-x.cmd
  larp then skips its mods folder entirely for that run.

HOW TO UNINSTALL
  With the installer: Windows Settings > Apps > Drop100K. Manually, delete these two files (the empty
   mods\ folder can stay; Drop100K.vehicles is your saved vehicle list - delete it too only to reset it):
         mods\Drop100K.asi
         mods\ViceHook.dll
  The bank balance already added is stored in your save, like any other money.

LOGS
  mods\ViceHook.log   (written by ViceHook)
    Drop100K <version>: game build 6AF783D4 found at <address> (enabled)
    Drop100K: 11/11 signatures ok
    Drop100K: +<n> BuckMe (before <b> after <a>)      one line per successful F8 (signed)
    Drop100K: -<n> BuckMe (before <b> after <a>)      one line per successful F7 (signed)
    Drop100K: nothing: <reason>                       a press that did nothing
    Drop100K: disabled: <reason>                      the feature turned itself off for this session
  Example (the frozen save this version was made for):
    Drop100K: -91263 BuckMe (before 101263 after 10000)
  If a "disabled:" line appears, F8 and F7 do nothing until the next game start. The mod
  checks that the game is exactly build 1.0.2.1 (PE timestamp 0x6AF783D4) and that all 11
  game functions it calls still look as expected; on any mismatch it stops rather than risk
  the game.
  Harmless: "Drop100K: nothing: no cash item in bank" means the inventory could not be
  walked at that moment (a menu or a loading transition had it). Nothing was changed; press
  again in free roam and it works.

SAFETY
  - The game folder ("Grand Theft Auto VI") is never created, modified, renamed or deleted.
  - No memory scanning. The money is changed through the game's own inventory code (first
    bank stack = BuckMe checking only; Family Savings is never touched), written, read back,
    and confirmed through the game's bank getter. Every write is a + or - on the existing
    balance, never a "set".
  - If the game is not the expected build, the mod disables itself and logs why.

BUILD (developers)
  "x64 Native Tools Command Prompt for VS 2022", from this folder:
     cmake -S . -B build -G "Visual Studio 17 2022" -A x64
     cmake --build build --config Release
     build\Release\money_tests.exe        (offline tests, no game needed)
