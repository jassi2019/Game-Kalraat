# KAALRAAT: Poore Project ka Document

- **Game:** KAALRAAT, Horror Survival Battle Royale
- **Engine:** Unreal Engine 5.8 (5.8.4)
- **Platform:** Android (main) + Windows
- **Repo:** https://github.com/jassi2019/Game-Kalraat
- **Document date:** 3 December 2026

---

## 1. Project ek nazar mein

| Cheez | Detail |
|---|---|
| Game ka naam | **KAALRAAT** |
| Genre | Horror + Survival + Battle Royale |
| Map | **ANDHERA DWEEP**, ek shraapit island (7 km × 7 km) |
| Players | 50 per match (code mein max 100 support hai) |
| Team size | Solo se 4 players tak |
| Art style | **Semi-realistic**, dark aur darawna (Tumbbad film jaisa mood) |
| Engine | Unreal Engine 5.8, C++ + Blueprints |
| Code module ka naam | `StormBreaker` (sab classes `SB` se shuru hoti hain) |
| Kaam kab hua | 15–16 August 2026 (Phase 0 se 3C), 3 December 2026 se dobara shuru |
| Abhi ka status | Code ka base ready hai. Asli map, characters aur horror system abhi banana baaki hai |

---

## 2. Game ka concept

### 2.1 Ek line mein
50 players ek shraapit island pe utarte hain. Din mein ek doosre se ladte hain, aur raat mein **island khud unka dushman ban jata hai**.

### 2.2 Kahani (abhi tak jo tay hai)
- **ANDHERA DWEEP** ek shraapit island hai. Jungle, daldal, pahadiyan, purane khandhar aur ek beech se guzarti nadi.
- Raat hote hi **Chhaya** naam ki bhootiya parchhaiyan jaagti hain aur insaano ka shikaar karti hain.
- Island pe ek rahasyamay lab hai, **Sanstha-9**, jiska raaz kahani se juda hoga.

> ⚠️ **Lore abhi likhna baaki hai.** Ye sawaal tay karne hain:
>
> - Island shraapit **kyun** hai?
> - Chhaya kaun hain, kahan se aayi?
> - Sanstha-9 Lab mein kya experiment hua tha?
> - Players island pe kyun aate hain?

### 2.3 Game ko alag kya banata hai
| Feature | Matlab |
|---|---|
| **Din-raat ka chakkar** | Ek poora din 20 minute ka. Din = normal battle royale, raat = horror |
| **Chhaya** 👻 | Raat mein AI dushman jo players pe hamla karte hain |
| **Darr / Sanity system** | Raat mein ya darawni jagah pe darr badhta hai. Zyada darr = dhundli screen, awaazein, dheemi chaal |
| **Bachaav ke items** | Torch, namak (salt), holy water, Chhaya se bachne ke liye |
| **Horror events** | Ghanti apne aap bajna, diye bujhna, awaazein, dhundh |
| **Mausam** | Dhundh, baarish, toofan. Jitna horror, utna bura mausam |
| **EK PUL** | Nadi paar karne ka ek hi bada bridge, sabse zyada ladai yahin |

---

## 3. Ek match kaise chalta hai

```
Lobby mein wait  →  WarmUp (60 sec)  →  Plane se jump  →  Parachute  →  Loot + Ladai  →  Aakhri bacha = Winner
```

| Stage | Kya hota hai | Code mein |
|---|---|---|
| 1. WaitingForPlayers | Kam se kam 2 players ka intezaar | `SBBattleRoyaleGameMode` |
| 2. WarmUp | 60 second ka countdown | `SBBattleRoyaleGameMode` |
| 3. PlanePhase | Plane island ke upar se udta hai, players kood te hain | `SBAircraftSystem` |
| 4. Parachute | Free-fall, phir parachute khulta hai (500 m pe apne aap) | `SBParachuteComponent` |
| 5. InProgress | Loot, ladai, safe zone chhota hota hai, airdrop girte hain | `SBZoneManager`, `SBAirDrop` |
| 6. Knock / Revive | Goli lagne pe player gir jata hai (90 sec), teammate 10 sec mein utha sakta hai | `SBKnockReviveComponent` |
| 7. EndGame | Aakhri bacha player/team jeet ta hai | `SBBattleRoyaleGameMode` |

