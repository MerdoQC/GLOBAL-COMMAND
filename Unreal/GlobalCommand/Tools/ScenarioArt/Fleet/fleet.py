import bpy as b,math,os,random
from math import sin,cos,pi
from mathutils import Vector
random.seed(543);b.ops.wm.read_factory_settings(use_empty=True)
def mat(name,h,rough=.48,metal=.15):
 m=b.data.materials.new(name);m.use_nodes=True;p=m.node_tree.nodes.get('Principled BSDF')
 m.diffuse_color=tuple((int(h[i:i+2],16)/255)**2.2 for i in [0,2,4])+(1,)
 p.inputs['Base Color'].default_value=m.diffuse_color;p.inputs['Roughness'].default_value=rough;p.inputs['Metallic'].default_value=metal
 return m
M=[mat(str(i),h) for i,h in enumerate('596978 81909c a0adba 384955 151e28 193446 e2e4dc 833931 f3ad52 29353d'.split())]
V=[];F=[];C=[]
def mesh(v,f,c):
 n=len(V);V.extend(v)
 for i,q in enumerate(f):F.append([n+j for j in q]);C.append(c if type(c)==int else c[i])
def stack(rows,c):
 n=len(rows[0]);f=[list(reversed(range(n)))];v=[]
 for j,row in enumerate(rows):
  v+=row
  if j:
   for k in range(n):
    a=(j-1)*n+k;d=(j-1)*n+(k+1)%n;f.append([a,d,d+n,a+n])
 f.append(list(range(len(v)-n,len(v))));mesh(v,f,c)
def box(x,y,z,l,w,h,c=1,top=1):
 stack([[(x+i*l*t/2,y+j*w*t/2,z+k*h/2) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]] for k,t in [(-1,1),(1,top)]],c)
def rod(a,d,r,c=1,n=8,t=1):
 a=Vector(a);d=Vector(d);u=(d-a).normalized();v=u.orthogonal().normalized();w=u.cross(v)
 stack([[p+(v*cos(i*2*pi/n)+w*sin(i*2*pi/n))*r*f for i in range(n)] for p,f in [(a,1),(d,t)]],c)
def pole(x,y,z,h,r,c=1,n=12,t=1):rod((x,y,z),(x,y,z+h),r,c,n,t)
def finish(name):
 me=b.data.meshes.new(name);me.from_pydata(V,[],F);me.update();o=b.data.objects.new(name,me);b.context.collection.objects.link(o)
 for m in M:me.materials.append(m)
 for f,i in zip(me.polygons,C):f.material_index=i
 V.clear();F.clear();C.clear();return o
sections=[(-49,4,3.65),(-43,5,3.65),(-33,5.6,3.65),(-18,5.85,3.7),(0,5.95,3.85),(15,5.74,4.35),(26,5.1,4.88),(36,3.8,5.65),(44,2,6.4),(50,.06,7.2)]
rows=[]
for x,w,h in sections:
 rows.append([(x+min(0,z-4)*max(0,x-29)*.023,w*s,z) for s,z in [(-1,h),(-.91,.2),(-.88,-.5),(-.66,-2.7),(-.34,-3.6),(.34,-3.6),(.66,-2.7),(.88,-.5),(.91,.2),(1,h)]])
stack(rows,[0]+[0,4,7,7,7,7,7,4,0,3]*9+[0])
for side in [-1,1]:
 for (x,w,h),(xx,ww,hh) in zip(sections,sections[1:]):
  for dz in [.04,.54,1.03]:rod((x,side*w,h+dz),(xx,side*ww,hh+dz),.039 if dz else .06,2,5)
  count=math.ceil((xx-x)/1.9)
  for j in range(count):
   a=j/count;pole(x+a*(xx-x),side*(w+a*(ww-w)),h+a*(hh-h),1.04,.034,2,5)
 for i in range(-21,14):
  rod((i*2,side*5.69,2.93),(i*2,side*5.83,2.93),.119,4)
