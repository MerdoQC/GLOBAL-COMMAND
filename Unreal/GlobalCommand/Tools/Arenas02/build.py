import bpy as b, math, random, os
from math import sin,cos,pi
from mathutils import Vector,Euler
out=os.path.dirname(os.path.abspath(__file__))
b.ops.wm.read_factory_settings(use_empty=True)
palette='303a40 687984 a3b0af e6e2d6 bb302b 276596 635f45 333830 9d936c 20282b 4d6a72 ad754e d3ab76 49615b 30677a c59562 755347 667f51 315045 d8a14e'.split()
mats=[]
for i,h in enumerate(palette):
 m=b.data.materials.new('GC_'+h);m.diffuse_color=tuple((int(h[j:j+2],16)/255)**2.2 for j in (0,2,4))+(1,);mats.append(m)
import numpy as np
rng=np.random.default_rng(37)
N=512
Y,X=np.mgrid[0:N,0:N]/N
def noise(a,d):
 f=rng.normal(size=(d,a));x=X*a;y=Y*d
 i=x.astype(int);j=y.astype(int);x-=i;y-=j
 return (1-y)*((1-x)*f[j,i]+x*f[j,(i+1)%a])+y*((1-x)*f[(j+1)%d,i]+x*f[(j+1)%d,(i+1)%a])
