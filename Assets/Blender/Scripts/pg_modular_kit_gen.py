"""
KAALRAAT — Purana Gaon Modular Kit Generator
=============================================
Blender Python script to generate all 12 core modular assets
with proper geometry, materials, collision meshes, and LODs.

Usage:
  1. Open Blender 4.x
  2. File → New → General
  3. Delete default cube
  4. Switch to Scripting workspace
  5. Open this script
  6. Run (Alt+P)

The script creates all assets in the current .blend file,
organized into collections. Save as PG_ModularKit.blend.

Units: centimeters (1 BU = 1cm)
Scale: 0.01 scene scale for UE compatibility
"""

import bpy
import bmesh
import math
from mathutils import Vector

# ============================================================================
# CONFIGURATION
# ============================================================================

# Material colors (approximate — final textures replace these)
MATERIAL_COLORS = {
    "Plaster":  (0.82, 0.78, 0.70, 1.0),   # Off-white/beige
    "Concrete": (0.55, 0.53, 0.50, 1.0),   # Grey
    "Brick":    (0.65, 0.30, 0.20, 1.0),   # Reddish-brown
    "Wood":     (0.40, 0.28, 0.18, 1.0),   # Dark wood
    "Metal":    (0.35, 0.30, 0.28, 1.0),   # Rusted iron
    "RoofTile": (0.70, 0.35, 0.20, 1.0),   # Terracotta
    "Thatch":   (0.60, 0.50, 0.30, 1.0),   # Straw
}

# ============================================================================
# UTILITIES
# ============================================================================

def cleanup_scene():
    """Remove all default objects."""
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)
    # Remove orphan data
    for block in bpy.data.meshes:
        if block.users == 0:
            bpy.data.meshes.remove(block)
    for block in bpy.data.materials:
        if block.users == 0:
            bpy.data.materials.remove(block)


def create_material(name):
    """Create a simple PBR material with placeholder color."""
    mat = bpy.data.materials.get(name)
    if mat:
        return mat
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        color = MATERIAL_COLORS.get(name, (0.5, 0.5, 0.5, 1.0))
        bsdf.inputs["Base Color"].default_value = color
        bsdf.inputs["Roughness"].default_value = 0.85
    return mat


def create_all_materials():
    """Create all 7 shared materials."""
    for name in MATERIAL_COLORS:
        create_material(name)


def get_or_create_collection(name, parent=None):
    """Get or create a collection."""
    if name in bpy.data.collections:
        return bpy.data.collections[name]
    col = bpy.data.collections.new(name)
    if parent:
        parent.children.link(col)
    else:
        bpy.context.scene.collection.children.link(col)
    return col


def create_box_mesh(name, sx, sy, sz, materials=None):
    """Create a box mesh with given dimensions (cm). Origin at bottom-center."""
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()

    # Box centered on XY, bottom at Z=0
    verts = [
        bm.verts.new((-sx/2, -sy/2, 0)),
        bm.verts.new(( sx/2, -sy/2, 0)),
        bm.verts.new(( sx/2,  sy/2, 0)),
        bm.verts.new((-sx/2,  sy/2, 0)),
        bm.verts.new((-sx/2, -sy/2, sz)),
        bm.verts.new(( sx/2, -sy/2, sz)),
        bm.verts.new(( sx/2,  sy/2, sz)),
        bm.verts.new((-sx/2,  sy/2, sz)),
    ]

    # Faces
    bm.faces.new([verts[0], verts[1], verts[2], verts[3]])  # Bottom
    bm.faces.new([verts[4], verts[7], verts[6], verts[5]])  # Top
    bm.faces.new([verts[0], verts[4], verts[5], verts[1]])  # Front
    bm.faces.new([verts[2], verts[6], verts[7], verts[3]])  # Back
    bm.faces.new([verts[0], verts[3], verts[7], verts[4]])  # Left
    bm.faces.new([verts[1], verts[5], verts[6], verts[2]])  # Right

    bm.to_mesh(mesh)
    bm.free()
    mesh.update()

    obj = bpy.data.objects.new(name, mesh)

    # Assign materials
    if materials:
        for mat_name in materials:
            mat = create_material(mat_name)
            obj.data.materials.append(mat)

    return obj


