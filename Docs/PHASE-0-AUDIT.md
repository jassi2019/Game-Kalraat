# KAALRAAT — Phase 0: Project Audit Report

**Date:** 2026-08-15
**Status:** COMPLETE
**Base Project:** StormBreaker (UE 5.8 Battle Royale)

---

## 1. Engine

| Item | Value |
|---|---|
| Engine | Unreal Engine 5.8 |
| Project Name | StormBreaker |
| Description | Battle Royale Game |
| Build Settings | BuildSettingsVersion.V5, IncludeOrderVersion.Latest |
| Target Platforms | Windows, Android |
| Build Targets | Game (Client), Editor, Dedicated Server |
| PCH Mode | UseExplicitOrSharedPCHs, IWYU Full |

### Module Dependencies

**Public:** Core, CoreUObject, Engine, InputCore, EnhancedInput, GameplayAbilities, GameplayTags, GameplayTasks, UMG, SlateCore, Slate, Niagara, PhysicsCore, ChaosVehicles, NavigationSystem, AIModule, OnlineSubsystem, OnlineSubsystemUtils, NetCore

**Private:** OnlineSubsystemEOS, Http, Json, JsonUtilities

### Enabled Plugins

EnhancedInput, GameplayAbilities, OnlineSubsystemEOS, OnlineSubsystem, Niagara, Water, ChaosVehiclesPlugin, AudioModulation, Metasound, NavigationSystem

---

## 2. Project Structure

### Source Modules

```
Source/
├── StormBreaker/                  — Main game module (Runtime)
│   ├── BattleRoyale/              — 6 files
│   │   ├── SBAirDrop (.h/.cpp)
│   │   ├── SBAircraftSystem (.h/.cpp)
│   │   ├── SBKnockReviveComponent (.h/.cpp)
│   │   ├── SBMinimapDataComponent (.h/.cpp)
│   │   ├── SBParachuteComponent (.h/.cpp)
│   │   └── SBZoneManager (.h/.cpp)
│   ├── Character/                 — 3 files
│   │   ├── SBCharacterBase (.h/.cpp)
│   │   ├── SBCharacterAnimInstance (.h/.cpp)
│   │   └── SBCharacterMovementComponent (.h/.cpp)
│   ├── Core/                      — 7 files
│   │   ├── SBAttributeSet (.h/.cpp)
│   │   ├── SBBattleRoyaleGameMode (.h/.cpp)
│   │   ├── SBBattleRoyaleGameState (.h/.cpp)
│   │   ├── SBGameInstance (.h/.cpp)
│   │   ├── SBGameModeBase (.h/.cpp)
│   │   ├── SBPlayerController (.h/.cpp)
│   │   └── SBPlayerState (.h/.cpp)
│   ├── Inventory/                 — 4 files
│   │   ├── SBDeathCrate (.h/.cpp)
│   │   ├── SBInventoryComponent (.h/.cpp)
│   │   ├── SBInventoryTypes (.h/.cpp)
│   │   └── SBLootManager (.h/.cpp)
│   ├── Subsystems/                — 1 file
│   │   └── SBSettingsSubsystem (.h/.cpp)
│   ├── UI/                        — 1 file
│   │   └── SBMobileTouchWidget (.h/.cpp)
│   └── Weapon/                    — 6 files
│       ├── SBProjectileBase (.h/.cpp)
│       ├── SBWeaponBase (.h/.cpp)
│       ├── SBWeaponComponent (.h/.cpp)
│       ├── SBWeaponDataAsset (.h)
│       ├── SBWeaponPickup (.h/.cpp)
│       └── SBWeaponTypes (.h)
├── StormBreakerServer/            — Dedicated server module
├── StormBreaker.Target.cs         — Game target
├── StormBreakerEditor.Target.cs   — Editor target
└── StormBreakerServer.Target.cs   — Server target
```

### Content Structure

