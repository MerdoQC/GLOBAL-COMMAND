# Creates two small materials the combat arena uses:
#   M_GCFire - glowing, fadeable (explosions, tracers, smoke, charred overlay). Params: Color, Intensity, Opacity
#   M_GCSand - tiled desert sand floor from the desert pack
import unreal

DIR = "/Game/GlobalCommand/Materials"
lib = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()

def make(name):
    path = "%s/%s" % (DIR, name)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.log("GC-MAT %s already exists" % name)
        return None
    return tools.create_asset(name, DIR, unreal.Material, unreal.MaterialFactoryNew())

m = make("M_GCFire")
if m:
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    col = lib.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -600, 0)
    col.set_editor_property("parameter_name", "Color")
    col.set_editor_property("default_value", unreal.LinearColor(1.0, 0.4, 0.05, 1.0))
    inten = lib.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -600, 200)
    inten.set_editor_property("parameter_name", "Intensity")
    inten.set_editor_property("default_value", 10.0)
    opac = lib.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -600, 400)
    opac.set_editor_property("parameter_name", "Opacity")
    opac.set_editor_property("default_value", 1.0)
    mul = lib.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, 100)
    lib.connect_material_expressions(col, "", mul, "A")
    lib.connect_material_expressions(inten, "", mul, "B")
    lib.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.connect_material_property(opac, "", unreal.MaterialProperty.MP_OPACITY)
    lib.recompile_material(m)
    unreal.EditorAssetLibrary.save_loaded_asset(m)
    unreal.log("GC-MAT created M_GCFire")

s = make("M_GCSand")
if s:
    tex = unreal.EditorAssetLibrary.load_asset("/Game/RealisticDesertPack/Textures/Landscape/DesertSands/T_DesertSand_01")
    uv = lib.create_material_expression(s, unreal.MaterialExpressionTextureCoordinate, -700, 0)
    uv.set_editor_property("u_tiling", 60.0)
    uv.set_editor_property("v_tiling", 60.0)
    smp = lib.create_material_expression(s, unreal.MaterialExpressionTextureSample, -400, 0)
    if tex:
        smp.set_editor_property("texture", tex)
    lib.connect_material_expressions(uv, "", smp, "UVs")
    lib.connect_material_property(smp, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = lib.create_material_expression(s, unreal.MaterialExpressionConstant, -400, 300)
    rough.set_editor_property("r", 0.95)
    lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(s)
    unreal.EditorAssetLibrary.save_loaded_asset(s)
    unreal.log("GC-MAT created M_GCSand")
