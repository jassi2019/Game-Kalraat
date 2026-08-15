"""
KAALRAAT — Purana Gaon Village Assembly Script
================================================
Assembles the complete Purana Gaon village from the modular kit.

Prerequisites:
  - Run pg_modular_kit_gen.py first (or have PG_ModularKit.blend open)
  - All SM_PG_* meshes must exist in the current .blend

This script:
  1. Creates organized collections
  2. Assembles 12 unique buildings from modular pieces
  3. Places 40 loot markers
  4. Creates 5 traversal route curves
  5. Creates road/path layout
  6. Adds blockout ground plane

Usage:
  1. Open PG_ModularKit.blend (or run pg_modular_kit_gen.py first)
  2. Switch to Scripting workspace
  3. Open this script
  4. Run (Alt+P)
  5. Save As: PG_PuranaGaon_Map.blend

All coordinates in centimeters. Y = North.
"""

import bpy
import bmesh
import math
from mathutils import Vector

# ============================================================================
# UTILITIES
# ============================================================================

def get_or_create_collection(name, parent=None):
    """Get or create a collection, link to parent."""
    if name in bpy.data.collections:
        return bpy.data.collections[name]
    col = bpy.data.collections.new(name)
    if parent:
        parent.children.link(col)
    else:
        bpy.context.scene.collection.children.link(col)
    return col


def get_mesh_data(mesh_name):
    """Get mesh data by name. Falls back to creating a placeholder box."""
    if mesh_name in bpy.data.meshes:
        return bpy.data.meshes[mesh_name]
    # Try finding object with that name and use its mesh
    if mesh_name in bpy.data.objects:
        obj = bpy.data.objects[mesh_name]
        if obj.type == 'MESH':
            return obj.data
    # Placeholder: create a simple box
    mesh = bpy.data.meshes.new(mesh_name)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=100)
    bm.to_mesh(mesh)
    bm.free()
    return mesh


def place_piece(name, mesh_name, location, rotation_deg=0.0, collection=None, parent=None):
    """Place an instanced copy of a modular piece."""
    mesh = get_mesh_data(mesh_name)
    obj = bpy.data.objects.new(name, mesh)
    obj.location = Vector(location)
    obj.rotation_euler.z = math.radians(rotation_deg)
    if parent:
        obj.parent = parent
    if collection:
        collection.objects.link(obj)
    return obj


def create_empty(name, location, collection, empty_type='PLAIN_AXES', size=30.0):
    """Create an empty marker."""
    obj = bpy.data.objects.new(name, None)
    obj.empty_display_type = empty_type
    obj.empty_display_size = size
    obj.location = Vector(location)
    collection.objects.link(obj)
    return obj


def create_curve_route(name, points, collection):
    """Create a bezier curve from a list of (x, y, z) points."""
    curve_data = bpy.data.curves.new(name, type='CURVE')
    curve_data.dimensions = '3D'
    spline = curve_data.splines.new('POLY')
    spline.points.add(len(points) - 1)
    for i, p in enumerate(points):
        spline.points[i].co = (p[0], p[1], p[2], 1.0)
    obj = bpy.data.objects.new(name, curve_data)
    obj.data.bevel_depth = 5.0  # Thin visible line
    collection.objects.link(obj)
    return obj


def create_ground_plane(name, sx, sy, location, collection, mat_name="Concrete"):
    """Create a flat ground plane."""
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()
    v1 = bm.verts.new((-sx/2, -sy/2, 0))
    v2 = bm.verts.new(( sx/2, -sy/2, 0))
    v3 = bm.verts.new(( sx/2,  sy/2, 0))
    v4 = bm.verts.new((-sx/2,  sy/2, 0))
    bm.faces.new([v1, v2, v3, v4])
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    obj.location = Vector(location)
    # Try to find existing material
    mat = bpy.data.materials.get(mat_name)
    if mat:
        obj.data.materials.append(mat)
    collection.objects.link(obj)
    return obj


# ============================================================================
# BUILDING ASSEMBLERS
# ============================================================================
# Each function assembles a unique building from modular pieces.
# Buildings are assembled relative to (0,0,0), then placed at final position.