```
Content/
├── Audio/          (Character, Environment, Music, UI, Weapons) — EMPTY
├── BattleRoyale/   (Blueprints, DataTables) — EMPTY
├── Characters/     (Bot, Player — Animations/Blueprints/Meshes/Textures) — EMPTY
├── DataTables/     — EMPTY
├── Effects/        (Materials, Niagara/Environment/Explosion/Impact/Muzzle) — EMPTY
├── Environment/    (Buildings, Foliage, Props, Terrain) — EMPTY
├── Input/          — EMPTY
├── Loot/           (Blueprints, DataTables) — EMPTY
├── Maps/           (Lobby, MainMap, TestMap) — .gitkeep ONLY, NO .umap files
├── UI/             (Common, HUD, Inventory, Lobby, Store) — EMPTY
├── Vehicles/       (Boat, Car, Motorcycle) — EMPTY
└── Weapons/        (AssaultRifle, Grenade, Melee, Pistol, SMG, Shared, Shotgun, Sniper) — EMPTY
```

### Config Files

- `DefaultEngine.ini` — Collision profiles (Bullet, Projectile, Interaction), EOS online subsystem, physics settings
- `DefaultGame.ini` — Packaging settings, cook paths, project identity
- `DefaultInput.ini` — Enhanced Input settings, mouse capture
- `DefaultScalability.ini` — Mobile-first 4-tier scalability (Shadow, ViewDistance, Texture, Effects)

---

## 3. Existing C++ Classes — Full Analysis

### CORE (7 classes)

#### ASBGameModeBase
- **Purpose:** Base game mode for lobby/menus
- **Parent:** AGameModeBase
- **Can Reuse:** YES
- **Needs Modification:** NO
- **Reason:** Simple base class, use as-is for non-gameplay maps

#### ASBBattleRoyaleGameMode
- **Purpose:** Server-authoritative match controller. Match phases: WaitingForPlayers → WarmUp → PlanePhase → InProgress → EndGame. Handles player spawning, zone shrink, air drops, win condition, bot spawning.
- **Parent:** AGameMode
- **Key Features:** MaxPlayersPerMatch (100), MinPlayersToStart (2), WarmUpDuration (60s), TeamSize (4), bot support
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs KAALRAAT-specific: Chhaya spawning triggers, horror event dispatching, day/night cycle hooks, 50-player cap, ANDHERA DWEEP map awareness

#### ASBBattleRoyaleGameState
- **Purpose:** Replicated state visible to all clients. Holds zone data, alive count, match phase, match timer.
- **Parent:** AGameState
- **Key Features:** FSBZoneData struct, match elapsed time, zone shrink updates
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs horror state replication, day/night cycle data, Chhaya alert state broadcasting

#### USBGameInstance
- **Purpose:** Persists across map travel. Owns EOS online session lifecycle, player identity, quality presets.
- **Parent:** UGameInstance
- **Key Features:** HostSession, FindAndJoinSession, DestroyCurrentSession, quality preset application
- **Can Reuse:** YES
- **Needs Modification:** NO
- **Reason:** Solid online foundation, works as-is

#### ASBPlayerController
- **Purpose:** Enhanced Input binding, HUD management, mobile touch widget, spectating, kill feed RPCs.
- **Parent:** APlayerController
- **Key Features:** DefaultMappingContext, mobile widget creation, ShowMatchHUD/ShowInventoryUI/ShowMapUI, Client_OnMatchEnd, Client_ShowKillFeed
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs horror HUD triggers, ANDHERA DWEEP map UI, Chhaya proximity warning notifications

#### ASBPlayerState
- **Purpose:** Per-player replicated state. Owns GAS AbilitySystemComponent + AttributeSet. Tracks kills/assists/damage, team ID, player status.
- **Parent:** APlayerState + IAbilitySystemInterface
- **Key Features:** ESBPlayerStatus (Alive/Downed/Dead/Spectating), team system
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs horror-related stats tracking (Chhaya encounters, survival time at night)

#### USBAttributeSet
- **Purpose:** GAS attributes — Health, MaxHealth, Shield, MaxShield, Stamina, MaxStamina, IncomingDamage, IncomingHealing
- **Parent:** UAttributeSet
- **Key Features:** Standard ATTRIBUTE_ACCESSORS macros, clamping in PreAttributeChange, damage pipeline in PostGameplayEffectExecute
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs Fear/Sanity attribute for horror mechanics

---

