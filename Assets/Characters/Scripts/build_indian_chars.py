# Blender (background): MPFB se KAALRAAT ke Indian characters.
#   male   -> kurta + pyjama, kaale baal
#   female -> saree (ghagra + pallu) + blouse, choti (braid), bindi
# Chalao:  blender -b -P build_indian_chars.py -- male|female
# Nikalta hai: Assets/Characters/SK_Indian_<Male|Female>.fbx  (+ Preview/<who>.blend)
# Rig: MPFB "game_engine" (UE4 mannequin jaise naam: pelvis, spine_01, thigh_l ...)
import bpy, bmesh, sys, os, math
from mathutils import Vector, kdtree
from mathutils.bvhtree import BVHTree
from bl_ext.blender_org.mpfb.services.humanservice import HumanService
from bl_ext.blender_org.mpfb.services.targetservice import TargetService

ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else ["male"]
WHO = ARGS[0]; FEMALE = WHO == "female"
OUTFIT = ARGS[1] if len(ARGS) > 1 else "basic"        # basic = BGMI jaisa default (T-shirt + jeans), traditional = kurta / saree
ROOT = "C:/Unreal/Kaalraat/Assets/Characters"
TEX = ROOT + "/Textures"
DATA = os.path.expandvars(r"%APPDATA%/Blender Foundation/Blender/5.3/extensions/.user/blender_org/mpfb/data").replace("\\", "/")

bpy.ops.wm.read_factory_settings(use_empty=True)

# ------------------------------------------------------------------ 1. insaan
macro = TargetService.get_default_macro_info_dict()
macro.update({"gender": 0.0 if FEMALE else 1.0, "age": 0.5, "muscle": 0.5 if FEMALE else 0.58,
              "weight": 0.5, "height": 0.45 if FEMALE else 0.56, "proportions": 0.65, "cupsize": 0.5, "firmness": 0.55})
macro["race"] = {"asian": 0.25, "caucasian": 0.45, "african": 0.30}
body = HumanService.create_human(macro_detail_dict=macro)
body.name = "Body"
rig = HumanService.add_builtin_rig(body, "game_engine")
rig.name = "Armature"; rig.data.name = "Armature"
HumanService.set_character_skin(f"{DATA}/skins/young_asian_male/young_asian_male.mhmat", body, skin_type="GAMEENGINE")

def add(kind, name):
    HumanService.add_mhclo_asset(f"{DATA}/{kind.lower()}/{name}/{name}.mhclo", body, asset_type=kind, subdiv_levels=0, material_type="MAKESKIN")
add("Eyes", "low-poly")
add("Eyebrows", "eyebrow010" if FEMALE else "eyebrow001")
add("Eyelashes", "eyelashes01")
HAIR = "long01" if FEMALE else "short02"
add("Hair", HAIR)
SUIT = None
if OUTFIT == "basic":
    SUIT = "female_casualsuit01" if FEMALE else "male_casualsuit06"
    add("Clothes", SUIT)
    add("Clothes", "shoes01")

def meshes():
    return [o for o in bpy.data.objects if o.type == "MESH"]

# shape keys pakki karo (MPFB targets) aur subdivision hatao
for o in meshes():
    for m in list(o.modifiers):
        if m.type == "SUBSURF": o.modifiers.remove(m)
    if o.data.shape_keys:
        o.shape_key_add(name="Final", from_mix=True)
        final = o.data.shape_keys.key_blocks["Final"]
        cos = [final.data[i].co.copy() for i in range(len(o.data.vertices))]
        o.shape_key_clear()
        for i, v in enumerate(o.data.vertices): v.co = cos[i]

# body: helper geometry (kapdon ke fitting wale) hata do
for m in list(body.modifiers):
    if m.type == "MASK" and m.vertex_group == "body": body.modifiers.remove(m)
KEEP_GROUPS = set(m.vertex_group for m in body.modifiers if m.type == "MASK")
vg_body = body.vertex_groups.get("body")
bm = bmesh.new(); bm.from_mesh(body.data)
dl = bm.verts.layers.deform.active
bad = [v for v in bm.verts if not (dl and vg_body.index in v[dl] and v[dl][vg_body.index] > 0.0)]
bmesh.ops.delete(bm, geom=bad, context="VERTS")
bm.to_mesh(body.data); bm.free()
# sirf haddiyon wale vertex groups rakho
bones = set(b.name for b in rig.data.bones)
for g in list(body.vertex_groups):
    if g.name not in bones and g.name not in KEEP_GROUPS: body.vertex_groups.remove(g)

