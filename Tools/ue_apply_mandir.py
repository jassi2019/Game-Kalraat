# Editor ke andar (bridge se): Mandir Hill par Indian (Nagara shaili) mandir-parisar. Hisse: Assets/Map/Island_5km/Scripts/build_mud_kit.py (SM_Mandir_*).
import json, math, random
random.seed(21)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); ar = unreal.AssetRegistryHelpers.get_asset_registry()
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith("KRM_"): eas.destroy_actor(a)
M = {str(a.asset_name): a for a in ar.get_assets_by_path("/Game/Environment/MudVillage/Meshes", recursive=True) if str(a.asset_class_path.asset_name) == "StaticMesh"}
L = json.load(open("C:/Unreal/Kaalraat/Assets/Map/Island_5km/Slice_1km_Layout.json")); cx, cy = L["poi_cm"]["MandirHill"]; Z = float(L.get("mandir_z_cm", 3000.0))
FRONT = -90.0                                   # import ke baad mesh ka saamna +Y -> yaw = disha - 90
n = 0
def put(name, dx, dy, face, label, scale=1.0, dz=0.0):
    global n
    if name not in M: print("MISSING", name); return None
    a = eas.spawn_actor_from_object(M[name].get_asset(), unreal.Vector(cx + dx, cy + dy, Z + dz), unreal.Rotator(roll=0, pitch=0, yaw=face + FRONT))
    a.set_actor_scale3d(unreal.Vector(scale, scale, scale)); a.set_actor_label(f"KRM_{label}_{n:03d}"); a.set_folder_path("Mandir"); n += 1; return a
for i in range(-3, 4):                          # patthar ka aangan
    for j in range(-3, 4):
        if math.hypot(i, j) < 3.7: put("SM_Mandir_Floor_12m", i * 1200, j * 1200, random.choice([0, 90, 180, 270]), "Farsh", 1.0, random.uniform(-6, 2))
put("SM_Mandir_Main", 2300, 0, 180, "MukhyaMandir")                       # saamna paschim (raste/dwaar) ki taraf
put("SM_Mandir_Peeth", -900, 0, 180, "MurtiPeeth")
put("SM_Mandir_Nandi", -2100, 0, 0, "Nandi")                              # nandi ka munh mandir ki taraf
put("SM_Mandir_Torana", -4300, 0, 180, "Toran", 1.15)
for sy in (-1, 1):
    put("SM_Mandir_Deepstambh", -3200, sy * 900, 0, "Deepstambh")
    put("SM_Mandir_Shrine", 300, sy * 3100, -90 * sy, "Deori"); put("SM_Mandir_Shrine", -2400, sy * 2900, -60 * sy, "Deori", 0.85)
R = 4650; cnt = 34
for k in range(cnt):                            # parkota: kuch khand gire/jhuke hue
    ang = 2 * math.pi * k / cnt; deg = math.degrees(ang)
    if abs(((deg + 180) % 360) - 180) > 168: continue
    if random.random() < 0.22: continue
    a = put("SM_Mandir_Wall_8m", R * math.cos(ang), R * math.sin(ang), deg + 90, "Parkota", 1.0, random.uniform(-40, 0))
    if a and random.random() < 0.25: a.add_actor_world_rotation(unreal.Rotator(roll=random.uniform(-9, 9), pitch=random.uniform(-6, 6), yaw=random.uniform(-6, 6)), False, False); a.add_actor_world_offset(unreal.Vector(0, 0, -random.uniform(40, 130)), False, False)
for k in range(12):                             # toote khambe
    ang = random.uniform(0, 6.28); r = random.uniform(1500, 4100)
    if abs(r * math.sin(ang)) < 600 and math.cos(ang) < 0.2: continue
    a = put("SM_Mandir_Pillar", r * math.cos(ang), r * math.sin(ang), random.uniform(0, 360), "TootaKhamba", random.uniform(0.8, 1.2))
    if a and random.random() < 0.55: a.add_actor_world_rotation(unreal.Rotator(roll=random.uniform(75, 92), pitch=0, yaw=0), False, False); a.add_actor_world_offset(unreal.Vector(0, 0, 45), False, False)
for a in eas.get_all_level_actors():            # Shiv murti ko peeth (chabutre) par bithao
    if a.get_actor_label() == "KRV_ShivMurti":
        o, e = a.get_actor_bounds(False); a.add_actor_world_offset(unreal.Vector(cx - 900 - o.x, cy - o.y, Z + 160 - (o.z - e.z)), False, False)
        a.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=a.get_actor_rotation().yaw), False); print("murti moved")
print("mandir pieces", n, unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())
