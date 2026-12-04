mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
path = "/Game/Environment/Slice1km/Materials/M_KR_Foliage"
mat = unreal.load_asset(path) or at.create_asset("M_KR_Foliage", "/Game/Environment/Slice1km/Materials", unreal.Material, unreal.MaterialFactoryNew())
mel.delete_all_material_expressions(mat)
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
mat.set_editor_property("two_sided", True)
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
bc = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -700, -200); bc.set_editor_property("parameter_name", "BaseColorTexture")
nm = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -700, 200); nm.set_editor_property("parameter_name", "NormalTexture")
nm.set_editor_property("texture", unreal.load_asset("/Engine/EngineMaterials/DefaultNormal")); nm.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
tint = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -700, -420); tint.set_editor_property("parameter_name", "Tint"); tint.set_editor_property("default_value", unreal.LinearColor(0.85, 0.9, 0.7, 1))
mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -400, -300)
mel.connect_material_expressions(bc, "RGB", mul, "A"); mel.connect_material_expressions(tint, "", mul, "B")
sss = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -400, -100); sss.set_editor_property("const_b", 0.45)
mel.connect_material_expressions(mul, "", sss, "A")
r = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, 100); r.set_editor_property("r", 0.75)
print(mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR), mel.connect_material_property(bc, "A", unreal.MaterialProperty.MP_OPACITY_MASK),
      mel.connect_material_property(nm, "RGB", unreal.MaterialProperty.MP_NORMAL), mel.connect_material_property(sss, "", unreal.MaterialProperty.MP_SUBSURFACE_COLOR),
      mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS))
mel.recompile_material(mat); unreal.EditorAssetLibrary.save_loaded_asset(mat)
ar = unreal.AssetRegistryHelpers.get_asset_registry()
n = 0
for pack in ["shrub_02","shrub_03","shrub_04","fern_02","grass_medium_01","grass_medium_02","nettle_plant","weed_plant_02"]:
    for a in ar.get_assets_by_path(f"/Game/Environment/PolyHaven/{pack}", recursive=True):
        if str(a.asset_class_path.asset_name) == "MaterialInstanceConstant":
            mi = a.get_asset(); mel.set_material_instance_parent(mi, mat); mel.update_material_instance(mi)
            unreal.EditorAssetLibrary.save_loaded_asset(mi); n += 1
            t = mel.get_material_instance_texture_parameter_value(mi, "BaseColorTexture")
            print(pack, mi.get_name(), t.get_name() if t else None, t.get_editor_property("compression_settings") if t else None)
print("reparented", n)
