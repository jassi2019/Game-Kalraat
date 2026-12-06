"""Fab Old_Bicycle (UE se export kiya FBX) ke dono pahiye alag karta hai, taaki Unreal mein ghoom sakein.
Run: blender -b --python split_cycle_wheels.py -- <cycle_src.fbx> <out_folder>
Output: SM_Cycle_Body.fbx, SM_Cycle_Wheel_1/2.fbx (origin pahiye ke beech, aksh X), cycle.json (jagah Unreal units mein)
Blender mein model metre mein aata hai (lambai ~1.35).
"""
import bpy, sys, os, json, mathutils
a = sys.argv[sys.argv.index("--") + 1:]; SRC, OUT = a[0], a[1]; os.makedirs(OUT, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=SRC)
for x in list(bpy.context.scene.objects):
    if x.name.startswith(("UCX_", "UBX_", "USP_", "UCP_")): bpy.data.objects.remove(x, do_unlink=True)
o = max([x for x in bpy.context.scene.objects if x.type == 'MESH'], key=lambda x: len(x.data.vertices))
bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.separate(type='LOOSE'); bpy.ops.object.mode_set(mode='OBJECT')
parts = [x for x in bpy.context.scene.objects if x.type == 'MESH']


def box(p):
    ws = [v.co for v in p.data.vertices]
    mn = mathutils.Vector((min(v.x for v in ws), min(v.y for v in ws), min(v.z for v in ws)))
    mx = mathutils.Vector((max(v.x for v in ws), max(v.y for v in ws), max(v.z for v in ws)))
    return (mn + mx) / 2, mx - mn


# tyre: X mein patla, Y/Z mein gol (~0.5 m)
tyres = []
for p in parts:
    c, d = box(p)
    if d.x < 0.08 and d.y > 0.4 and d.z > 0.4 and abs(d.y - d.z) < 0.04:
        if not any((c - t[0]).length < 0.05 for t in tyres): tyres.append((c, max(d.y, d.z) / 2))
print("TYRES", [([round(v, 3) for v in c], round(r, 3)) for c, r in tyres])
groups = {i: [] for i in range(len(tyres))}; body = []
for p in parts:
    c, d = box(p); hit = None
    for i, (tc, tr) in enumerate(tyres):
        # pahiye ka hissa: beech ke paas, pahiye se bada nahi, patla (spokes, hub, rim)
        if (c - tc).length < tr * 0.35 and max(d.y, d.z) <= tr * 2 + 0.02 and d.x < 0.12: hit = i; break
    (groups[hit] if hit is not None else body).append(p)


def join(objs, name):
    bpy.ops.object.select_all(action='DESELECT')
    for x in objs: x.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]; bpy.ops.object.join(); j = bpy.context.active_object; j.name = name; return j


def export(obj, name):
    bpy.ops.object.select_all(action='DESELECT'); obj.select_set(True); bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + ".fbx"), use_selection=True, mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z',
                             add_leaf_bones=False, bake_space_transform=True, global_scale=1.0)


info = {"wheels": []}
for i, objs in groups.items():
    if not objs: continue
    w = join(objs, f"Wheel{i}"); c = tyres[i][0]
    n = len(info["wheels"]) + 1
    info["wheels"].append({"ue_offset": [round(c.x * 100, 2), round(-c.y * 100, 2), round(c.z * 100, 2)], "radius_cm": round(tyres[i][1] * 100, 2), "parts": len(objs), "mesh": f"SM_Cycle_Wheel_{n}"})
    bpy.ops.object.select_all(action='DESELECT'); w.select_set(True); bpy.context.view_layer.objects.active = w
    bpy.context.scene.cursor.location = c; bpy.ops.object.origin_set(type='ORIGIN_CURSOR'); w.location = (0, 0, 0)
    export(w, f"SM_Cycle_Wheel_{n}")
b = join(body, "SM_Cycle_Body"); export(b, "SM_Cycle_Body")
json.dump(info, open(os.path.join(OUT, "cycle.json"), "w"), indent=1); print("CYCLE", info)
