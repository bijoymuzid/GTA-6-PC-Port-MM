Drop100K 1.0 - F8 hotkey mod for GTA VI (Xbox Series build 1.0.2.1) under larp-amd
=====================================================================================

WHAT IT DOES
  In story mode, press F8 once: +$100,000 is added to the character's BuckMe bank account
  (the game's bank money). A small notification shows "+$100,000 BuckMe".
  - One press = one add. Holding F8 does not repeat (edge-triggered).
  - The balance never goes above $999,999,999 (the game's cap). At the cap nothing is added.
  - Nothing else: no menu, no overlay, no config file. The key is fixed to F8.
  - The money goes to the BANK, not to pocket cash: the game caps pocket cash at $20,000 and
    shop purchases silently fail above that. BuckMe accepts the money and the balance shows in
    the pause menu and at an ATM.
  - Story mode only. In menus or online the mod stays idle.

HOW TO INSTALL (copy only - the game folder is never modified)
  1. Create the folder  mods\  inside larp's folder (next to series-x.cmd):
         mkdir "D:\New folder\New folder\mods"
  2. Copy exactly two files into it:
         copy build\Release\Drop100K.asi "D:\New folder\New folder\mods\"
         copy SDK\bin\ViceHook.dll      "D:\New folder\New folder\mods\"
  larp loads every .dll/.asi in its mods\ folder at startup. ViceHook.dll is the script hook
  (0x3.2, MIT) that loads Drop100K.asi; Drop100K alone does nothing.

HOW TO RUN
  Exactly as before: double-click series-x.cmd. No launch-script changes are needed.
  Load a story save, press F8.

KILL SWITCH (mods off, nothing deleted)
  In a command prompt, before starting the game:
         set LARP_NO_MODS=1
         series-x.cmd
  larp then skips its mods folder entirely for that run.

HOW TO UNINSTALL
  Delete these two files (the empty mods\ folder can stay or go):
         mods\Drop100K.asi
         mods\ViceHook.dll
  The bank balance already added is stored in your save, like any other money.

LOGS
  mods\ViceHook.log   (written by ViceHook)
    Drop100K <version>: game build 6AF783D4 found at <address> (enabled)
    Drop100K: 11/11 signatures ok
    Drop100K: +100000 BuckMe (before <b> after <a>)      one line per successful press
    Drop100K: nothing: <reason>                          a press that added nothing
    Drop100K: disabled: <reason>                         the feature turned itself off for this session
  If a "disabled:" line appears, F8 does nothing until the next game start. The mod checks that
  the game is exactly build 1.0.2.1 (PE timestamp 0x6AF783D4) and that all 11 game functions it
  calls still look as expected; on any mismatch it stops rather than risk the game.

SAFETY
  - The game folder ("Grand Theft Auto VI") is never created, modified, renamed or deleted.
  - No memory scanning. The money is added through the game's own inventory code (first bank
    stack only), written, read back, and confirmed through the game's bank getter.
  - If the game is not the expected build, the mod disables itself and logs why.

BUILD (developers)
  "x64 Native Tools Command Prompt for VS 2022", from this folder:
     cmake -S . -B build -G "Visual Studio 17 2022" -A x64
     cmake --build build --config Release
     build\Release\money_tests.exe        (offline tests, no game needed)
