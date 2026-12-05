# Editor ke andar (bridge): L_FrontEnd mein BGMI jaisa 3D lobby scene - raat, mandir, diye, kohra, beech mein character.
# Camera tag "LobbyCam", character tag "LobbyChar" (SBFrontEndPlayerController inhe dhoondhta hai).
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
ar = unreal.AssetRegistryHelpers.get_asset_registry()
les.load_level("/Game/Maps/FrontEnd/L_FrontEnd")
for a in eas.get_all_level_actors():
    if a.get_folder_path() and str(a.get_folder_path()).startswith("Lobby"):
        eas.destroy_actor(a)

def find(name):
    for d in ar.get_assets_by_package_name.__self__.get_all_assets() if False else []:
        pass
    res = unreal.EditorAssetLibrary.list_assets("/Game/Environment", recursive=True)
    for p in res:
        if p.split(".")[-1] == name or p.split("/")[-1].split(".")[0] == name:
            return unreal.load_asset(p.split(".")[0])
    return None
cache = {}
def sm(name):
    if name not in cache: cache[name] = find(name)
    return cache[name]

def put(mesh, loc, yaw=0.0, scale=1.0, folder="Lobby/Set", shadow=True):
    m = sm(mesh) if isinstance(mesh, str) else mesh
    if not m:
        print("MISSING", mesh); return None
    a = eas.spawn_actor_from_object(m, unreal.Vector(*loc), unreal.Rotator(0, 0, yaw))
    a.set_actor_scale3d(unreal.Vector(scale, scale, scale)); a.set_folder_path(folder)
    a.static_mesh_component.set_cast_shadow(shadow)
    return a

def light(cls, loc, rot=(0, 0, 0), intensity=1000, color=(255, 180, 110), radius=1200, folder="Lobby/Lights", shadow=False):
    a = eas.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(*rot)); a.set_folder_path(folder)
    c = a.get_component_by_class(unreal.LightComponent)
    c.set_intensity(intensity); c.set_light_color(unreal.LinearColor(color[0]/255, color[1]/255, color[2]/255, 1)); c.set_cast_shadows(shadow)
    if hasattr(c, "set_attenuation_radius"): c.set_attenuation_radius(radius)
    a.root_component.set_mobility(unreal.ComponentMobility.MOVABLE)       # bake ki zaroorat nahi ("lighting needs rebuild" nahi aayega)
    return a

# zameen + aangan
put("SM_Mandir_Floor_12m", (0, 0, 0), 0, 1.0)
g = put("SM_PG_Floor_Stone", (-600, 0, -2), 0, 8.0)
# peeche mandir aur dwar
put("SM_Mandir_Main", (-2600, 0, 0), 90, 1.0)
put("SM_Mandir_Torana", (-1100, 0, 0), 90, 1.0)
put("SM_Mandir_Nandi", (-1500, 0, 0), -90, 1.0)
for y in (-450, 450):
    put("SM_Mandir_Deepstambh", (-700, y, 0), 0, 1.0)
    light(unreal.PointLight, (-700, y, 330), intensity=2200, radius=900)
# dono taraf mitti ke ghar
put("SM_Mud_House_A", (-1400, -1500, 0), 20, 1.0)
put("SM_Mud_House_C", (-1700, 1500, 0), -25, 1.0)
put("SM_Mud_Hut_Round", (-500, -1300, 0), 0, 1.0)
put("SM_Mud_Shed", (-600, 1350, 0), -90, 1.0)
put("SM_Mud_Tulsi", (-260, -260, 0), 0, 1.0)
put("SM_Mud_Matke", (-180, 300, 0), 30, 1.0)
put("SM_Mud_Charpai", (-420, 520, 0), 70, 1.0)
put("SM_Mud_Haystack", (-900, -900, 0), 0, 1.0)
# laltain charpai ke paas
lan = unreal.load_asset("/Game/Fab/Old_Lantern/lantern_lowpoly_asset/StaticMeshes/lantern_lowpoly_asset")
if lan: put(lan, (-160, 300, 60), 0, 1.0)
light(unreal.PointLight, (-160, 300, 95), intensity=900, color=(255, 160, 80), radius=700)

# character
ch = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0, 0, 2), unreal.Rotator(0, 0, -90 + 18))
ch.set_folder_path("Lobby/Char"); ch.tags = ["LobbyChar"]
c = ch.skeletal_mesh_component
c.set_skinned_asset_and_update(unreal.load_asset("/Game/Man/Mesh/Full/SK_Man_Full_03"))
c.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
c.set_editor_property("animation_data", unreal.SingleAnimationPlayData(anim_to_play=unreal.load_asset("/Game/Man/Demo/Animations/ThirdPersonIdle"), saved_looping=True, saved_playing=True, saved_play_rate=1.0, saved_position=0.0))

# character par roshni: aage se garam, peeche se neela rim
light(unreal.SpotLight, (380, -160, 260), (0, -28, 158), intensity=4000, color=(255, 190, 140), radius=1500, shadow=True)
light(unreal.SpotLight, (-320, 140, 260), (0, -30, -25), intensity=3200, color=(110, 140, 255), radius=1200)
# chaand + aasmaan
moon = eas.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1000), unreal.Rotator(0, -35, 140)); moon.set_folder_path("Lobby/Lights")
moon.root_component.set_mobility(unreal.ComponentMobility.MOVABLE)
moon.light_component.set_intensity(0.35); moon.light_component.set_light_color(unreal.LinearColor(0.55, 0.65, 1.0, 1))
sky = eas.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 500), unreal.Rotator()); sky.set_folder_path("Lobby/Lights")
sky.root_component.set_mobility(unreal.ComponentMobility.MOVABLE)
sky.light_component.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
sky.light_component.set_intensity(0.25); sky.light_component.set_light_color(unreal.LinearColor(0.4, 0.5, 0.8, 1))
fog = eas.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0), unreal.Rotator()); fog.set_folder_path("Lobby/Lights")
fc = fog.component
fc.set_editor_property("fog_density", 0.035); fc.set_editor_property("fog_height_falloff", 0.35)
fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.035, 0.045, 0.08, 1))
# post process: exposure tay, vignette, thoda thanda rang
pp = eas.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(), unreal.Rotator()); pp.set_folder_path("Lobby/Lights")
pp.set_editor_property("unbound", True)
st = pp.get_editor_property("settings")
for k, v in [("auto_exposure_min_brightness", 3.6), ("auto_exposure_max_brightness", 3.6), ("auto_exposure_bias", 0.0),
             ("vignette_intensity", 0.6), ("bloom_intensity", 0.35), ("film_grain_intensity", 0.15)]:
    try:
        st.set_editor_property("override_" + k, True); st.set_editor_property(k, v)
    except Exception as e: print("pp skip", k)
pp.set_editor_property("settings", st)
# camera: character thoda baayein-beech, BGMI jaisa neeche se halka upar
cam = eas.spawn_actor_from_class(unreal.CameraActor, unreal.Vector(360, 75, 112), unreal.Rotator(0, -4, 180)); cam.set_folder_path("Lobby/Char")
cam.tags = ["LobbyCam"]; cam.camera_component.set_field_of_view(68.0)
cam.camera_component.set_editor_property("constrain_aspect_ratio", False)
unreal.UnrealEditorSubsystem().set_level_viewport_camera_info(cam.get_actor_location(), cam.get_actor_rotation())
print("LOBBY_OK", les.save_current_level())
