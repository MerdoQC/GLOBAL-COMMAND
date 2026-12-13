"""Run: blender -b -t 4 --python generate_civil_models.py -- --output ./GeneratedVehicles
Original fictional civilian display assets. Blender 4.x/5.x.
"""
import bpy
import math
import argparse
import sys
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("--output", default="GeneratedVehicles")
args = parser.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else [])
out = Path(args.output).resolve()
out.mkdir(parents=True, exist_ok=True)

def material(name, color, metallic=0.0, roughness=0.45):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.use_nodes = True
    p = m.node_tree.nodes.get("Principled BSDF")
    p.inputs["Base Color"].default_value = (*color, 1)
    p.inputs["Metallic"].default_value = metallic
    p.inputs["Roughness"].default_value = roughness
    return m

body = material("Slate enamel", (0.19,0.32,0.38), 0.35)
trim = material("Amber trim", (0.82,0.35,0.04), 0.15)
glass = material("Tinted glazing", (0.025,0.07,0.10), 0.5,0.17)
rubber = material("Rubber", (0.025,0.025,0.025),0,0.85)
metal = material("Brushed alloy", (0.45,0.48,0.51),0.75,0.32)
white = material("Ivory lamps", (.85,.87,.78),.15,.22)
red = material("Red marker", (.65,.025,.02),.1,.27)
green = material("Green marker", (.025,.45,.12),.1,.27)

def finish(obj, name, scale, mat, bevel=0):
    obj.name = name
    obj.scale = scale
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    obj.data.materials.append(mat)
    if bevel:
        b = obj.modifiers.new("Rounded edges","BEVEL")
        b.width = bevel
        b.segments = 3
        n = obj.modifiers.new("Weighted normals","WEIGHTED_NORMAL")
    return obj

def box(name, pos, size, mat=body, bevel=.035):
    bpy.ops.mesh.primitive_cube_add(size=1,location=pos)
    return finish(bpy.context.object,name,size,mat,bevel)

def ellipsoid(name,pos,scale,mat=body):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=32,ring_count=16,location=pos)
    obj=finish(bpy.context.object,name,scale,mat)
    for p in obj.data.polygons: p.use_smooth=True
    return obj

def cylinder(name,pos,radius,length,mat=metal,rot=(0,0,0)):
    bpy.ops.mesh.primitive_cylinder_add(vertices=32,radius=radius,depth=length,location=pos,rotation=rot)
    return finish(bpy.context.object,name,(1,1,1),mat,.015)

def air(large):
    length=3.2 if large else 2.5
    ellipsoid("Fuselage",(0,0,1),(length,.52,.55))
    ellipsoid("Cabin glazing",(length*.69,0,1.27),(.65,.43,.23),glass)
    for side in (-1,1):
        wing=box("Wing",(-.15,side*1.35,.92),(1.3,2.45,.14),metal)
        wing.rotation_euler.z=side*.22
        cylinder("Civil nacelle",(.25,side*1.13,.65),.24,.95,metal,(0,math.pi/2,0))
        box("Side stripe",(0,side*.48,1.02),(length*1.3,.025,.10),trim,.008)
    for side in (-1,1):
        for i in range(4 if large else 3):
            x = -.45 + i*.32
            box("Passenger window",(x,side*.51,1.17),(.20,.035,.15),glass,.025)
        ellipsoid("Wingtip marker",(-.15,side*2.45,.94),(.13,.08,.065),red if side<0 else green)
    box("Tailplane",(-length*.78,0,1.12),(.75,1.8,.11),metal)
    box("Vertical tail",(-length*.79,0,1.57),(.55,.13,.95),body)
    for x,y in ((1.5,0),(-.8,-.52),(-.8,.52)):
        cylinder("Landing wheel",(x,y,.26),.22,.18,rubber,(math.pi/2,0,0))

