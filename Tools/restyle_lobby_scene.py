# KAALRAAT lobby (L_FrontEnd) ko chandni-raat + mashaal wala cinematic look.
# Purane actors delete nahi karta; sirf settings badalta hai aur naye (KR_FE_*) actors jodta hai.
# Dobara chalao to pehle ke KR_FE_* actors dobara use hote hain (duplicate nahi banenge).
import unreal

LV = "/Game/Maps/FrontEnd/L_FrontEnd"
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level(LV)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
acts = {a.get_actor_label(): a for a in eas.get_all_level_actors()}
V = unreal.Vector; R = unreal.Rotator; C = unreal.LinearColor


def log(*a):
    print("RESTYLE", *a)


def comp(actor, cls):
    return actor.get_component_by_class(cls)


def setp(obj, name, val):
    try:
        obj.set_editor_property(name, val)
    except Exception as e:
        log("skip", name, e)


def get_or_spawn(label, cls, loc, rot=R(0, 0, 0)):
    a = acts.get(label)
    if a is None:
        a = eas.spawn_actor_from_class(cls, loc, rot)
        a.set_actor_label(label)
        acts[label] = a
    a.set_actor_location_and_rotation(loc, rot, False, True)
    return a


# ---------- chaand ki thandi roshni (peeche se, rim jaisi)
d = acts["DirectionalLight"]
d.set_actor_rotation(R(roll=0, pitch=-22, yaw=25), False)
lc = comp(d, unreal.DirectionalLightComponent)
lc.set_intensity(1.2)
lc.set_light_color(C(0.55, 0.68, 1.0, 1))
setp(lc, "volumetric_scattering_intensity", 1.5)

# ---------- aasmaan ki halki roshni
sk = comp(acts["SkyLight"], unreal.SkyLightComponent)
sk.set_intensity(0.35)
setp(sk, "light_color", unreal.Color(150, 175, 255, 255))
setp(sk, "lower_hemisphere_color", C(0.01, 0.012, 0.02, 1))

# ---------- neela kohra (volumetric)
fg = comp(acts["ExponentialHeightFog"], unreal.ExponentialHeightFogComponent)
setp(fg, "fog_density", 0.035)
setp(fg, "fog_height_falloff", 0.35)
setp(fg, "fog_inscattering_luminance", C(0.035, 0.05, 0.10, 1))
setp(fg, "directional_inscattering_luminance", C(0.10, 0.12, 0.2, 1))
setp(fg, "enable_volumetric_fog", True)
setp(fg, "volumetric_fog_scattering_distribution", 0.4)
setp(fg, "volumetric_fog_extinction_scale", 1.2)
setp(fg, "volumetric_fog_albedo", unreal.Color(200, 210, 255, 255))
setp(fg, "start_distance", 150.0)

# ---------- purani lights: deepstambh/lantern garam narangi, rim lights
for n in ("PointLight", "PointLight2"):
    pl = comp(acts[n], unreal.PointLightComponent)
    pl.set_intensity(0.0)  # in ki jagah ab asli lau (ASBFireLight) jalegi
pl3 = comp(acts["PointLight3"], unreal.PointLightComponent)
pl3.set_light_color(C(1.0, 0.5, 0.18, 1))
setp(pl3, "volumetric_scattering_intensity", 2.0)

# camera ki taraf se halki garam "key" (chehra dikhe)
s1 = acts["SpotLight"]
s1.set_actor_location_and_rotation(V(330, -230, 230), R(roll=0, pitch=-20, yaw=145), False, True)
k = comp(s1, unreal.SpotLightComponent)
k.set_light_color(C(1.0, 0.62, 0.36, 1))
k.set_outer_cone_angle(30.0); k.set_inner_cone_angle(8.0)

# peeche-daayen: neela-hara (cyan) rim
s2 = acts["SpotLight2"]
s2.set_actor_location_and_rotation(V(-260, 210, 210), R(roll=0, pitch=-18, yaw=-40), False, True)
rim = comp(s2, unreal.SpotLightComponent)
rim.set_light_color(C(0.25, 0.75, 1.0, 1))
rim.set_outer_cone_angle(24.0); rim.set_inner_cone_angle(6.0)
setp(rim, "volumetric_scattering_intensity", 3.0)

# peeche-baayen: laal rim (khatre ka ehsaas)
s3 = get_or_spawn("KR_FE_RimRed", unreal.SpotLight, V(-260, -230, 200), R(roll=0, pitch=-16, yaw=40))
red = comp(s3, unreal.SpotLightComponent)
red.set_light_color(C(1.0, 0.12, 0.08, 1))
red.set_outer_cone_angle(24.0); red.set_inner_cone_angle(6.0)
setp(red, "volumetric_scattering_intensity", 3.0)

