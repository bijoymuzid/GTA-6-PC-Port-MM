# Vehicle table for the Drop100K 2.0 menu

Model keys are 64-bit. The rows below come from `docs/reference/vehicles-runtime.tsv`, a dump of the running
game's model table (Xbox Series build 1.0.2.1 under larp, read from game memory). "Confirmed in game" is marked
`yes` only after Task 8 of `PLAN.md` spawned the row from the menu.

| Label | Kind | Model key | Model name (file) | Confirmed in game |
|---|---|---|---|---|
| Banshee | Car | 0x4892BE1F9E76DE37 | banshee | no |
| Dominator | Car | 0x01A1AE9AB2380F78 | dominator | no |
| Comet S2 | Car | 0xF061C09618DF81F2 | comet7 | no |
| Baller | Car | 0xAC66DA55BED1EB5F | baller2 | no |
| Buffalo | Car | 0x4A107770FE63D53A | buffalo | no |
| Blista (1985) | Car | 0x2C2AED8CDC208C27 | blista2 | no |
| Double-T | Motorcycle | 0xBBE573F0B7DA49A8 | double | no |
| Carbon RS | Motorcycle | 0x736D06980A834213 | carbonrs | no |
| FCR 1000 | Motorcycle | 0xC7F646CD87F9A2F4 | fcr | no |
| Esskey | Motorcycle | 0x87B6C9B709DD0B2F | esskey | no |

ViceHook spawn vehicle `<key>` tried: yes (Task 8).

## How to add more

1. In game, sit in the vehicle you want, open the console with `` ` `` (the key left of 1), type
   `GET_ENTITY_MODEL veh` and press Enter. Close the console with `` ` ``.
2. `ViceConsole.log` (in `mods\`) has a line `$N = 0x................`. Those 16 hex digits are the model key.
3. Add a row to the table `kList` in `src\vehicles.h`: `{"<Label>", 0x<Key>ull, Kind::Car}` (or
   `Kind::Motorcycle`), cars before motorcycles, then rebuild with `build.cmd`.

The whole list of 145 models with keys is in `docs\reference\vehicles-runtime.tsv` (columns: `model_hash`,
`model_name`, ..., `class`; `Carro` = car, `Moto` = motorcycle).