### CHARACTER (3 classes)

#### ASBCharacterBase
- **Purpose:** Full playable character. TPS camera with ADS transition. Enhanced Input (Move/Look/Jump/Sprint/Crouch/Prone/ADS/Interact/Fire/Reload/WeaponSlots). GAS integration. All 5 components: WeaponComponent, InventoryComponent, KnockReviveComponent, ParachuteComponent, MinimapDataComponent.
- **Parent:** ACharacter + IAbilitySystemInterface
- **Key Features:** ESBStance (Standing/Crouching/Prone), spring arm + camera, ADS FOV transition, full input binding
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs river swimming support, horror state reactions (fear camera shake/effects), Chhaya interaction responses

#### USBCharacterAnimInstance
- **Purpose:** AnimBP driver. Updates every frame: speed, direction, aim pitch/yaw, velocity, acceleration, lean, foot IK. Movement states: moving, in air, falling, sprinting, crouching, proning, aiming, mantling, vaulting, swimming, on ground. Weapon states: has weapon, firing, reloading, equipping.
- **Parent:** UAnimInstance
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs horror/fear animation states, Chhaya encounter reactions

#### USBCharacterMovementComponent
- **Purpose:** Extended CMC with Sprint (stamina drain), Prone (custom collision), Mantle/Vault (trace-based detection), enhanced Swimming, ADS speed reduction. Full network prediction via FSBSavedMove extension.
- **Parent:** UCharacterMovementComponent
- **Key Features:** SprintSpeed (800), ProneSpeed (100), MaxVaultHeight (100), MaxMantleHeight (250), WalkSpeed (250), RunSpeed (500), CrouchSpeed (200), SwimSpeed (300), ADSSpeed (200)
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs river swimming tuning, fear-based movement speed penalties, terrain-specific speed modifiers for ANDHERA DWEEP biomes

---

### BATTLE ROYALE (6 classes)

#### ASBAircraftSystem
- **Purpose:** Aircraft flying across map at match start. Random flight path generation. Player jump + auto-eject at path end. Server-authoritative, fully replicated.
- **Parent:** AActor
- **Key Features:** FlightSpeed (5000), FlightAltitude (15000), PathOvershoot (2000), OnPlayerJumped delegate
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs ANDHERA DWEEP map bounds (7km x 7km), flight path should consider river/terrain

#### ASBAirDrop
- **Purpose:** Crate with high-tier loot. Falls from altitude with smoke trail VFX. States: Flying → Dropping → Landed. Interaction-based looting.
- **Parent:** AActor
- **Key Features:** DropSpeed (500), DropAltitude (15000), Niagara smoke trail
- **Can Reuse:** YES
- **Needs Modification:** NO
- **Reason:** Generic enough for KAALRAAT

#### USBKnockReviveComponent
- **Purpose:** Full knock/bleed-out/revive/death lifecycle. Alive → Knocked → (revive/bleed out) → Dead → Spectator. Death crate spawning. Solo mode instant-death toggle.
- **Parent:** UActorComponent
- **Key Features:** BleedOutDuration (90s), ReviveDuration (10s), KnockedMoveSpeed (50), HealthAfterRevive (30), bEnableKnockSystem toggle
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs Chhaya-kill special death type, horror zone death modifiers (faster bleed in horror zones)

#### USBMinimapDataComponent
- **Purpose:** Minimap/compass data provider. Marker types: Player, Teammate, Vehicle, AirDrop, DeathCrate, SafeZone, BlueZone, AircraftPath, PingLocation. Polled each frame by minimap widget.
- **Parent:** UActorComponent
- **Key Features:** MarkerUpdateRate (0.1s), TeammateVisibleRange (50000), compass heading, ping system
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs horror zone markers, POI markers for 18 locations, Chhaya proximity indicators, EK PUL marker

#### USBParachuteComponent
- **Purpose:** Free-fall → deployed → landed. Steering input, auto-deploy at altitude threshold, wind, landing detection. Fully replicated.
- **Parent:** UActorComponent
- **Key Features:** FreeFallSpeed (5000), ParachuteDescendSpeed (800), SteeringSpeed (120), AutoDeployAltitude (500), WindStrength (200)
- **Can Reuse:** YES
- **Needs Modification:** NO
- **Reason:** Works as-is