def bone_head(n): return rig.matrix_world @ rig.data.bones[n].head_local
def bone_tail(n): return rig.matrix_world @ rig.data.bones[n].tail_local

# ------------------------------------------------------------------ 2. materials (UE ke liye simple Principled)
def mat(name, color=(0.8, 0.8, 0.8), image=None, rough=0.7, metal=0.0, alpha=False, sheen=0.0):
    m = bpy.data.materials.new(name); m.use_nodes = True
    nt = m.node_tree; p = nt.nodes.get("Principled BSDF")
    p.inputs["Base Color"].default_value = (*color, 1.0)
    p.inputs["Roughness"].default_value = rough
    p.inputs["Metallic"].default_value = metal
    if image:
        t = nt.nodes.new("ShaderNodeTexImage"); t.image = bpy.data.images.load(image)
        nt.links.new(t.outputs["Color"], p.inputs["Base Color"])
        if alpha:
            nt.links.new(t.outputs["Alpha"], p.inputs["Alpha"])
            try: m.surface_render_method = "BLENDED"
            except Exception: pass
    return m

def set_mat(o, m):
    o.data.materials.clear(); o.data.materials.append(m)

def first_png(folder):
    try:
        f = [x for x in os.listdir(folder) if x.endswith(".png") and "normal" not in x and "_ao" not in x]
        f.sort(key=lambda x: 0 if "diffuse" in x else 1)
        return f"{folder}/{f[0]}" if f else None
    except FileNotFoundError:
        return None

set_mat(body, mat("M_Skin", image=f"{TEX}/T_Skin_Indian{'Female' if FEMALE else 'Male'}.png", rough=0.55))
for o in meshes():
    n = o.name.lower()
    if "low-poly" in n: set_mat(o, mat("M_Eyes", image=f"{DATA}/eyes/materials/brown_eye.png", rough=0.2))
    elif "eyebrow" in n: set_mat(o, mat("M_Brows", color=(0.02, 0.015, 0.01), image=first_png(f"{DATA}/eyebrows/{n.split('.')[-1]}"), alpha=True))
    elif "eyelash" in n: set_mat(o, mat("M_Lashes", color=(0.01, 0.01, 0.01), image=first_png(f"{DATA}/eyelashes/eyelashes01"), alpha=True))
    elif HAIR in n: set_mat(o, mat("M_Hair", image=f"{TEX}/T_Hair_{HAIR}.png", rough=0.45, alpha=True))
    elif SUIT and SUIT in n: set_mat(o, mat("M_Outfit", image=first_png(f"{DATA}/clothes/{SUIT}"), rough=0.8))
    elif "shoes01" in n: set_mat(o, mat("M_Shoes", image=first_png(f"{DATA}/clothes/shoes01"), rough=0.6))

# ------------------------------------------------------------------ 3. body ka data: dominant haddi, normals
me = body.data
dom = []
for v in me.vertices:
    best, bw = None, 0.0
    for ge in v.groups:
        if ge.weight > bw: best, bw = body.vertex_groups[ge.group].name, ge.weight
    dom.append(best or "")
co = [v.co.copy() for v in me.vertices]
nrm = [v.normal.copy() for v in me.vertices]
weights = [{body.vertex_groups[g.group].name: g.weight for g in v.groups} for v in me.vertices]
kd = kdtree.KDTree(len(co))
for i, c in enumerate(co): kd.insert(c, i)
kd.balance()
bm = bmesh.new(); bm.from_mesh(me); bvh = BVHTree.FromBMesh(bm); bm.free()

Z_ANKLE = bone_head("foot_l").z + 0.04
Z_KNEE = bone_head("calf_l").z
Z_HIP = bone_head("thigh_l").z
Z_WAIST = bone_head("spine_01").z
Z_CHEST = bone_head("spine_03").z
Z_NECK = bone_head("neck_01").z
SIDE_L = 1.0 if bone_head("thigh_l").x > 0 else -1.0       # character ka left kis taraf (x)
print("LEVELS ankle %.2f knee %.2f hip %.2f waist %.2f chest %.2f sideL %d" % (Z_ANKLE, Z_KNEE, Z_HIP, Z_WAIST, Z_CHEST, SIDE_L))

