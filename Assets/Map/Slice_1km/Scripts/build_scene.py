"""KAALRAAT 1 km slice: realistic Blender scene (terrain + village + temple + foliage + dusk fog).
blender -b --python build_scene.py -- <out_dir_for_renders> [save_blend_path]
Needs: make_terrain.py outputs, Poly Haven downloads (Tools/download_polyhaven.py), baked billboards."""
import bpy, bmesh, numpy as np, math, json, sys, os, random
from mathutils import Vector, Matrix

ROOT = r"C:/Unreal/Kaalraat/Assets"
M = ROOT + "/Map/Slice_1km"; PH = ROOT + "/ThirdParty/PolyHaven"; BB = ROOT + "/Map/Foliage/Billboards"
args = sys.argv[sys.argv.index('--') + 1:]; OUT = args[0]; SAVE = args[1] if len(args) > 1 else None
random.seed(7); rng = np.random.default_rng(7)

for o in list(bpy.data.objects): bpy.data.objects.remove(o, do_unlink=True)
sc = bpy.context.scene; col = sc.collection
h = np.load(M + "/height_m.npy"); meta = json.load(open(M + "/Slice_1km_Layout.json")); N = h.shape[0]; HALF = N // 2
def HT(x, y):  # UE metres -> height
    return float(h[int(np.clip(round(y) + HALF, 0, N - 1)), int(np.clip(round(x) + HALF, 0, N - 1))])
def B(x, y, z=0.0): return Vector((x, -y, z))  # UE (x,y) -> Blender

# ---------------------------------------------------------------- materials
def img(path, non_color=False):
    im = bpy.data.images.load(path, check_existing=True)
    if non_color: im.colorspace_settings.name = 'Non-Color'
    return im
def tex_paths(name):
    d = f"{PH}/Textures/{name}"; res = '2k' if os.path.exists(f"{d}/{name}_diff_2k.jpg") else '1k'
    return f"{d}/{name}_diff_{res}.jpg", f"{d}/{name}_nor_gl_{res}.jpg", f"{d}/{name}_arm_{res}.jpg"
_mats = {}
def pbr(name, tex, tint=(1, 1, 1), damp=0.0, bump=1.0):
    """Tiling PBR material; `damp` darkens the bottom 1 m (rising damp / mud splash)."""
    key = (name, tex, tint, damp)
    if key in _mats: return _mats[key]
    m = bpy.data.materials.new(name); m.use_nodes = True; nt = m.node_tree; bs = nt.nodes['Principled BSDF']
    d, n, a = tex_paths(tex)
    td = nt.nodes.new('ShaderNodeTexImage'); td.image = img(d)
    tn = nt.nodes.new('ShaderNodeTexImage'); tn.image = img(n, True)
    ta = nt.nodes.new('ShaderNodeTexImage'); ta.image = img(a, True)
    mix = nt.nodes.new('ShaderNodeMixRGB'); mix.blend_type = 'MULTIPLY'; mix.inputs[0].default_value = 1; mix.inputs[2].default_value = (*tint, 1)
    nt.links.new(td.outputs[0], mix.inputs[1]); last = mix.outputs[0]
    if damp > 0:
        geo = nt.nodes.new('ShaderNodeNewGeometry'); sep = nt.nodes.new('ShaderNodeSeparateXYZ'); nt.links.new(geo.outputs['Position'], sep.inputs[0])
        obj = nt.nodes.new('ShaderNodeObjectInfo'); sepo = nt.nodes.new('ShaderNodeSeparateXYZ'); nt.links.new(obj.outputs['Location'], sepo.inputs[0])
        sub = nt.nodes.new('ShaderNodeMath'); sub.operation = 'SUBTRACT'; nt.links.new(sep.outputs['Z'], sub.inputs[0]); nt.links.new(sepo.outputs['Z'], sub.inputs[1])
        nz = nt.nodes.new('ShaderNodeTexNoise'); nz.inputs['Scale'].default_value = 1.5
        addn = nt.nodes.new('ShaderNodeMath'); addn.operation = 'ADD'; nt.links.new(sub.outputs[0], addn.inputs[0]); nt.links.new(nz.outputs[0], addn.inputs[1])
        ramp = nt.nodes.new('ShaderNodeMapRange'); ramp.inputs[1].default_value = 0.45; ramp.inputs[2].default_value = 1.7; ramp.inputs[3].default_value = damp; ramp.inputs[4].default_value = 0.0
        nt.links.new(addn.outputs[0], ramp.inputs[0])
        dm = nt.nodes.new('ShaderNodeMixRGB'); dm.blend_type = 'MIX'; dm.inputs[2].default_value = (0.11, 0.085, 0.06, 1)
        nt.links.new(ramp.outputs[0], dm.inputs[0]); nt.links.new(last, dm.inputs[1]); last = dm.outputs[0]
    nt.links.new(last, bs.inputs['Base Color'])
    sepc = nt.nodes.new('ShaderNodeSeparateColor'); nt.links.new(ta.outputs[0], sepc.inputs[0]); nt.links.new(sepc.outputs[1], bs.inputs['Roughness'])
    nm = nt.nodes.new('ShaderNodeNormalMap'); nm.inputs[0].default_value = bump; nt.links.new(tn.outputs[0], nm.inputs[1]); nt.links.new(nm.outputs[0], bs.inputs['Normal'])
    _mats[key] = m; return m
