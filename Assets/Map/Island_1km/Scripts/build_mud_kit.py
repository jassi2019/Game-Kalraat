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
       "Door": (0.16, 0.2, 0.2), "Roof_Thatch": (0.5, 0.42, 0.25), "Roof_Tile": (0.45, 0.2, 0.12), "Iron": (0.05, 0.04, 0.035), "Clay": (0.42, 0.2, 0.11), "Rope": (0.45, 0.38, 0.26), "Stone": (0.4, 0.4, 0.37), "Straw": (0.6, 0.5, 0.28),
       "Mandir_Stone": (0.33, 0.31, 0.28), "Mandir_Dark": (0.2, 0.2, 0.19), "Mandir_Trim": (0.45, 0.4, 0.33), "Mandir_Brass": (0.6, 0.45, 0.15), "Mandir_Cloth": (0.8, 0.3, 0.05)}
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
TEXN = bpy.data.textures.new("kr_noise", 'CLOUDS'); TEXN.noise_scale = 0.9; TEXN.noise_depth = 2
TEXF = bpy.data.textures.new("kr_fine", 'CLOUDS'); TEXF.noise_scale = 0.25
def organic(o, bevel=0.1, sub=2, amp=0.07, fine=0.02):
    """Haath se lipi mitti jaisa: kone gol, satah halki ubad-khabad."""
    if bevel: m = o.modifiers.new('b', 'BEVEL'); m.width = bevel; m.segments = 2
    if sub: m = o.modifiers.new('sd', 'SUBSURF'); m.subdivision_type = 'SIMPLE'; m.levels = sub; m.render_levels = sub
    for tex, st in ((TEXN, amp), (TEXF, fine)):
        if st: m = o.modifiers.new('d', 'DISPLACE'); m.texture = tex; m.strength = st; m.texture_coords = 'GLOBAL'; m.mid_level = 0.5
    return o
def finish(name):
    global parts
    import random; random.seed(hash(name) % 1000)
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts: o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.convert(target='MESH'); bpy.ops.object.join(); o = bpy.context.active_object; o.name = name; o.data.name = name
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    # vertex colour (R): deewar neeche se gehri/seelan wali, baaki par halka fark -> Unreal material ise base colour se guna karta hai
    me = o.data; ca = me.color_attributes.new("Col", 'BYTE_COLOR', 'CORNER'); names = [m.name for m in me.materials]
    from mathutils import noise, Vector
    for poly in me.polygons:
        mn = names[poly.material_index]; earth = mn.startswith(("Wall", "Dado", "Plinth", "Lime", "Mandir_Stone", "Mandir_Dark", "Mandir_Trim"))
        for li in poly.loop_indices:
            v = me.vertices[me.loops[li].vertex_index].co; n = noise.noise(Vector((v.x * 0.9, v.y * 0.9, v.z * 0.9))) * 0.5 + 0.5
            if earth: t = max(0.0, min(1.0, v.z / 1.3)); r = 0.5 + 0.38 * (t * t * (3 - 2 * t)) + 0.12 * n
            elif mn.startswith("Roof"): r = 0.62 + 0.38 * n
            else: r = 0.8 + 0.2 * n
            ca.data[li].color = (r, r, r, 1.0)
    me.color_attributes.active_color = ca
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + ".fbx"), use_selection=True, mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z', add_leaf_bones=False, bake_space_transform=True, colors_type='SRGB')
    print("KIT", name, "tris", sum(len(p.vertices) - 2 for p in me.polygons), "dims", [round(d, 1) for d in o.dimensions]); bpy.data.objects.remove(o, do_unlink=True); parts = []

def hcyl(r, length, centre, mat, axis='x', seg=8):
    """Leta hua belan (balli): centre par, axis ki disha mein."""
    o = cyl(r, length, (centre[0], centre[1], centre[2] - length / 2), mat, seg)
    if axis == 'x': o.rotation_euler.y = math.radians(90)
    else: o.rotation_euler.x = math.radians(90)
    return o
