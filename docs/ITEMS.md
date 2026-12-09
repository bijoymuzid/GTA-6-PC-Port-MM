# Item catalogue for the Drop100K 2.0 menu — chosen, not researched

Source: `NotHGM/gta6-hash-database` `data/save/items.tsv` (read 2026-12-08). Every row below is grade
`confirmed` or `named` in that table and carries the game's own label. Rows that are **save structure, not
loot** — `garment_*` (4573), `weaponmod_*`, `character_*`, `bank_*`, `currency_*`, `cosmetic_*`,
`garage_*`, `property_*`, `phone_*`, `document_*`, `groom_*`, `vehicle*` — are excluded on purpose: giving
them can corrupt a save or do nothing. Only **inventory items** are shipped.

Shipped: **62 rows** (cap 80). "Confirmed in game" = seen in the mod's own give test (Task 7); only Acid and
Crystal are confirmed today; the rest are listed as `no` until Task 7 runs.

## Status 2026-12-09: why the 2.0 give adds nothing (verified, read from the running game)

The give call in `spawn.cpp` `giveItem()` is laid out exactly like Kerosene's working `vspawn::giveItemRaw`
(`0, 0, item, count|-1<<32, 0xE4DF46D5<<32, landing, 0, token`; the game's own scripts pass 10 cells too). The
call is not the problem — the **kind of hash** is:

- `VI_GIVE_ITEM_TO_PED_ASYNC` (handler RVA `0x192CE10`, request builder `0x192DA80`) reads the hash at block
  `+0x10` and looks it up at RVA `0x81790` in the **weapon-definition catalog** (168 entries in memory). An
  unknown hash makes the builder return false; the task still ends with status 5 and nothing is added.
- The other path, block `+0x14`, is looked up in the **weapon-mod catalog** (825 entries). Neither table holds any
  of our 62 hashes (checked live, read-only, against pid 3680).
- Our 62 rows are **inventory item ids** (`weaponkit_*`, `commodity_*`, `ammo_*`) from the save-file table. The
  hashes are real: 17 are in the runtime dump's `inventory_items` table (`shyncf-source/gta6-runtime-hashes`,
  incl. Acid `0x1447376B` and Crystal `0x446B2FFD`), 29 more in its `shop_items`. They are just not weapon
  *definitions*.

What each group needs:

| Group | Needs |
|---|---|
| Weapons (12) | the weapon-**definition** hash instead of the `weaponkit_*` id (same native). The runtime dump's `data/items/weapons*.tsv` carries them; 83 of its weapon labels are in the game's 168-entry catalog. |
| Ammo (10), Consumables (38) | a different native — the one the game's scripts use for plain inventory items. ViceHook's tracer (`trace VI_GIVE_ITEM_TO_PED_ASYNC`, `trace INVENTORY*`) is armed to capture it from a shop purchase or a pickup. |

Already ruled out: the reason cell (the builder reads `+0x20` as a dword, but Kerosene's working call also puts
it in the high half) and the count mode (the builder never reaches the count switch when the hash is unknown).

Fallback if the item path turns out to be engine-side: `VI_CREATE_WORLD_ITEM_ASYNC` with the item hash and let
the player pick it up.

