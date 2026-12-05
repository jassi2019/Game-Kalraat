# Editor ke andar (bridge se): mitti ke gaon ka kit import karke textures/materials lagata hai.
import os
mel = unreal.MaterialEditingLibrary; at = unreal.AssetToolsHelpers.get_asset_tools(); ar = unreal.AssetRegistryHelpers.get_asset_registry(); eal = unreal.EditorAssetLibrary
R = "/Game/Environment/MudVillage"; PH = "C:/Unreal/Kaalraat/Assets/ThirdParty/PolyHaven/Textures"; KIT = "C:/Unreal/Kaalraat/Saved/MudKit"
TEX = ["clay_plaster", "rough_plaster_broken", "weathered_brown_planks", "old_planks_02", "thatch_roof_angled", "clay_roof_tiles_02", "mossy_stone_wall", "clay_floor_001", "brown_mud_03", "large_sandstone_blocks"]
tasks = []
for t in TEX:
    for suf in ("diff", "nor_gl"):
        f = next((f"{PH}/{t}/{t}_{suf}_{r}.jpg" for r in ("2k", "1k") if os.path.exists(f"{PH}/{t}/{t}_{suf}_{r}.jpg")), None)
        if not f: print("NO TEX", t, suf); continue
        k = unreal.AssetImportTask(); k.set_editor_property("filename", f); k.set_editor_property("destination_path", R + "/Textures"); k.set_editor_property("destination_name", f"T_{t}_{suf}")
        k.set_editor_property("automated", True); k.set_editor_property("replace_existing", True); k.set_editor_property("save", True); tasks.append(k)
for f in sorted(os.listdir(KIT)):
    if f.endswith(".fbx"):
        k = unreal.AssetImportTask(); k.set_editor_property("filename", f"{KIT}/{f}"); k.set_editor_property("destination_path", R + "/Meshes/" + f[:-4])
        k.set_editor_property("automated", True); k.set_editor_property("replace_existing", True); k.set_editor_property("save", True); tasks.append(k)
at.import_asset_tasks(tasks)
def T(t, suf):
    x = unreal.load_asset(f"{R}/Textures/T_{t}_{suf}")
    if x and suf == "nor_gl" and not x.get_editor_property("flip_green_channel"):
        x.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP); x.set_editor_property("srgb", False); x.set_editor_property("flip_green_channel", True); eal.save_loaded_asset(x)
    return x