def taper_box(w, d, hgt, loc, mat, batter=0.14, uv=2.4):
    """Neeche se moti, upar patli deewar (mitti ke ghar ki pehchaan)."""
    x, y, X, Y = w / 2, d / 2, w / 2 + batter, d / 2 + batter
    v = [(-X, -Y, 0), (X, -Y, 0), (X, Y, 0), (-X, Y, 0), (-x, -y, hgt), (x, -y, hgt), (x, y, hgt), (-x, y, hgt)]
    o = mesh_obj("t", v, [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], mat, uv); o.location = loc; return o
def thatch(w, d, base, rise, over, thick=0.42, mat="Roof_Thatch"):
    """Mota, beech se jhuka hua chhappar, kinare bikhre hue."""
    import random
    X, Y = w / 2 + over, d / 2 + over; ez = base - over * rise / (d / 2); nx, ny = 9, 6; V = []; F = []
    for j in range(2 * ny + 1):
        ty = j / (2 * ny); y = -Y + 2 * Y * ty; up = 1 - abs(2 * ty - 1)
        for i in range(nx + 1):
            tx = i / nx; x = -X + 2 * X * tx
            z = ez + (base + rise - ez) * up - 0.16 * (1 - (2 * tx - 1) ** 2) * up + random.uniform(-0.035, 0.035)
            if j in (0, 2 * ny): z -= random.uniform(0.02, 0.2); y += random.uniform(-0.08, 0.08) * (1 if j else -1)
            if i in (0, nx): x += random.uniform(-0.1, 0.1)
            V.append((x, y, z))
    for j in range(2 * ny):
        for i in range(nx): a = j * (nx + 1) + i; F.append((a, a + 1, a + nx + 2, a + nx + 1))
    return mesh_obj("thatch", V, F, mat, 2.2, thick)
