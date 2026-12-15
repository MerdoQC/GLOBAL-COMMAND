import bpy as b,math,os
from math import sin,cos,pi
from mathutils import Vector
b.ops.wm.read_factory_settings(use_empty=True)
M=[]
for i,(name,h) in enumerate(zip('Graphite Skin Edge Frame Glass Panel Alloy Frost Light'.split(),'252d37 48515a 667077 161c23 15232c 38434c 806f60 9eafb5 a52e32'.split())):
 m=b.data.materials.new(name);m.use_nodes=True;bs=m.node_tree.nodes.get('Principled BSDF')
 m.diffuse_color=tuple((int(h[k:k+2],16)/255)**2.2 for k in (0,2,4))+(1,)
 bs.inputs['Base Color'].default_value=m.diffuse_color;bs.inputs['Metallic'].default_value=.65 if i in [4,6] else .32;bs.inputs['Roughness'].default_value=.13 if i==4 else .49
 M.append(m)
def obj(name,V,F,c,bev=0,smooth=False):
 me=b.data.meshes.new(name);me.from_pydata(V,[],F);me.update()
 o=b.data.objects.new(name,me);b.context.collection.objects.link(o);me.materials.append(M[c])
 if smooth:
  for f in me.polygons:f.use_smooth=True
 if bev:
  q=o.modifiers.new('Edges','BEVEL');q.width=bev;q.segments=3
 return o
def loft(name,rows,c,y=0,n=36,e=.79):
 V=[];F=[]
 def p(a):return math.copysign(abs(a)**e,a)
 for j,(x,w,h,z) in enumerate(rows):
  for i in range(n):
   t=2*pi*i/n;V.append((x,y+w*p(cos(t)),z+h*p(sin(t))))
   if j:
    k=(j-1)*n+i;l=(j-1)*n+(i+1)%n;F.append([k,l,l+n,k+n])
 F+=[list(reversed(range(n))),list(range(len(V)-n,len(V)))]
 return obj(name,V,F,c,0,True)
def panel(P,c,h=.008,be=.003,name='Panel'):
 n=len(P);V=[(x,y,z+d) for d in [-h/2,h/2] for x,y,z in P];F=[list(reversed(range(n))),list(range(n,2*n))]
 for i in range(n):j=(i+1)%n;F.append([i,j,j+n,i+n])
 return obj(name,V,F,c,be)
def line(a,d,c,w=.012):
 a=Vector(a);d=Vector(d);q=(d-a).normalized().cross(Vector((0,0,1))).normalized()*w
 panel([a-q,d-q,d+q,a+q],c,.006,0)
loft('Body',[(-6.4,.76,.74,.05),(-5.6,.94,.89,.05),(-4,1.35,.95,.02),(-2,1.58,1.03,-.01),(.5,1.65,.98,-.03),(2.6,1.41,.87,-.09),(3.5,1.06,.78,-.12),(5,.86,.64,-.13),(6.3,.64,.46,-.12),(7.4,.28,.21,-.1),(7.97,.018,.018,-.08)],1)
loft('Spine',[(-6,.45,.13,.65),(-4,.77,.25,.78),(-1,.78,.32,.83),(2,.69,.35,.74),(4.3,.57,.28,.55),(5,.35,.14,.5)],5)
loft('Canopy seal',[(2.4,.44,.13,.78),(3.5,.68,.42,.77),(4.6,.61,.41,.65),(5.6,.48,.2,.54),(5.95,.28,.1,.46)],0)
loft('Canopy',[(2.8,.18,.16,1),(3.42,.54,.42,.99),(4.14,.59,.57,.9),(4.8,.56,.5,.79),(5.35,.45,.33,.69),(5.8,.26,.09,.61)],4,e=1)
loft('Arch',[(3.47,.555,.45,.99),(3.53,.563,.471,.98)],0,e=1)
loft('Rear',[(-7.16,.57,.57,.05),(-6.9,.69,.69,.05),(-6.36,.77,.77,.05)],6,e=1)
loft('Inset',[(-7.18,.54,.54,.05),(-7.14,.54,.54,.05)],3,e=1)
for i in range(24):
 t=i*pi/12
 def pt(a,r,x):return (x,r*cos(a),.05+r*sin(a))
 obj('Fluting',[pt(t,.78,-6.39),pt(t+.24,.78,-6.39),pt(t+.225,.591,-7.18),pt(t+.02,.591,-7.18)],[(0,1,2,3)],0 if i%2 else 5)