def assemble_house_small_1(collection):
    """PG_House_S_1: 1-room house, 600x500, 2 doors, plaster walls."""
    root = create_empty("PG_House_S_1", (0, 0, 0), collection, 'CUBE', 50)

    # 4 walls: 2x 600cm (front/back = Wall + Wall_Half), 2x 500cm
    # Front wall with door
    place_piece("S1_Wall_Front", "SM_PG_Wall_Door", (0, 0, 0), 0, collection, root)
    place_piece("S1_Wall_Front_Ext", "SM_PG_Wall_Half", (400, 0, 0), 0, collection, root)
    # Back wall solid
    place_piece("S1_Wall_Back", "SM_PG_Wall", (0, 500, 0), 0, collection, root)
    place_piece("S1_Wall_Back_Ext", "SM_PG_Wall_Half", (400, 500, 0), 0, collection, root)
    # Left wall with window
    place_piece("S1_Wall_Left", "SM_PG_Wall_Window", (0, 0, 0), 90, collection, root)
    # Right wall solid
    place_piece("S1_Wall_Right", "SM_PG_Wall", (600, 0, 0), 90, collection, root)
    # Floor
    place_piece("S1_Floor", "SM_PG_Floor_Stone", (100, 50, 0), 0, collection, root)
    # Roof
    place_piece("S1_Roof", "SM_PG_Roof_Tile", (0, 0, 300), 0, collection, root)
    # Door frame
    place_piece("S1_DoorFrame", "SM_PG_DoorFrame", (200, 0, 0), 0, collection, root)
    # Corners
    place_piece("S1_Corner_FL", "SM_PG_WallCorner", (0, 0, 0), 0, collection, root)
    place_piece("S1_Corner_FR", "SM_PG_WallCorner", (600, 0, 0), 90, collection, root)

    return root


def assemble_house_small_2(collection):
    """PG_House_S_2: 1-room house variant, 500x600, window on two sides."""
    root = create_empty("PG_House_S_2", (0, 0, 0), collection, 'CUBE', 50)

    place_piece("S2_Wall_Front", "SM_PG_Wall_Door", (0, 0, 0), 0, collection, root)
    place_piece("S2_Wall_Front_Ext", "SM_PG_Wall_Half", (400, 0, 0), 0, collection, root)  # partial fill
    place_piece("S2_Wall_Back", "SM_PG_Wall_Window", (0, 600, 0), 0, collection, root)
    place_piece("S2_Wall_Left", "SM_PG_Wall", (0, 0, 0), 90, collection, root)
    place_piece("S2_Wall_Right", "SM_PG_Wall_Window", (500, 0, 0), 90, collection, root)
    place_piece("S2_Floor", "SM_PG_Floor_Stone", (50, 50, 0), 0, collection, root)
    place_piece("S2_Roof", "SM_PG_Roof_Thatch", (0, 0, 300), 0, collection, root)
    place_piece("S2_DoorFrame", "SM_PG_DoorFrame", (200, 0, 0), 0, collection, root)

    return root


def assemble_house_small_3(collection):
    """PG_House_S_3: Mud wall house, single door, thatched roof."""
    root = create_empty("PG_House_S_3", (0, 0, 0), collection, 'CUBE', 50)

    # Use mud wall variant name — falls back to standard wall
    place_piece("S3_Wall_Front", "SM_PG_Wall_Door", (0, 0, 0), 0, collection, root)
    place_piece("S3_Wall_Back", "SM_PG_Wall", (0, 500, 0), 0, collection, root)
    place_piece("S3_Wall_Left", "SM_PG_Wall", (0, 0, 0), 90, collection, root)
    place_piece("S3_Wall_Right", "SM_PG_Wall", (400, 0, 0), 90, collection, root)
    place_piece("S3_Floor", "SM_PG_Floor_Stone", (0, 50, 0), 0, collection, root)
    place_piece("S3_Roof", "SM_PG_Roof_Thatch", (0, 0, 300), 0, collection, root)
    place_piece("S3_DoorFrame", "SM_PG_DoorFrame", (150, 0, 0), 0, collection, root)

    return root


