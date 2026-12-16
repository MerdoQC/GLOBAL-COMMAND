"""Import the optimized ScenarioArt FBX files into the asset paths the C++ code expects.

Run inside the Unreal Editor (UE 5.x with PythonScriptPlugin, already enabled in the .uproject):
    Tools > Execute Python Script... > this file
or headless:
    UnrealEditor-Cmd GlobalCommand.uproject -ExecutePythonScript="<full path to this file>"

First run OptimizeForUE.py (needs Blender / the bpy module) to create ./Optimized/*.fbx.

STATUS: written against the UE 5 Python API but NOT executed in this repo's UE 5.9 install.
Run once with a single model, read the Output Log, then run the rest. If a property name
differs in your build, the script prints the exception instead of failing silently.

Where they go: /Game/GlobalCommand/Models/<Name>/SM_<Name>. This script does NOT touch
/Game/Vehicles or /Game/Exhibition, which the game catalog (GVehicleVisual.h,
GDisplayHangar.cpp) already loads. Existing assets are never overwritten unless you set
the environment variable GC_REPLACE_MODELS=1 (same convention as import_civil_models.py).
These models are not yet connected to the hangar/arena catalog; that is a separate step.
"""
import os
import traceback
from pathlib import Path

import unreal

SOURCE = Path(__file__).resolve().parent / "Optimized"

BASE = "/Game/GlobalCommand/Models"
REPLACE = os.environ.get("GC_REPLACE_MODELS") == "1"

# fbx name -> options. Jet and ship get an automatic LOD chain; the tank uses Nanite.
MODELS = {
    "GC_Shadow": dict(nanite=False, lods=True, collision=False),
    "GC_Dune": dict(nanite=True, lods=False, collision=False),
    "GC_543": dict(nanite=False, lods=True, collision=False),
}
# Environment-only FBX; not wired to gameplay yet.
ENVIRONMENT = {
    "GC_Street": dict(dest=BASE + "/GC_Street", nanite=True, collision=True),
}

# Fraction of triangles kept per LOD (LOD0 is the full mesh) and the screen size where
# UE switches to it. Starting values for an integrated GPU; tune with `stat gpu`.
LOD_PERCENT = (1.0, 0.5, 0.25, 0.1)
LOD_SCREEN = (1.0, 0.45, 0.2, 0.08)


def make_options(nanite, collision, combine):
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("import_materials", True)
    ui.set_editor_property("import_textures", True)
    ui.set_editor_property("import_animations", False)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    data = ui.static_mesh_import_data
    data.set_editor_property("combine_meshes", combine)
    data.set_editor_property("auto_generate_collision", collision)
    data.set_editor_property("generate_lightmap_u_vs", False)  # no baked lighting for these
    data.set_editor_property("build_nanite", nanite)
    data.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    return ui


def import_one(fbx, dest_dir, dest_name, nanite, collision, combine):
    target = f"{dest_dir}/{dest_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(target) and not REPLACE:
        unreal.log_warning(f"GC import SKIPPED (already exists, set GC_REPLACE_MODELS=1 to replace): {target}")
        return None
    task = unreal.AssetImportTask()
    for key, value in dict(
        filename=str(fbx),
        destination_path=dest_dir,
        destination_name=dest_name,
        automated=True,
        save=True,
        replace_existing=REPLACE,
        options=make_options(nanite, collision, combine),
    ).items():
        task.set_editor_property(key, value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset = unreal.EditorAssetLibrary.load_asset(f"{dest_dir}/{dest_name}")
    if not isinstance(asset, unreal.StaticMesh):
        raise RuntimeError(f"Import of {fbx.name} did not produce a StaticMesh at {dest_dir}/{dest_name}")
    return asset


def build_lods(mesh):
    settings = [
        unreal.EditorScriptingMeshReductionSettings(percent_triangles=p, screen_size=s)
        for p, s in zip(LOD_PERCENT, LOD_SCREEN)
    ]
    options = unreal.EditorScriptingMeshReductionOptions(auto_compute_lod_screen_size=False, reduction_settings=settings)
    unreal.EditorStaticMeshLibrary.set_lods(mesh, options)


def report(mesh, label):
    lib = unreal.EditorStaticMeshLibrary
    lods = lib.get_lod_count(mesh)
    verts = [lib.get_number_verts(mesh, i) for i in range(lods)]
    unreal.log(f"GC import OK: {label}  LODs={lods}  verts per LOD={verts}")


def main():
    for fbx_name, cfg in MODELS.items():
        fbx = SOURCE / (fbx_name + ".fbx")
        if not fbx.exists():
            unreal.log_warning(f"Missing {fbx}. Run OptimizeForUE.py first.")
            continue
        dest = f"{BASE}/{fbx_name}"
        try:
            # combine_meshes True: a vehicle visual is one StaticMesh component.
            mesh = import_one(fbx, dest, f"SM_{fbx_name}", cfg["nanite"], cfg["collision"], combine=True)
            if mesh is None:
                continue
            if cfg["lods"]:
                build_lods(mesh)
                unreal.EditorAssetLibrary.save_loaded_asset(mesh)
            report(mesh, f"{fbx_name} -> {dest}")
        except Exception:
            unreal.log_error(f"GC import FAILED for {fbx_name}\n{traceback.format_exc()}")
    for fbx_name, cfg in ENVIRONMENT.items():
        fbx = SOURCE / (fbx_name + ".fbx")
        if not fbx.exists():
            continue
        try:
            mesh = import_one(fbx, cfg["dest"], f"SM_{fbx_name}", cfg["nanite"], cfg["collision"], combine=False)
            if mesh is not None:
                report(mesh, f"{fbx_name} -> {cfg['dest']}")
        except Exception:
            unreal.log_error(f"GC import FAILED for {fbx_name}\n{traceback.format_exc()}")


main()
