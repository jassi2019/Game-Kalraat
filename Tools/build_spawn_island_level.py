# "Pratiksha Tapu" (spawn island) ko L_Island_5km mein banata hai. Dobara chalane par KR_Tapu_* actors dobara use hote hain.
import unreal

FBX = "C:/Unreal/Kaalraat/Assets/Map/SpawnIsland/SM_KR_SpawnIsland.fbx"
DST = "/Game/Environment/SpawnIsland"
CX, CY, SEA = 5400.0, 258000.0, -400.0
V = unreal.Vector; R = unreal.Rotator

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
if w.get_name() != "L_Island_5km":
    les.load_level("/Game/Maps/Island_5km/L_Island_5km")
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
acts = {a.get_actor_label(): a for a in eas.get_all_level_actors()}

# ---------- 1) mesh import
t = unreal.AssetImportTask()
t.filename = FBX; t.destination_path = DST; t.automated = True; t.replace_existing = True; t.save = True
o = unreal.FbxImportUI()
o.import_mesh = True; o.import_materials = False; o.import_textures = False; o.import_as_skeletal = False
o.static_mesh_import_data.combine_meshes = True
o.static_mesh_import_data.auto_generate_collision = False
o.static_mesh_import_data.generate_lightmap_u_vs = False
t.options = o
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
sm = unreal.load_asset(DST + "/SM_KR_SpawnIsland")
sm.set_editor_property("static_materials", [unreal.StaticMaterial(material_interface=unreal.load_asset("/Game/Environment/MudVillage/Materials/" + str(m.material_slot_name)), material_slot_name=m.material_slot_name) for m in sm.get_editor_property("static_materials")])
bs = sm.get_editor_property("body_setup")
bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
unreal.EditorAssetLibrary.save_loaded_asset(sm)
print("TAPU mesh", sm.get_bounds().box_extent if hasattr(sm, "get_bounds") else "")


def place(label, cls, loc, rot=R(0, 0, 0)):
    a = acts.get(label)
    if a is None:
        a = eas.spawn_actor_from_class(cls, loc, rot)
        a.set_actor_label(label)
        acts[label] = a
    a.set_actor_location_and_rotation(loc, rot, False, True)
    a.set_folder_path("PratikshaTapu")
    return a


def mesh(label, path, loc, yaw=0.0, scale=None, mat=None):
    a = place(label, unreal.StaticMeshActor, loc, R(roll=0, pitch=0, yaw=yaw))
    c = a.static_mesh_component
    c.set_static_mesh(unreal.load_asset(path))
    if mat: c.set_material(0, unreal.load_asset(mat))
    if scale: a.set_actor_scale3d(scale)
    return a


ground = mesh("KR_Tapu_Ground", DST + "/SM_KR_SpawnIsland", V(CX, CY, SEA))


def gz(dx, dy):
    x, y = CX + dx, CY + dy
    h = unreal.SystemLibrary.line_trace_single(w, V(x, y, 5000), V(x, y, -3000), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True)
    tt = h.to_tuple() if h else None
    return V(x, y, tt[4].z if tt and tt[0] else SEA + 420)


ALL = unreal.EditorAssetLibrary.list_assets("/Game/Environment", True, False)
def find(name):
    for q in ALL:
        if q.split("/")[-1].split(".")[0] == name:
            return q.split(".")[0]
    return "/missing/" + name
E = MAN = ""
M = "/Game/Environment/MudVillage/Materials/"

# ---------- 2) gaon jaisa chhota base (beech khaali: wahin sab utarte hain)
props = [
    ("KR_Tapu_House_A", find("SM_Mud_House_A"), -2400, 1500, 25),
    ("KR_Tapu_House_C", find("SM_Mud_House_C"), 2300, 1800, -30),
    ("KR_Tapu_Hut", find("SM_Mud_Hut_Round"), -2700, -1700, 0),
    ("KR_Tapu_Shed", find("SM_Mud_Shed"), 2800, -1500, 70),
    ("KR_Tapu_Well", find("SM_Mud_Well"), 1100, -500, 0),
    ("KR_Tapu_Hay1", find("SM_Mud_Haystack"), -3600, 0, 0),
    ("KR_Tapu_Hay2", find("SM_Mud_Haystack"), 3700, 300, 40),
    ("KR_Tapu_Charpai", find("SM_Mud_Charpai"), -900, 1300, 15),
    ("KR_Tapu_Matke", find("SM_Mud_Matke"), -1300, 1500, 0),
    ("KR_Tapu_Tulsi", find("SM_Mud_Tulsi"), 600, 1400, 0),
    ("KR_Tapu_BailGaadi", find("SM_Mud_BailGaadi"), 1500, 3000, 110),
    ("KR_Tapu_Stambh_L", find("SM_Mandir_Deepstambh"), -700, -5600, 0),
    ("KR_Tapu_Stambh_R", find("SM_Mandir_Deepstambh"), 700, -5600, 0),
]
for lab, path, dx, dy, yaw in props:
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        mesh(lab, path, gz(dx, dy), yaw)
    else:
        print("TAPU missing", path)

# ---------- 3) lakdi ki jetty (main island ki taraf, -Y)
cube = "/Engine/BasicShapes/Cube.Cube"
mesh("KR_Tapu_Jetty", cube, V(CX, CY - 8600, SEA + 60), 0, V(3.6, 32.0, 0.22), M + "MI_Mud_Wood")
for i, dy in enumerate((-7200, -8600, -10000, -11400)):
    for sx in (-170, 170):
        mesh("KR_Tapu_JettyPost_%d_%d" % (i, sx), "/Engine/BasicShapes/Cylinder.Cylinder", V(CX + sx, CY + dy, SEA - 80), 0, V(0.25, 0.25, 2.8), M + "MI_Mud_Wood")

# ---------- 4) aag: alaav + jetty par mashaal + deepstambh par lau
fire = unreal.load_class(None, "/Script/StormBreaker.SBFireLight")
pole = "/Game/Environment/FX/MI_KR_Pole"
def fire_at(label, loc, size, bright):
    f = place(label, fire, loc)
    f.set_editor_property("size", size)
    f.set_editor_property("brightness", bright)
fire_at("KR_Tapu_Bonfire", gz(-800, -900), 2.6, 120.0)
for lab, dx in (("L", -700), ("R", 700)):
    p = gz(dx, -5600)
    fire_at("KR_Tapu_StambhFire_" + lab, V(p.x, p.y, p.z + 318), 1.4, 45.0)
for i, (dx, dy) in enumerate(((-200, -7300), (200, -7300), (-200, -10600), (200, -10600))):
    base = V(CX + dx, CY + dy, SEA + 72)
    mesh("KR_Tapu_TorchPole_%d" % i, "/Engine/BasicShapes/Cylinder.Cylinder", V(base.x, base.y, base.z + 80), 0, V(0.07, 0.07, 1.6), pole)
    fire_at("KR_Tapu_Torch_%d" % i, V(base.x, base.y, base.z + 165), 1.0, 30.0)

les.save_current_level()
print("TAPU_DONE ground_center", gz(0, 0).z, "edge", gz(0, -6000).z, gz(6000, 0).z)
