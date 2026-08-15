# UE 5.8 Build Fix Report

**Date:** 2026-08-15
**Result:** BUILD SUCCEEDED
**Target:** StormBreakerEditor Win64 Development
**Build Time:** 302 seconds
**Errors:** 0
**Warnings:** Engine deprecation warnings only (not in project code)

---

## Issues Fixed

### 1. BuildSettingsVersion V5 → V7
**Files:** StormBreaker.Target.cs, StormBreakerEditor.Target.cs, StormBreakerServer.Target.cs
**Error:** Editor target property mismatch with shared UnrealEditor build environment
**Fix:** Updated `DefaultBuildSettings = BuildSettingsVersion.V7` in all 3 targets

### 2. NavigationSystem plugin not found
**File:** StormBreaker.uproject
**Error:** `Unable to find plugin 'NavigationSystem'`
**Fix:** Removed from Plugins list — NavigationSystem is a core engine module in UE 5.8, not a plugin

### 3. bCompileForSize deprecated
**File:** StormBreaker.Target.cs
**Error:** `'bCompileForSize' is obsolete`
**Fix:** Changed to `OptimizationLevel = OptimizationMode.Size`

### 4. Http module name case-sensitive
**File:** StormBreaker.Build.cs
**Error:** `Module 'Http' has incorrect text case. Did you mean 'HTTP'?`
**Fix:** Changed `"Http"` to `"HTTP"`

### 5. Include paths not configured
**File:** StormBreaker.Build.cs
**Error:** `Cannot open include file: 'Inventory/SBInventoryTypes.h'`
**Fix:** Added `PublicIncludePaths.Add(ModuleDirectory)` and `PrivateIncludePaths.Add(ModuleDirectory)`

### 6. UHT: UFUNCTION returning pointer to USTRUCT
**File:** SBMapDefinition.h:119
**Error:** `Inappropriate '*' on variable of type 'FSBPOIDefinition'`
**Fix:** Removed `UFUNCTION` macro — plain C++ method

### 7. UHT: IsActive() name collision with UActorComponent
**File:** SBParachuteComponent.h:55
**Error:** `Override of UFUNCTION 'IsActive' in parent 'UActorComponent'`
**Fix:** Renamed to `IsParachuteActive()`

### 8. TObjectPtr no default constructor (UE 5.8)
**Files:** ALL headers with TObjectPtr members (~90 fields across 25 files)
**Error:** `'TObjectPtr': no appropriate default constructor available`
**Fix:** Added `= nullptr` to all `TObjectPtr` member declarations

### 9. TObjectPtr cannot use forward-declared types (UE 5.8)
**Files:** SBAirDrop.h, SBProjectileBase.h, SBWeaponDataAsset.h
**Error:** `'UNiagaraSystem' is not a valid template type argument`
**Fix:** Replaced `class UNiagaraSystem;` forward declaration with `#include "NiagaraSystem.h"`

### 10. bUsedAsAtmosphereSunLight removed
**File:** SBDayNightCycle.cpp:32
**Error:** `'bUsedAsAtmosphereSunLight': is not a member of 'UDirectionalLightComponent'`
**Fix:** Removed the line (SetAtmosphereSunLight(true) already handles it)

### 11. FDamageEvent moved to separate header
**File:** SBZoneManager.cpp
**Error:** `'DamageEvent' uses undefined struct 'FDamageEvent'`
**Fix:** Added `#include "Engine/DamageEvents.h"`

### 12. SEARCH_PRESENCE removed from UE 5.8
**File:** SBGameInstance.cpp:96
**Error:** `'SEARCH_PRESENCE': undeclared identifier`
**Fix:** Replaced with `FName(TEXT("PRESENCESEARCH"))`

### 13. SETTING_MAPNAME moved
**File:** SBGameInstance.cpp:63
**Error:** `'SETTING_MAPNAME': undeclared identifier`
**Fix:** Added `#include "Online/OnlineSessionNames.h"`

### 14. Missing include for SBWeaponBase
**File:** SBWeaponPickup.cpp
**Error:** `use of undefined type 'ASBWeaponBase'`
**Fix:** Added `#include "Weapon/SBWeaponBase.h"`

