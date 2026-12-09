// Vehicle table for Task 3 of PLAN.md - keys from docs\reference\vehicles-runtime.tsv (read from the running
// game 1.0.2.1 under larp); each row is confirmed or deleted by Task 8. Do not spawn a row before Task 8
// confirmed it.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
namespace vehicles {
  enum class Kind { Car, Motorcycle };
  struct Entry { const char* label; uint64_t modelKey; Kind kind; };
  static const Entry kList[] = {
      {"Banshee", 0x4892BE1F9E76DE37ull, Kind::Car},
      {"Dominator", 0x01A1AE9AB2380F78ull, Kind::Car},
      {"Comet S2", 0xF061C09618DF81F2ull, Kind::Car},
      {"Baller", 0xAC66DA55BED1EB5Full, Kind::Car},
      {"Buffalo", 0x4A107770FE63D53Aull, Kind::Car},
      {"Blista (1985)", 0x2C2AED8CDC208C27ull, Kind::Car},
      {"Double-T", 0xBBE573F0B7DA49A8ull, Kind::Motorcycle},
      {"Carbon RS", 0x736D06980A834213ull, Kind::Motorcycle},
      {"FCR 1000", 0xC7F646CD87F9A2F4ull, Kind::Motorcycle},
      {"Esskey", 0x87B6C9B709DD0B2Full, Kind::Motorcycle},
  };
  static const int kCount = int(sizeof(kList) / sizeof(kList[0]));
// Names of every model the game has (docs/reference/vehicles-runtime.tsv: model_hash, model_name, class),
// used to name a vehicle the player sits in before it is added to the list. Cars first, then motorcycles.
  struct Known { uint64_t key; const char* name; bool motorcycle; };
  static const Known kKnown[] = {
      {0xA10BB1F7EDA7D841ull, "216cstreamer", false},
      {0xEEBAE6AD3830E800ull, "airbus", false},
      {0x10880FEC5B245C35ull, "airgator", false},
      {0x36D5B35F2DB4DECFull, "airmule", false},
      {0xF5CCDB992CA0BFD0ull, "airtug", false},
      {0x81C17FD1616D25F4ull, "akane", false},
      {0x96CED66C211414EDull, "aleutian", false},
      {0xF6A2671DB763F034ull, "allander", false},
      {0x4987C27AFC041E6Dull, "ambulance2", false},
      {0x3B0670BEA7102573ull, "ambulance", false},
      {0xDA58F0E6EFC40711ull, "animus", false},
      {0x3E44C05A19E2EBBDull, "apc", false},
      {0x6CA96923A869BA29ull, "arcturus", false},
      {0x3E06C57806FDECD2ull, "asterope2", false},
      {0x233129AD7F008CCFull, "astron", false},
      {0x56A1339AB42CC155ull, "azure", false},
      {0x36A5593334CF0B3Aull, "baletrailer", false},
      {0xAC66DA55BED1EB5Full, "baller2", false},
      {0x40992EE4E6B8203Dull, "baller8", false},
      {0xAE4C6DB4025AB2FEull, "bandito", false},
      {0x4892BE1F9E76DE37ull, "banshee", false},
      {0xB1AABBE379E6C06Bull, "benson", false},
      {0xE1548070616D0EAAull, "bfinjection4", false},
      {0xDDEF8843112B2F92ull, "biff", false},
      {0x090032E09079F6FEull, "bison1800", false},
      {0x8F3AF4A6D6096AE5ull, "bison3800", false},
      {0x6034E585C058FD02ull, "bison4", false},
      {0x9F29DF31FB88898Full, "bison900", false},
      {0x81BDC927EE9C8D03ull, "bison", false},
      {0x0AF5430C4343839Eull, "blade500", false},
      {0xFDA9BEA1D416F987ull, "blast", false},
      {0xF72D33977C9E3BBBull, "blazer4", false},
      {0x2C2AED8CDC208C27ull, "blista2", false},
      {0x70D54E4D43616BCBull, "bmx", false},
      {0x5003005B5D442414ull, "bobcatxl", false},
      {0xF2AE22B4FF884488ull, "bogan", false},
      {0xC82C4ABAAC7897A2ull, "bombora", false},
      {0xEFBDE46D13A6E565ull, "boxville", false},
      {0x813B4B530E463889ull, "brigade", false},
      {0x5E9E7A5F19DC7A1Aull, "buccaneer", false},
      {0x006FB8715D528CAEull, "buffalo6", false},
      {0x4A107770FE63D53Aull, "buffalo", false},
      {0xDB4399E43A1C19DEull, "bulldozer", false},
      {0x6D2E53BDC0867BE1ull, "burrito", false},
      {0x684A6B97B6B0AC27ull, "bus2", false},
      {0x04183F18C5BB63B7ull, "bus2_dmg", false},
      {0x8B94586263CA99C1ull, "bus2_frag", false},
      {0x964E35F77D2E6F77ull, "buzzard", false},
      {0xB961DE72C18EDF77ull, "caddy2", false},
      {0x7859CDC26928CE2Dull, "caddy", false},
      {0x7929BE798B1D0469ull, "calder", false},
      {0x72FF33CB56CBAFCBull, "caracara4x4", false},
      {0xAB50F48174204E80ull, "carbonizzare", false},
      {0x27169B29EB40B641ull, "cargobob", false},
      {0xE10EC77986103679ull, "cavalcade3", false},
      {0x08B52B6B0C6D8F2Cull, "chavosxs", false},
      {0xA7F6AF9F0637077Cull, "cheetah2", false},
      {0x6B51DDE796318472ull, "chino", false},
      {0xE8C66FF6F335D9C2ull, "clarion", false},
      {0x49BCB0CD2D5CEE43ull, "coach", false},
      {0x12AD0BECCB5DE87Cull, "coastguard", false},
      {0xF061C09618DF81F2ull, "comet7", false},
      {0xD13C87879EDBAE35ull, "cometretro", false},
      {0xDEAC79748CD8CB2Cull, "contender", false},
      {0xD71B36A1BD18A62Cull, "coquette2", false},
      {0x96F79E5E3405B7E9ull, "coquette4", false},
      {0xEAAF21F38026627Dull, "coquette", false},
      {0x785D0AEFE4DFABBBull, "crake", false},
      {0xF93024C990FA5BEEull, "crane", false},
      {0xAEBBE86DFF3FAC68ull, "crawler", false},
      {0xEB823EA1DAEE0460ull, "cretacean", false},
      {0xC90B5928E300DA7Full, "cruiser", false},
      {0x475005FA83394E3Eull, "crusher", false},
      {0x321B763D05866BADull, "cypher", false},
      {0xB9B9435DF4F32CE5ull, "declasse500", false},
      {0xE0E74980BEB45423ull, "devanity", false},
      {0xA6476A758597B199ull, "deviant", false},
      {0x253F459366E7DC59ull, "dibnah", false},
      {0xC5D7B9CD1CA9D5DEull, "digger", false},
      {0xCA0D7CD291657C2Aull, "dinghy", false},
      {0xAFBE251620DAF34Dull, "dodo", false},
      {0xC9B18CF6B7CCF553ull, "dominator7", false},
      {0x72D7BF7ED381CA0Cull, "dominator9", false},
      {0x10B562DEC1E138AAull, "dominatorbuggy", false},
      {0x5C47104599AA0B25ull, "dominatorclassic", false},
      {0x01A1AE9AB2380F78ull, "dominator", false},
      {0x109C27150483CB0Full, "dorado", false},
      {0x23C17EE8ED35894Aull, "drafter", false},
      {0x2E0B7176D1978A5Cull, "dubsta", false},
      {0x14A504B2366C4081ull, "dump", false},
      {0x01707A893E970344ull, "duster2", false},
      {0xA44599A225B944EEull, "duster", false},
      {0xA63BAA8E11CBBCFFull, "dzy200", false},
      {0x82626DC593D0A997ull, "dzy80", false},
      {0x8EA8FC103C513F9Aull, "eboost", false},
      {0xD3A19CECE719C563ull, "elegy", false},
      {0x9132B1FA6B156C7Cull, "emerus", false},
      {0x8DB3B5E206EACA67ull, "emperor", false},
      {0x80E3E11FE143AFD4ull, "erode", false},
      {0x096412BE222F408Bull, "feroci", false},
      {0x9F174535F0776A5Bull, "firetruk2", false},
      {0xC5BD523449A93C6Full, "flatdeck", false},
      {0x1E24E10BAA8F013Aull, "forklift", false},
      {0x14B868D41CBF2B96ull, "fortune", false},
      {0xD8AD81C94214C243ull, "fr36", false},
      {0x9D6CE81487AAFE39ull, "freightcar", false},
      {0x64784D26585B4C19ull, "freightgrain", false},
      {0x1D8B67FC5923E749ull, "freighttrailer", false},
      {0x9C1EF98E53D915CFull, "freight", false},
      {0x53A3F4AE497E0C3Bull, "furia", false},
      {0xEF09B242B682B9A9ull, "furrowtc2350", false},
      {0x4C4015FEB328AF2Cull, "futo", false},
      {0x65A46D35B8A9CFADull, "ganado", false},
      {0x1E4C5B339626C217ull, "gauntlet4", false},
      {0x89A0FB6C8537830Eull, "gauntlet5", false},
      {0xB59FFDA014CF5C1Aull, "golfcarthotrod", false},
      {0xE629C6719A92536Full, "graintrailer", false},
      {0xEAA63C6E490A96D5ull, "granger3600lx", false},
      {0x1226EFAFEE3CCE80ull, "granger", false},
      {0x879E06ECBD2569E2ull, "gresleyxt", false},
      {0x1A57DBC37E9F7092ull, "greta", false},
      {0xD9B8ECE077B55D68ull, "grouse", false},
      {0x45F41128D3E3CCE2ull, "growler", false},
      {0xA3BA78A119B73731ull, "guardiantx2", false},
      {0xA2D98D0BFF75BABBull, "hauler", false},
      {0xFDF0D712CD97F52Cull, "hellion", false},
      {0x743D62FABE07D567ull, "hemming", false},
      {0xD15B07BA93B816BDull, "hermes", false},
      {0x2F81C06CC0A606B0ull, "hustler", false},
      {0xA8F68CE7E46E0D83ull, "impaler5", false},
      {0x263BED25BE0A4AFAull, "impaler6", false},
      {0x541613F9417C82BAull, "infernus2", false},
      {0x3B2B126772B99471ull, "inflatableflamingo", false},
      {0xB65A13C589DAA389ull, "inflatabletowring", false},
      {0xF859BABFBA9680C7ull, "intruder", false},
      {0x585D8E38D55ED8B4ull, "iota", false},
      {0xFC18EF4CCE88602Dull, "italirsx", false},
      {0xC4B9356855245200ull, "jet2", false},
      {0x719E595BD68E4625ull, "jet", false},
      {0x21D5061307A28EDCull, "journey", false},
      {0xDFEDAFE6AF0544CAull, "jubilee", false},
      {0x910B1F8191B0BE04ull, "jugular", false},
      {0x42DC813EB4C33611ull, "kamacho", false},
      {0x590417B30B283C70ull, "kayak", false},
      {0x0969E976D376E60Bull, "landstalker2", false},
      {0xEBFC100021CE01E2ull, "lasso", false},
      {0x6C0088BE0B1440A1ull, "lazer", false},
      {0x51FE21298AB08763ull, "lombike", false},
      {0xE72C86983FEF4C16ull, "lowline", false},
      {0x4788466D317AC90Cull, "lurepredator", false},
      {0xF9C61F0E90752BEDull, "mallard", false},
      {0x7BC49229355A3150ull, "mambagt", false},
      {0x67A1CBFE0ADDFD54ull, "mammatus", false},
      {0x3FF96578A9E94CCEull, "manana", false},
      {0xBACEFD457E065833ull, "marquis", false},
      {0x218ED6596DF2B209ull, "marshall", false},
      {0x7261F9EAA39B720Eull, "maverick", false},
      {0x449A8943A9DA8B26ull, "mb210", false},
      {0xD955DFF62D34D472ull, "meritlx", false},
      {0xBFB1B6CF400D352Aull, "mesa", false},
      {0xFC6D3606FCE5C4B4ull, "metromule", false},
      {0x0D9CA116D9C1B64Aull, "metrotrain2", false},
      {0xAFB9906D03F76A66ull, "minivan", false},
      {0x3CBD42C50F146E14ull, "mobilityscooter", false},
      {0xF8725D4D916C3935ull, "montagnepu", false},
      {0xA50F1E0137DD851Full, "montagnexl", false},
      {0xAB8A9425D879B1C4ull, "montagne", false},
      {0x071F190F26C024CCull, "moocher", false},
      {0xF3482F1C2BBA4F6Full, "muckspreader", false},
      {0x2E5F37F8732E594Full, "mule", false},
      {0xE37CF089BDAFE9F0ull, "neon", false},
      {0x32C29D59D28ACF7Aull, "nepa", false},
      {0xA4E829B7E368EF47ull, "nimbe", false},
      {0xE083106878133705ull, "nimbus", false},
      {0x047F7E807B407545ull, "outlaw", false},
      {0xD9DFB2A33DCC6CD0ull, "packer", false},
      {0xD97CB42A0C5CC67Dull, "paragon", false},
      {0xB0BE6E84D970FC62ull, "parkland", false},
      {0x4F973E5E23201EB3ull, "patriot3", false},
      {0xAB82B7E169E2278Eull, "penumbraff", false},
      {0xF213540D1A44A7F7ull, "penumbra", false},
      {0xEFA16C1FC306C197ull, "phantom3", false},
      {0x7D409A35DAD5745Bull, "phoenix", false},
      {0x0BF60E4074345147ull, "picador", false},
      {0x3907B800D6180FB1ull, "pmp700", false},
      {0x58FC7079F9A30ABAull, "polmav", false},
      {0x786497C08FD081F8ull, "pontoon", false},
      {0x334A71C4C0F2E29Eull, "primo", false},
      {0x2E6077A8514A5F6Cull, "quadtrailer", false},
      {0x5CC62112F58B4E42ull, "ragno", false},
      {0xF2126B1FE8E6E83Cull, "raiden", false},
      {0xFDC2384703533C75ull, "rancher", false},
      {0xE6D023B848F1A02Cull, "rebel", false},
      {0x98DF87F7F6F8963Dull, "reblagts", false},
      {0x272CFEA2B47C0A26ull, "reclaimerclassic", false},
      {0x2C53994D504CB073ull, "reclaimer", false},
      {0x8FDCF2BD589C7CA0ull, "rentalbus", false},
      {0x833F7939ECB6A4E3ull, "rhino", false},
      {0x9B5FFA9D722EF2D7ull, "rhode", false},
      {0xFD9FB6022CD2E727ull, "riataclassic", false},
      {0x1798B68C10F9C5D6ull, "riata", false},
      {0x4F0A932DE35A0E73ull, "ridgway", false},
      {0x0BB9FDEFC4BDE3DBull, "riot", false},
      {0x61E7A0A5901B7F5Cull, "ripley", false},
      {0xA8E5B3B75595F855ull, "rubble", false},
      {0xFD7543F31248CA3Aull, "ruiner", false},
      {0xF1F7FF01F23FE089ull, "rumpo", false},
      {0x0BC314DB3E5FF14Full, "sandkingxt", false},
      {0x5414B212485DF7C9ull, "sandking_4dr", false},
      {0x503D4B6178ED53FFull, "schafter3", false},
      {0xFC18BB001EEEAB2Full, "schafters", false},
      {0x2334AD44ED971FF4ull, "schutzen", false},
      {0xB8A9409BD69C586Cull, "scorcher", false},
      {0x00408EADCA42BEF4ull, "seacab", false},
      {0x1D607A69053F1E1Dull, "seaenchantress", false},
      {0x22E9AE3CD4DC5EFFull, "seashark", false},
      {0xA71A14DE62ABC578ull, "seasparrow", false},
      {0x5C11A6E01395A464ull, "sedna", false},
      {0x4956E53AFB9AE09Aull, "sentinelclassic2", false},
      {0xA12D0ADFB58E0BC1ull, "shamal", false},
      {0x59428F74A4FF74E6ull, "shasa", false},
      {0x72B512241F9BB986ull, "shifter", false},
      {0xC38702A78B32861Bull, "shuttle", false},
      {0xAF87F68524660D3Cull, "skivvy", false},
      {0xC5101D817A676095ull, "slamvan", false},
      {0xEED924E131E0F119ull, "speeder700gt", false},
      {0xFBE64412FD712CE6ull, "speedo", false},
      {0x87B4C6DC5B0F23AEull, "sprayer", false},
      {0x93081C85322F5E40ull, "spreader", false},
      {0xCECE28CC3ED61D3Eull, "spritz", false},
      {0x1894B0C683E7E218ull, "squalo", false},
      {0x48AE8B3AD2BCF538ull, "stallion", false},
      {0xE5735C4129014981ull, "stanier55", false},
      {0xBF0A70C52349C98Full, "stanierg2", false},
      {0x72373068D9E0599Eull, "stanier", false},
      {0xBD6121AD56729DC4ull, "stockade", false},
      {0x370BE17E0B6B7ED5ull, "sugoi", false},
      {0x17E47FD641C94862ull, "sultan", false},
      {0x4491DD0C59FF2889ull, "sungrazer", false},
      {0x1B71D2901009EB57ull, "supervolito", false},
      {0x1064EA864C37F874ull, "swamp", false},
      {0x82DB2B6C2C21A79Aull, "swift", false},
      {0x17CBD2686317A450ull, "taco", false},
      {0x973E6181F0D879DDull, "tailgater2", false},
      {0xDDED95FD84DEC483ull, "tankercar", false},
      {0xFA7E8F53297907DCull, "tao", false},
      {0xE335F1738A073FEBull, "telehandler", false},
      {0xC5DFEB180225A12Aull, "tempesta", false},
      {0x98616824B640027Aull, "thrax", false},
      {0x81641535832FBD74ull, "tiptruck", false},
      {0x132AA45AE110FEDBull, "torlan", false},
      {0xA01897A6CC17886Aull, "toros", false},
      {0x3F0D910B190DB6FCull, "towtruck", false},
      {0x384976E3228FB145ull, "tractor2", false},
      {0x812159B63354BDF5ull, "traileradvert", false},
      {0x95419D130DB9CFC8ull, "trailerbaggage1", false},
      {0x5206C866C9A12887ull, "trailerbaggage2", false},
      {0xC6046E50D9AAB079ull, "trailerboats1", false},
      {0xB237161F01B3A9ADull, "trailerboats2", false},
      {0x3D4C96A3B2BD14FEull, "trailerboats3", false},
      {0x5E5E5958D4AD69D2ull, "trailerboats4", false},
      {0xE9C20F736C4ECA84ull, "trailerboats5", false},
      {0x8AB3B730A31FA764ull, "trailerbox", false},
      {0x1AE7FB9402B19C09ull, "trailercar", false},
      {0xC7D11853C8F8DDBDull, "trailerfood", false},
      {0x4B07DB8965F39AB4ull, "trailerfuel", false},
      {0x482842F930E9CB85ull, "trailergenerator", false},
      {0x524EE43F28963650ull, "trailergooseneck", false},
      {0xDB8CB92A4CBA3353ull, "trailerjetfuel", false},
      {0x590D9A862B150F3Bull, "trailerlivestock", false},
      {0xDDAEB6DEB3F0CBDAull, "trailermotorbike", false},
      {0x7D26ACDBD3BCB481ull, "trailersmall", false},
      {0xFD51227D82ADB62Full, "trailersmoker", false},
      {0xFE29572E616C25ADull, "trailers", false},
      {0x8FFF5E427EB5B1CEull, "trailertip", false},
      {0x8970C692A0DAE75Cull, "traileruld1", false},
      {0x15A062E3FD993486ull, "traileruld2", false},
      {0x7B4E1D9F1CB85552ull, "trailerwyman", false},
      {0x2B33B0680B745963ull, "traincar2", false},
      {0xB93E52D4DD9036FFull, "train", false},
      {0x72439F02BA1A9AC3ull, "transgressor", false},
      {0xC6886898E7AAE4AFull, "tribike", false},
      {0x2559BA9E0E35B891ull, "trotter", false},
      {0x606B327520962239ull, "tulip2", false},
      {0x3D45E1E69EC09232ull, "tulip", false},
      {0x8BE72B3190F3264Eull, "valkyrie", false},
      {0x4D2A4F546914F0A4ull, "vamos", false},
      {0xCAD62DB35E82D608ull, "vectre", false},
      {0x4B82320CC5293143ull, "verus", false},
      {0x30034415462A23E1ull, "vigero3", false},
      {0xB6D4DCD1E5ACCBE0ull, "vitello", false},
      {0xBCAF15C845737BDDull, "vivanite", false},
      {0xD1AC77F0E14DBC67ull, "volatus", false},
      {0x2D3AD15FD56BCBC0ull, "voyager", false},
      {0xFD47A5EC186F2E11ull, "vstr", false},
      {0xB74B3DC9EF39491Eull, "walton", false},
      {0x37BBC46694970469ull, "wastelander", false},
      {0x7F6580222551992Eull, "wheelchair", false},
      {0xB30F87FE30CA5AC0ull, "willard", false},
      {0xE35F4C932B2E9C3Full, "windsor2", false},
      {0x78BDE0055076A5DEull, "woodland", false},
      {0x4D7D198C1208432Dull, "wymankitcar", false},
      {0x4BAA0F622BBAB2ADull, "xls", false},
      {0x13BE53D008CE965Full, "yakuruna", false},
      {0x896C98E9E590C2EBull, "yosemite1500", false},
      {0x3A3B70BC9FAEDEE9ull, "yosemite", false},
      {0x9694FFEC76339500ull, "youga2", false},
      {0x96E180FBD7265F71ull, "yougaxl", false},
      {0x460AE9E4BC7992D1ull, "zion2", false},
      {0xE2DB600C92AC9F01ull, "zorrusso", false},
      {0x303FCE14BF767611ull, "alvinov1", true},
      {0x64C00B97DCD65192ull, "aphid", true},
      {0x94A0AD092C470C9Dull, "avarus", true},
      {0x736D06980A834213ull, "carbonrs", true},
      {0x0664E3ECEF2012C2ull, "cliffhanger", true},
      {0xBBE573F0B7DA49A8ull, "double", true},
      {0xC63881012176A9D4ull, "enduro", true},
      {0x87B6C9B709DD0B2Full, "esskey", true},
      {0xC7F646CD87F9A2F4ull, "fcr", true},
      {0x3E6C5CF47EB6609Dull, "lectro", true},
      {0x502184DCCEADEC47ull, "manchez", true},
      {0xA31EFFE428B7274Cull, "nightblade2", true},
      {0x036FE6FD0A3959A0ull, "pulsebike", true},
      {0x10D323D555AC74DBull, "sanchez", true},
      {0x074C429DDE950BC5ull, "sfb1000", true},
      {0x9E726DFFC8D22DECull, "sovereign107", true},
      {0xABC6A0AF403D7B74ull, "zombieb", true},
  };
  static const int kKnownCount = int(sizeof(kKnown) / sizeof(kKnown[0]));
  // ---- Rows found at runtime (vehicles the player sat in; Task 8b). Memory only, cleared by a reload. ----
  inline std::vector<Entry> gFound;
  inline const Known* find(uint64_t key) {       // the model's name, or nullptr when the game has no such model
    for (int i = 0; i < kKnownCount; ++i)
      if (kKnown[i].key == key) return &kKnown[i];
    return nullptr;
  }
  inline bool known(uint64_t key) {               // already in the shipped table or found earlier
    for (int i = 0; i < kCount; ++i)
      if (kList[i].modelKey == key) return true;
    for (size_t i = 0; i < gFound.size(); ++i)
      if (gFound[i].modelKey == key) return true;
    return false;
  }
  inline bool addFound(uint64_t key) {            // false when already known; else appended and true
    if (key == 0 || known(key)) return false;
    const Known* k = find(key);
    char fallback[32];
    Entry e;
    if (k) {
      e.label = k->name;
      e.kind = k->motorcycle ? Kind::Motorcycle : Kind::Car;
    } else {
      std::snprintf(fallback, sizeof(fallback), "Model 0x%016llX", static_cast<unsigned long long>(key));
      e.label = _strdup(fallback);
      e.kind = Kind::Car;
    }
    e.modelKey = key;
    gFound.push_back(e);
    return true;
  }