def house(name, w, d, floors=1, roof='thatch', veranda=True, dark=False, ruin=False):
    wall = "Wall_MudDark" if dark else "Wall_Mud"; ph = 0.4; hgt = 2.55 if floors == 1 else 2.15 * floors + 0.15      # ek manzil: oonchi deewar (chhat ke kinare ke neeche insaan nikal sake)
    organic(cube(w + 1.6, d + (3.4 if veranda else 1.6), ph, (0, -1.0 if veranda else 0, -0.08), "Plinth", 1.6), 0.14, 1, 0.06)              # lipa hua chabutra (otla)
    if ruin:
        for (sx, sy, lx, ly, hh) in [(w, 0.5, 0, d / 2, 2.0), (0.5, d, -w / 2, 0, 1.2), (w * 0.45, 0.5, -w * 0.27, -d / 2, 1.7), (0.5, d * 0.5, w / 2, d * 0.25, 2.3)]:
            o = taper_box(sx, sy, hh, (lx, ly, ph), wall, 0.1); organic(o, 0.12, 2, 0.22, 0.04)
        organic(cube(1.6, 1.2, 0.5, (w * 0.2, -d * 0.2, ph), "Wall_MudDark", 1.5, 0.4), 0.2, 2, 0.2); return finish(name)
    # --- khokhla ghar: 4 deewaren (aage darwaze ki khuli jagah), andar farsh -> khiladi andar ja sake
    x, y = w / 2, d / 2; t = 0.32; dx = -w * 0.14; dw = 1.35; dh = 2.0
    def wall_piece(sx, sy, cx, cy, z0, hh, mat, batter=0.05):
        if sx > 0.05 and sy > 0.05 and hh > 0.05: organic(taper_box(sx, sy, hh, (cx, cy, z0), mat, batter), 0.08, 1, 0.035, 0.015)
    def ring(mat, hh, grow=0.0, batter=0.05):
        g = grow
        wall_piece(w + g, t + g, 0, y - t / 2, ph, hh, mat, batter)                                                         # peeche
        wall_piece(t + g, d - 2 * t, -x + t / 2, 0, ph, hh, mat, batter); wall_piece(t + g, d - 2 * t, x - t / 2, 0, ph, hh, mat, batter)   # baayen/daayen
        lw = (dx - dw / 2) + x; rw = x - (dx + dw / 2)                                                                     # aage: darwaze ke dono taraf
        wall_piece(lw + g, t + g, -x + lw / 2, -y + t / 2, ph, hh, mat, batter); wall_piece(rw + g, t + g, x - rw / 2, -y + t / 2, ph, hh, mat, batter)
        if hh > dh: wall_piece(dw + 0.1, t + g, dx, -y + t / 2, ph + dh, hh - dh, mat, batter)                             # darwaze ke upar
    ring(wall, hgt)
    ring("Dado_Geru", 0.75, 0.07, 0.03)                                                                                    # geru ki patti
    organic(cube(w - 2 * t + 0.1, d - 2 * t + 0.1, 0.1, (0, 0, ph - 0.1), "Plinth", 1.4), 0.03, 1, 0.01)                 # andar ka farsh
    organic(cube(1.0, 0.6, 0.55, (x - t - 0.6, y - t - 0.35, ph), "Wall_MudDark", 1.0), 0.08, 1, 0.03)                   # chulha / mitti ka chabutra
    if floors > 1: cube(w - 2 * t, d - 2 * t, 0.15, (0, 0, ph + 2.2), "Wood", 1.2)                                        # upar ki manzil ka farsh (chhat)
    else: cube(w - 2 * t, d - 2 * t, 0.06, (0, 0, ph + hgt - 0.06), "Wood", 1.2)                                         # andar ki chhat (balli wala)
    leaf = cube(0.82, 0.07, 1.8, (dx - dw / 2 + 0.06, -y + t + 0.41, ph), "Door", 1.2); leaf.rotation_euler.z = math.radians(90)   # khula darwaza (andar ki taraf)
    rise = d * (0.5 if roof == 'thatch' else 0.3); over = 0.6; base = ph + hgt                                         # chhat kam latke (darwaze ke saamne ~2 m jagah)
    organic(mesh_obj("gable", [(-x, -y, base - 0.05), (-x, y, base - 0.05), (-x, 0, base + rise - 0.1), (x, -y, base - 0.05), (x, y, base - 0.05), (x, 0, base + rise - 0.1)], [(0, 1, 2), (4, 3, 5)], wall, 2.4), 0, 2, 0.04)
    if roof == 'thatch': thatch(w, d, base, rise, over)
    else:
        organic(thatch(w, d, base, rise, over, 0.12, "Roof_Tile"), 0, 0, 0.03, 0)
        cube(w + 2 * over, 0.2, 0.14, (0, 0, base + rise - 0.02), "Roof_Tile", 1.0)
    nr = int(w / 0.9)
    for k in range(nr + 1):
        for sgn in (-1, 1): hcyl(0.05, over + 0.35, (-x + k * w / nr, sgn * (y + over / 2 - 0.1), base - 0.3 - 0.12 * (over / 0.6)), "Wood", 'y', 6)   # balli ke sire
    organic(cube(1.5, 0.45, 0.2, (dx, -y - (2.9 if veranda else 0.95), -0.06), "Plinth", 1.2), 0.08, 1, 0.04)
    for sx in (-1, 1): cube(0.1, t + 0.1, dh, (dx + sx * (dw / 2 + 0.06), -y + t / 2, ph), "Wood", 1.0)                 # chaukhat
    cube(dw + 0.4, t + 0.12, 0.14, (dx, -y + t / 2, ph + dh - 0.02), "Wood", 1.0)
    for fl in range(floors):
        zz = ph + 1.05 + fl * 2.2
        for wx in ([w * 0.28] if fl == 0 else [-w * 0.25, w * 0.25]):
            cube(0.6, 0.2, 0.6, (wx, -y - 0.02, zz), "Wood", 1.0); cube(0.44, 0.1, 0.44, (wx, -y - 0.1, zz + 0.08), "Door", 0.9)
        organic(cube(0.4, 0.14, 0.35, (-w * 0.38, -y - 0.03, zz + 0.2), "Wall_MudDark", 0.8), 0.05, 1, 0.02)                                   # diye ka taak
    if veranda:
        vz = base - 0.25; x2, y0, y1 = x + 0.5, -y - 0.1, -y - 2.6
        import random
        o = mesh_obj("ver", [(-x2, y0, vz + 0.5), (x2, y0, vz + 0.5), (x2, y1, vz - 0.3), (-x2, y1, vz - 0.3)], [(0, 3, 2, 1)], "Roof_Thatch" if roof == 'thatch' else "Roof_Tile", 2.2, 0.3 if roof == 'thatch' else 0.1)
        organic(o, 0, 2, 0.1 if roof == 'thatch' else 0.03, 0.03)
        for px in (-x + 0.15, 0.75, x - 0.15): p = cyl(0.08, vz - ph, (px + random.uniform(-0.05, 0.05), -y - 2.25, ph), "Wood", 8, 1.0, 0.065); p.rotation_euler.y = random.uniform(-0.04, 0.04)
        hcyl(0.06, w + 0.8, (0, -y - 2.25, vz + 0.01), "Wood")
        organic(cube(w * 0.5, 0.4, 0.45, (w * 0.22, -y - 2.35, ph), wall, 1.6), 0.12, 2, 0.06)                                                # baithne ki mitti ki pattiya
    finish(name)

