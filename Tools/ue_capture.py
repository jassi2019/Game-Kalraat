# Offscreen capture: editor window saamne ho ya na ho, kaam karta hai.
import os
def kr_capture(name, loc, pitch, yaw, w=1600, h=900, fov=75.0):
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    cap = eas.spawn_actor_from_class(unreal.SceneCapture2D, unreal.Vector(*loc), unreal.Rotator(roll=0, pitch=pitch, yaw=yaw))
    try:
        c = cap.capture_component2d
        rt = unreal.RenderingLibrary.create_render_target2d(world, w, h, unreal.TextureRenderTargetFormat.RTF_RGBA8)
        c.set_editor_property("texture_target", rt)
        c.set_editor_property("capture_source", unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
        c.set_editor_property("fov_angle", fov)
        c.set_editor_property("capture_every_frame", False)
        f = unreal.EngineShowFlagsSetting(); f.set_editor_property("show_flag_name", "EyeAdaptation"); f.set_editor_property("enabled", True)
        c.set_editor_property("show_flag_settings", [f])
        c.capture_scene(); c.capture_scene()
        out = os.path.join(unreal.Paths.project_saved_dir(), "Shots")
        os.makedirs(out, exist_ok=True)
        unreal.RenderingLibrary.export_render_target(world, rt, out, name + ".png")
        print("captured", name)
    finally:
        eas.destroy_actor(cap)
G_KR = True
