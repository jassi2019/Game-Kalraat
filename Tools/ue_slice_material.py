mel = unreal.MaterialEditingLibrary
mat = unreal.load_asset("/Game/Environment/Slice1km/Materials/M_Slice_Landscape")
T = "/Game/Environment/Slice1km/Textures/"
LAYERS = [("Grass","sparse_grass",(0.62,0.95,0.34)),("Forest","forest_ground_04",(0.50,0.62,0.32)),("Mud","brown_mud_03",(0.80,0.62,0.45)),
          ("Rock","rock_face_03",(0.85,0.85,0.80)),("Riverbank","river_small_rocks",(0.95,0.90,0.80)),("Dirt","dry_mud_field_001",(1.10,0.90,0.64)),
          ("Swamp","brown_mud_leaves_01",(0.45,0.55,0.32))]
mel.delete_all_material_expressions(mat)
coords = mel.create_material_expression(mat, unreal.MaterialExpressionLandscapeLayerCoords, -1400, 0)
coords.set_editor_property("mapping_scale", 2.0)      # 5 km map: 1 quad = 3.3 m -> texture har ~6.6 m par dohraye
def blend(y):
    b = mel.create_material_expression(mat, unreal.MaterialExpressionLandscapeLayerBlend, -250, y)
    arr = []
    for i,(n,_,_) in enumerate(LAYERS):
        li = unreal.LayerBlendInput()
        li.set_editor_property("layer_name", n)
        li.set_editor_property("blend_type", unreal.LandscapeLayerBlendType.LB_WEIGHT_BLEND)
        li.set_editor_property("preview_weight", 1.0 if i == 0 else 0.0)
        arr.append(li)
    b.set_editor_property("layers", arr)
    return b
cb, nb = blend(-200), blend(600)
desat = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -1100, -900)
desat.set_editor_property("parameter_name", "Desaturate"); desat.set_editor_property("default_value", 0.65)
for i,(n,tex,tint) in enumerate(LAYERS):
    y = -800 + i*260
    s = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -1100, y)
    s.set_editor_property("texture", unreal.load_asset(T + tex + "_diff_1k"))
    s.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    mel.connect_material_expressions(coords, "", s, "UVs")
    d = mel.create_material_expression(mat, unreal.MaterialExpressionDesaturation, -850, y)
    mel.connect_material_expressions(s, "RGB", d, ""); mel.connect_material_expressions(desat, "", d, "Fraction")
    p = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -850, y+120)
    p.set_editor_property("parameter_name", "Tint_" + n); p.set_editor_property("default_value", unreal.LinearColor(tint[0], tint[1], tint[2], 1))
    m = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -600, y)
    mel.connect_material_expressions(d, "", m, "A"); mel.connect_material_expressions(p, "", m, "B")
    print(n, "color", mel.connect_material_expressions(m, "", cb, "Layer " + n))
    ns = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -1100, 1400 + i*260)
    ns.set_editor_property("texture", unreal.load_asset(T + tex + "_nor_gl_1k"))
    ns.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    ns.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    mel.connect_material_expressions(coords, "", ns, "UVs")
    print(n, "normal", mel.connect_material_expressions(ns, "RGB", nb, "Layer " + n))
r = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -250, 300); r.set_editor_property("r", 0.92)
sp = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -250, 400); sp.set_editor_property("r", 0.15)
print(mel.connect_material_property(cb, "", unreal.MaterialProperty.MP_BASE_COLOR), mel.connect_material_property(nb, "", unreal.MaterialProperty.MP_NORMAL),
      mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS), mel.connect_material_property(sp, "", unreal.MaterialProperty.MP_SPECULAR))
mel.recompile_material(mat)
unreal.EditorAssetLibrary.save_loaded_asset(mat)
A = {a.get_actor_label(): a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()}
A["Sun_Dusk"].light_component.set_light_color(unreal.LinearColor(1.0, 0.93, 0.84))