for i,m in enumerate(mats):
 m.use_nodes=True; nodes=m.node_tree.nodes; bs=nodes.get('Principled BSDF')
 bs.inputs['Roughness'].default_value=.24 if i in (10,14) else .65
 bs.inputs['Metallic'].default_value=.35 if i in (0,1,2,6,9) else .05
 a=noise(6,6);f=noise(28,28);g=noise(120,120);j=noise(512,512)
 tone=1+.05*a+.035*f+.025*g+.025*j
 if i in (6,8,7,1):tone+=.22*np.sign(a+.38*f+.12*g)+.13*np.sign(noise(11,8)+.36*f)
 if i in (0,1,2,6,7,8,9,11,16):
  tone-=.23*((Y<.006)|(X<.006));tone-=.12*((X<.020)&(Y*12%1<.08))
 if i in (12,15,17,18):tone=1+.13*a+.11*f+.08*g+.06*j+.065*np.sin(2*pi*(Y*35+a*.45))
 if i==14:tone=1+.12*a+.16*noise(9,60)+.22*noise(28,138)+.13*g+.09*j
 rgb=np.array(m.diffuse_color[:3])**(1/2.2)
 if i==14:rgb=np.array([.10,.34,.43])
 if i==9:rgb=np.array([.19,.205,.22])
 pixels=np.ones((N,N,4),dtype=np.float32);pixels[:,:,:3]=np.clip(tone[:,:,None]*rgb,0,1)
 im=b.data.images.new(m.name,N,N,alpha=False);im.pixels.foreach_set(pixels.ravel());im.filepath_raw=os.path.join(out,m.name+'.png');im.file_format='PNG';im.save()
 tex=nodes.new('ShaderNodeTexImage');tex.image=im;m.node_tree.links.new(tex.outputs[0],bs.inputs['Base Color'])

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
 if not name.startswith('Arena'):
  mod=ob.modifiers.new('Round','BEVEL');mod.width=.009 if 'Infantry' in name else .035;mod.segments=2;mod.limit_method='ANGLE'
  b.ops.object.modifier_apply(modifier=mod.name)
  me=ob.data
 uv=me.uv_layers.new(name="UVMap")
 for f in me.polygons:
  axis=max(range(3),key=lambda a:abs(f.normal[a]))
  scale=(26 if 'Sea' in name or 'Air' in name else 9) if name.startswith('Arena') else (.59 if 'Infantry' in name else 3.4)
  for idx in f.loop_indices:
   q=me.vertices[me.loops[idx].vertex_index].co
   uv.data[idx].uv=(q[(axis+1)%3]/scale,q[(axis+2)%3]/scale)
 b.ops.export_scene.fbx(path_mode='COPY',embed_textures=True,filepath=os.path.join(out,name+'.fbx'),use_selection=True,axis_forward='-Y',axis_up='Z',add_leaf_bones=False,mesh_smooth_type='FACE')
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
 for side in [-1,1]:
  loft([(-6.3,side*.62,.03,.39,.41),(-4,side*.62,0,.53,.53),(1.6,side*.62,0,.35,.42)],0,16)
  for j in range(6):loft([(-6.48+j*.09,side*.62,0,.36,.38),(-6.42+j*.09,side*.62,0,.37,.39)],9,16)
  for j in range(8):box(-3.45,side*(1.2+j*.37),.14,.7,.014,.017,0)
 save(country+'_Air')
 loft([(-24,0,1.2,3,1.9),(-14,0,1.2,4.6,2.4),(12,0,1.2,4.5,2.4),(23,0,2,.1,1.6)],1,10)
 for x,w,z in [(-6,12,4),(3,8,5.6),(4,6,7.1)]:
  box(x,0,z,w,5,1.6,2)
  for s in [-1,1]:
   for k in range(-2,3):box(x+k,s*2.52,z,.74,.06,.53,9)
 box(7.05,0,7.1,.16,4.8,.58,10);cyl(1,0,10,.37,5,0,.14);box(1,0,12,.3,4,.16,2)
 for i in range(1+alt):cyl(-6-i*3,0,6,1,3,0);cyl(-6-i*3,0,6.7,1.04,.55,mark)
 for s in [-1,1]:box(0,s*2.58,5.5,1.3,.15,1.5,mark)
 for side in [-1,1]:
  for i in range(30):
   x=-20+i;box(x,side*3.55,3.82,.05,.05,.81,2)
  box(-5.5,side*3.55,4.2,29,.058,.058,2)
  for i in range(5):box(-16+2*i,side*2.72,4.15,1.6,.48,.77,0)
  for z in [8.1,8.43]:box(4,side*2.45,z,6,.066,.06,2)
 for z in [9,10.5,11.5]:box(1,0,z,.28,4.4,.13,0)
 for i in [-1,1]:cyl(1,i*1.8,11.76,.29,.52,3,.19)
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
 for side in [-1,1]:
  for i in range(37):
   for z in [.04,.93]:box(-2.7+i*.15,side*1.54,z,.125,.61,.072,0)
  for i in range(6):
   box(-2.4+i*.94,side*1.83,1.24,.8,.065,.11,0)
   for q in [-.29,.29]:box(-2.4+i*.94+q,side*1.87,1.25,.04,.03,.045,2)
  for i in range(4):box(-1.72+.54*i,side*1.12,1.94,.49,.22,.46,paint)
 for j in range(12):box(-2.79+j*.074,0,1.51,.045,2,.05,0)
 for j in range(2):cyl(-1.1,j-.47,2.41,.31,.15,7)
 cyl(-1.46,.61,3.06,.019,1.86,9)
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
 for side in [-1,1]:
  box(.015,side*.138,1.417,.35,.055,.18,paint)
  box(.086,side*.136,.524,.122,.163,.143,7)
  cyl(0,side*.143,1.704,.051,.147,7)
  box(.18,side*.06,1.31,.095,.11,.17,paint)
  box(.082,side*.135,.081,.29,.172,.13,7)
 cyl(0,0,1.718,.188,.052,7)
 box(.154,0,1.737,.075,.08,.085,0)
 save(country+'_Infantry')
def warehouse(x,y,w,d,c):
 box(x,y,3,w,d,6,c);box(x,y,6.12,w+.6,d+.6,.25,0)
 for s in [-1,1]:
  for j in range(-3,4):box(x+j*w/8,y+s*d*.5,4.7,w*.09,.12,1.1,10)
  box(x,y+s*d*.5,1.9,4,.15,3.8,0)
  for j in [-1,1]:box(x+j*w/2,y+s*d*.44,3,.24,.3,6,2)
