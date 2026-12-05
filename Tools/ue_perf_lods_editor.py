# Editor ke andar (bridge se): bhaari LOD wale pedon mein beech ke bhaari LOD chhod do (screen size se), aur bina LOD wale models (pathar, ghar) ke halke LOD banao.
import json, os
sms = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem); eal = unreal.EditorAssetLibrary
SD = unreal.Paths.project_saved_dir()
paths = sorted(set(g["mesh"] for g in json.load(open(os.path.join(SD, "scatter.json")))["groups"]))
paths += ["/Game/Environment/MudVillage/Meshes/" + n + "/" + n for n in ("SM_Mud_House_A", "SM_Mud_House_B", "SM_Mud_House_C", "SM_Mud_House_D", "SM_Mud_House_E", "SM_Mud_House_F", "SM_Mud_Hut_Round", "SM_Mud_Ruin", "SM_Mud_Wall_6m", "SM_Mud_Gate")]
out = []
for p in paths:
    m = unreal.load_asset(p)
    if not m: continue
    n = m.get_num_lods(); tris = [m.get_num_triangles(i) for i in range(n)]
    if n > 2 and (max(tris[1:-1]) > tris[0] or True) and m.get_name().startswith('SM_CommonHazel'):
        # LOD0 paas, phir seedha sabse halka asli LOD (beech ke bhaari LOD ki range khali)
        # sabse pehla asli (3D) halka LOD: LOD0 jitna ya usse halka, aur 'chapti tasveer' (impostor, <50 tris) nahi
        light = next((i for i in range(1, n) if tris[i] <= tris[0] * 1.05 and tris[i] > 50), n - 1)
        sizes = [1.0] + [0.28] * light + [0.0] * (n - light - 1)          # 0 = kabhi nahi
        sizes = sizes[:n]
        sms.set_lod_screen_sizes(m, sizes); eal.save_loaded_asset(m, False)
        out.append(f"SKIP {p.split('/')[-1]} {tris} -> use LOD{light} below 0.28 {sizes}")
    elif n == 1 and tris[0] > 1500:
        opt = unreal.StaticMeshReductionOptions(); opt.set_editor_property("auto_compute_lod_screen_size", False)
        S = []
        for scr, pct in ((1.0, 1.0), (0.35, 0.4), (0.12, 0.15)):
            s_ = unreal.StaticMeshReductionSettings(); s_.set_editor_property("percent_triangles", pct); s_.set_editor_property("screen_size", scr); S.append(s_)
        opt.set_editor_property("reduction_settings", S)
        sms.set_lods(m, opt); eal.save_loaded_asset(m, False)
        out.append(f"LODS {p.split('/')[-1]} {tris} -> {[m.get_num_triangles(i) for i in range(m.get_num_lods())]}")
print("\n".join(out)); open(os.path.join(SD, "lod_report_editor.txt"), "w").write("\n".join(out))
