import bpy as b,random,math,os
from mathutils import Vector,Euler
from math import sin,pi,cos
b.ops.wm.read_factory_settings(use_empty=True)
random.seed(132);R=random.uniform;I=random.randint;pick=random.choice
M=[]
for i,h in enumerate('a79279 c4b299 908679 62594e 362d27 262628 564437 b7a17e 716b62 b79b82 89715e 565042 292725 93928a 383b39 736f60'.split()):
 m=b.data.materials.new('Street_'+h);m.use_nodes=True;n=m.node_tree.nodes;l=m.node_tree.links;p=n.get('Principled BSDF')
 col=tuple((int(h[t:t+2],16)/255)**2.2 for t in (0,2,4));m.diffuse_color=(*col,1)
 p.inputs['Roughness'].default_value=.8 if i!=12 else .39
 p.inputs['Metallic'].default_value=.52 if i in [5,12,14] else .03
 uv=n.new('ShaderNodeTexCoord');a=n.new('ShaderNodeTexNoise');a.inputs['Scale'].default_value=2.3 if i<11 else 32;a.inputs['Detail'].default_value=7;a.inputs['Roughness'].default_value=.74;l.new(uv.outputs['Object'],a.inputs[0])
 ramp=n.new('ShaderNodeValToRGB');e=ramp.color_ramp.elements;e[0].position=.31;e[1].position=.69;e[0].color=tuple(x*.25 for x in col)+(1,);e[1].color=tuple(x*1.25 for x in col)+(1,);l.new(a.outputs[0],ramp.inputs[0]);l.new(ramp.outputs[0],p.inputs['Base Color'])
 bump=n.new('ShaderNodeBump');bump.inputs['Strength'].default_value=.52;bump.inputs['Distance'].default_value=.085 if i<11 else .002;l.new(a.outputs[0],bump.inputs['Height']);l.new(bump.outputs[0],p.inputs['Normal'])
 M.append(m)
V=[];F=[];C=[]
def loft(rows,c):
 k=len(V);n=len(rows[0]);f=[list(reversed(range(k,k+n)))]
 for j,row in enumerate(rows):
  V.extend(row)
  if j:
   for i in range(n):
    a=k+(j-1)*n+i;d=k+(j-1)*n+(i+1)%n;f.append([a,d,d+n,a+n])
 f.append(list(range(len(V)-n,len(V))));F.extend(f);C.extend([c]*len(f))
def box(x,y,z,w,d,h,c,r=(0,0,0)):
 rot=Euler(r).to_matrix();loft([[Vector((x,y,z))+rot@Vector((i*w*.5,j*d*.5,k*h*.5)) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]] for k in [-1,1]],c)
def rod(a,d,r,c,n=7,t=1):
 a=Vector(a);d=Vector(d);u=(d-a).normalized();v=u.orthogonal().normalized();w=u.cross(v)
 loft([[p+r*scale*(v*cos(i*2*pi/n)+w*sin(i*2*pi/n)) for i in range(n)] for scale,p in [(1,a),(t,d)]],c)
def finish(name,bevel=0):
 me=b.data.meshes.new(name);me.from_pydata(V,[],F);me.update();o=b.data.objects.new(name,me);b.context.collection.objects.link(o)
 for m in M:me.materials.append(m)
 for f,c in zip(me.polygons,C):f.material_index=c
 if bevel:
  q=o.modifiers.new('Edges','BEVEL');q.width=bevel;q.segments=2
 V.clear();F.clear();C.clear();return o