def assemble_house_small_4(collection):
    """PG_House_S_4: Damaged house, broken wall section, 2 doors."""
    root = create_empty("PG_House_S_4", (0, 0, 0), collection, 'CUBE', 50)

    place_piece("S4_Wall_Front", "SM_PG_Wall_Door", (0, 0, 0), 0, collection, root)
    place_piece("S4_Wall_Back", "SM_PG_WallBroken", (0, 500, 0), 0, collection, root)
    place_piece("S4_Wall_Left", "SM_PG_Wall_Window", (0, 0, 0), 90, collection, root)
    place_piece("S4_Wall_Right_Top", "SM_PG_Wall_Half", (500, 0, 0), 90, collection, root)
    place_piece("S4_Wall_Right_Bot", "SM_PG_Wall_Door", (500, 200, 0), 90, collection, root)
    place_piece("S4_Floor", "SM_PG_Floor_Stone", (50, 50, 0), 0, collection, root)
    place_piece("S4_Roof", "SM_PG_Roof_Tile", (-30, -30, 300), 0, collection, root)
    place_piece("S4_DoorFrame_1", "SM_PG_DoorFrame", (200, 0, 0), 0, collection, root)
    place_piece("S4_Door_Broken", "SM_PG_Door_Broken", (200, 0, 0), 0, collection, root)

    return root


def assemble_house_medium_1(collection):
    """PG_House_M_1: 2-room house, 800x600, 3 entries, interior wall."""
    root = create_empty("PG_House_M_1", (0, 0, 0), collection, 'CUBE', 50)

    # Front wall with 2 doors
    place_piece("M1_Wall_F1", "SM_PG_Wall_Door", (0, 0, 0), 0, collection, root)
    place_piece("M1_Wall_F2", "SM_PG_Wall_Door", (400, 0, 0), 0, collection, root)
    # Back wall with 2 windows
    place_piece("M1_Wall_B1", "SM_PG_Wall_Window", (0, 600, 0), 0, collection, root)
    place_piece("M1_Wall_B2", "SM_PG_Wall_Window", (400, 600, 0), 0, collection, root)
    # Side walls
    place_piece("M1_Wall_Left", "SM_PG_Wall", (0, 0, 0), 90, collection, root)
    place_piece("M1_Wall_Left2", "SM_PG_Wall_Half", (0, 400, 0), 90, collection, root)
    place_piece("M1_Wall_Right", "SM_PG_Wall", (800, 0, 0), 90, collection, root)
    place_piece("M1_Wall_Right2", "SM_PG_Wall_Half", (800, 400, 0), 90, collection, root)
    # Interior dividing wall with door
    place_piece("M1_Wall_Interior", "SM_PG_Wall_Door", (400, 0, 0), 90, collection, root)
    # Floor
    place_piece("M1_Floor1", "SM_PG_Floor_Stone", (0, 0, 0), 0, collection, root)
    place_piece("M1_Floor2", "SM_PG_Floor_Stone", (400, 0, 0), 0, collection, root)
    # Roof
    place_piece("M1_Roof1", "SM_PG_Roof_Tile", (0, 0, 300), 0, collection, root)
    place_piece("M1_Roof2", "SM_PG_Roof_Tile", (400, 0, 300), 0, collection, root)
    # Door frames
    place_piece("M1_DF1", "SM_PG_DoorFrame", (200, 0, 0), 0, collection, root)
    place_piece("M1_DF2", "SM_PG_DoorFrame", (600, 0, 0), 0, collection, root)
    place_piece("M1_Door1", "SM_PG_Door", (200, 0, 0), 0, collection, root)
    # Side entry (3rd entry)
    place_piece("M1_DF3", "SM_PG_DoorFrame", (800, 300, 0), 90, collection, root)
    # Pillars at corners
    place_piece("M1_Pillar1", "SM_PG_Pillar_Stone", (0, 0, 0), 0, collection, root)
    place_piece("M1_Pillar2", "SM_PG_Pillar_Stone", (800, 0, 0), 0, collection, root)

    return root


