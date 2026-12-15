import bpy as b,os
from mathutils import Vector
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene;s.render.engine='CYCLES';s.cycles.samples=24;s.cycles.use_denoising=False;s.render.resolution_x=720;s.render.resolution_y=410;s.render.resolution_percentage=100
s.world=b.data.worlds.new("cloud");s.world.color=(.65,.72,.85)
b.ops.object.light_add(type='SUN',rotation=(.5,-.55,-.3));b.context.object.data.energy=3.1
s.world.use_nodes=True
nodes=s.world.node_tree.nodes
sky=nodes.new("ShaderNodeTexSky");sky.sky_type="NISHITA";sky.sun_elevation=.39;sky.sun_rotation=-1.2;sky.sun_disc=False
s.world.node_tree.links.new(sky.outputs[0],nodes["Background"].inputs[0])
nodes["Background"].inputs[1].default_value=.26
s.view_settings.exposure=.4
s.view_settings.look="AgX - Medium High Contrast"
b.ops.object.camera_add();s.camera=b.context.object;s.camera.data.lens=31;s.camera.data.clip_end=2500
for k,d,h in [('Air',20,33),('Sea',66,0),('Infantry',3,0),('Tank',11,0)]:
 objs=[]
 for i,p in enumerate(['Arena','TR','GR']):
  b.ops.import_scene.fbx(filepath=os.path.abspath(p+'_'+k+'.fbx'))
  o=b.context.selected_objects[0];objs.append(o)
  print('CHECK',p,k,o.dimensions[:])
  if i:o.location=(0,(i-1.5)*d*.68,h+.035)
 a,t={"Tank":((11,-15,3.1),(0,-2,1.4)),"Infantry":((3.5,-2.4,1.34),(0,-.35,1.03)),"Air":((-21,-13,37),(0,-3,33)),"Sea":((-62,-57,12),(0,-18,4))}[k]
 s.camera.location=a
 s.camera.rotation_euler=(Vector(t)-Vector(a)).to_track_quat('-Z','Y').to_euler()
 s.camera.data.lens=41
 s.render.filepath=os.path.abspath(k+'detail.png');b.ops.render.render(write_still=True)
 for o in objs:b.data.objects.remove(o,do_unlink=True)
