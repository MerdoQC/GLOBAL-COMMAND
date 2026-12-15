import bpy as b, math, random, os
from math import sin,cos,pi
from mathutils import Vector,Euler
out=os.path.dirname(os.path.abspath(__file__))
b.ops.wm.read_factory_settings(use_empty=True)
palette='303a40 687984 a3b0af e6e2d6 bb302b 276596 635f45 333830 9d936c 20282b 4d6a72 ad754e d3ab76 49615b 30677a c59562 755347 667f51 315045 d8a14e'.split()
mats=[]
for i,h in enumerate(palette):
 m=b.data.materials.new('GC_'+h);m.diffuse_color=tuple((int(h[j:j+2],16)/255)**2.2 for j in (0,2,4))+(1,);mats.append(m)
v=[];faces=[];colors=[]
def face(ids,c):faces.append(ids);colors.append(c)
def mesh(points,fs,c,p=(0,0,0),rot=(0,0,0)):
 n=len(v);r=Euler(rot).to_matrix()
 v.extend([Vector(p)+r@Vector(q) for q in points])
 for f in fs:face([n+i for i in f],c)
def loft(rows,c,n=12,axis=0,rot=(0,0,0),p=(0,0,0)):
 pts=[];fs=[]
 for j,(x,y,z,a,d) in enumerate(rows):
  for k in range(n):
   t=2*pi*(k+.5)/n
   pts.append((x,y+a*cos(t),z+d*sin(t)) if axis==0 else (x+a*cos(t),y+d*sin(t),z))
   if j:
    i=(j-1)*n+k;h=(j-1)*n+(k+1)%n;fs.append([i,h,h+n,i+n])
 fs.extend([list(reversed(range(n))),list(range(len(pts)-n,len(pts)))])
 mesh(pts,fs,c,p,rot)
def box(x,y,z,a,d,h,c,r=0):
 loft([(x0,0,0,d*.707107,h*.707107) for x0 in (-a/2,a/2)],c,4,p=(x,y,z),rot=(0,0,r))
def cyl(x,y,z,r,h,c,r2=None,n=12):
 t=r if r2 is None else r2
 loft([(x,y,z-h/2,r,r),(x,y,z+h/2,t,t)],c,n,2)
def plate(poly,z,h,c):
 n=len(poly);fs=[list(reversed(range(n))),list(range(n,2*n))]
 for i in range(n):j=(i+1)%n;fs.append([i,j,j+n,i+n])
 mesh([(x,y,z+q) for q in (-h/2,h/2) for x,y in poly],fs,c)
def save(name):
 me=b.data.meshes.new(name);me.from_pydata(v,[],faces);me.update()
 ids=sorted(set(colors))
 for i in ids:me.materials.append(mats[i])
 for f,c in zip(me.polygons,colors):f.material_index=ids.index(c)
 ob=b.data.objects.new(name,me);b.context.collection.objects.link(ob)
 b.context.view_layer.objects.active=ob;ob.select_set(True)
 b.ops.object.mode_set(mode='EDIT');b.ops.mesh.select_all(action='SELECT');b.ops.mesh.normals_make_consistent(inside=False);b.ops.object.mode_set(mode='OBJECT')
 assert len(me.polygons)>20 and not me.validate()
 b.ops.export_scene.fbx(filepath=os.path.join(out,name+'.fbx'),use_selection=True,axis_forward='-Y',axis_up='Z',add_leaf_bones=False,mesh_smooth_type='FACE')
 ob.select_set(False);print('BUILT',name,len(v));v.clear();faces.clear();colors.clear()
