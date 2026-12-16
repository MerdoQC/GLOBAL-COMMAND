"""Clean and re-export the archived ScenarioArt models for Unreal Engine 5.

Run headless, from any directory (never from an untrusted one):

    pip install bpy                       # Blender as a Python module, or use a Blender install
    python -I OptimizeForUE.py            # all models
    python -I OptimizeForUE.py --only GC_Dune
    blender -b -P OptimizeForUE.py -- --only GC_Dune

What it fixes (measured on the archived exports):
  * Faces are exported flat-shaded (mesh_smooth_type='FACE'), so cylinders, barrels,
    wheels and hulls look faceted in UE. Here: weld, then smooth by angle, and export
    hard edges as edge flags ('EDGE') so UE imports proper normals.
  * Exports were fully unwelded (~1.7-2 vertices per triangle). Welding roughly halves
    vertex count, which lowers vertex-shader cost and memory.
  * Degenerate (zero-area) triangles are removed.
  * Packed textures are written to disk so the FBX can embed them.

The original files are never modified; output goes to ./Optimized/.
Axis settings match the existing scripts (forward -Y, up Z), so in-game orientation
logic (GArenaAlignment) does not change.
"""
import argparse
import math
import os
import sys

import bpy  # must come first: it registers the bmesh module when used as a pip module
import bmesh

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "Optimized")

# name -> (source, importer, smooth_angle_degrees, nanite_candidate)
MODELS = {
    "GC_Shadow": ("Jet/GC_Shadow.glb", "gltf", 40.0, False),
    "GC_543": ("Fleet/GC_543.glb", "gltf", 40.0, False),
    "GC_Dune": ("Dune/GC_Dune.glb", "gltf", 40.0, True),
    "GC_Street": ("Street/GC_Street.fbx", "fbx", 50.0, True),
}
WELD_DISTANCE = 1e-4  # metres (0.1 mm)


def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def import_model(path, kind):
    if kind == "gltf":
        bpy.ops.import_scene.gltf(filepath=path)
    else:
        if hasattr(bpy.ops.wm, "fbx_import"):
            bpy.ops.wm.fbx_import(filepath=path)
        else:
            bpy.ops.import_scene.fbx(filepath=path)
    return [o for o in bpy.context.scene.objects if o.type == "MESH"]


def stats(objects):
    tris = verts = smooth = polys = 0
    for o in objects:
        me = o.data
        me.calc_loop_triangles()
        tris += len(me.loop_triangles)
        verts += len(me.vertices)
        polys += len(me.polygons)
        smooth += sum(1 for p in me.polygons if p.use_smooth)
    return dict(tris=tris, verts=verts, smooth_pct=round(100.0 * smooth / max(polys, 1), 1))


def clean_mesh(obj, angle_deg):
    me = obj.data
    bm = bmesh.new()
    bm.from_mesh(me)
    before = len(bm.verts)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=WELD_DISTANCE)
    bmesh.ops.dissolve_degenerate(bm, dist=1e-6, edges=bm.edges)
    bm.normal_update()
    bm.to_mesh(me)
    bm.free()
    me.update()
    # Smooth by angle: smooth everything, then mark edges sharper than the threshold.
    for p in me.polygons:
        p.use_smooth = True
    bm = bmesh.new()
    bm.from_mesh(me)
    limit = math.radians(angle_deg)
    for e in bm.edges:
        e.smooth = True
        if e.is_boundary:
            continue
        if len(e.link_faces) == 2 and e.calc_face_angle(0.0) > limit:
            e.smooth = False
    bm.to_mesh(me)
    bm.free()
    me.update()
    return before - len(me.vertices)


def externalise_images(out_dir):
    tex_dir = os.path.join(out_dir, "Textures")
    for img in bpy.data.images:
        if img.type != "IMAGE" or img.name in ("Render Result", "Viewer Node"):
            continue
        if img.packed_file or not os.path.exists(bpy.path.abspath(img.filepath)):
            os.makedirs(tex_dir, exist_ok=True)
            dest = os.path.join(tex_dir, img.name.replace(" ", "_") + ".png")
            img.filepath_raw = dest
            img.file_format = "PNG"
            img.save()
            if img.packed_file:
                img.unpack(method="USE_ORIGINAL")


def export_fbx(path, has_images):
    for o in bpy.context.scene.objects:
        o.select_set(o.type == "MESH")
    kwargs = dict(
        filepath=path,
        use_selection=True,
        object_types={"MESH"},
        axis_forward="-Y",
        axis_up="Z",
        add_leaf_bones=False,
        mesh_smooth_type="EDGE",
        use_mesh_modifiers=True,
    )
    if has_images:
        kwargs.update(path_mode="COPY", embed_textures=True)
    bpy.ops.export_scene.fbx(**kwargs)


def process(name):
    src, kind, angle, nanite = MODELS[name]
    reset_scene()
    objs = import_model(os.path.join(HERE, src), kind)
    if not objs:
        raise RuntimeError(f"{name}: no mesh objects imported from {src}")
    for o in objs:
        o.rotation_mode = "XYZ"
    before = stats(objs)
    removed = 0
    for o in objs:
        removed += clean_mesh(o, angle)
    after = stats(objs)
    os.makedirs(OUT, exist_ok=True)
    has_images = len([i for i in bpy.data.images if i.type == "IMAGE" and i.name != "Render Result"]) > 0
    externalise_images(OUT)
    dest = os.path.join(OUT, name + ".fbx")
    export_fbx(dest, has_images)
    return dict(name=name, before=before, after=after, welded=removed, nanite=nanite,
                size_mb=round(os.path.getsize(dest) / 1e6, 2), out=dest)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", choices=sorted(MODELS), action="append")
    args = ap.parse_args(argv)
    names = args.only or list(MODELS)
    for n in names:
        r = process(n)
        print(f"{r['name']}: tris {r['before']['tris']} -> {r['after']['tris']}, "
              f"verts {r['before']['verts']} -> {r['after']['verts']} (welded {r['welded']}), "
              f"smooth {r['before']['smooth_pct']}% -> {r['after']['smooth_pct']}%, "
              f"{r['size_mb']} MB, Nanite candidate: {r['nanite']}")


if __name__ == "__main__":
    main(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:])