def new_obj(name, verts, faces, vweights, material_list, mat_index=None):
    m = bpy.data.meshes.new(name); m.from_pydata([tuple(v) for v in verts], [], faces); m.update()
    o = bpy.data.objects.new(name, m); bpy.context.scene.collection.objects.link(o)
    for ml in material_list: m.materials.append(ml)
    if mat_index:
        for pi, mi in enumerate(mat_index): m.polygons[pi].material_index = mi
    for p in m.polygons: p.use_smooth = True
    for i, wd in enumerate(vweights):
        tot = sum(wd.values()) or 1.0
        for bn, w in wd.items():
            if w <= 0.0: continue
            g = o.vertex_groups.get(bn) or o.vertex_groups.new(name=bn)
            g.add([i], w / tot, "REPLACE")
    o.parent = rig
    mod = o.modifiers.new("Armature", "ARMATURE"); mod.object = rig
    return o

NEIGH = {}
for _p in me.polygons:
    for _v in _p.vertices: NEIGH.setdefault(_v, set()).update(_p.vertices)

def shell(name, sel, offset_fn, material, neck_cut=None):
    """Body ke chune hue vertices ka phula hua copy (weights saath). neck_cut: gale ka kinara seedha karo."""
    idx = {}
    verts, vw = [], []
    for i in range(len(co)):
        if sel(i):
            idx[i] = len(verts); verts.append(co[i] + nrm[i] * offset_fn(i)); vw.append(weights[i])
    if neck_cut:
        for i, j in idx.items():
            if co[i].z > Z_CHEST - 0.1 and any(n not in idx for n in NEIGH.get(i, ())):
                zc = neck_cut(co[i].x, co[i].y)
                if zc > verts[j].z and zc - verts[j].z < 0.04: verts[j].z = zc
    faces = [[idx[v] for v in p.vertices] for p in me.polygons if all(v in idx for v in p.vertices)]
    return new_obj(name, verts, faces, vw, [material]), set(idx.keys())

def tube(name, z_top, z_bot, rows, segs, radius_fn, weight_fn, materials, mat_fn=None):
    """Ghagra / kurte ka ghera: ellipse rings upar se neeche."""
    verts, vw, faces, mi = [], [], [], []
    for r in range(rows + 1):
        t = r / rows; z = z_top + (z_bot - z_top) * t
        for s in range(segs):
            a = 2 * math.pi * s / segs
            rx, ry, cx, cy = radius_fn(z, t, a)
            verts.append(Vector((cx + rx * math.cos(a), cy + ry * math.sin(a), z))); vw.append(weight_fn(t, a, verts[-1]))
    for r in range(rows):
        for s in range(segs):
            a0 = r * segs + s; a1 = r * segs + (s + 1) % segs
            faces.append([a0, a0 + segs, a1 + segs, a1]); mi.append(mat_fn(r, s) if mat_fn else 0)
    return new_obj(name, verts, faces, vw, materials, mi)

CORE = {"pelvis", "spine_01", "spine_02", "thigh_l", "thigh_r"}
def band_extent(z0, z1, pred=lambda i: dom[i] in CORE):
    pts = [c for i, c in enumerate(co) if z0 <= c.z <= z1 and pred(i)]
    return (min(p.x for p in pts), max(p.x for p in pts), min(p.y for p in pts), max(p.y for p in pts))

def skirt_weights(t_start):
    def fn(t, a, p):
        k = (t - t_start) / max(1e-3, 1 - t_start)
        wt = min(0.85, 0.15 + 0.75 * k) if t > t_start else 0.0
        s_l = min(1.0, max(0.0, 0.5 + 0.5 * (p.x * SIDE_L) / 0.12))
        return {"pelvis": 1.0 - wt, "thigh_l": wt * s_l, "thigh_r": wt * (1 - s_l)}
    return fn

TORSO = {"pelvis", "spine_01", "spine_02", "spine_03", "clavicle_l", "clavicle_r", "upperarm_l", "upperarm_r", "lowerarm_l", "lowerarm_r"}
LEGS = {"thigh_l", "thigh_r", "calf_l", "calf_r"}
covered = set()

if OUTFIT == "basic":
    pass