for x,l,w,z,h in [(-22,31,8,3.6,2.8),(2,27,8.9,3.82,3.4),(7,13,7.5,7.2,3),(8,8,6,10.2,2.5),(8,6.7,6.5,12.7,1.85),(-23,9,5.8,6.4,2.3)]:
 box(x,0,z+h/2,l,w,h,1,.94)
 box(x,0,z+h,l+.53,w+.55,.17,3)
 box(x,0,z+h+.1,l+.54,w+.55,.1,2)
 for s in [-1,1]:
  for i in range(int(l/1.45)):
   u=x-l/2+.85+i*1.45
   box(u,s*w*.485,z+h*.7,.93,.14,h*.26,5)
  for a in [-.4,.32]:
   box(x+a*l,s*w*.505,z+.94,.77,.09,1.74,0)
   box(x+a*l,s*w*.524,z+1.32,.36,.04,.22,4)
 for i in range(int(w)):
  box(x+l*.485,i-w/2+.5,z+h*.71,.13,.77,h*.3,5)
 for s in [-1,1]:
  rod((x-l*.5,s*w*.52,z+h+.86),(x+l*.5,s*w*.52,z+h+.86),.035,2)
  for i in range(int(l/1.65)+1):pole(x-l/2+i*1.65,s*w*.52,z+h,.87,.03,2,5)
for x in [-15,-5]:
 pole(x,0,6,6.3,1.91,0,24,.76);pole(x,0,12,1.1,1.55,4,24)
 for z in [8,9.8,11.6]:pole(x,0,z,.12,1.93-(z-6)*.068,2,24)
 for y in [-2,2]:pole(x,y,6,6,.18,2)
for x,z,h in [(5,13,16),(-27,7,13)]:
 pole(x,0,z,h,.32,1,12,.19)
 for s in [-1,1]:
  rod((x-2,s*2,z-2),(x,0,z+h*.5),.14,1)
  rod((x,s*4,z+h*.7),(x,s*2,z-2),.017,3,4)
 for i in range(3):
  zz=z+h*(.36+i*.17);w=2+i
  rod((x,-w,zz),(x,w,zz),.09,2)
  for s in [-1,1]:
   rod((x,0,zz-1.8),(x,s*w,zz),.049,0)
   pole(x,w*s,zz,1.2,.04,3)
 pole(x,0,z+h,.36,.12,8)
for x,z,r in [(21,4.6,2.4),(-40,3.66,1.7),(31,5.35,1.42)]:
 pole(x,0,z,1,r,0,24);pole(x,0,z+1,1.65,r*.91,1,20,.76);pole(x,0,z+2.65,.14,r*.73,2,20)
for s in [-1,1]:
 for x in [-31,-18,-12,-7,-1,3,15]:
  pole(x,s*4.45,4.05,2,.24,2);pole(x,s*4.45,6,.25,.31,0)
 for x in [-21,-11]:
  rod((x-2.9,s*4.2,7.7),(x+2.9,s*4.2,7.7),.72,2,12)
  for d in [-2,2]:rod((x+d,s*4.2,7.7),(x+d+.14,s*4.2,7.7),.75,3,12)
ship=finish('GC_543')
for s in [-1,1]:
 b.ops.object.text_add(location=(40.3,s*2.93,3.73),rotation=(pi/2,0,.22 if s<0 else pi-.22))
 a=b.context.object;a.data.body='543';a.data.size=3.25;a.data.align_x='CENTER';a.data.align_y='CENTER';a.data.extrude=.015;a.data.materials.append(M[6])