def flat(name, rgb, rough=0.8):
    m = bpy.data.materials.new(name); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*rgb, 1); b.inputs['Roughness'].default_value = rough; return m

def box_uv(o, size=2.0):
    bpy.context.view_layer.objects.active = o
    for x in bpy.context.selected_objects: x.select_set(False)
    o.select_set(True); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.cube_project(cube_size=size, scale_to_bounds=False); bpy.ops.object.mode_set(mode='OBJECT')
def mesh_obj(name, verts, faces, mat, uv=2.0, parent=None, smooth=False):
    me = bpy.data.meshes.new(name); me.from_pydata(verts, [], faces); me.update(); o = bpy.data.objects.new(name, me); col.objects.link(o)
    if mat: me.materials.append(mat)
    if uv: box_uv(o, uv)
    if parent: o.parent = parent
    return o
def cube(name, sx, sy, sz, loc, mat, uv=2.0, parent=None, rot=0.0):
    x, y, z = sx / 2, sy / 2, sz
    v = [(-x, -y, 0), (x, -y, 0), (x, y, 0), (-x, y, 0), (-x, -y, z), (x, -y, z), (x, y, z), (-x, y, z)]
    f = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
    o = mesh_obj(name, v, f, mat, uv, parent); o.location = loc; o.rotation_euler.z = rot; return o
def cyl(name, r, hgt, loc, mat, parent=None, seg=10, uv=1.0):
    bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=hgt, vertices=seg, location=(loc[0], loc[1], loc[2] + hgt / 2)); o = bpy.context.active_object; o.name = name
    o.data.materials.append(mat); box_uv(o, uv); bpy.ops.object.shade_smooth()
    if parent: o.parent = parent
    return o

