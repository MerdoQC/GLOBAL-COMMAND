#!/usr/bin/env python3
"""World data v1 (PILOT: 30 ekonomi). Degerler yaklasik (2023-24), acik kaynakli ortalamalar (Dunya Bankasi/IMF/BIS/UNDP/WHR siniflari).
Hepsi estimated=true; kesin degildir, haftalik/elle guncellemeyle duzeltilecek. Gizli bilgi icermez."""
import json,itertools
# code: (ad, gsyh_mlr$, nufus_mn, dis_borc_mlr$, kamu_borc_%gsyh, merkez_bankasi_rezerv_mlr$, kurumlar_vergisi_%, kdv_%, ust_gelir_vergisi_%, egitim_endeksi, mutluluk_0_10)
C={
'TR':('Türkiye',1320,85.5,480,25,160,25,20,40,0.74,4.9),'US':('ABD',29200,340,26000,122,240,21,0,37,0.90,6.7),
'CN':('Çin',18700,1410,2400,90,3260,25,13,45,0.65,5.9),'JP':('Japonya',4030,124,5500,250,1230,30.6,10,45,0.85,6.1),
'DE':('Almanya',4660,84,7000,63,40,30,19,45,0.94,6.9),'IN':('Hindistan',3910,1430,650,82,650,25,18,30,0.57,4.0),
'GB':('Birleşik Krallık',3640,68,10500,101,150,25,20,45,0.90,6.7),'FR':('Fransa',3170,68,6800,112,60,25,20,45,0.83,6.6),
'IT':('İtalya',2370,59,2900,135,60,24,22,43,0.80,6.3),'BR':('Brezilya',2170,212,700,87,355,34,17,27.5,0.70,6.1),
'CA':('Kanada',2240,41,2000,105,110,26.5,5,33,0.90,6.9),'RU':('Rusya',2160,144,330,20,600,25,20,15,0.83,5.8),
'KR':('Güney Kore',1870,51.7,700,54,415,24,10,45,0.92,6.1),'AU':('Avustralya',1800,27,1500,50,55,30,10,45,0.94,7.1),
'MX':('Meksika',1850,129,650,52,225,30,16,35,0.69,6.7),'ES':('İspanya',1720,48,2300,102,70,25,21,47,0.85,6.4),
'ID':('Endonezya',1400,280,420,40,145,22,11,35,0.65,5.6),'SA':('Suudi Arabistan',1100,36,400,26,440,20,15,0,0.76,6.5),
'GR':('Yunanistan',240,10.4,600,150,10,22,24,44,0.88,5.9),'IL':('İsrail',540,9.8,160,69,205,23,17,50,0.89,7.0),
'IR':('İran',400,89,10,35,40,25,10,35,0.74,4.9),'EG':('Mısır',390,112,155,90,46,22.5,14,27.5,0.68,4.0),
'UA':('Ukrayna',190,37,150,90,40,18,20,18,0.82,4.7),'PK':('Pakistan',375,240,130,70,14,29,18,35,0.40,4.6),
'ZA':('Güney Afrika',400,62,175,75,60,27,15,45,0.75,5.3),'AR':('Arjantin',640,46,280,85,25,35,21,35,0.85,6.2),
'AE':('BAE',540,10,250,30,200,9,5,0,0.76,6.7),'NL':('Hollanda',1120,18,5500,45,40,25.8,21,49.5,0.93,7.3),
'PL':('Polonya',810,37,400,55,190,19,23,32,0.88,6.2),'AZ':('Azerbaycan',75,10.2,18,20,70,20,18,25,0.70,4.9)}
NATO={'US','GB','FR','DE','IT','CA','ES','TR','GR','NL','PL'}
EU={'DE','FR','IT','ES','GR','NL','PL'}
rel={}
def add(a,b,d,why):
    k=tuple(sorted((a,b)));r=rel.setdefault(k,{'base':50,'why':[]});r['base']+=d;r['why'].append(why)
