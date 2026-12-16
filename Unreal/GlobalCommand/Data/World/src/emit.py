import json
from arms import A
import blocs as B
C=json.load(open('countries.json',encoding='utf-8'))
codes={c['code'] for c in C}
for c in C:
    a=A.get(c['code'])
    c['arms']={k:[list(x) for x in v] for k,v in a.items()} if a else None
    if c['arms']:c['armsSrc']='yaklasik, acik kaynak (IISS/SIPRI sinifi), tahmini'
blocs={k:[x for x in getattr(B,k) if x in codes] for k in ['NATO','EU','ASEAN','ARAB','GCC','AFR','CSTO','BRICS','MERC']}
rival=[r for r in B.RIVAL if r[0] in codes and r[1] in codes]
W=dict(version=1,generated='2026-12-16',countries=C,blocs=blocs,east=sorted(x for x in B.EAST if x in codes),west=sorted(x for x in B.WEST if x in codes),rival=rival)
open('world_data.js','w',encoding='utf-8').write('window.GC_WORLD='+json.dumps(W,ensure_ascii=False,separators=(',',':'))+';')
print(len(C),len(open('world_data.js',encoding='utf-8').read()),{k:len(v) for k,v in blocs.items()},len(rival),sum(1 for c in C if c['arms']))
