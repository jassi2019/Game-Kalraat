"""Fab sidecar bike (UE se export kiya FBX) ke teen pahiye alag karta hai, taaki Unreal mein ghoom sakein.
Run: blender -b --python split_bike_wheels.py -- <bike_src.fbx> <out_folder>
Output: SM_Bike_Body.fbx (bina pahiyon ka), SM_Bike_Wheel_N.fbx (har pahiya, beech mein origin, aksh X), wheels.json (pahiyon ki jagah, Unreal units)
"""
import bpy, sys, os, json, mathutils
a = sys.argv[sys.argv.index("--") + 1:]; SRC, OUT = a[0], a[1]; os.makedirs(OUT, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=SRC)
for x in list(bpy.context.scene.objects):                                 # UE ke collision dabbe (UCX_) dikhne wale model mein na aayein
    if x.name.startswith(("UCX_", "UBX_", "USP_", "UCP_")): bpy.data.objects.remove(x, do_unlink=True)
o = max([x for x in bpy.context.scene.objects if x.type == 'MESH'], key=lambda x: len(x.data.vertices))
bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.separate(type='LOOSE'); bpy.ops.object.mode_set(mode='OBJECT')
parts = [x for x in bpy.context.scene.objects if x.type == 'MESH']
def box(p):
    ws = [v.co for v in p.data.vertices]; mn = mathutils.Vector((min(v.x for v in ws), min(v.y for v in ws), min(v.z for v in ws))); mx = mathutils.Vector((max(v.x for v in ws), max(v.y for v in ws), max(v.z for v in ws))); return (mn + mx) / 2, mx - mn
# tyre: patla X mein, Y/Z mein gol aur bada, zameen ke paas
tyres = []
for p in parts:
    c, d = box(p)
    if d.x < 14 and d.y > 40 and d.z > 40 and abs(d.y - d.z) < 6 and c.z < 35: tyres.append((c, max(d.y, d.z) / 2))
print("TYRES", [([round(v, 1) for v in c], round(r, 1)) for c, r in tyres])
groups = {i: [] for i in range(len(tyres))}; body = []
for p in parts:
    c, d = box(p); hit = None
    for i, (tc, tr) in enumerate(tyres):
        if (c - tc).length < tr * 0.55 and max(d.y, d.z) <= tr * 2 + 2 and d.x < 22: hit = i; break
    if hit is None and len(p.data.vertices) <= 40 and d.x > 120 and d.y > 150: bpy.data.objects.remove(p, do_unlink=True); continue      # bacha hua collision dabba
    (groups[hit] if hit is not None else body).append(p)
def join(objs, name):
    bpy.ops.object.select_all(action='DESELECT')
    for x in objs: x.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]; bpy.ops.object.join(); j = bpy.context.active_object; j.name = name; return j
def export(obj, name):
    bpy.ops.object.select_all(action='DESELECT'); obj.select_set(True); bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + ".fbx"), use_selection=True, mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z', add_leaf_bones=False, bake_space_transform=True, global_scale=1.0)
info = {"wheels": []}
first = None
for i, objs in groups.items():
    if not objs: continue
    w = join(objs, f"Wheel{i}"); c = tyres[i][0]
    info["wheels"].append({"ue_offset": [round(c.x * 100, 1), round(-c.y * 100, 1), round(c.z * 100, 1)], "radius_units": round(tyres[i][1] * 100, 1), "parts": len(objs)})
    bpy.ops.object.select_all(action='DESELECT'); w.select_set(True); bpy.context.view_layer.objects.active = w      # har pahiya alag (naap thoda alag hai)
    bpy.context.scene.cursor.location = c; bpy.ops.object.origin_set(type='ORIGIN_CURSOR'); w.location = (0, 0, 0)
    export(w, f"SM_Bike_Wheel_{len(info['wheels'])}"); info["wheels"][-1]["mesh"] = f"SM_Bike_Wheel_{len(info['wheels'])}"
b = join(body, "SM_Bike_Body"); export(b, "SM_Bike_Body")
json.dump(info, open(os.path.join(OUT, "wheels.json"), "w"), indent=1); print("WHEELS", info)
