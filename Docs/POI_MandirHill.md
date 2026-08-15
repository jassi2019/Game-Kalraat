# POI Layout: Mandir Hill (Temple Hill)

**POI ID:** MandirHill
**Type:** Religious
**Loot Tier:** High (Top-risk)
**Horror Intensity:** 0.9
**Radius:** 10000cm (100m)

---

## Overview

Major elevated landmark visible from across the slice. Ancient temple complex on a hill with grand stairs, courtyard, and multiple approach routes. High-risk/high-reward loot. Premium sniper positions. Designed for the highest horror intensity in the vertical slice.

## Elevation Profile

```
                    TEMPLE (Peak: +2500cm above base)
                   /      \
                  /  Court  \
                 /   yard    \
                /     ↑       \
               / Temple Steps  \
              /                 \
    ─────────/  Rocky Hillside   \─────────
    Base Level (0cm)              Base Level
```

## Layout Plan (Top-Down)

```
                    N
                    |
              [Road from Purana Gaon]
                    |
           ── Rocky Approach NE ──
          /                        \
    [West Path]   TEMPLE GATE     [East Path]
         \       ↓             /
          \  Grand Stairs     /
           \    ↓           /
            ── COURTYARD ──
               |        |
          Bell Tower   Idol Pedestal
               |        |
          ── MANDAP ──
               |
          Main Temple (Garbhagriha)
               |
       [Sniper Positions (Edges)]
```

## Structure Placements (8 structures)

| # | Building ID | Type | Relative Offset (cm) | Elevation | Rotation | Loot Spawns | Notes |
|---|---|---|---|---|---|---|---|
| 1 | MH_Temple_Main | Temple | (0, 0, 2500) | Peak | 0° | 5 | Main temple building |
| 2 | MH_Mandap | Temple | (0, -1500, 2200) | Near peak | 0° | 3 | Covered hall |
| 3 | MH_Gate | Temple | (0, -4000, 500) | Mid-hill | 0° | 1 | Entrance gateway |
| 4 | MH_Bell_Tower | Temple | (-800, -500, 2400) | Peak | 0° | 1 | Bell interaction point |
| 5 | MH_Steps_Lower | Temple | (0, -3000, 0) | Base-Mid | 0° | 0 | Grand stairs lower |
| 6 | MH_Steps_Upper | Temple | (0, -2000, 1200) | Mid-Peak | 0° | 0 | Grand stairs upper |
| 7 | MH_Shrine_East | Temple | (2000, 0, 1800) | Side | 45° | 2 | Small side shrine |
| 8 | MH_Shrine_West | Temple | (-2000, 500, 1600) | Side | -30° | 2 | Small side shrine |

**Total Loot Spawns in Structures: 14**

## Loot Spawn Locations (20 total)

- 14 inside structures (as above)
- 2 on courtyard ground (near idol pedestal, near bell)
- 2 behind rocks on hillside (outdoor)
- 2 at hill base near approach routes

## Approach Routes (5)

1. **Grand Stairs (S):** Main approach from road. Exposed but direct.
2. **East Path:** Rocky path winding up east side. Partial cover from rocks.
3. **West Path:** Steeper path on west. More cover, slower.
4. **NE Rocky Scramble:** Climbing route from northeast. Most hidden.
5. **Rear Approach (N):** From behind the temple. Steep terrain.

## Sniper Positions

- Temple roof edge (4 directions) — premium 360° view
- Bell tower — elevated position
- Mandap pillars — covered positions
- Courtyard edge walls — medium range
- Hillside rock formations — approach control

## Cover Positions

- Temple pillars (all around courtyard)
- Rock formations on hillside (B2.1, B2.2, B2.3)
- Temple walls and gate
- Shrine structures
- Stair landings

## Future Horror Preparation

- Idol pedestal = future ritual event trigger
- Bell = future audio horror trigger (bell rings on its own at night)
- Main temple interior = Chhaya spawn point (highest horror intensity)
- Courtyard = future dark ritual event zone
- Diya stands = future dynamic lighting (lit at night, extinguish near Chhaya)
