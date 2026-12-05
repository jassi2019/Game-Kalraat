# Editor ke andar (bridge se): front-end ki tasveerein import + L_FrontEnd map (Splash -> Login -> Lobby) banata hai.
import os
at = unreal.AssetToolsHelpers.get_asset_tools(); eal = unreal.EditorAssetLibrary
tasks = []
for SRC, DST in (("C:/Unreal/Kaalraat/Assets/UI/FrontEnd", "/Game/UI/FrontEnd"), ("C:/Unreal/Kaalraat/Assets/UI/Map", "/Game/UI/Map")):
  for f in sorted(os.listdir(SRC)):
    if f.endswith(".png"):
        t = unreal.AssetImportTask(); t.set_editor_property("filename", f"{SRC}/{f}"); t.set_editor_property("destination_path", DST)
        t.set_editor_property("automated", True); t.set_editor_property("replace_existing", True); t.set_editor_property("save", True); tasks.append(t)
at.import_asset_tasks(tasks)
for SRC, DST in (("C:/Unreal/Kaalraat/Assets/UI/FrontEnd", "/Game/UI/FrontEnd"), ("C:/Unreal/Kaalraat/Assets/UI/Map", "/Game/UI/Map")):
  for f in sorted(os.listdir(SRC)):
    if f.endswith(".png"):
        tx = unreal.load_asset(DST + "/" + f[:-4])
        if tx:
            tx.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI); tx.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
            tx.set_editor_property("never_stream", True); eal.save_loaded_asset(tx)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not eal.does_asset_exist("/Game/Maps/FrontEnd/L_FrontEnd"):
    les.new_level("/Game/Maps/FrontEnd/L_FrontEnd")
else:
    les.load_level("/Game/Maps/FrontEnd/L_FrontEnd")
ws = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_world_settings()
ws.set_editor_property("default_game_mode", unreal.SBFrontEndGameMode)
print("frontend map", les.save_current_level())
les.load_level("/Game/Maps/Island_5km/L_Island_5km")
