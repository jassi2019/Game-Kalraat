# blender -b file.blend -P render_preview.py -- out.png
import bpy, sys, math
from mathutils import Vector
out = sys.argv[sys.argv.index("--") + 1]
sc = bpy.context.scene
for o in list(bpy.data.objects):
    if o.type in ("CAMERA", "LIGHT"): bpy.data.objects.remove(o)
cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam")); sc.collection.objects.link(cam)
cam.data.lens = 50
def look(obj, target):
    d = Vector(target) - obj.location; obj.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
for i, (n, e) in enumerate([("key", 900), ("fill", 300), ("rim", 600)]):
    L = bpy.data.objects.new(n, bpy.data.lights.new(n, "AREA")); L.data.energy = e; L.data.size = 2
    L.location = [(2.5, -3, 3), (-3, -2, 1.5), (0, 3, 3)][i]; look(L, (0, 0, 1)); sc.collection.objects.link(L)
sc.world = sc.world or bpy.data.worlds.new("W"); sc.world.color = (0.05, 0.05, 0.06)
sc.render.engine = "BLENDER_EEVEE" if "BLENDER_EEVEE" in [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties["engine"].enum_items] else "BLENDER_EEVEE_NEXT"
sc.render.resolution_x, sc.render.resolution_y = 700, 900
sc.camera = cam
shots = [((0, -4.6, 1.0), (0, 0, 0.9)), ((2.6, -3.6, 1.1), (0, 0, 0.9)), ((0, -1.3, 1.62), (0, 0, 1.6))]
for i, (p, t) in enumerate(shots):
    cam.location = p; look(cam, t); sc.render.filepath = out.replace(".png", f"_{i}.png"); bpy.ops.render.render(write_still=True)
print("RENDER_OK")
