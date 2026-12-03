import bpy, bmesh, os, math, sys
from mathutils import Vector, Matrix
B='bl_ext.blender_org.mpfb.services.'
def mod(n): return __import__(B+n, fromlist=['x'])
HS=mod('humanservice').HumanService
U=r"C:\Users\DELL\AppData\Roaming\Blender Foundation\Blender\5.3\extensions\.user\blender_org\mpfb\data"
OUT=r"C:\Unreal\Kaalraat\Assets\Characters\Survivor"; TX=os.path.join(OUT,"Textures")
RENDER=sys.argv[sys.argv.index('--')+1]
def P(*a): return os.path.join(U,*a)
for o in list(bpy.data.objects): bpy.data.objects.remove(o, do_unlink=True)
macro={'gender':1.0,'age':0.62,'muscle':0.68,'weight':0.42,'proportions':0.6,'height':0.55,'cupsize':0.5,'firmness':0.5,
       'race':{'asian':0.30,'caucasian':0.45,'african':0.25}}
h=HS.create_human(macro_detail_dict=macro); h.name="Survivor_Body"
rig=HS.add_builtin_rig(h,'game_engine'); 
rig=rig or h.parent
rig.name="Survivor_Rig"
HS.set_character_skin(P('skins','young_caucasian_male','young_caucasian_male.mhmat'), h)
for typ,f in [('Eyes','eyes/high-poly/high-poly.mhclo'),('Eyebrows','eyebrows/eyebrow006/eyebrow006.mhclo'),
              ('Eyelashes','eyelashes/eyelashes02/eyelashes02.mhclo'),('Hair','hair/short01/short01.mhclo'),
              ('Clothes','clothes/male_casualsuit05/male_casualsuit05.mhclo'),('Clothes','clothes/shoes05/shoes05.mhclo')]:
    HS.add_mhclo_asset(P(*f.split('/')), h, asset_type=typ)
# swap textures
swap={'young_lightskinned_male_diffuse':'T_Survivor_Skin_BC.png','male_casualsuit05_diffuse':'T_Survivor_Outfit_BC.png',
      'shoes05_diffuse':'T_Survivor_Shoes_BC.png','short02_diffuse':'T_Survivor_Hair_BC.png'}
for im in bpy.data.images:
    for k,v in swap.items():
        if im.name.startswith(k): im.filepath=os.path.join(TX,v); im.reload(); im.name=v[:-4]
# skin tone mix-in off
for m in bpy.data.materials:
    if m.node_tree:
        for n in m.node_tree.nodes:
            if n.type=='GROUP' and 'colorMixInStrength' in n.inputs: n.inputs['colorMixInStrength'].default_value=0.0
# ---- Gamchha (scarf) ----
bones=[b.name for b in rig.data.bones]
nb='neck_01'; sp='spine_03'
neck=rig.matrix_world @ rig.data.bones[nb].head_local
jk=next(o for o in bpy.data.objects if 'casualsuit05' in o.name and o.type=='MESH')
dg=bpy.context.evaluated_depsgraph_get(); jm=jk.evaluated_get(dg).to_mesh()
def front_y(z,x=0.0,tol=0.03):
    ys=[(jk.matrix_world@v.co).y for v in jm.vertices if abs((jk.matrix_world@v.co).z-z)<tol and abs((jk.matrix_world@v.co).x-x)<0.04]
    return min(ys) if ys else neck.y-0.15
parts=[]
def loop(zoff,tilt,rx,ry,th,seed):
    bpy.ops.mesh.primitive_torus_add(major_radius=1, minor_radius=th, major_segments=56, minor_segments=10)
    o=bpy.context.active_object; o.scale=(rx,ry,0.55*rx); o.rotation_euler=(math.radians(tilt),0,0)
    o.location=neck+Vector((0,-0.01,zoff))
    bpy.ops.object.transform_apply(location=False,rotation=True,scale=True)
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.transform.vertex_random(offset=0.003, seed=seed); bpy.ops.object.mode_set(mode='OBJECT')
    parts.append(o)