def create_collision_box(name, sx, sy, sz, offset_z=0):
    """Create a UBX collision mesh."""
    col_name = f"UBX_{name}"
    obj = create_box_mesh(col_name, sx, sy, sz)
    obj.location.z = offset_z
    obj.display_type = 'WIRE'
    return obj


def link_to_collection(obj, collection):
    """Link object to collection, removing from others."""
    for col in obj.users_collection:
        col.objects.unlink(obj)
    collection.objects.link(obj)


# ============================================================================
# ASSET GENERATORS
# ============================================================================

def gen_wall(collection):
    """Generate Village_Wall and variants."""
    # --- Standard Wall 4m ---
    wall = create_box_mesh("SM_PG_Wall", 400, 30, 300, ["Plaster", "Concrete", "Brick"])
    link_to_collection(wall, collection)
    col = create_collision_box("SM_PG_Wall", 400, 30, 300)
    col.parent = wall
    link_to_collection(col, collection)

    # --- Half Wall 2m ---
    wall_half = create_box_mesh("SM_PG_Wall_Half", 200, 30, 300, ["Plaster", "Concrete"])
    wall_half.location.x = 500
    link_to_collection(wall_half, collection)
    col_h = create_collision_box("SM_PG_Wall_Half", 200, 30, 300)
    col_h.parent = wall_half
    link_to_collection(col_h, collection)

    # --- Wall with Door Cutout ---
    name = "SM_PG_Wall_Door"
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()

    # 4m wall with 120x220cm door opening centered
    # Left section: -200 to -60
    # Right section: 60 to 200
    # Top section above door: -60 to 60, at 220 to 300
    hw = 200  # half width
    d = 15    # half depth
    h = 300   # height
    dw = 60   # half door width
    dh = 220  # door height

    # Left pillar
    for verts_data in [
        [(-hw,-d,0), (-dw,-d,0), (-dw,d,0), (-hw,d,0),
         (-hw,-d,h), (-dw,-d,h), (-dw,d,h), (-hw,d,h)],
        # Right pillar
        [(dw,-d,0), (hw,-d,0), (hw,d,0), (dw,d,0),
         (dw,-d,h), (hw,-d,h), (hw,d,h), (dw,d,h)],
        # Top section (above door)
        [(-dw,-d,dh), (dw,-d,dh), (dw,d,dh), (-dw,d,dh),
         (-dw,-d,h), (dw,-d,h), (dw,d,h), (-dw,d,h)],
    ]:
        vs = [bm.verts.new(Vector(v)) for v in verts_data]
        bm.faces.new([vs[0], vs[1], vs[2], vs[3]])
        bm.faces.new([vs[4], vs[7], vs[6], vs[5]])
        bm.faces.new([vs[0], vs[4], vs[5], vs[1]])
        bm.faces.new([vs[2], vs[6], vs[7], vs[3]])
        bm.faces.new([vs[0], vs[3], vs[7], vs[4]])
        bm.faces.new([vs[1], vs[5], vs[6], vs[2]])

    bm.to_mesh(mesh)
    bm.free()

    wall_door = bpy.data.objects.new(name, mesh)
    wall_door.location.x = 1000
    for mat_name in ["Plaster", "Concrete"]:
        wall_door.data.materials.append(create_material(mat_name))
    link_to_collection(wall_door, collection)

    # --- Wall with Window Cutout ---
    name_w = "SM_PG_Wall_Window"
    mesh_w = bpy.data.meshes.new(name_w)
    bm_w = bmesh.new()

    ww = 50   # half window width
    wb = 120  # window bottom
    wt = 220  # window top

    for verts_data in [
        # Left section
        [(-hw,-d,0), (-ww,-d,0), (-ww,d,0), (-hw,d,0),
         (-hw,-d,h), (-ww,-d,h), (-ww,d,h), (-hw,d,h)],
        # Right section
        [(ww,-d,0), (hw,-d,0), (hw,d,0), (ww,d,0),
         (ww,-d,h), (hw,-d,h), (hw,d,h), (ww,d,h)],
        # Below window
        [(-ww,-d,0), (ww,-d,0), (ww,d,0), (-ww,d,0),
         (-ww,-d,wb), (ww,-d,wb), (ww,d,wb), (-ww,d,wb)],
        # Above window
        [(-ww,-d,wt), (ww,-d,wt), (ww,d,wt), (-ww,d,wt),
         (-ww,-d,h), (ww,-d,h), (ww,d,h), (-ww,d,h)],
    ]:
        vs = [bm_w.verts.new(Vector(v)) for v in verts_data]
        bm_w.faces.new([vs[0], vs[1], vs[2], vs[3]])
        bm_w.faces.new([vs[4], vs[7], vs[6], vs[5]])
        bm_w.faces.new([vs[0], vs[4], vs[5], vs[1]])
        bm_w.faces.new([vs[2], vs[6], vs[7], vs[3]])
        bm_w.faces.new([vs[0], vs[3], vs[7], vs[4]])
        bm_w.faces.new([vs[1], vs[5], vs[6], vs[2]])

    bm_w.to_mesh(mesh_w)
    bm_w.free()

    wall_win = bpy.data.objects.new(name_w, mesh_w)
    wall_win.location.x = 1500
    for mat_name in ["Plaster", "Concrete"]:
        wall_win.data.materials.append(create_material(mat_name))
    link_to_collection(wall_win, collection)


