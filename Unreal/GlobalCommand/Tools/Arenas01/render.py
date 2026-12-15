import bpy as b,os
from mathutils import Vector
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene;s.render.engine='CYCLES';s.cycles.samples=16;s.cycles.use_denoising=False;s.render.resolution_x=720;s.render.resolution_y=410;s.render.resolution_percentage=100
s.world=b.data.worlds.new("cloud");s.world.color=(.65,.72,.85)
b.ops.object.light_add(type='SUN',rotation=(.5,-.55,-.3));b.context.object.data.energy=3
b.ops.object.camera_add();s.camera=b.context.object;s.camera.data.lens=31;s.camera.data.clip_end=2500
for k,d,h in [('Air',20,33),('Sea',66,0),('Infantry',3,0),('Tank',11,0)]:
 objs=[]
 for i,p in enumerate(['Arena','TR','GR']):
  b.ops.import_scene.fbx(filepath=os.path.abspath(p+'_'+k+'.fbx'))
  o=b.context.selected_objects[0];objs.append(o)
  print('CHECK',p,k,o.dimensions[:])
  if i:o.location=(0,(i-1.5)*d*.68,h+.035)
 s.camera.location=(d*1.24,-d*1.12,h+d*(.64 if k!='Air' else .55))
 s.camera.rotation_euler=(Vector((0,0,h+(1 if k=='Infantry' else d*.025)))-s.camera.location).to_track_quat('-Z','Y').to_euler()
 s.render.filepath=os.path.abspath(k+'.png');b.ops.render.render(write_still=True)
 for o in objs:b.data.objects.remove(o,do_unlink=True)
