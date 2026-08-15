# KAALRAAT — Phase 2: 1km Vertical Slice Layout

**Slice ID:** Phase2_VerticalSlice
**Slice Center:** (0, 0, 0)
**Slice Radius:** 500m (50000cm)
**Included POIs:** PuranaGaon, MandirHill, EscapeGhat

---

## Geographic Layout

The three POIs are arranged in a rough triangle within a 1km playable zone:

```
                        N
                        |
                  MANDIR HILL
                  (+30000, -25000, +2500)
                  Elevation: +25m
                 /              \
                /                \
    Main Road  /    Rocky Path    \ Hill Path
              /                    \
             /                      \
    PURANA GAON ─── Dirt Path ──── ESCAPE GHAT
    (-20000, 0, 0)              (+25000, +20000, -400)
    Elevation: 0m               Elevation: -4m (water)
```

## POI Positions (World Space)

| POI | X (cm) | Y (cm) | Z (cm) | Radius (cm) |
|---|---|---|---|---|
| Purana Gaon | -20000 | 0 | 0 | 8000 |
| Mandir Hill | 30000 | -25000 | 0 (base) / 2500 (peak) | 10000 |
| Escape Ghat | 25000 | 20000 | -400 (water) | 6000 |

## Road Connections (6 routes)

### Primary Routes

| # | Road ID | From | To | Type | Width | Notes |
|---|---|---|---|---|---|---|
| 1 | Road_PG_MH_Main | Purana Gaon (N) | Mandir Hill (S) | MainRoad | 1000cm | Main road, most direct, exposed |
| 2 | Road_PG_EG_Dirt | Purana Gaon (S) | Escape Ghat (W) | DirtPath | 300cm | Through low ground, partially hidden |
| 3 | Road_MH_EG_Hill | Mandir Hill (E) | Escape Ghat (N) | HillRoute | 350cm | Descends hill, rocky terrain |

### Secondary Routes

| # | Road ID | From | To | Type | Width | Notes |
|---|---|---|---|---|---|---|
| 4 | Path_PG_MH_West | Purana Gaon (NW) | Mandir Hill (W) | SecondaryRoad | 600cm | Western approach, longer but cover |
| 5 | Path_EG_River | Escape Ghat | River bank | RiverAccess | 250cm | Access to water/swimming |
| 6 | Path_PG_South | Purana Gaon (SE) | Coastal area | CoastalPath | 400cm | Alternative exit from village |

### Road Waypoints

**Road 1 (PG → MH Main):**
```
(-20000, 0) → (-10000, -5000) → (0, -12000) → (15000, -18000) → (30000, -25000)
```

**Road 2 (PG → EG Dirt):**
```
(-20000, 0) → (-10000, 8000) → (0, 15000) → (15000, 18000) → (25000, 20000)
```

**Road 3 (MH → EG Hill):**
```
(30000, -25000) → (35000, -10000) → (32000, 5000) → (28000, 15000) → (25000, 20000)
```

## Test Spawn Points (8)

| # | Location (cm) | Nearest POI | Priority | Notes |
|---|---|---|---|---|
| 1 | (-25000, 5000, 100) | PuranaGaon | 1 | West of village, road entry |
| 2 | (-15000, -5000, 100) | PuranaGaon | 2 | North of village, road entry |
| 3 | (-20000, 8000, 50) | PuranaGaon | 3 | South of village |
| 4 | (20000, -30000, 500) | MandirHill | 4 | SW approach to hill |
| 5 | (35000, -20000, 300) | MandirHill | 5 | East approach to hill |
| 6 | (30000, 25000, 0) | EscapeGhat | 6 | East of ghat |
| 7 | (20000, 25000, -100) | EscapeGhat | 7 | South of ghat, near water |
| 8 | (0, 0, 200) | None | 0 | Center of slice, neutral |

## Terrain Profile

```
Elevation (m)
    25 |                  * TEMPLE PEAK
    20 |                 / \
    15 |                /   \
    10 |               /     \
     5 |    ──────────/       \──────
     0 | VILLAGE ═══════════════════ ROADS
    -2 |                            \___ GHAT
    -4 |                              ═══ WATER
```

## Water Configuration

- **River/Coast:** Runs along the south-east edge of the slice
- **Water level:** approximately -400cm from base terrain
- **Escape Ghat:** Steps descend into water
- **Swimming zone:** Full swimming support from ghat to river
- **Boat zone:** Near dock, deeper water for future boat gameplay
- **Shallow fording:** One or two points near ghat where players can wade across

## Day/Night Verification Points

### Day (10:00)
- Full sun illumination on all 3 POIs
- Temple clearly visible as landmark from village
- Water reflects sky color
- Good visibility for sniper play from temple

### Sunset (17:30)
- Orange light on temple (dramatic)
- Long shadows in village lanes
- Water reflects sunset
- Atmospheric mood shift

### Night (19:00+)
- Moonlight only
- Village lanes very dark (CQB advantage)
- Temple silhouette against night sky
- Ghat steps hard to see (tactical advantage for defenders)
- Fog increase (as per DayNightCycle config)

## Navigation Verification

All of the following must be navigable:
- All roads between POIs
- Inside all buildings in Purana Gaon
- Temple courtyard and mandap
- Temple stairs (all 5 approaches)
- Ghat steps to water level
- Ghat platforms
- Between cover positions
- Rooftop of House_2S_1 (via stairs)

## Gameplay Loop Test

1. **Spawn** at any of the 8 test spawn points
2. **Loot** at nearest POI (find weapons, ammo, consumables)
3. **Rotate** to second POI via one of the road options
4. **Engage** at medium range on roads, CQB in village, long range from temple
5. **Rotate** to third POI
6. **Test water** — swim at Escape Ghat
7. **Test elevation** — climb Mandir Hill
8. **Test night** — experience atmosphere change
9. **Return** via alternative route (meaningful rotation choice exists)