#### ASBZoneManager
- **Purpose:** Configurable phase-based shrinking safe zone. Phase table with radius multiplier, wait/shrink durations, DPS, center shift. Replicated to all clients.
- **Parent:** AActor
- **Key Features:** FSBZonePhase array, random center shifting, IsLocationInSafeZone query, zone damage application
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs horror-aware zone behavior (zone pushes toward horror areas at night, modified Chhaya damage zones)

---

### INVENTORY (4 classes)

#### SBInventoryTypes (header only)
- **Purpose:** Complete type system. Enums: ESBItemCategory (7 types), ESBArmorSlot/Level, ESBConsumableType (6 types), ESBAttachmentSlot (5 types), ESBLootRarity (6 tiers), ESBPlayerLifeState. Structs: FSBItemDefinition (DataTable row with conditional properties), FSBInventoryItem, FSBEquipmentState (helmet/vest/backpack with durability), FSBLootTableEntry, FSBBoostState (regen + speed tiers).
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs horror item categories (torch, salt, holy water), fear-reducing consumable types

#### USBInventoryComponent
- **Purpose:** Full backpack system. Add/remove/move/drop items. Equipment (helmet/vest/backpack) with armor absorption. Consumable use with timer. Boost system with health regen tiers. Auto-loot settings. Death crate collection. Server-authoritative with client prediction.
- **Parent:** UActorComponent
- **Key Features:** BaseCapacity (200), weight system, armor damage reduction, 4 auto-loot toggles
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs horror item equip slots (torch), horror consumable logic

#### USBLootManager
- **Purpose:** World subsystem for loot table queries. Random loot generation for buildings and air drops. Weighted item rolling.
- **Parent:** UWorldSubsystem
- **Key Features:** DefaultLootTable, AirDropLootTable, MinBuildingLoot (2), MaxBuildingLoot (5), AirDropItemCount (4)
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs POI-specific loot tables, horror zone loot modifiers, tier-based distribution for ANDHERA DWEEP

#### ASBDeathCrate
- **Purpose:** Spawned on player death. Contains all inventory items. Interaction-based looting. LifeSpan 300s. Fully replicated.
- **Parent:** AActor
- **Can Reuse:** YES
- **Needs Modification:** NO
- **Reason:** Works as-is

---

### WEAPON (6 classes)

#### SBWeaponTypes (header only)
- **Purpose:** Complete weapon type system. Enums: ESBWeaponType (7), ESBFireMode (3), ESBDamageType (2), ESBWeaponSlot (5), ESBWeaponState (6), ESBAmmoType (8), ESBSurfaceType (8). Structs: FSBRecoilData (with pattern array, stance multipliers), FSBSpreadData (hip/ADS/moving/airborne), FSBDamageData (falloff, penetration, headshots), FSBProjectileData, FSBAttachmentModifier (8 modifiers), FSBHitResult (net-quantized), FSBFireEvent.
- **Can Reuse:** YES
- **Needs Modification:** NO
- **Reason:** Comprehensive weapon type system, works as-is for KAALRAAT

#### ASBWeaponBase
- **Purpose:** Full weapon actor. Data-driven via USBWeaponDataAsset. Hitscan + projectile + melee + grenade fire modes. Reload, recoil patterns, spread recovery, ADS, fire modes (single/burst/auto), bullet penetration, damage falloff, attachment modifier stacking, aim assist (mobile). Server-authoritative with multicast VFX RPCs.
- **Parent:** AActor
- **Can Reuse:** YES
- **Needs Modification:** NO
- **Reason:** Extremely complete weapon system, works as-is

#### USBWeaponComponent
- **Purpose:** Weapon inventory on character. 5 weapon slots (Primary/Secondary/Sidearm/Melee/Throwable). Switching, pickup, drop, input routing, shared ammo pool per type. Replicated.
- **Parent:** UActorComponent
- **Can Reuse:** YES
- **Needs Modification:** NO
- **Reason:** Works as-is