def land(large):
    box("Chassis",(0,0,.62),(3.9,1.65,.55),metal)
    box("Cabin",(1.2,0,1.25),(1.2,1.6,1.0),body,.09)
    box("Windscreen",(1.82,0,1.46),(.035,1.35,.42),glass,.01)
    box("Cargo body",(-.55,0,1.28 if large else .93),(2.15,1.62,1.1 if large else .35),body,.06)
    for x in (-1.35,0,1.35):
        for y in (-.91,.91):
            cylinder("Tire",(x,y,.43),.43,.29,rubber,(math.pi/2,0,0))
            cylinder("Hub",(x,y*1.14,.43),.20,.04,metal,(math.pi/2,0,0))
    for y in (-.84,.84):
        box("Trim",(-.55,y,1.12),(1.9,.025,.12),trim,.008)

    box("Front bumper",(1.98,0,.65),(.18,1.78,.23),metal,.025)
    box("Radiator grille",(1.83,0,1.04),(.04,.75,.25),rubber,.015)
    for side in (-1,1):
        box("Headlight",(1.88,side*.61,1.02),(.06,.28,.20),white,.025)
        box("Rear marker",(-1.98,side*.65,.75),(.07,.25,.16),red,.02)
        box("Side window",(1.2,side*.81,1.48),(.65,.035,.38),glass,.025)
        box("Mirror arm",(1.65,side*.98,1.42),(.08,.36,.07),metal,.012)
        box("Mirror",(1.65,side*1.15,1.42),(.16,.08,.22),glass,.02)
        box("Cab step",(1.2,side*.94,.57),(.62,.25,.09),metal,.015)
        for x in (-1.35,0,1.35):
            box("Mudguard",(x,side*.91,.94),(.88,.38,.09),rubber,.035)

def sea(large):
    ellipsoid("Hull",(0,0,.48),(3.1,1.0,.48),body)
    box("Deck",(0,0,.91),(4.8,1.65,.15),metal)
    box("Bridge",(-1.45,0,1.38),(1.2,1.45,.8),body)
    box("Bridge glazing",(-.83,0,1.57),(.03,1.25,.25),glass,.008)
    for x in (-.25,.65,1.55):
        box("Cargo or passenger module",(x,0,1.25 if large else 1.13),(.75,1.25,.55 if large else .32),trim,.04)
    cylinder("Navigation mast",(-1.45,0,2.08),.035,.7,metal)
    for y in (-.78,.78):
        box("Deck railing",(0,y,1.11),(4.5,.035,.035),metal,.005)

    for side in (-1,1):
        box("Bridge side glazing",(-1.45,side*.74,1.57),(.85,.04,.25),glass,.02)
        for x in (-2.1,-1.1,0,1.1,2.1):
            cylinder("Rail stanchion",(x,side*.78,1.02),.025,.25,metal)
        box("Navigation marker",(-.95,side*.77,1.85),(.13,.09,.12),red if side<0 else green,.02)
    for x in (-2.15,2.15):
        for y in (-.5,.5):
            cylinder("Mooring bollard",(x,y,1.09),.08,.20,metal)
    box("Bridge roof",(-1.45,0,1.83),(1.35,1.55,.10),metal,.025)
    ellipsoid("Radar dome",(-1.45,0,2.46),(.14,.14,.12),white)

def export(name, builder, large):
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    builder(large)
    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active=bpy.context.selected_objects[0]
    bpy.ops.object.convert(target="MESH")
    bpy.ops.object.join()
    obj=bpy.context.object
    obj.name="SM_"+name
    bpy.ops.object.origin_set(type="ORIGIN_GEOMETRY",center="BOUNDS")
    obj.location=(0,0,0)
    folder=out/name
    folder.mkdir(exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(folder/(name+".blend")))
    bpy.ops.export_scene.fbx(filepath=str(folder/("SM_"+name+".fbx")),use_selection=True,apply_unit_scale=True,axis_forward="-Y",axis_up="Z")
    # Export reduced meshes as independent FBX files for Unreal LOD import.
    for level,ratio in ((1,.6),(2,.3)):
        low=obj.copy()
        low.data=obj.data.copy()
        bpy.context.collection.objects.link(low)
        bpy.ops.object.select_all(action="DESELECT")
        low.select_set(True)
        bpy.context.view_layer.objects.active=low
        mod=low.modifiers.new("LOD simplification","DECIMATE")
        mod.ratio=ratio
        bpy.ops.object.modifier_apply(modifier=mod.name)
        bpy.ops.export_scene.fbx(filepath=str(folder/("SM_"+name+"_LOD"+str(level)+".fbx")),use_selection=True,apply_unit_scale=True,axis_forward="-Y",axis_up="Z")
        bpy.data.objects.remove(low,do_unlink=True)

for name,builder,large in [("Aero_A100",air,False),("Aero_A200",air,True),("Terra_T60",land,False),("Terra_T80",land,True),("Maris_M40",sea,False),("Maris_M70",sea,True)]:
    export(name,builder,large)
print("Generated six fictional civilian model sources and FBX LOD variants:",out)
