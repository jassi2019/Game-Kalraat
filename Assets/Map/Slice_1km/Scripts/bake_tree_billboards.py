"""Bake Poly Haven high-poly trees (1-4M tris) into cross-plane billboard textures for mobile.
blender -b --python bake_tree_billboards.py -- <PolyHaven/Models dir> <out dir>
Writes T_<tree>_A.png / _B.png (RGBA, two views 90 deg apart) + billboards.json (real size in metres)."""
import bpy, math, sys, json, mathutils
R, O = sys.argv[sys.argv.index('--') + 1:][:2]
TREES = ['island_tree_01', 'island_tree_02', 'island_tree_03', 'tree_small_02', 'jacaranda_tree']
sc = bpy.context.scene
for eng in ('BLENDER_EEVEE', 'BLENDER_EEVEE_NEXT'):
    try: sc.render.engine = eng; break
    except Exception: pass
sc.render.film_transparent = True; sc.render.image_settings.color_mode = 'RGBA'
sc.render.resolution_x = sc.render.resolution_y = 1024
w = bpy.data.worlds.new('w'); w.use_nodes = True; bg = w.node_tree.nodes['Background']
bg.inputs[0].default_value = (1, 1, 1, 1); bg.inputs[1].default_value = 0.9; sc.world = w
info = {}
for name in TREES:
    for o in list(bpy.data.objects): bpy.data.objects.remove(o, do_unlink=True)
    bpy.ops.import_scene.gltf(filepath=f"{R}/{name}/{name}.gltf")
    ms = [o for o in bpy.data.objects if o.type == 'MESH']
    pts = [o.matrix_world @ mathutils.Vector(c) for o in ms for c in o.bound_box]
    lo = mathutils.Vector([min(p[i] for p in pts) for i in range(3)]); hi = mathutils.Vector([max(p[i] for p in pts) for i in range(3)])
    cx, cy = (lo.x + hi.x) / 2, (lo.y + hi.y) / 2; H = hi.z - lo.z; Wd = max(hi.x - lo.x, hi.y - lo.y); S = max(H, Wd) * 1.02
    sun = bpy.data.objects.new('s', bpy.data.lights.new('s', 'SUN')); sun.data.energy = 2.5; sun.rotation_euler = (math.radians(35), 0, math.radians(20)); sc.collection.objects.link(sun)
    cam = bpy.data.objects.new('C', bpy.data.cameras.new('C')); sc.collection.objects.link(cam); sc.camera = cam
    cam.data.type = 'ORTHO'; cam.data.ortho_scale = S; cam.data.clip_end = 500
    for tag, ang in (('A', 0), ('B', 90)):
        a = math.radians(ang); d = 100
        cam.location = (cx + d * math.sin(a), cy - d * math.cos(a), lo.z + S / 2); cam.rotation_euler = (math.radians(90), 0, a)
        sc.render.filepath = f"{O}/T_{name}_{tag}.png"; bpy.ops.render.render(write_still=True)
    info[name] = {'card_size_m': round(S, 3), 'height_m': round(H, 3), 'width_m': round(Wd, 3)}
    print("BAKED", name, info[name], flush=True)
json.dump(info, open(f"{O}/billboards.json", 'w'), indent=1)