def assemble_house_medium_2(collection):
    """PG_House_M_2: 2-room house variant, mud walls, thatch roof."""
    root = create_empty("PG_House_M_2", (0, 0, 0), collection, 'CUBE', 50)

    # Front
    place_piece("M2_Wall_F1", "SM_PG_Wall_Door", (0, 0, 0), 0, collection, root)
    place_piece("M2_Wall_F2", "SM_PG_Wall", (400, 0, 0), 0, collection, root)
    # Back
    place_piece("M2_Wall_B1", "SM_PG_Wall", (0, 600, 0), 0, collection, root)
    place_piece("M2_Wall_B2", "SM_PG_Wall_Window", (400, 600, 0), 0, collection, root)
    # Sides
    place_piece("M2_Wall_Left", "SM_PG_Wall_Window", (0, 0, 0), 90, collection, root)
    place_piece("M2_Wall_Left2", "SM_PG_Wall_Half", (0, 400, 0), 90, collection, root)
    place_piece("M2_Wall_Right", "SM_PG_Wall", (800, 0, 0), 90, collection, root)
    place_piece("M2_Wall_Right2", "SM_PG_Wall_Half", (800, 400, 0), 90, collection, root)
    # Interior
    place_piece("M2_Wall_Interior", "SM_PG_Wall_Door", (400, 100, 0), 90, collection, root)
    # Floors
    place_piece("M2_Floor1", "SM_PG_Floor_Stone", (0, 0, 0), 0, collection, root)
    place_piece("M2_Floor2", "SM_PG_Floor_Wood", (400, 0, 0), 0, collection, root)
    # Roof
    place_piece("M2_Roof", "SM_PG_Roof_Thatch", (0, 0, 300), 0, collection, root)
    place_piece("M2_Roof2", "SM_PG_Roof_Thatch", (400, 0, 300), 0, collection, root)
    # Door
    place_piece("M2_DF", "SM_PG_DoorFrame", (200, 0, 0), 0, collection, root)
    place_piece("M2_Door", "SM_PG_Door", (200, 0, 0), 0, collection, root)

    return root


def assemble_house_twostory(collection):
    """PG_House_2S_1: 2-story house with rooftop access, 700x700."""
    root = create_empty("PG_House_2S_1", (0, 0, 0), collection, 'CUBE', 50)

    # --- Ground floor ---
    # Front with door
    place_piece("2S_GF_Front", "SM_PG_Wall_Door", (0, 0, 0), 0, collection, root)
    place_piece("2S_GF_Front2", "SM_PG_Wall_Half", (400, 0, 0), 0, collection, root)
    # Back with window
    place_piece("2S_GF_Back", "SM_PG_Wall_Window", (0, 700, 0), 0, collection, root)
    place_piece("2S_GF_Back2", "SM_PG_Wall_Half", (400, 700, 0), 0, collection, root)
    # Left with window
    place_piece("2S_GF_Left", "SM_PG_Wall_Window", (0, 0, 0), 90, collection, root)
    place_piece("2S_GF_Left2", "SM_PG_Wall", (0, 400, 0), 90, collection, root)
    # Right with door (side entry)
    place_piece("2S_GF_Right", "SM_PG_Wall_Door", (700, 0, 0), 90, collection, root)
    place_piece("2S_GF_Right2", "SM_PG_Wall", (700, 400, 0), 90, collection, root)
    # Ground floor
    place_piece("2S_Floor_G", "SM_PG_Floor_Stone", (150, 150, 0), 0, collection, root)

    # --- First floor (at Z=300) ---
    place_piece("2S_1F_Front", "SM_PG_Wall_Window", (0, 0, 300), 0, collection, root)
    place_piece("2S_1F_Front2", "SM_PG_Wall_Half", (400, 0, 300), 0, collection, root)
    place_piece("2S_1F_Back", "SM_PG_Wall", (0, 700, 300), 0, collection, root)
    place_piece("2S_1F_Back2", "SM_PG_Wall_Half", (400, 700, 300), 0, collection, root)
    place_piece("2S_1F_Left", "SM_PG_Wall_Window", (0, 0, 300), 90, collection, root)
    place_piece("2S_1F_Left2", "SM_PG_Wall_Window", (0, 400, 300), 90, collection, root)
    place_piece("2S_1F_Right", "SM_PG_Wall", (700, 0, 300), 90, collection, root)
    place_piece("2S_1F_Right2", "SM_PG_Wall", (700, 400, 300), 90, collection, root)
    # First floor deck
    place_piece("2S_Floor_1", "SM_PG_Floor_Wood", (150, 150, 300), 0, collection, root)

    # --- Internal stair ---
    place_piece("2S_Stair", "SM_PG_Stair_Stone", (500, 100, 0), 0, collection, root)

    # --- Roof (flat for rooftop access) ---
    place_piece("2S_Roof_Flat", "SM_PG_Roof_Flat", (0, 0, 600), 0, collection, root)
    place_piece("2S_Roof_Flat2", "SM_PG_Roof_Flat", (400, 0, 600), 0, collection, root)

    # --- Door frames ---
    place_piece("2S_DF_Front", "SM_PG_DoorFrame", (200, 0, 0), 0, collection, root)
    place_piece("2S_DF_Side", "SM_PG_DoorFrame", (700, 200, 0), 90, collection, root)
    place_piece("2S_Door_Front", "SM_PG_Door", (200, 0, 0), 0, collection, root)
    place_piece("2S_Door_Side", "SM_PG_Door", (700, 200, 0), 90, collection, root)

    # --- Balcony on first floor ---
    place_piece("2S_Balcony", "SM_PG_Roof_Flat", (-50, 0, 300), 0, collection, root)

    # Corner pillars
    for i, pos in enumerate([(0,0), (700,0), (0,700), (700,700)]):
        place_piece(f"2S_Pillar_{i}", "SM_PG_Pillar_Stone", (pos[0], pos[1], 0), 0, collection, root)

    return root


