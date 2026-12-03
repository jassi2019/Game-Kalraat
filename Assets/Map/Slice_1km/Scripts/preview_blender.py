import bpy, bmesh, numpy as np, math, json, sys
M=r"C:/Unreal/Kaalraat/Assets/Map/Slice_1km"; O=sys.argv[sys.argv.index('--')+1]
for o in list(bpy.data.objects): bpy.data.objects.remove(o, do_unlink=True)
h=np.load(M+"/height_m.npy"); meta=json.load(open(M+"/Slice_1km_Layout.json"))
S=3; hs=h[::S,::S]; n=hs.shape[0]; half=(h.shape[0]//2)
xs=np.arange(n)*S-half
verts=[(float(x),float(-y),float(hs[j,i])) for j,y in enumerate(xs) for i,x in enumerate(xs)]   # flip Y so UE +Y(south) is down in Blender view
faces=[(j*n+i,j*n+i+1,(j+1)*n+i+1,(j+1)*n+i) for j in range(n-1) for i in range(n-1)]
me=bpy.data.meshes.new("T"); me.from_pydata(verts,[],faces); me.update()
uv=me.uv_layers.new()
for p in me.polygons:
    for li in p.loop_indices:
        vi=me.loops[li].vertex_index; i=vi%n; j=vi//n; uv.data[li].uv=(i/(n-1),1-j/(n-1))
t=bpy.data.objects.new("Terrain",me); bpy.context.scene.collection.objects.link(t)
for p in me.polygons: p.use_smooth=True
mt=bpy.data.materials.new("T"); mt.use_nodes=True; nt=mt.node_tree; b=nt.nodes['Principled BSDF']
ti=nt.nodes.new('ShaderNodeTexImage'); ti.image=bpy.data.images.load(O+"/color.png"); nt.links.new(ti.outputs[0],b.inputs['Base Color']); b.inputs['Roughness'].default_value=0.95
me.materials.append(mt)
# water
bpy.ops.mesh.primitive_plane_add(size=1010,location=(0,0,meta['water_level_cm']/100)); w=bpy.context.active_object
wm=bpy.data.materials.new("W"); wm.use_nodes=True; wb=wm.node_tree.nodes['Principled BSDF']; wb.inputs['Base Color'].default_value=(0.04,0.08,0.07,1); wb.inputs['Roughness'].default_value=0.05
w.data.materials.append(wm)
def H(x,y): 
    i=int(np.clip(x+half,0,h.shape[0]-1)); j=int(np.clip(y+half,0,h.shape[0]-1)); return float(h[j,i])
def box(x,y,sx,sy,sz,col,rot=0,z=None):
    zz=H(x,y) if z is None else z
    bpy.ops.mesh.primitive_cube_add(size=1,location=(x,-y,zz+sz/2),rotation=(0,0,rot)); o=bpy.context.active_object; o.scale=(sx,sy,sz)
    m=bpy.data.materials.new("m"); m.use_nodes=True; m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=col+(1,); o.data.materials.append(m); return o
rng=np.random.default_rng(3)
# village houses (12) around Purana Gaon
gx,gy=-200,0
for k in range(12):
    a=rng.random()*6.28; r=15+rng.random()*55
    x,y=gx+r*math.cos(a),gy+r*math.sin(a)
    box(x,y,8+rng.random()*6,7+rng.random()*5,4+rng.random()*3,(0.45,0.36,0.27),rot=rng.random()*1.2)
box(gx,gy,3,3,1,(0.3,0.3,0.3))  # well
# temple on Mandir Hill
mx,my=300,-250
box(mx,my,14,18,8,(0.62,0.55,0.45),z=25); box(mx,my,8,8,10,(0.62,0.55,0.45),z=33)
bpy.ops.mesh.primitive_cone_add(radius1=5,depth=9,location=(mx,-my,47.5)); 
box(mx,my+20,6,6,3,(0.55,0.5,0.42),z=25)
# ghat steps
ex,ey=250,200
for s in range(6): box(ex+5,ey+8+s*2.2,18,2.2,0.5,(0.55,0.52,0.47),z=-1-s*0.55)
# trees in forest
F=np.asarray(bpy.data.images.load(M+"/Layers/Slice_1km_Forest.png").pixels[:]).reshape(h.shape[0],h.shape[1],-1)[::-1,:,0]
bpy.ops.mesh.primitive_cone_add(radius1=3.5,depth=12,vertices=7); tree=bpy.context.active_object; tree.location=(0,0,-500)
tm=bpy.data.materials.new("tree"); tm.use_nodes=True; tm.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(0.03,0.09,0.03,1); tree.data.materials.append(tm)
pts=[]
for _ in range(16000):
    x,y=rng.uniform(-500,500,2)
    i=int(x+half); j=int(y+half)
    if rng.random()<F[j,i]*1.3 and H(x,y)>-3: pts.append((x,-y,H(x,y)+5))
pm=bpy.data.meshes.new("pts"); pm.from_pydata(pts,[],[]); po=bpy.data.objects.new("pts",pm); bpy.context.scene.collection.objects.link(po)
po.instance_type='VERTS'; tree.parent=po; tree.location=(0,0,0)
print("trees",len(pts))
sc=bpy.context.scene
for eng in ('BLENDER_EEVEE','BLENDER_EEVEE_NEXT'):
    try: sc.render.engine=eng; break
    except Exception: pass
wd=bpy.data.worlds.new('w'); wd.use_nodes=True; wd.node_tree.nodes['Background'].inputs[0].default_value=(0.35,0.4,0.45,1); wd.node_tree.nodes['Background'].inputs[1].default_value=0.6; sc.world=wd
sun=bpy.data.objects.new('sun',bpy.data.lights.new('sun','SUN')); sun.data.energy=3.5; sun.data.color=(1,0.85,0.7); sun.rotation_euler=(math.radians(55),0,math.radians(-40)); sc.collection.objects.link(sun)
cam=bpy.data.objects.new('C',bpy.data.cameras.new('C')); sc.collection.objects.link(cam); sc.camera=cam; cam.data.clip_end=5000
sc.render.resolution_x=1600; sc.render.resolution_y=900
for nm,loc,rot,lens in [('aerial',(-560,-600,300),(62,0,-38),28),('village',(-310,-90,40),(80,0,-70),28),('temple',(140,-60,30),(80,0,-120),30)]:
    cam.location=loc; cam.rotation_euler=[math.radians(v) for v in rot]; cam.data.lens=lens
    sc.render.filepath=O+"/map_%s.png"%nm; bpy.ops.render.render(write_still=True)
cam.data.type='ORTHO'; cam.data.ortho_scale=1010; cam.location=(0,0,500); cam.rotation_euler=(0,0,0); sc.render.resolution_x=1200; sc.render.resolution_y=1200
sc.render.filepath=O+"/map_top.png"; bpy.ops.render.render(write_still=True)
