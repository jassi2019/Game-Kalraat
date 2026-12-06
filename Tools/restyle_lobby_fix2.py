# Lobby roshni pass 2: overexposure kam, sab lights Movable (rebuild error hatao), mashaal peeche, camera beech mein, chaand frame mein.
import unreal
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/FrontEnd/L_FrontEnd")
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
acts = {a.get_actor_label(): a for a in eas.get_all_level_actors()}
V = unreal.Vector; R = unreal.Rotator

# 1) sab roshni Movable -> "LIGHTING NEEDS TO BE REBUILT" khatam
for a in acts.values():
    for c in a.get_components_by_class(unreal.LightComponentBase):
        c.set_mobility(unreal.ComponentMobility.MOVABLE)
    if isinstance(a, unreal.SkyLight):
        a.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        a.light_component.set_editor_property("real_time_capture", True)

# 2) roshni dheemi
spot = lambda n: acts[n].get_component_by_class(unreal.SpotLightComponent)
spot("SpotLight").set_intensity(4.0)
spot("SpotLight2").set_intensity(30.0)
spot("KR_FE_RimRed").set_intensity(22.0)
acts["PointLight3"].get_component_by_class(unreal.PointLightComponent).set_intensity(1.0)

# 3) mashaal character ke peeche (camera ke saamne nahi)
for lab, y in (("KR_FE_Fire_TorchL", -230), ("KR_FE_Fire_TorchR", 230)):
    f = acts[lab]
    f.set_actor_location(V(-330, y, 172), False, True)
    f.set_editor_property("brightness", 14.0)
    acts[lab + "_Pole"].set_actor_location(V(-330, y, 86), False, True)
for lab in ("KR_FE_Fire_StambhL", "KR_FE_Fire_StambhR"):
    acts[lab].set_editor_property("brightness", 30.0)

# 4) exposure normal
pp = acts["PostProcessVolume"]
s = pp.get_editor_property("settings")
s.set_editor_property("auto_exposure_bias", 0.0)
s.set_editor_property("bloom_intensity", 0.6)
pp.set_editor_property("settings", s)

# 5) camera beech mein, chaand upar-baayen frame mein
acts["CameraActor"].set_actor_location_and_rotation(V(560, 0, 110), R(roll=0, pitch=3, yaw=180), False, True)
acts["KR_FE_Moon"].set_actor_location(V(-15000, 4200, 3600), False, True)
acts["KR_FE_Moon"].set_actor_scale3d(V(7, 7, 7))

les.save_current_level()
print("FIX2 DONE")
