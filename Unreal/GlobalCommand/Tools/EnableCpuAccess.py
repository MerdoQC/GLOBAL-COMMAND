# Run with: UnrealEditor-Cmd.exe GlobalCommand.uproject -run=pythonscript -script=Tools/EnableCpuAccess.py
# Turns on "Allow CPU Access" for the vehicle meshes so runtime tank slicing works in packaged/-game runs.
import unreal

changed = 0
for root in ("/Game/Vehicles", "/Game/Exhibition"):
    if not unreal.EditorAssetLibrary.does_directory_exist(root):
        unreal.log_warning("GC: %s not found" % root)
        continue
    for path in unreal.EditorAssetLibrary.list_assets(root, recursive=True, include_folder=False):
        asset = unreal.EditorAssetLibrary.load_asset(path)
        if not isinstance(asset, unreal.StaticMesh):
            continue
        try:
            if asset.get_editor_property("allow_cpu_access"):
                continue
            asset.set_editor_property("allow_cpu_access", True)
            unreal.EditorAssetLibrary.save_loaded_asset(asset)
            changed += 1
            unreal.log("GC: CPU access enabled on %s" % path)
        except Exception as e:
            unreal.log_warning("GC: %s -> %s" % (path, e))
unreal.log("GC: EnableCpuAccess done, %d meshes changed" % changed)