def assemble_shop_1(collection):
    """PG_Shop_1: Small shop with open front counter."""
    root = create_empty("PG_Shop_1", (0, 0, 0), collection, 'CUBE', 50)

    # Front = shop front (open counter)
    place_piece("Sh1_Front", "SM_PG_ShopFront", (0, 0, 0), 0, collection, root)
    # Back
    place_piece("Sh1_Back", "SM_PG_Wall", (0, 400, 0), 0, collection, root)
    # Sides
    place_piece("Sh1_Left", "SM_PG_Wall", (0, 0, 0), 90, collection, root)
    place_piece("Sh1_Right", "SM_PG_Wall", (400, 0, 0), 90, collection, root)
    # Floor
    place_piece("Sh1_Floor", "SM_PG_Floor_Stone", (0, 0, 0), 0, collection, root)
    # Roof
    place_piece("Sh1_Roof", "SM_PG_Roof_Flat", (0, 0, 300), 0, collection, root)
    # Wood pillars
    place_piece("Sh1_Pillar1", "SM_PG_Pillar_Wood", (0, 0, 0), 0, collection, root)
    place_piece("Sh1_Pillar2", "SM_PG_Pillar_Wood", (400, 0, 0), 0, collection, root)

    return root


def assemble_shop_2(collection):
    """PG_Shop_2: Shop variant with awning, different wall combo."""
    root = create_empty("PG_Shop_2", (0, 0, 0), collection, 'CUBE', 50)

    place_piece("Sh2_Front", "SM_PG_ShopFront", (0, 0, 0), 0, collection, root)
    place_piece("Sh2_Back", "SM_PG_Wall_Window", (0, 400, 0), 0, collection, root)
    place_piece("Sh2_Left", "SM_PG_Wall", (0, 0, 0), 90, collection, root)
    place_piece("Sh2_Right", "SM_PG_Wall_Half", (500, 0, 0), 90, collection, root)
    place_piece("Sh2_Right2", "SM_PG_Wall_Half", (500, 200, 0), 90, collection, root)
    place_piece("Sh2_Floor", "SM_PG_Floor_Stone", (50, 0, 0), 0, collection, root)
    place_piece("Sh2_Roof", "SM_PG_Roof_Tile", (-30, -50, 300), 0, collection, root)
    place_piece("Sh2_Pillar1", "SM_PG_Pillar_Wood", (0, 0, 0), 0, collection, root)
    place_piece("Sh2_Pillar2", "SM_PG_Pillar_Wood", (500, 0, 0), 0, collection, root)

    return root


