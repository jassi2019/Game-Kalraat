# Lobby pass 3: skylight error hatao, chehre par key light, kohra thoda chamakdar (peeche mandir ki parchhai dikhe), peeche alaav.
import unreal
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
if w.get_name() != "L_FrontEnd":
    les.load_level("/Game/Maps/FrontEnd/L_FrontEnd")
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
acts = {a.get_actor_label(): a for a in eas.get_all_level_actors()}
V = unreal.Vector; R = unreal.Rotator; C = unreal.LinearColor

sk = acts["SkyLight"].light_component
sk.set_editor_property("real_time_capture", False)
sk.set_intensity(0.5)

key = acts["SpotLight"].get_component_by_class(unreal.SpotLightComponent)
acts["SpotLight"].set_actor_location_and_rotation(V(300, -150, 210), R(roll=0, pitch=-14, yaw=153), False, True)
key.set_intensity(22.0)
key.set_outer_cone_angle(22.0)

fg = acts["ExponentialHeightFog"].get_component_by_class(unreal.ExponentialHeightFogComponent)
fg.set_editor_property("fog_inscattering_luminance", C(0.07, 0.10, 0.20, 1))
fg.set_editor_property("fog_density", 0.045)

fire_cls = unreal.load_class(None, "/Script/StormBreaker.SBFireLight")
bon = acts.get("KR_FE_Bonfire")
if bon is None:
    bon = eas.spawn_actor_from_class(fire_cls, V(-850, 0, 0), R(0, 0, 0))
    bon.set_actor_label("KR_FE_Bonfire")
bon.set_actor_location(V(-850, 60, 0), False, True)
bon.set_editor_property("size", 3.0)
bon.set_editor_property("brightness", 120.0)

les.save_current_level()
print("FIX3 DONE")