loop(-0.045,-22,0.090,0.088,0.28,1)
loop(-0.020,-14,0.080,0.078,0.26,2)
# hanging end over jacket, left chest
def tail(x,len_,wid,seed):
    bpy.ops.mesh.primitive_grid_add(x_subdivisions=4, y_subdivisions=14, size=1)
    t=bpy.context.active_object
    ztop=neck.z-0.07
    for v in t.data.vertices:
        u=v.co.x+0.5; w=v.co.y+0.5            # u across, w down (0 top .. 1 bottom)
        z=ztop - w*len_
        xx=x + (u-0.5)*wid*(1+0.25*w)
        yy=front_y(z,xx)-0.012 - 0.006*math.sin(w*9+seed)
        v.co=Vector((xx,yy,z))
    t.location=(0,0,0)
    s_=t.modifiers.new('s','SOLIDIFY'); s_.thickness=0.005; s_.offset=1
    bpy.context.view_layer.objects.active=t; bpy.ops.object.modifier_apply(modifier='s')
    parts.append(t)
tail(0.055,0.30,0.075,0.0)
tail(0.085,0.22,0.06,1.7)
bpy.ops.object.select_all(action='DESELECT')
for o in parts: o.select_set(True)
bpy.context.view_layer.objects.active=parts[0]; bpy.ops.object.join(); g=bpy.context.active_object; g.name="Survivor_Gamchha"
bpy.ops.object.shade_smooth()
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.cube_project(cube_size=0.6); bpy.ops.object.mode_set(mode='OBJECT')
gm=bpy.data.materials.new("M_Gamchha"); gm.use_nodes=True; nt=gm.node_tree; bs=nt.nodes['Principled BSDF']
ti=nt.nodes.new('ShaderNodeTexImage'); ti.image=bpy.data.images.load(os.path.join(TX,'T_Gamchha_BC.png'))
nt.links.new(ti.outputs[0], bs.inputs['Base Color']); bs.inputs['Roughness'].default_value=0.95
g.data.materials.append(gm)
vg1=g.vertex_groups.new(name=nb); vg2=g.vertex_groups.new(name=sp)
for v in g.data.vertices:
    w=max(0.0,min(1.0,(v.co.z-(neck.z-0.12))/0.07))
    vg1.add([v.index],w,'REPLACE'); vg2.add([v.index],1-w,'REPLACE')
am=g.modifiers.new('Armature','ARMATURE'); am.object=rig; g.parent=rig
# skin roughness up (less oily)
for m in bpy.data.materials:
    if m.node_tree:
        for n in m.node_tree.nodes:
            if n.type=='GROUP' and 'Roughness' in n.inputs and 'colorMixIn' in n.inputs: n.inputs['Roughness'].default_value=0.62
# ---- scene / render ----
sc=bpy.context.scene
for eng in ('BLENDER_EEVEE','BLENDER_EEVEE_NEXT'):
    try: sc.render.engine=eng; break
    except Exception: pass
w=bpy.data.worlds.new('w'); w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(0.035,0.04,0.05,1); sc.world=w
def L(name,typ,rot,en,col):
    l=bpy.data.objects.new(name,bpy.data.lights.new(name,typ)); l.data.energy=en; l.data.color=col; l.rotation_euler=[math.radians(r) for r in rot]; sc.collection.objects.link(l)
L('key','SUN',(55,0,-35),4.0,(1.0,0.85,0.7)); L('rim','SUN',(60,0,160),3.0,(0.55,0.65,1.0)); L('fill','SUN',(80,0,60),0.6,(0.8,0.85,1))
cam=bpy.data.objects.new('Cam',bpy.data.cameras.new('Cam')); sc.collection.objects.link(cam); sc.camera=cam
sc.render.resolution_x=900; sc.render.resolution_y=1300
shots=[('front',(0,-4.2,0.95),(90,0,0),55),('three',(2.6,-3.2,1.1),(88,0,39),55),('face',(0.35,-0.85,1.62),(90,0,22),70)]
for nm,loc,rot,lens in shots:
    cam.location=loc; cam.rotation_euler=[math.radians(r) for r in rot]; cam.data.lens=lens
    sc.render.filepath=RENDER.replace('.png','_%s.png'%nm); bpy.ops.render.render(write_still=True)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT,"Survivor.blend"))
print("DONE")
