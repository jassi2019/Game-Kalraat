# Editor ke andar (bridge se): awaazein import karke map mein rakhta hai (jharna, nadi, samundar, jungle, gaon, janwar).
import os, json
at = unreal.AssetToolsHelpers.get_asset_tools(); eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); eal = unreal.EditorAssetLibrary
SRC = "C:/Unreal/Kaalraat/Saved/Audio"; DST = "/Game/Environment/Audio"
tasks = []
for f in sorted(os.listdir(SRC)):
    if f.endswith(".wav"):
        t = unreal.AssetImportTask(); t.set_editor_property("filename", f"{SRC}/{f}"); t.set_editor_property("destination_path", DST)
        t.set_editor_property("automated", True); t.set_editor_property("replace_existing", True); t.set_editor_property("save", True); tasks.append(t)
at.import_asset_tasks(tasks)
S = {}
for f in os.listdir(SRC):
    n = f[:-4]; sw = unreal.load_asset(f"{DST}/{n}")
    if sw: sw.set_editor_property("looping", True); eal.save_loaded_asset(sw); S[n] = sw
print("sounds", len(S))
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith("KRS_"): eas.destroy_actor(a)
warn = set()
def amb(label, snd, loc, inner, falloff, vol, spatial=True):
    a = eas.spawn_actor_from_class(unreal.AmbientSound, unreal.Vector(*loc)); a.set_actor_label("KRS_" + label); a.set_folder_path("Audio")
    c = a.audio_component; c.set_sound(S[snd]); c.set_editor_property("volume_multiplier", vol); c.set_editor_property("auto_activate", True)
    try:
        c.set_editor_property("allow_spatialization", spatial); c.set_editor_property("override_attenuation", spatial)
        if spatial:
            st = c.get_editor_property("attenuation_overrides")
            for k, v in (("falloff_distance", float(falloff)), ("attenuation_shape_extents", unreal.Vector(inner, 0, 0)), ("spatialize", True)):
                try: st.set_editor_property(k, v)
                except Exception as e: warn.add(f"{k}: {e}")
            c.set_editor_property("attenuation_overrides", st)
    except Exception as e: warn.add(str(e))
    return a
L = json.load(open("C:/Unreal/Kaalraat/Assets/Map/Island_5km/Slice_1km_Layout.json")); n = 0
for i, j in enumerate(L.get("jharne") or [{"x": L["poi_cm"]["Jharna"][0], "y": L["poi_cm"]["Jharna"][1], "pool_cm": L["pool_level_cm"]}]): amb(f"Jharna_{i + 1}", "A_Jharna", (j["x"], j["y"] - 2500, j["pool_cm"] + 1500), 2500, 22000, 1.0); n += 1
for ri, rv in enumerate(L.get("rivers_cm") or [L["river_cm"]]):
    for i, p in enumerate(rv[6::10]): amb(f"Nadi_{ri + 1}_{i:02d}", "A_Nadi", (p[0], p[1], p[2] + 100), 900, 6000, 0.6); n += 1
for i, p in enumerate(json.load(open("C:/Unreal/Kaalraat/Saved/sea_points.json"))): amb(f"Samundar_{i:02d}", "A_Samundar", p, 4000, 16000, 0.7); n += 1
NIGHT = os.environ.get("KR_NIGHT", "1") == "1"            # horror: raat ka mahaul
amb("Mahaul", "A_Raat" if NIGHT else "A_Jungle", (0, 0, 3000), 0, 0, 0.45 if NIGHT else 0.35, False); n += 1
for i, (sx, sy, sr) in enumerate(L.get("swamps_cm", [])): amb(f"Daldal_{i}", "A_Daldal", (sx, sy, -200), sr * 0.5, 9000, 0.8); n += 1
import random; random.seed(5)
for i in range(7):                                         # jungle mein idhar-udhar ullu
    if "P_Ullu_1" in S: amb(f"Ullu_{i}", f"P_Ullu_{i % 3 + 1}", (random.uniform(-150000, 150000), random.uniform(-20000, 190000), 4000), 2500, 40000, 0.7); n += 1
gx, gy = L["poi_cm"]["PuranaGaon"]; amb("Gaon", "A_Gaon", (gx, gy, 900), 9000, 9000, 0.6); n += 1
for vi, v in enumerate(L.get("villages_cm", [])[1:]): amb(f"Gaon_{vi + 2}", "A_Gaon", (v[1], v[2], 900), v[3] * 0.7, 9000, 0.6); n += 1
if "P_Kutta_1" in S: amb("Gaon_Kutta", "P_Kutta_1", (gx + 5500, gy - 3000, 300), 800, 22000, 0.6); n += 1
VO = {"Sher": ("V_Sher", 3, 800, 32000, 1.0), "Sherni": ("V_Sher", 3, 800, 26000, 0.8), "Bhediya": ("V_Bhediya", 3, 600, 28000, 0.9), "Kauwa": ("V_Kauwa", 3, 300, 7000, 0.8), "Haathi": ("V_Haathi", 2, 800, 30000, 1.0), "Magarmach": ("V_Magarmach", 2, 500, 12000, 0.9),
      "Hiran_Maada": ("V_Hiran", 3, 400, 12000, 0.7), "Hiran_Nar": ("V_Hiran", 3, 400, 14000, 0.8), "Lomdi": ("V_Lomdi", 2, 300, 10000, 0.7), "Zebra": ("V_Zebra", 2, 400, 12000, 0.7),
      "Suar": ("P_Suar", 2, 300, 7000, 0.7), "Bandar": ("P_Bandar", 3, 300, 9000, 0.8), "Bhains": ("P_Bhains", 2, 400, 11000, 0.8), "Lakadbaggha": ("P_Lakadbaggha", 3, 500, 16000, 0.9)}
k = 0
for a in eas.get_all_level_actors():
    lab = a.get_actor_label()
    if not lab.startswith("KRA_"): continue
    sp = lab[4:].rsplit("_", 1)[0]; sp = sp.split("_")[0] if sp.split("_")[0] in ("Kauwa", "Suar", "Bhediya") else ("Hiran_Maada" if sp == "Hiran_Ghat" else sp)
    if sp in VO and f"{VO[sp][0]}_1" in S:
        base, cnt, inner, fall, vol = VO[sp]; l = a.get_actor_location(); amb("Voice_" + lab[4:], f"{base}_{k % cnt + 1}", (l.x, l.y, l.z + 100), inner, fall, vol); k += 1
print("ambient", n, "voices", k, "warnings", sorted(warn)[:4])
print(unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())
