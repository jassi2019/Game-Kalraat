# Bina window wale Unreal mein chalao (UnrealEditor-Cmd -run=pythonscript): Fab ke jin materials mein unki apni rang-tasveer
# 'emissive' (chamak) mein bhi lagi hai, unki chamak band karo -> asli rang dikhe, raat mein na chamkein.
import unreal
mel = unreal.MaterialEditingLibrary; ar = unreal.AssetRegistryHelpers.get_asset_registry(); n = 0
for root in ("/Game/Fab", "/Game/AnimalVarietyPack", "/Game/AfricanAnimalsPack", "/Game/Bandit"):
    for a in ar.get_assets_by_path(root, recursive=True):
        if str(a.asset_class_path.asset_name) != "MaterialInstanceConstant": continue
        mi = a.get_asset(); names = [str(x) for x in mel.get_scalar_parameter_names(mi)]
        if "EmissiveColorMapWeight" not in names: continue
        em = mel.get_material_instance_texture_parameter_value(mi, "EmissiveColorMap"); w = mel.get_material_instance_scalar_parameter_value(mi, "EmissiveColorMapWeight")
        if em and w > 0 and not em.get_name().lower().startswith(("emiss", "glow")):
            mel.set_material_instance_scalar_parameter_value(mi, "EmissiveColorMapWeight", 0.0); mel.update_material_instance(mi); unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
            n += 1; print("KR_FIXED", a.package_name, em.get_name())
print("KR_EMISSIVE_FIXED", n)
