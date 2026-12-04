# Editor ke andar (bridge se): island map ki roshni, exposure aur dhundh set karta hai.
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
A = {a.get_actor_label(): a for a in eas.get_all_level_actors()}
sun = A["Sun_Dusk"]; lc = sun.light_component
lc.set_intensity(26.0); lc.set_light_color(unreal.LinearColor(1.0, 0.90, 0.76))
sun.set_actor_rotation(unreal.Rotator(roll=0, pitch=-28, yaw=215), False)
sl = A["SkyLight"].light_component
sl.set_intensity(2.4)                                            # chhaya mein bhi aasmaan ki roshni
sl.set_editor_property("lower_hemisphere_is_black", False)        # neeche se zameen ki palat-roshni (warna chhaya bilkul kaali)
sl.set_lower_hemisphere_color(unreal.LinearColor(0.20, 0.19, 0.14, 1))
sl.recapture_sky()
fog = A["Fog_Kaalraat"].component
fog.set_fog_density(0.006); fog.set_fog_height_falloff(0.22); fog.set_fog_max_opacity(0.8); fog.set_start_distance(1500.0)
fog.set_fog_inscattering_color(unreal.LinearColor(0.16, 0.22, 0.20)); A["Fog_Kaalraat"].set_actor_location(unreal.Vector(0, 0, 500), False, False)
ppv = A.get("PP_Kaalraat") or eas.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
ppv.set_actor_label("PP_Kaalraat"); ppv.set_editor_property("unbound", True)
s = ppv.get_editor_property("settings")
s.set_editor_property("override_auto_exposure_method", True); s.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
s.set_editor_property("override_auto_exposure_bias", True); s.set_editor_property("auto_exposure_bias", -0.55)
s.set_editor_property("override_auto_exposure_apply_physical_camera_exposure", True); s.set_editor_property("auto_exposure_apply_physical_camera_exposure", False)
ppv.set_editor_property("settings", s)
print("landscape comps", len(A["Landscape_Slice1km"].get_components_by_class(unreal.LandscapeComponent)), unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())
