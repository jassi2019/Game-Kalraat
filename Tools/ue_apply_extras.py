# Editor ke andar (bridge se): janwar, jharna, kund ka paani.
import json, os
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
mel = unreal.MaterialEditingLibrary; at = unreal.AssetToolsHelpers.get_asset_tools()
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith(("KRA_", "KRV_Cart")): eas.destroy_actor(a)
SD = unreal.Paths.project_saved_dir()
# ---- janwar ----
ar = unreal.AssetRegistryHelpers.get_asset_registry(); anims = {}
SKM = {str(a.asset_name): str(a.package_name) for a in ar.get_assets_by_path("/Game/Fab", recursive=True) if str(a.asset_class_path.asset_name) == "SkeletalMesh"}
for root in ("/Game/AnimalVarietyPack", "/Game/AfricanAnimalsPack", "/Game/Fab"):
    for a in ar.get_assets_by_path(root, recursive=True):
        if str(a.asset_class_path.asset_name) == "AnimSequence": anims[str(a.asset_name)] = str(a.package_name)
n = 0; sizes = {}
for it in json.load(open(os.path.join(SD, "animals.json"))):
    mesh = unreal.load_asset(it["mesh"] if it["mesh"].startswith("/") else SKM.get(it["mesh"], "")); anim = unreal.load_asset(anims.get(it["anim"], "")) if it["anim"] in anims else None
    if not mesh: print("MISSING", it["mesh"]); continue
    a = eas.spawn_actor_from_object(mesh, unreal.Vector(it["x"], it["y"], it["z"]), unreal.Rotator(roll=0, pitch=0, yaw=it["yaw"]))
    a.set_actor_label("KRA_" + it["label"]); a.set_folder_path("Animals"); a.set_actor_scale3d(unreal.Vector(it["scale"], it["scale"], it["scale"]))
    c = a.skeletal_mesh_component
    c.set_editor_property("visibility_based_anim_tick_option", unreal.VisibilityBasedAnimTickOption.ONLY_TICK_POSE_WHEN_RENDERED); c.set_editor_property("enable_update_rate_optimizations", True); c.set_cast_shadow(False)      # lag fix
    if anim:
        c.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
        d = unreal.SingleAnimationPlayData(); d.set_editor_property("anim_to_play", anim); d.set_editor_property("saved_looping", True); d.set_editor_property("saved_playing", True)
        c.set_editor_property("animation_data", d)
    if not it["mesh"].startswith("/"):                 # Fab ke model: size pata nahi, zameen par bithao aur naap dikhao
        o, e = a.get_actor_bounds(False); a.add_actor_world_offset(unreal.Vector(0, 0, it["z"] - (o.z - e.z)), False, False); sizes[it["label"].rsplit("_", 1)[0]] = [round(e.x * 2), round(e.y * 2), round(e.z * 2)]
    n += 1
print("animals", n, sizes)
print(unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())