for c_, val in ((k, 6000.0), (rim, 26000.0), (red, 22000.0)):
    setp(c_, "intensity_units", unreal.LightUnits.CANDELAS)
    c_.set_intensity(val / 1000.0 * 3)   # candela
    c_.set_attenuation_radius(1200.0)

# ---------- asli jalti lau: deepstambh ke upar + character ke dono taraf mashaal
fire_cls = unreal.load_class(None, "/Script/StormBreaker.SBFireLight")
cyl = unreal.load_asset("/Engine/BasicShapes/Cylinder.Cylinder")
wood = unreal.load_asset("/Game/Environment/FX/MI_KR_Pole") if unreal.EditorAssetLibrary.does_asset_exist("/Game/Environment/FX/MI_KR_Pole") else None

if wood is None:
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    glow = unreal.load_asset("/Game/Environment/FX/M_KR_Glow")
    wood = tools.create_asset("MI_KR_Pole", "/Game/Environment/FX", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    unreal.MaterialEditingLibrary.set_material_instance_parent(wood, glow)
    unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(wood, "Color", C(0.02, 0.012, 0.008, 1))
    unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(wood, "Intensity", 1.0)
    unreal.EditorAssetLibrary.save_loaded_asset(wood)

fires = [
    ("KR_FE_Fire_StambhL", V(-700, -450, 318), 1.4, 45.0),
    ("KR_FE_Fire_StambhR", V(-700, 450, 318), 1.4, 45.0),
    ("KR_FE_Fire_TorchL", V(-120, -240, 172), 1.0, 28.0),
    ("KR_FE_Fire_TorchR", V(-160, 250, 172), 1.0, 28.0),
]
for label, loc, size, bright in fires:
    f = get_or_spawn(label, fire_cls, loc)
    setp(f, "size", size)
    setp(f, "brightness", bright)
    f.rerun_construction_scripts() if hasattr(f, "rerun_construction_scripts") else None
    if "Torch" in label:
        p = get_or_spawn(label + "_Pole", unreal.StaticMeshActor, V(loc.x, loc.y, 0))
        mc = p.static_mesh_component
        mc.set_static_mesh(cyl)
        mc.set_material(0, wood)
        p.set_actor_scale3d(V(0.07, 0.07, 1.72))
        p.set_actor_location(V(loc.x, loc.y, 86), False, True)

# ---------- chaand
moon_mi_path = "/Game/Environment/FX/MI_KR_Moon"
if unreal.EditorAssetLibrary.does_asset_exist(moon_mi_path):
    moon_mi = unreal.load_asset(moon_mi_path)
else:
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    moon_mi = tools.create_asset("MI_KR_Moon", "/Game/Environment/FX", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    unreal.MaterialEditingLibrary.set_material_instance_parent(moon_mi, unreal.load_asset("/Game/Environment/FX/M_KR_Glow"))
    unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(moon_mi, "Color", C(0.75, 0.85, 1.0, 1))
    unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(moon_mi, "Intensity", 6.0)
    unreal.EditorAssetLibrary.save_loaded_asset(moon_mi)
moon = get_or_spawn("KR_FE_Moon", unreal.StaticMeshActor, V(-14000, -5200, 5200))
mm = moon.static_mesh_component
mm.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Sphere.Sphere"))
mm.set_material(0, moon_mi)
setp(mm, "cast_shadow", False)
moon.set_actor_scale3d(V(9, 9, 9))

# ---------- post process: fixed exposure, bloom, vignette, teal-orange
pp = acts["PostProcessVolume"]
setp(pp, "unbound", True)
s = pp.get_editor_property("settings")
def ov(name, val):
    try:
        s.set_editor_property("override_" + name, True)
        s.set_editor_property(name, val)
    except Exception as e:
        log("pp skip", name, e)
ov("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
ov("auto_exposure_apply_physical_camera_exposure", False)
ov("auto_exposure_bias", 2.0)
ov("bloom_intensity", 0.9)
ov("bloom_threshold", 1.2)
ov("vignette_intensity", 0.65)
ov("color_saturation", unreal.Vector4(1.05, 1.0, 0.95, 1.0))
ov("color_contrast", unreal.Vector4(1.12, 1.12, 1.12, 1.0))
ov("color_gain_shadows", unreal.Vector4(0.85, 0.98, 1.15, 1.0))
ov("color_gain_highlights", unreal.Vector4(1.12, 1.0, 0.86, 1.0))
ov("film_grain_intensity", 0.15)
ov("scene_fringe_intensity", 0.6)
pp.set_editor_property("settings", s)

# ---------- camera: thoda door, kam FOV (cinema jaisa)
cam = acts["CameraActor"]
cam.set_actor_location_and_rotation(V(540, 70, 108), R(roll=0, pitch=2, yaw=180), False, True)
cc = cam.camera_component
setp(cc, "field_of_view", 50.0)
setp(cc, "constrain_aspect_ratio", False)

les.save_current_level()
log("DONE")
