"""Run once with Unreal Editor > Execute Python Script before entering the sea arena."""
import unreal as ue

assets = ue.EditorAssetLibrary
graph = ue.MaterialEditingLibrary
folder = "/Game/GlobalCommand/Water"
name = "M_GC_Wake"
path = folder + "/" + name


def find_foam():
    for root in ("/Game/WaterPlane", "/Game/RealisticDesertPack/Meshes/WaterPlane"):
        for item in ("T_OceanFoam_01", "T_Seafoam_01"):
            key = root + "/Ocean/Textures/" + item
            if assets.does_asset_exist(key):
                tex = assets.load_asset(key)
                if isinstance(tex, ue.Texture2D):
                    return tex
    raise RuntimeError("WaterPlane/Ocean/Textures: missing T_OceanFoam_01 or T_Seafoam_01")


def build():
    if assets.does_asset_exist(path):
        ue.log("Existing wake material preserved: " + path)
        return
    texture = find_foam()
    tools = ue.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
    if not material:
        raise RuntimeError("Cannot create " + path)

    def node(kind, x, y):
        return graph.create_material_expression(material, kind, x, y)

    def link(ok):
        if not ok:
            raise RuntimeError("Wake material connection failed")

    try:
        material.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
        material.set_editor_property("two_sided", True)
        material.set_editor_property("translucency_lighting_mode",
                                     ue.TranslucencyLightingMode.TLM_SURFACE)
        tint = node(ue.MaterialExpressionConstant3Vector, -380, -220)
        tint.set_editor_property("constant", ue.LinearColor(0.80, 0.90, 0.93, 1.0))
        link(graph.connect_material_property(tint, "", ue.MaterialProperty.MP_BASE_COLOR))
        mask = node(ue.MaterialExpressionTextureSample, -820, 20)
        mask.set_editor_property("texture", texture)
        sampler = ue.MaterialSamplerType
        mode = sampler.SAMPLERTYPE_COLOR if texture.get_editor_property("srgb") else sampler.SAMPLERTYPE_LINEAR_COLOR
        compression = texture.get_editor_property("compression_settings")
        if compression == ue.TextureCompressionSettings.TC_MASKS:
            mode = sampler.SAMPLERTYPE_MASKS
        elif compression == ue.TextureCompressionSettings.TC_GRAYSCALE:
            mode = sampler.SAMPLERTYPE_GRAYSCALE if texture.get_editor_property("srgb") else sampler.SAMPLERTYPE_LINEAR_GRAYSCALE
        mask.set_editor_property("sampler_type", mode)
        fade = node(ue.MaterialExpressionVertexColor, -820, 350)
        multiply = node(ue.MaterialExpressionMultiply, -340, 160)
        link(graph.connect_material_expressions(mask, "R", multiply, "A"))
        link(graph.connect_material_expressions(fade, "A", multiply, "B"))
        link(graph.connect_material_property(multiply, "", ue.MaterialProperty.MP_OPACITY))
        graph.recompile_material(material)
        if not assets.save_loaded_asset(material, only_if_is_dirty=False):
            raise RuntimeError("Failed to save " + path)
    except Exception:
        # Only roll back the asset created in this invocation.
        assets.delete_loaded_asset(material)
        raise
    ue.log("Wake material saved using " + texture.get_path_name())


build()
