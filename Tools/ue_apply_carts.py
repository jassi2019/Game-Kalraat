# Editor ke andar (bridge se): bail-gaadi import (Saved/CartKit/*.fbx) + Saved/carts.json ke hisaab se raston par rakhna, aage do bhains jote hue.
import json, os, math
at = unreal.AssetToolsHelpers.get_asset_tools(); eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); ar = unreal.AssetRegistryHelpers.get_asset_registry(); eal = unreal.EditorAssetLibrary
R = "/Game/Environment/MudVillage"; tasks = []
for n in ("SM_Mud_BailGaadi", "SM_Mud_BailGaadi_Chhat", "SM_Mud_BailGaadi_Body", "SM_Mud_BailGaadi_Chhat_Body", "SM_Mud_BailGaadi_Wheel"):
    t = unreal.AssetImportTask(); t.set_editor_property("filename", f"C:/Unreal/Kaalraat/Saved/CartKit/{n}.fbx"); t.set_editor_property("destination_path", R + "/Meshes/" + n)
    t.set_editor_property("automated", True); t.set_editor_property("replace_existing", True); t.set_editor_property("save", True); tasks.append(t)
at.import_asset_tasks(tasks)
MI = {str(a.asset_name)[7:]: a.get_asset() for a in ar.get_assets_by_path(R + "/Materials", recursive=True) if str(a.asset_name).startswith("MI_Mud_")}
MESH = {}
for n in ("SM_Mud_BailGaadi", "SM_Mud_BailGaadi_Chhat", "SM_Mud_BailGaadi_Body", "SM_Mud_BailGaadi_Chhat_Body", "SM_Mud_BailGaadi_Wheel"):
    m = [a.get_asset() for a in ar.get_assets_by_path(R + "/Meshes/" + n, recursive=True) if str(a.asset_class_path.asset_name) == "StaticMesh"][0]
    for i, s in enumerate(m.static_materials):
        k = next((k for k in sorted(MI, key=len, reverse=True) if str(s.material_slot_name).startswith(k)), None)
        if k: m.set_material(i, MI[k])
    eal.save_loaded_asset(m); MESH[n] = m
BYAW = float(os.environ.get("KR_BUF_YAW", "0"))
buf = [a.get_asset() for a in ar.get_assets_by_path("/Game/Fab/Buffalo_A1", recursive=True) if str(a.asset_class_path.asset_name) == "SkeletalMesh"]
anim = [a.get_asset() for a in ar.get_assets_by_path("/Game/Fab/Buffalo_A1", recursive=True) if str(a.asset_class_path.asset_name) == "AnimSequence"]
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith("KRC_"): eas.destroy_actor(a)
n = 0
for c in json.load(open(os.path.join(unreal.Paths.project_saved_dir(), "carts.json"))):
    m = MESH["SM_Mud_BailGaadi_Chhat_Body" if c["roof"] else "SM_Mud_BailGaadi_Body"]        # pahiye alag (ghoomte hain)
    a = eas.spawn_actor_from_class(unreal.SBRideable, unreal.Vector(c["x"], c["y"], c["z"]), unreal.Rotator(roll=0, pitch=0, yaw=c["dir"] - 90)); a.set_actor_label("KRC_" + c["label"]); a.set_folder_path("Carts")
    a.body.set_static_mesh(m)                                                                    # chalne layak gaadi (E se baitho)
    for k, v in (("max_speed", 480.0), ("reverse_speed", 160.0), ("acceleration", 260.0), ("turn_rate", 38.0), ("forward_yaw_offset", 90.0), ("half_length", 160.0), ("seat_offset", unreal.Vector(0, 70, 112)), ("display_name", "BULLOCK CART"), ("seat_yaw", 90.0), ("show_rider", True),
                 ("wheel_meshes", [MESH["SM_Mud_BailGaadi_Wheel"]] * 2), ("wheel_offsets", [unreal.Vector(-95, 0, 78), unreal.Vector(95, 0, 78)]), ("wheel_radius", 78.0),
                 ("engine_sound", unreal.load_asset("/Game/Environment/Audio/A_Cart_Loop")), ("idle_pitch", 0.7), ("max_pitch", 1.25), ("sound_when_idle", False)):
        a.set_editor_property(k, v)
    lo, hi = a.body.get_local_bounds(); a.set_actor_location(unreal.Vector(c["x"], c["y"], c["z"] - lo.z - 5), False, False)        # sirf gaadi ke mesh se zameen par (camera ko ginti mein mat lo)
    fx, fy = math.cos(math.radians(c["dir"])), math.sin(math.radians(c["dir"])); sx, sy = -fy, fx
    if buf:
        for k, side in enumerate((-1, 1)):
            px, py = c["x"] + fx * 430 + sx * side * 62, c["y"] + fy * 430 + sy * side * 62
            b = eas.spawn_actor_from_object(buf[0], unreal.Vector(px, py, c["z"]), unreal.Rotator(roll=0, pitch=0, yaw=c["dir"] - 90 + BYAW))      # bhains ka shareer mesh ke Y aksh par lamba hai; b.set_actor_label(f"KRC_{c['label']}_Bhains{k + 1}"); b.set_folder_path("Carts")
            b.set_actor_scale3d(unreal.Vector(0.8, 0.8, 0.8)); o, e = b.get_actor_bounds(False); b.add_actor_world_offset(unreal.Vector(0, 0, c["z"] - (o.z - e.z)), False, False)
            if k == 0: yaw_fix = (e.x, e.y)
            b.attach_to_actor(a, "", unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, False)   # bhains gaadi ke saath chalein
            b.skeletal_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            if anim:
                sc = b.skeletal_mesh_component; sc.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
                d = unreal.SingleAnimationPlayData(); d.set_editor_property("anim_to_play", anim[0]); d.set_editor_property("saved_looping", True); d.set_editor_property("saved_playing", True); sc.set_editor_property("animation_data", d)
    n += 1
print("carts", n, "buffalo extent", yaw_fix if buf else None, unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())
