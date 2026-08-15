# KAALRAAT — Phase 2: Blender Asset List

**Date:** 2026-08-15
**Scope:** 1km Vertical Slice (Purana Gaon, Mandir Hill, Escape Ghat)
**Target:** UE 5.8, Windows + Android (mobile-first)

---

## General Guidelines

- Export format: FBX 2020
- Scale: 1 unit = 1 cm (UE default)
- Origin: Bottom-center of each asset
- UV: Lightmap UV on channel 1
- Materials: PBR (BaseColor, Normal, ORM where needed)
- Texture size: Max 2048x2048 for hero pieces, 1024x1024 for modular, 512x512 for props
- Poly budget per asset listed below (mobile-first)
- All modular pieces must snap to 100cm grid

---

## A. Purana Gaon — Village Assets

### A1. Modular Building Kit

| # | Asset Name | Purpose | Modular | Dimensions (cm) | Collision | LOD | Mobile Priority |
|---|---|---|---|---|---|---|---|
| A1.1 | Wall_Stone_4m | Standard village wall segment | YES | 400 x 30 x 300 | Box | 3 LODs | HIGH |
| A1.2 | Wall_Stone_2m | Short wall / half segment | YES | 200 x 30 x 300 | Box | 3 LODs | HIGH |
| A1.3 | Wall_Mud_4m | Mud/adobe wall segment | YES | 400 x 25 x 300 | Box | 3 LODs | HIGH |
| A1.4 | Wall_Damaged_4m | Broken/crumbling wall | YES | 400 x 30 x 300 | Complex | 3 LODs | MEDIUM |
| A1.5 | Floor_Stone_4x4 | Stone floor tile | YES | 400 x 400 x 10 | Box | 2 LODs | HIGH |
| A1.6 | Floor_Wood_4x4 | Wooden floor (upper story) | YES | 400 x 400 x 10 | Box | 2 LODs | HIGH |
| A1.7 | Roof_Tile_4m | Sloped roof piece | YES | 400 x 400 x 150 | Box | 3 LODs | HIGH |
| A1.8 | Roof_Thatch_4m | Thatched roof piece | YES | 400 x 400 x 120 | Box | 3 LODs | HIGH |
| A1.9 | Roof_Flat_4m | Flat roof / terrace | YES | 400 x 400 x 20 | Box | 2 LODs | HIGH |
| A1.10 | Door_Frame | Door frame without door | YES | 120 x 30 x 220 | Box | 2 LODs | HIGH |
| A1.11 | Door_Wood | Wooden door (opens) | YES | 100 x 10 x 210 | Box | 2 LODs | HIGH |
| A1.12 | Door_Broken | Broken/hanging door | YES | 100 x 10 x 210 | Complex | 2 LODs | MEDIUM |
| A1.13 | Window_Frame | Window opening with frame | YES | 100 x 30 x 100 | Box | 2 LODs | HIGH |
| A1.14 | Window_Bars | Window with iron bars | YES | 100 x 30 x 100 | Box | 2 LODs | HIGH |
| A1.15 | Stair_Stone | Stone staircase (one floor) | YES | 300 x 100 x 300 | Per-poly | 2 LODs | HIGH |
| A1.16 | Stair_Wood_Ext | External wooden stairs | YES | 250 x 80 x 300 | Per-poly | 2 LODs | HIGH |
| A1.17 | Pillar_Stone | Stone support pillar | YES | 40 x 40 x 300 | Capsule | 2 LODs | HIGH |
| A1.18 | Pillar_Wood | Wooden support pillar | YES | 30 x 30 x 300 | Capsule | 2 LODs | HIGH |
| A1.19 | Fence_Wood_4m | Wooden fence segment | YES | 400 x 10 x 120 | Box | 2 LODs | MEDIUM |
| A1.20 | Fence_Stone_4m | Low stone wall/fence | YES | 400 x 30 x 100 | Box | 2 LODs | MEDIUM |
| A1.21 | Balcony_Small | Small projecting balcony | YES | 200 x 100 x 100 | Box | 2 LODs | MEDIUM |
| A1.22 | Arch_Stone | Stone archway | YES | 300 x 40 x 350 | Box | 2 LODs | MEDIUM |

### A2. Pre-Built Village Structures