for country,mark,paint in [('TR',4,6),('GR',5,1)]:
 alt=mark==5
 loft([(-6,0,0,.67,.62),(-3,0,.1,1,.83),(1,0,.1,.85,.78),(4,0,0,.62,.56),(7,0,0,.035,.04)],paint,20)
 loft([(1,0,.68,.4,.18),(2.3,0,.81,.52,.55),(3.8,0,.5,.27,.14)],10)
 loft([(-6.45,0,0,.51,.51),(-6,0,0,.68,.66)],9)
 for s in [-1,1]:
  plate([(2,.5*s),(-3.3,s*(5.2 if alt else 4.6)),(-4.6,s*4.6),(-3,.5*s)],.05,.14,paint)
  plate([(-2.9,.4*s),(-5.5,2.6*s),(-6,2.5*s),(-5,.4*s)],.18,.11,2)
  cyl(-2.9,s*3.6,.14,.36,.03,mark)
  cyl(-2.9,s*3.6,.16,.19,.02,3)
 for y in ([-.5,.5] if alt else [0]):
  loft([(-4.3,y,.45,1.5,.13),(-5.35,y,2.3,.62,.07)],paint,8,2)
  loft([(-5.35,y,2.3,.62,.07),(-5.46,y,2.55,.48,.06)],mark,8,2)
 save(country+'_Air')
 loft([(-24,0,1.2,3,1.9),(-14,0,1.2,4.6,2.4),(12,0,1.2,4.5,2.4),(23,0,2,.1,1.6)],1,10)
 for x,w,z in [(-6,12,4),(3,8,5.6),(4,6,7.1)]:
  box(x,0,z,w,5,1.6,2)
  for s in [-1,1]:
   for k in range(-2,3):box(x+k,s*2.52,z,.74,.06,.53,9)
 box(7.05,0,7.1,.16,4.8,.58,10);cyl(1,0,10,.37,5,0,.14);box(1,0,12,.3,4,.16,2)
 for i in range(1+alt):cyl(-6-i*3,0,6,1,3,0);cyl(-6-i*3,0,6.7,1.04,.55,mark)
 for s in [-1,1]:box(0,s*2.58,5.5,1.3,.15,1.5,mark)
 save(country+'_Sea')
 box(0,0,1.03,5.9,2.94,.92,paint)
 for s in [-1,1]:
  box(0,s*1.46,.55,5.6,.54,1,7)
  for k in range(7):
   for rad,off,c in [(.39,1.76,9),(.3,1.81,paint),(.11,1.85,0)]:
    loft([(-.06,0,0,rad,rad),(.06,0,0,rad,rad)],c,14,p=((k-3)*.78,s*off,.43),rot=(0,0,pi/2))
  for i in range(6):box((i-2.5)*.94,s*1.72,1.16,.9,.2,.47,paint)
 loft([(-.3,0,1.45,2,1.52),(-.48,0,2.34,1.47,1.05)],paint,12 if alt else 8,2)
 cyl(-.8,0,2.42,.5,.18,7);box(-.65,0,2.56,.39,.57,.12,mark)
 loft([(1,0,1.94,.22,.22),(4.7,0,1.94,.105,.105)],0)
 save(country+'_Tank')
 for s in [-1,1]:
  x=s*.08
  box(x+.04,s*.14,.09,.32,.18,.18,9)
  loft([(x,s*.14,.14,.09,.09),(0,s*.14,.54,.125,.11),(0,s*.12,1,.15,.12)],paint,10,2)
  box(.095,s*.14,.55,.1,.16,.18,7)
  loft([(x,s*.32,.92,.075,.075),(-.05,s*.34,1.19,.1,.1),(0,s*.26,1.48,.12,.12)],paint,10,2)
  box(0,s*.377,1.36,.12,.025,.095,mark)
  cyl(x,s*.32,.89,.081,.15,9)
 loft([(0,0,.87,.17,.23),(0,0,1.18,.19,.25),(0,0,1.47,.17,.29),(0,0,1.54,.14,.18)],7,12,2)
 box(-.23,0,1.27,.2,.39,.46,paint)
 for i in [-1,0,1]:box(.18,.14*i,1.13,.1,.12,.17,paint)
 cyl(0,0,1.63,.14,.25,16);cyl(0,0,1.77,.18,.17,paint,.125);box(.12,0,1.68,.095,.22,.077,9)
 save(country+'_Infantry')
def warehouse(x,y,w,d,c):
 box(x,y,3,w,d,6,c);box(x,y,6.12,w+.6,d+.6,.25,0)
 for s in [-1,1]:
  for j in range(-3,4):box(x+j*w/8,y+s*d*.5,4.7,w*.09,.12,1.1,10)
  box(x,y+s*d*.5,1.9,4,.15,3.8,0)
  for j in [-1,1]:box(x+j*w/2,y+s*d*.44,3,.24,.3,6,2)
def ridge(x,y,r,h):
 loft([(x,y,-2,r,r*.82),(x+r*.07,y,h*.45,r*.72,r*.55),(x-r*.12,y,h,r*.23,r*.31)],15,9,2)
for kind in ['Air','Sea','Tank','Infantry']:
 random.seed(47)
 if kind=='Air':
  box(0,0,-1,1250,740,2,17);box(0,0,.04,1060,46,.08,0)
  for i in range(-15,16):box(i*32,0,.1,15,1,.05,3)
  for s in [-1,1]:
   box(0,22*s,.1,1060,.45,.04,3)
   for j in range(7):box(505*s,(j-3)*5,.1,22,2,.05,3)
  for i in range(-4,5):warehouse(50*i,82,41,36,2)
  cyl(0,-65,10,4,20,2,3);cyl(0,-65,21,5,3,10,6);cyl(0,-65,23,6,.6,0)
  for j in range(-5,6):ridge(j*130,299,112,random.uniform(34,99))
 elif kind=='Sea':
  box(0,0,-2,1750,1250,4,14)
  for s in [-1,1]:
   for i in range(-2,3):
    x=i*265;y=s*random.uniform(303,410);ridge(x,y,132,52)
    for k in range(16):
     a=random.random()*6.28;u=x+cos(a)*random.uniform(33,71);w=y+sin(a)*random.uniform(33,71)
     cyl(u,w,34,5,18,18,0,7)
   cyl(0,s*168,1,22,6,16,16);cyl(0,s*168,16,5,24,3,3);cyl(0,s*168,29,4,3,4);cyl(0,s*168,32,3,3,10);cyl(0,s*168,35,4,3,4,0)
 elif kind=='Tank':
  box(0,0,-1,620,480,2,12)
  for s in [-1,1]:
   for i in range(-4,5):ridge(i*66,s*185,random.uniform(44,71),random.uniform(19,45))
   for i in range(4):
    x=(i-1.5)*28;y=s*89;cyl(x,y,7,11,14,2);cyl(x,y,11,11.1,1,11);cyl(x,y,15,11,2,2,3)
   warehouse(s*112,30*s,41,25,11)
   for i in range(6):box(i*12-30,35*s,1.5,10,3,3,6+i%3)
 else:
  box(0,0,-.5,240,220,1,2)
  for j in range(-2,3):
   box(0,40*j,.01,240,9,.02,0)
   box(40*j,0,.01,9,220,.02,0)
  for i in range(-2,2):
   for j in range(-2,2):
    x=i*40+20;y=j*40+20
    warehouse(x,y,23,19,random.choice([3,11,15]))
    if (i+j)%2:warehouse(x,y,16,14,3);box(x,y,8.5,13,13,5,3);box(x,y,11.1,14,14,.3,16)
    for s in [-1,1]:
     cyl(x+s*13,y-12,2,.28,4,16);cyl(x+s*13,y-12,5,2,5,18,1)
 save('Arena_'+kind)
