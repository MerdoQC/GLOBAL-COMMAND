import bpy as b, math, random,os,numpy as np
from mathutils import Vector,Euler
from math import cos,sin,pi
b.ops.wm.read_factory_settings(use_empty=True)
random.seed(5)
M=[]
for i,h in enumerate('a69b80 585851 302d27 756953 928368 383f42 485d66 d2b789 b29872 6c573d e5d0a5'.split()):
 m=b.data.materials.new('Dune_'+h);m.use_nodes=True;bs=m.node_tree.nodes.get('Principled BSDF')
 m.diffuse_color=tuple((int(h[a:a+2],16)/255)**2.2 for a in (0,2,4))+(1,)
 bs.inputs['Base Color'].default_value=m.diffuse_color;bs.inputs['Roughness'].default_value=.72 if i!=6 else .14
 M.append(m)
rng=np.random.default_rng(33);N=1024;Y,X=np.mgrid[:N,:N]/N
def noise(n,k):
 a=rng.normal(size=(k,n));x=X*n;y=Y*k;i=x.astype(int);j=y.astype(int);x-=i;y-=j
 return (1-y)*((1-x)*a[j,i]+x*a[j,(i+1)%n])+y*((1-x)*a[(j+1)%k,i]+x*a[(j+1)%k,(i+1)%n])
u=noise(6,4)+.25*noise(18,13)+.055*noise(80,70)
for idx in [0,8]:
 rgb=np.zeros((N,N,4),dtype=np.float32);rgb[:,:,3]=1
 rgb[:,:,:3]=[.67,.64,.53] if idx==0 else [.82,.69,.53]
 if idx==0:
  rgb[u>.34,:3]=[.39,.48,.50];rgb[u<-.5,:3]=[.46,.47,.4];rgb[u<-.95,:3]=[.7,.57,.39]
 rgb[:,:,:3]*=(1+.055*noise(27,27)+.04*noise(140,140)+.065*noise(N,N))[:,:,None]
 im=b.data.images.new('Paint'+str(idx),N,N,alpha=False);im.pixels.foreach_set(rgb.ravel());im.filepath_raw=os.path.abspath(im.name+'.png');im.file_format='PNG';im.save();im.pack()
 m=M[idx];t=m.node_tree.nodes.new('ShaderNodeTexImage');t.image=im;m.node_tree.links.new(t.outputs[0],m.node_tree.nodes.get('Principled BSDF').inputs[0])
V=[];F=[];C=[]
def loft(rows,c):
 n=len(rows[0]);j=len(V)
 for a in rows:V.extend(a)
 fs=[list(reversed(range(j,j+n))),list(range(len(V)-n,len(V)))]
 for l in range(len(rows)-1):
  for i in range(n):
   k=j+l*n+i;d=j+l*n+(i+1)%n;fs.append([k,d,d+n,k+n])
 F.extend(fs);C.extend([c]*len(fs))
def box(x,y,z,l,w,h,c=0,r=(0,0,0)):
 R=Euler(r).to_matrix()
 loft([[Vector((x,y,z))+R@Vector((i*l/2,j*w/2,k*h/2)) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]] for k in [-1,1]],c)
def rod(a,d,r,c=0,n=12,t=1):
 a=Vector(a);d=Vector(d);axis=(d-a).normalized();p=axis.orthogonal().normalized();q=axis.cross(p)
 loft([[v+r*scale*(cos(2*pi*i/n)*p+sin(2*pi*i/n)*q) for i in range(n)] for v,scale in [(a,1),(d,t)]],c)
def pole(x,y,z,r,h,c=0,n=24):rod((x,y,z),(x,y,z+h),r,c,n)
def shell(rows,c):
 loft([[(x+a,y,z) for a,y in [(-l,-.72*w),(-l*.85,-w),(.62*l,-w),(l,-.65*w),(l,.65*w),(.62*l,w),(-l*.85,w),(-l,.72*w)]] for x,l,w,z in rows],c)