b.ops.object.select_all(action='SELECT');b.context.view_layer.objects.active=ship
b.ops.object.convert(target='MESH');b.ops.object.join()
b.ops.object.mode_set(mode='EDIT');b.ops.mesh.select_all(action='SELECT');b.ops.mesh.normals_make_consistent(inside=False);b.ops.object.mode_set(mode='OBJECT')
b.ops.export_scene.fbx(filepath=os.path.abspath('GC_543.fbx'),use_selection=True,mesh_smooth_type='FACE',axis_forward='-Y',axis_up='Z')
b.ops.export_scene.gltf(filepath=os.path.abspath('GC_543.glb'),use_selection=True)
scene=b.context.scene
scene.render.engine='CYCLES';scene.cycles.samples=28;scene.cycles.use_denoising=False
scene.render.resolution_x=1350;scene.render.resolution_y=900;scene.render.resolution_percentage=100
scene.world=b.data.worlds.new('Daylight');scene.world.use_nodes=True
nodes=scene.world.node_tree.nodes;sky=nodes.new('ShaderNodeTexSky');sky.sky_type='NISHITA';sky.sun_elevation=.65;sky.sun_rotation=2.6;sky.sun_disc=False
scene.world.node_tree.links.new(sky.outputs[0],nodes['Background'].inputs[0]);nodes['Background'].inputs[1].default_value=.22
links=scene.world.node_tree.links
coord=nodes.new('ShaderNodeTexCoord')
noise=nodes.new('ShaderNodeTexNoise');noise.inputs['Scale'].default_value=6;noise.inputs['Detail'].default_value=5
vec=nodes.new('ShaderNodeVectorMath');vec.operation='MULTIPLY';vec.inputs[1].default_value=(1,1,3)
links.new(coord.outputs['Generated'],vec.inputs[0]);links.new(vec.outputs[0],noise.inputs[0])
ramp=nodes.new('ShaderNodeValToRGB');ramp.color_ramp.elements[0].position=.435;ramp.color_ramp.elements[1].position=.62
links.new(noise.outputs['Fac'],ramp.inputs[0])
mix=nodes.new('ShaderNodeMixRGB');mix.inputs[2].default_value=(6,6.2,6.5,1)
links.new(ramp.outputs[0],mix.inputs[0]);links.new(sky.outputs[0],mix.inputs[1]);links.new(mix.outputs[0],nodes['Background'].inputs[0])
b.ops.object.light_add(type='SUN',rotation=(.68,.65,0));b.context.object.data.energy=4;b.context.object.data.angle=.13
water=mat('Ocean','123655',.19,.23);M.append(water)
n=water.node_tree.nodes;l=water.node_tree.links
tex=n.new('ShaderNodeTexNoise');tex.inputs['Scale'].default_value=1.8;tex.inputs['Detail'].default_value=5
co=n.new('ShaderNodeTexCoord');l.new(co.outputs['Object'],tex.inputs['Vector'])
bump=n.new('ShaderNodeBump');bump.inputs['Strength'].default_value=.46;bump.inputs['Distance'].default_value=.16
l.new(tex.outputs['Fac'],bump.inputs['Height']);l.new(bump.outputs[0],n.get('Principled BSDF').inputs['Normal'])
def wave(x,y):return .13*sin(.8*x+.3*y)+.1*sin(1.1*y-.6*x)+.055*sin(2*x+1.35*y)
for i in range(401):
 for j in range(301):
  x=130-i*.65;y=-92+j*.65
  V.append((x,y,wave(x,y)))
  if i*j:
   k=len(V)-1;F.append([k,k-301,k-302,k-1]);C.append(9)
sea=finish('Swell')
for q in sea.data.polygons:q.use_smooth=True
box(0,0,-.32,14000,14000,.1,9);finish('Horizon')
for s in [-1,1]:
 for i in range(8500):
  x=random.uniform(-96,49) if i<6400 else random.uniform(33,49);a=(49-x)/145
  y=s*(min(5.6,(50-x)*.32)+a*12+random.gauss(0,.5+4*a))
  z=wave(x,y)+random.uniform(-.13,.08)
  if x>33:z+=random.random()**3*2.05*sin((50-x)*.18)
  r=random.uniform(.06,.55)
  mesh([(x-r,y,z),(x,y-r*.7,z),(x+2*r,y,z+.05),(x,y+r*.8,z),(x,y,z+r*.42)],[[0,1,4],[1,2,4],[2,3,4],[3,0,4]],6)
wake=finish('Wake')
for x,y,ang in [(-225,-24,.12),(-114,136,.69)]:
 for ob in [ship,wake]:
  q=ob.copy();b.context.collection.objects.link(q);q.location=(x,y,0);q.rotation_euler.z=ang
b.ops.object.camera_add(location=(112,-34,6))
cam=b.context.object;scene.camera=cam;cam.rotation_euler=(Vector((14,0,8))-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.lens=41;cam.data.clip_end=15000
scene.render.filepath=os.path.abspath('Fleet.png')
b.ops.wm.save_as_mainfile(filepath=os.path.abspath('GC_Fleet.blend'))
b.ops.render.render(write_still=True)