for a,b in itertools.combinations(sorted(NATO),2):add(a,b,18,'NATO')
for a,b in itertools.combinations(sorted(EU),2):add(a,b,8,'AB')
for a,b in itertools.combinations(['US','GB','CA','AU'],2):add(a,b,10,'Five Eyes')
for b in ['JP','KR','AU','IL','SA','MX','PL']:add('US',b,15,'ABD ortakligi/ittifak')
for a in NATO-{'RU','TR'}:add(a,'RU',-40,'Rusya-NATO gerginligi')
add('RU','CN',25,'stratejik ortaklik');add('RU','IR',20,'yakin isbirligi');add('RU','IN',15,'tarihi ticaret');add('RU','UA',-90,'savas');add('RU','TR',-8,'karma iliski: ticaret var, bolgesel rekabet')
for a in NATO-{'UA'}:add(a,'UA',22,'Ukrayna destegi')
add('UA','PL',8,'komsu destek');add('UA','TR',10,'ticaret/destek')
add('US','CN',-30,'rekabet/yaptirimlar');add('US','IR',-80,'yaptirimlar');add('US','RU',-10,'ek gerginlik')
add('IL','IR',-90,'dusmanlik');add('IL','TR',-30,'siyasi gerginlik');add('IL','EG',5,'baris anlasmasi');add('IL','AE',12,'normallesme');add('IL','SA',-5,'normallesme yok')
add('IN','CN',-30,'sinir sorunu');add('IN','PK',-70,'dusmanlik');add('CN','PK',30,'yakin ortak');add('TR','PK',30,'yakin ortak')
add('TR','GR',-25,'Ege/Kibris gerginligi');add('TR','AZ',40,'yakin ittifak');add('SA','IR',-35,'bolgesel rekabet');add('SA','AE',30,'korfez ortakligi')
add('SA','EG',20,'yakin');add('CN','JP',-30,'bolgesel rekabet');add('KR','JP',5,'ortak ittifak');add('KR','CN',-5,'karma');add('AR','BR',10,'Mercosur')
add('IN','US',10,'stratejik ortaklik');add('IN','JP',15,'Quad');add('IN','AU',12,'Quad');add('JP','AU',12,'Quad');add('BR','CN',10,'BRICS');add('IN','BR',8,'BRICS');add('ZA','BR',8,'BRICS');add('ZA','CN',8,'BRICS');add('ZA','IN',8,'BRICS')
add('EG','AE',15,'yakin');add('IR','CN',15,'ticaret');add('GR','IL',20,'savunma ortakligi');add('GR','EG',15,'deniz yetki alani')
R=[]
for (a,b),r in sorted(rel.items()):
    R.append({'a':a,'b':b,'score':max(5,min(95,r['base'])),'basis':r['why'],'estimated':True})
# bilinen ikili borclar (yaklasik, ABD Hazine tahvilleri sahipligi, mlr $)
DEBT=[{'borrower':'US','lender':'JP','usd_bn':1080},{'borrower':'US','lender':'CN','usd_bn':760},{'borrower':'US','lender':'GB','usd_bn':700},{'borrower':'US','lender':'CA','usd_bn':330},{'borrower':'US','lender':'IN','usd_bn':240}]
for d in DEBT:d['estimated']=True;d['note']='ABD Hazine tahvili sahipligi, yaklasik'
out={'version':1,'generated':'2026-12-16','note':'Pilot veri; hepsi tahmini. Kaynak siniflari: WB/IMF/BIS/UNDP/WHR. Elle ve haftalik yamayla duzeltilir.','countries':{},'relations':R,'debts':DEBT}
for k,v in C.items():
    out['countries'][k]=dict(name=v[0],gdp_usd_bn=v[1],pop_m=v[2],external_debt_usd_bn=v[3],public_debt_pct_gdp=v[4],central_bank_reserves_usd_bn=v[5],tax={'corporate':v[6],'vat':v[7],'top_income':v[8]},education_index=v[9],happiness=v[10],estimated=True)
# dogrulama
for r in R: assert r['a'] in C and r['b'] in C
json.dump(out,open('world_v1.json','w',encoding='utf-8'),ensure_ascii=False,indent=1)
# ornek: Turkiye icin en iyi/en kotu 10
def score(a,b):
    k=tuple(sorted((a,b)));return next((r['score'] for r in R if (r['a'],r['b'])==k),50)
s=sorted(((score('TR',c),c) for c in C if c!='TR'),reverse=True)
print('TR en iyi',s[:10]);print('TR en kotu',s[-10:])
