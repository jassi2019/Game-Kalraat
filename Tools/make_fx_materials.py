# KAALRAAT: chamakne wale material (lau, chaand). Editor bridge / headless dono mein chalta hai.
import unreal
at = unreal.AssetToolsHelpers.get_asset_tools(); mel = unreal.MaterialEditingLibrary; eal = unreal.EditorAssetLibrary
P = "/Game/Environment/FX"
def make(name, blend):
    path = f"{P}/{name}"
    if eal.does_asset_exist(path): return unreal.load_asset(path)
    m = at.create_asset(name, P, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", blend)
    col = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -600, 0); col.set_editor_property("parameter_name", "Color"); col.set_editor_property("default_value", unreal.LinearColor(1, 0.45, 0.12, 1))
    inten = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -600, 200); inten.set_editor_property("parameter_name", "Intensity"); inten.set_editor_property("default_value", 20.0)
    mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, 100)
    mel.connect_material_expressions(col, "", mul, "A"); mel.connect_material_expressions(inten, "", mul, "B")
    if blend == unreal.BlendMode.BLEND_ADDITIVE:
        # kinare naram: fresnel se beech zyada chamke
        fr = mel.create_material_expression(m, unreal.MaterialExpressionFresnel, -600, 400)
        one = mel.create_material_expression(m, unreal.MaterialExpressionOneMinus, -400, 400)
        mel.connect_material_expressions(fr, "", one, "")
        mul2 = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -150, 200)
        mel.connect_material_expressions(mul, "", mul2, "A"); mel.connect_material_expressions(one, "", mul2, "B")
        mel.connect_material_property(mul2, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    else:
        mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m); eal.save_loaded_asset(m)
    return m
make("M_KR_Flame", unreal.BlendMode.BLEND_ADDITIVE)
make("M_KR_Glow", unreal.BlendMode.BLEND_OPAQUE)
print("FX_OK")