elif not FEMALE:
    # ---------------- KURTA (off-white khaadi) + PYJAMA
    M_K = mat("M_Kurta", color=(0.62, 0.58, 0.48), rough=0.9)
    M_KB = mat("M_KurtaTrim", color=(0.45, 0.30, 0.12), rough=0.8)
    M_P = mat("M_Pyjama", color=(0.70, 0.69, 0.64), rough=0.9)
    def kcut(x, y):
        front = min(1.0, max(0.0, (-y - 0.0) / 0.04))
        return Z_NECK - 0.012 - 0.07 * front * max(0.0, 1.0 - abs(x) / 0.03)
    top, s1 = shell("Kurta_Top", lambda i: dom[i] in TORSO and Z_HIP - 0.05 < co[i].z < kcut(co[i].x, co[i].y),
                    lambda i: 0.016 if dom[i].startswith(("upper", "lower")) else 0.013, M_K, neck_cut=kcut)
    covered |= s1
    x0, x1, y0, y1 = band_extent(Z_HIP - 0.02, Z_HIP + 0.04)
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    def k_rad(z, t, a):
        return ((x1 - x0) / 2 + 0.035 + 0.05 * t, (y1 - y0) / 2 + 0.04 + 0.04 * t, cx, cy)
    tube("Kurta_Skirt", Z_HIP + 0.08, Z_KNEE - 0.06, 8, 32, k_rad, skirt_weights(0.15), [M_K, M_KB],
         mat_fn=lambda r, s: 1 if r == 7 else 0)
    pj, s2 = shell("Pyjama", lambda i: (dom[i] in LEGS or (dom[i] == "pelvis" and co[i].z < Z_HIP + 0.03)) and co[i].z > Z_ANKLE,
                   lambda i: 0.012 + 0.012 * max(0.0, (Z_KNEE - co[i].z) / max(0.01, Z_KNEE - Z_ANKLE)), M_P)
    covered |= s2
