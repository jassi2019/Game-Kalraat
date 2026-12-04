# Editor ke andar (bridge se): nadi ka paani aur jharna import karke rakhta hai.
mel = unreal.MaterialEditingLibrary; at = unreal.AssetToolsHelpers.get_asset_tools()
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); ar = unreal.AssetRegistryHelpers.get_asset_registry()
tasks = []
for n in ("SM_KR_Nadi", "SM_KR_Jharna"):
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
fall = flow_mat("M_KR_Waterfall", (0.42, 0.55, 0.60), -0.9, 0.3, (0.22, 0.9), (1.0, 3.0))          # safed jhaag, tez girta
for a in eas.get_all_level_actors():
    if a.get_actor_label() in ("KRW_Jharna", "KRW_Nadi"): eas.destroy_actor(a)
for n, mat, lab in (("SM_KR_Nadi", river, "KRW_Nadi"), ("SM_KR_Jharna", fall, "KRW_Jharna")):
    mesh = [a.get_asset() for a in ar.get_assets_by_path("/Game/Environment/Slice1km/Water/" + n, recursive=True) if str(a.asset_class_path.asset_name) == "StaticMesh"][0]
    mesh.set_material(0, mat); unreal.EditorAssetLibrary.save_loaded_asset(mesh)
    a = eas.spawn_actor_from_object(mesh, unreal.Vector(0, 0, 0)); a.set_actor_label(lab); a.set_folder_path("Water")
    a.set_actor_scale3d(unreal.Vector(1, -1, 1))   # OBJ import Y ko ulta kar deta hai
    a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION); a.static_mesh_component.set_cast_shadow(False)
    o, e = a.get_actor_bounds(False); print(lab, "min", [round(o.x - e.x), round(o.y - e.y), round(o.z - e.z)], "max", [round(o.x + e.x), round(o.y + e.y), round(o.z + e.z)])
print(unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())
