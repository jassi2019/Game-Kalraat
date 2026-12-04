# Editor ke andar (bridge se): pahadon ka mesh import karke map ke charon taraf rakhta hai.
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
t = unreal.AssetImportTask()
t.set_editor_property("filename", "C:/Unreal/Kaalraat/Saved/Mountains/SM_KR_Mountains.obj")
t.set_editor_property("destination_path", "/Game/Environment/Slice1km/Mountains")
t.set_editor_property("automated", True); t.set_editor_property("replace_existing", True); t.set_editor_property("save", True)
at.import_asset_tasks([t])
ar = unreal.AssetRegistryHelpers.get_asset_registry()
meshes = [a.get_asset() for a in ar.get_assets_by_path("/Game/Environment/Slice1km/Mountains", recursive=True) if str(a.asset_class_path.asset_name) == "StaticMesh"]
mesh = meshes[0]; b = mesh.get_bounds()
print("mesh", mesh.get_path_name(), "origin", [round(v) for v in (b.origin.x, b.origin.y, b.origin.z)], "extent", [round(v) for v in (b.box_extent.x, b.box_extent.y, b.box_extent.z)])
P = "/Game/Environment/Slice1km/Materials"
m = unreal.load_asset(P + "/M_KR_Mountain") or at.create_asset("M_KR_Mountain", P, unreal.Material, unreal.MaterialFactoryNew())
mel.delete_all_material_expressions(m)
T = "/Game/Environment/Slice1km/Textures/"
wp = mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -1500, 0)
mask = mel.create_material_expression(m, unreal.MaterialExpressionComponentMask, -1300, -200); mask.set_editor_property("r", True); mask.set_editor_property("g", True); mask.set_editor_property("b", False); mask.set_editor_property("a", False)
mel.connect_material_expressions(wp, "", mask, "")
uv = mel.create_material_expression(m, unreal.MaterialExpressionDivide, -1100, -200); uv.set_editor_property("const_b", 9000.0); mel.connect_material_expressions(mask, "", uv, "A")
def tex(name, y, normal=False):
    s = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -850, y); s.set_editor_property("texture", unreal.load_asset(T + name))
    if normal: s.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    mel.connect_material_expressions(uv, "", s, "UVs"); return s
rock = tex("rock_face_03_diff_1k", -400); forest = tex("forest_ground_04_diff_1k", -100); nrm = tex("rock_face_03_nor_gl_1k", 500, True)
def tint(src, col, y):
    c = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -850, y); c.set_editor_property("constant", unreal.LinearColor(col[0], col[1], col[2], 1))
    d = mel.create_material_expression(m, unreal.MaterialExpressionDesaturation, -600, y); mel.connect_material_expressions(src, "RGB", d, "")
    f = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -850, y + 80); f.set_editor_property("r", 0.7); mel.connect_material_expressions(f, "", d, "Fraction")
    x = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -400, y); mel.connect_material_expressions(d, "", x, "A"); mel.connect_material_expressions(c, "", x, "B"); return x
rockc = tint(rock, (0.62, 0.62, 0.58), -600); jung = tint(forest, (0.16, 0.34, 0.10), 150)
# oonchai ke hisaab se: neeche jungle, upar chattan
zc = mel.create_material_expression(m, unreal.MaterialExpressionComponentMask, -1300, 300); zc.set_editor_property("r", False); zc.set_editor_property("g", False); zc.set_editor_property("b", True); zc.set_editor_property("a", False)
mel.connect_material_expressions(wp, "", zc, "")
sub = mel.create_material_expression(m, unreal.MaterialExpressionSubtract, -1100, 300); sub.set_editor_property("const_b", 52000.0); mel.connect_material_expressions(zc, "", sub, "A")
dv = mel.create_material_expression(m, unreal.MaterialExpressionDivide, -950, 300); dv.set_editor_property("const_b", 30000.0); mel.connect_material_expressions(sub, "", dv, "A")
sat = mel.create_material_expression(m, unreal.MaterialExpressionSaturate, -800, 300); mel.connect_material_expressions(dv, "", sat, "")
lerp = mel.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -200, -100)
mel.connect_material_expressions(jung, "", lerp, "A"); mel.connect_material_expressions(rockc, "", lerp, "B"); mel.connect_material_expressions(sat, "", lerp, "Alpha")
r = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -200, 200); r.set_editor_property("r", 0.95)
print(mel.connect_material_property(lerp, "", unreal.MaterialProperty.MP_BASE_COLOR), mel.connect_material_property(nrm, "RGB", unreal.MaterialProperty.MP_NORMAL), mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS))
mel.recompile_material(m); unreal.EditorAssetLibrary.save_loaded_asset(m)
mesh.set_material(0, m); unreal.EditorAssetLibrary.save_loaded_asset(mesh)
for a in eas.get_all_level_actors():
    if a.get_actor_label() == "KR_Mountains": eas.destroy_actor(a)
a = eas.spawn_actor_from_object(mesh, unreal.Vector(0, 0, 0)); a.set_actor_label("KR_Mountains"); a.set_folder_path("Backdrop")
a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
o, e = a.get_actor_bounds(False); print("actor bounds origin", [round(v) for v in (o.x, o.y, o.z)], "extent", [round(v) for v in (e.x, e.y, e.z)])
