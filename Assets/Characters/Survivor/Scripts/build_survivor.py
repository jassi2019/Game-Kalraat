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
for typ,f in [('Eyes','eyes/high-poly/high-poly.mhclo'),('Eyebrows','eyebrows/eyebrow009/eyebrow009.mhclo'),
              ('Eyelashes','eyelashes/eyelashes02/eyelashes02.mhclo'),('Hair','hair/short01/short01.mhclo'),
              ('Clothes','clothes/male_casualsuit05/male_casualsuit05.mhclo'),('Clothes','clothes/shoes03/shoes03.mhclo')]:
    HS.add_mhclo_asset(P(*f.split('/')), h, asset_type=typ)
# swap textures
swap={'young_lightskinned_male_diffuse':'T_Survivor_Skin_BC.png','male_casualsuit05_diffuse':'T_Survivor_Outfit_BC.png',
      'shoes03_diffuse':'T_Survivor_Boots_BC.png'}
for im in bpy.data.images:
    for k,v in swap.items():
        if im.name.startswith(k): im.filepath=os.path.join(TX,v); im.reload(); im.name=v[:-4]
# skin tone mix-in off
for m in bpy.data.materials:
    if m.node_tree:
        for n in m.node_tree.nodes:
            if n.type=='GROUP' and 'colorMixInStrength' in n.inputs: n.inputs['colorMixInStrength'].default_value=0.0
# ---- Gamchha: ribbon draped around neck + both ends on chest, settled with cloth sim ----
nb='neck_01'; sp='spine_03'
N=rig.matrix_world @ rig.data.bones[nb].head_local
dg=bpy.context.evaluated_depsgraph_get()
jk=next(o for o in bpy.data.objects if 'casualsuit05' in o.name and o.type=='MESH')
jpts=[jk.matrix_world@v.co for v in jk.evaluated_get(dg).to_mesh().vertices]
def front_y(z,x):
    ys=[q.y for q in jpts if abs(q.z-z)<0.025 and abs(q.x-x)<0.03]
    return (min(ys) if ys else N.y-0.15)-0.012
bpts=[h.matrix_world@v.co for v in h.evaluated_get(dg).to_mesh().vertices]
def ring_r(z,ang):
    d=Vector((math.cos(ang),math.sin(ang),0)); best=0.05
    for q in bpts:
        if abs(q.z-z)<0.012:
            v=Vector((q.x-N.x,q.y-N.y,0))
            if v.length>0 and v.normalized().dot(d)>0.97: best=max(best,v.length)
    return best+0.028
# centre-line control points
ctrl=[]
for k,zz in enumerate([-0.42,-0.32,-0.22,-0.13]):
    x=0.06-0.015*k/3; ctrl.append(Vector((x,front_y(N.z+zz,x),N.z+zz)))
zr=N.z+0.035
for ang in [-70,-30,0,40,90,140,180,210,250]:
    a_=math.radians(ang)
    r=ring_r(zr,a_)
    ctrl.append(Vector((N.x+r*math.cos(a_+math.pi*0.0)*(-1 if False else 1),N.y+r*math.sin(a_),zr+0.012*math.sin(a_*2))))
for k,zz in enumerate([-0.13,-0.21,-0.29,-0.37]):
    x=-0.045-0.015*k/3; ctrl.append(Vector((x,front_y(N.z+zz,x),N.z+zz)))
# NOTE: angle convention: +y is back of body, so ang=-90 is front. Path goes front-left -> left -> back -> right -> front-right.
def catmull(pts,n):
    out=[]
    for i in range(len(pts)-1):
        p0=pts[max(i-1,0)];p1=pts[i];p2=pts[i+1];p3=pts[min(i+2,len(pts)-1)]
        for t in [j/n for j in range(n)]:
            out.append(0.5*((2*p1)+(-p0+p2)*t+(2*p0-5*p1+4*p2-p3)*t*t+(-p0+3*p1-3*p2+p3)*t*t*t))
    out.append(pts[-1]); return out