box(0,24,-.155,150,170,.3,10)
def block(x,y,w,d,n,damage=False):
 col=pick([0,1,2,9]);box(x,y,n*1.55,w-.25,d-.25,n*3.1,4)
 for j in range(n):
  z=j*3.1
  box(x,y,z,w+.28,d+.28,.24,8)
  for a in [-1,1]:
   for swap in [0,1]:
    W,D=(w,d) if not swap else (d,w)
    def panel(u,v,H,A,B,Z,c):
     if swap:box(x+a*v,y+u,z+H,B,A,Z,c)
     else:box(x+u,y+a*v,z+H,A,B,Z,c)
    count=round(W/2.8);cell=W/count
    for k in range(count):
     u=-W/2+cell*(k+.5)
     if damage and j>=n-2 and random.random()<.43:continue
     panel(u,D/2,2.68,cell,.18,.84,col)
     panel(u-cell*.37,D/2,1.14,cell*.26,.2,2.28,col)
     panel(u+cell*.38,D/2,1.14,cell*.24,.2,2.28,col)
     if j or k%2:
      panel(u,D/2,.52,cell,.18,1.04,col);panel(u,D/2+.09,1.05,cell*.61,.24,.09,1)
     if random.random()<.55:panel(u,D/2,1.66,.044,.06,1.25,5)
     if random.random()<.35:
      for m in range(6):panel(u,D/2,2.18-m*.095,cell*.5,.088,.062,3)
     if j and random.random()<.16:
      panel(u,D/2+.52,.11,cell,1.08,.19,2)
      for h in [.48,.96]:panel(u,D/2+1,h,cell,.04,.044,5)
      for m in range(8):panel(u-cell*.45+m*cell*.13,D/2+1,.53,.03,.04,.89,5)
 box(x,y,n*3.1,w+.16,d+.16,.24,2)
 box(x-1,y+1,n*3.1+.82,w*.5,d*.52,1.64,col)
 for i in range(9):
  xx=x+R(-w*.45,w*.45);yy=y+R(-d*.45,d*.45);rod((xx,yy,n*3.1),(xx+.15,yy,n*3.1+R(.5,2.5)),.027,5)
for a in [-1,1]:
 for j in range(6):
  if j==0 and a<0:continue
  block(a*R(12.9,15.2),4+j*9,8.8,8.35,I(2,3),True)
for x in range(-30,32,10):block(x,63,9.5,12,I(2,4),True)
block(2,41,11,9,2,True)
for j in range(4):
 box(-8.5,4,3*j,6.1,8,.28,2,(0,R(-.1,.1),0))
 box(-8.6,7.8,3*j+1.42,6.3,.35,2.84,0)
 for i in range(8):
  if i<4-j:box(-5.5,i+.3,3*j+1.46,.36,1,2.98,0)
 for x in [-9,-6]:
  box(x,2.5,j*3+1.5,.4,.4,3,3)
for j in range(19):
 box(-5.35,4+j*.18,R(4.2,7.4),.43,.19,R(.25,1.5),pick([0,2,3]),(R(-.24,.24),.15,0))
for i in range(30):
 x=R(-6,-3.9);y=R(4,7)
 rod((x,y,2),(x+.8,y,R(3.2,5.9)),.023,5)
finish('Quarter',.024)
def stone(x,y,z,r):
 rot=Euler((R(-1,1),R(-1,1),R(-3,3))).to_matrix()
 loft([[Vector((x,y,z))+rot@Vector((r*cos(t)*R(.67,1.3),r*sin(t)*R(.51,.9),r*h*R(.18,.52))) for t in [0,1.25,2.51,3.77,5.03]] for h in [-1,1]],pick([0,2,2,3,3,8,10]))
for i in range(7400):
 x=R(-6.6,1);y=R(.6,11);h=max(0,1-((x+5.45)/6.55)**2-((y-5.55)/5.1)**2)
 if h:stone(x,y,h*3.14*R(.69,1),R(.04,.35))
for i in range(77):
 x=R(-5.4,-.25);y=R(2,9);h=max(0,1-((x+5.45)/6.55)**2-((y-5.55)/5.1)**2)
 box(x,y,h*3.06,R(.4,1.84),R(.23,1.13),R(.09,.25),pick([0,2,3,8]),(R(-1,1),R(-.5,1.25),R(-1,1)))
for j in range(6500):
 x=R(-7,7);y=R(.3,37);r=R(.018,.096)*(3.3 if abs(x)>4.65 else 1);stone(x,y,.21*r,r)
for i in range(70):
 box(R(-5,6),R(0,32),.014,R(.02,.08),R(.45,2),.025,3,(0,0,R(-.45,.45)))
