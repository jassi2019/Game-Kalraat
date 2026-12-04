# Offscreen capture: editor window saamne ho ya na ho, kaam karta hai.
import os
def kr_capture(name, loc, pitch, yaw, w=1600, h=900, fov=75.0):
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    cap = eas.spawn_actor_from_class(unreal.SceneCapture2D, unreal.Vector(*loc), unreal.Rotator(roll=0, pitch=pitch, yaw=yaw))
    try:
        c = cap.capture_component2d
        rt = unreal.RenderingLibrary.create_render_target2d(world, w, h, unreal.TextureRenderTargetFormat.RTF_RGBA8)
        c.set_editor_property("texture_target", rt)
        c.set_editor_property("capture_source", unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
        c.set_editor_property("fov_angle", fov)
        c.set_editor_property("capture_every_frame", False)
        f = unreal.EngineShowFlagsSetting(); f.set_editor_property("show_flag_name", "EyeAdaptation"); f.set_editor_property("enabled", True)
        c.set_editor_property("show_flag_settings", [f])
        c.capture_scene(); c.capture_scene()
        out = os.path.join(unreal.Paths.project_saved_dir(), "Shots")
        os.makedirs(out, exist_ok=True)
        unreal.RenderingLibrary.export_render_target(world, rt, out, name + ".png")
        print("captured", name)
    finally:
        eas.destroy_actor(cap)
G_KR = True
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
fol = unreal.load_asset("/Game/Environment/Slice1km/Materials/M_KR_Foliage")
bark = unreal.load_asset("/Game/Environment/Slice1km/Materials/M_KR_Bark") or at.create_asset("M_KR_Bark", "/Game/Environment/Slice1km/Materials", unreal.Material, unreal.MaterialFactoryNew())
mel.delete_all_material_expressions(bark)
bc = mel.create_material_expression(bark, unreal.MaterialExpressionTextureSampleParameter2D, -600, -200); bc.set_editor_property("parameter_name", "BaseColorTexture")
nm = mel.create_material_expression(bark, unreal.MaterialExpressionTextureSampleParameter2D, -600, 200); nm.set_editor_property("parameter_name", "NormalTexture")
nm.set_editor_property("texture", unreal.load_asset("/Engine/EngineMaterials/DefaultNormal")); nm.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
r = mel.create_material_expression(bark, unreal.MaterialExpressionConstant, -300, 100); r.set_editor_property("r", 0.85)
mel.connect_material_property(bc, "RGB", unreal.MaterialProperty.MP_BASE_COLOR); mel.connect_material_property(nm, "RGB", unreal.MaterialProperty.MP_NORMAL); mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
mel.recompile_material(bark); unreal.EditorAssetLibrary.save_loaded_asset(bark)
def swap(path, parent):
    mi = unreal.load_asset(path)
    alb = mel.get_material_instance_texture_parameter_value(mi, "Albedo"); nor = mel.get_material_instance_texture_parameter_value(mi, "Normal")
    mel.set_material_instance_parent(mi, parent)
    mel.set_material_instance_texture_parameter_value(mi, "BaseColorTexture", alb); mel.set_material_instance_texture_parameter_value(mi, "NormalTexture", nor)
    mel.update_material_instance(mi); unreal.EditorAssetLibrary.save_loaded_asset(mi)
    print("swapped", mi.get_name(), alb.get_name(), nor.get_name(), "alpha comp", alb.get_editor_property("compression_settings"), alb.get_editor_property("compression_no_alpha"))
swap("/Game/CommonHazel/Materials/SimpleWind/MI_EuropeanHazel_TwoSided", fol)
swap("/Game/CommonHazel/Materials/SimpleWind/MI_EuropeanHazel_Tileable", bark)
ar = unreal.AssetRegistryHelpers.get_asset_registry(); n = 0
for a in ar.get_assets_by_path("/Game/CommonHazel/Geometry/SimpleWind", recursive=True):
    m = a.get_asset()
    if isinstance(m, unreal.StaticMesh):
        ns = m.get_editor_property("nanite_settings")
        if ns.enabled:
            ns.enabled = False; m.set_editor_property("nanite_settings", ns); unreal.EditorAssetLibrary.save_loaded_asset(m); n += 1
        if n == 1: print("slots", [str(s.material_slot_name) + ":" + (s.material_interface.get_name() if s.material_interface else "-") for s in m.static_materials])
print("nanite off", n)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for a in eas.get_all_level_actors():
    if a.get_actor_label() in ("KR_TestTree", "KR_TestBush"): eas.destroy_actor(a)
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
P = "/Game/Environment/Slice1km/Materials"
mat = unreal.load_asset(P + "/M_KR_FoliageMask") or at.create_asset("M_KR_FoliageMask", P, unreal.Material, unreal.MaterialFactoryNew())
mel.delete_all_material_expressions(mat)
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED); mat.set_editor_property("two_sided", True)
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
def tp(name, y, normal=False, linear=False):
    e = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -700, y); e.set_editor_property("parameter_name", name)
    if normal: e.set_editor_property("texture", unreal.load_asset("/Engine/EngineMaterials/DefaultNormal")); e.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    return e
bc = tp("BaseColorTexture", -300); nm = tp("NormalTexture", 100, True); mk = tp("MaskTexture", 400)
mk.set_editor_property("texture", unreal.load_asset("/Game/CommonHazel/Textures/Twosided/Summer/T_CommonHazel_Twosided_Summer_Mask")); mk.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
tint = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -700, -520); tint.set_editor_property("parameter_name", "Tint"); tint.set_editor_property("default_value", unreal.LinearColor(0.8, 0.85, 0.65, 1))
mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -400, -300); mel.connect_material_expressions(bc, "RGB", mul, "A"); mel.connect_material_expressions(tint, "", mul, "B")
sss = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -400, -100); sss.set_editor_property("const_b", 0.45); mel.connect_material_expressions(mul, "", sss, "A")
r = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, 100); r.set_editor_property("r", 0.7)
print(mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR), mel.connect_material_property(mk, "R", unreal.MaterialProperty.MP_OPACITY_MASK),
      mel.connect_material_property(nm, "RGB", unreal.MaterialProperty.MP_NORMAL), mel.connect_material_property(sss, "", unreal.MaterialProperty.MP_SUBSURFACE_COLOR), mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS))
mel.recompile_material(mat); unreal.EditorAssetLibrary.save_loaded_asset(mat)
mi = unreal.load_asset("/Game/CommonHazel/Materials/SimpleWind/MI_EuropeanHazel_TwoSided")
T = "/Game/CommonHazel/Textures/Twosided/Summer/T_CommonHazel_Twosided_Summer_"
mel.set_material_instance_parent(mi, mat)
for pn, s in (("BaseColorTexture", "Albedo"), ("NormalTexture", "Normal"), ("MaskTexture", "Mask")):
    t = unreal.load_asset(T + s); t.set_editor_property("lod_bias", 2); unreal.EditorAssetLibrary.save_loaded_asset(t)
    mel.set_material_instance_texture_parameter_value(mi, pn, t)
mel.update_material_instance(mi); unreal.EditorAssetLibrary.save_loaded_asset(mi)
print("done")