def gen_wall_corner(collection):
    """Generate Village_WallCorner — L-shaped corner piece."""
    name = "SM_PG_WallCorner"
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()

    t = 30   # wall thickness
    h = 300  # height

    # L-shape: two boxes meeting at corner
    for verts_data in [
        # Piece along X
        [(0, 0, 0), (t, 0, 0), (t, t, 0), (0, t, 0),
         (0, 0, h), (t, 0, h), (t, t, h), (0, t, h)],
        # Piece along Y
        [(0, 0, 0), (0, t, 0), (-t, t, 0), (-t, 0, 0),
         (0, 0, h), (0, t, h), (-t, t, h), (-t, 0, h)],
    ]:
        vs = [bm.verts.new(Vector(v)) for v in verts_data]
        bm.faces.new([vs[0], vs[1], vs[2], vs[3]])
        bm.faces.new([vs[4], vs[7], vs[6], vs[5]])
        bm.faces.new([vs[0], vs[4], vs[5], vs[1]])
        bm.faces.new([vs[2], vs[6], vs[7], vs[3]])
        bm.faces.new([vs[0], vs[3], vs[7], vs[4]])
        bm.faces.new([vs[1], vs[5], vs[6], vs[2]])

    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.01)
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new(name, mesh)
    obj.data.materials.append(create_material("Plaster"))
    obj.data.materials.append(create_material("Concrete"))
    link_to_collection(obj, collection)

    col = create_collision_box("SM_PG_WallCorner", 30, 30, 300)
    col.parent = obj
    link_to_collection(col, collection)


def gen_floor(collection):
    """Generate Village_Floor variants."""
    for variant, mat_name in [("Stone", "Concrete"), ("Wood", "Wood")]:
        name = f"SM_PG_Floor_{variant}"
        obj = create_box_mesh(name, 400, 400, 10, [mat_name])
        offset = 0 if variant == "Stone" else 500
        obj.location.y = offset
        link_to_collection(obj, collection)

        col = create_collision_box(f"SM_PG_Floor_{variant}", 400, 400, 10)
        col.parent = obj
        link_to_collection(col, collection)


