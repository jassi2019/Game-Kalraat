# Editor ke andar (bridge se): City of Brass ke hisson se Mandir Hill par purana, aadha-toota mandir-parisar banata hai.
import json, math, random
random.seed(21)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); ar = unreal.AssetRegistryHelpers.get_asset_registry()
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith("KRM_"): eas.destroy_actor(a)
M = {str(a.asset_name): a for a in ar.get_assets_by_path("/Game/City_of_Brass_Enviroment", recursive=True) if str(a.asset_class_path.asset_name) == "StaticMesh"}
L = json.load(open("C:/Unreal/Kaalraat/Assets/Map/Island_1km/Slice_1km_Layout.json")); cx, cy = L["poi_cm"]["MandirHill"]; Z = 3000.0
n = 0
def put(name, dx, dy, yaw, scale, label, dz=0.0, ground=True):
    global n
    if name not in M: print("MISSING", name); return None
    a = eas.spawn_actor_from_object(M[name].get_asset(), unreal.Vector(cx + dx, cy + dy, Z + dz), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
    a.set_actor_scale3d(unreal.Vector(scale, scale, scale)); a.set_actor_label(f"KRM_{label}_{n:03d}"); a.set_folder_path("Mandir"); n += 1
    if ground:
        o, e = a.get_actor_bounds(False); a.add_actor_world_offset(unreal.Vector(cx + dx - o.x, cy + dy - o.y, Z + dz - (o.z - e.z)), False, False)
    return a
# patthar ka farsh (beech ka chowk)
for i in range(-2, 3):
    for j in range(-2, 3):
        if abs(i) + abs(j) < 4: put("CorridorA_Floor_3X3", i * 1250, j * 1250, random.choice([0, 90, 180, 270]), 1.0, "Farsh", -45)
# garbh-grih: murti ke upar khambon wala mandap + peeche bada gumbad
put("Palace_CorridorWall_Landmark_Pillars", 0, 0, 0, 1.5, "Mandap")
put("CorridorA_Landmark_Dome02", 2300, 0, 0, 0.62, "Shikhar")
for sy in (-1, 1): put("Coirridor_A_Shrine02", 900, sy * 2300, 0, 0.75, "ChhotaMandir"); put("CorridorA_Landmark_Dome", 2600, sy * 2500, 0, 0.36, "Gumbad")
# paschim mein pravesh-dwaar (rasta yahin aata hai) + seedhiyan + agni-stambh
put("City_Walls_LowWall_Gate", -4350, 0, 90, 0.75, "Dwaar")
put("Corridor_A_Stairs_400", -5150, 0, 180, 0.9, "Seedhi", -520)
for sy in (-1, 1):
    put("CityWall_Beacon", -3600, sy * 1100, 0, 0.55, "AgniStambh")
    for k in range(4): put("CityWall_Pillar", -3000 + k * 750, sy * 620, 0, 0.5, "Khamba") if random.random() < 0.8 else None
# charon taraf ki parkota-deewar: kuch hisse gire hue (khandhar)
R = 4500; cnt = 24
for k in range(cnt):
    ang = 2 * math.pi * k / cnt; deg = math.degrees(ang)
    if abs(((deg + 180) % 360) - 180) > 160: continue                     # dwaar ke liye jagah
    if random.random() < 0.28: continue                                    # giri hui deewar
    nm = random.choice(["Corridor_A_Wall_1200", "Corridor_A_Wall_1200c", "Palace_CorridorWall_Blank_1200", "Corridor_A_Wall_1200b"])
    a = put(nm, R * math.cos(ang), R * math.sin(ang), deg + 90, random.uniform(0.42, 0.55), "Parkota")
    if a and random.random() < 0.3: a.add_actor_world_rotation(unreal.Rotator(roll=random.uniform(-7, 7), pitch=random.uniform(-5, 5), yaw=0), False, False); a.add_actor_world_offset(unreal.Vector(0, 0, -random.uniform(40, 160)), False, False)
for k in range(10):                                                         # toote khambe idhar-udhar
    ang = random.uniform(0, 6.28); r = random.uniform(1700, 3900); a = put("CorridorA_BossArena_Pillar", r * math.cos(ang), r * math.sin(ang), random.uniform(0, 360), random.uniform(0.7, 1.1), "TootaKhamba")
    if a and random.random() < 0.5: a.add_actor_world_rotation(unreal.Rotator(roll=random.uniform(70, 95), pitch=0, yaw=0), False, False); a.add_actor_world_offset(unreal.Vector(0, 0, 60), False, False)
put("Corridor_Gardens_FountainPool01", -1900, 1700, 0, 1.0, "Kund")
o, e = eas.get_all_level_actors()[0].get_actor_bounds(False)
print("mandir pieces", n, unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())
