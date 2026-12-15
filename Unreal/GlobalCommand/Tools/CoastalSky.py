"""Execute once in UE Editor with Map_CoastalLandscape open."""
import unreal as u
E=u.get_editor_subsystem(u.EditorActorSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
A=u.EditorAssetLibrary
G=u.MaterialEditingLibrary
dest='/Game/GCFlight/GC_SunsetCoast'
world=W.get_editor_world()
if not world or world.get_name()!='Map_CoastalLandscape':
    raise RuntimeError('Open Map_CoastalLandscape first')
if A.does_asset_exist(dest):
    raise RuntimeError('GC_SunsetCoast exists. Keeping existing work.')
origin,_=W.get_level_viewport_camera_info()
if not u.EditorLoadingAndSavingUtils.save_map(world,dest):
    raise RuntimeError('Could not save the new map')
if W.get_editor_world().get_name()!='GC_SunsetCoast':
    if not L.load_level(dest) or W.get_editor_world().get_name()!="GC_SunsetCoast":raise RuntimeError("Unexpected active map")

def component(actor,cls):
    for item in E.get_all_level_actors():
        c=item.get_component_by_class(cls)
        if c and item.get_path_name().startswith(dest+"."):
            return item,c
    item=E.spawn_actor_from_class(actor,u.Vector(0,0,0))
    return item,item.get_component_by_class(cls)

def tune(c,**settings):
    for name,value in settings.items():
        try:c.set_editor_property(name,value)
        except Exception as err:u.log_warning(str(err))

component(u.SkyAtmosphere,u.SkyAtmosphereComponent)
sun,light=component(u.DirectionalLight,u.DirectionalLightComponent)
light.set_mobility(u.ComponentMobility.MOVABLE)
sun.set_actor_rotation(u.Rotator(pitch=-11,yaw=166,roll=0),False)
tune(light,atmosphere_sun_light=True,use_temperature=True,temperature=4850.0,volumetric_scattering_intensity=1.15)
_,sky=component(u.SkyLight,u.SkyLightComponent)
sky.set_mobility(u.ComponentMobility.MOVABLE)
_,fog=component(u.ExponentialHeightFog,u.ExponentialHeightFogComponent)
tune(fog,fog_density=.018,fog_height_falloff=.16,volumetric_fog=True,start_distance=1900.0)
_,cloud=component(u.VolumetricCloud,u.VolumetricCloudComponent)
tune(cloud,layer_bottom_altitude=.65,layer_height=2.8,view_sample_count_scale=.75,shadow_view_sample_count_scale=.5)
if not cloud.get_editor_property('material'):
    for key in ['/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud','/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst']:
        if A.does_asset_exist(key):
            tune(cloud,material=A.load_asset(key))
            break
    else:u.log_warning('Choose a volume material on VolumetricCloud')
sky.recapture_sky()
tag=u.Name('GC.Coastal.Air')
if not any(isinstance(a,u.TargetPoint) and tag in a.get_editor_property('tags') for a in E.get_all_level_actors()):
    pos=origin
    point=E.spawn_actor_from_class(u.TargetPoint,pos)
    point.set_actor_label('GC Flight Origin')
    point.set_editor_property('tags',[tag])
if not L.save_current_level():raise RuntimeError('Map save failed')
if not A.does_asset_exist('/Game/GCFlight/M_WingMist'):
    m=u.AssetToolsHelpers.get_asset_tools().create_asset('M_WingMist','/Game/GCFlight',u.Material,u.MaterialFactoryNew())
    m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property('two_sided',True)
    m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    v=G.create_material_expression(m,u.MaterialExpressionVertexColor,-300,0)
    for output,prop in [('',u.MaterialProperty.MP_EMISSIVE_COLOR),('A',u.MaterialProperty.MP_OPACITY)]:
        if not G.connect_material_property(v,output,prop):raise RuntimeError('Material link failed')
    G.recompile_material(m)
    if not A.save_loaded_asset(m,False):raise RuntimeError('Mist material save failed')
u.log('GC_SunsetCoast ready. Review GC Flight Origin above open water before Play.')
