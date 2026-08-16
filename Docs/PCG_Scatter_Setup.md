# PCG Scatter Setup — Purana Gaon

## System Overview

The scatter system uses `ASBPCGScatterActor` — a single actor that generates all vegetation using **HISM (Hierarchical Instanced Static Mesh)** components for maximum performance.

## 5 Layers (in order)

| Layer | HISM Component | Mesh | Material Color | Default Count | Cull Distance |
|---|---|---|---|---|---|
| Tree Trunks | TreeTrunkHISM | Cylinder | Dark bark brown | 60 | 150m |
| Tree Canopies | TreeCanopyHISM | Sphere | Dark green | 60 | 150m |
| Rocks | RockHISM | Sphere (non-uniform) | Grey stone | 40 | 150m |
| Bushes | BushHISM | Sphere (squashed) | Medium green | 80 | 80m |
| Grass | GrassHISM | Sphere (flat disc) | Light green | 200 | 80m |

## Exclusion System

The scatter reads actor tags at generation time:
- **`VillageBuilding`** tag → building bounding box + 3m buffer = no foliage
- **`VillagePath`** tag → path bounding box + 2m buffer = no foliage

## Noise-Based Density

Uses multi-octave sine noise (Perlin approximation):
- Trees: `frequency=1.5` — large sparse clusters
- Bushes: `frequency=3.0` — medium-scale patches
- Grass: uniform (fills gaps)
- Rocks: uniform (placed at edges)

Trees also enforce minimum spacing (`TreeMinSpacing = 400cm`) to prevent overlap.

## How to Use

1. Open `L_PuranaGaon` in UE Editor
2. Place Actors → search `SBPCGScatterActor` → drag into viewport at village center
3. In Details panel, adjust counts/scales if desired
4. Click **"Generate Scatter"**
5. To redo: click **"Clear Scatter"** then **"Generate Scatter"**

## Parameters to Tweak

| Parameter | Effect |
|---|---|
| `ScatterRadius` | How far from center to scatter (default 8000cm = 80m) |
| `TreeCount` | More/fewer trees |
| `TreeMinSpacing` | Minimum distance between trees |
| `RockCount` | More/fewer rocks |
| `BushCount` | More/fewer bushes |
| `GrassCount` | More/fewer grass patches |
| `RandomSeed` | Change seed for different arrangement |
| `BuildingExclusionBuffer` | Bigger = more clearance around buildings |
| `PathExclusionBuffer` | Bigger = wider clear roads |

## Performance

- All foliage uses HISM — 5 draw calls total regardless of instance count
- Cull distances prevent distant small objects from rendering
- Default ~440 instances total — very light for mobile
- Can safely go up to 2000+ instances with HISM

## When Megascans Assets Are Available

Replace the BasicShapes meshes by:
1. Open `SBPCGScatterActor.cpp`
2. Change `LoadObject<UStaticMesh>("/Engine/BasicShapes/Sphere")` to your Megascans mesh path
3. Rebuild
4. Regenerate scatter

Or: create a Blueprint child class and override the mesh references via properties.

## Files

| File | Purpose |
|---|---|
| `SBPCGScatterActor.h/.cpp` | Main scatter system |
| `SBPCGExclusionHelper.h/.cpp` | Exclusion zone collector component |
| `StormBreaker.uproject` | PCG plugin enabled |
| `StormBreaker.Build.cs` | PCG module dependency |