# ---------------------------------------------------------------- terrain
def build_terrain():
    S = 2; hs = h[::S, ::S]; n = hs.shape[0]; xs = np.arange(n) * S - HALF
    verts = [(float(x), float(-y), float(hs[j, i])) for j, y in enumerate(xs) for i, x in enumerate(xs)]
    faces = [(j * n + i, j * n + i + 1, (j + 1) * n + i + 1, (j + 1) * n + i) for j in range(n - 1) for i in range(n - 1)]
    me = bpy.data.meshes.new("Terrain"); me.from_pydata(verts, [], faces); me.update(); uv = me.uv_layers.new()
    for p in me.polygons:
        p.use_smooth = True
        for li in p.loop_indices:
            vi = me.loops[li].vertex_index; uv.data[li].uv = ((vi % n) / (n - 1), 1 - (vi // n) / (n - 1))
    t = bpy.data.objects.new("Terrain", me); col.objects.link(t)
    m = bpy.data.materials.new("M_Terrain"); m.use_nodes = True; nt = m.node_tree; bs = nt.nodes['Principled BSDF']; bs.inputs['Roughness'].default_value = 0.92
    uvn = nt.nodes.new('ShaderNodeTexCoord')
    def tiled(tex, tile_m):
        mp = nt.nodes.new('ShaderNodeMapping'); s = (N - 1) / tile_m; mp.inputs['Scale'].default_value = (s, s, s)
        ti = nt.nodes.new('ShaderNodeTexImage'); ti.image = img(tex_paths(tex)[0]); nt.links.new(uvn.outputs['UV'], mp.inputs[0]); nt.links.new(mp.outputs[0], ti.inputs[0]); return ti.outputs[0]
    def mask(layer):
        ti = nt.nodes.new('ShaderNodeTexImage'); ti.image = img(f"{M}/Layers/Slice_1km_{layer}.png", True); ti.extension = 'EXTEND'; nt.links.new(uvn.outputs['UV'], ti.inputs[0]); return ti.outputs[0]
    cur = tiled('sparse_grass', 7)
    for layer, tex, tile, gain in [('Forest', 'forest_ground_04', 6, 1.6), ('Mud', 'brown_mud_03', 6, 1.4), ('Swamp', 'brown_mud_leaves_01', 5, 1.5),
                                   ('Riverbank', 'river_small_rocks', 5, 1.5), ('Dirt', 'dry_mud_field_001', 7, 1.5), ('Rock', 'rock_face_03', 9, 1.6)]:
        g = nt.nodes.new('ShaderNodeMath'); g.operation = 'MULTIPLY'; g.use_clamp = True; g.inputs[1].default_value = gain; nt.links.new(mask(layer), g.inputs[0])
        mx = nt.nodes.new('ShaderNodeMixRGB'); nt.links.new(g.outputs[0], mx.inputs[0]); nt.links.new(cur, mx.inputs[1]); nt.links.new(tiled(tex, tile), mx.inputs[2]); cur = mx.outputs[0]
    # break up tiling with a large-scale tint
    nz = nt.nodes.new('ShaderNodeTexNoise'); nz.inputs['Scale'].default_value = 0.02; nz.inputs['Detail'].default_value = 4
    geo = nt.nodes.new('ShaderNodeNewGeometry'); nt.links.new(geo.outputs['Position'], nz.inputs['Vector'])
    mr = nt.nodes.new('ShaderNodeMapRange'); mr.inputs[3].default_value = 0.55; mr.inputs[4].default_value = 1.1; nt.links.new(nz.outputs[0], mr.inputs[0])
    mul = nt.nodes.new('ShaderNodeMixRGB'); mul.blend_type = 'MULTIPLY'; mul.inputs[0].default_value = 1; nt.links.new(cur, mul.inputs[1]); nt.links.new(mr.outputs[0], mul.inputs[2])
    nt.links.new(mul.outputs[0], bs.inputs['Base Color'])
    bump = nt.nodes.new('ShaderNodeBump'); bump.inputs['Strength'].default_value = 0.35; nt.links.new(cur, bump.inputs['Height']); nt.links.new(bump.outputs[0], bs.inputs['Normal'])
    me.materials.append(m)
    bpy.ops.mesh.primitive_plane_add(size=1400, location=(0, 0, meta['water_level_cm'] / 100)); w = bpy.context.active_object; w.name = "Water"
    wm = bpy.data.materials.new("M_Water"); wm.use_nodes = True; wb = wm.node_tree.nodes['Principled BSDF']
    wb.inputs['Base Color'].default_value = (0.025, 0.05, 0.04, 1); wb.inputs['Roughness'].default_value = 0.06
    wn = wm.node_tree.nodes.new('ShaderNodeTexNoise'); wn.inputs['Scale'].default_value = 0.6; wbp = wm.node_tree.nodes.new('ShaderNodeBump'); wbp.inputs['Strength'].default_value = 0.08
    wm.node_tree.links.new(wn.outputs[0], wbp.inputs['Height']); wm.node_tree.links.new(wbp.outputs[0], wb.inputs['Normal']); w.data.materials.append(wm)

# ---------------------------------------------------------------- houses
WALLS = [('clay_plaster', (1, 0.95, 0.88)), ('worn_mossy_plasterwall', (1, 1, 1)), ('yellow_plaster', (0.85, 0.8, 0.7)), ('blue_plaster_weathered', (0.8, 0.85, 0.85)),
         ('plastered_wall_04', (0.95, 0.9, 0.82)), ('rough_plaster_broken', (0.95, 0.9, 0.85))]
def gable_roof(name, w, d, base_z, rise, over, mat, parent, thick=0.12):
    """Ridge runs along X (width). Overhang `over` on all sides."""
    x, y = w / 2 + over, d / 2 + over; ez = base_z - over * rise / (d / 2)
    v = [(-x, -y, ez), (x, -y, ez), (x, 0, base_z + rise), (-x, 0, base_z + rise), (-x, y, ez), (x, y, ez)]
    o = mesh_obj(name, v, [(0, 1, 2, 3), (3, 2, 5, 4)], mat, 2.2, parent)
    s = o.modifiers.new('s', 'SOLIDIFY'); s.thickness = thick; s.offset = 1; return o
def gable_walls(name, w, d, base_z, rise, mat, parent):
    x, y = w / 2, d / 2
    return mesh_obj(name, [(-x, -y, base_z), (-x, y, base_z), (-x, 0, base_z + rise), (x, -y, base_z), (x, y, base_z), (x, 0, base_z + rise)], [(0, 1, 2), (4, 3, 5)], mat, 2.0, parent)
def house(name, ue_x, ue_y, rot_deg, w=6.0, d=5.0, floors=1, roof='tile', wall=0, veranda=True, ruin=False, face=None):
    z0 = HT(ue_x, ue_y); root = bpy.data.objects.new(name, None); col.objects.link(root)
    wt, tint = WALLS[wall % len(WALLS)]; mw = pbr(f"M_Wall_{wt}", wt, tint, damp=0.75)
    mp = pbr("M_Plinth", 'large_sandstone_blocks', (0.75, 0.72, 0.68), damp=0.5); mwood = pbr("M_Wood", 'weathered_brown_planks', (0.75, 0.7, 0.65)); mdoor = pbr("M_Door", 'old_planks_02', (0.6, 0.62, 0.6))
    mroof = {'tile': pbr("M_RoofTile", 'clay_roof_tiles_02', (0.85, 0.8, 0.78)), 'thatch': pbr("M_Thatch", 'thatch_roof_angled', (0.8, 0.78, 0.7)),
             'tin': pbr("M_Tin", 'rusty_corrugated_iron', (0.9, 0.9, 0.9))}[roof]
    ph = 0.4; hgt = 2.7 * floors
    cube(name + "_plinth", w + 1.0, d + (2.6 if veranda else 1.0), ph, (0, -0.8 if veranda else 0, -0.05), mp, 1.6, root)
    if ruin:
        for k, (sx, sy, lx, ly, hh) in enumerate([(w, 0.35, 0, d / 2, 2.2), (0.35, d, -w / 2, 0, 1.4), (w * 0.45, 0.35, -w * 0.27, -d / 2, 1.9), (0.35, d * 0.5, w / 2, d * 0.25, 2.5)]):
            o = cube(f"{name}_w{k}", sx, sy, hh, (lx, ly, ph), pbr("M_BrokenBrick", 'broken_brick_wall', (0.9, 0.85, 0.8), damp=0.6), 2.0, root)
    else:
        cube(name + "_walls", w, d, hgt, (0, 0, ph), mw, 2.4, root)
        rise = d * 0.28; over = 0.55
        gable_walls(name + "_gable", w, d, ph + hgt, rise, mw, root); gable_roof(name + "_roof", w, d, ph + hgt, rise, over, mroof, root)
        cube(name + "_ridge", w + 2 * over, 0.18, 0.1, (0, 0, ph + hgt + rise + 0.06), mwood, 1.0, root)
        band = [(0.33, 0.12, 0.08), (0.10, 0.22, 0.30), (0.12, 0.25, 0.14), (0.30, 0.20, 0.08)][wall % 4]
        cube(name + "_dado", w + 0.04, d + 0.04, 0.85, (0, 0, ph), pbr(f"M_Dado_{wall % 4}", 'rough_plaster_broken', band, damp=0.8), 2.4, root)
        nr = int(w / 0.8)
        for k in range(nr + 1):                      # rafter ends under both eaves
            rx = -w / 2 + k * w / nr
            for sgn in (-1, 1): cube(name + "_rafter", 0.09, over + 0.25, 0.1, (rx, sgn * (d / 2 + over / 2 - 0.05), ph + hgt - 0.22), mwood, 1.0, root)
        for k in range(2): cube(name + "_step", 1.6 - k * 0.2, 0.35, 0.2 * (2 - k) - 0.02, (-w * 0.12, -d / 2 - (2.3 if veranda else 0.65) - k * 0.35, -0.05), mp, 1.2, root)
        # door + frame (front = -Y)
        cube(name + "_doorframe", 1.25, 0.12, 2.15, (-w * 0.12, -d / 2 - 0.03, ph), mwood, 1.0, root)
        cube(name + "_door", 1.0, 0.1, 2.0, (-w * 0.12, -d / 2 - 0.07, ph), mdoor, 1.2, root)
        for fl in range(floors):
            zz = ph + 1.05 + fl * 2.7
            for wx in ([w * 0.28] if fl == 0 else [-w * 0.25, w * 0.25]):
                cube(f"{name}_winframe{fl}", 1.0, 0.12, 1.0, (wx, -d / 2 - 0.03, zz), mwood, 1.0, root)
                cube(f"{name}_win{fl}", 0.8, 0.1, 0.8, (wx, -d / 2 - 0.07, zz + 0.1), mdoor, 0.9, root)
                for b in range(3): cyl(f"{name}_bar", 0.012, 0.8, (wx - 0.2 + b * 0.2, -d / 2 - 0.13, zz + 0.1), flat("M_Iron", (0.05, 0.04, 0.035), 0.6), root, 6)
            cube(f"{name}_winS{fl}", 0.1, 0.9, 0.9, (w / 2 + 0.03, 0, zz), mdoor, 0.9, root)
        if veranda:
            vz = ph + 2.25
            x, y0, y1 = w / 2 + 0.3, -d / 2, -d / 2 - 2.0
            o = mesh_obj(name + "_verroof", [(-x, y0, vz + 0.35), (x, y0, vz + 0.35), (x, y1, vz - 0.25), (-x, y1, vz - 0.25)], [(0, 3, 2, 1)], mroof if roof != 'thatch' else pbr("M_Tin", 'rusty_corrugated_iron'), 2.2, root)
            s = o.modifiers.new('s', 'SOLIDIFY'); s.thickness = 0.07
            for px in (-w / 2 + 0.1, 0.6, w / 2 - 0.1): cyl(name + "_post", 0.07, 2.1, (px, -d / 2 - 1.75, ph), mwood, root, 8)
            cube(name + "_beam", w + 0.4, 0.12, 0.14, (0, -d / 2 - 1.75, ph + 2.05), mwood, 1.0, root)
    root.location = B(ue_x, ue_y, z0)
    if face is not None:
        t = B(face[0], face[1]); root.rotation_euler.z = math.atan2(t.y - root.location.y, t.x - root.location.x) + math.pi / 2 + math.radians(rot_deg * 0.25)
    else: root.rotation_euler.z = math.radians(-rot_deg)
    return root

def village():
    gx, gy = meta['poi_cm']['PuranaGaon'][0] / 100, meta['poi_cm']['PuranaGaon'][1] / 100
    L = [  # id, dx, dy (m), rot, w, d, floors, roof, wall, veranda, ruin   (from Docs/POI_PuranaGaon.md)
        ('PG_House_S_1', -25, -20, 15, 6, 5, 1, 'tile', 0, True, False), ('PG_House_S_2', 15, -10, -20, 6, 5, 1, 'thatch', 2, True, False),
        ('PG_House_S_3', -20, 20, 45, 6, 5, 1, 'tile', 3, False, False), ('PG_House_S_4', -15, 35, -10, 6.5, 5, 1, 'tin', 4, True, False),
        ('PG_House_M_1', -22, -4, 95, 9, 6, 1, 'tile', 1, True, False), ('PG_House_M_2', 10, 25, -30, 9, 6, 1, 'tile', 5, True, False),
        ('PG_House_2S_1', 17, 9, -90, 8, 7, 2, 'tile', 0, True, False), ('PG_Shop_1', 10, -27, -5, 7, 4, 1, 'tin', 2, True, False),
        ('PG_Shop_2', -27, 14, 115, 7, 4, 1, 'tin', 1, True, False), ('PG_Ruin_1', 17, 37, 60, 7, 5.5, 1, 'tile', 0, False, True)]
    for (n, dx, dy, r, w, d, fl, roof, wall, ver, ruin) in L: house(n, gx + dx, gy + dy, r, w, d, fl, roof, wall, ver, ruin, face=(gx, gy))
    # well with wooden frame
    z = HT(gx, gy); ms = pbr("M_WellStone", 'mossy_stone_wall', (0.8, 0.8, 0.78), damp=0.6); mwood = pbr("M_Wood", 'weathered_brown_planks', (0.75, 0.7, 0.65))
    bpy.ops.mesh.primitive_cylinder_add(radius=1.25, depth=0.9, vertices=20, end_fill_type='NOTHING', location=B(gx, gy, z + 0.4)); o = bpy.context.active_object; o.name = "PG_Well"
    s = o.modifiers.new('s', 'SOLIDIFY'); s.thickness = 0.3; o.data.materials.append(ms); box_uv(o, 1.5)
    cube("PG_Well_base", 4.2, 4.2, 0.25, B(gx, gy, z - 0.1), pbr("M_Plinth", 'large_sandstone_blocks', (0.75, 0.72, 0.68), damp=0.5), 1.6)
    for sx in (-1.45, 1.45): cyl("PG_Well_post", 0.08, 2.4, B(gx + sx, gy, z), mwood, None, 8)
    cube("PG_Well_beam", 3.2, 0.12, 0.12, B(gx, gy, z + 2.35), mwood, 1.0)
    clay = flat("M_ClayPot", (0.42, 0.20, 0.11), 0.75); straw = pbr("M_Thatch", 'thatch_roof_angled', (0.8, 0.78, 0.7)); rope = flat("M_Rope", (0.45, 0.38, 0.26), 0.9)
    def matka(x, y, r=0.24):
        bpy.ops.mesh.primitive_uv_sphere_add(radius=r, segments=14, ring_count=8, location=B(x, y, HT(x, y) + r * 0.85)); o = bpy.context.active_object; o.name = "PG_Matka"; o.scale.z = 0.9; o.data.materials.append(clay); bpy.ops.object.shade_smooth()
        cyl("PG_MatkaNeck", r * 0.45, r * 0.3, B(x, y, HT(x, y) + r * 1.55), clay, None, 12)
    def charpai(x, y, rot):
        root = bpy.data.objects.new("PG_Charpai", None); col.objects.link(root)
        for (lx, ly) in ((-0.95, -0.45), (0.95, -0.45), (0.95, 0.45), (-0.95, 0.45)): cyl("leg", 0.035, 0.45, (lx, ly, 0), mwood, root, 6)
        for (sx, sy, lx, ly) in ((1.95, 0.06, 0, -0.45), (1.95, 0.06, 0, 0.45), (0.06, 0.95, -0.95, 0), (0.06, 0.95, 0.95, 0)): cube("rail", sx, sy, 0.06, (lx, ly, 0.42), mwood, 1.0, root)
        cube("weave", 1.85, 0.85, 0.02, (0, 0, 0.44), rope, 0.3, root); root.location = B(x, y, HT(x, y)); root.rotation_euler.z = rot
    def haystack(x, y, r=1.6):
        bpy.ops.mesh.primitive_cone_add(radius1=r, radius2=r * 0.15, depth=r * 1.7, vertices=16, location=B(x, y, HT(x, y) + r * 0.85)); o = bpy.context.active_object; o.name = "PG_Haystack"; o.data.materials.append(straw); box_uv(o, 1.5); bpy.ops.object.shade_smooth()
    def tulsi(x, y):
        z = HT(x, y); cube("PG_TulsiBase", 0.7, 0.7, 0.9, B(x, y, z), flat("M_Tulsi", (0.55, 0.16, 0.10), 0.8), 1.0); cube("PG_TulsiTop", 0.85, 0.85, 0.12, B(x, y, z + 0.9), flat("M_TulsiW", (0.8, 0.78, 0.7), 0.8), 1.0)
    for (dx, dy) in [(-3.2, 2.0), (-3.6, 2.5), (-2.9, 2.6), (3.0, -2.2), (-16, -12), (-15.5, -12.6), (12, 18), (9, -20)]: matka(gx + dx, gy + dy)
    for (dx, dy, r) in [(-14, -14, 0.4), (8, 12, 1.2), (-17, 14, 2.0), (6, -18, 0.2)]: charpai(gx + dx, gy + dy, r)
    for (dx, dy, r) in [(-34, 6, 1.9), (26, -18, 1.5), (-8, 42, 1.7)]: haystack(gx + dx, gy + dy, r)
    for (dx, dy) in [(-12, -8), (10, 15)]: tulsi(gx + dx, gy + dy)
    # compound wall (south) with gaps
    mb = pbr("M_BrokenBrick", 'broken_brick_wall', (0.9, 0.85, 0.8), damp=0.6)
    for k, (x0, ln, hh) in enumerate([(-22, 14, 1.7), (-4, 7, 1.2), (8, 12, 1.8)]): cube(f"PG_Compound_{k}", ln, 0.4, hh, B(gx + x0 + ln / 2, gy + 30, HT(gx + x0 + ln / 2, gy + 30) - 0.1), mb, 2.0)

# ---------------------------------------------------------------- temple
def temple():
    mx, my = meta['poi_cm']['MandirHill'][0] / 100, meta['poi_cm']['MandirHill'][1] / 100; z = HT(mx, my)
    st = pbr("M_TempleStone", 'large_sandstone_blocks', (0.78, 0.74, 0.68), damp=0.55); ms = pbr("M_TempleMoss", 'mossy_stone_wall', (0.75, 0.75, 0.72), damp=0.5)
    cube("MH_Plinth", 20, 28, 1.2, B(mx, my, z - 0.2), ms, 2.5)
    cube("MH_Garbha", 8, 8, 6, B(mx, my - 6, z + 1.0), st, 2.5)
    for k in range(7):  # shikhara
        s = 7.6 * (1 - k / 8.5); cube(f"MH_Shikhara_{k}", s, s, 1.5, B(mx, my - 6, z + 7.0 + k * 1.5), st if k % 2 else ms, 2.2)
    cyl("MH_Kalash", 0.5, 1.4, B(mx, my - 6, z + 17.5), flat("M_Brass", (0.5, 0.36, 0.12), 0.35), None, 12)
    cube("MH_MandapRoof", 11, 11, 0.7, B(mx, my + 6, z + 5.2), st, 2.5); cube("MH_MandapRoof2", 8, 8, 0.6, B(mx, my + 6, z + 5.9), ms, 2.5)
    for ax in (-4.5, -1.5, 1.5, 4.5):
        for ay in (1.5, 4.5, 7.5, 10.5):
            if abs(ax) > 4 or ay in (1.5, 10.5):
                cube("MH_PillarBase", 0.9, 0.9, 0.4, B(mx + ax, my + ay, z + 1.0), st, 1.0); cyl("MH_Pillar", 0.32, 3.9, B(mx + ax, my + ay, z + 1.3), st, None, 10, 1.2)
    for s in range(14):  # grand stairs to the south-west
        cube(f"MH_Step_{s}", 6, 1.1, 0.5, B(mx, my + 14 + s * 1.05, z + 0.6 - s * 0.42), st, 1.6)
    cube("MH_BellTower", 2.2, 2.2, 7.5, B(mx - 8, my + 2, z + 1.0), ms, 2.0); cube("MH_BellCap", 3.0, 3.0, 0.5, B(mx - 8, my + 2, z + 8.5), st, 2.0)
    # ghat steps
    ex, ey = meta['poi_cm']['EscapeGhat'][0] / 100, meta['poi_cm']['EscapeGhat'][1] / 100
    for s in range(9): cube(f"EG_Step_{s}", 22, 1.5, 0.45, B(ex + 6, ey + 14 + s * 1.4, -0.9 - s * 0.42), st, 1.8, rot=math.radians(-28))

# ---------------------------------------------------------------- imported props
def imp(name, decimate=None):
    before = set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=f"{PH}/Models/{name}/{name}.gltf")
    new = [o for o in bpy.data.objects if o not in before]; ms = [o for o in new if o.type == 'MESH']
    for o in ms:
        if decimate and len(o.data.polygons) > 3000:
            bpy.context.view_layer.objects.active = o; m = o.modifiers.new('d', 'DECIMATE'); m.ratio = decimate; bpy.ops.object.modifier_apply(modifier='d')
    return ms
def put(src, ue_x, ue_y, scale=1.0, rot=None, zoff=0.0):
    o = bpy.data.objects.new(src.name + "_i", src.data); col.objects.link(o)
    o.location = B(ue_x, ue_y, HT(ue_x, ue_y) + zoff); o.scale = (scale,) * 3; o.rotation_euler = (0, 0, random.random() * 6.28 if rot is None else rot); return o
def props_and_rocks():
    gx, gy = -200, 0; mx, my = 300, -250
    rocks = imp('rock_moss_set_01', 0.15) + imp('rock_moss_set_02', 0.15) + imp('boulder_01', 0.1)
    for o in rocks: o.location = (0, 0, -900)
    for _ in range(70):
        a = random.random() * 6.28; r = 26 + random.random() * 105; put(random.choice(rocks), mx + r * math.cos(a), my + r * math.sin(a), 1.2 + random.random() * 2.6, zoff=-0.2)
    for _ in range(60):
        x, y = random.uniform(-380, 380), random.uniform(-380, 380)
        if math.hypot(x - gx, y - gy) > 85: put(random.choice(rocks), x, y, 0.8 + random.random() * 1.8, zoff=-0.2)
    barrel = imp('Barrel_01')[0]; tyre = imp('old_tyre')[0]; pit = imp('stone_fire_pit')[0]
    for o in (barrel, tyre, pit): o.location = (0, 0, -900)
    for (dx, dy) in [(-19, -15), (-18.2, -15.6), (12, -22), (20, 4), (-24, 9), (6, 20)]: put(barrel, gx + dx, gy + dy, 1.0)
    for (dx, dy) in [(8, -23), (-12, 30)]: put(tyre, gx + dx, gy + dy, 1.0)
    put(pit, gx + 5, gy + 6, 1.2)
    shr = imp('shrub_02', 0.5) + imp('fern_02')
    for o in shr: o.location = (0, 0, -900)
    for _ in range(260):
        a = random.random() * 6.28; r = 30 + random.random() * 75; x, y = gx + r * math.cos(a), gy + r * math.sin(a)
        put(random.choice(shr), x, y, 0.7 + random.random() * 0.9, zoff=-0.05)

# ---------------------------------------------------------------- billboard trees
def trees():
    info = json.load(open(BB + "/billboards.json")); F = np.asarray(bpy.data.images.load(f"{M}/Layers/Slice_1km_Forest.png").pixels[:]).reshape(N, N, -1)[::-1, :, 0]
    D = np.asarray(bpy.data.images.load(f"{M}/Layers/Slice_1km_Dirt.png").pixels[:]).reshape(N, N, -1)[::-1, :, 0]
    protos = {}
    for name, inf in info.items():
        s = inf['card_size_m']; hw = s / 2; me = bpy.data.meshes.new("BB_" + name)
        v = [(-hw, 0, 0), (hw, 0, 0), (hw, 0, s), (-hw, 0, s), (0, -hw, 0), (0, hw, 0), (0, hw, s), (0, -hw, s)]
        me.from_pydata(v, [], [(0, 1, 2, 3), (4, 5, 6, 7)]); me.update(); uv = me.uv_layers.new()
        for p in me.polygons:
            for k, li in enumerate(p.loop_indices): uv.data[li].uv = [(0, 0), (1, 0), (1, 1), (0, 1)][k]
        for tag in 'AB':
            m = bpy.data.materials.new(f"M_BB_{name}_{tag}"); m.use_nodes = True; nt = m.node_tree; bs = nt.nodes['Principled BSDF']
            ti = nt.nodes.new('ShaderNodeTexImage'); ti.image = img(f"{BB}/T_{name}_{tag}.png"); ti.extension = 'CLIP'
            dark = nt.nodes.new('ShaderNodeMixRGB'); dark.blend_type = 'MULTIPLY'; dark.inputs[0].default_value = 1; dark.inputs[2].default_value = (0.62, 0.7, 0.55, 1)
            nt.links.new(ti.outputs[0], dark.inputs[1]); nt.links.new(dark.outputs[0], bs.inputs['Base Color']); nt.links.new(ti.outputs['Alpha'], bs.inputs['Alpha']); bs.inputs['Roughness'].default_value = 0.9
            try: m.surface_render_method = 'DITHERED'
            except Exception: pass
            m.use_backface_culling = False; me.materials.append(m)
        me.polygons[0].material_index = 0; me.polygons[1].material_index = 1; protos[name] = me
    small = ['island_tree_01', 'island_tree_02', 'tree_small_02', 'island_tree_03']; n = 0
    for _ in range(26000):
        x, y = rng.uniform(-498, 498, 2); i, j = int(x + HALF), int(y + HALF)
        if rng.random() < F[j, i] * 1.5 and D[j, i] < 0.25 and HT(x, y) > -3.2:
            name = small[int(rng.integers(0, 3 if rng.random() < 0.85 else 4))]
            o = bpy.data.objects.new("Tree", protos[name]); col.objects.link(o)
            sc_ = (2.2 + rng.random() * 1.6) if name != 'island_tree_03' else (1.2 + rng.random())
            o.location = B(x, y, HT(x, y) - 0.25 * sc_); o.scale = (sc_, sc_, sc_ * (0.9 + rng.random() * 0.3)); o.rotation_euler.z = rng.random() * 6.28; n += 1
    for (x, y, s) in [(-192, 14, 0.75), (-232, -34, 0.6), (-168, 44, 0.65), (240, 180, 0.6)]:  # big shade trees (peepal/banyan stand-ins)
        o = bpy.data.objects.new("BigTree", protos['jacaranda_tree']); col.objects.link(o); o.location = B(x, y, HT(x, y) - 0.4); o.scale = (s, s, s); o.rotation_euler.z = rng.random() * 6.28
    print("TREES", n)

# ---------------------------------------------------------------- light + render
def lighting(mode='dusk'):
    for eng in ('BLENDER_EEVEE', 'BLENDER_EEVEE_NEXT'):
        try: sc.render.engine = eng; break
        except Exception: pass
    w = bpy.data.worlds.new('World'); w.use_nodes = True; nt = w.node_tree; bg = nt.nodes['Background']
    sun = bpy.data.objects.new('Sun', bpy.data.lights.new('Sun', 'SUN')); col.objects.link(sun)
    elev, azim, energy, colr, dens, fogc, skyc, skys = {
        'dusk': (13, -118, 3.4, (1.0, 0.72, 0.52), 0.0016, (0.62, 0.56, 0.52, 1), (0.42, 0.44, 0.52, 1), 0.7),
        'day': (48, -40, 4.5, (1.0, 0.95, 0.88), 0.0012, (0.8, 0.85, 0.9, 1), (0.45, 0.55, 0.7, 1), 1.0),
        'night': (35, 60, 0.10, (0.55, 0.65, 1.0), 0.004, (0.30, 0.38, 0.52, 1), (0.010, 0.014, 0.028, 1), 1.0)}[mode]
    sun.data.energy = energy; sun.data.color = colr; sun.data.angle = math.radians(2); sun.rotation_euler = (math.radians(90 - elev), 0, math.radians(azim))
    bg.inputs[0].default_value = skyc; bg.inputs[1].default_value = skys
    if mode != 'night':
        try:
            sky = nt.nodes.new('ShaderNodeTexSky'); sky.sun_elevation = math.radians(elev); sky.sun_rotation = math.radians(-azim + 180)
            nt.links.new(sky.outputs[0], bg.inputs[0]); bg.inputs[1].default_value = 0.16 if mode == 'dusk' else 0.4
        except Exception as e: print("sky fallback", e)
    sc.world = w
    if dens > 0 and not os.environ.get('KR_NOFOG'):
        bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, 45)); fog = bpy.context.active_object; fog.name = "FogVolume"; fog.scale = (1150, 1150, 130)
        fm = bpy.data.materials.new("M_Fog"); fm.use_nodes = True; fnt = fm.node_tree
        for n in list(fnt.nodes):
            if n.type != 'OUTPUT_MATERIAL': fnt.nodes.remove(n)
        vs = fnt.nodes.new('ShaderNodeVolumeScatter'); vs.inputs['Density'].default_value = dens; vs.inputs['Color'].default_value = fogc
        outn = next(n for n in fnt.nodes if n.type == 'OUTPUT_MATERIAL'); fnt.links.new(vs.outputs[0], outn.inputs['Volume']); fog.data.materials.append(fm)
    try:
        sc.eevee.volumetric_end = 900; sc.eevee.volumetric_samples = 64
    except Exception as e: print("vol settings", e)
    try: sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'AgX - Medium High Contrast'
    except Exception: pass
    sc.view_settings.exposure = {'dusk': -0.35, 'day': 0.0, 'night': 1.2}[mode]
    if mode == 'night':  # lanterns in the village
        for (dx, dy) in [(-3, -3), (-20, -14), (14, -8), (15, 12), (-18, 18), (8, 24)]:
            L = bpy.data.objects.new('Lantern', bpy.data.lights.new('Lantern', 'POINT')); col.objects.link(L)
            L.data.energy = 220; L.data.color = (1.0, 0.55, 0.2); L.data.shadow_soft_size = 0.15; L.location = B(-200 + dx, dy, HT(-200 + dx, dy) + 2.3)