def finish(name,origin=(0,0,0),bevel=.009,scale=4):
 me=b.data.meshes.new(name);me.from_pydata([Vector(v)-Vector(origin) for v in V],[],F);me.update()
 o=b.data.objects.new(name,me);b.context.collection.objects.link(o);o.location=origin
 for m in M:me.materials.append(m)
 for f,i in zip(me.polygons,C):f.material_index=i
 b.ops.object.select_all(action='DESELECT');o.select_set(True);b.context.view_layer.objects.active=o
 if bevel:
  mod=o.modifiers.new('Soft edges','BEVEL');mod.width=bevel;mod.segments=2;mod.use_clamp_overlap=False;mod.limit_method='ANGLE'
  b.ops.object.modifier_apply(modifier=mod.name)
 uv=me.uv_layers.new(name='UVMap')
 for f in me.polygons:
  axis=max(range(3),key=lambda a:abs(f.normal[a]))
  for i in f.loop_indices:
   p=me.vertices[me.loops[i].vertex_index].co
   uv.data[i].uv=(p[(axis+1)%3]/scale,p[(axis+2)%3]/scale)
 V.clear();C.clear();F.clear();return o
shell([(0,2.83,1.14,.29),(0,3.47,1.39,.92),(-.2,3.05,1.34,1.35)],0)
box(-.45,0,1.36,4.95,2.6,.13)
for s in [-1,1]:
 y=1.43*s
 for i in range(7):
  x=(i-3)*.77
  for r,w,c in [(.377,.52,2),(.313,.56,4),(.252,.58,1),(.198,.605,4),(.106,.64,3)]:
   rod((x,y-w*s/2,.435),(x,y+w*s/2,.435),r,c,32)
  for k in range(8):
   a=k*pi/4;xx=x+.15*cos(a);zz=.435+.15*sin(a);rod((xx,y+s*.295,zz),(xx,y+s*.322,zz),.022,1,6)
 for x in [-2.86,2.86]:
  rod((x,y-.24,.68),(x,y+.24,.68),.325,1,24)
  rod((x,y-.26,.68),(x,y+.26,.68),.228,4,20)
 path=[(-2.45,.052),(2.45,.052),(3.13,.46),(3.23,.73),(3.03,1.04),(-3.03,1.04),(-3.23,.73),(-3.13,.46),(-2.45,.052)]
 for a,d in zip(path,path[1:]):
  dx=d[0]-a[0];dz=d[1]-a[1];length=math.hypot(dx,dz);n=round(length/.142);rot=(0,-math.atan2(dz,dx),0)
  for k in range(n):
   x=a[0]+dx*(k+.5)/n;z=a[1]+dz*(k+.5)/n
   box(x,y,z,length/n*.97,.585,.09,3,rot)
   box(x,y,z,length/n*.66,.41,.113,2,rot)
   box(x,y+s*.295,z,.075,.045,.08,1,rot)
 for k in range(8):
  x=-2.8+k*.8
  box(x,y,1.13,.788,.72,.44)
  box(x,y+s*.367,1.075,.763,.055,.57,0,(.1*s,0,0))
  for d in [-.31,.31]:box(x+d,y+s*.397,1.26,.036,.025,.046,3)
 box(3.18,y,1.04,.46,.75,.113,0,(0,.39,0))
 box(2.8,y,1.37,.29,.34,.165,1)
 rod((2.94,y,1.38),(2.99,y,1.38),.079,10)
 for j in range(4):box(2.77,y+(j-1.5)*.1,1.49,.46,.022,.025,1)
for i in range(16):box(-3+i*.062,0,1.445,.033,2.18,.042,1)
pole(0,0,1.41,1.16,.14,1,48)
base=finish('Dune_Hull',bevel=.004)
shell([(-.13,1.83,1.32,1.53),(-.15,1.98,1.38,1.77),(-.28,1.68,1.12,2.31),(-.3,1.53,.99,2.4)],0)
box(-2.16,0,2.01,.67,2.18,.56)
for s in [-1,1]:
 for k in range(4):
  box(-1.87+.485*k,s*1.28,2.04,.463,.175,.445,0,(.32*s,0,0))
  box(-1.87+.485*k,s*1.39,2.1,.149,.035,.068,1)
 for z in [1.85,2.12,2.37]:rod((-2.51,s*1.15,z),(-1.01,s*1.44,z),.023,1)
 for j in range(5):pole(-2.51+.375*j,s*(1.15+.072*j),1.84,.021,.55,1,6)
 pole(-.38,s*.56,2.35,.394,.17,0,32);pole(-.38,s*.56,2.52,.32,.051,1)
 for j in range(7):
  a=j*2*pi/7;box(-.38+.34*cos(a),s*.56+.34*sin(a),2.48,.08,.136,.075,6,(0,0,a))
 pole(-1.39,s*.78,2.35,.065,.23,1);pole(-1.39,s*.78,2.58,.012,1.14+.33*s,1,6)