#### USBWeaponDataAsset
- **Purpose:** Primary Data Asset defining all weapon properties. Identity, combat (fire rate, pellets, damage, recoil, spread, projectile), magazine, ADS, timing, melee config, grenade config, visuals (mesh, VFX sockets, Niagara systems), audio (6 sound slots), animations (7 montage slots), attachment slots, aim assist (mobile).
- **Parent:** UPrimaryDataAsset
- **Can Reuse:** YES
- **Needs Modification:** NO
- **Reason:** Data-driven design perfect for adding KAALRAAT weapons via content

#### ASBWeaponPickup
- **Purpose:** World pickup actor. Interaction sphere overlap. Bobbing animation. Replicated weapon data + stored ammo.
- **Parent:** AActor
- **Can Reuse:** YES
- **Needs Modification:** NO
- **Reason:** Works as-is

#### ASBProjectileBase
- **Purpose:** Physics-based projectile. UProjectileMovementComponent for trajectory with gravity. Direct + radial damage. Trail/impact VFX + sound. Server-authoritative.
- **Parent:** AActor
- **Can Reuse:** YES
- **Needs Modification:** NO
- **Reason:** Works as-is

---

### UI & SUBSYSTEMS (2 classes)

#### USBMobileTouchWidget
- **Purpose:** Mobile touch input. Virtual joysticks (movement + look). Action buttons: Fire, ADS, Jump, Crouch, Prone, Sprint, Reload, Interact. Configurable deadzone, radius, sensitivity.
- **Parent:** UUserWidget
- **Can Reuse:** YES
- **Needs Modification:** YES
- **Reason:** Needs horror-specific buttons (torch toggle, Chhaya defense action)

#### USBSettingsSubsystem
- **Purpose:** SaveGame persistence. Graphics (quality preset 0-3, FPS limit, render scale, shadows, AA, post-process). Audio (master/SFX/music/voice volumes). Controls (mouse sens, ADS sens, invert Y, gyroscope).
- **Parent:** UGameInstanceSubsystem
- **Can Reuse:** YES
- **Needs Modification:** NO
- **Reason:** Works as-is

---

## 4. Existing Map Systems

| System | Status | Details |
|---|---|---|
| Landscape | NOT PRESENT | No .umap files exist. Maps/ folders contain only .gitkeep |
| World Partition | NOT CONFIGURED | No World Partition settings in DefaultEngine.ini |
| Procedural Map Gen | NOT PRESENT | No procedural generation systems |
| Map Configurator | NOT PRESENT | No map configuration system |
| POI System | NOT PRESENT | No POI classes or data |
| Spawn System | PARTIAL | ChoosePlayerStart_Implementation in GameMode, no spawn point actors |
| Navigation | PLUGIN ENABLED | NavigationSystem plugin enabled, AIModule dependency, no NavMesh config |
| Foliage System | NOT PRESENT | Content/Environment/Foliage exists but empty |
| Environment Gen | NOT PRESENT | No environment generation systems |
| Streaming | NOT CONFIGURED | No level streaming setup |

---

## 5. Existing Optimization

| System | Status | Details |
|---|---|---|
| Nanite | NOT CONFIGURED | No settings in DefaultEngine.ini |
| Lumen | NOT CONFIGURED | No global illumination settings |
| HLOD | NOT CONFIGURED | No HLOD settings |
| LOD | PARTIAL | r.SkeletalMeshLODBias in DefaultScalability.ini (4 tiers) |
| World Partition | NOT CONFIGURED | — |
| Foliage Instancing | NOT CONFIGURED | — |
| Mobile Scalability | CONFIGURED | 4-tier Shadow, ViewDistance, Texture, Effects quality |
| Texture Settings | CONFIGURED | Mip bias + anisotropy per quality tier |
| Rendering Settings | PARTIAL | Shadow cascades, particle complexity, Niagara quality per tier |
| Android Optimization | PARTIAL | bCompileForSize = true |

---

## 6. Summary