def render_views():
    cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam')); col.objects.link(cam); sc.camera = cam; cam.data.clip_end = 3000
    sc.render.resolution_x = 1600; sc.render.resolution_y = 900
    def shot(name, ue_pos, ue_target, lens=28, eye=1.7):
        p = B(ue_pos[0], ue_pos[1], HT(ue_pos[0], ue_pos[1]) + eye if len(ue_pos) == 2 else ue_pos[2]); t = B(ue_target[0], ue_target[1], ue_target[2])
        cam.location = p; cam.rotation_euler = (t - p).to_track_quat('-Z', 'Y').to_euler(); cam.data.lens = lens
        sc.render.filepath = f"{OUT}/real_{os.environ.get('KR_LIGHT', 'dusk')}_{name}.png"; bpy.ops.render.render(write_still=True); print("SHOT", name, flush=True)
    shot('village_lane', (-204, -9), (-224, -24, 2.4), 20)
    if os.environ.get('KR_QUICK'):
        if os.environ.get('KR_QUICK') == '2': shot('village_well', (-186, -15), (-206, 6, 1.8), 20)
        return
    shot('village_well', (-186, -15), (-206, 6, 1.8), 20)
    shot('road_to_temple', (-150, -32), (300, -250, 26), 40)
    shot('temple', (268, -196), (300, -256, 34), 24)
    shot('ghat', (228, 178), (262, 226, -3), 24)
    shot('aerial', (-420, 330, 150), (0, -40, 0), 26)

build_terrain(); village(); temple()
if not os.environ.get('KR_NOPROPS'): props_and_rocks()
if not os.environ.get('KR_NOTREES'): trees()
lighting(os.environ.get('KR_LIGHT', 'dusk')); render_views()
if SAVE: bpy.ops.wm.save_as_mainfile(filepath=SAVE, compress=True)
print("SCENE DONE")
