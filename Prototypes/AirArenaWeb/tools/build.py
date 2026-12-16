import shutil,os,sys
src=open('/home/claude/jet/babylon.html',encoding='utf-8').read().replace('/*@FONTS@*/',open('/tmp/cc/out/fonts.css',encoding='utf-8').read())
cdn1='<script src="https://cdn.jsdelivr.net/npm/babylonjs@9.40.0/babylon.js"></script>\n'
cdn2='<script src="https://cdn.jsdelivr.net/npm/babylonjs-loaders@9.40.0/babylonjs.loaders.min.js"></script>\n'
assert cdn1 in src and cdn2 in src
data=''.join(f'<script src="{f}"></script>\n' for f in ['jet_data.js','tex_data.js','hm_data.js','f15_data.js','planes_data.js','cc_data.js','world_data.js','world.js','world_patch.js'])
local=src.replace(cdn1,data+'<script src="babylon.js"></script>\n').replace(cdn2,'<script src="babylonjs.loaders.min.js"></script>\n')
os.makedirs('/tmp/pkgtest',exist_ok=True)
open('/tmp/pkgtest/index.html','w',encoding='utf-8').write(local)
shutil.copy('/tmp/cc/out/cc_data.js','/home/claude/pkg/cc_data.js');shutil.copy('/home/claude/pkg/cc_data.js','/tmp/pkgtest/cc_data.js');shutil.copy('/home/claude/pkg/f15_data.js','/tmp/pkgtest/f15_data.js');shutil.copy('/home/claude/pkg/planes_data.js','/tmp/pkgtest/planes_data.js')
# artifact (CDN) version: jet_data + f15_data as separate files
art=src.replace(cdn1,'<script src="jet_data.js"></script>\n<script src="f15_data.js"></script>\n<script src="planes_data.js"></script>\n<script src="cc_data.js"></script>\n<script src="world_data.js"></script>\n<script src="world.js"></script>\n<script src="world_patch.js"></script>\n'+cdn1)
open('/home/claude/pkg/index_cdn.html','w',encoding='utf-8').write(art)
if len(sys.argv)>1 and sys.argv[1]=='pkg':
    d='/home/claude/pkg/HavaSavasi'
    shutil.copy('/tmp/pkgtest/index.html',d+'/index.html');shutil.copy('/home/claude/pkg/f15_data.js',d+'/f15_data.js');shutil.copy('/home/claude/pkg/planes_data.js',d+'/planes_data.js');shutil.copy('/home/claude/pkg/cc_data.js',d+'/cc_data.js')
for f in ['world_data.js','world.js','world_patch.js']:
    shutil.copy('/home/claude/world/'+f,'/home/claude/pkg/'+f);shutil.copy('/home/claude/world/'+f,'/tmp/pkgtest/'+f)
    if len(sys.argv)>1 and sys.argv[1]=='pkg':shutil.copy('/home/claude/world/'+f,'/home/claude/pkg/HavaSavasi/'+f)
for f in ['manifest.json','sw.js','icon-192.png','icon-512.png']:
    shutil.copy('/home/claude/pkg/'+f,'/tmp/pkgtest/'+f)
    if len(sys.argv)>1 and sys.argv[1]=='pkg':shutil.copy('/home/claude/pkg/'+f,'/home/claude/pkg/HavaSavasi/'+f)
print('built')