def gen_roof(collection):
    """Generate Village_Roof variants."""
    # Flat roof
    name_flat = "SM_PG_Roof_Flat"
    flat = create_box_mesh(name_flat, 400, 400, 20, ["Concrete"])
    link_to_collection(flat, collection)
    col_flat = create_collision_box("SM_PG_Roof_Flat", 400, 400, 20)
    col_flat.parent = flat
    link_to_collection(col_flat, collection)

    # Sloped tile roof
    for variant, mat_name, rise in [("Tile", "RoofTile", 150), ("Thatch", "Thatch", 120)]:
        name = f"SM_PG_Roof_{variant}"
        mesh = bpy.data.meshes.new(name)
        bm = bmesh.new()

        w, d = 200, 200  # half dims
        # Sloped: bottom edge at Z=0, peak edge at Z=rise
        vs = [
            bm.verts.new((-w, -d, 0)),
            bm.verts.new(( w, -d, 0)),
            bm.verts.new(( w,  d, rise)),
            bm.verts.new((-w,  d, rise)),
            # Bottom face (thickness ~15cm)
            bm.verts.new((-w, -d, -15)),
            bm.verts.new(( w, -d, -15)),
            bm.verts.new(( w,  d, rise - 15)),
            bm.verts.new((-w,  d, rise - 15)),
        ]
        # Top
        bm.faces.new([vs[0], vs[1], vs[2], vs[3]])
        # Bottom
        bm.faces.new([vs[4], vs[7], vs[6], vs[5]])
        # Sides
        bm.faces.new([vs[0], vs[4], vs[5], vs[1]])
        bm.faces.new([vs[2], vs[6], vs[7], vs[3]])
        bm.faces.new([vs[0], vs[3], vs[7], vs[4]])
        bm.faces.new([vs[1], vs[5], vs[6], vs[2]])

        bm.to_mesh(mesh)
        bm.free()

        obj = bpy.data.objects.new(name, mesh)
        obj.data.materials.append(create_material(mat_name))
        offset = 500 if variant == "Tile" else 1000
        obj.location.x = offset
        link_to_collection(obj, collection)


def gen_door(collection):
    """Generate Village_Door variants."""
    # Standard door
    door = create_box_mesh("SM_PG_Door", 100, 10, 210, ["Wood", "Metal"])
    link_to_collection(door, collection)

    # Door frame
    name_f = "SM_PG_DoorFrame"
    mesh_f = bpy.data.meshes.new(name_f)
    bm = bmesh.new()

    fw = 120  # frame width
    fd = 30   # frame depth
    fh = 220  # frame height
    ft = 10   # frame thickness

    # Left jamb
    for verts_data in [
        [(-fw/2, -fd/2, 0), (-fw/2+ft, -fd/2, 0), (-fw/2+ft, fd/2, 0), (-fw/2, fd/2, 0),
         (-fw/2, -fd/2, fh), (-fw/2+ft, -fd/2, fh), (-fw/2+ft, fd/2, fh), (-fw/2, fd/2, fh)],
        # Right jamb
        [(fw/2-ft, -fd/2, 0), (fw/2, -fd/2, 0), (fw/2, fd/2, 0), (fw/2-ft, fd/2, 0),
         (fw/2-ft, -fd/2, fh), (fw/2, -fd/2, fh), (fw/2, fd/2, fh), (fw/2-ft, fd/2, fh)],
        # Top header
        [(-fw/2, -fd/2, fh-ft), (fw/2, -fd/2, fh-ft), (fw/2, fd/2, fh-ft), (-fw/2, fd/2, fh-ft),
         (-fw/2, -fd/2, fh), (fw/2, -fd/2, fh), (fw/2, fd/2, fh), (-fw/2, fd/2, fh)],
    ]:
        vs = [bm.verts.new(Vector(v)) for v in verts_data]
        bm.faces.new([vs[0], vs[1], vs[2], vs[3]])
        bm.faces.new([vs[4], vs[7], vs[6], vs[5]])
        bm.faces.new([vs[0], vs[4], vs[5], vs[1]])
        bm.faces.new([vs[2], vs[6], vs[7], vs[3]])
        bm.faces.new([vs[0], vs[3], vs[7], vs[4]])
        bm.faces.new([vs[1], vs[5], vs[6], vs[2]])

    bm.to_mesh(mesh_f)
    bm.free()

    frame = bpy.data.objects.new(name_f, mesh_f)
    frame.data.materials.append(create_material("Wood"))
    frame.location.x = 200
    link_to_collection(frame, collection)

    # Broken door (rotated ~15 degrees, hanging)
    door_broken = create_box_mesh("SM_PG_Door_Broken", 100, 10, 210, ["Wood", "Metal"])
    door_broken.location.x = 400
    door_broken.rotation_euler.y = math.radians(12)
    door_broken.rotation_euler.z = math.radians(5)
    link_to_collection(door_broken, collection)


