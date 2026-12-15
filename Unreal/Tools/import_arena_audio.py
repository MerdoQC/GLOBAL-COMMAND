"""Run in Unreal Editor Python with GC_AUDIO_SOURCE pointing to generated WAV files."""
import os
import json
from pathlib import Path
import unreal
root=Path(os.environ["GC_AUDIO_SOURCE"])
folder="/Game/Audio/Arena"
names=["FlightLoop","SeaLoop","GroundLoop","Checkpoint","Success","Failure","Impact"]
report=[]
for name in names:
    file=root/(name+".wav")
    if not file.is_file():
        raise RuntimeError("Missing "+str(file))
    path=folder+"/"+name
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        task=unreal.AssetImportTask()
        for key,value in {"filename":str(file),"destination_path":folder,"destination_name":name,"automated":True,"replace_existing":False,"save":True}.items():
            task.set_editor_property(key,value)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset=unreal.EditorAssetLibrary.load_asset(path)
    if not isinstance(asset,unreal.SoundWave):
        raise RuntimeError("SoundWave not found: "+path)
    asset.set_editor_property("looping",name.endswith("Loop"))
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset,False):
        raise RuntimeError("Save failed: "+path)
    report.append({"name":name,"asset":path,"looping":bool(asset.get_editor_property("looping"))})
(root/"unreal_audio_report.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
unreal.log("Seven arena sound assets ready.")
