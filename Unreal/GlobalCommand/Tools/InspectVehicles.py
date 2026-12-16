# Lists bounds / materials / tris of every vehicle mesh (finds why e.g. Type23 is invisible).
import unreal
for root in ("/Game/Vehicles", "/Game/Exhibition"):
    if not unreal.EditorAssetLibrary.does_directory_exist(root):
        continue
    for path in unreal.EditorAssetLibrary.list_assets(root, recursive=True, include_folder=False):
        a = unreal.EditorAssetLibrary.load_asset(path)
        if isinstance(a, unreal.StaticMesh):
            b = a.get_bounds()
            mats = [str(m.material_interface.get_name()) if m.material_interface else "NONE" for m in a.static_materials]
            unreal.log("GC-INSPECT %s extent=(%.0f,%.0f,%.0f) origin=(%.0f,%.0f,%.0f) tris=%d mats=%s nanite=%s cpu=%s" % (
                path, b.box_extent.x, b.box_extent.y, b.box_extent.z, b.origin.x, b.origin.y, b.origin.z,
                a.get_num_triangles(0) if hasattr(a, "get_num_triangles") else -1, mats,
                a.get_editor_property("nanite_settings").enabled, a.get_editor_property("allow_cpu_access")))
