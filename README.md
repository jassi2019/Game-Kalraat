# KAALRAAT — Horror Survival Battle Royale

> Built on Unreal Engine 5.8 | Windows + Android

## Game Concept

KAALRAAT is a **horror survival Battle Royale** set on **ANDHERA DWEEP** — a cursed 7km x 7km island with 18 Points of Interest, a central river, and the supernatural threat of **Chhaya** entities that emerge at night.

## Core Features

- **50-Player Battle Royale** with shrinking safe zone
- **Day/Night Cycle** — night brings horror, Chhaya, and fear
- **Chhaya** — Supernatural AI enemies active during night
- **Fear/Sanity System** — Horror affects player movement, vision, and audio
- **18 POIs** across jungle, swamp, ruins, and villages
- **Central River** with **EK PUL** as the major bridge crossing
- **Dynamic Horror Events** — audio scares, visual distortions, environmental changes
- **Dynamic Weather** — fog, rain, storms tied to horror intensity
- **Tiered Loot System** — Common to Legendary + AirDrop tier
- **Full Weapon System** — AR, SMG, Sniper, Shotgun, Pistol, Grenade, Melee
- **Horror Items** — torch, salt, holy water for Chhaya defense
- **Mobile + PC** cross-platform support

## Map: ANDHERA DWEEP

- **Size:** 7km x 7km
- **Terrain:** Jungle, swamp, rocky highlands, riverbanks
- **Central River** dividing the island
- **EK PUL** — the only major bridge crossing
- **18 POIs** with varying loot tiers and horror intensity

## Tech Stack

| Component | Technology |
|---|---|
| Engine | Unreal Engine 5.8 |
| Language | C++ + Blueprints |
| Input | Enhanced Input System |
| Abilities | Gameplay Ability System (GAS) |
| Online | Epic Online Services (EOS) |
| VFX | Niagara |
| Audio | MetaSound + Audio Modulation |
| Water | Water Plugin |
| Vehicles | Chaos Vehicles |
| Navigation | Navigation System |
| AI | AI Module + Behavior Trees |
| Platforms | Windows, Android |
| Server | Dedicated Server support |

## Project Structure

```
Source/StormBreaker/
├── BattleRoyale/     — AirDrop, Aircraft, Knock/Revive, Minimap, Parachute, Zone
├── Character/        — CharacterBase, AnimInstance, MovementComponent
├── Core/             — GameMode, GameState, GameInstance, PlayerController, PlayerState, AttributeSet
├── Inventory/        — InventoryComponent, InventoryTypes, LootManager, DeathCrate
├── Environment/      — DayNightCycle, MapDefinition, POIMarker, BridgeBase, RoadSpline, PlayerSpawnPoint
├── Subsystems/       — SettingsSubsystem
├── UI/               — MobileTouchWidget
└── Weapon/           — WeaponBase, WeaponComponent, WeaponDataAsset, WeaponPickup, ProjectileBase, WeaponTypes
```

## Development Phases

| Phase | Name | Status |
|---|---|---|
| Phase 0 | Project Audit | COMPLETE |
| Phase 1 | World Foundation (Map, Terrain, River, Roads, Day/Night) | COMPLETE (C++ — UE Editor map pending) |
| Phase 2 | 1km Vertical Slice (Purana Gaon, Mandir Hill, Escape Ghat) | COMPLETE (C++ + Layouts — UE Editor + Blender pending) |
| Phase 3A | Purana Gaon Modular Kit (Blender scripts + specs) | COMPLETE |
| Phase 3B | Purana Gaon Village Assembly (233 objects, 12 buildings) | COMPLETE |
| Phase 3C | Purana Gaon UE 5.8 Integration (spawner, loot, materials) | COMPLETE (C++ + Data — UE Editor manual) |
| Phase 3 | Horror Systems (Fear, Horror Zones, Chhaya AI) | PENDING |
| Phase 4 | Gameplay Integration (Modify existing systems for KAALRAAT) | PENDING |
| Phase 5 | Optimization (World Partition, Nanite, Lumen, HLOD, Mobile) | PENDING |

## Existing Systems (28 C++ Classes)

- 12 classes reusable as-is
- 16 classes need modification for KAALRAAT
- 0 classes need replacement
- 18 new systems to be created (10 done in Phase 1+2)

## Documentation

- [Phase 0 — Project Audit](Docs/PHASE-0-AUDIT.md)
- [Phase 1 — World Foundation](Docs/PHASE-1-WORLD-FOUNDATION.md)
- [Phase 2 — Vertical Slice](Docs/PHASE-2-VERTICAL-SLICE.md)
- [Blender Asset List (95 assets)](Docs/Phase2_Blender_Asset_List.md)
- [Vertical Slice Layout](Docs/Phase2_VerticalSlice_Layout.md)
- [POI: Purana Gaon](Docs/POI_PuranaGaon.md)
- [POI: Mandir Hill](Docs/POI_MandirHill.md)
- [POI: Escape Ghat](Docs/POI_EscapeGhat.md)
- [Phase 3A — Purana Gaon Modular Kit](Docs/Phase3A_PuranaGaon_ModularKit.md)
- [Blender Pipeline Guide](Assets/Blender/README.md)
- [Phase 3B — Purana Gaon Assembly](Docs/Phase3B_PuranaGaon_Assembly.md)
- [Phase 3C — UE Integration](Docs/Phase3C_PuranaGaon_UnrealIntegration.md)

## Repository

- **Source of truth:** This GitHub repo
- **All documentation, code, and design** lives here
- **Every change is committed** — no local-only work