finish('Rubble')
for side in [1,-1]:
 last=None
 for j in range(6):
  x=side*R(4.3,5.8);y=j*11+R(1,4);z=R(7,9.8);tilt=R(-.64,.64)
  rod((x+tilt,y,0),(x,y,z),.13,6,10,.63);box(x,y,z-.42,2.15,.12,.14,6)
  for d in [-.9,.1,.9]:
   rod((x+d,y,z-.42),(x+d,y,z-.14),.055,5)
   if last:
    p=Vector(last)+Vector((d,0,-.14));a=p;end=Vector((x+d,y,z-.14));sag=R(.45,1.98)
    for k in range(1,19):
     f=k/18;q=p.lerp(end,f)-Vector((0,0,4*sag*f*(1-f)));rod(a,q,.018,5,5);a=q
  last=(x,y,z)
for j in range(3):
 a=Vector((-5,8+j*.2,7.2))
 for k in range(1,31):
  t=k/30;q=Vector((-5+10*t,8+5*t+.2*j,7.2+t-4*(2+j*.25)*t*(1-t)));rod(a,q,.018,5,5);a=q
finish('Lines')
b.ops.object.select_all(action='SELECT');b.context.view_layer.objects.active=b.context.selected_objects[0]
b.ops.export_scene.fbx(filepath=os.path.abspath('GC_Street.fbx'),use_selection=True,mesh_smooth_type='FACE')
# Foreground silhouette for the still only
rod((-.21,.13,1.11),(.047,.57,1.44),.089,7,16,.056)
rod((.024,.49,1.378),(.055,.569,1.45),.067,11,16,.79)
for j in range(5):
 rod((.045,.52+j*.016,1.43),(.119,.523+j*.016,1.469),.014,11,10)
rod((.25,.025,1.315),(.067,.83,1.494),.048,12,18,.57)
for i in range(16):
 y=.437+i*.019;x=.254-y*.225;z=1.309+y*.221
 rod((x,y,z),(x-.003,y+.012,z+.003),.042-i*.00045,14,16)
box(.186,.306,1.374,.094,.262,.115,12,(.21,0,.225))
for y in [.224,.423]:
 box(.254-y*.225,y,1.348+y*.22,.058,.022,.109,12,(.21,0,.225))
box(.181,.321,1.467,.051,.226,.022,12,(.21,0,.225))
finish('Foreground',.003)
s=b.context.scene;s.render.engine='CYCLES';s.cycles.samples=28;s.cycles.use_denoising=False
s.cycles.max_bounces=3;s.cycles.volume_bounces=0;s.cycles.sample_clamp_indirect=2.0;s.view_settings.exposure=.54
s.world=b.data.worlds.new('Dust');s.world.use_nodes=True
n=s.world.node_tree.nodes;l=s.world.node_tree.links;bg=n.get('Background');bg.inputs[0].default_value=(1,.94,.86,1);bg.inputs[1].default_value=2.3
b.ops.object.light_add(type='SUN',rotation=(.96,-.4,.19));sun=b.context.object;sun.data.energy=6;sun.data.angle=.16;sun.data.color=(1,.84,.64)
mist=b.data.materials.new('Haze');mist.use_nodes=True;nodes=mist.node_tree.nodes;nodes.remove(nodes.get('Principled BSDF'));vol=nodes.new('ShaderNodeVolumeScatter');vol.inputs[0].default_value=(.91,.85,.79,1);vol.inputs[1].default_value=.013;vol.inputs[2].default_value=.25;mist.node_tree.links.new(vol.outputs[0],nodes.get('Material Output').inputs['Volume'])
b.ops.mesh.primitive_cube_add(location=(0,38,14));a=b.context.object;a.scale=(45,44,17);a.data.materials.append(mist)
b.ops.object.camera_add(location=(0,0,1.62));cam=b.context.object;s.camera=cam;cam.rotation_euler=(Vector((-.022,1,.015))).to_track_quat('-Z','Y').to_euler();cam.data.lens=19
s.render.resolution_x=1200;s.render.resolution_y=675;s.render.resolution_percentage=100
s.view_settings.look='AgX - Medium High Contrast'
s.render.filepath=os.path.abspath('Street.png')
b.ops.wm.save_as_mainfile(filepath=os.path.abspath('GC_Street.blend'))
b.ops.render.render(write_still=True)