house("SM_Mud_House_A", 6.0, 5.0, 1, 'thatch', True)
house("SM_Mud_House_B", 6.5, 5.0, 1, 'tile', True, dark=True)
house("SM_Mud_House_C", 5.0, 4.2, 1, 'thatch', False, dark=True)
house("SM_Mud_House_D", 9.0, 5.5, 1, 'tile', True)
house("SM_Mud_House_E", 8.0, 6.0, 2, 'tile', True)
house("SM_Mud_House_F", 7.0, 4.5, 1, 'thatch', True, dark=True)
house("SM_Mud_Ruin", 7.0, 5.5, ruin=True)
# --- gol jhopdi
organic(cyl(2.5, 2.0, (0, 0, 0.3), "Wall_Mud", 24, 2.4, 2.38), 0, 2, 0.07, 0.02); organic(cyl(2.56, 0.7, (0, 0, 0.3), "Dado_Geru", 24, 2.4, 2.52), 0, 2, 0.07, 0.02)
organic(cyl(3.1, 0.38, (0, 0, -0.08), "Plinth", 24, 1.6), 0, 2, 0.08)
organic(cyl(3.7, 2.9, (0, 0, 2.15), "Roof_Thatch", 24, 2.2, r2=0.12), 0, 2, 0.12, 0.04); cyl(0.5, 0.35, (0, 0, 4.95), "Roof_Thatch", 10)
cube(0.82, 0.2, 1.6, (0, -2.5, 0.3), "Door", 1.2); cube(1.05, 0.22, 1.72, (0, -2.42, 0.3), "Wood", 1.0)
finish("SM_Mud_Hut_Round")
# --- kuan
bpy.ops.mesh.primitive_cylinder_add(radius=1.25, depth=0.9, vertices=20, end_fill_type='NOTHING', location=(0, 0, 0.45)); o = bpy.context.active_object
s = o.modifiers.new('s', 'SOLIDIFY'); s.thickness = 0.3; o.data.materials.append(M("Stone")); box_uv(o, 1.5); parts.append(o); organic(o, 0, 1, 0.05)
organic(cyl(2.6, 0.3, (0, 0, -0.1), "Plinth", 20, 1.6), 0, 2, 0.06); cyl(0.09, 2.4, (-1.45, 0, 0), "Wood", 8); cyl(0.09, 2.4, (1.45, 0, 0), "Wood", 8)
hcyl(0.07, 3.2, (0, 0, 2.35), "Wood"); cyl(0.16, 0.3, (0.2, 0, 1.7), "Iron", 10); cube(0.02, 0.02, 0.6, (0.2, 0, 2.0), "Rope", 0.3); cyl(1.2, 0.05, (0, 0, 0.1), "Door", 16)
finish("SM_Mud_Well")
# --- charpai
for (lx, ly) in ((-0.95, -0.45), (0.95, -0.45), (0.95, 0.45), (-0.95, 0.45)): cyl(0.035, 0.45, (lx, ly, 0), "Wood", 6)
for (sx, sy, lx, ly) in ((1.95, 0.06, 0, -0.45), (1.95, 0.06, 0, 0.45), (0.06, 0.95, -0.95, 0), (0.06, 0.95, 0.95, 0)): cube(sx, sy, 0.06, (lx, ly, 0.42), "Wood", 1.0)
organic(cube(1.85, 0.85, 0.02, (0, 0, 0.44), "Rope", 0.3), 0, 3, 0.03, 0); finish("SM_Mud_Charpai")
# --- matke
for (x, y, r) in [(0, 0, 0.26), (0.55, 0.15, 0.22), (0.2, 0.55, 0.19)]:
    sphere(r, (x, y, r * 0.85), "Clay", 0.9); cyl(r * 0.45, r * 0.3, (x, y, r * 1.55), "Clay", 12)
