"""Bail-gaadi (Indian bullock cart): do bade aaron wale pahiye, dhura, takhte ka farsh, baans ki reling, lambi bom + jua. Ek roop chhappar ki chhat ke saath.
Run: blender -b --python build_cart.py -- <output_folder>      (material slot naam: Wood, Door, Rope, Iron, Roof_Thatch -> Unreal mein MI_Mud_* lagte hain)
Saamna -Y (jua -Y taraf), zameen z=0.
"""
import bpy, math, sys, os
OUT = sys.argv[sys.argv.index("--") + 1]; os.makedirs(OUT, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True); col = bpy.context.scene.collection
COL = {"Wood": (0.3, 0.2, 0.12), "Door": (0.16, 0.13, 0.1), "Rope": (0.45, 0.38, 0.26), "Iron": (0.06, 0.05, 0.05), "Roof_Thatch": (0.5, 0.42, 0.25)}
MATS = {}; parts = []
def M(n):
    if n not in MATS:
        m = bpy.data.materials.new(n); m.use_nodes = True; m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (*COL[n], 1); MATS[n] = m
    return MATS[n]
def uv(o, s):
    bpy.ops.object.select_all(action='DESELECT'); bpy.context.view_layer.objects.active = o; o.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.cube_project(cube_size=s); bpy.ops.object.mode_set(mode='OBJECT')
def box(sx, sy, sz, loc, mat, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc, rotation=rot); o = bpy.context.active_object; o.scale = (sx, sy, sz)
    bpy.ops.object.transform_apply(scale=True); o.data.materials.append(M(mat)); uv(o, 1.0); parts.append(o); return o
def rod(r, length, a, b_, mat, seg=8):
    import mathutils
    a = mathutils.Vector(a); b_ = mathutils.Vector(b_); d = b_ - a
    bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=d.length, vertices=seg, location=(a + b_) / 2); o = bpy.context.active_object
    o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = mathutils.Vector((0, 0, 1)).rotation_difference(d.normalized())
    o.data.materials.append(M(mat)); uv(o, 0.6); bpy.ops.object.shade_smooth(); parts.append(o); return o
def wheel(x, R=0.78, w=0.11):
    import mathutils
    bpy.ops.mesh.primitive_torus_add(major_radius=R - 0.05, minor_radius=0.06, major_segments=32, minor_segments=8, location=(x, 0, R), rotation=(0, math.radians(90), 0))
    o = bpy.context.active_object; o.scale = (1, 1, 1.0); o.data.materials.append(M("Wood")); uv(o, 0.6); parts.append(o)
    bpy.ops.mesh.primitive_torus_add(major_radius=R, minor_radius=0.025, major_segments=32, minor_segments=6, location=(x, 0, R), rotation=(0, math.radians(90), 0))
    o = bpy.context.active_object; o.data.materials.append(M("Iron")); parts.append(o)                                          # lohe ki patti
    rod(0.13, 0.32, (x - 0.16, 0, R), (x + 0.16, 0, R), "Door", 12)                                                               # naabh (hub)
    for k in range(12):
        a = 2 * math.pi * k / 12; rod(0.025, R, (x, 0, R), (x, math.cos(a) * (R - 0.06), R + math.sin(a) * (R - 0.06)), "Wood", 6)  # aare
def export_parts(name):
    global parts
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts: o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]; bpy.ops.object.convert(target='MESH'); bpy.ops.object.join(); o = bpy.context.active_object; o.name = name
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + ".fbx"), use_selection=True, mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z', add_leaf_bones=False, bake_space_transform=True)
    print("KIT", name, "tris", sum(len(p.vertices) - 2 for p in o.data.polygons), "dims", [round(d, 2) for d in o.dimensions]); bpy.data.objects.remove(o, do_unlink=True); parts = []