| # | Asset Name | Purpose | Modular | Dimensions (cm) | Collision | LOD | Mobile Priority |
|---|---|---|---|---|---|---|---|
| A2.1 | House_Small_1 | 1-room house | NO | 600 x 500 x 350 | Per-poly | 3 LODs | HIGH |
| A2.2 | House_Small_2 | 1-room house variant | NO | 500 x 600 x 350 | Per-poly | 3 LODs | HIGH |
| A2.3 | House_Medium_1 | 2-room house | NO | 800 x 600 x 350 | Per-poly | 3 LODs | HIGH |
| A2.4 | House_TwoStory_1 | 2-story house with roof access | NO | 700 x 700 x 700 | Per-poly | 3 LODs | HIGH |
| A2.5 | Shop_Front_1 | Small abandoned shop | NO | 500 x 400 x 350 | Per-poly | 3 LODs | HIGH |
| A2.6 | Shop_Front_2 | Shop variant with awning | NO | 600 x 400 x 400 | Per-poly | 3 LODs | HIGH |
| A2.7 | Courtyard_Well | Central well structure | NO | 200 x 200 x 120 | Cylinder | 2 LODs | MEDIUM |
| A2.8 | Compound_Wall | Compound boundary wall | YES | 400 x 30 x 200 | Box | 2 LODs | MEDIUM |

### A3. Village Props

| # | Asset Name | Purpose | Modular | Dimensions (cm) | Collision | LOD | Mobile Priority |
|---|---|---|---|---|---|---|---|
| A3.1 | Barrel_Wood | Loot container / cover | NO | 60 x 60 x 90 | Cylinder | 2 LODs | HIGH |
| A3.2 | Crate_Wood | Loot container / cover | NO | 80 x 60 x 60 | Box | 2 LODs | HIGH |
| A3.3 | Cart_Broken | Abandoned cart / cover | NO | 250 x 120 x 100 | Box | 2 LODs | MEDIUM |
| A3.4 | Table_Simple | Interior prop / cover | NO | 120 x 60 x 75 | Box | 1 LOD | LOW |
| A3.5 | Chair_Simple | Interior prop | NO | 45 x 45 x 85 | Box | 1 LOD | LOW |
| A3.6 | Bed_Charpai | Traditional bed / cover | NO | 200 x 80 x 50 | Box | 1 LOD | LOW |
| A3.7 | Pot_Clay_Large | Decoration / cover | NO | 50 x 50 x 60 | Sphere | 1 LOD | LOW |
| A3.8 | Lamp_Oil | Oil lamp (horror atmosphere) | NO | 15 x 15 x 30 | None | 1 LOD | MEDIUM |
| A3.9 | Cloth_Hanging | Hanging cloth/sari (atmosphere) | NO | 200 x 5 x 150 | None | 1 LOD | LOW |
| A3.10 | Sign_Board | Faded Hindi shop sign | NO | 100 x 5 x 40 | None | 1 LOD | LOW |
| A3.11 | Debris_Pile | Rubble/debris cluster | NO | 200 x 200 x 60 | Box | 2 LODs | MEDIUM |
| A3.12 | Sandbag_Stack | Tactical cover | NO | 150 x 60 x 80 | Box | 2 LODs | HIGH |

---

## B. Mandir Hill — Temple Assets

### B1. Temple Structure

| # | Asset Name | Purpose | Modular | Dimensions (cm) | Collision | LOD | Mobile Priority |
|---|---|---|---|---|---|---|---|
| B1.1 | Temple_Main | Main temple building (shikhara style) | NO | 1200 x 1000 x 1500 | Per-poly | 4 LODs | HIGH |
| B1.2 | Temple_Mandap | Covered gathering hall | NO | 800 x 800 x 500 | Per-poly | 3 LODs | HIGH |
| B1.3 | Temple_Gate | Entrance gateway (torana) | NO | 400 x 100 x 600 | Box | 3 LODs | HIGH |
| B1.4 | Temple_Steps | Grand stairway up the hill | YES | 400 x 200 x 100 | Per-poly | 2 LODs | HIGH |
| B1.5 | Temple_Pillar | Carved stone pillar | YES | 60 x 60 x 400 | Capsule | 3 LODs | HIGH |
| B1.6 | Temple_Wall | Temple compound wall | YES | 400 x 40 x 250 | Box | 2 LODs | HIGH |
| B1.7 | Temple_Courtyard_Floor | Stone courtyard tiles | YES | 400 x 400 x 10 | Box | 1 LOD | HIGH |
| B1.8 | Bell_Large | Temple bell (interaction point) | NO | 60 x 60 x 80 | Sphere | 2 LODs | MEDIUM |
| B1.9 | Idol_Pedestal | Deity pedestal (ritual area) | NO | 100 x 100 x 150 | Box | 2 LODs | MEDIUM |
| B1.10 | Diya_Stand | Oil lamp stand (multiple) | NO | 30 x 30 x 100 | Capsule | 1 LOD | MEDIUM |