finish("SM_Mud_Matke")
# --- anaaj ki kothi (mitti ka bada bhandaar)
organic(cyl(0.75, 1.5, (0, 0, 0.15), "Wall_MudDark", 16, 1.5, 0.6), 0, 2, 0.05, 0.02); organic(cyl(0.9, 0.2, (0, 0, 0), "Plinth", 16, 1.2), 0, 1, 0.04); cyl(0.7, 0.45, (0, 0, 1.65), "Roof_Thatch", 16, 1.2, 0.08); finish("SM_Mud_Kothi")
# --- bhoose ka dher
organic(cyl(1.7, 1.2, (0, 0, 0), "Straw", 16, 1.5, r2=1.5), 0, 2, 0.12, 0.04); organic(cyl(1.5, 1.7, (0, 0, 1.2), "Straw", 16, 1.5, r2=0.12), 0, 2, 0.12, 0.04); finish("SM_Mud_Haystack")
# --- tulsi chaura
organic(cube(0.75, 0.75, 0.9, (0, 0, 0), "Dado_Geru", 1.0), 0.06, 1, 0.03); organic(cube(0.9, 0.9, 0.12, (0, 0, 0.9), "Lime", 1.0), 0.03, 1, 0.02); organic(cube(1.0, 1.0, 0.15, (0, 0, -0.03), "Plinth", 1.0), 0.05, 1, 0.03); finish("SM_Mud_Tulsi")
# --- mitti ki boundary-deewar (6 m): upar se lehradar, gol kinare
organic(taper_box(6.2, 0.4, 1.35, (0, 0, -0.12), "Wall_Mud", 0.12), 0.14, 2, 0.16, 0.03); finish("SM_Mud_Wall_6m")
# --- aangan ka phaatak: do mote mitti ke khambe + lakdi ka adda
for sx in (-1.0, 1.0): organic(taper_box(0.6, 0.6, 1.75, (sx, 0, -0.1), "Wall_MudDark", 0.1), 0.12, 2, 0.08); organic(cube(0.8, 0.8, 0.16, (sx, 0, 1.62), "Wall_Mud", 1.0), 0.06, 1, 0.04)
hcyl(0.05, 2.0, (0, 0, 1.0), "Wood"); finish("SM_Mud_Gate")
# --- ped ke neeche gol chabutra
organic(cyl(3.2, 0.6, (0, 0, -0.1), "Plinth", 24, 1.6, 3.05), 0, 2, 0.07, 0.02); organic(cyl(3.25, 0.12, (0, 0, 0.46), "Lime", 24, 1.2), 0, 1, 0.03); finish("SM_Mud_Chabutra")
# --- pashu-shala
import random
for (px, py) in ((-2.2, -1.6), (2.2, -1.6), (-2.2, 1.6), (2.2, 1.6)): cyl(0.08, 2.0 if py < 0 else 2.6, (px + random.uniform(-0.1, 0.1), py, 0), "Wood", 8).rotation_euler.x = random.uniform(-0.05, 0.05)
organic(mesh_obj("shed", [(-2.9, -2.3, 1.9), (2.9, -2.3, 1.9), (2.9, 2.3, 2.8), (-2.9, 2.3, 2.8)], [(0, 1, 2, 3)], "Roof_Thatch", 2.2, 0.3), 0, 3, 0.12, 0.04)
organic(cube(1.6, 0.5, 0.45, (0, 1.2, 0), "Wall_MudDark", 1.2), 0.1, 2, 0.06); finish("SM_Mud_Shed")