C=catmull(ctrl,10)
L=[0.0]
for i in range(1,len(C)): L.append(L[-1]+(C[i]-C[i-1]).length)
tot=L[-1]; print("GAMCHHA length m", round(tot,3))
verts=[];faces=[];uvs=[]; ACROSS=7
for i,c in enumerate(C):
    T=(C[min(i+1,len(C)-1)]-C[max(i-1,0)]).normalized()
    radial=Vector((c.x-N.x,c.y-N.y,0)); radial=radial.normalized() if radial.length>1e-4 else Vector((0,-1,0))
    nz=max(0.0,min(1.0,(c.z-(N.z-0.12))/0.08))
    nrm=(Vector((0,-1,0))*(1-nz)+radial*nz).normalized()
    W=T.cross(nrm).normalized()
    width=0.13*(1-nz)+0.075*nz
    for j in range(ACROSS):
        f=j/(ACROSS-1)-0.5
        bulge=nrm*0.006*math.cos(f*math.pi)
        verts.append(c+W*f*width+bulge); uvs.append((L[i]/tot, j/(ACROSS-1)))
for i in range(len(C)-1):
    for j in range(ACROSS-1):
        a0=i*ACROSS+j; faces.append((a0,a0+1,a0+ACROSS+1,a0+ACROSS))
me=bpy.data.meshes.new("Gamchha"); me.from_pydata([tuple(v) for v in verts],[],faces); me.update()
uvl=me.uv_layers.new(name="UVMap")
for poly in me.polygons:
    for li in poly.loop_indices: uvl.data[li].uv=uvs[me.loops[li].vertex_index]
g=bpy.data.objects.new("Survivor_Gamchha",me); bpy.context.scene.collection.objects.link(g)
# pin the part behind the neck
pin=g.vertex_groups.new(name="pin")
for v in me.vertices:
    w=1.0 if (v.co.y>N.y+0.02 and v.co.z>N.z-0.05) else 0.0
    if w: pin.add([v.index],w,'REPLACE')
for o in [h,jk]:
    o.modifiers.new('Collision','COLLISION'); o.collision.thickness_outer=0.006
cl=g.modifiers.new('Cloth','CLOTH'); st=cl.settings
st.quality=8; st.mass=0.15; st.tension_stiffness=8; st.compression_stiffness=8; st.bending_stiffness=0.2
st.vertex_group_mass="pin"; st.air_damping=3
cl.collision_settings.distance_min=0.006; cl.collision_settings.use_self_collision=False
cl.point_cache.frame_start=1; cl.point_cache.frame_end=40
sc_=bpy.context.scene
for f in range(1,41): sc_.frame_set(f)
bpy.context.view_layer.objects.active=g; g.select_set(True)
bpy.ops.object.modifier_apply(modifier='Cloth')
for o in [h,jk]:
    for m in list(o.modifiers):
        if m.type=='COLLISION': o.modifiers.remove(m)
sc_.frame_set(1)
so=g.modifiers.new('Solidify','SOLIDIFY'); so.thickness=0.004; so.offset=1
bpy.ops.object.modifier_apply(modifier='Solidify')
bpy.ops.object.shade_smooth()
gm=bpy.data.materials.new("M_Gamchha"); gm.use_nodes=True; nt=gm.node_tree; bs=nt.nodes['Principled BSDF']
ti=nt.nodes.new('ShaderNodeTexImage'); ti.image=bpy.data.images.load(os.path.join(TX,'T_Gamchha_BC.png'))
nt.links.new(ti.outputs['Color'], bs.inputs['Base Color']); nt.links.new(ti.outputs['Alpha'], bs.inputs['Alpha'])
bs.inputs['Roughness'].default_value=0.95
try: gm.surface_render_method='DITHERED'
except Exception: pass
gm.use_backface_culling=False
g.data.materials.append(gm)
vg1=g.vertex_groups.new(name=nb); vg2=g.vertex_groups.new(name=sp)
for v in g.data.vertices:
    w=max(0.0,min(1.0,(v.co.z-(N.z-0.12))/0.08))
    vg1.add([v.index],w,'REPLACE'); vg2.add([v.index],1-w,'REPLACE')
g.vertex_groups.remove(g.vertex_groups['pin'])
am=g.modifiers.new('Armature','ARMATURE'); am.object=rig; g.parent=rig; g.matrix_parent_inverse=rig.matrix_world.inverted()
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
shots=[('front',(0,-4.2,0.95),(90,0,0),55),('three',(2.6,-3.2,1.1),(88,0,39),55),('face',(0.35,-0.85,1.55),(90,0,22),55),('back',(0,4.2,0.95),(90,0,180),55)]
for nm,loc,rot,lens in shots:
    cam.location=loc; cam.rotation_euler=[math.radians(r) for r in rot]; cam.data.lens=lens
    sc.render.filepath=RENDER.replace('.png','_%s.png'%nm); bpy.ops.render.render(write_still=True)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT,"Survivor.blend"))
print("DONE")
