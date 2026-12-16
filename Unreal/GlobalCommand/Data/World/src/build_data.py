import re,csv,json,math,hashlib
src=open('/home/claude/global-command/Unreal/GlobalCommand/Source/GlobalCommand/GCivilStrategy.cpp',encoding='utf-8').read()
i=src.index('FGCivilStrategy::Countries()');j=src.index('return Rows;',i)
rows=re.findall(r'\{TEXT\("([^"]+)"\),\s*TEXT\("([^"]+)"\),\s*TEXT\("([^"]+)"\),\s*TEXT\("([^"]+)"\)\}',src[i:j])
cc={r['ISO3166-1-Alpha-2']:r['ISO3166-1-Alpha-3'] for r in csv.DictReader(open('/tmp/wd/country-codes.csv',encoding='utf-8')) if r['ISO3166-1-Alpha-2']}
def latest(fn):
    d={}
    for r in csv.DictReader(open(fn,encoding='utf-8')):
        try:v=float(r['Value'])
        except:continue
        y=int(r['Year']);k=r['Country Code']
        if k not in d or y>d[k][0]:d[k]=(y,v)
    return d
G=latest('/tmp/wd/gdp.csv');P=latest('/tmp/wd/population.csv')
exec(open('/home/claude/global-command/Unreal/GlobalCommand/Data/World/build_world.py').read().split("NATO=")[0].split("C={",1)[0]) if False else None
src2=open('/home/claude/global-command/Unreal/GlobalCommand/Data/World/build_world.py',encoding='utf-8').read()
a=src2.index('C={');b=src2.index('NATO=')
ns={};exec(src2[a:b],ns);CM=ns['C']
def h(code,k):return int(hashlib.md5((code+k).encode()).hexdigest()[:6],16)/0xffffff
out=[];miss=[]
for code,name,cap,region in rows:
    a3=cc.get(code)
    g=G.get(a3);p=P.get(a3)
    e=dict(code=code,name=name,cap=cap,region=region)
    real=bool(g and p)
    if not real:miss.append(code)
    gdp=(g[1]/1e9 if g else 5+h(code,'g')*20);pop=(p[1]/1e6 if p else 0.3+h(code,'p')*3)
    e['gdp']=round(gdp,1);e['pop']=round(pop,2);e['gy']=g[0] if g else None
    if code in CM:
        v=CM[code];e.update(gdp=v[1],pop=v[2],ext=v[3],pdebt=v[4],res=v[5],tax=[v[6],v[7],v[8]],edu=v[9],hap=v[10],src='Elle girilmiş yaklaşık değerler (2023-24)')
    else:
        pc=gdp*1e9/(pop*1e6);L=math.log(max(pc,300)/300)/math.log(80000/300)
        e['ext']=round(gdp*(0.3+0.5*L+0.2*h(code,'e')),1);e['pdebt']=round(35+50*h(code,'d')+10*L);e['res']=round(gdp*(0.05+0.18*h(code,'r')),1)
        e['tax']=[round(18+10*h(code,'t1')+4*L),round(10+10*h(code,'t2')),round(25+20*h(code,'t3'))]
        e['edu']=round(0.3+0.6*L,2);e['hap']=round(3.4+3.2*L+0.8*(h(code,'h')-.5),1)
        e['src']='GSYH ve nüfus: Dünya Bankası verisi (GitHub datasets); diğer alanlar MODEL tahmini' if real else 'MODEL tahmini (veri yok)'
    out.append(e)
print(len(out),'missing',miss)
json.dump(out,open('countries.json','w',encoding='utf-8'),ensure_ascii=False)