def assemble_well(collection):
    """PG_Well: Central courtyard well — low circular structure."""
    root = create_empty("PG_Well", (0, 0, 0), collection, 'CUBE', 50)

    # Well represented as 4 fence segments in a square
    place_piece("Well_Wall_N", "SM_PG_Fence_Stone", (-100, 100, 0), 0, collection, root)
    place_piece("Well_Wall_S", "SM_PG_Fence_Stone", (-100, -100, 0), 0, collection, root)
    place_piece("Well_Wall_E", "SM_PG_Fence_Stone", (100, -100, 0), 90, collection, root)
    place_piece("Well_Wall_W", "SM_PG_Fence_Stone", (-100, -100, 0), 90, collection, root)
    # Pillar posts
    place_piece("Well_Post1", "SM_PG_Pillar_Wood", (-100, -100, 0), 0, collection, root)
    place_piece("Well_Post2", "SM_PG_Pillar_Wood", (100, -100, 0), 0, collection, root)
    # Cross beam
    place_piece("Well_Beam", "SM_PG_Fence_Wood", (-100, 0, 200), 0, collection, root)

    return root


def assemble_ruin(collection):
    """PG_Ruin_1: Collapsed building — broken walls, no roof."""
    root = create_empty("PG_Ruin_1", (0, 0, 0), collection, 'CUBE', 50)

    place_piece("Ruin_Wall1", "SM_PG_WallBroken", (0, 0, 0), 0, collection, root)
    place_piece("Ruin_Wall2", "SM_PG_WallBroken", (0, 400, 0), 0, collection, root)
    place_piece("Ruin_Wall3", "SM_PG_Wall_Half", (0, 0, 0), 90, collection, root)
    place_piece("Ruin_Wall4", "SM_PG_WallBroken", (400, 0, 0), 90, collection, root)
    place_piece("Ruin_Floor", "SM_PG_Floor_Stone", (0, 0, 0), 0, collection, root)
    # No roof — collapsed
    # Debris suggestion: scattered fence/broken pieces
    place_piece("Ruin_Debris1", "SM_PG_Fence_Wood", (50, 200, 0), 35, collection, root)
    place_piece("Ruin_Debris2", "SM_PG_Door_Broken", (150, 100, 0), -20, collection, root)

    return root


def assemble_compound(collection):
    """PG_Compound: Low boundary wall with gate entrance."""
    root = create_empty("PG_Compound", (0, 0, 0), collection, 'CUBE', 50)

    # Compound wall segments (L-shaped boundary)
    place_piece("CW_North", "SM_PG_Fence_Stone", (-800, 400, 0), 0, collection, root)
    place_piece("CW_North2", "SM_PG_Fence_Stone", (-400, 400, 0), 0, collection, root)
    place_piece("CW_South", "SM_PG_Fence_Stone", (-800, -400, 0), 0, collection, root)
    place_piece("CW_South2", "SM_PG_Fence_Stone", (-400, -400, 0), 0, collection, root)
    place_piece("CW_West", "SM_PG_Fence_Stone", (-800, -400, 0), 90, collection, root)
    place_piece("CW_West2", "SM_PG_Fence_Stone", (-800, 0, 0), 90, collection, root)
    # Gate entrance
    place_piece("CW_Gate", "SM_PG_Gate", (0, -400, 0), 0, collection, root)

    return root


# ============================================================================
# BUILDING PLACEMENT TABLE (from POI_PuranaGaon.md)
# ============================================================================

BUILDING_PLACEMENTS = [
    # (assembler_func, final_location, rotation_deg)
    (assemble_house_small_1,  (-2500, -2000, 0),  15),
    (assemble_house_small_2,  ( 1500, -1000, 0), -20),
    (assemble_house_small_3,  (-2000,  2000, 0),  45),
    (assemble_house_small_4,  (-1500,  3500, 0), -10),
    (assemble_house_medium_1, (-2000,  -500, 0),   5),
    (assemble_house_medium_2, ( 1000,  2500, 0), -30),
    (assemble_house_twostory, ( 1500,  1000, 0),   0),
    (assemble_shop_1,         ( 1000, -2500, 0),  -5),
    (assemble_shop_2,         (-2500,  1500, 0),  25),
    (assemble_well,           (    0,     0, 0),   0),
    (assemble_ruin,           ( 1500,  3500, 0),  60),
    (assemble_compound,       (    0,  3000, 0),   0),
]


# ============================================================================
# LOOT MARKERS (40 locations from POI_PuranaGaon.md)
# ============================================================================