### Din-raat ka time-table (game ke andar ka samay)
| Samay | State | Kya hota hai |
|---|---|---|
| 5:00 – 6:30 | Sunrise | Raat khatam ho rahi hai |
| 6:30 – 17:30 | **Din** ☀️ | Normal battle royale |
| 17:30 – 19:00 | Sunset | Khatra aane wala hai |
| 19:00 – 5:00 | **Raat** 🌙 | Chhaya, horror events, darr |

---

## 4. Map: ANDHERA DWEEP

### 4.1 Map ki banawat
| Cheez | Detail |
|---|---|
| Size | 7 km × 7 km |
| Zameen | Jungle, daldal, pathreeli pahadiyan, nadi ke kinare, samundar ki ret |
| Nadi | North-west se south-east, island ke beech se (50–150 m chaudi) |
| Bridge | **EK PUL**, gaadiyan bhi chal sakti hain |
| Zameen ki 8 layers | Ghaas, Jungle, Keechad, Daldal, Patthar, Ret, Nadi-kinara, Mitti |
| Sadkein | 6 type: Main road, Secondary road, Kachcha rasta, Coastal path, Pahadi rasta, Nadi tak rasta |

### 4.2 18 jagahein (POIs)
Horror = jagah kitni darawni hai (10 = sabse zyada)

| # | Jagah | Type | Loot | Horror |
|---|---|---|---|---|
| 1 | Purana Gaon | Gaon | Medium | 6 |
| 2 | Sanstha-9 Lab | Military | High | 8 |
| 3 | Purana School | Gaon | Medium | 7 |
| 4 | Mandir Hill | Dharmik | Medium | 9 |
| 5 | Machhli Bandar | Samundar kinara | Medium | 4 |
| 6 | Khandhar Fort | Military | High | 8.5 |
| 7 | Andheri Gufa | Zameen ke neeche | High | **10** |
| 8 | Pagal Khana | Gaon | High | 9.5 |
| 9 | Shamshaan Ghat | Dharmik | Medium | **10** |
| 10 | Doobi Basti | Gaon | Medium | 7.5 |
| 11 | Hawai Patti | Airstrip | Military | 3 |
| 12 | Bijli Ghar | Industrial | Medium | 6 |
| 13 | Khadan | Industrial | Medium | 5 |
| 14 | Radio Tower | Infrastructure | Low | 4 |
| 15 | Roshni Minar | Lighthouse | Low | 3 |
| 16 | Ek Pul | Bridge | Low | 7 |
| 17 | Fauji Adda | Military | Military | 5 |
| 18 | Escape Ghat | Samundar kinara | Low | 6 |

### 4.3 Test area (1 km): 3 jagahein ka poora design ready hai

**Purana Gaon** 🏚️
- 12 imaratein: 4 chhote ghar, 2 medium ghar, 1 do-manzila ghar, 2 dukaanein, kuaan, khandhar, chaar-deewari
- 40 loot points, 5 raaste (chhat wala raasta bhi)
- Ghar seedhi line mein nahi, asli gaon jaise tedhe-medhe
- **Horror:** Kuein se Chhaya niklegi. Khandhar = darr ka zone. Beech ka aangan = raat ki rasm (ritual) wali jagah

**Mandir Hill** 🛕
- 25 m oonchi pahadi pe mandir: garbhagriha, mandap, darwaza, ghanta-ghar, 2 chhote mandir, badi seedhiyan
- 20 loot points, 5 raaste, sniper ke liye best jagah
- **Horror:** Raat ko ghanti apne aap bajegi. Diye Chhaya ke paas aate hi bujh jayenge. Mandir ke andar Chhaya paida hogi

**Escape Ghat** 🛶
- Paani tak jaati seedhiyan, platform, chhatri, lakdi ka dock, naav
- 12 loot points, 4 raaste (tair ke bhi aa sakte ho)
- **Future idea:** Yahan se naav mein bhaag nikalna = ek tarah ki jeet

---

