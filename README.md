# 💸 Drop100K — GTA VI PC Port Money Mod

made by **Bijoy**

### **2.1:** press **F8** → a menu with **Items**, **Vehicles** (spawn any car or bike, auto-added when you sit in it), **BuckMe** and **Extras** (heal, repair/clean your car, set morning/noon/midnight, god mode, clear wanted, and more). **F7** → unfreezes an over-limit account. No game files touched.

> **Items are not given yet** (cause found, fix pending — see [Drop100K 2.0 — development status](#-drop100k-20--development-status-2026-12-09)). Vehicles and money work in game.

> ## ✅ Works ONLY with this exact setup
>
> | | |
> |---|---|
> | **Game build** | **GTA VI — Xbox Series build 1.0.2.1** (`game_scarlett_master.exe`, PE timestamp `0x6AF783D4`). **No other build.** |
> | **Launcher / port** | **larp-amd 4.6.1** (iceboerg00/larp-amd, tag `amd-4.6.1`) — the AMD fork of larp. You start the game with **`series-x.cmd`**. |
> | **Script hook** | **ViceHook 0.3.2** — included in the download (`dist\\ViceHook.dll`). |
> | **Mode** | **Story mode only.** |
>
> **Not supported:** the Xbox One / PS5 / standard (non-AMD) builds of the game, any other game version
> (1.0.0.x, 1.0.2.0, future patches), other launchers (Rockstar Launcher, Epic, Steam) and GTA Online.
> On a different build the mod **disables itself** and logs `disabled: game module (build 6AF783D4) not found` — it
> will not crash the game, it just does nothing. Other layers (VIctory, foxhound, darner) are **unverified** — see
> [Other layers](#-other-layers).

[![Game: GTA VI](https://img.shields.io/badge/Game-GTA_VI-1.0.2.1-orange?logo=rockstar games&logoColor=white)](#-exactly-what-you-need)
[![Port: larp-amd](https://img.shields.io/badge/Port-larp--amd_4.6.1-blue)](#-exactly-what-you-need)
[![Script hook](https://img.shields.io/badge/Script%20hook-ViceHook_0.3.2-green)](#-exactly-what-you-need)
[![Mod](https://img.shields.io/badge/Mod-Drop100K_2.1-purple)](#-drop100k-21--development-status-2026-12-09)
[![Build](https://img.shields.io/badge/Build-MSVC_19.44_x64%20%7C%20CMake%203.31-9cf)](#-for-developers)
[![Status](https://img.shields.io/badge/In--game%20test-Tier1%20Extras%20PASS-green)](#-drop100k-21--development-status-2026-12-10)

```
   ▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄
   █  IN STORY MODE, PRESS  F8 = MENU (ITEMS, CARS, BUCKME, EXTRAS)  █
   █                  F7 = FIX A FROZEN ACCOUNT
   ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀
```

---

## 🆕 Drop100K 2.1 — development status (2026-12-10)

> **In development.** The redesigned menu, vehicles, money and the Extras heal/repair/clean/time rows work
> in game (log-verified, see the table). The **item give is not working yet** (cause found, fix pending —
> see below). Extras Tier-2 rows (god mode, wanted, weather, freeze, lock, boost, Set morning) are built
> but their in-game effect is not yet judged. The old **Remove spawned vehicles** option was deleted
> entirely (both game delete commands faulted/crashed the game — see [STATUS-2026-12-10](docs/STATUS-2026-12-10.md)).
> Everything on this page below this section still describes **1.1**.

### What 2.0 adds

| Feature | State | In-game evidence (`mods\ViceHook.log`) |
|---|---|---|
| **F8 opens a menu** (Up/Down, Enter, Backspace, Left/Right to page) instead of filling BuckMe directly. F7 stays the instant fix. | ✅ works | user-confirmed on every screen |
| **Items** screen: 62-row catalogue (Weapons 12, Ammo 10, Commodities 2, Consumables 38), quantities 1/5/10/25 | ⛔ built, **give adds nothing** | `give 1447376B x1: before 0 after 0 (status 5)` |
| **Vehicles** screen: 10 shipped cars/bikes (6 cars, 4 motorcycles) with real 64-bit model keys | ✅ works | `spawn Blista (1985) -> spawned 1`, `spawn Buffalo -> spawned 2` |
| **Auto-add**: sit in any vehicle and it joins the list once, named from a 327-row model table | ✅ works | `vehicle added: zorrusso 0xE2DB…`, `raiden`, `ganado`, `animus`, … |
| **Persistence**: added vehicles are saved to `mods\Drop100K.vehicles` (one key per line) and reloaded on start / hot reload | ✅ built, installed | `vehicles loaded: N saved row(s)` after Insert |
| **Spawn** 6 m in front of the player, at most 10 alive per session, 11th refused (`10 spawned - remove some first`) — restart the game to clear them (Remove option deleted, see below) | ✅ works | `spawn raiden -> spawned 3` |
| **Remove spawned vehicles** | ⛔ **removed 2026-12-10** — both delete natives faulted in-game (`native …: faulted (0xC0000005)`), so the option was deleted entirely; no delete call remains | crash logs x3, see docs/STATUS-2026-12-10.md |
| **Extras (Tier 1)**: Heal me, Repair my vehicle, Clean my vehicle, Set noon/midnight | ✅ works | `heal 75 -> 130 (max 130)`, `vehicle repaired`, `vehicle cleaned`, `time set to 23:00` / `12:00` |
| **Extras (Tier 2, experimental)**: God mode on/off, Clear wanted, Clear weather, Freeze time, Lock/Boost vehicle, Set morning, Unlimited stamina | 🔧 built, effect judging pending | notifications + log lines; judge by in-game observation before trusting |
| **BuckMe** menu entries: `Fill to $90,000 (Silver)`, `Fill to $14,900 (Standard)`, `Add custom amount...` ($1,000-$85,000 presets, clamped so checking+savings stays under the $90,000 Silver total), `Fix a frozen account` (to $10,000) | ✅ built | `+$N BuckMe` |
| **Wanted** screen: `Clear wanted level` (readback logged), `Never wanted` toggle, `Set wanted level...` (0-6 stars) | 🔧 built, judging in game | `wanted 2 -> 0 (score 400 -> 0)` |
| **Weapons** screen: `Infinite ammo`, `Explosive bullets`, `One-shot headshots` toggles | 🔧 built, judging in game | toggle notifications + log lines |
| **Vehicle** screen: `Indestructible`, `Engine power` (x1-x50 via Left/Right), `Flip vehicle upright`, `Fix tyres`, `Open/Close all doors`, `Engine on/off` | 🔧 built, judging in game | readback log lines (tyres/doors) |
| **Designed menu ("Vice paper")**: navy panel, sunrise bar, Bijoy header on every screen, OK / FAIL / WAIT status on the result screen | ✅ built | screenshots in docs\screens\ |
| **Installer EXE** (dist\Drop100K-Setup.exe): finds larp by itself, refuses while the game runs, uninstaller in Settings > Apps | ✅ built | Windows Settings > Apps > Drop100K |
| Safety: every feature turns itself off with a `Drop100K: … off: <reason>` line instead of crashing; a give task that does not finish keeps its pin (never released early — that crashed the game) | ✅ | — |

Uninstall is now: delete `Drop100K.asi`, `ViceHook.dll` **and `Drop100K.vehicles`** from `mods\`.

### How the spawning works (no game files touched)

Vehicles and items are created by the game's **own script natives** (`VI_CREATE_VEHICLE_ASYNC`,
`VI_GIVE_ITEM_TO_PED_ASYNC`) called from the plugin's script thread. Two things are needed to call them from a
plugin, and both were reverse-engineered from the ViceHook author's spawnlab plugin and the game's code:

1. **The running script program and its task-type token.** Natives that return a task object need the type token of
   the *program* that calls them. The plugin finds the game's TLS block (slot 14 of the `gs:[0x58]` array under
   larp), reads the heap context at block `+0x1478`, calls the game's own `vtable[4]` to get the program, and
   scans the program's type table (`+0x148`, 24-byte ranges) for the record whose `+0x10` hash equals the task
   type (`0xB160382E3F59FF92` for vehicles). Token numbers are per program, so this is cached per program.
2. **Pinning the task.** The task comes back as a *weak* handle; the garbage collector can move or free it while we
   poll its status. The game's pin helper (`+0x381A110`) turns it into a strong handle, the plugin polls the status
   byte (task `+0x12`; 5 = done, ≥ 6 = refused) through the strong-handle table (context `+0x1610`, stride at
   `+0x161C`), then unpins (`+0x205D410`) **only after status ≥ 5**.

Every raw read is inside `__try/__except`; a fault disables that one feature for the session and logs why.

### Why the item give is not working yet (verified 2026-12-09)

The give call is laid out exactly like Kerosene's working weapon give (10 cells: `0, 0, item, count|-1<<32,
reason<<32, landing, 0, token`). The game runs it to completion (status 5) but adds nothing because:

- `VI_GIVE_ITEM_TO_PED_ASYNC` looks the hash at block `+0x10` up in the game's **weapon-definition catalog**
  (168 entries; lookup at RVA `0x81790`) and `+0x14` in the **weapon-mod catalog** (825 entries).
- Our 62 catalogue rows are **inventory item ids** (`weaponkit_*`, `commodity_*`, `ammo_*`) from the save-file
  table — real items (17 are in the public runtime dump's `inventory_items`, 29 in `shop_items`), but not weapon
  definitions, so the request builder returns "nothing to give".

**Next steps** (details in `docs/ITEMS.md` and `HANDOVER.md`):

1. **Weapons** — replace the 12 `weaponkit_*` ids with their weapon-*definition* hashes (same native).
2. **Ammo and consumables** — these are plain inventory items and need the native the game's own scripts use for
   them; ViceHook's tracer is armed to capture it from a shop purchase or a pickup.
3. Fallback: create the item in the world (`VI_CREATE_WORLD_ITEM_ASYNC`) and let the player pick it up.

Then the remaining in-game tests from `PLAN.md` (every item row, all vehicles + Series S, CNF, display modes) and
the 2.0 docs. Builds: `build.cmd` → `BUILD_EXIT=0`, 0 warnings, `money_tests.exe` **33 PASS**.

---

## 🎮 Exactly what you need

| | |
|---|---|
| **Game** | **Grand Theft Auto VI** — Xbox **Series** build **1.0.2.1** (`game_scarlett_master.exe`, PE timestamp `0x6AF783D4` / `1794606036`) |
| **PC port / layer** | **larp-amd 4.6.1** (iceboerg00/larp-amd, tag `amd-4.6.1`) — the AMD fork of larp (listed as **CNF**) |
| **Script hook** | **ViceHook 0.3.2** (MIT, Ethan Aldrich) — finds the game by its debug record `game_scarlett_master.pdb` |
| **This mod** | **Drop100K 1.1** — a ViceHook plugin (`.asi`), built from source with C++20 / MSVC x64 |
| **PC** | Windows 10/11 x64, any GPU larp-amd runs on (tested hardware: Ryzen 5 7500F + RX 6800) |
| **Where it runs** | **Story mode only.** Nothing here touches online. |

> **Using a different layer (VIctory, foxhound, darner)?** The mod itself is layer-independent — ViceHook
> finds the game wherever it runs. Only the install folder changes: see [Other layers](#-other-layers).

---

## ⚡ How to install — step by step

### What you need before you start

| # | Requirement | How to check |
|---|---|---|
| 1 | **GTA VI — Xbox Series build 1.0.2.1** running through **larp-amd 4.6.1**, started with **`series-x.cmd`**. The mod checks the build and refuses to run on anything else (safely). | `Game\\game_scarlett_master.exe` in your game folder; `bin\\larp.exe` in the larp folder. |
| 2 | Your **larp folder** — the one that contains **`series-x.cmd`** and `bin\\larp.exe` (e.g. `D:\New folder\New folder`). | Open it; `series-x.cmd` is right there. |
| 3 | **The game CLOSED.** The mod file is locked while the game runs and the copy fails. | Close GTA VI completely. |
| 4 | Nothing else. No Python, no Visual Studio — the download contains everything. | — |

### Step 1 — Download

1. Go to **https://github.com/bijoymuzid/GTA-6-PC-Port-MM**.
2. Click the green **`<> Code`** button (top right of the file list) → **Download ZIP**.
   (Direct link: <https://github.com/bijoymuzid/GTA-6-PC-Port-MM/archive/refs/heads/main.zip>)

### Step 2 — Extract

1. Find `GTA-6-PC-Port-MM-main.zip` (usually in **Downloads**), **right-click → Extract All… → Extract**.
2. Open the extracted folder `GTA-6-PC-Port-MM-main`. Tip: move it to the Desktop — it makes the installer's auto-detect work.

```
GTA-6-PC-Port-MM-main\\
├── INSTALL.cmd      ← double-click this
├── UNINSTALL.cmd    ← removes the mod later
├── README.md
└── dist\\
    ├── Drop100K.asi     ← the mod
    └── ViceHook.dll     ← the script hook it needs
```

### Step 3 — Run the installer

1. **Double-click `INSTALL.cmd`.** If Windows shows *"Windows protected your PC"*, click **More info → Run anyway**
   (it is an unsigned `.cmd` script — you can open it in Notepad first to read it).
2. Either it finds your larp folder:

   ```
   Found a larp folder:  D:\New folder\New folder
   Install there?  [Y = yes / N = pick another]
   >
   ```

   → type **Y**, press Enter.

   Or it does not, and asks:

   ```
   Paste your larp folder below - the folder that contains series-x.cmd
   larp folder >
   ```

   → type the full path of the folder with `series-x.cmd` (e.g. `D:\New folder\New folder`), press Enter.
   (To get the path: open the folder in File Explorer, click the address bar, copy with `Ctrl+C`, then right-click in the
   installer window to paste.)

3. It copies exactly **two files** into `<larp folder>\\mods\\`:

   ```
   Installing to:  D:\New folder\New folder\mods\\
   [OK] Drop100K.asi
   [OK] ViceHook.dll
   ```

   If it says **"copy failed - is the game running?"** → close the game and run `INSTALL.cmd` again.

### Step 4 — Play

1. Start the game exactly as always: double-click **`series-x.cmd`**. Nothing about launching changes.
2. Load a **story save** (story mode only — the mod does nothing online) and wait until you can walk around.
3. Press **F8** to fill BuckMe to $14,900, or **F7** to fix a frozen account (details in [How to use](#%EF%B8%8F-how-to-use)).

### Step 5 — Check it (optional)

Open **`mods\\ViceHook.log`** in your larp folder. Near the top:

```
Drop100K: 11/11 signatures ok
Drop100K 1.1: game build 6AF783D4 found at 00007FF8xxxxxxxx (enabled)
```

After one F8 press, a line appears at the bottom: `Drop100K: +13637 BuckMe (before 1263 after 14900)` — working.

### If something goes wrong

| You see | Meaning | Fix |
|---|---|---|
| `disabled: game module (build 6AF783D4) not found` / `code mismatch at …` | Wrong game build. | The mod is for **1.0.2.1 only**; it refuses to run rather than risk the game. |
| `Mod Drop100K did not load (Windows error 126)` in `logs\\play.log` | **Normal** (see line 5 below). | Ignore it, as long as `Mod ViceHook loaded` follows. |
| `nothing: no cash item in bank` | A menu or loading screen had the inventory busy. Harmless. | Wait 5 s in free roam and press again. |
| Nothing happens on F8 | Game window not focused, or the files were not copied. | Click on the game once; check `mods\\` has both files; check `ViceHook.log`. |
| `copy failed - is the game running?` | The `.asi` is locked. | Close the game, run `INSTALL.cmd` again. |

### Turning it off / removing it

- **Temporary (kill switch):** in a command prompt run `set LARP_NO_MODS=1`, then `series-x.cmd` from that same window. larp skips the whole `mods\\` folder for that run; nothing is deleted.
- **Permanent:** double-click **`UNINSTALL.cmd`**, or delete `mods\\Drop100K.asi` and `mods\\ViceHook.dll`. Money already added stays in your save.

---

## ⚠️ VERY IMPORTANT — read these 5 lines

| # | ⚠️ |
|---|---|
| 1 | **Only build 1.0.2.1 works.** The mod checks the game's PE timestamp (`6AF783D4`) and **all 11** game functions' bytes before doing anything. On any other game build it **disables itself** and logs why — it will *not* try and *won't* crash. |
| 2 | **The game folder is NEVER modified.** No file is created, renamed or deleted in `Grand Theft Auto VI\`. Install = 2 files copied into larp's `mods\` folder. Uninstall = delete them. |
| 3 | **Money goes to the BANK (BuckMe), not pocket cash.** The game hard-caps pocket cash at **$20,000** — shop purchases silently fail above it. BuckMe shows the balance in the pause menu / ATM / app. The mod **never** touches pocket cash. |
| 4 | **Kill switch:** in a command prompt, run `set LARP_NO_MODS=1` and then `series-x.cmd`. larp then skips its whole `mods\` folder for that run — no files deleted. |
| 5 | **Expect one harmless warning in `logs\play.log`:** `Mod Drop100K did not load (Windows error 126)`. That is **larp's** own loader trying `Drop100K.asi` *before* `ViceHook.dll` (alphabetical order). It is normal — ViceHook loads `Drop100K.asi` itself one moment later. The line `Mod ViceHook loaded` right after is what matters. |

---

## 🕹️ How to use

| Key | Action |
|---|---|
| **F8 → BuckMe** | **Fill BuckMe checking.** Silver row fills the **total** (checking+savings) to **$90,000** (under the $100,000 Silver cap, with headroom for pending payouts); Standard row fills the total to **$14,900**; custom row adds your chosen preset amount, clamped the same way. Notification `+$N BuckMe`. At the target it refuses and says so. If an ATM withdraw ever refuses after an add/fix, reload the save once — the banking script caches a frozen state that direct balance writes don't clear (proven 2026-12-11). |
| **F7** | **Fix a frozen account.** Lowers BuckMe checking to **$10,000**; notification `-$N BuckMe`. On an account under $10,000 it says `BuckMe is already fine ($X)`. |

- **One press = one action.** Holding F8 or F7 does *not* repeat (edge-triggered).
- **Safe target, not a cap:** the balance never goes above the chosen row's target ($90,000 total Silver / $14,900 Standard), which stays **under that tier's limit**, so the money stays spendable. F7 fix still lowers any frozen account to $10,000 (under every tier). At the target nothing is added and you're told.
- **Story mode only.** In menus or online the mod stays idle that frame.

**Why $90,000 total / $14,900?** BuckMe checking has a per-tier **account limit** that rises only with story progress:
**Standard $15,000** (Chapter 1) → **Silver $100,000** (Chapter 2) → **Gold $500,000** (Chapter 3) → **Black $2,000,000** (Chapter 4).
When the balance is over that limit the game **freezes** the account: no ATM, no BuckMe deposits or payments, and story payouts are held as *pending*. Drop100K 1.0's +$100,000 did exactly that. Each fill target is its tier's limit minus $100, and the custom add is clamped to the Silver total, so no BuckMe action here can push you over your tier limit and freeze the account; F7 is the cure for a save that is already frozen. Pick the row for your tier (Silver once you reach Chapter 2). Your real limit is printed as **Account Limit** on the ATM Deposit screen.

- **Key conflicts?** F8: none. larp uses F6 / **F7** / F9 / F10 / Alt+Enter — so pressing F7 also toggles larp's first-person setting (press F7 again, or use larp's F10 menu, to switch it back); that second press shows `BuckMe is already fine (10000)`, which is correct. ViceHook uses ` (console) and Insert (hot reload); ViceMenu uses F4.
- **Purchases still work** after an add, and the balance **survives save → quit → reload** (it's normal bank money).

---

## ✅ How you know it's working

After pressing F8 once, open **`mods\ViceHook.log`** (in your larp folder). You should see:

```
Drop100K 1.1: game build 6AF783D4 found at 00007FF9xxxxxxxx (enabled)
Drop100K: 11/11 signatures ok
Drop100K: +13637 BuckMe (before 1263 after 14900)
```

On a frozen account, F7 writes the second kind of line:

```
Drop100K: -91263 BuckMe (before 101263 after 10000)
```

| Line | Meaning |
|---|---|
| `11/11 signatures ok` | ✅ Game build confirmed, all hooked functions match. |
| `+N BuckMe (before X after Y)` | ✅ A fill/add worked. Y − X = N, exactly, and Y ≤ 90000 (Silver) or ≤ 14900 (Standard). |
| `-N BuckMe (before X after Y)` | ✅ An F7 worked. X − Y = N, exactly, and Y = 10000. |
| `nothing: <reason>` | ⚠️ Press did nothing (safe limit reached, inventory not ready, no player…). The reason is in the line. |
| `disabled: <reason>` | 🛑 The feature turned itself off for this session (wrong game build / code mismatch). F8 does nothing until restart. **The game keeps running fine.** |

In `logs\play.log`: `Mod ViceHook loaded` ✅ (and the harmless `Drop100K … error 126` line explained above).

---

## 🧠 How it works (under the hood)

Money in this build is an **inventory item** (`0x7C407083`, "currency_cash") in a per-currency container on the
player's ped. `item+0x18` is the `int64` balance; `item+0x38` → definition → `+0x08` type hash.

```
F8 pressed (edge)
   └─► decide(addEdge, fixEdge, enabled, inStory)            ── pure logic, unit-tested
        └─► wallet::game::fillBank()
              ├─ stack-0 quantity (BuckMe checking only)  →  checking
              ├─ isOverLimit(checking)?  →  "press F7 to fix", nothing written
              ├─ fillAmount(checking) = min(100000, 14900 − checking)  →  never above 14,900
              ├─ player ped  → inventory ready → BuckMe container (0x545AA73A)
              ├─ inventory for-each → find the cash item  → items[0]  (BuckMe stack)
              ├─ validate: definition type == 0x7C407083, 0 ≤ qty ≤ 1e12
              ├─ WRITE item+0x18 = qty + delta   → read back   (never "set", only ± delta)
              ├─ HUD "wallet updated" (0x00B7CA60) so the counter refreshes
              └─ bank getter again  →  after;  return |after − before|  (sign must match delta)
```

Every step is wrapped: `__try/__except` on **every** game call, signature check on **every** function before
it is ever called, build check at startup, item type verified before the write, the write read back, the
bank getter re-read. Any failure → the feature disables itself for the session and logs the reason.
**Worst case: F8 and F7 do nothing.** No memory scanning, no `SET_PED_MONEY`, no cash pickups (proven not to work on
this build), and the wallet/pocket-cash bucket is never written.

Method verified against the MIT-licensed [KillianG/gta6-mod-sdk](https://github.com/KillianG/gta6-mod-sdk)
(`src/game/wallet.cpp`) and tested in game by the ACDevkit/Kerosene project on this exact build.

---

## 🗂️ Repository layout

```
GTA-6-PC-Port-MM/
├── INSTALL.cmd            ← double-click installer (asks for your larp folder)
├── UNINSTALL.cmd          ← removes the two files again
├── dist/                  ← the ready-made files the installer copies
│   ├── Drop100K.asi           (22 KB  – the mod, 1.1, built with MSVC 19.44 x64)
│   └── ViceHook.dll           (886 KB – ViceHook 0.3.2, the script hook it needs)
├── money-mod/             ← full source
│   ├── CMakeLists.txt
│   ├── src/  main.cpp · wallet.h · wallet.cpp · sigs.h
│   ├── tests/ wallet_tests.cpp   (18 offline tests, no game needed)
│   ├── SDK/ ViceHook 0.3.2 SDK (headers, import lib, MIT)
│   └── README.txt         (plain-text manual)
└── README.md
```

---

## 🔧 Other layers (VIctory / foxhound / darner)

The `.asi` is layer-independent. Copy `dist\Drop100K.asi` + `dist\ViceHook.dll` into the mods folder your
layer loads (ViceHook's README lists them: VIctory `%LOCALAPPDATA%\victory\mods`, darner `%DARNER_HOME%\mods`,
larp: `<larp folder>\mods`). **Only larp-amd 4.6.1 + build 1.0.2.1 has been verified for this release.**

---

## 🧪 Test status — read this

| Check | Result |
|---|---|
| Offline unit tests (`money_tests.exe`) | ✅ **18 / 18 PASS**, exit 0 |
| Build (`cmake --build --config Release`, `/W4`) | ✅ exit 0, **0 warnings** |
| `Drop100K.asi` imports `ViceHook.dll`, exports nothing | ✅ (`dumpbin`) |
| Game build on the test PC matches (`6AF783D4`) | ✅ (`dumpbin /headers game_scarlett_master.exe`) |
| Installed into larp `mods\`, hashes match build | ✅ |
| **In-game: F7 unfreezes the account, F8 fills to $14,900, purchases work** | ⏳ **PENDING** — needs the game started & a story save loaded |

The in-game test is the last open item. Everything up to the game's door is proven; the money method itself was
tested in game on this exact build by the Kerosene project (see above). If your `ViceHook.log` shows the lines from
["How you know it's working"](#-how-you-know-its-working), it works on your PC.

---

## 🛠️ For developers

Requirements: **Visual Studio 2022** (MSVC 19.44, "Desktop development with C++"), **CMake 3.21+**, Git.
Open the **"x64 Native Tools Command Prompt for VS 2022"**:

```bat
cd money-mod
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
build\Release\money_tests.exe
copy build\Release\Drop100K.asi "<your larp folder>\mods\"
```

Then in game press **Insert** (ViceHook hot reload) — no restart needed.

| File | What |
|---|---|
| `src/wallet.h` / `wallet.cpp` | Pure logic (`fillAmount`, `fixAmount`, `isOverLimit`, `decide`, `clampAdd`, `formatMoney`) + the guarded game layer |
| `src/sigs.h` | The 11 byte signatures (12 bytes each), copied verbatim from the MIT source |
| `src/main.cpp` | ViceHook entry: `scriptRegister`, F8 / F7 via `keyboardHandlerRegister`, script loop |
| `tests/wallet_tests.cpp` | 18 offline checks of the pure logic |

### Licences & credits

- **Drop100K** — released under the MIT License (see `LICENSE`).
- **ViceHook 0.3.2** — MIT, © 2026 Ethan Aldrich ([0x000NULL/vicehook](https://github.com/0x000NULL/vicehook)), bundles the
  GTA VI NativeDB (CC BY 4.0, ScriptHook VI) and MinHook (BSD-2). See `money-mod/SDK/NOTICE.md`.
- **larp-amd** — GPL-3.0, iceboerg00 ([iceboerg00/larp-amd](https://github.com/iceboerg00/larp-amd)). Not included here.
- Money method research: [KillianG/gta6-mod-sdk](https://github.com/KillianG/gta6-mod-sdk) (MIT) and
  [ACDevkit/Kerosene](https://github.com/ACDevkit/Kerosene) `research/cash` (in-game verified on build 1.0.2.1).

> GTA VI is a trademark of Take-Two Interactive. This project is not affiliated with Rockstar Games or
> Take-Two. It contains no game code, data or assets. Story mode only — nothing here touches online play.
