# Editor ke andar (bridge se) chalta hai: Saved/scatter.json padh kar ek actor "KR_Scatter" banata hai
# jisme har mesh ke liye ek instanced component hota hai.
import json, os
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
sds = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
BFL = unreal.SubobjectDataBlueprintFunctionLibrary
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith("KR_Scatter"): eas.destroy_actor(a)
data = json.load(open(os.path.join(unreal.Paths.project_saved_dir(), "scatter.json")))
actors = {}
n_total = 0
for g in data["groups"]:
    mesh = unreal.load_asset(g["mesh"])
    if not mesh: print("MISSING", g["mesh"]); continue
    if not g["inst"]: continue
    act = actors.get(g["group"])
    if not act:
        act = eas.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0)); act.set_actor_label("KR_Scatter_" + g["group"])
        act.set_folder_path("Scatter"); actors[g["group"]] = act
        act.root_component.set_mobility(unreal.ComponentMobility.STATIC)   # warna Play par "not static" warning aati hai
    root = sds.k2_gather_subobject_data_for_instance(act)[0]
    p = unreal.AddNewSubobjectParams(); p.set_editor_property("parent_handle", root)
    p.set_editor_property("new_class", unreal.HierarchicalInstancedStaticMeshComponent)
    h, fail = sds.add_new_subobject(p)
    c = BFL.get_object(BFL.get_data(h))
    c.set_static_mesh(mesh)
    c.set_mobility(unreal.ComponentMobility.STATIC)
    c.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS if g["collide"] else unreal.CollisionEnabled.NO_COLLISION)
    if g["cull"]: c.set_cull_distances(int(g["cull"] * 0.7), int(g["cull"]))
    c.set_cast_shadow(g["group"] in ("trees_big", "trees_forest", "crags"))        # sirf bade pedon/chattanon ki chhaya (lag fix)
    xf = [unreal.Transform(unreal.Vector(x, y, z), unreal.Rotator(roll=0, pitch=0, yaw=yaw), unreal.Vector(s, s, s)) for x, y, z, yaw, s in g["inst"]]
    c.add_instances(xf, False, True)
    n_total += len(xf)
print("instances", n_total, "actors", len(actors))