### B2. Hill Props

| # | Asset Name | Purpose | Modular | Dimensions (cm) | Collision | LOD | Mobile Priority |
|---|---|---|---|---|---|---|---|
| B2.1 | Rock_Large_1 | Natural cover on hillside | NO | 300 x 250 x 200 | Per-poly | 3 LODs | HIGH |
| B2.2 | Rock_Large_2 | Rock variant | NO | 400 x 300 x 250 | Per-poly | 3 LODs | HIGH |
| B2.3 | Rock_Medium | Medium cover rock | NO | 150 x 120 x 100 | Per-poly | 2 LODs | HIGH |
| B2.4 | Rock_Small | Small detail rock | NO | 60 x 50 x 40 | Box | 1 LOD | LOW |
| B2.5 | Flag_Prayer | Prayer flags (atmosphere) | NO | 300 x 5 x 50 | None | 1 LOD | LOW |
| B2.6 | Torch_Wall | Wall-mounted torch | NO | 20 x 30 x 80 | None | 1 LOD | MEDIUM |
| B2.7 | Offering_Plate | Ritual prop | NO | 30 x 30 x 5 | None | 0 LODs | LOW |

---

## C. Escape Ghat — Coastal Assets

### C1. Ghat Structure

| # | Asset Name | Purpose | Modular | Dimensions (cm) | Collision | LOD | Mobile Priority |
|---|---|---|---|---|---|---|---|
| C1.1 | Ghat_Step_Wide | Wide stone step (river access) | YES | 600 x 200 x 30 | Box | 2 LODs | HIGH |
| C1.2 | Ghat_Step_Narrow | Narrow step section | YES | 300 x 200 x 30 | Box | 2 LODs | HIGH |
| C1.3 | Ghat_Platform | Landing platform at water | YES | 400 x 400 x 20 | Box | 2 LODs | HIGH |
| C1.4 | Ghat_Wall | Retaining wall along ghat | YES | 400 x 40 x 200 | Box | 2 LODs | HIGH |
| C1.5 | Ghat_Pillar | Decorative pillar at ghat | YES | 50 x 50 x 350 | Capsule | 2 LODs | MEDIUM |
| C1.6 | Ghat_Canopy | Covered resting area | NO | 400 x 300 x 350 | Per-poly | 2 LODs | MEDIUM |
| C1.7 | Dock_Wood | Wooden boat dock | NO | 500 x 200 x 50 | Box | 2 LODs | HIGH |

### C2. Coastal Props

| # | Asset Name | Purpose | Modular | Dimensions (cm) | Collision | LOD | Mobile Priority |
|---|---|---|---|---|---|---|---|
| C2.1 | Boat_Small | Beached fishing boat | NO | 400 x 150 x 100 | Box | 2 LODs | MEDIUM |
| C2.2 | Boat_Broken | Wrecked boat (cover) | NO | 350 x 160 x 80 | Box | 2 LODs | MEDIUM |
| C2.3 | Fishing_Net | Draped net (atmosphere) | NO | 300 x 200 x 10 | None | 1 LOD | LOW |
| C2.4 | Rope_Coil | Coiled rope prop | NO | 40 x 40 x 20 | None | 0 LODs | LOW |
| C2.5 | Anchor_Old | Rusted anchor | NO | 80 x 60 x 15 | Box | 1 LOD | LOW |
| C2.6 | Lantern_Hanging | Hanging lantern (atmosphere) | NO | 20 x 20 x 30 | None | 1 LOD | MEDIUM |
| C2.7 | Crate_Fish | Stacked fish crates | NO | 80 x 60 x 100 | Box | 1 LOD | LOW |

---

## D. Common Environment Props