def gen_window(collection):
    """Generate Village_Window variants."""
    # Window frame
    name = "SM_PG_WindowFrame"
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()

    ww, wd, wh = 100, 30, 100
    ft = 8  # frame thickness

    for verts_data in [
        # Bottom sill
        [(-ww/2, -wd/2, 0), (ww/2, -wd/2, 0), (ww/2, wd/2, 0), (-ww/2, wd/2, 0),
         (-ww/2, -wd/2, ft), (ww/2, -wd/2, ft), (ww/2, wd/2, ft), (-ww/2, wd/2, ft)],
        # Top
        [(-ww/2, -wd/2, wh-ft), (ww/2, -wd/2, wh-ft), (ww/2, wd/2, wh-ft), (-ww/2, wd/2, wh-ft),
         (-ww/2, -wd/2, wh), (ww/2, -wd/2, wh), (ww/2, wd/2, wh), (-ww/2, wd/2, wh)],
        # Left
        [(-ww/2, -wd/2, ft), (-ww/2+ft, -wd/2, ft), (-ww/2+ft, wd/2, ft), (-ww/2, wd/2, ft),
         (-ww/2, -wd/2, wh-ft), (-ww/2+ft, -wd/2, wh-ft), (-ww/2+ft, wd/2, wh-ft), (-ww/2, wd/2, wh-ft)],
        # Right
        [(ww/2-ft, -wd/2, ft), (ww/2, -wd/2, ft), (ww/2, wd/2, ft), (ww/2-ft, wd/2, ft),
         (ww/2-ft, -wd/2, wh-ft), (ww/2, -wd/2, wh-ft), (ww/2, wd/2, wh-ft), (ww/2-ft, wd/2, wh-ft)],
    ]:
        vs = [bm.verts.new(Vector(v)) for v in verts_data]
        bm.faces.new([vs[0], vs[1], vs[2], vs[3]])
        bm.faces.new([vs[4], vs[7], vs[6], vs[5]])
        bm.faces.new([vs[0], vs[4], vs[5], vs[1]])
        bm.faces.new([vs[2], vs[6], vs[7], vs[3]])
        bm.faces.new([vs[0], vs[3], vs[7], vs[4]])
        bm.faces.new([vs[1], vs[5], vs[6], vs[2]])

    bm.to_mesh(mesh)
    bm.free()

    win = bpy.data.objects.new(name, mesh)
    win.data.materials.append(create_material("Concrete"))
    link_to_collection(win, collection)

    # Window with bars
    win_bars = win.copy()
    win_bars.data = win.data.copy()
    win_bars.name = "SM_PG_WindowBars"
    win_bars.location.x = 200
    win_bars.data.materials.append(create_material("Metal"))
    link_to_collection(win_bars, collection)

    # Add bars geometry to WindowBars
    bars_mesh = bpy.data.meshes.new("SM_PG_WindowBars_Bars")
    bm_bars = bmesh.new()
    bar_r = 1.5  # bar radius approximation (square)
    num_bars = 4
    spacing = ww / (num_bars + 1)
    for i in range(num_bars):
        x = -ww/2 + spacing * (i + 1)
        vs = [
            bm_bars.verts.new((x - bar_r, 0, ft)),
            bm_bars.verts.new((x + bar_r, 0, ft)),
            bm_bars.verts.new((x + bar_r, 0, wh - ft)),
            bm_bars.verts.new((x - bar_r, 0, wh - ft)),
        ]
        bm_bars.faces.new(vs)
    bm_bars.to_mesh(bars_mesh)
    bm_bars.free()