## 5. Art direction (look aur feel)

**Faisla (3 Dec 2026): Semi-Realistic.**

| Cheez | Kaisa hoga |
|---|---|
| Mood | Dark, dhundh, asli jaisa, Tumbbad film jaisa |
| Gaon | Kachchi-pakki deewarein, khaprail/phoos ki chhat, lakdi ke darwaze, toote hisse, laltein |
| Prakriti | Photo-scan wale ped, patthar, ghaas (Megascans) |
| Player | Asli insaan jaisa, Indian chehra aur kapde (kurta, jeans, jacket) |
| Chhaya | Lambi, patli, kaali parchhai, dhuein jaisa effect |
| Limit | AAA (BGMI/PUBG) jaisi quality nahi, lekin saaf, darawna aur mobile pe smooth |

**Pichli baar ki problem:** Purana Gaon ke ghar aur map soch ke hisaab se nahi bane the, aur baad mein test ke liye France ka "Eze Village" map lagaya gaya. Is baar har step ke baad screenshot dikha ke approve karwayenge.

---

## 6. Game ke andar ki cheezein

### 6.1 Weapons
| Type | Kaam |
|---|---|
| Assault Rifle | Medium range, main hathiyaar |
| SMG | Paas ki ladai, tez firing |
| Sniper | Door se |
| Shotgun | Bilkul paas se |
| Pistol | Backup |
| Grenade | Phenkne wala |
| Melee | Haath ka hathiyaar |

- Fire mode: Single, Burst, Auto
- Recoil, spread, door jaane pe damage kam hona, deewar ke paar goli, headshot
- Attachments (5 slots), mobile ke liye **aim assist**
- Character pe 5 slots: Primary, Secondary, Pistol, Melee, Throwable

### 6.2 Items aur loot
| Category | Cheezein |
|---|---|
| Ilaaj | Bandage, First Aid Kit, MedKit, Energy Drink, Painkiller |
| Armor | Helmet, Vest (level ke saath), Backpack |
| Horror items (banana baaki) | Torch, Namak, Holy Water, darr kam karne wali cheezein |
| Loot rarity | Common → Uncommon → Rare → Epic → Legendary (+ AirDrop) |

### 6.3 Safe zone
- Phase by phase chhota hota hai (har phase: wait → shrink)
- Bahar rehne pe damage, har phase mein badhta hai
- **Plan:** Raat ko zone darawni jagahon ki taraf khiskega

---

## 7. Technical detail

### 7.1 Engine aur plugins
| Cheez | Use |
|---|---|
| Enhanced Input | Keyboard, mouse, touch controls |
| Gameplay Ability System (GAS) | Health, shield, stamina, abilities |
| Epic Online Services (EOS) | Online multiplayer, matchmaking |
| Niagara | Dhuan, goli ke effects, Chhaya ka effect |
| MetaSound + Audio Modulation | Darawni awaazein |
| Water | Nadi aur samundar |
| Chaos Vehicles | Gaadiyan, naav |
| PCG | Ped-paudhe apne aap lagana |
| AI Module + Behavior Trees | Chhaya ka dimaag |
| World Partition | Bada map tukdon mein load karna |

### 7.2 Code ka structure
```
Source/StormBreaker/
├── BattleRoyale/   → AirDrop, Aircraft (plane), Knock/Revive, Minimap, Parachute, Zone
├── Character/      → Player character, Animation, Movement (sprint, prone, vault, swim)
├── Core/           → GameMode, GameState, GameInstance, PlayerController, PlayerState, AttributeSet
├── Inventory/      → Inventory, Item types, LootManager, DeathCrate
├── Environment/    → DayNight, Map data, POI marker, Bridge, Road, Spawn points,
│                     Loot spawn points, Modular building, Village generator, PCG scatter
├── Subsystems/     → Settings (graphics, audio, controls save karna)
├── UI/             → Mobile touch controls (joystick + buttons)
└── Weapon/         → WeaponBase, WeaponComponent, WeaponData, Pickup, Projectile
Source/StormBreakerServer/ → Dedicated server ke liye
```