LOOT_POSITIONS = [
    # Inside PG_House_S_1 (2 spawns)
    (-2300, -1800, 10),
    (-2400, -1900, 10),
    # Inside PG_House_S_2 (2 spawns)
    (1600, -900, 10),
    (1700, -800, 10),
    # Inside PG_House_S_3 (2 spawns)
    (-1900, 2100, 10),
    (-1800, 2200, 10),
    # Inside PG_House_S_4 (3 spawns)
    (-1400, 3600, 10),
    (-1500, 3700, 10),
    (-1300, 3550, 10),
    # Inside PG_House_M_1 (4 spawns)
    (-1900, -400, 10),
    (-1800, -300, 10),
    (-1700, -500, 10),
    (-2000, -200, 10),
    # Inside PG_House_M_2 (4 spawns)
    (1100, 2600, 10),
    (1200, 2700, 10),
    (1000, 2800, 10),
    (1300, 2550, 10),
    # Inside PG_House_2S_1 ground floor (3 spawns)
    (1600, 1100, 10),
    (1700, 1200, 10),
    (1800, 1050, 10),
    # Inside PG_House_2S_1 upper floor (2 spawns)
    (1600, 1100, 310),
    (1700, 1200, 310),
    # Inside PG_Shop_1 (3 spawns — counter area)
    (1100, -2400, 10),
    (1200, -2350, 95),  # Surface spawn (counter height)
    (1050, -2300, 10),
    # Inside PG_Shop_2 (3 spawns)
    (-2400, 1600, 10),
    (-2350, 1700, 95),  # Surface spawn
    (-2450, 1550, 10),
    # At PG_Well (1 spawn)
    (50, 50, 10),
    # Inside PG_Ruin_1 (2 spawns)
    (1600, 3600, 10),
    (1550, 3650, 10),
    # --- Outdoor spawns (9) ---
    # Near well
    (150, -150, 5),
    # Road junction north
    (0, -2800, 5),
    # Behind compound wall
    (-200, 3200, 5),
    # Shop 1 counter exterior
    (900, -2500, 95),
    # Shop 2 table exterior
    (-2600, 1450, 75),
    # Near cart (road edge NW)
    (-2800, -1500, 5),
    # Road edge east
    (2500, 500, 5),
    # Between houses M1 and S1
    (-2200, -1200, 5),
    # South road exit
    (200, 4000, 5),
]


# ============================================================================
# TRAVERSAL ROUTES (5 routes from POI_PuranaGaon.md)
# ============================================================================

TRAVERSAL_ROUTES = {
    "PG_Route_01_MainLane_NS": [
        # Main Lane (N-S): Road entry north → village center → exit south
        (0, -4000, 5),
        (0, -2500, 5),
        (-500, -1500, 5),
        (0, 0, 5),
        (200, 1500, 5),
        (0, 3000, 5),
        (0, 4500, 5),
    ],
    "PG_Route_02_EastLane": [
        # East Lane: Loops around House_2S_1 and shops
        (1000, -3000, 5),
        (1200, -2000, 5),
        (1800, -500, 5),
        (2200, 500, 5),
        (2000, 1500, 5),
        (1500, 2500, 5),
        (1000, 3000, 5),
    ],
    "PG_Route_03_WestLane": [
        # West Lane: Through houses, past compound wall
        (-2800, -2500, 5),
        (-2500, -1000, 5),
        (-2200, 0, 5),
        (-2500, 1500, 5),
        (-2000, 2500, 5),
        (-1500, 3500, 5),
        (-500, 4000, 5),
    ],
    "PG_Route_04_RooftopRoute": [
        # Rooftop Route: House_2S_1 roof area
        (1500, 1000, 620),   # Rooftop of 2-story house
        (1200, 800, 310),    # First floor
        (1000, -2000, 310),  # Jump to shop roof (future)
        (1000, -2500, 310),  # Shop 1 roof
    ],
    "PG_Route_05_CourtyardHub": [
        # Courtyard Hub: Central well area connects all lanes
        (-500, 0, 5),
        (0, 0, 5),       # Well center
        (500, 0, 5),
        (0, -500, 5),
        (0, 500, 5),
        (-800, -800, 5),  # To west lane
        (800, -800, 5),   # To east lane
    ],
}


# ============================================================================
# ROAD LAYOUT
# ============================================================================