  // The found rows survive a plugin reload and a game restart: every added key is appended to a text file
  // beside the plugin (mods\Drop100K.vehicles, one 16-hex-digit key per line) and read back at startup.
  // Unknown keys are named "Model 0x..." until a later build names them; known ones take the tsv name.
  inline bool loadFound(const char* path) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "r") != 0 || !f) return false;
    char line[64];
    while (std::fgets(line, sizeof(line), f)) {
      unsigned long long key = 0;
      if (sscanf_s(line, "%16llX", &key) == 1) addFound(static_cast<uint64_t>(key));
    }
    std::fclose(f);
    return true;
  }
  inline bool saveFound(const char* path, uint64_t key) {   // appends one key; false when it could not be written
    FILE* f = nullptr;
    if (fopen_s(&f, path, "a") != 0 || !f) return false;
    std::fprintf(f, "%016llX\n", static_cast<unsigned long long>(key));
    std::fclose(f);
    return true;
  }
  inline int countOfKind(int kind) {                 // kind: 0 Car, 1 Motorcycle (shipped rows first)
    int n = 0;
    for (int i = 0; i < kCount; ++i)
      if (int(kList[i].kind) == kind) ++n;
    for (size_t i = 0; i < gFound.size(); ++i)
      if (int(gFound[i].kind) == kind) ++n;
    return n;
  }
  inline int absoluteIndex(int kind, int n) {        // kList index of the n-th row of that kind; found rows
    int seen = 0;                                     // are kCount + gFound index (-1 when none)
    for (int i = 0; i < kCount; ++i) {
      if (int(kList[i].kind) != kind) continue;
      if (seen == n) return i;
      ++seen;
    }
    for (size_t i = 0; i < gFound.size(); ++i) {
      if (int(gFound[i].kind) != kind) continue;
      if (seen == n) return kCount + int(i);
      ++seen;
    }
    return -1;
  }
  inline const Entry* entry(int abs) {              // the row behind an index of either table
    if (abs < 0) return nullptr;
    if (abs < kCount) return &kList[abs];
    const int f = abs - kCount;
    return f < int(gFound.size()) ? &gFound[f] : nullptr;
  }
  inline const char* label(int abs) { const Entry* e = entry(abs); return e ? e->label : ""; }
  inline uint64_t modelKey(int abs) { const Entry* e = entry(abs); return e ? e->modelKey : 0ull; }
}