m = unreal.load_asset(R + "/Materials/M_KR_Building") or at.create_asset("M_KR_Building", R + "/Materials", unreal.Material, unreal.MaterialFactoryNew())
mel.delete_all_material_expressions(m)
bc = mel.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -800, -200); bc.set_editor_property("parameter_name", "BaseColorTexture"); bc.set_editor_property("texture", T("clay_plaster", "diff"))
nm = mel.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -800, 200); nm.set_editor_property("parameter_name", "NormalTexture"); nm.set_editor_property("texture", T("clay_plaster", "nor_gl")); nm.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
de = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -800, -420); de.set_editor_property("parameter_name", "Desaturate"); de.set_editor_property("default_value", 0.0)
ds = mel.create_material_expression(m, unreal.MaterialExpressionDesaturation, -550, -250); mel.connect_material_expressions(bc, "RGB", ds, ""); mel.connect_material_expressions(de, "", ds, "Fraction")
ti = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -550, -450); ti.set_editor_property("parameter_name", "Tint"); ti.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
mu = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, -300); mel.connect_material_expressions(ds, "", mu, "A"); mel.connect_material_expressions(ti, "", mu, "B")
ro = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -300, 100); ro.set_editor_property("parameter_name", "Roughness"); ro.set_editor_property("default_value", 0.9)
vc = mel.create_material_expression(m, unreal.MaterialExpressionVertexColor, -300, -520)      # Blender se aaya mail/seelan ka naksha
mv = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -100, -350); mel.connect_material_expressions(mu, "", mv, "A"); mel.connect_material_expressions(vc, "R", mv, "B")
mel.connect_material_property(mv, "", unreal.MaterialProperty.MP_BASE_COLOR); mel.connect_material_property(nm, "RGB", unreal.MaterialProperty.MP_NORMAL); mel.connect_material_property(ro, "", unreal.MaterialProperty.MP_ROUGHNESS)
m.set_editor_property("two_sided", True); mel.recompile_material(m); eal.save_loaded_asset(m)
SLOT = {  # slot: texture, tint, desaturate, roughness
 "Wall_Mud": ("clay_plaster", (0.62, 0.47, 0.35), 0.6, 0.95), "Wall_MudDark": ("clay_plaster", (0.48, 0.36, 0.27), 0.6, 0.95), "Dado_Geru": ("clay_plaster", (0.42, 0.17, 0.11), 0.85, 0.95),
 "Lime": ("clay_plaster", (0.78, 0.72, 0.6), 0.85, 0.97), "Plinth": ("brown_mud_03", (0.75, 0.6, 0.46), 0.5, 0.95), "Wood": ("weathered_brown_planks", (0.7, 0.6, 0.5), 0.2, 0.8),
 "Door": ("old_planks_02", (0.55, 0.62, 0.6), 0.3, 0.75), "Roof_Thatch": ("thatch_roof_angled", (0.85, 0.78, 0.6), 0.2, 0.95), "Roof_Tile": ("clay_roof_tiles_02", (0.36, 0.27, 0.23), 0.75, 0.9),
 "Iron": ("old_planks_02", (0.08, 0.07, 0.06), 1.0, 0.6), "Clay": ("clay_floor_001", (0.50, 0.24, 0.15), 0.7, 0.7), "Rope": ("thatch_roof_angled", (1.0, 0.92, 0.72), 0.6, 0.95),
 "Stone": ("mossy_stone_wall", (0.85, 0.85, 0.82), 0.2, 0.9), "Straw": ("thatch_roof_angled", (1.1, 0.95, 0.6), 0.3, 0.95),
 "Mandir_Stone": ("large_sandstone_blocks", (0.50, 0.47, 0.42), 0.65, 0.92), "Mandir_Dark": ("mossy_stone_wall", (0.30, 0.32, 0.29), 0.5, 0.95), "Mandir_Trim": ("large_sandstone_blocks", (0.66, 0.60, 0.50), 0.55, 0.9),
 "Mandir_Brass": ("old_planks_02", (0.95, 0.62, 0.16), 1.0, 0.45), "Mandir_Cloth": ("clay_plaster", (1.1, 0.35, 0.05), 1.0, 0.9)}
MI = {}
for slot, (tex, tint, des, rough) in SLOT.items():
    p = f"{R}/Materials/MI_Mud_{slot}"
    mi = unreal.load_asset(p) or at.create_asset("MI_Mud_" + slot, R + "/Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, m); mel.set_material_instance_texture_parameter_value(mi, "BaseColorTexture", T(tex, "diff")); mel.set_material_instance_texture_parameter_value(mi, "NormalTexture", T(tex, "nor_gl"))
    mel.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(tint[0], tint[1], tint[2], 1)); mel.set_material_instance_scalar_parameter_value(mi, "Desaturate", des); mel.set_material_instance_scalar_parameter_value(mi, "Roughness", rough)
    mel.update_material_instance(mi); eal.save_loaded_asset(mi); MI[slot] = mi
n = 0
for a in ar.get_assets_by_path(R + "/Meshes", recursive=True):
    if str(a.asset_class_path.asset_name) != "StaticMesh": continue
    mesh = a.get_asset(); names = []
    for i, s in enumerate(mesh.static_materials):
        key = str(s.material_slot_name); key = next((k for k in sorted(MI, key=len, reverse=True) if key.startswith(k)), None); names.append(key)
        if key: mesh.set_material(i, MI[key])
    bs = mesh.get_editor_property("body_setup")
    if bs: bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    eal.save_loaded_asset(mesh); n += 1
    b = mesh.get_bounds(); print(str(a.asset_name), "size", [round(b.box_extent.x * 2), round(b.box_extent.y * 2), round(b.box_extent.z * 2)], "bottom", round(b.origin.z - b.box_extent.z), "slots", len(names), "unmapped", names.count(None))
print("meshes", n)