### 15. Missing include for ESBBuildingType
**File:** SBVillageSpawner.h
**Error:** `'ESBBuildingType': unknown override specifier`
**Fix:** Added `#include "Environment/SBModularBuilding.h"`

### 16. SpawnSystemAttached API change (Niagara)
**File:** SBAirDrop.cpp:72
**Error:** Argument mismatch for SpawnSystemAttached
**Fix:** Added `.Get()` on TObjectPtr and updated parameter list

### 17. Ambiguous ternary with TSubclassOf
**File:** SBKnockReviveComponent.cpp:298
**Error:** `result type of conditional expression is ambiguous`
**Fix:** Explicit `TSubclassOf<ASBDeathCrate>(ASBDeathCrate::StaticClass())`

### 18. Deprecated API updates (warnings → future errors)
**Files:** SBCharacterBase.cpp, SBCharacterMovementComponent.cpp/h, SBPlayerState.cpp, SBDeathCrate.cpp, SBWeaponPickup.cpp
- `NetUpdateFrequency` → `SetNetUpdateFrequency()`
- `MinNetUpdateFrequency` → `SetMinNetUpdateFrequency()`
- `CrouchedHalfHeight` → `SetCrouchedHalfHeight()`
- `NetCullDistanceSquared` → `SetNetCullDistanceSquared()`
- `DoJump(bool)` → `DoJump(bool, float)`

---

## Files Modified

| File | Changes |
|---|---|
| StormBreaker.uproject | Removed NavigationSystem plugin |
| Source/StormBreaker.Target.cs | V5→V7 |
| Source/StormBreakerEditor.Target.cs | V5→V7 |
| Source/StormBreakerServer.Target.cs | V5→V7 |
| Source/StormBreaker/StormBreaker.Build.cs | HTTP case, include paths |
| Source/StormBreaker/BattleRoyale/SBAirDrop.h | NiagaraSystem include, TObjectPtr init |
| Source/StormBreaker/BattleRoyale/SBAirDrop.cpp | TObjectPtr .Get(), include |
| Source/StormBreaker/BattleRoyale/SBKnockReviveComponent.cpp | TSubclassOf cast |
| Source/StormBreaker/BattleRoyale/SBParachuteComponent.h | IsActive→IsParachuteActive |
| Source/StormBreaker/BattleRoyale/SBZoneManager.cpp | DamageEvents include |
| Source/StormBreaker/Character/SBCharacterBase.cpp | Deprecated setters |
| Source/StormBreaker/Character/SBCharacterMovementComponent.cpp | Deprecated setters, DoJump |
| Source/StormBreaker/Character/SBCharacterMovementComponent.h | DoJump signature |
| Source/StormBreaker/Core/SBGameInstance.cpp | OnlineSessionNames include, SEARCH_PRESENCE |
| Source/StormBreaker/Core/SBPlayerState.cpp | Deprecated setter |
| Source/StormBreaker/Environment/SBDayNightCycle.cpp | Removed bUsedAsAtmosphereSunLight |
| Source/StormBreaker/Environment/SBMapDefinition.h | Removed UFUNCTION on FindPOI |
| Source/StormBreaker/Environment/SBVillageSpawner.h | Added SBModularBuilding include |
| Source/StormBreaker/Inventory/SBDeathCrate.cpp | Deprecated setter |
| Source/StormBreaker/Weapon/SBProjectileBase.h | NiagaraSystem include |
| Source/StormBreaker/Weapon/SBWeaponDataAsset.h | NiagaraSystem include |
| Source/StormBreaker/Weapon/SBWeaponPickup.cpp | Added SBWeaponBase include, deprecated setter |
| ALL *.h files | TObjectPtr = nullptr initialization |

## Verification

- [x] 0 C++ compile errors
- [x] Link succeeded (UnrealEditor-StormBreaker.dll + .lib)
- [x] No gameplay source deleted
- [x] No Blender assets changed
- [x] No Phase 3C systems disabled
- [x] All 38 compilation units built
- [x] WriteMetadata completed