def terrain(w,d,z,c,mode):
 a=168;points=[];fs=[]
 for j in range(a+1):
  for i in range(a+1):
   x=(i/a-.5)*w;y=(j/a-.5)*d
   t=sin(.13*x+.21*y)+.42*sin(.52*x-.16*y)+.19*cos(.71*y+.4*x)
   if mode=='Sea':dz=.14*t+.08*sin(.8*x+.76*y)
   elif mode=='Air':dz=min(1,max(0,(abs(y)-110)/90))*max(0,10+5*t+9*sin(x*.027))
   else:dz=min(1,max(0,(abs(y)-12)/30))*(.6*t+1.3*cos(.093*x))+max(0,abs(y)-110)*(.12+.045*t)
   points.append((x,y,z+dz))
   if i and j:
    k=j*(a+1)+i;fs.append([k-a-2,k-a-1,k,k-1])
 mesh(points,fs,c)
def ridge(x,y,r,h):
 n=48;pts=[];fs=[]
 for j in range(13):
  for i in range(n):
   t=i*pi*2/n;f=1-j/13;u=r*(f**.75)*(.96+.09*sin(t*5)+.04*cos(t*11)+random.random()*.1)
   pts.append((x+cos(t)*u,y+.82*sin(t)*u,h*(1-f)*(.96+.05*sin(4*t)+random.random()*.09)-2))
   if j:
    k=j*n+i;l=j*n+(i+1)%n;fs.append([k-n,l-n,l,k])
 fs.append(list(range(12*n,13*n)))
 mesh(pts,fs,15)
for kind in ['Air','Sea','Tank','Infantry']:
 random.seed(47)
 if kind=='Air':
  terrain(1250,740,0,17,kind);box(0,0,.04,1060,46,.08,0)
  for i in range(-15,16):box(i*32,0,.1,15,1,.05,3)
  for s in [-1,1]:
   box(0,22*s,.1,1060,.45,.04,3)
   for j in range(7):box(505*s,(j-3)*5,.1,22,2,.05,3)
  for i in range(-4,5):warehouse(50*i,82,41,36,2)
  cyl(0,-65,10,4,20,2,3);cyl(0,-65,21,5,3,10,6);cyl(0,-65,23,6,.6,0)
  for j in range(-5,6):ridge(j*130,299,112,random.uniform(34,99))
 elif kind=='Sea':
  terrain(1750,1250,0,14,kind)
  for s in [-1,1]:
   for i in range(-2,3):
    x=i*265;y=s*random.uniform(303,410);ridge(x,y,132,52)
    for k in range(16):
     a=random.random()*6.28;u=x+cos(a)*random.uniform(33,71);w=y+sin(a)*random.uniform(33,71)
     cyl(u,w,34,5,18,18,0,7)
   cyl(0,s*168,1,22,6,16,16);cyl(0,s*168,16,5,24,3,3);cyl(0,s*168,29,4,3,4);cyl(0,s*168,32,3,3,10);cyl(0,s*168,35,4,3,4,0)
 elif kind=='Tank':
  terrain(620,480,0,12,kind)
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
   box(40*j,0,.007,9,220,.018,0)
  for i in range(-2,2):
   for j in range(-2,2):
    x=i*40+20;y=j*40+20
    warehouse(x,y,23,19,random.choice([3,11,15]))
    if (i+j)%2:warehouse(x,y,16,14,3);box(x,y,8.5,13,13,5,3);box(x,y,11.1,14,14,.3,16)
    for s in [-1,1]:
     cyl(x+s*13,y-12,2,.28,4,16);cyl(x+s*13,y-12,5,2,5,18,1)
 save('Arena_'+kind)