for s in [-1,1]:
 def wing(poly,z,c,h=.01):
  panel([(x,s*y,z) for x,y in (poly if s>0 else poly[::-1])],c,h,min(.022,h*.25))
 wing([(-6.3,.53),(-5.55,1.8),(-3,2.23),(2.85,1.39),(3.66,.77),(0,.54)],.13,5,.45)
 loft('Shoulder',[(-5.8,.18,.17,.13),(-4,.58,.49,.05),(-1,.79,.65,.02),(1.8,.63,.65,-.05),(3.21,.42,.44,-.08)],1,s*1.09,20,.65)
 loft('Inset',[(3.2,.365,.36,-.08),(3.25,.33,.32,-.08)],3,s*1.09,16,.6)
 wing([(-3.65,1.18),(-3.98,6.25),(-2.14,6.25),(2.51,1.18)],.17,1,.21)
 wing([(-3.93,6.21),(-2.17,6.21),(2.48,1.19),(2.19,1.21),(-2.34,6.01),(-3.9,6.01)],.28,2)
 wing([(-3.69,1.74),(-3.95,6),(-3.18,6),(-2.94,1.74)],.28,5)
 for i in range(9):
  y=2+i*.435;x=1.38-i*.404
  line((-3.08,y*s,.285),(x,y*s,.285),5,.009)
 for a,d in [((-3.08,1.93),(-3.23,6)),((-3.08,4.67),(-1.28,4.67)),((-1.28,4.67),(1.29,1.96)),((1.29,1.96),(-3.08,1.93))]:
  line((*[a[0],s*a[1]],.293),(d[0],s*d[1],.293),2,.032)
 wing([(-2.61,6.18),(-2.36,6.18),(-2.36,6.24),(-2.61,6.24)],.292,8 if s<0 else 7)
 wing([(-7.47,.99),(-7.14,3.99),(-6.36,3.99),(-3.75,1.55),(-4,.93)],.09,1,.17)
 line((-7.34,s*1.15,.18),(-7.02,s*3.95,.18),2,.072)
 def fin(poly,c,offset=0,th=.008):
  n=len(poly);V=[(x,s*(1.24+.52*z+offset+o),z) for o in [-th,th] for x,z in poly]
  F=[list(range(n)),list(reversed(range(n,2*n)))]
  for i in range(n):j=(i+1)%n;F.append([j,i,i+n,j+n])
  obj('Fin',V,F,c,.008)
 fin([(-6.52,.29),(-7.39,2.79),(-5.48,2.79),(-3.08,.39)],0,0,.07)
 for side in [-1,1]:
  fin([(-6.5,.45),(-7.27,2.7),(-6.92,2.7),(-5.95,.45)],5,.072*side)
  fin([(-5.57,2.56),(-5.47,2.56),(-4.36,1.43),(-4.46,1.43)],7,.074*side)
  fin([(-5.86,.61),(-4.94,.61),(-4.84,.72),(-5.76,.72)],2,.074*side)
 for i in range(8):
  x=-3.2+.51*i
  line((x,s*.94,.87),(x+.19,s*1.21,.75),2,.024)
  line((x+.19,s*1.21,.75),(x+.46,s*1.2,.75),2,.023)
 for j in range(16):
  x=-3.5+.24*j
  line((x,s*.53,1.065),(x+.05,s*.53,1.065),2,.012)
 if s<0:
  from mathutils import Matrix
  for label,x,z,size in [('C',-5.98,1.86,.43),('F',-5.73,1.53,.43),('NAVY',-5.74,.82,.18)]:
   b.ops.object.text_add(location=(x,-1.24-.52*z-.087,z))
   a=b.context.object;a.data.body=label;a.data.size=size;a.data.extrude=.002;a.data.materials.append(M[7])
   a.rotation_euler=Matrix((Vector((1,0,0)),Vector((0,-.52,1)).normalized(),Vector((0,-1,-.52)).normalized())).transposed().to_euler()
 for i in range(6):
  x=-3.7+.78*i
  for t in range(4):
   y=.13+.097*t
   def top(u):
    return .78+(u+4)*.05 if u<-1 else .93-(u+1)*.03
   def high(u,r):return top(u)+(.24+.04*(u+4)/3)*max(0,1-(r/.77)**2.53)**.395
   line((x,y*s,high(x,y)+.011),(x,(y+.097)*s,high(x,y+.097)+.011),2,.018)

b.ops.object.select_all(action='SELECT')
b.context.view_layer.objects.active=b.context.selected_objects[0]
b.ops.object.convert(target='MESH');b.ops.object.join();o=b.context.object;o.name='GC_Shadow'
b.ops.object.mode_set(mode='EDIT');b.ops.mesh.select_all(action='SELECT');b.ops.mesh.normals_make_consistent(inside=False);b.ops.uv.smart_project(island_margin=.003);b.ops.object.mode_set(mode='OBJECT')
b.ops.export_scene.fbx(filepath=os.path.abspath('GC_Shadow.fbx'),use_selection=True,mesh_smooth_type='FACE',axis_forward='-Y',axis_up='Z')
b.ops.export_scene.gltf(filepath=os.path.abspath('GC_Shadow.glb'),use_selection=True)
s=b.context.scene;s.world=b.data.worlds.new('Studio');s.world.color=(.027,.028,.032)
s.render.engine='CYCLES';s.cycles.samples=40;s.cycles.use_denoising=False;s.render.resolution_x=1200;s.render.resolution_y=800;s.render.resolution_percentage=100
for p,w,size,color in [((3,-6,14),2700,10,(1,.96,.88)),((-5,9,6),3100,7,(.68,.82,1)),((-10,-6,4),1300,6,(.94,.95,1)),((10,2,3),700,5,(1,.9,.68))]:
 b.ops.object.light_add(type='AREA',location=p);a=b.context.object;a.rotation_euler=(-Vector(p)).to_track_quat('-Z','Y').to_euler();a.data.energy=w;a.data.size=size;a.data.color=color
b.ops.object.camera_add(location=(-10,-19,14));s.camera=b.context.object;s.camera.rotation_euler=(Vector((-.6,0,.05))-s.camera.location).to_track_quat('-Z','Y').to_euler();s.camera.data.lens=49
b.ops.wm.save_as_mainfile(filepath=os.path.abspath('GC_Shadow.blend'))
s.render.filepath=os.path.abspath('GC_Shadow.png');b.ops.render.render(write_still=True)