ROAD_PATHS = {
    "PG_Road_Main_NS": [
        (0, -5000, 0), (0, -3000, 0), (-200, -1000, 0),
        (0, 0, 0), (100, 2000, 0), (0, 3500, 0), (0, 5000, 0),
    ],
    "PG_Road_East_Branch": [
        (0, -1000, 0), (500, -1500, 0), (1500, -2000, 0), (2500, -2500, 0),
    ],
    "PG_Road_West_Branch": [
        (0, 500, 0), (-1000, 800, 0), (-2500, 1500, 0), (-3500, 2000, 0),
    ],
    "PG_Road_South_Exit": [
        (0, 3500, 0), (500, 4000, 0), (1000, 5000, 0),
    ],
    "PG_Path_Courtyard_E": [
        (0, 0, 0), (500, -200, 0), (1500, 500, 0), (2000, 1000, 0),
    ],
    "PG_Path_Courtyard_W": [
        (0, 0, 0), (-800, 200, 0), (-2000, -200, 0), (-2500, -500, 0),
    ],
}


# ============================================================================
# MAIN ASSEMBLY
# ============================================================================

def main():
    print("=" * 60)
    print("KAALRAAT — Purana Gaon Village Assembly")
    print("=" * 60)

    # --- Create collections ---
    root_col = get_or_create_collection("PG_PuranaGaon")
    buildings_col = get_or_create_collection("Buildings", root_col)
    roads_col = get_or_create_collection("Roads", root_col)
    props_col = get_or_create_collection("Props", root_col)
    loot_col = get_or_create_collection("LootMarkers", root_col)
    routes_col = get_or_create_collection("TraversalRoutes", root_col)
    blockout_col = get_or_create_collection("Blockout", root_col)

    # --- Assemble 12 buildings ---
    print("\nAssembling 12 buildings...")
    for i, (assembler, location, rotation) in enumerate(BUILDING_PLACEMENTS):
        bldg_name = assembler.__doc__.split(":")[0].strip() if assembler.__doc__ else f"Building_{i}"
        print(f"  [{i+1}/12] {bldg_name} at {location}, rot={rotation}°")

        building_root = assembler(buildings_col)
        building_root.location = Vector(location)
        building_root.rotation_euler.z = math.radians(rotation)

    # --- Place 40 loot markers ---
    print(f"\nPlacing {len(LOOT_POSITIONS)} loot markers...")
    for i, pos in enumerate(LOOT_POSITIONS):
        name = f"PG_Loot_{i+1:03d}"
        create_empty(name, pos, loot_col, 'SPHERE', 20.0)

    print(f"  Created {len(LOOT_POSITIONS)} loot markers")

    # --- Create 5 traversal routes ---
    print("\nCreating 5 traversal routes...")
    for name, points in TRAVERSAL_ROUTES.items():
        create_curve_route(name, points, routes_col)
        print(f"  {name}: {len(points)} waypoints")

    # --- Create road layout ---
    print("\nCreating road layout...")
    for name, points in ROAD_PATHS.items():
        curve = create_curve_route(name, points, roads_col)
        curve.data.bevel_depth = 50.0  # Road width visualization
        print(f"  {name}: {len(points)} points")

    # --- Create blockout ground plane ---
    print("\nCreating blockout ground...")
    create_ground_plane("PG_Ground", 10000, 12000, (0, 0, -5), blockout_col, "Concrete")

    # --- Summary ---
    building_count = len([o for o in buildings_col.all_objects if o.type == 'EMPTY' and o.parent is None and o.name.startswith("PG_")])
    loot_count = len([o for o in loot_col.all_objects])
    route_count = len([o for o in routes_col.all_objects])

    print("\n" + "=" * 60)
    print("ASSEMBLY COMPLETE")
    print(f"  Buildings:        {len(BUILDING_PLACEMENTS)}")
    print(f"  Loot markers:     {len(LOOT_POSITIONS)}")
    print(f"  Traversal routes: {len(TRAVERSAL_ROUTES)}")
    print(f"  Road segments:    {len(ROAD_PATHS)}")
    print(f"  Total objects:    {len(bpy.data.objects)}")
    print(f"\nSave as: Assets/Blender/PuranaGaon/PG_PuranaGaon_Map.blend")
    print("=" * 60)


if __name__ == "__main__":
    main()