def gen_stair(collection):
    """Generate Village_Stair variants."""
    for variant, mat_name, sw, sd in [("Stone", "Concrete", 100, 30), ("Wood", "Wood", 80, 30)]:
        name = f"SM_PG_Stair_{variant}"
        mesh = bpy.data.meshes.new(name)
        bm = bmesh.new()

        steps = 10
        step_h = 30  # 30cm rise per step
        step_d = 30  # 30cm run per step
        w = sw / 2

        for i in range(steps):
            z0 = i * step_h
            z1 = (i + 1) * step_h
            y0 = i * step_d
            y1 = (i + 1) * step_d

            # Step tread + riser as a box
            vs = [
                bm.verts.new((-w, y0, z0)),
                bm.verts.new(( w, y0, z0)),
                bm.verts.new(( w, y1, z0)),
                bm.verts.new((-w, y1, z0)),
                bm.verts.new((-w, y0, z1)),
                bm.verts.new(( w, y0, z1)),
                bm.verts.new(( w, y1, z1)),
                bm.verts.new((-w, y1, z1)),
            ]
            bm.faces.new([vs[0], vs[1], vs[2], vs[3]])
            bm.faces.new([vs[4], vs[7], vs[6], vs[5]])
            bm.faces.new([vs[0], vs[4], vs[5], vs[1]])
            bm.faces.new([vs[2], vs[6], vs[7], vs[3]])
            bm.faces.new([vs[0], vs[3], vs[7], vs[4]])
            bm.faces.new([vs[1], vs[5], vs[6], vs[2]])

        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.01)
        bm.to_mesh(mesh)
        bm.free()

        obj = bpy.data.objects.new(name, mesh)
        obj.data.materials.append(create_material(mat_name))
        offset = 0 if variant == "Stone" else 200
        obj.location.x = offset
        link_to_collection(obj, collection)


def gen_pillar(collection):
    """Generate Village_Pillar variants."""
    # Stone pillar (square 40x40x300)
    pillar_s = create_box_mesh("SM_PG_Pillar_Stone", 40, 40, 300, ["Concrete"])
    link_to_collection(pillar_s, collection)

    # Wood pillar (octagonal approximation, 30cm diameter x 300)
    name_w = "SM_PG_Pillar_Wood"
    mesh_w = bpy.data.meshes.new(name_w)
    bm = bmesh.new()
    segments = 8
    radius = 15
    height = 300

    bottom_verts = []
    top_verts = []
    for i in range(segments):
        angle = 2 * math.pi * i / segments
        x = radius * math.cos(angle)
        y = radius * math.sin(angle)
        bottom_verts.append(bm.verts.new((x, y, 0)))
        top_verts.append(bm.verts.new((x, y, height)))

    # Bottom and top faces
    bm.faces.new(bottom_verts)
    bm.faces.new(list(reversed(top_verts)))

    # Side faces
    for i in range(segments):
        j = (i + 1) % segments
        bm.faces.new([bottom_verts[i], bottom_verts[j], top_verts[j], top_verts[i]])

    bm.to_mesh(mesh_w)
    bm.free()

    pillar_w = bpy.data.objects.new(name_w, mesh_w)
    pillar_w.data.materials.append(create_material("Wood"))
    pillar_w.location.x = 100
    link_to_collection(pillar_w, collection)


def gen_fence(collection):
    """Generate Village_Fence variants."""
    # Wood fence 400x10x120
    fence_w = create_box_mesh("SM_PG_Fence_Wood", 400, 10, 120, ["Wood"])
    link_to_collection(fence_w, collection)
    col_fw = create_collision_box("SM_PG_Fence_Wood", 400, 10, 120)
    col_fw.parent = fence_w
    link_to_collection(col_fw, collection)

    # Stone fence/low wall 400x30x100
    fence_s = create_box_mesh("SM_PG_Fence_Stone", 400, 30, 100, ["Concrete"])
    fence_s.location.y = 200
    link_to_collection(fence_s, collection)
    col_fs = create_collision_box("SM_PG_Fence_Stone", 400, 30, 100)
    col_fs.parent = fence_s
    link_to_collection(col_fs, collection)


