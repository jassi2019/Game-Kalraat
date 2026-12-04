# Editor ke andar (bridge se): Saved/village.json ke hisaab se gaon, naav, bail-gaadi aur murti rakhta hai.
import json, os
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not any(a.get_actor_label() == "Landscape_Slice1km" for a in eas.get_all_level_actors()): print("load", les.load_level("/Game/Maps/Slice_1km/L_Slice_1km"))
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith("KRV_"): eas.destroy_actor(a)
D = json.load(open(os.path.join(unreal.Paths.project_saved_dir(), "village.json")))
ar = unreal.AssetRegistryHelpers.get_asset_registry()
def find(root, cls, name=None):
    return [a.get_asset() for a in ar.get_assets_by_path(root, recursive=True) if str(a.asset_class_path.asset_name) == cls and (name is None or str(a.asset_name) == name)]
def place(obj, x, y, z, yaw, scale, label, folder, ground=False):
    a = eas.spawn_actor_from_object(obj, unreal.Vector(x, y, z), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
    a.set_actor_scale3d(unreal.Vector(scale, scale, scale)); a.set_actor_label("KRV_" + label); a.set_folder_path(folder)
    if ground:   # model ka sabse nichla hissa zameen par
        o, e = a.get_actor_bounds(False); a.add_actor_world_offset(unreal.Vector(x - o.x, y - o.y, z - (o.z - e.z)), False, False)
    return a
n = 0
for it in D["village"]:
    obj = unreal.load_asset(it["asset"])
    if not obj: print("MISSING", it["asset"]); continue
    place(obj, it["x"], it["y"], it["z"], it["yaw"], it["scale"], it["label"], "Village"); n += 1
print("village actors", n)
c = D["cart"]
for i, obj in enumerate(find("/Game/Fab/Farmer_Riding_Bullock_Cart", "SkeletalMesh") + find("/Game/Fab/Farmer_Riding_Bullock_Cart", "StaticMesh")):
    a = place(obj, c["x"], c["y"], c["z"], c["yaw"], 1.0, "Cart_%d" % i, "Village")
    o, e = a.get_actor_bounds(False); print("  cart part", obj.get_name(), [round(v) for v in (e.x * 2, e.y * 2, e.z * 2)], "bottom", round(o.z - e.z - c["z"]))
m = D["mandir"]; sh = find("/Game/Fab", "StaticMesh", "bholenath")
if sh:
    a = place(sh[0], m["x"], m["y"], m["z"] - 15, 200, 0.035, "ShivMurti", "Mandir", True); o, e = a.get_actor_bounds(False); print("shiv size", [round(v) for v in (e.x * 2, e.y * 2, e.z * 2)])
b = D["boat"]; bt = find("/Game/Fab/Boat", "StaticMesh", "boat")
if bt:
    a = place(bt[0], b["x"], b["y"], -400 - 35, b["yaw"], 0.4, "Naav", "Ghat", True); o, e = a.get_actor_bounds(False); print("boat size", [round(v) for v in (e.x * 2, e.y * 2, e.z * 2)])
print(les.save_current_level())