### 7.3 Har system ka status
| System | Status |
|---|---|
| Character (chalna, sprint, crouch, prone, vault, mantle, swim, ADS camera) | ✅ Code ready |
| Weapons (hitscan, projectile, melee, grenade, recoil, attachments) | ✅ Code ready |
| Inventory, armor, ilaaj, death crate | ✅ Code ready |
| Loot manager (rarity, airdrop loot) | ✅ Code ready |
| Safe zone | ✅ Code ready |
| Plane + parachute | ✅ Code ready |
| Airdrop | ✅ Code ready |
| Knock / revive | ✅ Code ready |
| Minimap data | ✅ Code ready |
| Mobile touch controls | ✅ Code ready |
| Settings save | ✅ Code ready |
| Online session (EOS) | ✅ Code ready, ❌ EOS keys khaali hain |
| Din-raat | ✅ Code ready |
| POI, roads, bridge, spawn, loot spawn points | ✅ Code ready |
| Village generator, PCG scatter | ✅ Code ready |
| **Asli map (Andhera Dweep)** | ❌ Nahi bana |
| **Player character ka 3D model + animations** | ❌ Nahi bana |
| **Chhaya (model + AI)** | ❌ Nahi bana |
| **Darr / Sanity system** | ❌ Nahi bana |
| **Horror zones + horror events** | ❌ Nahi bana |
| **Mausam, darawni awaazein** | ❌ Nahi bana |
| **Lobby / menu screens** | ❌ Nahi bane |
| **Android pe test** | ❌ Nahi hua |

Kul **28 purani classes** (12 jaisi hain waisi chalengi, 16 mein KAALRAAT ke liye badlaav chahiye) + **18 naye systems** (10 ban chuke hain).

---

## 8. Ab tak ka kaam (history)

| Date | Phase | Kya hua |
|---|---|---|
| 15 Aug 2026 | Phase 0 | Purane "StormBreaker" battle royale code ki jaanch |
| 15 Aug 2026 | Phase 1 | Din-raat, map settings, POI system, bridge, roads, spawn points |
| 15 Aug 2026 | Phase 2 | 1 km test area: Purana Gaon, Mandir Hill, Escape Ghat ka design |
| 15 Aug 2026 | Phase 3A | Purana Gaon ke 24 modular pieces (Blender) |
| 15 Aug 2026 | Phase 3B | Purana Gaon gaon jodna (12 ghar, 233 objects) |
| 15 Aug 2026 | Phase 3C | Gaon ko Unreal mein laane ka system |
| 15 Aug 2026 | Build fix | UE 5.8 ke 18 compile errors theek, build safal |
| 16 Aug 2026 | Map | Purana Gaon map hata ke France ka Eze Village test map lagaya, PCG ped-paudhe |
| 3 Dec 2026 | Restart | Project dobara shuru. Semi-realistic look tay hua. VS 2022, Epic Launcher, UE 5.8.4, Blender install |

---

## 9. Problems aur khatre (dhyan dena zaroori)

| # | Problem | Asar | Hal |
|---|---|---|---|
| 1 | **Laptop kamzor hai** (Intel Iris Xe, koi graphics card nahi) | Editor slow, 7 km map nahi chalega | Low settings, pehle 1 km area. Aage RTX graphics card wala PC chahiye |
| 2 | **Repo PUBLIC hai** | Koi bhi code copy kar sakta hai | Private karna (owner ka faisla baaki) |
| 3 | **Eze Village (France) 3D model** kahan se aaya, pata nahi | Copyright ka khatra | Source/license confirm karo, warna hata do |
| 4 | Starting map "Lobby" set hai jo bana hi nahi | Editor khulte waqt error | Test map set karna |
| 5 | EOS keys khaali hain | Online multiplayer nahi chalega | Abhi local test, baad mein Epic Developer Portal se keys |
| 6 | Badi files bina Git LFS ke | Repo bhaari | Git LFS lagana |
| 7 | Dedicated server ke liye Unreal ka source build chahiye (~200 GB) | Is laptop pe possible nahi | Abhi listen server, baad mein cloud server |
| 8 | 50 players + 7 km map mobile pe | Bahut bhaari | Pehle chhota map + kam players, optimization baad mein |
| 9 | Kahani (lore) likhi nahi gayi | Marketing aur game ka feel kamzor | Lore document likhna |