| System | Status |
|---|---|
| ENGINE VERSION | UE 5.8 |
| MAP SYSTEM | NOT PRESENT — No maps exist |
| WORLD PARTITION | NOT CONFIGURED |
| LANDSCAPE | NOT PRESENT |
| NAVIGATION | PLUGIN ONLY — enabled, no NavMesh |
| AI | MODULE ONLY — dependency present, no AI classes |
| SPAWNING | PARTIAL — GameMode override, no spawn point actors |
| LOOT | COMPLETE — LootManager, LootTables, ItemDefinitions, rarity tiers |
| DAY/NIGHT | NOT PRESENT |
| ZONE | COMPLETE — SBZoneManager with configurable phases |
| OPTIMIZATION | PARTIAL — Mobile scalability configured, no Nanite/Lumen/HLOD |

**TOTAL EXISTING CLASSES: 28**
**REUSABLE AS-IS: 12**
**REUSABLE WITH MODIFICATION: 16**
**NEEDS REPLACEMENT: 0**
**NEW SYSTEMS REQUIRED: 18**

---

## 7. Missing Systems for KAALRAAT

| # | System | Purpose |
|---|---|---|
| 1 | ANDHERA DWEEP World Setup | 7km x 7km landscape, World Partition, level streaming |
| 2 | Terrain System | Landscape material, heightmap, biome layers (jungle, swamp, rocky, riverbank) |
| 3 | River System | Central river via Water plugin, flow, swimming zones |
| 4 | EK PUL (Bridge) | Major river crossing POI |
| 5 | POI Manager | 18 POI definitions, data-driven placement, loot tier association |
| 6 | POI Data Asset | Per-POI config: name, bounds, loot tier, horror intensity, spawn density |
| 7 | Day/Night Cycle | Directional light + sky atmosphere, time-of-day replication |
| 8 | Chhaya AI System | Supernatural enemy AI — behavior tree, sensing, attack patterns |
| 9 | Chhaya Character | AI character class for Chhaya entities |
| 10 | Horror Zone Manager | Dynamic horror zones — trigger volumes, intensity levels |
| 11 | Horror Event System | Dynamic events — audio scares, visual distortions, environmental changes |
| 12 | Fear/Sanity System | Player fear attribute, movement/vision/audio effects, recovery |
| 13 | Spawn Point Actor | Data-driven spawn locations for ANDHERA DWEEP |
| 14 | Loot Spawn Point | World-placed loot spawn with POI/tier association |
| 15 | Road/Path System | Road network connecting POIs |
| 16 | Foliage Manager | Procedural foliage for jungle/forest, instanced rendering |
| 17 | Weather System | Dynamic weather (fog, rain, storms) tied to horror intensity |
| 18 | Audio Ambience Manager | Environmental + horror audio layers, 3D spatial zones |

---

## 8. Recommended Implementation Order

### Phase 1: World Foundation
1. Day/Night Cycle System
2. ANDHERA DWEEP Map Setup (7km x 7km landscape, World Partition)
3. Terrain System (landscape materials, heightmap, biome layers)
4. River System (Water plugin integration)
5. EK PUL Bridge
6. Road/Path Network

### Phase 2: POI & Environment
7. POI Data Asset + POI Manager (18 POI definitions)
8. Spawn Point Actors (player + loot spawn locations)
9. Loot Spawn Points (POI-tier-based distribution)
10. Foliage System (procedural placement)
11. Weather System
12. Audio Ambience Manager

### Phase 3: Horror Systems
13. Fear/Sanity Attribute (extend USBAttributeSet)
14. Horror Zone Manager
15. Horror Event System
16. Chhaya AI Character + Behavior Tree
17. Chhaya Spawning Integration (GameMode hooks, night activation)

### Phase 4: Gameplay Integration
18. Modify GameMode/GameState for KAALRAAT flow
19. Modify Character/Movement for horror reactions + river swimming
20. Modify Inventory/Loot for horror items + POI-specific tables
21. Modify Zone for horror-aware shrinking
22. Modify Minimap for POI/horror markers
23. Modify Mobile Touch Widget for horror actions

### Phase 5: Optimization
24. World Partition configuration for 7km x 7km
25. Nanite for environment meshes
26. Lumen or baked lighting with day/night
27. HLOD for distant POIs
28. Foliage instancing + culling
29. Level streaming for POI interiors
30. Mobile performance profiling + scalability tuning