def cart(name, roof=False, with_wheels=True):
    global parts
    R = 0.78; ax = R
    if with_wheels:
        for sx in (-0.95, 0.95): wheel(sx, R)
    rod(0.05, 2.2, (-1.15, 0, ax), (1.15, 0, ax), "Door")                                                                          # dhura
    for sx in (-0.55, 0.55): rod(0.06, 4.6, (sx, 1.45, ax + 0.16), (sx * 0.25, -3.1, ax + 0.32), "Wood")                         # do lambe baans (frame + bom)
    for k in range(10): box(1.3, 0.16, 0.05, (0, 1.35 - k * 0.24, ax + 0.24), "Wood")                                              # takhte
    for sx in (-0.66, 0.66):
        for k in range(6): rod(0.025, 0.7, (sx, 1.3 - k * 0.42, ax + 0.24), (sx * 1.08, 1.3 - k * 0.42, ax + 0.95), "Wood", 6)     # khade baans
        rod(0.03, 2.4, (sx * 1.08, 1.32, ax + 0.95), (sx * 1.08, -0.85, ax + 0.95), "Wood", 6)                                     # upar ki reling
    rod(0.055, 1.9, (-0.95, -3.05, ax + 0.3), (0.95, -3.05, ax + 0.3), "Wood")                                                     # jua
    for sx in (-0.45, -0.25, 0.25, 0.45): rod(0.02, 0.5, (sx, -3.05, ax + 0.3), (sx, -3.05, ax - 0.15), "Wood", 6)                 # jue ki khoontiyan
    rod(0.04, 1.5, (0, 1.45, ax + 0.2), (0, 1.45, 0.0), "Wood")                                                                    # peeche ka sahara-dandaa
    box(0.9, 0.7, 0.35, (0.1, 0.6, ax + 0.45), "Roof_Thatch")                                                                     # bhoose ki gathri
    rod(0.012, 1.6, (-0.6, 0.9, ax + 0.85), (0.6, 0.3, ax + 0.85), "Rope", 6)
    if roof:
        import mathutils
        for sx in (-0.7, 0.7):
            for y in (1.25, -0.75): rod(0.03, 1.3, (sx, y, ax + 0.24), (sx, y, ax + 1.55), "Wood", 6)
        me = bpy.data.meshes.new("roof"); V = []; F = []; n = 10
        for i in range(n + 1):
            a = math.pi * i / n; V += [(-math.cos(a) * 0.85, 1.4, ax + 1.5 + math.sin(a) * 0.55), (-math.cos(a) * 0.85, -0.9, ax + 1.5 + math.sin(a) * 0.55)]
        for i in range(n): F.append((2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2))
        me.from_pydata(V, [], F); o = bpy.data.objects.new("roof", me); col.objects.link(o); me.materials.append(M("Roof_Thatch"))
        s = o.modifiers.new('s', 'SOLIDIFY'); s.thickness = 0.08; uv(o, 1.5); parts.append(o)
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts: o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]; bpy.ops.object.convert(target='MESH'); bpy.ops.object.join(); o = bpy.context.active_object; o.name = name
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + ".fbx"), use_selection=True, mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z', add_leaf_bones=False, bake_space_transform=True)
    print("KIT", name, "tris", sum(len(p.vertices) - 2 for p in o.data.polygons), "dims", [round(d, 2) for d in o.dimensions]); bpy.data.objects.remove(o, do_unlink=True); parts = []
cart("SM_Mud_BailGaadi"); cart("SM_Mud_BailGaadi_Chhat", roof=True)
# Unreal mein ghoomne wale pahiyon ke liye: bina pahiye ki gaadi + ek pahiya (beech mein origin, aksh X)
cart("SM_Mud_BailGaadi_Body", with_wheels=False); cart("SM_Mud_BailGaadi_Chhat_Body", roof=True, with_wheels=False)
wheel(0.0, 0.78)
for o in parts: o.location.z -= 0.78
export_parts("SM_Mud_BailGaadi_Wheel")
