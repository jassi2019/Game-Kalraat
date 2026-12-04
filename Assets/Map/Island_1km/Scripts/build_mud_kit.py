"""Purane Indian mitti ke gaon ka kit (ghar + saaman) banata hai aur har cheez ko alag FBX mein nikalta hai.
Run: blender -b --python build_mud_kit.py -- <output_folder>
Material slots sirf naam se hain (Wall_Mud, Roof_Thatch ...); asli textures Unreal mein Tools/ue_apply_mudkit.py lagata hai.
Sab cheezein origin par, zameen z=0, saamne ki taraf -Y.
"""
import bpy, math, sys, os
OUT = sys.argv[sys.argv.index("--") + 1]; os.makedirs(OUT, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
col = bpy.context.scene.collection
COL = {"Wall_Mud": (0.45, 0.31, 0.2), "Wall_MudDark": (0.36, 0.25, 0.17), "Dado_Geru": (0.42, 0.13, 0.07), "Lime": (0.82, 0.8, 0.72), "Plinth": (0.33, 0.24, 0.17), "Wood": (0.23, 0.16, 0.1),
       "Door": (0.16, 0.2, 0.2), "Roof_Thatch": (0.5, 0.42, 0.25), "Roof_Tile": (0.45, 0.2, 0.12), "Iron": (0.05, 0.04, 0.035), "Clay": (0.42, 0.2, 0.11), "Rope": (0.45, 0.38, 0.26), "Stone": (0.4, 0.4, 0.37), "Straw": (0.6, 0.5, 0.28)}
MATS = {}
def M(n):
    if n not in MATS:
        m = bpy.data.materials.new(n); m.use_nodes = True; m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (*COL[n], 1); MATS[n] = m
    return MATS[n]
parts = []
def box_uv(o, size):
    bpy.ops.object.select_all(action='DESELECT'); bpy.context.view_layer.objects.active = o; o.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.cube_project(cube_size=size, scale_to_bounds=False); bpy.ops.object.mode_set(mode='OBJECT')
def mesh_obj(name, verts, faces, mat, uv=2.0, solid=None):
    me = bpy.data.meshes.new(name); me.from_pydata(verts, [], faces); me.update(); o = bpy.data.objects.new(name, me); col.objects.link(o); me.materials.append(M(mat))
    if solid: s = o.modifiers.new('s', 'SOLIDIFY'); s.thickness = solid; s.offset = 1
    box_uv(o, uv); parts.append(o); return o
def cube(sx, sy, sz, loc, mat, uv=2.0, rot=0.0):
    x, y, z = sx / 2, sy / 2, sz
    v = [(-x, -y, 0), (x, -y, 0), (x, y, 0), (-x, y, 0), (-x, -y, z), (x, -y, z), (x, y, z), (-x, y, z)]
    o = mesh_obj("c", v, [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], mat, uv); o.location = loc; o.rotation_euler.z = rot; return o
def cyl(r, hgt, loc, mat, seg=10, uv=1.0, r2=None):
    bpy.ops.mesh.primitive_cone_add(radius1=r, radius2=r if r2 is None else r2, depth=hgt, vertices=seg, location=(loc[0], loc[1], loc[2] + hgt / 2)); o = bpy.context.active_object
    o.data.materials.append(M(mat)); box_uv(o, uv); bpy.ops.object.shade_smooth(); parts.append(o); return o
def sphere(r, loc, mat, sz=1.0):
    bpy.ops.mesh.primitive_uv_sphere_add(radius=r, segments=14, ring_count=8, location=loc); o = bpy.context.active_object; o.scale.z = sz
    o.data.materials.append(M(mat)); box_uv(o, 1.0); bpy.ops.object.shade_smooth(); parts.append(o); return o
def finish(name):
    global parts
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts: o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.convert(target='MESH'); bpy.ops.object.join(); o = bpy.context.active_object; o.name = name; o.data.name = name
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + ".fbx"), use_selection=True, mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z', add_leaf_bones=False, bake_space_transform=True)
    print("KIT", name, "tris", sum(len(p.vertices) - 2 for p in o.data.polygons), "dims", [round(d, 1) for d in o.dimensions]); bpy.data.objects.remove(o, do_unlink=True); parts = []

