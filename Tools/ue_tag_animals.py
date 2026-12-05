# Editor ke andar (bridge): island ke janwaron (KRA_*) par SBAnimalDirector ke tags lagao.
#   Animal, Idle=, Walk=, Run=, Speed=walk,run, Yaw=(model ka munh kidhar), Bird / Stay
import math
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
ar = unreal.AssetRegistryHelpers.get_asset_registry()

by_folder = {}
for root in ("/Game/AnimalVarietyPack", "/Game/AfricanAnimalsPack", "/Game/Fab"):
    for a in ar.get_assets_by_path(root, recursive=True):
        if str(a.asset_class_path.asset_name) == "AnimSequence":
            by_folder.setdefault(str(a.package_path), []).append(str(a.package_name))

def pick(names, keys, prefix=None):
    for k in keys:
        for n in sorted(names):
            b = n.split("/")[-1]
            if prefix and prefix not in b: continue
            if k in b and "_RM" not in b and "Turn" not in b and "Start" not in b and "Stop" not in b:
                return n
    return None

SPEED = {"Deer": (120, 650), "Pig": (90, 450), "Wolf": (130, 650), "Fox": (120, 600), "Zebra": (130, 700),
         "Elephant": (110, 400), "Hippo": (80, 350), "Lion": (120, 650), "Rhino": (100, 500), "Hyena": (120, 600),
         "Crow": (70, 750)}
done = {}
for a in eas.get_all_level_actors():
    if not a.get_actor_label().startswith("KRA_") or not isinstance(a, unreal.SkeletalMeshActor): continue
    c = a.skeletal_mesh_component
    idle = c.get_editor_property("animation_data").get_editor_property("anim_to_play")
    tags = ["Animal"]
    label = a.get_actor_label()
    kind = None
    if idle:
        kind = next((k for k in SPEED if k.lower() in idle.get_path_name().lower()), None)
        ip = idle.get_path_name().split(".")[0]
        folder = ip.rsplit("/", 1)[0]
        names = by_folder.get(folder, [])
        species = ip.split("/")[-1].split("_")[1] if ip.split("/")[-1].startswith("ANIM_") else None
        tags.append("Idle=" + ip)
        if kind == "Crow":
            w, r = pick(names, ["_Hop"]), pick(names, ["_Fly"])
            tags.append("Bird")
        else:
            w = pick(names, ["_Walk"], species)
            r = pick(names, ["_Run", "_Gallop", "_Trot"], species)
        if "Crocodile" in label or not w:
            tags.append("Stay")
        if w: tags.append("Walk=" + w)
        if r: tags.append("Run=" + r)
    else:
        tags.append("Stay")
    sp = SPEED.get(kind, (100, 500))
    tags.append("Speed=%d,%d" % sp)
    # model ka munh: 'head' haddi actor ke hisaab se kis taraf
    bones = [str(n) for n in c.get_all_socket_names()]
    head = next((b for b in bones if "head" in b.lower() and "end" not in b.lower()), None) or next((b for b in bones if "neck" in b.lower()), None)
    yaw = 0
    if head:
        v = c.get_socket_location(head) - a.get_actor_location()
        rot = a.get_actor_rotation()
        r = math.radians(rot.yaw)
        lx = v.x * math.cos(r) + v.y * math.sin(r); ly = -v.x * math.sin(r) + v.y * math.cos(r)
        face = math.degrees(math.atan2(ly, lx))
        yaw = -int(round(face / 90.0)) * 90
    tags.append("Yaw=%d" % yaw)
    a.tags = tags
    key = label.rsplit("_", 1)[0]
    if key not in done: done[key] = [t.split("/")[-1] for t in tags]
for k, v in done.items(): print(k, v)
print("TAGGED", unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level())