if OUTFIT != "basic" and FEMALE:
    # ---------------- SAREE: blouse + ghagra (pleats) + pallu, sunehri border
    M_S = mat("M_Saree", color=(0.20, 0.004, 0.012), rough=0.55)
    M_G = mat("M_SareeGold", color=(0.65, 0.42, 0.08), rough=0.35, metal=0.7)
    M_B = mat("M_Blouse", color=(0.03, 0.12, 0.06), rough=0.6)
    def bcut(x, y):
        front = min(1.0, max(0.0, (-y - 0.0) / 0.04))
        return Z_NECK - 0.02 - 0.08 * front * max(0.0, 1.0 - (x / 0.075) ** 2)
    def blouse_sel(i):
        d = dom[i]
        if co[i].z > bcut(co[i].x, co[i].y): return False   # gala (aage U)
        if d in ("spine_03", "clavicle_l", "clavicle_r"): return co[i].z > Z_CHEST - 0.05
        if d == "spine_02": return co[i].z > Z_CHEST - 0.05
        if d in ("upperarm_l", "upperarm_r"): return (co[i] - bone_head(d)).length < 0.14
        return False
    bl, s1 = shell("Blouse", blouse_sel, lambda i: 0.006, M_B, neck_cut=bcut)
    covered |= s1
    x0, x1, y0, y1 = band_extent(Z_HIP - 0.05, Z_HIP + 0.05)
    wx0, wx1, wy0, wy1 = band_extent(Z_WAIST - 0.02, Z_WAIST + 0.02)
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    Z_TOP = Z_WAIST + 0.02
    HIP_T = (Z_TOP - (Z_HIP - 0.05)) / (Z_TOP - 0.025)
    def s_rad(z, t, a):
        if t < HIP_T:
            k = t / HIP_T
            rx = (wx1 - wx0) / 2 * (1 - k) + (x1 - x0) / 2 * k + 0.02
            ry = (wy1 - wy0) / 2 * (1 - k) + (y1 - y0) / 2 * k + 0.025
        else:
            k = (t - HIP_T) / (1 - HIP_T)
            rx = (x1 - x0) / 2 + 0.02 + 0.10 * k
            ry = (y1 - y0) / 2 + 0.025 + 0.09 * k
        front = max(0.0, math.cos(a + math.pi / 2))          # a = -90deg => -Y => aage
        pleat = 0.012 * front * (0.4 + t) * (0.5 + 0.5 * math.sin(a * 22))
        return (rx + pleat, ry + pleat, cx, cy)
    ROWS = 14
    tube("Saree_Skirt", Z_TOP, 0.025, ROWS, 48, s_rad, skirt_weights(0.25), [M_S, M_G],
         mat_fn=lambda r, s: 1 if r >= ROWS - 1 or r == 0 else 0)
    covered |= set(i for i in range(len(co)) if (dom[i] in LEGS or dom[i] == "pelvis") and Z_ANKLE - 0.02 < co[i].z < Z_TOP)

    # pallu: daayein kulhe (aage) se baayein kandhe par, phir peeche kamar tak
    sh = bone_head("clavicle_l").lerp(bone_tail("clavicle_l"), 0.9)
    path = [Vector((-SIDE_L * 0.13, cy - 0.3, Z_WAIST)), Vector((-SIDE_L * 0.02, cy - 0.3, Z_CHEST - 0.05)),
            Vector((SIDE_L * 0.10, cy - 0.3, Z_CHEST + 0.12)), Vector((sh.x, sh.y - 0.05, sh.z + 0.05)),
            Vector((sh.x, sh.y + 0.08, sh.z + 0.04)), Vector((SIDE_L * 0.10, cy + 0.3, Z_CHEST)),
            Vector((SIDE_L * 0.08, cy + 0.3, Z_WAIST - 0.15))]
    def sample(t):
        n = len(path) - 1; f = min(n - 1e-6, t * n); i = int(f); u = f - i
        return path[i].lerp(path[i + 1], u)
    N, A = 40, 5
    verts, vw, faces, mi = [], [], [], []
    for r in range(N + 1):
        t = r / N
        loc, nn, _, _ = bvh.find_nearest(sample(t))
        tang = (sample(min(1, t + 0.01)) - sample(max(0, t - 0.01))).normalized()
        side = tang.cross(nn).normalized()
        width = 0.26 if (t < 0.4 or t > 0.7) else 0.15
        for a in range(A):
            l2, n2, _, _ = bvh.find_nearest(loc + side * width * (a / (A - 1) - 0.5))
            verts.append(l2 + n2 * 0.028)
            _, ni, _ = kd.find(l2); vw.append(dict(weights[ni]))
    for r in range(N):
        for a in range(A - 1):
            i0 = r * A + a; faces.append([i0, i0 + 1, i0 + A + 1, i0 + A])
            mi.append(1 if a == 0 or a == A - 2 else 0)
    new_obj("Saree_Pallu", verts, faces, vw, [M_S, M_G], mi)

    # bindi (maathe par chhota laal gol)
    head_verts = [i for i in range(len(co)) if dom[i] == "head" and abs(co[i].x) < 0.012]
    top_z = max(co[i].z for i in head_verts)
    band = [i for i in head_verts if abs(co[i].z - (top_z - 0.085)) < 0.015]
    fi = min(band, key=lambda i: co[i].y)
    c0 = co[fi] + Vector((0, -0.002, 0))
    bv = [c0 + Vector((0.0045 * math.cos(2 * math.pi * k / 10), 0, 0.0045 * math.sin(2 * math.pi * k / 10))) for k in range(10)]
    new_obj("Bindi", [c0] + bv, [[0, 1 + (k + 1) % 10, 1 + k] for k in range(10)], [{"head": 1.0}] * 11,
            [mat("M_Bindi", color=(0.6, 0.0, 0.02), rough=0.3)])

# kapdon ke neeche ki body hata do (andar se jhaankna band) - kinare ki ek line chhod kar
nb = {}
for p in me.polygons:
    for v in p.vertices: nb.setdefault(v, set()).update(p.vertices)
inner = set(i for i in covered if nb.get(i) and nb[i] <= covered)
bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table()
dead = [f for f in bm.faces if all(v.index in inner for v in f.verts)]
bmesh.ops.delete(bm, geom=dead, context="FACES_ONLY")
bm.to_mesh(me); bm.free()

# ------------------------------------------------------------------ 4. save + export
bpy.ops.wm.save_as_mainfile(filepath=f"{ROOT}/Preview/{WHO}.blend")
bpy.ops.object.select_all(action="DESELECT")
for o in bpy.data.objects:
    if o.type in ("MESH", "ARMATURE"): o.select_set(True)
bpy.context.view_layer.objects.active = rig
name = "SK_Indian_" + ("Female" if FEMALE else "Male")
bpy.ops.export_scene.fbx(filepath=f"{ROOT}/{name}.fbx", use_selection=True, object_types={"ARMATURE", "MESH"},
                         add_leaf_bones=False, bake_anim=False, mesh_smooth_type="FACE", use_armature_deform_only=True,
                         path_mode="COPY", embed_textures=False)
print("BUILD_OK", name, [o.name for o in bpy.data.objects])