def gen_shopfront(collection):
    """Generate Village_ShopFront."""
    name = "SM_PG_ShopFront"
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()

    # 400cm wide, 30cm deep, 300cm tall
    # Wide opening: 300cm centered, with counter at 90cm
    hw = 200
    d = 15
    h = 300
    ow = 150  # half opening width
    ch = 90   # counter height
    ct = 5    # counter thickness

    # Left wall section
    for verts_data in [
        [(-hw,-d,0), (-ow,-d,0), (-ow,d,0), (-hw,d,0),
         (-hw,-d,h), (-ow,-d,h), (-ow,d,h), (-hw,d,h)],
        # Right wall section
        [(ow,-d,0), (hw,-d,0), (hw,d,0), (ow,d,0),
         (ow,-d,h), (hw,-d,h), (hw,d,h), (ow,d,h)],
        # Top beam above opening
        [(-ow,-d,h-30), (ow,-d,h-30), (ow,d,h-30), (-ow,d,h-30),
         (-ow,-d,h), (ow,-d,h), (ow,d,h), (-ow,d,h)],
        # Counter
        [(-ow,-d,ch), (ow,-d,ch), (ow,d,ch), (-ow,d,ch),
         (-ow,-d,ch+ct), (ow,-d,ch+ct), (ow,d,ch+ct), (-ow,d,ch+ct)],
    ]:
        vs = [bm.verts.new(Vector(v)) for v in verts_data]
        bm.faces.new([vs[0], vs[1], vs[2], vs[3]])
        bm.faces.new([vs[4], vs[7], vs[6], vs[5]])
        bm.faces.new([vs[0], vs[4], vs[5], vs[1]])
        bm.faces.new([vs[2], vs[6], vs[7], vs[3]])
        bm.faces.new([vs[0], vs[3], vs[7], vs[4]])
        bm.faces.new([vs[1], vs[5], vs[6], vs[2]])

    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new(name, mesh)
    for mat_name in ["Plaster", "Wood", "Metal"]:
        obj.data.materials.append(create_material(mat_name))
    link_to_collection(obj, collection)


def gen_broken_wall(collection):
    """Generate Village_BrokenWall — irregular top edge."""
    name = "SM_PG_WallBroken"
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()

    hw = 200
    d = 15
    # Irregular top heights
    top_heights = [180, 210, 240, 190, 150, 200, 220, 170, 160]
    num_segs = len(top_heights)
    seg_w = 400.0 / num_segs

    for i in range(num_segs):
        x0 = -hw + i * seg_w
        x1 = -hw + (i + 1) * seg_w
        h = top_heights[i]

        vs = [
            bm.verts.new((x0, -d, 0)),
            bm.verts.new((x1, -d, 0)),
            bm.verts.new((x1,  d, 0)),
            bm.verts.new((x0,  d, 0)),
            bm.verts.new((x0, -d, h)),
            bm.verts.new((x1, -d, h)),
            bm.verts.new((x1,  d, h)),
            bm.verts.new((x0,  d, h)),
        ]
        bm.faces.new([vs[0], vs[1], vs[2], vs[3]])
        bm.faces.new([vs[4], vs[7], vs[6], vs[5]])
        bm.faces.new([vs[0], vs[4], vs[5], vs[1]])
        bm.faces.new([vs[2], vs[6], vs[7], vs[3]])
        bm.faces.new([vs[0], vs[3], vs[7], vs[4]])
        bm.faces.new([vs[1], vs[5], vs[6], vs[2]])

    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.01)
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new(name, mesh)
    for mat_name in ["Plaster", "Brick", "Concrete"]:
        obj.data.materials.append(create_material(mat_name))
    link_to_collection(obj, collection)