---

## 10. Aage ka plan

### Abhi ke steps (December 2026)
| # | Kaam | Result |
|---|---|---|
| 1 | Blender + MakeHuman (MPFB) setup | Character banane ka tool ready |
| 2 | Unreal mein compile + settings fix (Lobby map, EOS, low graphics) | Project khulta hai |
| 3 | **Pehla player character** (Indian, semi-realistic, rig + animations) | Screenshot → approval |
| 4 | **Chhaya** (model + dhuan effect) | Screenshot → approval |
| 5 | **Island ki zameen** (pahadi, nadi, jungle) | Screenshot → approval |
| 6 | **Purana Gaon ke detailed ghar** | Screenshot → approval |
| 7 | Sab jod ke game chalana | Character map pe ghoomta hai |

### Uske baad
| Phase | Kaam |
|---|---|
| Horror Systems | Darr/Sanity, horror zones, horror events, Chhaya AI (behavior tree), raat mein Chhaya spawn |
| Gameplay jodna | GameMode/GameState mein horror, horror items (torch, namak, holy water), POI ke hisaab se loot |
| Baaki map | Mandir Hill, Escape Ghat, phir baaki 15 jagahein |
| UI | Lobby, menu, HUD, inventory screen, map screen |
| Multiplayer | EOS keys, matchmaking, phone se phone match |
| Android | Touch controls test, optimization, APK, Play Store |

---

## 11. Project PC pe kaise kholna hai

1. **Zaroori software:**
   - Visual Studio 2022: "Desktop development with C++" + "Game development with C++" + .NET 4.8 SDK + Windows SDK
   - Epic Games Launcher → Unreal Engine **5.8** (Android target ke saath)
   - Blender (3D models ke liye)
2. **Project download:** `git clone https://github.com/jassi2019/Game-Kalraat.git C:\Unreal\Kaalraat`
3. `StormBreaker.uproject` pe right-click → **Generate Visual Studio project files**
4. `StormBreaker.sln` kholo → **Development Editor / Win64** → Build
5. `StormBreaker.uproject` double-click karke editor kholo

---

## 12. Faisle (decision log)

| Date | Faisla |
|---|---|
| 15 Aug 2026 | Purane StormBreaker code ko KAALRAAT ka base banaya |
| 3 Dec 2026 | Naya project banane ke bajaye **KAALRAAT pe hi kaam** jaari |
| 3 Dec 2026 | Map aur character **khud banayenge** (Blender + Unreal), bahar se nahi |
| 3 Dec 2026 | Look: **Semi-Realistic** (Tumbbad jaisa) |
| 3 Dec 2026 | Saara code aur docs **GitHub pe**. PC pe sirf working copy |

---

## 13. Shabdkosh (naye shabdon ka matlab)

| Shabd | Matlab |
|---|---|
| POI | Point of Interest, map pe naam wali jagah jahan loot aur ladai hoti hai |
| Loot | Zameen pe pada saamaan (gun, goli, ilaaj) |
| Safe zone | Gol ghera jo chhota hota jata hai, bahar rehne pe damage |
| C++ / Blueprint | Unreal mein code likhne ke do tarike: C++ (text code), Blueprint (dabbe jodkar) |
| Replication | Multiplayer mein ek player ki cheez sab players ko dikhana |
| Listen server | Ek player ka phone/PC hi server ban jata hai |
| Dedicated server | Alag computer jo sirf game chalata hai, players nahi |
| Rig | 3D character ke andar ka haddi-dhaancha, jisse wo hilta hai |
| Retarget | Ek character ki animation doosre character pe lagana |
| World Partition | Bada map chhote tukdon mein, sirf paas wala hissa load hota hai |
| PCG | Procedural generation, ped-paudhe/patthar code se apne aap lagana |
| Megascans | Asli duniya se photo-scan kiye free 3D models (ped, patthar) |
| APK | Android app ki install file |
| LFS | Git Large File Storage, badi files GitHub pe rakhne ka tarika |
