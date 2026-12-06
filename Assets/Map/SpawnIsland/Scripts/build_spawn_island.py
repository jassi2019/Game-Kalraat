# KAALRAAT - "Pratiksha Tapu" (match se pehle ka spawn island) ka zameen-mesh.
# Chalao: blender -b --factory-startup -P build_spawn_island.py -- <out_dir>
# Origin = samundar ki satah (UE mein Z -400 par rakho). Meter units (UE import x100).
# Material slots: MI_Mud_Wall_MudDark (upar mitti), MI_Mud_Plinth (ret/beach), MI_Mud_Stone (paani ke neeche/chattan)
import bpy, bmesh, math, os, sys, random

out = sys.argv[sys.argv.index("--") + 1] if "--" in sys.argv else os.path.dirname(__file__)
os.makedirs(out, exist_ok=True)
random.seed(7)

bpy.ops.wm.read_factory_settings(use_empty=True)
me = bpy.data.meshes.new("SM_KR_SpawnIsland")
ob = bpy.data.objects.new("SM_KR_SpawnIsland", me)
bpy.context.scene.collection.objects.link(ob)
for n in ("MI_Mud_Wall_MudDark", "MI_Mud_Plinth", "MI_Mud_Stone"):
    me.materials.append(bpy.data.materials.new(n))

SEG = 128          # gol tukde
RINGS = 40
R0 = 82.0          # ausat kinara (m)


def edge_radius(a):
    # tedha-medha kinara
    return R0 * (1.0 + 0.10 * math.sin(3 * a + 0.4) + 0.06 * math.sin(5 * a + 1.7) + 0.03 * math.sin(11 * a))


def height(t, a):
    # t = 0 (beech) .. 1 (kinara) .. 1.35 (paani ke andar)
    bump = 0.35 * math.sin(2 * a) * math.cos(t * 3.0) + 0.25 * math.sin(7 * a + t * 5)
    if t < 0.62:
        return 4.2 + bump * (1 - t)                              # upar ka maidaan
    if t < 0.80:
        k = (t - 0.62) / 0.18
        return 4.2 + bump * 0.4 - k * k * (3.0 - 2.0 * k) * 3.6  # dhalaan
    if t < 1.0:
        k = (t - 0.80) / 0.20
        return 0.6 - k * 1.4                                     # ret (beach) paani tak
    k = min((t - 1.0) / 0.35, 1.0)
    return -0.8 - k * 6.0                                        # paani ke neeche


bm = bmesh.new()
uv = bm.loops.layers.uv.new("UVMap")
centre = bm.verts.new((0, 0, height(0, 0)))
rings = []
for r in range(1, RINGS + 1):
    t = 1.35 * (r / RINGS) ** 0.85
    row = []
    for s in range(SEG):
        a = 2 * math.pi * s / SEG
        rad = edge_radius(a) * t
        row.append(bm.verts.new((rad * math.cos(a), rad * math.sin(a), height(t, a))))
    rings.append((t, row))


def mat_for(t):
    return 0 if t < 0.74 else (1 if t < 1.02 else 2)


for s in range(SEG):
    s2 = (s + 1) % SEG
    f = bm.faces.new((centre, rings[0][1][s], rings[0][1][s2]))
    f.material_index = 0
for r in range(RINGS - 1):
    t0, a = rings[r]
    t1, b = rings[r + 1]
    for s in range(SEG):
        s2 = (s + 1) % SEG
        f = bm.faces.new((a[s], b[s], b[s2], a[s2]))
        f.material_index = mat_for((t0 + t1) * 0.5)

for f in bm.faces:
    for l in f.loops:
        l[uv].uv = (l.vert.co.x / 4.0, l.vert.co.y / 4.0)
bm.normal_update()
for f in bm.faces:
    if f.normal.z < 0:
        f.normal_flip()
bm.to_mesh(me)
bm.free()
for p in me.polygons:
    p.use_smooth = True

path = os.path.join(out, "SM_KR_SpawnIsland.fbx")
bpy.ops.export_scene.fbx(filepath=path, use_selection=False, apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                         mesh_smooth_type="FACE", add_leaf_bones=False, bake_space_transform=True, object_types={"MESH"})
print("SPAWN_ISLAND_OK", path)