box(.45,.46,2.49,.32,.46,.32);box(.62,.46,2.51,.02,.37,.166,6)
rod((1.23,0,1.99),(2.12,0,1.99),.315,1,16,.73)
for i in range(13):
 x=2.1+.32*i;rod((x,0,1.99),(x+.32,0,1.99),.157-i*.002,0 if i%3 else 5,24)
for x in [2.15,3.7,3.77,5.66,6.18]:rod((x,0,1.99),(x+.09,0,1.99),.168,1,24)
rod((6.27,0,1.99),(6.28,0,1.99),.119,2,24)
top=finish('Dune_Upper',(0,0,1.49),.006)
base.select_set(True);b.context.view_layer.objects.active=base
b.ops.export_scene.fbx(filepath=os.path.abspath('GC_Dune.fbx'),use_selection=True,mesh_smooth_type='FACE',axis_forward='-Y',axis_up='Z',path_mode='COPY',embed_textures=True)
b.ops.export_scene.gltf(filepath=os.path.abspath('GC_Dune.glb'),use_selection=True)
box(0,0,-.26,800,800,.5,8)
for s in [-1,1]:
 for j in range(110):
  x=-3-j*.146;box(x,1.43*s,-.009,.073,.54,.007,3)
for i in range(55):
 a=2*pi*i/55;x=260*cos(a);y=260*sin(a)
 rod((x,y,-6),(x,y,random.uniform(2,7)),39,7,12,.57)
for i in range(2900):
 x=random.uniform(-25,16);y=random.uniform(-19,18);r=random.uniform(.008,.058)
 pole(x,y,-.024,r,r*.75,random.choice([3,7,9,8]),5)
finish('Dunes',bevel=0,scale=9)
for x,y in [(6.3,1.3),(-4,5),(2,-6)]+[(random.uniform(-45,14),-random.uniform(8,39)) for _ in range(95)]:
 for j in range(58):
  a=random.random()*2*pi;r=random.uniform(.06,.48)
  rod((x,y,-.03),(x+r*cos(a),y+r*sin(a),random.uniform(.13,.56)),.014,random.choice([3,7,9]),4,.12)
finish('Grass',bevel=0)
s=b.context.scene;s.world=b.data.worlds.new('Desert');s.world.use_nodes=True
n=s.world.node_tree.nodes;sky=n.new('ShaderNodeTexSky');sky.sky_type='NISHITA';sky.sun_elevation=.58;sky.sun_rotation=-.6;sky.sun_disc=False;sky.dust_density=.3;sky.altitude=2400
s.world.node_tree.links.new(sky.outputs[0],n['Background'].inputs[0]);n['Background'].inputs[1].default_value=.24
b.ops.object.light_add(type='SUN',rotation=(-.77,-.52,0));a=b.context.object;a.data.energy=5;a.data.color=(1,.86,.69);a.data.angle=.085
mist=b.data.materials.new('Sand haze');mist.use_nodes=True;nodes=mist.node_tree.nodes;links=mist.node_tree.links
nodes.remove(nodes.get('Principled BSDF'));vol=nodes.new('ShaderNodeVolumeScatter');vol.inputs['Color'].default_value=(.97,.78,.57,1)
coord=nodes.new('ShaderNodeTexCoord');dist=nodes.new('ShaderNodeVectorMath');dist.operation='DISTANCE';dist.inputs[1].default_value=(.5,.5,.5);links.new(coord.outputs['Generated'],dist.inputs[0])
fall=nodes.new('ShaderNodeMath');fall.operation='SUBTRACT';fall.inputs[0].default_value=.5;fall.use_clamp=True;links.new(dist.outputs[1],fall.inputs[1]);links.new(fall.outputs[0],vol.inputs['Density']);links.new(vol.outputs[0],nodes.get('Material Output').inputs['Volume'])
for j in range(7):
 b.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=8,location=(-3.6-j*1.5,random.uniform(-1,1.9),.32))
 a=b.context.object;a.scale=(3,1.45,.8+j*.26);a.data.materials.append(mist)
b.ops.object.camera_add(location=(15,10,1.48));cam=b.context.object;s.camera=cam
cam.rotation_euler=(Vector((.62,0,1.79))-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.lens=55
s.render.engine='CYCLES';s.cycles.samples=30;s.cycles.use_denoising=False;s.render.resolution_percentage=100;s.render.resolution_x=1350;s.render.resolution_y=900
s.render.filepath=os.path.abspath('Dune.png')
b.ops.wm.save_as_mainfile(filepath=os.path.abspath('GC_Dune.blend'));b.ops.render.render(write_still=True)
