# Editor ke andar (bridge se): KAALRAAT ka raat/horror mood -> chaandni, ghani dhundh, feeka rang, gaon mein laalten, daldal mein hari dhundh ki roshni.
import json, random
random.seed(13)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
A = {a.get_actor_label(): a for a in eas.get_all_level_actors()}
for a in list(A.values()):
    if a.get_actor_label().startswith("KRL_"): eas.destroy_actor(a)
moon = A["Sun_Dusk"]; lc = moon.light_component
lc.set_intensity(3.2); lc.set_light_color(unreal.LinearColor(0.50, 0.63, 1.0))                 # thandi neeli chaandni
moon.set_actor_rotation(unreal.Rotator(roll=0, pitch=-34, yaw=140), False)
sl = A["SkyLight"].light_component; sl.set_editor_property("real_time_capture", False); sl.set_intensity(1.1); sl.set_editor_property("lower_hemisphere_is_black", False); sl.set_lower_hemisphere_color(unreal.LinearColor(0.03, 0.04, 0.05, 1)); sl.recapture_sky()
fog = A["Fog_Kaalraat"].component
fog.set_fog_density(0.045); fog.set_fog_height_falloff(0.10); fog.set_fog_max_opacity(0.97); fog.set_start_distance(250.0)
fog.set_fog_inscattering_color(unreal.LinearColor(0.035, 0.055, 0.075)); A["Fog_Kaalraat"].set_actor_location(unreal.Vector(0, 0, 300), False, False)
ppv = A["PP_Kaalraat"]; s = ppv.get_editor_property("settings")
def ov(name, val):
    try: s.set_editor_property("override_" + name, True); s.set_editor_property(name, val)
    except Exception as e: print("pp skip", name, str(e)[:60])
ov("auto_exposure_bias", 1.15)
ov("color_saturation", unreal.Vector4(0.6, 0.64, 0.7, 1.0)); ov("color_contrast", unreal.Vector4(1.12, 1.12, 1.12, 1.0)); ov("color_gain", unreal.Vector4(0.92, 0.98, 1.06, 1.0))
ov("vignette_intensity", 0.75); ov("film_grain_intensity", 0.35); ov("bloom_intensity", 0.9)
ppv.set_editor_property("settings", s)
def light(label, loc, color, intensity, radius):
    a = eas.spawn_actor_from_class(unreal.PointLight, unreal.Vector(*loc)); a.set_actor_label("KRL_" + label); a.set_folder_path("Lights")
    c = a.point_light_component; c.set_mobility(unreal.ComponentMobility.MOVABLE); c.set_intensity(intensity); c.set_light_color(unreal.LinearColor(*color)); c.set_attenuation_radius(radius); c.set_cast_shadows(False)
    try: c.set_editor_property("intensity_units", unreal.LightUnits.UNITLESS)
    except Exception: pass
    return a
n = 0
for lab, a in A.items():                                   # gaon: kuch gharon ke baramde mein peeli laalten, kuan par ek
    if lab.startswith("KRV_Ghar_") and random.random() < 0.14:        # laalten wale ghar kam (lag fix)
        l = a.get_actor_location(); f = a.get_actor_forward_vector(); r = a.get_actor_right_vector()
        light("Laalten_" + lab[-2:], (l.x + r.x * 330, l.y + r.y * 330, l.z + 230), (1.0, 0.55, 0.2), 45.0, 900.0); n += 1
    elif lab == "KRV_Kuan": l = a.get_actor_location(); light("Kuan", (l.x, l.y, l.z + 260), (1.0, 0.5, 0.18), 60.0, 1300.0); n += 1
    elif lab == "KRV_ShivMurti": l = a.get_actor_location(); light("Mandir_Laal", (l.x - 500, l.y + 300, l.z + 350), (1.0, 0.12, 0.05), 90.0, 2600.0); n += 1
L = json.load(open("C:/Unreal/Kaalraat/Assets/Map/Island_5km/Slice_1km_Layout.json"))
for i, (x, y, r) in enumerate(L.get("swamps_cm", [])):      # daldal: neeche se aati bimaar hari chamak
    for k in range(1):
        light(f"Daldal_{i}_{k}", (x + random.uniform(-0.5, 0.5) * r, y + random.uniform(-0.5, 0.5) * r, -250), (0.25, 1.0, 0.45), 30.0, 2200.0); n += 1
for i, j in enumerate(L.get("jharne", [])): light(f"Jharna_{i + 1}", (j["x"], j["y"] + 1500, j["pool_cm"] + 400), (0.4, 0.7, 1.0), 60.0, 6000.0); n += 1
print("horror lights", n, unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())