# ================================================================ INDIAN MANDIR (Nagara shaili) ================================================================
def stone(o, amp=0.035, sub=1, bevel=0.05): return organic(o, bevel, sub, amp, 0.012)
def ratha(w, d, hgt, loc, mat="Mandir_Stone", proj=0.82):
    """Plus (+) aakar ka khand: beech ka chaukor + charon taraf ubhre hisse (mandir ki deewaron ki pehchaan)."""
    stone(cube(w, d, hgt, loc, mat, 2.0)); stone(cube(w * proj * 0.55, d + w * 0.14, hgt, loc, mat, 2.0)); stone(cube(w + w * 0.14, d * proj * 0.55, hgt, loc, mat, 2.0))
def shikhara(w, base_z, height, cx=0.0, cy=0.0, tiers=13):
    """Ooncha, upar ki taraf gol jhukta shikhar + amalak + kalash."""
    z = base_z
    for i in range(tiers):
        t = i / tiers; t1 = (i + 1) / tiers
        ww = w * (1 - 0.80 * t ** 1.55); hh = height / tiers * (1.25 - 0.5 * t)
        ratha(ww, ww, hh * 0.78, (cx, cy, z), "Mandir_Stone"); stone(cube(ww * 1.06, ww * 1.06, hh * 0.22, (cx, cy, z + hh * 0.78), "Mandir_Trim", 2.0), 0.02, 0)      # har tale ke beech patli patti
        z += hh
    r = w * 0.2
    cyl(r * 0.75, r * 0.35, (cx, cy, z), "Mandir_Dark", 12)
    a = cyl(r * 1.25, r * 0.7, (cx, cy, z + r * 0.35), "Mandir_Trim", 24, 1.0, r * 1.05)                                                                          # amalak (dhaaridar chakri)
    m = a.modifiers.new('w', 'WAVE') if False else None
    for k in range(12):
        an = 2 * math.pi * k / 12; sphere(r * 0.2, (cx + math.cos(an) * r * 1.2, cy + math.sin(an) * r * 1.2, z + r * 0.7), "Mandir_Trim", 1.6)
    zz = z + r * 1.05
    sphere(r * 0.5, (cx, cy, zz + r * 0.35), "Mandir_Brass", 0.9); cyl(r * 0.2, r * 0.3, (cx, cy, zz + r * 0.75), "Mandir_Brass", 10); sphere(r * 0.26, (cx, cy, zz + r * 1.2), "Mandir_Brass"); cyl(r * 0.1, r * 0.7, (cx, cy, zz + r * 1.35), "Mandir_Brass", 8, 1.0, 0.01)
    return zz + r * 2.05
def pillar(x, y, z, h, r=0.28):
    stone(cube(r * 3.0, r * 3.0, h * 0.14, (x, y, z), "Mandir_Trim", 1.0), 0.02, 0); cyl(r * 1.15, h * 0.2, (x, y, z + h * 0.14), "Mandir_Stone", 8)
    cyl(r, h * 0.46, (x, y, z + h * 0.34), "Mandir_Stone", 16); cyl(r * 1.3, h * 0.08, (x, y, z + h * 0.80), "Mandir_Trim", 8, 1.0, r * 0.95)
    stone(cube(r * 3.4, r * 3.4, h * 0.12, (x, y, z + h * 0.88), "Mandir_Trim", 1.0), 0.02, 0)
def stepped_roof(w, d, z, tiers=5, step=0.42):
    for i in range(tiers):
        f = 1 - i / (tiers + 0.6); stone(cube(w * f, d * f, step, (0, 0, z + i * step), "Mandir_Stone" if i % 2 == 0 else "Mandir_Trim", 2.0), 0.03, 0)
    return z + tiers * step
def stairs(w, n, top_z, y0, rise=0.24, run=0.38, x=0.0):
    for i in range(n): stone(cube(w, run * (n - i) , rise, (x, y0 - run * (n - i) / 2, top_z - (i + 1) * rise), "Mandir_Trim", 1.5), 0.02, 0)

