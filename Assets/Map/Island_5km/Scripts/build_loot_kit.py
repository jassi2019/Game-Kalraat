"""Loot ka saaman (apna, original): helmet, vest, bag (Lv1/2/3 alag rang), bandage, first-aid, energy drink.
Run: blender -b --python build_loot_kit.py -- <output_folder>
Har cheez zameen z=0 par, beech mein origin, asli naap (metre).
"""
import bpy, sys, os, math
OUT = sys.argv[sys.argv.index("--") + 1]; os.makedirs(OUT, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
MATS = {}


def M(name, rgb, rough=0.7, metal=0.0):
    if name not in MATS:
        m = bpy.data.materials.new(name); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']
        b.inputs['Base Color'].default_value = (*rgb, 1); b.inputs['Roughness'].default_value = rough; b.inputs['Metallic'].default_value = metal
        m.diffuse_color = (*rgb, 1); MATS[name] = m
    return MATS[name]


parts = []


def add(o, mat):
    o.data.materials.append(mat); parts.append(o); bpy.ops.object.shade_smooth(); return o


def cube(sx, sy, sz, loc, mat, bevel=0.01):
    bpy.ops.mesh.primitive_cube_add(size=1, location=(loc[0], loc[1], loc[2] + sz / 2)); o = bpy.context.active_object; o.scale = (sx, sy, sz)
    bpy.ops.object.transform_apply(scale=True)
    if bevel: m = o.modifiers.new('b', 'BEVEL'); m.width = bevel; m.segments = 3
    return add(o, mat)


def cyl(r, h, loc, mat, seg=24, rot=None):
    bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=h, vertices=seg, location=(loc[0], loc[1], loc[2] + (0 if rot else h / 2)))
    o = bpy.context.active_object
    if rot: o.rotation_euler = rot
    return add(o, mat)


def finish(name, rx=0.0):
    global parts
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts: o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]; bpy.ops.object.convert(target='MESH'); bpy.ops.object.join()
    o = bpy.context.active_object; o.name = name; o.rotation_euler.x = math.radians(rx); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    if rx: o.location.z -= min((o.matrix_world @ v.co).z for v in o.data.vertices); bpy.ops.object.transform_apply(location=True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + ".fbx"), use_selection=True, mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z', add_leaf_bones=False, bake_space_transform=True)
    print("LOOT", name, [round(d, 2) for d in o.dimensions]); bpy.data.objects.remove(o, do_unlink=True); parts = []


LV = {1: (0.32, 0.36, 0.22), 2: (0.18, 0.22, 0.28), 3: (0.10, 0.10, 0.11)}      # Lv1 hara-khaki, Lv2 neela-dhoosar, Lv3 kaala
for lv, c in LV.items():
    body = M(f"Gear_Lv{lv}", c, 0.6); strap = M("Strap", (0.05, 0.05, 0.05), 0.8); metal = M("Buckle", (0.6, 0.55, 0.45), 0.35, 0.8)
    # helmet: aadha gola + kinara + patta
    bpy.ops.mesh.primitive_uv_sphere_add(radius=0.14, segments=32, ring_count=16, location=(0, 0, 0.0)); h = bpy.context.active_object
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='DESELECT'); bpy.ops.object.mode_set(mode='OBJECT')
    for v in h.data.vertices: v.select = v.co.z < -0.005
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.delete(type='VERT'); bpy.ops.object.mode_set(mode='OBJECT')
    h.scale = (1.0, 1.15, 0.9); s = h.modifiers.new('s', 'SOLIDIFY'); s.thickness = 0.012; add(h, body)
    bpy.ops.mesh.primitive_torus_add(major_radius=0.145, minor_radius=0.008, location=(0, 0, 0.004)); t = bpy.context.active_object; t.scale = (1.0, 1.15, 1.0); add(t, body)
    cube(0.012, 0.02, 0.09, (0.13, 0, -0.08), strap, 0.003); cube(0.012, 0.02, 0.09, (-0.13, 0, -0.08), strap, 0.003)
    for o in parts: o.location.z += 0.09
    finish(f"SM_Loot_Helmet_{lv}")
    # vest: dhad jaisa chapta dabba + pouches + kandhe ke patte
    cube(0.42, 0.10, 0.48, (0, 0, 0), body, 0.03)
    for px in (-0.12, 0.0, 0.12): cube(0.1, 0.05, 0.12, (px, -0.07, 0.08), body, 0.012)
    cube(0.08, 0.1, 0.1, (-0.14, 0, 0.48), body, 0.02); cube(0.08, 0.1, 0.1, (0.14, 0, 0.48), body, 0.02)
    cube(0.38, 0.11, 0.03, (0, 0, 0.32), strap, 0.005)
    finish(f"SM_Loot_Vest_{lv}", -80)                                                    # zameen par leta hua
    # bag: pitthu
    sz = 0.34 + 0.06 * lv
    cube(0.3, 0.18, sz, (0, 0, 0), body, 0.05); cube(0.24, 0.07, sz * 0.45, (0, -0.11, 0.05), body, 0.025); cube(0.31, 0.19, 0.06, (0, 0, sz - 0.04), body, 0.03)
    cube(0.04, 0.04, sz * 0.8, (-0.09, 0.1, 0.05), strap, 0.01); cube(0.04, 0.04, sz * 0.8, (0.09, 0.1, 0.05), strap, 0.01); cube(0.05, 0.02, 0.03, (0, -0.15, sz * 0.3), metal, 0.005)
    finish(f"SM_Loot_Bag_{lv}")

# bandage: safed patti ka gola
cyl(0.045, 0.06, (0, 0, 0), M("Cloth", (0.92, 0.9, 0.85), 0.9), 24, rot=(math.radians(90), 0, 0)); parts[-1].location.z = 0.045
cube(0.03, 0.06, 0.004, (0, 0.07, 0), M("Cloth", (0.92, 0.9, 0.85)), 0)
finish("SM_Loot_Bandage")
# first-aid: safed dabba, laal plus
cube(0.28, 0.18, 0.1, (0, 0, 0), M("FirstAidBox", (0.85, 0.85, 0.82), 0.45), 0.012)
red = M("RedCross", (0.75, 0.05, 0.04), 0.5); cube(0.1, 0.03, 0.004, (0, 0, 0.1), red, 0); cube(0.03, 0.1, 0.004, (0, 0, 0.1), red, 0)
cube(0.07, 0.02, 0.025, (0, 0, 0.1), M("Strap", (0.05, 0.05, 0.05)), 0.004)
finish("SM_Loot_FirstAid")
# energy drink: kaala-peela tin
cyl(0.033, 0.12, (0, 0, 0), M("Can", (0.95, 0.65, 0.05), 0.3, 0.6), 24); cyl(0.034, 0.05, (0, 0, 0.04), M("CanBand", (0.05, 0.05, 0.06), 0.4, 0.4), 24)
cyl(0.028, 0.006, (0, 0, 0.12), M("CanTop", (0.7, 0.7, 0.72), 0.3, 1.0), 24)
finish("SM_Loot_EnergyDrink")
# goliyon ka dabba
cube(0.2, 0.1, 0.1, (0, 0, 0), M("AmmoBox", (0.22, 0.26, 0.16), 0.6, 0.3), 0.01); cube(0.21, 0.11, 0.02, (0, 0, 0.1), M("AmmoLid", (0.16, 0.19, 0.12), 0.6, 0.3), 0.005)
cube(0.06, 0.02, 0.03, (0, 0, 0.12), M("Buckle", (0.6, 0.55, 0.45), 0.35, 0.8), 0.004)
finish("SM_Loot_AmmoBox")
