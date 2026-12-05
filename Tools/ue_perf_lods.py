# Bina window wale Unreal mein (-run=pythonscript): map par bikhre models ke LOD jaancho; jinka LOD1 bhaari hai ya LOD nahi hain, unke halke LOD banao.
import unreal, json, os
SD = unreal.Paths.project_saved_dir(); DRY = os.environ.get("KR_DRY", "0") == "1"
paths = sorted(set(g["mesh"] for g in json.load(open(os.path.join(SD, "scatter.json")))["groups"]))
paths += ["/Game/Environment/MudVillage/Meshes/" + n + "/" + n for n in ("SM_Mud_House_A", "SM_Mud_House_B", "SM_Mud_House_C", "SM_Mud_House_D", "SM_Mud_House_E", "SM_Mud_House_F", "SM_Mud_Hut_Round", "SM_Mud_Ruin", "SM_Mud_Wall_6m", "SM_Mud_Gate", "SM_Mandir_Main", "SM_Mandir_Torana", "SM_Mandir_Shrine")]
out = []
for p in paths:
    m = unreal.load_asset(p)
    if not m: continue
    tris = [m.get_num_triangles(i) for i in range(m.get_num_lods())]
    bad = len(tris) < 3 or any(t > tris[0] * 0.9 for t in tris[1:-1]) or (len(tris) > 1 and tris[0] > 4000 and tris[1] > tris[0] * 0.75)
    line = f"KR_LOD {p.split('/')[-1]} {tris} {'FIX' if bad and tris[0] > 1500 else 'ok'}"
    if bad and tris[0] > 1500 and not DRY:
        unreal.EditorStaticMeshLibrary.remove_lods(m)
        opt = unreal.EditorScriptingMeshReductionOptions()
        opt.set_editor_property("auto_compute_lod_screen_size", False)
        S = []
        for scr, pct in ((1.0, 1.0), (0.45, 0.45), (0.2, 0.18), (0.07, 0.06)):
            s_ = unreal.EditorScriptingMeshReductionSettings(); s_.set_editor_property("percent_triangles", pct); s_.set_editor_property("screen_size", scr); S.append(s_)
        opt.set_editor_property("reduction_settings", S)
        unreal.EditorStaticMeshLibrary.set_lods(m, opt)
        unreal.EditorAssetLibrary.save_loaded_asset(m, False)
        line += " -> " + str([m.get_num_triangles(i) for i in range(m.get_num_lods())])
    out.append(line); unreal.log(line)
open(os.path.join(SD, "lod_report.txt"), "w").write("\n".join(out))