| Label | Item name | Hash | Category | Confirmed in game |
|---|---|---|---|---|
| Acid | commodity_acid | 0x1447376B | Commodities | yes |
| Crystal | commodity_meth | 0x446B2FFD | Commodities | yes |
| K17 | weaponkit_pistol_polymer_001 | 0x8926A49B | Weapons | no |
| ES9 | weaponkit_pistol_military_001 | 0xC4EEF685 | Weapons | no |
| Nipper .38 | weaponkit_pistol_civilian_001 | 0xB4728725 | Weapons | no |
| Duke 1922 | weaponkit_pistol_service_001 | 0x3CA840BD | Weapons | no |
| DRX | weaponkit_pistol_tactical_001 | 0xB20F551E | Weapons | no |
| Hawk & Little .38 | weaponkit_revolver_civilian_001 | 0x7DDB40FE | Weapons | no |
| WCR1 | weaponkit_revolver_compact_001 | 0xA286D3BA | Weapons | no |
| Duke 556 | weaponkit_autorifle_carbine_001 | 0xCA5732BE | Weapons | no |
| KZ-59 | weaponkit_autorifle_assault_001 | 0x74890579 | Weapons | no |
| Combat MG | weaponkit_heavy_combatmg_001 | 0x25A22ED2 | Weapons | no |
| Pump Shotgun | weaponkit_shotgun_pumpaction_001 | 0x5E3316E5 | Weapons | no |
| Hunting Knife | weaponkit_melee_knife_001 | 0xC3885855 | Weapons | no |
| Pistol Ammo | ammo_pistol | 0x743D4F54 | Ammo | no |
| Revolver Ammo | ammo_revolver | 0x64356159 | Ammo | no |
| Assault Rifle Ammo | ammo_rifle | 0x0D05319F | Ammo | no |
| SMG Ammo | ammo_smg | 0x6C7D23B8 | Ammo | no |
| Shotgun Ammo | ammo_shotgun | 0x90083D3B | Ammo | no |
| Machine Gun Ammo | ammo_mg | 0x6AA1343F | Ammo | no |
| Sniper Rifle Ammo | ammo_sniper | 0x4C98087B | Ammo | no |
| Tactical Rifle Ammo | ammo_marksman | 0x7BCB8955 | Ammo | no |
| Small Game Rifle Ammo | ammo_sporting | 0x0FBFDA6F | Ammo | no |
| Frag Grenade | ammo_thrown_grenade | 0x2144350E | Ammo | no |
| Barracho Beer | consumable_drink_beer_bottle_barracho_001 | 0x9A004546 | Consumables | no |
| Dreich Pilsner | consumable_drink_beer_bottle_dreich_001 | 0xA3E67035 | Consumables | no |
| Lavazas Beer | consumable_drink_beer_bottle_lavazas_001 | 0xA8B4C17A | Consumables | no |
| Logger Beer | consumable_drink_beer_bottle_logger_001 | 0x1B00D542 | Consumables | no |
| Patriot Beer | consumable_drink_beer_bottle_patriot_001 | 0x367DE062 | Consumables | no |
| Pindayho Beer | consumable_drink_beer_bottle_pindayho_001 | 0x644970A6 | Consumables | no |
| Pißwasser Pilsner | consumable_drink_beer_bottle_pisswasser_001 | 0xF6267653 | Consumables | no |
| Pißwasser Can | consumable_drink_beer_can_pisswasser_001 | 0x6CE9804C | Consumables | no |
| Protein Shake | consumable_drink_bottle_protein_shake_001 | 0x559C7B9F | Consumables | no |
| Coffee | consumable_drink_coffee_mug_001 | 0xEB2F2D22 | Consumables | no |
| Sprunk Fuel Soda | consumable_drink_energy_drink_001 | 0xF1141769 | Consumables | no |
| Blitz Berry Smoothie | consumable_drink_smoothie_002 | 0x24E8FFC5 | Consumables | no |
| Blitz Green Smoothie | consumable_drink_smoothie_003 | 0xB6332257 | Consumables | no |
| eCola Soda | consumable_drink_soda_can_001 | 0x74D97430 | Consumables | no |
| Sprunk Soda | consumable_drink_soda_can_002 | 0x3F9C09B6 | Consumables | no |
| CBD Soda | consumable_drink_soda_can_cbd_001 | 0x40E3C482 | Consumables | no |
| Rainé Water | consumable_drink_water_bottle_001 | 0x69BC5388 | Consumables | no |
| Red: Crimson Harlot | consumable_drink_wine_bottle_red_low_001 | 0x2E232A99 | Consumables | no |
| Candybox Milk Chocolate | consumable_food_candy_bar_001 | 0x016F1802 | Consumables | no |
| Meteorite Bar | consumable_food_candy_bar_002 | 0x306775F6 | Consumables | no |
| Angel-Os | consumable_food_cereal_box_001 | 0x8C89F165 | Consumables | no |
| Muesli | consumable_food_cereal_box_003 | 0x36E74621 | Consumables | no |
| Bocadillos Chips | consumable_food_chips_bocadillos_001 | 0x590FF684 | Consumables | no |
| Flaming O's Chili Chips | consumable_food_chips_flamingos_001 | 0xC2AF49A0 | Consumables | no |
| Quads Chips | consumable_food_chips_quads_001 | 0xE4679774 | Consumables | no |
| Fuel Tank Protein Bar | consumable_food_energy_bar_001 | 0x2BEDA44A | Consumables | no |
| Throb Protein Bar | consumable_food_energy_bar_002 | 0xFB46C2FD | Consumables | no |
| Apple | consumable_food_fruit_apple_001 | 0xF7680B7A | Consumables | no |
| Mac and Cheese | consumable_food_mac_and_cheese_001 | 0x5CFD3336 | Consumables | no |
| Sandwich | consumable_food_sandwich_001 | 0xB34B51F9 | Consumables | no |
| Adrenaline | consumable_pocket_bullshark_001 | 0x11B52F05 | Consumables | no |
| Cigarettes | consumable_pocket_cigarettes_001 | 0x3C9C3511 | Consumables | no |
| Macizo Cigar | consumable_pocket_cigars_001 | 0x2C9435B6 | Consumables | no |
| Vitality Manifestick | consumable_pocket_manifestick_001 | 0x06210773 | Consumables | no |
| Pure Manifestick | consumable_pocket_manifestick_002 | 0x38586BE1 | Consumables | no |
| Zombix | consumable_pocket_pills_001 | 0x2D06662E | Consumables | no |
| Driip Vape | consumable_pocket_vape_001 | 0xDBECA8C0 | Consumables | no |
| Joint | consumable_pocket_weed_420 | 0xA1DE5A95 | Consumables | no |

Counts: Commodities 2, Weapons 12, Ammo 10, Consumables 38 = 62.

**Deliberately not shipped, and why:**
- `weaponkit_*_character_*`, `*_reward_*`, `*_shop_featured_*`, `*_excon_*` — story/mission/quiz variants;
  they belong to specific saves and missions.
- `weaponkit_tool_flashlight_001`, `weaponkit_sports_fishingrod_001` — tools, not loot; the fishing rod is a
  gameplay system.
- `ammo_launched_rpg`, `ammo_launched_spear`, `ammo_thrown_bomb`, `ammo_minigun` — no matching plain weapon
  kit is shipped, so the ammo would be orphaned (and launched ammo is the kind of thing a save editor
  warns about).
- `tool_*` (12 rows: crowbar, parachute, police scanner, key cloner, ...) — heist tools that missions expect
  to be acquired in a specific state; giving them early can break mission flags.
- Everything that is save structure (see top).

To add a row later: it must be `confirmed`/`named` in `items.tsv`, be an inventory item (prefix in
`commodity_`, `weaponkit_`, `ammo_`, `consumable_`), and be tested in game once (Task 7) before the
"Confirmed in game" column is set to yes.