# ---- Mukhya mandir: jagati (chabutra) + mandap (khambe) + garbh-grih + shikhar. Saamna -Y.
J = 2.4                                                              # chabutre ki oonchai
stone(cube(17.0, 27.0, J * 0.45, (0, 1.5, -0.15), "Mandir_Dark", 2.4), 0.06, 1, 0.12); stone(cube(15.6, 25.6, J * 0.3, (0, 1.5, J * 0.45 - 0.15), "Mandir_Stone", 2.4), 0.05, 1, 0.1)
stone(cube(16.2, 26.2, J * 0.25 + 0.15, (0, 1.5, J * 0.75 - 0.15), "Mandir_Trim", 2.4), 0.04, 1, 0.08)
stairs(6.0, 10, J, -11.6)                                           # saamne ki chaudi seedhiyan
for sx in (-3.6, 3.6): stone(cube(1.0, 4.4, J + 0.5, (sx, -13.6, -0.15), "Mandir_Stone", 1.6), 0.04, 1, 0.1); sphere(0.5, (sx, -15.2, J + 0.75), "Mandir_Trim")
PH = 4.6
for py in (-9.0, -5.2, -1.4):                                       # mandap ke khambe (3 qataar x 4)
    for px in (-5.2, -1.8, 1.8, 5.2): pillar(px, py, J, PH)
stone(cube(12.6, 10.4, 0.5, (0, -5.2, J + PH), "Mandir_Trim", 2.0), 0.03, 0); top = stepped_roof(12.0, 9.8, J + PH + 0.5, 6, 0.5)
sphere(0.55, (0, -5.2, top + 0.3), "Mandir_Brass", 0.9); cyl(0.12, 0.9, (0, -5.2, top + 0.6), "Mandir_Brass", 8, 1.0, 0.01)
# antaraal + garbh-grih
ratha(8.2, 5.0, PH + 0.6, (0, 2.4, J), "Mandir_Stone"); cube(2.4, 0.5, 3.6, (0, -0.2, J), "Mandir_Dark", 1.0); cube(3.0, 0.4, 0.5, (0, -0.25, J + 3.6), "Mandir_Trim", 1.0)       # andhera dwaar
ratha(10.0, 10.0, PH + 1.6, (0, 8.6, J), "Mandir_Stone")
for nx in (-5.4, 5.4): cube(0.5, 1.6, 2.2, (nx, 8.6, J + 1.4), "Mandir_Dark", 1.0); cube(0.6, 2.0, 0.3, (nx, 8.6, J + 3.6), "Mandir_Trim", 1.0)                                # bagal ke aale
cube(1.6, 0.5, 2.2, (0, 13.9, J + 1.4), "Mandir_Dark", 1.0)
stone(cube(10.8, 10.8, 0.5, (0, 8.6, J + PH + 1.6), "Mandir_Trim", 2.0), 0.03, 0)
tz = shikhara(9.6, J + PH + 2.1, 17.5, 0, 8.6)
for (cx_, cy_) in ((-3.9, 4.7), (3.9, 4.7), (-3.9, 12.5), (3.9, 12.5)): shikhara(2.6, J + PH + 2.1, 6.0, cx_, cy_, 7)                                                           # kone ke chhote shikhar (urushringa)
cyl(0.05, 3.2, (0.4, 8.6, tz - 0.6), "Mandir_Dark", 6); mesh_obj("flag", [(0.4, 8.6, tz + 2.5), (2.4, 8.6, tz + 2.0), (0.4, 8.6, tz + 1.5)], [(0, 1, 2)], "Mandir_Cloth", 1.0)    # dhwaj
finish("SM_Mandir_Main")
# ---- Chhota mandir (deori)
stone(cube(4.6, 4.6, 0.9, (0, 0, -0.15), "Mandir_Dark", 2.0), 0.05, 1, 0.08); stone(cube(4.0, 4.0, 0.3, (0, 0, 0.75), "Mandir_Trim", 2.0), 0.03, 0); stairs(1.8, 4, 1.05, -2.0)
ratha(3.2, 3.2, 2.6, (0, 0, 1.05), "Mandir_Stone"); cube(1.0, 0.4, 1.9, (0, -1.5, 1.05), "Mandir_Dark", 1.0); stone(cube(3.6, 3.6, 0.3, (0, 0, 3.65), "Mandir_Trim", 2.0), 0.03, 0)
shikhara(3.0, 3.95, 5.2, 0, 0, 8); finish("SM_Mandir_Shrine")
# ---- Toran-dwaar
for sx in (-3.4, 3.4): stone(cube(1.9, 1.9, 0.8, (sx, 0, -0.1), "Mandir_Dark", 1.6), 0.04, 1, 0.08); pillar(sx, 0, 0.7, 6.4, 0.42)
stone(cube(9.6, 1.5, 0.7, (0, 0, 7.1), "Mandir_Trim", 2.0), 0.03, 0); stone(cube(8.4, 1.2, 0.6, (0, 0, 7.8), "Mandir_Stone", 2.0), 0.03, 0); stone(cube(10.4, 1.7, 0.4, (0, 0, 8.4), "Mandir_Trim", 2.0), 0.03, 0)
for sx in (-2.4, 0, 2.4): shikhara(1.5, 8.8, 2.6 if sx else 3.4, sx, 0, 5)
for k in range(7): cyl(0.16, 0.34, (-2.4 + k * 0.8, 0, 6.5), "Mandir_Brass", 10, 1.0, 0.06)                                                                                    # latakti ghantiyan
finish("SM_Mandir_Torana")
# ---- Deep-stambh (diyon ka khamba)
stone(cube(2.2, 2.2, 0.7, (0, 0, -0.1), "Mandir_Dark", 1.6), 0.04, 1, 0.08); cyl(0.5, 9.0, (0, 0, 0.6), "Mandir_Stone", 12, 1.5, 0.24)
for k in range(8):
    zz = 1.6 + k * 0.95; rr = 0.5 - 0.26 * k / 8
    for an in range(4): a_ = an * math.pi / 2 + (k % 2) * math.pi / 4; cube(0.5, 0.16, 0.08, (math.cos(a_) * (rr + 0.25), math.sin(a_) * (rr + 0.25), zz), "Mandir_Trim", 0.6, a_)