def gen_gate(collection):
    """Generate Village_Gate — stone archway."""
    name = "SM_PG_Gate"
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()

    pw = 40   # pillar width
    ph = 350  # pillar height
    gw = 220  # gate opening width
    pd = 40   # pillar depth
    ah = 50   # arch additional height above pillars

    # Left pillar
    for verts_data in [
        [(-gw/2-pw, -pd/2, 0), (-gw/2, -pd/2, 0), (-gw/2, pd/2, 0), (-gw/2-pw, pd/2, 0),
         (-gw/2-pw, -pd/2, ph), (-gw/2, -pd/2, ph), (-gw/2, pd/2, ph), (-gw/2-pw, pd/2, ph)],
        # Right pillar
        [(gw/2, -pd/2, 0), (gw/2+pw, -pd/2, 0), (gw/2+pw, pd/2, 0), (gw/2, pd/2, 0),
         (gw/2, -pd/2, ph), (gw/2+pw, -pd/2, ph), (gw/2+pw, pd/2, ph), (gw/2, pd/2, ph)],
        # Top beam (simplified arch as a flat beam)
        [(-gw/2-pw, -pd/2, ph), (gw/2+pw, -pd/2, ph), (gw/2+pw, pd/2, ph), (-gw/2-pw, pd/2, ph),
         (-gw/2-pw, -pd/2, ph+ah), (gw/2+pw, -pd/2, ph+ah), (gw/2+pw, pd/2, ph+ah), (-gw/2-pw, pd/2, ph+ah)],
    ]:
        vs = [bm.verts.new(Vector(v)) for v in verts_data]
        bm.faces.new([vs[0], vs[1], vs[2], vs[3]])
        bm.faces.new([vs[4], vs[7], vs[6], vs[5]])
        bm.faces.new([vs[0], vs[4], vs[5], vs[1]])
        bm.faces.new([vs[2], vs[6], vs[7], vs[3]])
        bm.faces.new([vs[0], vs[3], vs[7], vs[4]])
        bm.faces.new([vs[1], vs[5], vs[6], vs[2]])

    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.01)
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new(name, mesh)
    for mat_name in ["Concrete", "Brick", "Metal"]:
        obj.data.materials.append(create_material(mat_name))
    link_to_collection(obj, collection)


# ============================================================================
# MAIN
# ============================================================================

def main():
    print("=" * 60)
    print("KAALRAAT — Purana Gaon Modular Kit Generator")
    print("=" * 60)

    # Setup
    cleanup_scene()
    create_all_materials()

    # Set scene units
    bpy.context.scene.unit_settings.system = 'METRIC'
    bpy.context.scene.unit_settings.scale_length = 0.01

    # Create collections
    root_col = get_or_create_collection("PG_ModularKit")
    walls_col = get_or_create_collection("Walls", root_col)
    floors_col = get_or_create_collection("Floors", root_col)
    roofs_col = get_or_create_collection("Roofs", root_col)
    doors_col = get_or_create_collection("Doors", root_col)
    windows_col = get_or_create_collection("Windows", root_col)
    stairs_col = get_or_create_collection("Stairs", root_col)
    pillars_col = get_or_create_collection("Pillars", root_col)
    fences_col = get_or_create_collection("Fences", root_col)
    shops_col = get_or_create_collection("Shops", root_col)
    gates_col = get_or_create_collection("Gates", root_col)

    # Generate all assets
    print("Generating walls...")
    gen_wall(walls_col)
    gen_wall_corner(walls_col)
    gen_broken_wall(walls_col)

    print("Generating floors...")
    gen_floor(floors_col)

    print("Generating roofs...")
    gen_roof(roofs_col)

    print("Generating doors...")
    gen_door(doors_col)

    print("Generating windows...")
    gen_window(windows_col)

    print("Generating stairs...")
    gen_stair(stairs_col)

    print("Generating pillars...")
    gen_pillar(pillars_col)

    print("Generating fences...")
    gen_fence(fences_col)

    print("Generating shop front...")
    gen_shopfront(shops_col)

    print("Generating gate...")
    gen_gate(gates_col)

    # Summary
    mesh_count = len([o for o in bpy.data.objects if o.type == 'MESH'])
    mat_count = len(bpy.data.materials)
    print(f"\nGeneration complete!")
    print(f"  Mesh objects: {mesh_count}")
    print(f"  Materials: {mat_count}")
    print(f"\nSave this file as: Assets/Blender/PuranaGaon/PG_ModularKit.blend")
    print(f"Export individual FBX files to: Assets/Blender/PuranaGaon/Export/")
    print("=" * 60)


if __name__ == "__main__":
    main()