| # | Asset Name | Purpose | Modular | Dimensions (cm) | Collision | LOD | Mobile Priority |
|---|---|---|---|---|---|---|---|
| D1 | Tree_Banyan_Large | Major landmark tree | NO | 1500 x 1500 x 1200 | Capsule+Box | 4 LODs | HIGH |
| D2 | Tree_Palm | Palm tree | NO | 200 x 200 x 800 | Capsule | 3 LODs | HIGH |
| D3 | Tree_Dead | Dead/leafless tree (horror) | NO | 400 x 400 x 600 | Capsule | 3 LODs | MEDIUM |
| D4 | Bush_Green_1 | Dense bush (cover) | NO | 150 x 150 x 120 | Sphere | 2 LODs | MEDIUM |
| D5 | Bush_Green_2 | Bush variant | NO | 200 x 180 x 100 | Sphere | 2 LODs | MEDIUM |
| D6 | Grass_Patch | Ground grass cluster | NO | 100 x 100 x 30 | None | 1 LOD | LOW |
| D7 | Ground_Rubble | Scattered ground debris | NO | 200 x 200 x 20 | None | 1 LOD | LOW |
| D8 | Power_Line_Pole | Broken power pole | NO | 30 x 30 x 600 | Capsule | 2 LODs | MEDIUM |
| D9 | Street_Light_Broken | Broken street lamp | NO | 30 x 30 x 400 | Capsule | 2 LODs | MEDIUM |
| D10 | Bicycle_Abandoned | Abandoned bicycle | NO | 180 x 50 x 100 | Box | 1 LOD | LOW |
| D11 | Auto_Rickshaw_Wreck | Destroyed auto-rickshaw | NO | 280 x 140 x 180 | Box | 2 LODs | MEDIUM |
| D12 | Milestone_Stone | Road distance marker | NO | 30 x 15 x 80 | Box | 1 LOD | LOW |

---

## E. Horror Props (Future use — reserve in pipeline)

| # | Asset Name | Purpose | Modular | Dimensions (cm) | Collision | LOD | Mobile Priority |
|---|---|---|---|---|---|---|---|
| E1 | Idol_Broken | Shattered deity idol | NO | 60 x 60 x 100 | Box | 1 LOD | MEDIUM |
| E2 | Blood_Stain_Decal | Blood decal (ground) | NO | 200 x 200 x 1 | None | 0 LODs | MEDIUM |
| E3 | Cloth_Bloody | Blood-stained cloth | NO | 150 x 5 x 100 | None | 0 LODs | LOW |
| E4 | Skull_Pile | Skull cluster | NO | 60 x 60 x 40 | Box | 1 LOD | MEDIUM |
| E5 | Chain_Hanging | Hanging chain (ceiling) | NO | 10 x 10 x 200 | None | 1 LOD | LOW |
| E6 | Mirror_Cracked | Cracked mirror | NO | 60 x 5 x 80 | Box | 1 LOD | MEDIUM |
| E7 | Candle_Group | Melted candle cluster | NO | 30 x 30 x 15 | None | 0 LODs | LOW |
| E8 | Rangoli_Dark | Dark ritual floor pattern | NO | 300 x 300 x 1 | None | 0 LODs | MEDIUM |
| E9 | Ghungroo_Pile | Ankle bell pile (audio trigger) | NO | 20 x 20 x 10 | None | 0 LODs | MEDIUM |
| E10 | Hand_Print_Decal | Handprint decal (wall/floor) | NO | 20 x 20 x 1 | None | 0 LODs | LOW |

---

## Asset Count Summary

| Category | Count |
|---|---|
| A. Purana Gaon | 42 assets |
| B. Mandir Hill | 17 assets |
| C. Escape Ghat | 14 assets |
| D. Common Environment | 12 assets |
| E. Horror Props | 10 assets |
| **TOTAL** | **95 assets** |

## Priority Order for Blender Production

1. **CRITICAL (build levels first):** A1 modular kit (22 pieces), A2 pre-built houses (8), B1 temple (10), C1 ghat (7) = **47 assets**
2. **HIGH (gameplay cover):** Rock variants (B2.1-B2.3), D1-D5 trees/bushes, A3.1-A3.2 barrels/crates, A3.12 sandbags = **12 assets**
3. **MEDIUM (atmosphere):** All remaining props = **26 assets**
4. **LOW (polish):** Horror props (E), small detail props = **10 assets**
