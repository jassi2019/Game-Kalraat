# Editor ke andar (bridge se): janwar, jharna, kund ka paani.
import json, os
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
mel = unreal.MaterialEditingLibrary; at = unreal.AssetToolsHelpers.get_asset_tools()
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith(("KRA_", "KRW_", "KRV_Cart")): eas.destroy_actor(a)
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
    if anim:
        c.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
        d = unreal.SingleAnimationPlayData(); d.set_editor_property("anim_to_play", anim); d.set_editor_property("saved_looping", True); d.set_editor_property("saved_playing", True)
        c.set_editor_property("animation_data", d)
    if not it["mesh"].startswith("/"):                 # Fab ke model: size pata nahi, zameen par bithao aur naap dikhao
        o, e = a.get_actor_bounds(False); a.add_actor_world_offset(unreal.Vector(0, 0, it["z"] - (o.z - e.z)), False, False); sizes[it["label"].rsplit("_", 1)[0]] = [round(e.x * 2), round(e.y * 2), round(e.z * 2)]
    n += 1
print("animals", n, sizes)
# ---- kund + jharna ----
L = json.load(open("C:/Unreal/Kaalraat/Assets/Map/Island_1km/Slice_1km_Layout.json"))
jx, jy = L["poi_cm"]["Jharna"]; pool = L["pool_level_cm"]; top = L["waterfall_top_cm"]
plane = unreal.load_asset("/Engine/BasicShapes/Plane"); water = unreal.load_asset("/Game/Environment/Slice1km/Materials/M_Slice_Water")
p = eas.spawn_actor_from_object(plane, unreal.Vector(jx, jy, pool)); p.set_actor_label("KRW_Kund"); p.set_folder_path("Water")
p.set_actor_scale3d(unreal.Vector(80, 80, 1)); p.static_mesh_component.set_material(0, water); p.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
P = "/Game/Environment/Slice1km/Materials"
m = unreal.load_asset(P + "/M_KR_Waterfall") or at.create_asset("M_KR_Waterfall", P, unreal.Material, unreal.MaterialFactoryNew())
mel.delete_all_material_expressions(m); m.set_editor_property("two_sided", True)
pan = mel.create_material_expression(m, unreal.MaterialExpressionPanner, -900, 0); pan.set_editor_property("speed_x", -0.55); pan.set_editor_property("speed_y", 0.0)
tc = mel.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -1100, 0); tc.set_editor_property("u_tiling", 5.0); tc.set_editor_property("v_tiling", 1.5)
mel.connect_material_expressions(tc, "", pan, "Coordinate")
nt = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -650, 100); nt.set_editor_property("texture", unreal.load_asset("/Game/Environment/Slice1km/Textures/river_small_rocks_nor_gl_1k")); nt.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
dt = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -650, -200); dt.set_editor_property("texture", unreal.load_asset("/Game/Environment/Slice1km/Textures/river_small_rocks_diff_1k"))
mel.connect_material_expressions(pan, "", nt, "UVs"); mel.connect_material_expressions(pan, "", dt, "UVs")
ds = mel.create_material_expression(m, unreal.MaterialExpressionDesaturation, -400, -200); mel.connect_material_expressions(dt, "RGB", ds, "")
one = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -650, -320); one.set_editor_property("r", 1.0); mel.connect_material_expressions(one, "", ds, "Fraction")
col = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, -350); col.set_editor_property("constant", unreal.LinearColor(0.55, 0.68, 0.72, 1))
add = mel.create_material_expression(m, unreal.MaterialExpressionAdd, -200, -250); mel.connect_material_expressions(ds, "", add, "A"); mel.connect_material_expressions(col, "", add, "B")
em = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -200, -50); em.set_editor_property("const_b", 0.25); mel.connect_material_expressions(add, "", em, "A")
r = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -200, 200); r.set_editor_property("r", 0.25)
mel.connect_material_property(add, "", unreal.MaterialProperty.MP_BASE_COLOR); mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
mel.connect_material_property(nt, "RGB", unreal.MaterialProperty.MP_NORMAL); mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
mel.recompile_material(m); unreal.EditorAssetLibrary.save_loaded_asset(m)
hgt = top - pool + 300
w = eas.spawn_actor_from_object(plane, unreal.Vector(jx, jy - 3300, (top + pool) / 2), unreal.Rotator(roll=0, pitch=78, yaw=90)); w.set_actor_label("KRW_Jharna"); w.set_folder_path("Water")
w.set_actor_scale3d(unreal.Vector(hgt / 100.0, 11, 1)); w.static_mesh_component.set_material(0, m); w.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
o, e = w.get_actor_bounds(False); print("jharna bounds", [round(v) for v in (o.x, o.y, o.z)], [round(v) for v in (e.x, e.y, e.z)], "top", top, "pool", pool)
print(unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())
