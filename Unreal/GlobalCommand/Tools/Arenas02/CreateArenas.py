import unreal as ue
from pathlib import Path

base='/Game/GCPreview02'
lib=ue.EditorAssetLibrary
levels=ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors=ue.get_editor_subsystem(ue.EditorActorSubsystem)
tools=ue.AssetToolsHelpers.get_asset_tools()
source=Path(__file__).resolve().parent
def get_mesh(label):
    target=base+'/Models/'+label
    if not lib.does_asset_exist(target):
        task=ue.AssetImportTask()
        for key,value in dict(filename=str(source/(label+'.fbx')),destination_path=base+'/Models',destination_name=label,automated=True,save=True,replace_existing=False).items():
            task.set_editor_property(key,value)
        tools.import_asset_tasks([task])
    obj=lib.load_asset(target)
    if not isinstance(obj,ue.StaticMesh):
        raise RuntimeError('Inspect import in '+target)
    return obj

def point(x,y,z):
    return ue.Vector(x*100,y*100,z*100)

if not ue.EditorLoadingAndSavingUtils.save_dirty_packages_with_dialog(True,True):
    raise RuntimeError('Cancel before changing maps')
for kind,width,height in [('Air',20,33),('Sea',66,0),('Tank',11,0),('Infantry',3,0)]:
    path=base+'/GC_'+kind
    if lib.does_asset_exist(path):
        continue
    meshes=[get_mesh(prefix+'_'+kind) for prefix in ('Arena','TR','GR')]
    if not levels.new_level(path):
        raise RuntimeError(path)
    for i,obj in enumerate(meshes):
        pos=point(0,(i-1.5)*width*.68,height+.035) if i else point(0,0,0)
        a=actors.spawn_actor_from_object(obj,pos)
        a.set_actor_label(obj.get_name())
    sun=actors.spawn_actor_from_class(ue.DirectionalLight,point(0,0,120),ue.Rotator(pitch=-42,yaw=132,roll=0))
    sun.get_component_by_class(ue.DirectionalLightComponent).set_editor_property('atmosphere_sun_light',True)
    actors.spawn_actor_from_class(ue.SkyAtmosphere,point(0,0,0))
    actors.spawn_actor_from_class(ue.SkyLight,point(0,0,25))
    eye=point(width*1.24,-width*1.12,height+width*.64)
    rot=ue.MathLibrary.find_look_at_rotation(eye,point(0,0,height+(.95 if kind=='Infantry' else width*.025)))
    ue.get_editor_subsystem(ue.UnrealEditorSubsystem).set_level_viewport_camera_info(eye,rot)
    actors.spawn_actor_from_class(ue.CameraActor,eye,rot)
    if not levels.save_current_level():
        raise RuntimeError('Cannot save '+path)
    ue.log('Saved '+path)
