# UE 5.8 Startup Fix: StormBreakerServer Module Type Error

**Date:** 2026-08-15
**Error:** `'Modules[1]': Module entry 'StormBreakerServer' specified an unrecognized module Type 'Server'`

---

## Root Cause

The `.uproject` file declared the `StormBreakerServer` module with `"Type": "Server"`:

```json
{
    "Name": "StormBreakerServer",
    "Type": "Server",
    "LoadingPhase": "Default"
}
```

**`"Server"` is not a valid `.uproject` module type in UE 5.8.**

Valid `.uproject` module types are:
`Runtime`, `RuntimeNoCommandlet`, `RuntimeAndProgram`, `CookedOnly`, `UncookedOnly`, `Developer`, `DeveloperTool`, `Editor`, `EditorNoCommandlet`, `EditorAndProgram`, `Program`

The `Server` concept exists only in **Target.cs** files as `TargetType.Server`, NOT as a `.uproject` module type. These are two different systems:
- **`.uproject` Modules** = which modules to auto-load and when
- **Target.cs ExtraModuleNames** = which modules to compile for a specific build target

## Fix Applied

**File changed:** `StormBreaker.uproject`

**Change:** Removed the `StormBreakerServer` module entry from the `Modules` array. Only the `StormBreaker` runtime module remains registered.

### Before
```json
"Modules": [
    {
        "Name": "StormBreaker",
        "Type": "Runtime",
        "LoadingPhase": "Default",
        "AdditionalDependencies": [...]
    },
    {
        "Name": "StormBreakerServer",
        "Type": "Server",
        "LoadingPhase": "Default"
    }
]
```

### After
```json
"Modules": [
    {
        "Name": "StormBreaker",
        "Type": "Runtime",
        "LoadingPhase": "Default",
        "AdditionalDependencies": [...]
    }
]
```

## Why This Is Correct

The `StormBreakerServer` module does NOT need to be in `.uproject`:

1. **`StormBreakerServer.Target.cs`** already adds it to `ExtraModuleNames` for Server builds:
   ```csharp
   ExtraModuleNames.AddRange(new string[] { "StormBreaker", "StormBreakerServer" });
   ```

2. The module is an empty shell (`IMPLEMENT_GAME_MODULE` only) — it has no editor-time or client-time functionality.

3. When building the **Server** target, UBT compiles `StormBreakerServer` via the Target.cs. When building **Game** or **Editor** targets, it is correctly excluded (not in their `ExtraModuleNames`).

4. Registering it in `.uproject` was unnecessary and used an invalid type.

## Files Preserved (NOT modified or deleted)

| File | Status |
|---|---|
| `Source/StormBreakerServer/StormBreakerServer.Build.cs` | PRESERVED |
| `Source/StormBreakerServer/StormBreakerServer.h` | PRESERVED |
| `Source/StormBreakerServer/StormBreakerServer.cpp` | PRESERVED |
| `Source/StormBreakerServer.Target.cs` | PRESERVED |
| `Source/StormBreaker.Target.cs` | PRESERVED |
| `Source/StormBreakerEditor.Target.cs` | PRESERVED |

## Files Changed

| File | Change |
|---|---|
| `StormBreaker.uproject` | Removed `StormBreakerServer` module entry (invalid Type "Server") |

## Verification

- [x] `.uproject` JSON validated (python json.load — VALID)
- [x] Only one module remains: `StormBreaker` with `Type: "Runtime"`
- [x] All server source files preserved
- [x] All three Target.cs files preserved (Game, Editor, Server)
- [x] Server target still compiles `StormBreakerServer` via ExtraModuleNames
- [ ] UE Editor opens without error — **requires manual verification**

## How Dedicated Server Still Works

When you want to build the dedicated server:

1. Build target: `StormBreakerServer` (uses `StormBreakerServer.Target.cs`)
2. UBT reads `Type = TargetType.Server`
3. UBT compiles both `StormBreaker` and `StormBreakerServer` modules
4. The server module code runs only in the server binary

For Game and Editor builds, `StormBreakerServer` module is simply not compiled — exactly as intended.