def house(name, w, d, floors=1, roof='thatch', veranda=True, dark=False, ruin=False):
    wall = "Wall_MudDark" if dark else "Wall_Mud"; ph = 0.45; hgt = 2.5 * floors
    cube(w + 1.2, d + (3.0 if veranda else 1.2), ph, (0, -0.9 if veranda else 0, -0.05), "Plinth", 1.6)                       # mitti ka chabutra
    if ruin:
        for (sx, sy, lx, ly, hh) in [(w, 0.45, 0, d / 2, 2.1), (0.45, d, -w / 2, 0, 1.3), (w * 0.45, 0.45, -w * 0.27, -d / 2, 1.8), (0.45, d * 0.5, w / 2, d * 0.25, 2.4)]:
            cube(sx, sy, hh, (lx, ly, ph), wall, 2.4)
        cube(1.4, 1.1, 0.5, (w * 0.2, -d * 0.2, ph), "Wall_MudDark", 1.5, 0.4); return finish(name)
    cube(w, d, hgt, (0, 0, ph), wall, 2.4)
    cube(w + 0.06, d + 0.06, 0.8, (0, 0, ph), "Dado_Geru", 2.4); cube(w + 0.08, d + 0.08, 0.07, (0, 0, ph + 0.8), "Lime", 1.0)              # geru ki patti + chune ki lakeer
    rise = d * (0.42 if roof == 'thatch' else 0.3); over = 0.75 if roof == 'thatch' else 0.55; base = ph + hgt
    x, y = w / 2, d / 2
    mesh_obj("gable", [(-x, -y, base), (-x, y, base), (-x, 0, base + rise), (x, -y, base), (x, y, base), (x, 0, base + rise)], [(0, 1, 2), (4, 3, 5)], wall, 2.4)
    X, Y = x + over, y + over; ez = base - over * rise / y
    mesh_obj("roof", [(-X, -Y, ez), (X, -Y, ez), (X, 0, base + rise), (-X, 0, base + rise), (-X, Y, ez), (X, Y, ez)], [(0, 1, 2, 3), (3, 2, 5, 4)], "Roof_Thatch" if roof == 'thatch' else "Roof_Tile", 2.2, 0.28 if roof == 'thatch' else 0.1)
    cube(w + 2 * over, 0.22 if roof == 'thatch' else 0.16, 0.14, (0, 0, base + rise + 0.05), "Roof_Thatch" if roof == 'thatch' else "Roof_Tile", 1.0)
    nr = int(w / 0.9)
    for k in range(nr + 1):
        for sgn in (-1, 1): cube(0.09, over + 0.3, 0.09, (-x + k * w / nr, sgn * (y + over / 2 - 0.05), base - 0.25), "Wood", 1.0)                   # balli ke sire
    dx = -w * 0.14
    for k in range(2): cube(1.6 - k * 0.2, 0.4, 0.22 * (2 - k), (dx, -y - (2.55 if veranda else 0.75) - k * 0.4, -0.05), "Plinth", 1.2)
    cube(1.25, 0.14, 2.05, (dx, -y - 0.03, ph), "Wood", 1.0); cube(1.0, 0.1, 1.9, (dx, -y - 0.08, ph), "Door", 1.2)
    cube(1.5, 0.1, 0.12, (dx, -y - 0.05, ph + 2.05), "Lime", 1.0)                                                                                  # darwaze ke upar chune ki patti
    for fl in range(floors):
        zz = ph + 1.05 + fl * 2.5
        for wx in ([w * 0.28] if fl == 0 else [-w * 0.25, w * 0.25]):
            cube(0.8, 0.14, 0.8, (wx, -y - 0.03, zz), "Wood", 1.0); cube(0.62, 0.1, 0.62, (wx, -y - 0.07, zz + 0.09), "Door", 0.9)
            for b in range(3): cyl(0.012, 0.62, (wx - 0.16 + b * 0.16, -y - 0.13, zz + 0.09), "Iron", 6)
        cube(0.1, 0.7, 0.7, (x + 0.03, 0, zz), "Door", 0.9)
    cube(0.5, 0.3, 0.35, (w * 0.34, -y - 0.2, ph), "Wall_MudDark", 1.0)                                                                             # taak / chhota chabutra
    if veranda:
        vz = ph + 2.1; x2, y0, y1 = x + 0.4, -y, -y - 2.3
        mesh_obj("ver", [(-x2, y0, vz + 0.45), (x2, y0, vz + 0.45), (x2, y1, vz - 0.3), (-x2, y1, vz - 0.3)], [(0, 3, 2, 1)], "Roof_Thatch" if roof == 'thatch' else "Roof_Tile", 2.2, 0.2 if roof == 'thatch' else 0.08)
        for px in (-x + 0.1, 0.7, x - 0.1): cyl(0.075, 2.0, (px, -y - 2.0, ph), "Wood", 8)
        cube(w + 0.6, 0.12, 0.13, (0, -y - 2.0, ph + 1.98), "Wood", 1.0)
        cube(w * 0.5, 0.35, 0.5, (w * 0.22, -y - 2.1, ph), wall, 1.6)                                                                               # baramde ki neechi mitti ki deewar
    finish(name)

