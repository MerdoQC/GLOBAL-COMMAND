"""Unreal editor Python script; run through the local asset pipeline.
Never overwrite an existing vehicle unless GC_REPLACE_MODELS=1.
"""
import os
from pathlib import Path
import json
import unreal

root = Path(os.environ["GC_VEHICLE_SOURCE"]).resolve()
replace = os.environ.get("GC_REPLACE_MODELS") == "1"
names = ["Aero_A100","Aero_A200","Terra_T60","Terra_T80","Maris_M40","Maris_M70"]
report = []
report_path = root / "unreal_import_report.json"

def import_vehicle(name):
    folder = "/Game/Vehicles/" + name
    asset = "SM_" + name
    path = folder + "/" + asset
    source = root / name / (asset + ".fbx")
    lods = [root / name / (asset + "_LOD" + str(i) + ".fbx") for i in (1,2)]
    for file in [source,*lods]:
        if not file.is_file() or not file.stat().st_size:
            raise RuntimeError("Missing source: " + str(file))
    if unreal.EditorAssetLibrary.does_asset_exist(path) and not replace:
        existing = unreal.EditorAssetLibrary.load_asset(path)
        if not isinstance(existing, unreal.StaticMesh):
            raise RuntimeError("Existing asset is not a static mesh: " + path)
        subsystem = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        count = subsystem.get_lod_count(existing)
        if count < 3:
            raise RuntimeError("Existing model lacks required LODs; reimport with replacement: " + path)
        return {"name":name,"status":"skipped_existing","asset":path,"lod_count":count}
    task = unreal.AssetImportTask()
    for key,value in {
        "filename":str(source),"destination_path":folder,
        "destination_name":asset,"automated":True,
        "replace_existing":replace,"save":False
    }.items():
        task.set_editor_property(key,value)
    options = unreal.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type",False)
    options.set_editor_property("mesh_type_to_import",unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property("import_mesh",True)
    options.set_editor_property("import_as_skeletal",False)
    options.set_editor_property("import_materials",True)
    options.set_editor_property("import_textures",False)
    options.static_mesh_import_data.set_editor_property("combine_meshes",True)
    task.set_editor_property("options",options)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = unreal.EditorAssetLibrary.load_asset(path)
    if not isinstance(mesh,unreal.StaticMesh):
        raise RuntimeError("Expected static mesh not found: "+path)
    subsystem = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    for index,file in enumerate(lods,1):
        actual = subsystem.import_lod(mesh,index,str(file))
        if actual != index:
            raise RuntimeError("LOD import failed: "+str(file))
    if subsystem.get_lod_count(mesh) < 3:
        raise RuntimeError("Incomplete LOD chain: " + path)
    if not unreal.EditorAssetLibrary.save_loaded_asset(mesh,False):
        raise RuntimeError("Could not save "+path)
    unreal.EditorAssetLibrary.save_directory(folder,only_if_is_dirty=True,recursive=True)
    return {"name":name,"status":"imported","asset":path,"lod_count":subsystem.get_lod_count(mesh)}

for name in names:
    try:
        report.append(import_vehicle(name))
    except Exception as exc:
        unreal.log_error(name+": "+str(exc))
        report.append({"name":name,"status":"error","message":str(exc)})
report_path.write_text(json.dumps(report,indent=2),encoding="utf-8")
if any(r["status"]=="error" for r in report):
    raise RuntimeError("Vehicle import incomplete; see "+str(report_path))
unreal.log("Vehicle import completed: "+str(report_path))