sphere(0.34, (0, 0, 9.8), "Mandir_Brass"); finish("SM_Mandir_Deepstambh")
# ---- Parkota (8 m ka khand) upar kangure ke saath
stone(taper_box(8.2, 0.9, 3.0, (0, 0, -0.2), "Mandir_Stone", 0.15), 0.1, 2, 0.1); stone(cube(8.4, 1.15, 0.3, (0, 0, 2.8), "Mandir_Trim", 2.0), 0.03, 0)
for k in range(6): stone(cube(0.7, 0.9, 0.55, (-3.5 + k * 1.4, 0, 3.1), "Mandir_Stone", 1.0), 0.05, 1, 0.04)
finish("SM_Mandir_Wall_8m")
# ---- Patthar ka farsh (12 m), toota khamba, nandi ka chabutra, bali-vedi
stone(cube(12.0, 12.0, 0.4, (0, 0, -0.3), "Mandir_Trim", 2.4), 0.03, 2, 0.05); finish("SM_Mandir_Floor_12m")
pillar(0, 0, 0, 3.2, 0.34); finish("SM_Mandir_Pillar")
stone(cube(3.4, 4.6, 0.9, (0, 0, -0.1), "Mandir_Dark", 1.8), 0.05, 1, 0.08); stone(cube(2.8, 4.0, 0.3, (0, 0, 0.8), "Mandir_Trim", 1.8), 0.03, 0)
for (px, py) in ((-1.1, -1.6), (1.1, -1.6), (-1.1, 1.6), (1.1, 1.6)): pillar(px, py, 1.1, 2.4, 0.16)
stepped_roof(3.4, 4.6, 3.5, 3, 0.3); stone(cube(1.4, 2.4, 1.1, (0, 0, 1.1), "Mandir_Dark", 1.2), 0.25, 2, 0.1); sphere(0.5, (0, -1.3, 1.9), "Mandir_Dark", 0.9)                 # baitha hua nandi (saada aakar)
finish("SM_Mandir_Nandi")
stone(cube(7.2, 7.2, 1.4, (0, 0, -0.15), "Mandir_Dark", 2.0), 0.06, 1, 0.1); stone(cube(6.2, 6.2, 0.4, (0, 0, 1.25), "Mandir_Trim", 2.0), 0.03, 0); stairs(2.6, 6, 1.65, -3.1)
finish("SM_Mandir_Peeth")
