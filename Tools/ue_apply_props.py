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
# bike: pahiye alag kiye hue model (Assets/Map/Island_5km/Scripts/split_bike_wheels.py), asli Fab material ke saath
at = unreal.AssetToolsHelpers.get_asset_tools(); BK = "C:/Unreal/Kaalraat/Saved/BikeKit"; WJ = json.load(open(BK + "/wheels.json"))
tasks = []
for nm in ["SM_Bike_Body"] + [w["mesh"] for w in WJ["wheels"]]:
    t = unreal.AssetImportTask(); t.set_editor_property("filename", f"{BK}/{nm}.fbx"); t.set_editor_property("destination_path", "/Game/Environment/Vehicles/" + nm)
    t.set_editor_property("automated", True); t.set_editor_property("replace_existing", True); t.set_editor_property("save", True); tasks.append(t)
at.import_asset_tasks(tasks)
orig = unreal.load_asset("/Game/Fab/Game_Ready_Sidecar_Motorbike/game_ready_sidecar_motorbike/StaticMeshes/game_ready_sidecar_motorbike"); omat = orig.get_material(0)
BIKE = {}
for nm in ["SM_Bike_Body"] + [w["mesh"] for w in WJ["wheels"]]:
    m = [x.get_asset() for x in ar.get_assets_by_path("/Game/Environment/Vehicles/" + nm, recursive=True) if str(x.asset_class_path.asset_name) == "StaticMesh"][0]
    for i in range(len(m.static_materials)): m.set_material(i, omat)
    unreal.EditorAssetLibrary.save_loaded_asset(m); BIKE[nm] = m
# cycle: pahiye alag (Assets/Map/Island_5km/Scripts/split_cycle_wheels.py), asli Fab material
CK = "C:/Unreal/Kaalraat/Saved/CycleKit"; CJ = json.load(open(CK + "/cycle.json"))
tasks = []
for nm in ["SM_Cycle_Body"] + [w["mesh"] for w in CJ["wheels"]]:
    t = unreal.AssetImportTask(); t.set_editor_property("filename", f"{CK}/{nm}.fbx"); t.set_editor_property("destination_path", "/Game/Environment/Vehicles/" + nm)
    t.set_editor_property("automated", True); t.set_editor_property("replace_existing", True); t.set_editor_property("save", True); tasks.append(t)
at.import_asset_tasks(tasks)
cmat = unreal.load_asset("/Game/Fab/Old_Bicycle/old_bicycle/StaticMeshes/old_bicycle").get_material(0)
CYC = {}
for nm in ["SM_Cycle_Body"] + [w["mesh"] for w in CJ["wheels"]]:
    m = [x.get_asset() for x in ar.get_assets_by_path("/Game/Environment/Vehicles/" + nm, recursive=True) if str(x.asset_class_path.asset_name) == "StaticMesh"][0]
    for i in range(len(m.static_materials)): m.set_material(i, cmat)
    unreal.EditorAssetLibrary.save_loaded_asset(m); CYC[nm] = m
CYCLE_LOW_Z = -39.6        # pahiye ka sabse neeche ka bindu (model units, cm)
n = 0; sizes = {}
for it in json.load(open(os.path.join(unreal.Paths.project_saved_dir(), "props.json"))):
    m = mesh(it["mesh"]) if not it["mesh"].startswith("/Game/OldWest/") else unreal.load_asset(it["mesh"])
    if not m: print("MISSING", it["mesh"]); continue
    if it["kind"] == "bike":                                                                     # sidecar bike: chalne layak (E se baitho)
        a = eas.spawn_actor_from_class(unreal.SBRideable, unreal.Vector(it["x"], it["y"], it["z"]), unreal.Rotator(roll=0, pitch=0, yaw=it["yaw"])); a.body.set_static_mesh(BIKE["SM_Bike_Body"]); m = BIKE["SM_Bike_Body"]
        for k, v in (("max_speed", 1700.0), ("reverse_speed", 350.0), ("acceleration", 750.0), ("turn_rate", 75.0), ("forward_yaw_offset", float(os.environ.get("KR_BIKE_FWD", "90"))), ("half_length", 120.0), ("show_rider", True), ("seat_offset", unreal.Vector(4250, 300, 9250)), ("display_name", "SIDECAR BIKE"), ("seat_yaw", 90.0),
                     ("wheel_meshes", [BIKE[w["mesh"]] for w in WJ["wheels"]]), ("wheel_offsets", [unreal.Vector(*w["ue_offset"]) for w in WJ["wheels"]]), ("wheel_radius", 33.0),
                     ("engine_sound", unreal.load_asset("/Game/Environment/Audio/A_Bike_Engine")), ("idle_pitch", 0.8), ("max_pitch", 2.1), ("sound_when_idle", True)):
            a.set_editor_property(k, v)
    elif it["kind"] == "bicycle":                                                                # cycle: pedal se chalti hai (petrol/awaaz nahi)
        a = eas.spawn_actor_from_class(unreal.SBRideable, unreal.Vector(it["x"], it["y"], it["z"]), unreal.Rotator(roll=0, pitch=0, yaw=it["yaw"])); a.body.set_static_mesh(CYC["SM_Cycle_Body"])
        for k, v in (("max_speed", 900.0), ("reverse_speed", 150.0), ("acceleration", 380.0), ("turn_rate", 90.0), ("forward_yaw_offset", -90.0), ("half_length", 48.0),
                     ("show_rider", True), ("seat_offset", unreal.Vector(0, 28, 41)), ("seat_yaw", -90.0), ("display_name", "BICYCLE"), ("pedal", True),
                     ("rider_thigh", 55.0), ("rider_calf", -60.0), ("rider_upper_arm", 55.0), ("rider_lower_arm", 15.0), ("wheel_spin_sign", -1.0),
                     ("wheel_meshes", [CYC[w["mesh"]] for w in CJ["wheels"]]), ("wheel_offsets", [unreal.Vector(*w["ue_offset"]) for w in CJ["wheels"]]), ("wheel_radius", 31.5),
                     ("engine_sound", None), ("sound_when_idle", False)):
            a.set_editor_property(k, v)
    else:
        a = eas.spawn_actor_from_object(m, unreal.Vector(it["x"], it["y"], it["z"]), unreal.Rotator(roll=0, pitch=0, yaw=it["yaw"]))
    a.set_actor_label("KRP_" + it["label"]); a.set_folder_path("Props")
    if it["kind"] == "bicycle":                                                                  # poori cycle 100 cm oonchi (pahiyon samet)
        s = it["height_cm"] / 84.0; a.set_actor_scale3d(unreal.Vector(s, s, s))
        a.set_actor_location(unreal.Vector(it["x"], it["y"], it["z"] - CYCLE_LOW_Z * s), False, False); e = unreal.Vector(20 * s, 67 * s, 42 * s)
    elif it["kind"] == "bike":                                                                     # pawn ke bounds mein camera bhi aata hai -> sirf mesh se naapo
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
