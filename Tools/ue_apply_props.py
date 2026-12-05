# Editor ke andar (bridge se): Saved/props.json ka saaman rakhta hai; har model ko asli naap (height_cm) par scale karta hai; laalten ke saath peeli roshni.
import json, os
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); ar = unreal.AssetRegistryHelpers.get_asset_registry()
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith("KRP_"): eas.destroy_actor(a)
mesh_of = {}
def mesh(root):
    if root not in mesh_of:
        m = [a.get_asset() for a in ar.get_assets_by_path(root, recursive=True) if str(a.asset_class_path.asset_name) == "StaticMesh"]; mesh_of[root] = m[0] if m else None
    return mesh_of[root]
n = 0; sizes = {}
for it in json.load(open(os.path.join(unreal.Paths.project_saved_dir(), "props.json"))):
    m = mesh(it["mesh"]) if not it["mesh"].startswith("/Game/OldWest/") else unreal.load_asset(it["mesh"])
    if not m: print("MISSING", it["mesh"]); continue
    if it["kind"] == "bike":                                                                     # sidecar bike: chalne layak (E se baitho)
        a = eas.spawn_actor_from_class(unreal.SBRideable, unreal.Vector(it["x"], it["y"], it["z"]), unreal.Rotator(roll=0, pitch=0, yaw=it["yaw"])); a.body.set_static_mesh(m)
        for k, v in (("max_speed", 1700.0), ("reverse_speed", 350.0), ("acceleration", 750.0), ("turn_rate", 75.0), ("forward_yaw_offset", float(os.environ.get("KR_BIKE_FWD", "90"))), ("half_length", 120.0), ("show_rider", False)):
            a.set_editor_property(k, v)
    else:
        a = eas.spawn_actor_from_object(m, unreal.Vector(it["x"], it["y"], it["z"]), unreal.Rotator(roll=0, pitch=0, yaw=it["yaw"]))
    a.set_actor_label("KRP_" + it["label"]); a.set_folder_path("Props")
    if it["kind"] == "bike":                                                                     # pawn ke bounds mein camera bhi aata hai -> sirf mesh se naapo
        lo, hi = a.body.get_local_bounds(); s = it["height_cm"] / max(hi.z - lo.z, 0.01); a.set_actor_scale3d(unreal.Vector(s, s, s))
        a.set_actor_location(unreal.Vector(it["x"], it["y"], it["z"] - lo.z * s), False, False); o, e = unreal.Vector((lo.x + hi.x) / 2 * s, 0, 0), unreal.Vector((hi.x - lo.x) / 2 * s, (hi.y - lo.y) / 2 * s, (hi.z - lo.z) / 2 * s)
    else:
        o, e = a.get_actor_bounds(False); s = it["height_cm"] / max(2 * e.z, 0.01) if it["height_cm"] else 1.0; a.set_actor_scale3d(unreal.Vector(s, s, s))
        o, e = a.get_actor_bounds(False); a.add_actor_world_offset(unreal.Vector(it["x"] - o.x, it["y"] - o.y, it["z"] - (o.z - e.z)), False, False)
    sizes[it["kind"]] = [round(e.x * 2), round(e.y * 2), round(e.z * 2)]; n += 1
    if it.get("light"):
        l = eas.spawn_actor_from_class(unreal.PointLight, unreal.Vector(it["x"], it["y"], it["z"] + (it["height_cm"] or 60) * 0.6)); l.set_actor_label("KRP_Light_" + it["label"]); l.set_folder_path("Props")
        c = l.point_light_component; c.set_mobility(unreal.ComponentMobility.MOVABLE); c.set_intensity(40.0); c.set_light_color(unreal.LinearColor(*it["light"])); c.set_attenuation_radius(1100.0); c.set_cast_shadows(False)
        try: c.set_editor_property("intensity_units", unreal.LightUnits.UNITLESS)
        except Exception: pass
print("props", n, sizes, unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())
