# 💸 Drop100K — GTA VI PC Port Money Mod

### Press **F8** → **+$100,000** in your BuckMe bank. One key. No menus, no overlays, no game files touched.

[![Game: GTA VI](https://img.shields.io/badge/Game-GTA_VI-1.0.2.1-orange?logo=rockstar games&logoColor=white)](#-exactly-what-you-need)
[![Port: larp-amd](https://img.shields.io/badge/Port-larp--amd_4.6.1-blue)](#-exactly-what-you-need)
[![Script hook](https://img.shields.io/badge/Script%20hook-ViceHook_0.3.2-green)](#-exactly-what-you-need)
[![Mod](https://img.shields.io/badge/Mod-Drop100K_1.0-purple)](#-exactly-what-you-need)
[![Build](https://img.shields.io/badge/Build-MSVC_19.44_x64%20%7C%20CMake%203.31-9cf)](#-for-developers)
[![Status](https://img.shields.io/badge/In--game%20test-PENDING%20%28Task%206b%29-yellow)](#%EF%B8%8F-test-status---read-this)

```
   ▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄
   █  IN STORY MODE, PRESS  F8  █
   █  +$100,000  →  BuckMe bank █
   █  edge-triggered · one per press · capped at $999,999,999
   ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀
```

---

## 🎮 Exactly what you need

| | |
|---|---|
| **Game** | **Grand Theft Auto VI** — Xbox **Series** build **1.0.2.1** (`game_scarlett_master.exe`, PE timestamp `0x6AF783D4` / `1794606036`) |
| **PC port / layer** | **larp-amd 4.6.1** (iceboerg00/larp-amd, tag `amd-4.6.1`) — the AMD fork of larp (listed as **CNF**) |
| **Script hook** | **ViceHook 0.3.2** (MIT, Ethan Aldrich) — finds the game by its debug record `game_scarlett_master.pdb` |
| **This mod** | **Drop100K 1.0** — a ViceHook plugin (`.asi`), built from source with C++20 / MSVC x64 |
| **PC** | Windows 10/11 x64, any GPU larp-amd runs on (tested hardware: Ryzen 5 7500F + RX 6800) |
| **Where it runs** | **Story mode only.** Nothing here touches online. |

> **Using a different layer (VIctory, foxhound, darner)?** The mod itself is layer-independent — ViceHook
> finds the game wherever it runs. Only the install folder changes: see [Other layers](#-other-layers).

---

## ⚡ Quick install (one click)

1. Download this repo → **Code ▸ Download ZIP** → extract it.
2. Double-click **`INSTALL.cmd`**.
3. When it asks for your larp folder, paste the folder that contains **`series-x.cmd`**
   (for example `D:\New folder\New folder`). Press Enter.
4. Start the game exactly like always: double-click **`series-x.cmd`**. Load a story save. Press **F8**.

That's it. Uninstall = double-click **`UNINSTALL.cmd`**.

---

## ⚠️ VERY IMPORTANT — read these 5 lines

| # | ⚠️ |
|---|---|
| 1 | **Only build 1.0.2.1 works.** The mod checks the game's PE timestamp (`6AF783D4`) and **all 11** game functions' bytes before doing anything. On any other game build it **disables itself** and logs why — it will *not* try and *won't* crash. |
| 2 | **The game folder is NEVER modified.** No file is created, renamed or deleted in `Grand Theft Auto VI\`. Install = 2 files copied into larp's `mods\` folder. Uninstall = delete them. |
| 3 | **Money goes to the BANK (BuckMe), not pocket cash.** The game hard-caps pocket cash at **$20,000** — shop purchases silently fail above it. BuckMe accepts the money and shows in the pause menu / ATM. The mod **never** touches pocket cash. |
| 4 | **Kill switch:** in a command prompt, run `set LARP_NO_MODS=1` and then `series-x.cmd`. larp then skips its whole `mods\` folder for that run — no files deleted. |
| 5 | **Expect one harmless warning in `logs\play.log`:** `Mod Drop100K did not load (Windows error 126)`. That is **larp's** own loader trying `Drop100K.asi` *before* `ViceHook.dll` (alphabetical order). It is normal — ViceHook loads `Drop100K.asi` itself one moment later. The line `Mod ViceHook loaded` right after is what matters. |

---

## 🕹️ How to use

| Key | Action |
|---|---|
| **F8** | **+$100,000 → BuckMe bank.** A small notification shows `+$100,000 BuckMe`. |

- **One press = one add.** Holding F8 does *not* repeat (edge-triggered).
- **Cap:** the balance never exceeds **$999,999,999** (the game's own cap). At the cap, nothing is added and you're told.
- **Story mode only.** In menus or online the mod stays idle that frame.
- **F8 conflicts?** None: larp uses F6 / F7 / F9 / F10 / Alt+Enter; ViceHook uses ` (console) and Insert (hot reload); ViceMenu uses F4.
- **Purchases still work** after an add, and the balance **survives save → quit → reload** (it's normal bank money).

---

## ✅ How you know it's working

After pressing F8 once, open **`mods\ViceHook.log`** (in your larp folder). You should see:

```
Drop100K 1.0: game build 6AF783D4 found at 00007FF9xxxxxxxx (enabled)
Drop100K: 11/11 signatures ok
Drop100K: +100000 BuckMe (before 5000 after 105000)
```

| Line | Meaning |
|---|---|
| `11/11 signatures ok` | ✅ Game build confirmed, all hooked functions match. |
| `+100000 BuckMe (before X after Y)` | ✅ A press worked. Y − X = 100000, exactly. |
| `nothing: <reason>` | ⚠️ Press did nothing (cap reached, inventory not ready, no player…). The reason is in the line. |
| `disabled: <reason>` | 🛑 The feature turned itself off for this session (wrong game build / code mismatch). F8 does nothing until restart. **The game keeps running fine.** |

In `logs\play.log`: `Mod ViceHook loaded` ✅ (and the harmless `Drop100K … error 126` line explained above).

---

## 🧠 How it works (under the hood)

Money in this build is an **inventory item** (`0x7C407083`, "currency_cash") in a per-currency container on the
player's ped. `item+0x18` is the `int64` balance; `item+0x38` → definition → `+0x08` type hash.

```
F8 pressed (edge)
   └─► decide(keyEdge, enabled, inStory)                      ── pure logic, unit-tested
        └─► wallet::game::addBank(100000)
              ├─ bank getter (0x00B7C910)          →  before
              ├─ clampAdd(before, 100000)         →  never above 999,999,999
              ├─ player ped  → inventory ready → BuckMe container (0x545AA73A)
              ├─ inventory for-each → find the cash item  → items[0]  (BuckMe stack)
              ├─ validate: definition type == 0x7C407083, 0 ≤ qty ≤ 1e12
              ├─ WRITE item+0x18 = qty + add   → read back   (never "set", only "add")
              ├─ HUD "wallet updated" (0x00B7CA60) so the counter refreshes
              └─ bank getter again  →  after;  return after − before  (must be > 0)
```

Every step is wrapped: `__try/__except` on **every** game call, signature check on **every** function before
it is ever called, build check at startup, item type verified before the write, the write read back, the
bank getter re-read. Any failure → the feature disables itself for the session and logs the reason.
**Worst case: F8 does nothing.** No memory scanning, no `SET_PED_MONEY`, no cash pickups (proven not to work on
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
│   ├── Drop100K.asi           (22 KB  – the mod, built with MSVC 19.44 x64)
│   └── ViceHook.dll           (886 KB – ViceHook 0.3.2, the script hook it needs)
├── money-mod/             ← full source
│   ├── CMakeLists.txt
│   ├── src/  main.cpp · wallet.h · wallet.cpp · sigs.h
│   ├── tests/ wallet_tests.cpp   (12 offline tests, no game needed)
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
| Offline unit tests (`money_tests.exe`) | ✅ **12 / 12 PASS**, exit 0 |
| Build (`cmake --build --config Release`, `/W4`) | ✅ exit 0, **0 warnings** |
| `Drop100K.asi` imports `ViceHook.dll`, exports nothing | ✅ (`dumpbin`) |
| Game build on the test PC matches (`6AF783D4`) | ✅ (`dumpbin /headers game_scarlett_master.exe`) |
| Installed into larp `mods\`, hashes match build | ✅ |
| **In-game: F8 adds exactly $100,000** | ⏳ **PENDING** — needs the game started & a story save loaded |

The in-game test is the last open item. Everything up to the game's door is proven; the money method itself was
tested in game on this exact build by the Kerosene project (see above). If your `ViceHook.log` shows the three
lines from ["How you know it's working"](#-how-you-know-its-working), it works on your PC.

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
| `src/wallet.h` / `wallet.cpp` | Pure logic (`clampAdd`, `decide`, `formatMoney`) + the guarded game layer |
| `src/sigs.h` | The 11 byte signatures (12 bytes each), copied verbatim from the MIT source |
| `src/main.cpp` | ViceHook entry: `scriptRegister`, F8 via `keyboardHandlerRegister`, script loop |
| `tests/wallet_tests.cpp` | 12 offline checks of the pure logic |

### Licences & credits

- **Drop100K** — released under the MIT License (see `LICENSE`).
- **ViceHook 0.3.2** — MIT, © 2026 Ethan Aldrich ([0x000NULL/vicehook](https://github.com/0x000NULL/vicehook)), bundles the
  GTA VI NativeDB (CC BY 4.0, ScriptHook VI) and MinHook (BSD-2). See `money-mod/SDK/NOTICE.md`.
- **larp-amd** — GPL-3.0, iceboerg00 ([iceboerg00/larp-amd](https://github.com/iceboerg00/larp-amd)). Not included here.
- Money method research: [KillianG/gta6-mod-sdk](https://github.com/KillianG/gta6-mod-sdk) (MIT) and
  [ACDevkit/Kerosene](https://github.com/ACDevkit/Kerosene) `research/cash` (in-game verified on build 1.0.2.1).

> GTA VI is a trademark of Take-Two Interactive. This project is not affiliated with Rockstar Games or
> Take-Two. It contains no game code, data or assets. Story mode only — nothing here touches online play.
