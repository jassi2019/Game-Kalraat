# Editor ke andar (bridge se): project ke saare static meshes par Nanite band karta hai
# (laptop/mobile Nanite nahi chala sakte; isse "SM6 required" wala popup bhi band hota hai).
ar = unreal.AssetRegistryHelpers.get_asset_registry(); ar.scan_paths_synchronous(["/Game"], True)
n = 0; seen = 0
for a in ar.get_assets_by_path("/Game", recursive=True):
    if str(a.asset_class_path.asset_name) != "StaticMesh" or str(a.get_tag_value("NaniteEnabled")) != "True": continue
    seen += 1
    m = a.get_asset(); ns = m.get_editor_property("nanite_settings")
    if ns.enabled:
        ns.enabled = False; m.set_editor_property("nanite_settings", ns); unreal.EditorAssetLibrary.save_loaded_asset(m); n += 1
print("nanite meshes found", seen, "disabled", n)