house("SM_Mud_House_A", 6.0, 5.0, 1, 'thatch', True)
house("SM_Mud_House_B", 6.5, 5.0, 1, 'tile', True, dark=True)
house("SM_Mud_House_C", 5.0, 4.2, 1, 'thatch', False, dark=True)
house("SM_Mud_House_D", 9.0, 6.0, 1, 'tile', True)
house("SM_Mud_House_E", 8.0, 6.5, 2, 'tile', True)
house("SM_Mud_House_F", 7.0, 4.5, 1, 'thatch', True, dark=True)
house("SM_Mud_Ruin", 7.0, 5.5, ruin=True)
# --- gol jhopdi (round hut)
cyl(2.6, 2.3, (0, 0, 0.3), "Wall_Mud", 20, 2.4); cyl(2.64, 0.75, (0, 0, 0.3), "Dado_Geru", 20, 2.4); cyl(3.0, 0.35, (0, 0, -0.05), "Plinth", 20, 1.6)
cyl(3.5, 2.6, (0, 0, 2.5), "Roof_Thatch", 20, 2.2, r2=0.15); cube(1.0, 0.2, 1.8, (0, -2.6, 0.3), "Door", 1.2); cube(1.25, 0.16, 1.95, (0, -2.52, 0.3), "Wood", 1.0)
finish("SM_Mud_Hut_Round")
# --- kuan
bpy.ops.mesh.primitive_cylinder_add(radius=1.25, depth=0.9, vertices=20, end_fill_type='NOTHING', location=(0, 0, 0.45)); o = bpy.context.active_object
s = o.modifiers.new('s', 'SOLIDIFY'); s.thickness = 0.3; o.data.materials.append(M("Stone")); box_uv(o, 1.5); parts.append(o)
cube(4.2, 4.2, 0.25, (0, 0, -0.1), "Plinth", 1.6); cyl(0.09, 2.4, (-1.45, 0, 0), "Wood", 8); cyl(0.09, 2.4, (1.45, 0, 0), "Wood", 8); cube(3.2, 0.13, 0.13, (0, 0, 2.35), "Wood", 1.0)
cyl(0.16, 0.3, (0.2, 0, 1.75), "Iron", 10); cube(0.02, 0.02, 0.6, (0.2, 0, 2.0), "Rope", 0.3); cyl(1.2, 0.05, (0, 0, 0.1), "Door", 16)
finish("SM_Mud_Well")
# --- charpai
for (lx, ly) in ((-0.95, -0.45), (0.95, -0.45), (0.95, 0.45), (-0.95, 0.45)): cyl(0.035, 0.45, (lx, ly, 0), "Wood", 6)
for (sx, sy, lx, ly) in ((1.95, 0.06, 0, -0.45), (1.95, 0.06, 0, 0.45), (0.06, 0.95, -0.95, 0), (0.06, 0.95, 0.95, 0)): cube(sx, sy, 0.06, (lx, ly, 0.42), "Wood", 1.0)
cube(1.85, 0.85, 0.02, (0, 0, 0.44), "Rope", 0.3); finish("SM_Mud_Charpai")
# --- matke
for (x, y, r) in [(0, 0, 0.26), (0.55, 0.15, 0.22), (0.2, 0.55, 0.19)]:
    sphere(r, (x, y, r * 0.85), "Clay", 0.9); cyl(r * 0.45, r * 0.3, (x, y, r * 1.55), "Clay", 12)
finish("SM_Mud_Matke")
# --- bhoose ka dher
cyl(1.7, 1.2, (0, 0, 0), "Straw", 16, 1.5, r2=1.5); cyl(1.5, 1.7, (0, 0, 1.2), "Straw", 16, 1.5, r2=0.12); finish("SM_Mud_Haystack")
# --- tulsi chaura
cube(0.75, 0.75, 0.9, (0, 0, 0), "Dado_Geru", 1.0); cube(0.9, 0.9, 0.12, (0, 0, 0.9), "Lime", 1.0); cube(0.95, 0.95, 0.15, (0, 0, -0.03), "Plinth", 1.0); finish("SM_Mud_Tulsi")
# --- mitti ki deewar (6 m) upar chhappar ki topi ke saath
cube(6.0, 0.45, 1.5, (0, 0, -0.1), "Wall_Mud", 2.4); cube(6.1, 0.7, 0.16, (0, 0, 1.4), "Roof_Thatch", 1.5); finish("SM_Mud_Wall_6m")
# --- pashu-shala (khambe + chhappar)
for (px, py) in ((-2.2, -1.6), (2.2, -1.6), (-2.2, 1.6), (2.2, 1.6)): cyl(0.08, 2.2 if py < 0 else 2.7, (px, py, 0), "Wood", 8)
mesh_obj("shed", [(-2.8, -2.2, 2.05), (2.8, -2.2, 2.05), (2.8, 2.2, 2.85), (-2.8, 2.2, 2.85)], [(0, 1, 2, 3)], "Roof_Thatch", 2.2, 0.22)
cube(1.6, 0.5, 0.45, (0, 1.2, 0), "Wall_MudDark", 1.2); finish("SM_Mud_Shed")
