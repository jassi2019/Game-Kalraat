# Editor ke andar (bridge se): nadi ka paani aur jharna import karke rakhta hai.
mel = unreal.MaterialEditingLibrary; at = unreal.AssetToolsHelpers.get_asset_tools()
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); ar = unreal.AssetRegistryHelpers.get_asset_registry()
import json
WJ = json.load(open("C:/Unreal/Kaalraat/Saved/Water/water.json")); tasks = []
for n in WJ["rivers"]:
    t = unreal.AssetImportTask(); t.set_editor_property("filename", f"C:/Unreal/Kaalraat/Saved/Water/{n}.obj"); t.set_editor_property("destination_path", "/Game/Environment/Slice1km/Water/" + n)
    t.set_editor_property("automated", True); t.set_editor_property("replace_existing", True); t.set_editor_property("save", True); tasks.append(t)
at.import_asset_tasks(tasks)
P = "/Game/Environment/Slice1km/Materials"; T = "/Game/Environment/Slice1km/Textures/"
def flow_mat(name, color, speed, rough, emis, tile):
    m = unreal.load_asset(P + "/" + name) or at.create_asset(name, P, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(m); m.set_editor_property("two_sided", True)
    tc = mel.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -1100, 0); tc.set_editor_property("u_tiling", tile[0]); tc.set_editor_property("v_tiling", tile[1])
    def panned(sp, y, tex, normal):
        pan = mel.create_material_expression(m, unreal.MaterialExpressionPanner, -900, y); pan.set_editor_property("speed_x", sp); pan.set_editor_property("speed_y", 0.03)
        mel.connect_material_expressions(tc, "", pan, "Coordinate")
        s = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -650, y); s.set_editor_property("texture", unreal.load_asset(T + tex))
        if normal: s.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        mel.connect_material_expressions(pan, "", s, "UVs"); return s
    nrm = panned(speed, 200, "river_small_rocks_nor_gl_1k", True)
    foam = panned(speed * 1.6, -200, "rock_face_03_diff_1k", False)
    ds = mel.create_material_expression(m, unreal.MaterialExpressionDesaturation, -400, -200); mel.connect_material_expressions(foam, "RGB", ds, "")
    one = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -650, -320); one.set_editor_property("r", 1.0); mel.connect_material_expressions(one, "", ds, "Fraction")
    fm = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -250, -200); fm.set_editor_property("const_b", emis[1]); mel.connect_material_expressions(ds, "", fm, "A")
    col = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, -400); col.set_editor_property("constant", unreal.LinearColor(color[0], color[1], color[2], 1))
    add = mel.create_material_expression(m, unreal.MaterialExpressionAdd, -100, -300); mel.connect_material_expressions(fm, "", add, "A"); mel.connect_material_expressions(col, "", add, "B")
    em = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -100, -100); em.set_editor_property("const_b", emis[0]); mel.connect_material_expressions(add, "", em, "A")
    r = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -100, 200); r.set_editor_property("r", rough)
    mel.connect_material_property(add, "", unreal.MaterialProperty.MP_BASE_COLOR); mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(nrm, "RGB", unreal.MaterialProperty.MP_NORMAL); mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(m); unreal.EditorAssetLibrary.save_loaded_asset(m); return m
river = flow_mat("M_KR_River", (0.012, 0.035, 0.032), -0.12, 0.18, (0.0, 0.06), (1.0, 2.0))       # gehra, dheere behta
fall = flow_mat("M_KR_Waterfall", (0.42, 0.55, 0.60), -0.9, 0.3, (0.03, 0.9), (1.0, 3.0))          # safed jhaag, tez girta
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith("KRW_"): eas.destroy_actor(a)
for n in WJ["rivers"]:
    mesh = [a.get_asset() for a in ar.get_assets_by_path("/Game/Environment/Slice1km/Water/" + n, recursive=True) if str(a.asset_class_path.asset_name) == "StaticMesh"][0]
    mesh.set_material(0, river); unreal.EditorAssetLibrary.save_loaded_asset(mesh)
    a = eas.spawn_actor_from_object(mesh, unreal.Vector(0, 0, 0)); a.set_actor_label("KRW_" + n[6:]); a.set_folder_path("Water"); a.set_actor_scale3d(unreal.Vector(1, -1, 1))   # OBJ import Y ko ulta kar deta hai
    a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION); a.static_mesh_component.set_cast_shadow(False)
plane = unreal.load_asset("/Engine/BasicShapes/Plane"); water = unreal.load_asset("/Game/Environment/Slice1km/Materials/M_Slice_Water")
heng = [a.get_asset() for a in ar.get_assets_by_path("/Game/Fab/Hengifoss_waterfall", recursive=True) if str(a.asset_class_path.asset_name) == "StaticMesh"]
for a in ar.get_assets_by_path("/Game/Fab/Hengifoss_waterfall", recursive=True):       # 8k textures -> 2k (Intel GPU ke liye)
    if str(a.asset_class_path.asset_name) == "Texture2D":
        t = a.get_asset()
        if t.get_editor_property("lod_bias") < 2: t.set_editor_property("lod_bias", 2); unreal.EditorAssetLibrary.save_loaded_asset(t)
HS = float(__import__("os").environ.get("KR_HENG_SCALE", "13")); HYAW = float(__import__("os").environ.get("KR_HENG_YAW", "0"))
for i, j in enumerate(WJ["jharne"]):
    p = eas.spawn_actor_from_object(plane, unreal.Vector(j["x"], j["y"], j["pool_cm"])); p.set_actor_label(f"KRW_Kund_{i + 1}"); p.set_folder_path("Water")
    p.set_actor_scale3d(unreal.Vector(110, 110, 1)); p.static_mesh_component.set_material(0, water); p.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    if heng:                                                                              # asli jharne ka scan: kund ke us taraf jidhar pahad ki chattan hai
        sd = j.get("side", 0); ox, oy = (sd * 6200, 0) if sd else (0, -5200); yaw = HYAW + (90 * sd if sd else 0)
        w = eas.spawn_actor_from_object(heng[0], unreal.Vector(j["x"] + ox, j["y"] + oy, j["pool_cm"]), unreal.Rotator(roll=0, pitch=0, yaw=yaw)); w.set_actor_label(f"KRW_Jharna_{i + 1}"); w.set_folder_path("Water")
        w.set_actor_scale3d(unreal.Vector(HS, HS, HS)); o, e = w.get_actor_bounds(False)
        k_ = max(1.0, (j["top_cm"] - j["pool_cm"] + 600) / (2 * e.z)); w.set_actor_scale3d(unreal.Vector(HS * k_, HS * k_, HS * k_)); o, e = w.get_actor_bounds(False)   # chattan ki poori oonchai tak
        w.add_actor_world_offset(unreal.Vector(j["x"] + ox - o.x, j["y"] + oy - o.y, j["pool_cm"] - 300 - (o.z - e.z)), False, False)
        o, e = w.get_actor_bounds(False); print("jharna", i + 1, "size m", [round(e.x / 50), round(e.y / 50), round(e.z / 50)], "top m", round((o.z + e.z) / 100), "chattan top m", round(j["top_cm"] / 100))
print(unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())
