/* ===== TEKNOLOJİ + TARIM EKONOMİSİ (dünya simülasyonuna eklenti) =====
   Seviye sistemi YOK: herkes aynı kurallarla başlar; fark, ülkenin gerçek başlangıç durumundan
   (üretim, hammadde, ihracat) ve oyuncunun kararlarından gelir.
   Başlangıç verileri: herkese açık genel bilgilere dayalı YAKLAŞIK model tahminidir (kesin istatistik değildir). */
(function(){
'use strict';
const G=window.GCworld;if(!G||!G._i)return;
const I=G._i,C=I.C,IDX=I.IDX,N=C.length,clamp=I.clamp,nm=I.nm,fl=I.fl,fmtN=I.fmtN,TRU=I.TRU;
const W=()=>I.W();
const f1=(x,d)=>(+x).toLocaleString('tr-TR',{minimumFractionDigits:d==null?1:d,maximumFractionDigits:d==null?1:d});
const mn=x=>Math.abs(x)>=1000?f1(x/1000,2)+' mlr $':f1(x,0)+' mn $';
function hh(s){let h=2166136261;for(let i=0;i<s.length;i++){h^=s.charCodeAt(i);h=Math.imul(h,16777619);}return (h>>>0)/4294967296;}
let seed=777;const rnd=()=>{seed=(seed*1664525+1013904223)>>>0;return seed/4294967296;};

/* ---------- SANAYİ KATALOĞU ---------- */
// out: tesis başına günlük üretim, p: dünya birim fiyatı (mn $), in: girdiler [[sektör, birim başına miktar]]
// op ve bc (kuruluş maliyeti) verilmediyse fiyattan türetilir: dünya fiyatında %12 kâr marjı, ~5 yılda geri ödeme.
const CATS={maden:'MADENCİLİK VE ENERJİ HAMMADDESİ',kimya:'ENERJİ VE KİMYA',metal:'METAL',insaat:'İNŞAAT MALZEMESİ',tekstil:'TEKSTİL VE GIDA',oto:'OTOMOTİV VE MAKİNE',elk:'ELEKTRONİK',sav:'SAVUNMA, HAVACILIK, DENİZ, RAYLI',enerji:'YEŞİL ENERJİ EKİPMANI',ilac:'İLAÇ'};
const D=(id,n,cat,u,out,p,inn,bd,x)=>Object.assign({id,n,cat,u,out,p,in:inn||[],bd,st:0},x||{});
const NODES=[
 D('quartz','Kuvars / silisyum cevheri madeni','maden','bin ton',150,0.02,[],90,{op:0.008,bc:150,dep:'quartz'}),
 D('iron','Demir cevheri madeni','maden','bin ton',300,0.01,[],120,{op:0.004,bc:300,dep:'iron'}),
 D('lithium','Lityum madeni','maden','bin ton',5,0.6,[],150,{op:0.25,bc:400,dep:'lithium',st:1}),
 D('coal','Kömür ocağı','maden','bin ton',400,0.012,[],120,{dep:'coal'}),
 D('copper','Bakır madeni','maden','bin ton',60,0.15,[],150,{dep:'copper'}),
 D('bauxite','Boksit madeni','maden','bin ton',200,0.02,[],120,{dep:'bauxite'}),
 D('boron','Bor madeni','maden','bin ton',30,0.25,[],150,{dep:'boron',st:1}),
 D('chrome','Krom madeni','maden','bin ton',40,0.1,[],120,{dep:'chrome'}),
 D('marble','Mermer / doğaltaş ocağı','maden','bin ton',100,0.05,[],90,{dep:'marble'}),
 D('oil','Petrol / doğalgaz sahası','maden','bin varil',300,0.06,[],360,{dep:'oil',st:1}),
 D('refinery','Rafineri','kimya','bin varil',250,0.075,[['oil',1.1]],720,{st:1}),
 D('petchem','Petrokimya tesisi','kimya','bin ton',120,0.12,[['refinery',0.9]],540),
 D('fert','Gübre fabrikası','kimya','bin ton',150,0.09,[['petchem',0.5]],360),
 D('plastic','Plastik ve ambalaj fabrikası','kimya','bin ton',150,0.1,[['petchem',0.8]],300),
 D('steel','Çelik fabrikası','metal','bin ton',100,0.06,[['iron',1.6]],360,{op:0.025,bc:1500}),
 D('alu','Alüminyum tesisi','metal','bin ton',60,0.08,[['bauxite',2.5]],450),
 D('cable','Bakır tel ve kablo fabrikası','metal','bin ton',40,0.2,[['copper',1.1]],300),
 D('cement','Çimento fabrikası','insaat','bin ton',500,0.015,[['coal',0.15]],360),
 D('glass','Cam fabrikası (Şişecam tipi)','insaat','bin ton',120,0.04,[['quartz',0.8]],360),
 D('tile','Seramik ve karo fabrikası','insaat','bin m²',200,0.03,[['quartz',0.5]],300),
 D('si','Silisyum arıtma (poli-silisyum)','elk','ton',12,0.25,[['quartz',1.8]],270,{op:0.07,bc:900,st:1}),
 D('wafer','Wafer (silisyum levha) fabrikası','elk','parti',7,1.2,[['si',1.5]],540,{op:0.35,bc:3500,st:1}),
 D('chip','Mikroçip fabrikası','elk','parti',8,3.0,[['wafer',1]],720,{op:0.5,bc:12000,req:{litho:2},st:1}),
 D('battery','Batarya hücre fabrikası','elk','parti',30,0.5,[['lithium',0.2],['steel',0.3]],450,{op:0.15,bc:2500}),
 D('yarn','İplik ve dokuma fabrikası','tekstil','bin ton',80,0.15,[],240),
 D('garment','Hazır giyim fabrikası','tekstil','milyon adet',100,0.2,[['yarn',0.5]],200),
 D('foodproc','Gıda işleme tesisi','tekstil','bin ton',150,0.1,[],240),
 D('autoparts','Otomotiv yan sanayi','oto','parti',80,0.3,[['steel',0.5],['plastic',0.2],['alu',0.1]],300),
 D('device','Elektronik cihaz montajı','elk','parti',40,1.2,[['chip',0.15],['battery',0.1],['steel',0.1]],300,{op:0.3,bc:1500}),
 D('whitegoods','Beyaz eşya fabrikası','oto','bin adet',60,0.5,[['steel',0.6],['plastic',0.3],['chip',0.02]],300),
 D('machinery','Makine imalatı','oto','parti',25,0.9,[['steel',2],['device',0.3]],360),
 D('car','Otomobil fabrikası','oto','bin adet',20,1.2,[['autoparts',1.5],['chip',0.05],['steel',0.3]],540),
 D('commercial','Ticari araç (otobüs, kamyon)','oto','bin adet',6,3.0,[['autoparts',3],['steel',1],['chip',0.05]],450),
 D('defense','Savunma sanayi tesisi','sav','parti',4,6,[['steel',1],['device',1],['machinery',0.3]],540,{st:1}),
 D('aerospace','Havacılık ve uzay fabrikası','sav','adet',0.5,40,[['alu',6],['device',2],['machinery',1]],900,{st:1}),
 D('shipyard','Tersane','sav','adet',0.15,60,[['steel',30],['machinery',2],['device',1]],540),
 D('rail','Raylı sistem fabrikası','sav','adet',0.3,25,[['steel',10],['device',1],['machinery',0.5]],450),
 D('solar','Güneş paneli fabrikası','enerji','MW',30,0.4,[['si',0.8],['glass',0.5],['alu',0.2]],360),
 D('wind','Rüzgâr türbini fabrikası','enerji','adet',0.05,12,[['steel',40],['cable',5],['machinery',0.5]],450),
 D('pharma','İlaç fabrikası','ilac','parti',10,2.0,[['petchem',0.2]],540),
 D('litho','Litografi makinesi imalatı','elk','makine',0.04,150,[['steel',20],['device',4]],1100,{op:60,bc:9000,st:1})
];
const NI={};NODES.forEach((x,i)=>NI[x.id]=i);
const NT=NODES.length;
NODES.forEach(N=>{N.in=N.in.map(([id,q])=>[NI[id],q]);});
NODES.forEach(N=>{
  const inc=N.in.reduce((a,[j,q])=>a+q*NODES[j].p,0);
  if(N.op==null){if(!N.in.length)N.op=(N.cat==='maden'?0.4:0.78)*N.p;else{N.p=Math.max(N.p,inc/0.65);N.op=0.88*N.p-inc;}}
  if(N.bc==null)N.bc=Math.max(80,Math.round(N.out*N.p*0.12*365*5/10)*10);
});
const CUR={
 quartz:{CN:40,US:25,NO:10,BR:15,RU:12,IN:12,AU:8,TR:4,ZA:5,DE:3,FR:2,ES:3,NG:2,VN:3,MY:2,KZ:3,IR:3,EG:2,TH:2,ID:3,CA:4,MX:3,AR:2,SE:2,FI:2,UA:3,PL:2,IT:2},
 iron:{AU:60,BR:50,CN:50,IN:30,RU:20,ZA:10,UA:8,CA:8,SE:6,IR:8,KZ:5,TR:4,US:8,CL:3,MR:3,MX:2,VE:2,PE:2,NO:1,MY:1,ID:2,SA:1,EG:1},
 lithium:{AU:20,CL:10,CN:6,AR:4,BR:1,ZW:1,PT:1,US:1,CA:1},
 coal:{CN:60,IN:20,US:15,ID:15,AU:10,RU:12,ZA:8,KZ:4,PL:5,CO:3,TR:6,DE:3,UA:4,CZ:2,MN:2},
 copper:{CL:30,PE:14,CN:8,CD:10,US:10,AU:5,RU:5,ZM:6,MX:5,KZ:4,CA:3,ID:4,PL:2,IR:2,TR:1,PH:2,MN:2},
 bauxite:{AU:40,GN:25,CN:15,BR:10,ID:8,IN:8,JM:4,RU:3,KZ:3,TR:2,SL:2,VN:2},
 boron:{TR:20,US:3,RU:4,CL:2,AR:2,BO:1,CN:2,PE:1},
 chrome:{ZA:30,KZ:20,IN:8,TR:8,FI:2,OM:2,ZW:2,AL:2,RU:2,PK:1,MG:1},
 marble:{IT:12,CN:20,IN:18,TR:15,ES:8,EG:5,GR:3,BR:5,IR:6,PT:3,PK:3},
 oil:{US:60,SA:50,RU:45,CA:18,IQ:15,CN:14,AE:12,BR:12,IR:12,KW:8,NO:6,MX:5,KZ:5,NG:5,QA:4,AO:4,LY:3,DZ:4,GB:2,CO:3,OM:3,AZ:3,VE:3,EG:2,IN:3,ID:2,MY:2,TR:1,GH:1,AR:3},
 refinery:{US:30,CN:28,IN:14,RU:14,SA:6,KR:6,JP:6,DE:5,IT:4,TR:5,BR:5,IR:5,ES:4,GB:4,FR:4,SG:3,MX:3,CA:4,NL:3,AE:3,KW:2,TW:2,TH:3,ID:3},
 petchem:{US:25,CN:40,SA:10,DE:10,KR:12,JP:10,IN:8,TW:5,SG:5,NL:5,BE:4,FR:4,IR:8,TR:3,RU:5,ES:3,IT:3,GB:3,TH:3,BR:3,AE:3,MY:3},
 fert:{CN:40,IN:25,US:15,RU:20,CA:6,SA:4,ID:5,PK:4,BR:4,EG:4,TR:3,MA:4,DE:3,PL:3,UA:3,TT:2,IR:4,QA:2},
 plastic:{CN:70,US:30,DE:14,JP:12,KR:8,IN:12,TR:6,IT:8,FR:6,ES:5,MX:5,BR:6,GB:5,PL:5,ID:4,TH:4,VN:4,RU:5,SA:3},
 pharma:{US:30,CH:14,DE:14,IN:25,CN:25,JP:10,FR:8,IT:6,GB:8,BE:5,IE:6,ES:4,KR:4,CA:4,BR:4,TR:4,IL:3,DK:4,SG:3,AU:3,SE:3,NL:4},
 steel:{CN:120,IN:25,JP:16,US:12,RU:12,KR:12,DE:8,TR:10,BR:8,IR:8,IT:5,VN:5,UA:4,MX:4,FR:4,ES:4,ID:5,TW:5,CA:4,SA:3,EG:3,TH:3,PL:3,BE:2,AT:2,NL:2,SE:2,ZA:3,AU:3,GB:2,MY:2,PK:2,DZ:2,AR:2,KZ:3,CZ:2,RO:1,FI:2},
 alu:{CN:60,IN:8,RU:8,AE:4,CA:8,NO:5,AU:5,BH:3,US:5,IS:3,SA:2,DE:3,TR:2,ID:2,MY:2,QA:1},
 cable:{CN:40,US:8,DE:8,JP:6,KR:5,IN:6,IT:4,TR:4,FR:4,ES:3,BR:3,MX:3,PL:3},
 cement:{CN:150,IN:40,US:12,VN:8,ID:10,TR:12,BR:8,IR:8,RU:8,EG:6,JP:6,SA:6,KR:5,PK:5,DE:4,MX:6,TH:4,IT:4,ES:4,BD:3,PH:3,NG:4,DZ:3},
 glass:{CN:40,US:12,DE:8,JP:8,TR:5,IT:6,FR:5,MX:4,IN:5,KR:3,BR:3,ES:3,PL:3,RU:4,GB:3,EG:2},
 tile:{CN:80,IN:25,BR:12,ES:8,IT:8,TR:8,VN:6,ID:6,IR:6,MX:5,EG:4,SA:3,PL:3,TH:3},
 si:{CN:25,DE:5,US:5,JP:3,KR:3,MY:3,NO:2,FR:1,TW:1},
 wafer:{TW:14,JP:12,KR:8,DE:5,CN:8,US:5,SG:4,FR:1,IT:1},
 litho:{NL:14,JP:10,US:2,DE:2,CN:1},
 chip:{TW:30,KR:18,US:14,CN:16,JP:8,DE:3,SG:3,MY:2,IL:2,IE:1,NL:1,FR:1,IT:1,PH:1,VN:1,GB:1},
 battery:{CN:90,KR:14,JP:8,US:10,DE:6,PL:6,HU:5,SE:3,IN:3,FR:2,ID:1,MA:1,TR:1,GB:1,CZ:1,ES:1,NO:1,FI:1},
 yarn:{CN:100,IN:50,PK:20,TR:15,BD:15,VN:12,US:8,ID:10,BR:6,UZ:5,EG:4,IT:5,TH:4,KR:3,JP:3,DE:3,MX:4,PT:3,MA:3},
 garment:{CN:100,BD:40,VN:30,IN:25,TR:20,ID:10,KH:8,IT:8,PK:12,DE:5,PT:4,ES:4,MX:6,EG:4,MA:6,LK:5,MM:4,TH:5,US:5,ET:2,JO:3,HN:3,PL:3,RO:3,BG:2,TN:3},
 foodproc:{US:60,CN:80,BR:25,DE:20,FR:18,IN:25,JP:15,IT:14,ES:12,MX:12,TR:14,GB:12,RU:12,ID:10,NL:10,PL:8,TH:8,AR:8,CA:8,AU:6,KR:6,VN:6,NG:4,EG:6,SA:3,PK:5,UA:6,DK:4,BE:5,NZ:5},
 autoparts:{CN:80,US:30,DE:35,JP:30,KR:14,IN:18,MX:15,TR:12,FR:8,IT:10,ES:8,CZ:8,PL:8,BR:8,TH:8,GB:6,RU:6,RO:4,HU:4,SK:3,ID:5,ZA:3,MA:3,SE:3,IR:5,TW:5},
 device:{CN:120,US:25,KR:20,TW:18,VN:18,DE:10,JP:12,MX:10,IN:14,MY:8,TH:6,TR:6,BR:4,ID:4,PL:4,HU:3,CZ:3,PH:3,SG:3,IL:2,GB:3,FR:3,IT:3,ES:2,RO:2,SK:2,AT:2,NL:2,RU:3},
 whitegoods:{CN:40,TR:6,IT:6,DE:5,US:6,KR:4,MX:4,JP:4,PL:6,IN:6,TH:4,RU:3,ES:2,BR:4,VN:3,RO:2,HU:2,CZ:2},
 machinery:{CN:60,DE:30,JP:25,US:25,IT:15,KR:10,TW:6,FR:6,GB:5,IN:8,CH:5,ES:4,TR:6,PL:4,BR:4,CZ:3,SE:4,NL:3,AT:3,FI:3,RU:4},
 car:{CN:60,US:25,JP:25,DE:22,KR:12,IN:18,MX:10,ES:10,BR:8,TR:8,FR:8,GB:5,CZ:5,TH:6,RU:6,ID:4,IR:6,SK:3,PL:3,CA:6,RO:3,ZA:3,AR:2,UZ:2,SE:3,HU:3,SI:1,BE:3,MY:2},
 commercial:{CN:15,US:8,DE:6,JP:5,IN:8,TR:4,BR:4,SE:3,MX:4,RU:4,KR:3,FR:2,IT:3,GB:2,PL:3,ID:1,ZA:1,UA:1,IR:2},
 defense:{US:40,CN:25,RU:20,FR:8,GB:8,DE:6,IL:5,KR:6,IN:6,TR:6,JP:4,IT:5,ES:3,SE:3,UA:2,PK:2,BR:2,CH:1,NO:2,AU:2,PL:2,CA:2,SA:1,IR:4,TW:2},
 aerospace:{US:40,FR:15,DE:10,GB:8,CA:6,BR:3,CN:8,RU:6,JP:5,ES:3,IT:4,TR:2,IN:2,KR:2,SE:2,UA:1,PL:1,IL:1,SG:1},
 shipyard:{CN:30,KR:25,JP:12,IT:4,TR:4,PH:3,VN:3,US:6,DE:3,NL:3,NO:3,FI:2,RU:3,ES:2,IN:3,SG:3,FR:2,PL:2,HR:2,RO:2,GR:1,DK:1,TW:2,BR:1,ID:2},
 rail:{CN:10,DE:4,FR:4,JP:4,KR:3,IT:3,ES:3,CH:2,AT:2,PL:2,CZ:2,TR:2,US:3,IN:3,RU:3,CA:2,GB:1,SE:1,UA:1,BR:1},
 solar:{CN:80,VN:8,MY:6,TH:4,IN:8,US:6,DE:3,KR:3,TR:2,JP:2,ID:2,TW:3,AU:1,MX:1,ES:1},
 wind:{CN:40,DE:8,DK:6,ES:5,US:8,IN:6,BR:3,TR:2,FR:3,GB:2,PL:2,VN:1,JP:1,CA:1,NL:1,MX:1,ZA:1}
};
/* Türkiye'deki başlıca tesisler (herkese açık şirket/tesis adları; sayılar kabaca büyüklüğü gösterir) */
const FAC={TR:{
 coal:'TKİ ve Çan, Soma, Afşin-Elbistan sahaları',copper:'Çayeli bakır',boron:'Eti Maden: Bandırma, Kırka, Emet (dünya rezervinin büyük kısmı)',chrome:'Elazığ, Guleman, Muğla ocakları',marble:'Afyon, Muğla, Bilecik, Denizli, Elazığ ocakları',oil:'TPAO: Batman, Adıyaman, Karadeniz doğalgazı (Sakarya)',
 refinery:'Tüpraş (İzmit, İzmir, Kırıkkale, Batman), STAR Aliağa',petchem:'Petkim (Aliağa), Sasa, Tüpraş petrokimya',fert:'Toros, Gübretaş, İGSAŞ, Kütahya Azot',plastic:'Petkim zinciri, Kordsa, Polisan, onlarca ambalaj tesisi',pharma:'Deva, Abdi İbrahim, Nobel, Bilim, Koçak, Eczacıbaşı',
 steel:'Erdemir, İsdemir, Kardemir, Çolakoğlu, Habaş, Diler, Tosyalı, Yazıcı',alu:'Eti Alüminyum (Seydişehir), Assan Alüminyum',cable:'Prysmian/Türk Prysmian, Nexans, Hes Kablo, Elektrokablo',
 cement:'Oyak Çimento, Akçansa, Çimsa, Nuh, Limak, Batıçim, Bursa Çimento',glass:'Şişecam (Mersin, Eskişehir, Bursa, Kırklareli)',tile:'Kale, Vitra, Eczacıbaşı, Seranit, Yurtbay',
 battery:'Aspilsan (kuruluş aşamasında), Siro (Togg)',yarn:'Bursa, Denizli, Kahramanmaraş, Gaziantep, Adana, Uşak OSB tesisleri',garment:'İstanbul, Bursa, İzmir, Denizli: LC Waikiki, Koton, DeFacto, Mavi tedarik ağı',
 foodproc:'Ülker, Eti, Pınar, Sütaş, Banvit, Torku, Yıldız Holding, Tat, Dimes',autoparts:'Bursa, Kocaeli, Manisa, İzmir yan sanayisi: Tofaş, Oyak, Ford tedarikçileri',
 device:'Vestel (Manisa), Arçelik elektronik, Casper, Aselsan Elektronik, Profilo',whitegoods:'Arçelik/Beko (Eskişehir, Çayırova), Vestel (Manisa), BSH (Çerkezköy), Bosch Siemens',
 machinery:'Konya, Kayseri, Ankara, Bursa makine OSB: Hidromek, Hema, Bobcat, Tezmaksan, Hyundai-Assan',car:'Ford Otosan (Gölcük, Eskişehir), Tofaş (Bursa), Oyak Renault (Bursa), Hyundai Assan (İzmit), Toyota (Sakarya), Togg (Gemlik)',
 commercial:'BMC, Otokar, Temsa, Karsan, Mercedes Türk (Aksaray, Hoşdere), Isuzu Anadolu',defense:'Aselsan, Roketsan, MKE, Otokar, FNSS, STM, Baykar, Havelsan, TUSAŞ-Aselsan fabrikaları',aerospace:'TUSAŞ (Kahramankazan), TEI (Eskişehir), Alp Havacılık',
 shipyard:'Tuzla (İstanbul) tersaneleri, Yalova, Sedef, RMK Marine, Dearsan, Bandırma',rail:'TÜRASAŞ (Sakarya, Eskişehir), Hyundai Eurotem, Bozankaya, Durmazlar',solar:'Kalyon PV (Ankara), Smart Solar, Mage, Alternatif Enerji',wind:'Aksa, Enercon Türkiye, Nordex (İzmir), Vestas Türkiye'}};
/* ---------- GERÇEKÇİ ÖLÇEK ---------- */
/* hedef gelir (mlr $; Türkiye'de tesis varsa Türkiye toplamı, yoksa tesis başına), gösterim birimi, tesis başına doğal yıllık miktar (null: değer cinsinden) — yaklaşık model tahmini */
const REAL={quartz:[.4,'milyon ton',1.5],iron:[1,'milyon ton',2.5],lithium:[.3,'bin ton',20],coal:[3,'milyon ton',13],copper:[.6,'bin ton',80],bauxite:[.15,'milyon ton',.5],boron:[1.5,'milyon ton',.15],chrome:[1.2,'milyon ton',.9],marble:[3,'milyon ton',.7],oil:[1.8,'milyon varil',25],
 refinery:[50,'milyon varil',120],petchem:[12,'milyon ton',1.6],fert:[4,'milyon ton',1.8],plastic:[25,'milyon ton',1.3],steel:[35,'milyon ton',3.4],alu:[.5,'bin ton',75],cable:[3,'bin ton',80],cement:[5,'milyon ton',6],glass:[4,'milyon ton',.8],tile:[4,'milyon m²',50],
 si:[.5,'bin ton',15],wafer:[1,'milyon levha',1],chip:[3,'milyar adet',.4],battery:[.5,'GWh',8],yarn:[15,'bin ton',110],garment:[25,'milyon adet',120],foodproc:[80,'milyon ton',2.2],autoparts:[25,'mlr $ değer',null],device:[20,'mlr $ değer',null],whitegoods:[12,'milyon adet',4],machinery:[20,'mlr $ değer',null],
 car:[40,'bin adet',160],commercial:[5,'bin adet',15],defense:[10,'mlr $ değer',null],aerospace:[3,'adet',60],shipyard:[2.5,'adet',15],rail:[1,'adet',40],solar:[.8,'MW',2000],wind:[1,'adet',50],pharma:[8,'milyon kutu',550],litho:[2.2,'adet',14]};
NODES.forEach((N,i)=>{
  N.i=i;const R=REAL[N.id],tr=(CUR[N.id]||{}).TR||0;
  const cur=(tr||1)*N.out*0.95*365*N.p/1000,sc=R[0]/cur;
  N.out*=sc;N.bc=Math.max(20,Math.round(N.bc*sc));N.du=R[1];
  if(R[2]==null){N.val=1;N.fq=N.p/1000;}else N.fq=R[2]/(N.out*0.95*365);
  const parts=N.du.split(' ');N.psc=parts[0]==='milyon'?1:parts[0]==='bin'?1000:parts[0]==='milyar'?0.001:1e6;N.base=(['milyon','bin','milyar'].includes(parts[0])?parts.slice(1):parts).join(' ');
});
const yieldOf=age=>0.4+0.55*(1-Math.exp(-age/300));   // deneyim arttıkça verim artar (öğrenme eğrisi)
const MAT_AGE=2500;
// gdp (mlr $) eşiği ve bölen: elle girilmemiş ülkelerde tesis sayısı = sqrt(gdp)/bölen × (0.4..1.4)
const FILL={steel:[60,16],device:[150,25],battery:[500,40],cement:[20,14],plastic:[60,22],pharma:[150,30],garment:[30,18],foodproc:[10,14],yarn:[60,25],autoparts:[150,28],car:[300,40],tile:[60,25],glass:[80,28],whitegoods:[200,35],machinery:[150,30],cable:[100,30],fert:[50,25],defense:[300,45],aerospace:[500,60],shipyard:[100,35],solar:[400,50],wind:[400,50],refinery:[60,25],petchem:[150,35],commercial:[300,60],rail:[300,60]};
const DEPLIM={quartz:0.35,iron:0.15,lithium:0.06,coal:0.25,copper:0.08,bauxite:0.08,boron:0.02,chrome:0.03,oil:0.15,marble:0.3};
/* ---------- v3: SINIFLAR, ŞARTLAR, REZERVLER ---------- */
const RAWSET=new Set();
NODES.forEach((N,i)=>{if(N.cat==='maden')RAWSET.add(i);N.in.forEach(([j])=>RAWSET.add(j));});
['cement','steel','litho'].forEach(id=>RAWSET.add(NI[id]));
const isRaw=i=>RAWSET.has(i),isMine=i=>NODES[i].cat==='maden';
const PRE={wafer:['si'],chip:['wafer','device'],battery:['steel'],petchem:['refinery'],fert:['petchem'],plastic:['petchem'],tile:['glass'],garment:['yarn'],autoparts:['steel'],device:['cable'],whitegoods:['steel','plastic'],machinery:['steel'],car:['autoparts','machinery'],commercial:['autoparts','machinery'],defense:['machinery','steel'],aerospace:['alu','machinery'],shipyard:['steel','machinery'],rail:['steel','machinery'],solar:['si','glass'],wind:['steel','cable','machinery'],pharma:['petchem'],litho:['machinery','device']};
const PREI=NODES.map(N=>(PRE[N.id]||[]).map(id=>NI[id]));
const LEG=0.08,LEG0={boron:.7,coal:.4,defense:.4,aerospace:.3,rail:.5,shipyard:.15,steel:.12,refinery:.25};
/* silah hatları: [id, ad, birim, çıktı payı, parti başına adet] */
const LINES={
 defense:[['rifle','Piyade tüfeği','adet',.25,500],['ammo','Mühimmat ve bomba','adet',.30,400],['missile','Füze','adet',.20,6],['armor','Zırhlı araç ve tank','adet',.15,.15],['uav','İHA / SİHA','adet',.10,1]],
 aerospace:[['jet','Savaş ve eğitim uçağı','adet',.6,.55],['heli','Helikopter','adet',.4,.85]],
 shipyard:[['warship','Savaş gemisi ve denizaltı','adet',.2,1.5]]
};
const LINEN={};for(const k in LINES)for(const L of LINES[k])LINEN[L[0]]=L[1];
/* kaynak rezerv süresi (yıl) — yaklaşık model tahmini */
const RY={TRboron:150,TRmarble:120,TRchrome:70,TRcoal:40,TRcopper:30,TRiron:35,TRbauxite:25,TRoil:12,TRquartz:60,SAoil:75,RUoil:45,IRoil:90,IQoil:85,CAoil:100,USoil:22,AUlithium:50,CLlithium:80,CNlithium:30,AUiron:50,BRiron:40,ZAchrome:150,KZchrome:120,INchrome:60,GNbauxite:90,AUbauxite:70,CLcopper:50,PEcopper:40,CDcopper:50,USboron:40,RUboron:40,CNcoal:35,INcoal:60,AUcoal:90,IDcoal:40};
function genTech(c,ci){
  const p=new Array(NT).fill(0),d=new Array(NT).fill(0),dep={},rs={};
  NODES.forEach((N,i)=>{
    const cur=CUR[N.id]||{};let n=cur[c.code]||0;
    if(!n&&FILL[N.id]&&c.gdp>FILL[N.id][0]&&!(c.code in cur)&&hh(c.code+N.id+'f')>(N.id==='shipyard'?0.6:0.1))n=Math.round(Math.sqrt(c.gdp)/FILL[N.id][1]*(0.4+hh(c.code+N.id)));
    let has=false;
    if(N.dep){const lim=DEPLIM[N.dep];has=n>0||hh(c.code+'dep'+N.dep)<lim;if(!n&&has&&hh(c.code+N.id+'n')<0.5&&c.gdp>20)n=1;
      let r=0;if(has){const yrs=RY[c.code+N.id];r=n>0?n*N.out*365*(yrs||(25+hh(c.code+N.id+'r')*50)):N.out*365*(8+hh(c.code+N.id+'q')*30);}
      rs[N.id]=r;dep[N.dep]=r>0;}
    p[i]=n;d[i]=n>0?MAT_AGE:0;
  });
  return {p,d,dep,rs};
}
/* ---------- TARIM ---------- */
const CROPS=[['wheat','Buğday',260],['corn','Mısır',220],['rice','Pirinç',450],['cotton','Pamuk',1800],['fruit','Meyve-sebze',450]];
const COMS=CROPS.map(x=>x[0]).concat(['meat','milk']);
const COMN={wheat:'Buğday',corn:'Mısır',rice:'Pirinç',cotton:'Pamuk',fruit:'Meyve-sebze',meat:'Kırmızı et',milk:'Süt ve ürünleri'};
const COMP={wheat:260,corn:220,rice:450,cotton:1800,fruit:450,meat:5000,milk:450};
const AGC={
 cattle:{BR:238,IN:193,US:94,CN:60,ET:70,AR:53,PK:53,MX:36,AU:24,TR:18,FR:17,CO:28,SD:31,TZ:35,NG:20,RU:18,BD:24,DE:11,NZ:10,UY:12,KE:20,ZA:12,GB:9.5,IE:7,IT:6.4,PL:6.5,CA:11,ID:17,MM:15,EG:5.5,IR:6,UA:3,ES:6.6,PY:14,BO:10,VE:15,EC:4,CL:3,SS:12,TD:8,NE:13,ML:12,BF:10,CM:6,MG:10,UG:14,ZM:4,AO:5,MZ:3,KZ:7,UZ:14,NP:7,TH:5,VN:6,PH:2.5,DZ:2,MA:3,SA:0.5},
 small:{CN:300,IN:205,AU:70,NG:90,PK:100,ET:70,IR:80,SD:100,TR:50,GB:33,NZ:26,ES:20,ZA:25,DZ:30,MA:28,SS:30,KE:40,SO:50,TD:50,ML:40,NE:30,TZ:30,BD:45,UZ:20,KZ:20,MN:50,AF:30,SA:15,SY:15,IQ:15,YE:15,RO:10,GR:12,FR:7,IT:7,DE:2,US:5,BR:20,AR:15,PE:8,MX:8,AO:10,ZW:5,MG:8,UG:15,CM:10,SN:8,BF:15,GH:7,ID:20,TH:1},
 wheat:{CN:138,IN:107,RU:92,US:49,FR:35,CA:32,AU:30,PK:27,UA:25,DE:22,TR:20,AR:20,KZ:12,IR:14,EG:9,PL:11,GB:14,RO:10,ES:7,IT:7,UZ:7,MA:5,BG:6},
 corn:{US:380,CN:280,BR:130,AR:50,UA:30,IN:35,MX:27,ID:20,ZA:15,RO:12,TR:8,FR:13,HU:7,CA:14,NG:12,ET:10,PH:8,PK:9,EG:7,RU:15,CO:1.5,TZ:7,PL:7,IT:5,RS:6},
 rice:{CN:210,IN:190,BD:55,ID:54,VN:43,TH:33,MM:25,PH:19,PK:9,JP:10,BR:10,US:9,KH:11,NP:5,EG:4,KR:4,LK:3,NG:5,MG:4,IR:2.5,TR:1,IT:1.5,CO:2,PE:3},
 cotton:{CN:6,IN:6,US:3,BR:3,AU:1,PK:1,TR:0.8,UZ:0.7,GR:0.2,TM:0.3,BF:0.3,ML:0.3,EG:0.1,AR:0.2,TJ:0.1},
 fruit:{CN:700,IN:300,US:40,TR:45,EG:35,BR:40,ES:25,IT:25,MX:25,IR:25,ID:20,VN:15,NG:15,PH:15,DZ:13,MA:10,TH:10,CL:5,PE:5,PL:7,FR:10,DE:5,RU:12,UA:10,AR:5,ZA:5,SA:3,GR:5,JP:6,KR:5,PK:15,BD:8}
};
const RF={ // bölgeye göre model çarpanları: buğday, mısır, pirinç, pamuk, meyve, sığır, küçükbaş
 'Afrika':[0.25,0.5,0.35,0.6,0.7,0.8,1.2],'Asya':[1.0,0.7,2.2,0.8,1.0,0.5,0.7],'Avrupa':[1.8,0.9,0.1,0.1,1.0,0.35,0.25],
 'Kuzey Amerika':[1.2,1.0,0.3,0.3,0.9,0.5,0.1],'Güney Amerika':[0.9,1.2,0.6,0.4,1.1,1.3,0.3],'Okyanusya':[1.5,0.2,0.1,0.2,0.6,1.5,1.5]};
const PCP=[0.12,0.10,0.06,0.003,0.22];
function genAg(c){
  const r=RF[(c.region||'').split(' / ')[0]]||RF['Asya'],cf=0.15+1.45*hh(c.code+'cf');
  const k=['wheat','corn','rice','cotton','fruit'].map((id,i)=>{const t=AGC[id];return (t&&c.code in t)?t[c.code]:(t&&c.pop>0?c.pop*PCP[i]*cf*r[i]*(0.5+hh(c.code+id)):0);});
  const ct=AGC.cattle.hasOwnProperty(c.code)?AGC.cattle[c.code]:c.pop*0.22*r[5]*(0.2+1.6*hh(c.code+'ca'));
  const sm=AGC.small.hasOwnProperty(c.code)?AGC.small[c.code]:c.pop*0.3*r[6]*(0.1+1.8*hh(c.code+'sm'));
  return {c:+ct.toFixed(3),s:+sm.toFixed(3),k:k.map(x=>+x.toFixed(3)),ym:[1,1,1,1,1]};
}
/* iç talep (milyon ton / yıl) */
function demand(c,ag){
  const reg=(c.region||'').split(' / ')[0],pcw=reg==='Afrika'?0.08:reg==='Asya'?0.13:0.17,pcr=RICE.has(c.code)?0.08:reg==='Asya'?0.03:0.02;
  const rich=0.6+0.8*Math.min(1,c.gdp*1000/c.pop/30000);
  return {wheat:c.pop*pcw,corn:c.pop*0.02+ag.c*0.25+ag.s*0.05,rice:c.pop*pcr,cotton:c.pop*0.004,fruit:c.pop*0.22,meat:c.pop*0.014*rich,milk:c.pop*0.09*rich};
}
const AGSH=0.2;   // dış ticaret gelirinden devletin bütçeye alabildiği pay
const RICE=new Set(['CN','IN','BD','ID','VN','TH','MM','PH','PK','JP','KR','KH','LK','NP','MY','LA','KP','TL','BN','BT']);
const SLAUGH=[0.2,0.34];   // varsayılan kesim oranı (yıl)
function produce(ag,sl,vac){ // yıllık üretim (milyon ton)
  return {wheat:ag.k[0]*ag.ym[0],corn:ag.k[1]*ag.ym[1],rice:ag.k[2]*ag.ym[2],cotton:ag.k[3]*ag.ym[3],fruit:ag.k[4]*ag.ym[4],
    meat:ag.c*sl[0]*0.14+ag.s*sl[1]*0.018,milk:ag.c*0.8+ag.s*0.05};
}
/* ---------- DURUM ---------- */
function ensure(){
  const w=W();if(!w)return null;
  if(w.eco&&w.eco.ver===3&&w.eco.player===w.player)return w.eco;
  const E={ver:3,player:w.player,c:{},m:[],dem:[],sh:[],am:COMS.map(()=>1),ash:COMS.map(()=>0),dbn:{},ban:{},last:0,tv:{},hapd:0,news:0};
  C.forEach((c,i)=>{const t=genTech(c,i);E.c[c.code]={p:t.p,d:t.d,dep:t.dep,rs:t.rs,ag:genAg(c)};});
  NODES.forEach((N,i)=>{let S=0;for(const c of C){const e=E.c[c.code];S+=e.p[i]*N.out*yieldOf(e.d[i]);}E.dem.push(S*1.03||1);E.m.push(1);E.sh.push(0);});
  const pc=C[IDX[w.player]],e=E.c[w.player];
  const z=v=>NODES.map(()=>v);
  E.me={cash:Math.max(400,pc.res*1000*0.12),p:e.p.slice(),d:e.d.slice(),rs:NODES.map(N=>e.rs[N.id]||0),q:NODES.map(()=>[]),st:z(0),stf:z(0),
    sell:z(1),imp:z(1),ctl:z(0),ut:z(1),armsh:z(0.25),sh:NODES.map((N,i)=>e.p[i]>0?(LEG0[N.id]!=null?LEG0[N.id]:LEG):1),know:z(0),prodDay:z(0),
    cum:z(0),own:z(0),rev:z(0),cost:z(0),prof:[],ln:{},fs:{},expl:[],ops:[],intel:{},
    ag:JSON.parse(JSON.stringify(e.ag)),sl:SLAUGH.slice(),sellAg:COMS.map(()=>1),impAg:COMS.map(()=>1),
    w:[1,1,1,1,1],wl:0,dis:0,vac:0.3,proj:[],fi:COMS.map(()=>1),food:1,adays:0,access:1,paid:0,sup:{},dbm:0};
  const m=E.me;
  for(const k in LINES)for(const L of LINES[k]){const i=NI[k];m.ln[L[0]]=m.p[i]*NODES[i].out*yieldOf(MAT_AGE)*365*L[3]*L[4]*m.armsh[i]*(3+hh(w.player+L[0])*4);}
  m.dep={};NODES.forEach((N,i)=>{if(N.dep)m.dep[N.dep]=m.rs[i]>0;});
  {const pr0=produce(m.ag,m.sl),dm0=demand(pc,m.ag);if(['wheat','corn','rice','fruit','meat','milk'].every(k=>pr0[k]>=dm0[k]))m.adays=30;}
  w.eco=E;h0();return E;
}
let hOrig={};function h0(){const w=W(),E=w.eco,i=IDX[w.player];if(hOrig[w.player]==null)hOrig[w.player]=C[i].hap;C[i].hap=clamp(hOrig[w.player]+E.hapd,0,10);}
function hapAdd(d){const E=ensure();E.hapd=clamp(E.hapd+d,-2.5,0.8);h0();}
const dayOfYear=()=>{const t=new Date(Date.UTC(2026,11,16)+W().day*864e5);return t;};
/* ---------- DÜNYA PAZARI ---------- */
function supplyOf(i){const E=W().eco,N=NODES[i];let S=0;for(const c of C){if(c.code===W().player)continue;const e=E.c[c.code];S+=e.p[i]*N.out*yieldOf(e.d[i]);}const m=E.me;S+=m.p[i]*N.out*yieldOf(m.d[i]);return S;}
function price(i){const E=W().eco;return NODES[i].p*E.m[i];}
const embCut=(a,b)=>!!(W().emb[a+'>'+b]||W().emb[b+'>'+a]);
function bannedBy(a,b,i){return !!W().eco.ban[a+'>'+b+'>'+NODES[i].id];}
function accessFor(me){ // pazar erişimi: ilişkisi iyi, ambargosuz ülkelerin GSYH payı
  let ok=0,tot=0;for(const c of C){if(c.code===me)continue;tot+=c.gdp;if(I.rel(me,c.code)>=30&&!embCut(me,c.code))ok+=c.gdp;}return tot?ok/tot:0;
}
function suppliers(i){
  const E=W().eco,me=W().player,out=[];
  for(const c of C){if(c.code===me)continue;const e=E.c[c.code];if(e.p[i]<=0)continue;if(embCut(me,c.code)||bannedBy(c.code,me,i)||I.side2war(me,c.code))continue;const r=I.rel(me,c.code);if(r<20)continue;out.push({c:c.code,w:e.p[i]*(0.3+r/100),r});}
  return out;
}
function importPrice(i,r){const E=W().eco,m=E.me;return price(i)*(1.10+Math.max(0,(60-r)/250)+(NODES[i].st&&m.p[i]===0?0.2:0));}
const stake=i=>{const m=W().eco.me;return m.p[i]<=0?1:m.sh[i];};
function importUnits(i,qty,manual,fac){fac=fac==null?1:fac;
  const E=W().eco,m=E.me,sup=suppliers(i);if(!sup.length||qty<=0)return 0;
  const tot=sup.reduce((a,x)=>a+x.w,0);let bought=0;
  if(!manual){const cap=Math.max(0.5*qty,0.4*supplyOf(i));qty=Math.min(qty,cap);}
  for(const s of sup){const q=qty*s.w/tot,pr=importPrice(i,s.r)*q*fac;m.cash-=pr;m.cost[i]+=pr;bought+=q;
    E.tv[s.c]=(E.tv[s.c]||0)+pr;m.sup[i]=m.sup[i]||{};m.sup[i][s.c]=(m.sup[i][s.c]||0)*0.998+q;}
  return bought;
}
function salePrice(i,units){
  const E=W().eco,m=E.me,S=supplyOf(i)||1,share=units/S;
  return price(i)*(1-0.35*Math.min(1,share*3))*(0.55+0.45*m.access);
}
/* ---------- EKONOMİ HESAPLARI ---------- */
function inputCost(i){return NODES[i].in.reduce((a,[j,q])=>a+q*importPrice(j,60),0);}
function econ(i,pl,y){ // pl tesis sayısı için %100 sahiplik, tahmini yıllık
  const m=W().eco.me,N=NODES[i];y=y==null?yieldOf(m.d[i]):y;
  const prod=pl*N.out*y*365*(m.ut[i]),pr=price(i)*(0.88+0.12*m.access),unitCost=N.op+inputCost(i);
  const arm=LINES[N.id]?m.armsh[i]:0;
  const rev=prod*(1-arm)*pr,cost=prod*N.op*(0.4+0.6*m.ut[i])/Math.max(0.01,m.ut[i])+prod*inputCost(i);
  return {prod,rev,cost,profit:rev-cost,unitCost,pr};
}
function valueOf(i){const m=W().eco.me,N=NODES[i],pl=m.p[i];return pl*N.bc*(0.5+0.5*yieldOf(m.d[i]))+Math.max(0,econ(i,pl).profit)*3;}
/* ---------- İNŞAAT ---------- */
function matNeed(i,k){const N=NODES[i],o=[],b=N.bc*k,cp=NODES[NI.cement].p,sp=NODES[NI.steel].p;
  if(i!==NI.cement)o.push([NI.cement,b*(isMine(i)?0.03:0.06)/cp]);
  if(i!==NI.steel&&!isMine(i))o.push([NI.steel,b*0.10/sp]);
  if(N.req)for(const k2 in N.req)o.push([NI[k2],N.req[k2]*k]);
  return o;}
function quote(i,k,partner){
  k=Math.max(1,Math.min(20,Math.round(k||1)));
  const E=W().eco,m=E.me,N=NODES[i],queued=m.q[i].reduce((a,b)=>a+b.k,0),first=m.p[i]===0&&!queued&&m.d[i]===0&&!(m.know[i]>0);
  let cost=0;for(let t=0;t<k;t++)cost+=N.bc*((first&&t===0)?1.6:1)*(1+0.04*Math.min(10,m.p[i]+queued+t));
  let days=Math.round(N.bd*(first?1.3:1)*(1+0.03*(k-1)));
  if(partner){cost*=0.75;days=Math.round(days*0.8);}
  const o={cost,days,first,k,msgs:[],pre:[],mat:[],partner:partner||''};
  if(isMine(i)&&!(m.rs[i]>0))o.msgs.push('Ülkende bu kaynağın bilinen rezervi yok. Önce maden arama yap.');
  for(const j of PREI[i]){const ok=m.p[j]>0;o.pre.push({j,ok});if(!ok)o.msgs.push('Önce '+NODES[j].n.toLowerCase()+' kurmalısın.');}
  o.buyCost=0;o.canBuy=true;
  for(const [j,need] of matNeed(i,k)){const have=m.st[j],ok=have>=need*0.9999,short=Math.max(0,need-have);let bp=0;
    if(!ok){const sp=suppliers(j).sort((a,b)=>b.w-a.w)[0];if(!sp)o.canBuy=false;else bp=short*importPrice(j,sp.r);}
    o.mat.push({j,need,have,ok,short,bp});o.buyCost+=bp;}
  o.matOk=o.mat.every(x=>x.ok);
  if(m.cash<cost)o.msgs.push('Kasada yeterli para yok ('+mn(cost)+' gerekir).');
  o.ok=!o.msgs.length&&o.matOk;
  o.okBuy=!o.msgs.length&&!o.matOk&&o.canBuy&&m.cash>=cost+o.buyCost;
  return o;
}
function bestPartner(i){
  const E=W().eco,me=W().player;let best=null;
  for(const c of C){if(c.code===me)continue;const e=E.c[c.code];if(e.p[i]<=0||embCut(me,c.code)||bannedBy(c.code,me,i)||I.side2war(me,c.code))continue;const r=I.rel(me,c.code);if(r<60)continue;const sc=e.p[i]*r;if(!best||sc>best.sc)best={c:c.code,sc,r};}
  return best;
}
function build(i,k,partner,autoBuy){
  const E=W().eco,m=E.me,q=quote(i,k,partner);k=q.k;
  if(q.msgs.length)return q;
  if(!q.matOk){
    if(!autoBuy||!q.okBuy){q.ok=false;q.msgs.push('Malzeme eksik.');return q;}
    for(const x of q.mat)if(!x.ok){const got=importUnits(x.j,x.short*1.001,true);m.st[x.j]+=got;m.stf[x.j]=Math.min(m.stf[x.j],m.st[x.j]);}
    if(m.mat&&0){}
    if(!matNeed(i,k).every(([j,need])=>m.st[j]>=need*0.999)){q.ok=false;q.msgs.push('Malzeme tedarik edilemedi.');return q;}
  }
  const N=NODES[i];
  m.cash-=q.cost;m.cost[i]+=q.cost;
  for(const [j,need] of matNeed(i,k))m.st[j]=Math.max(0,m.st[j]-need);
  m.q[i].push({left:q.days,k,tr:partner||''});
  I.news(nm(W().player)+', '+N.n.toLowerCase()+' yatırımına başladı'+(k>1?' ('+k+' tesis)':'')+(partner?' ('+nm(partner)+' ile teknoloji ortaklığı)':'')+'.',q.first?6:3,[W().player].concat(partner?[partner]:[]),'eco');
  if(partner)I.dRel(W().player,partner,2);
  q.ok=true;return q;
}
/* maden arama */
const exploreCost=i=>Math.max(30,Math.round(NODES[i].bc*0.12));
function explore(i){const m=W().eco.me,c=exploreCost(i);if(m.cash<c||m.expl.some(x=>x.i===i))return false;m.cash-=c;m.expl.push({i,left:240});return true;}
/* ---------- ÖZELLEŞTİRME / KAMULAŞTIRMA ---------- */
function privQuote(i,frac){const m=W().eco.me,V=valueOf(i),sh=m.sh[i];const dsh=sh*frac;return {V,sh,dsh,cash:V*dsh*0.92,lossYr:econ(i,m.p[i]).profit*dsh,after:sh-dsh};}
function privatize(i,frac){const m=W().eco.me,q=privQuote(i,frac);if(q.dsh<=0)return false;m.cash+=q.cash;m.sh[i]=Math.max(0,m.sh[i]-q.dsh);I.news(nm(W().player)+', '+NODES[i].n.toLowerCase()+' hisselerinin %'+Math.round(q.dsh*100)+'\'ini özelleştirdi.',4,[W().player],'eco');return q;}
function natQuote(i,add){const m=W().eco.me,V=valueOf(i);const d=Math.min(add,1-m.sh[i]);return {V,d,cash:V*d*1.25,after:m.sh[i]+d};}
function nationalize(i,add){const m=W().eco.me,q=natQuote(i,add);if(q.d<=0||m.cash<q.cash)return false;m.cash-=q.cash;m.sh[i]=Math.min(1,m.sh[i]+q.d);I.news(nm(W().player)+', '+NODES[i].n.toLowerCase()+' sektöründe %'+Math.round(q.d*100)+' hisse kamulaştırdı.',4,[W().player],'eco');return q;}
/* ---------- YABANCI FABRİKA ORTAKLIĞI ---------- */
function stakeVal(code,i){const e=W().eco.c[code],N=NODES[i];return e.p[i]*N.bc*(0.45+0.55*yieldOf(e.d[i]))*(N.st?1.5:1);}
function stakeQuote(code,i,share){
  const E=W().eco,m=E.me,me=W().player,e=E.c[code],N=NODES[i],r=I.rel(me,code),o={msgs:[],share:0,cost:0,perYear:0};
  if(!e||e.p[i]<=0)o.msgs.push('Bu ülkede bu sektörde tesis yok.');
  if(embCut(me,code))o.msgs.push('Ambargo var.');
  if(I.side2war(me,code))o.msgs.push('Savaş halindesiniz.');
  if(bannedBy(code,me,i))o.msgs.push(nm(code)+' bu sektörde sana ihracat yasağı uyguluyor.');
  if(r<45)o.msgs.push('İlişki en az %45 olmalı (şu an %'+r+').');
  const sold=m.fs[code+'>'+N.id]||0,room=Math.max(0,0.49-sold);
  if(room<=0.0001)o.msgs.push('Bu tesislerde azami %49 pay alınabilir; alabileceğin pay doldu.');
  share=Math.min(share,room);o.share=share;o.room=room;
  const prem=1+Math.max(0,70-r)/150;
  if(e)o.cost=stakeVal(code,i)*share*prem;
  if(e)o.perYear=share*e.p[i]*N.out*yieldOf(e.d[i])*365;
  if(m.cash<o.cost)o.msgs.push('Kasada yeterli para yok ('+mn(o.cost)+' gerekir).');
  o.ok=!o.msgs.length&&share>0.0001;return o;
}
function buyStake(code,i,share){const q=stakeQuote(code,i,share);if(!q.ok)return q;const m=W().eco.me,k=code+'>'+NODES[i].id;m.cash-=q.cost;m.fs[k]=(m.fs[k]||0)+q.share;
  I.dRel(W().player,code,Math.min(4,Math.ceil(q.share*10)));I.news(nm(W().player)+', '+nm(code)+'\'deki '+NODES[i].n.toLowerCase()+' tesislerinde %'+Math.round(q.share*100)+' ortak oldu.',4,[W().player,code],'eco');return q;}
function sellStake(code,i){const m=W().eco.me,k=code+'>'+NODES[i].id,s=m.fs[k]||0;if(!s)return 0;const prem=1;const v=stakeVal(code,i)*s*0.85*prem;m.cash+=v;delete m.fs[k];return v;}
/* ---------- AJAN / İSTİHBARAT ---------- */
const AG_COST=25,AG_DAYS=14;
function agentRisk(code){const r=I.rel(W().player,code),g=C[IDX[code]].gdp;return clamp(0.10+Math.max(0,60-r)/150+Math.min(0.15,g/20000),0.08,0.6);}
function sendAgent(code){const m=W().eco.me;if(m.cash<AG_COST||m.ops.some(o=>o.c===code))return false;m.cash-=AG_COST;m.ops.push({c:code,left:AG_DAYS});return true;}
function agentDone(o){
  const E=W().eco,m=E.me,me=W().player,w=W();
  if(rnd()<agentRisk(o.c)){
    I.dRel(me,o.c,-12);
    I.news(nm(o.c)+', '+nm(me)+' adına çalışan bir ajanı yakaladı. Diplomatik kriz çıktı.',7,[me,o.c],'dip');
  }else{
    const e=E.c[o.c],snap={};NODES.forEach((N,i)=>{if(isMine(i))snap[N.id]={rs:e.rs[N.id]||0,p:e.p[i],y:yieldOf(e.d[i])};});
    m.intel[o.c]={day:w.day,rs:snap};
    I.notify('Ajan raporu geldi: '+nm(o.c)+' kaynakları öğrenildi.');
  }
}
function depShares(i){const m=W().eco.me,s=m.sup[i]||{},t=Object.values(s).reduce((a,b)=>a+b,0);if(!t)return [];return Object.entries(s).map(([c,v])=>[c,v/t]).sort((a,b)=>b[1]-a[1]);}
/* ---------- GÜNLÜK ADIM ---------- */
function step(){
  const E=ensure();if(!E)return;const w=W(),m=E.me,me=w.player,pc=C[IDX[me]];
  const bud=pc.gdp*1000*0.01/365;m.cash+=bud;
  m.access=accessFor(me);
  const net0=m.cash;
  for(let i=0;i<NT;i++){
    E.dem[i]*=1+0.04/365;if(rnd()<0.003)E.sh[i]=(rnd()<0.5?-1:1)*(0.15+rnd()*0.2);E.sh[i]*=0.985;
    const S=supplyOf(i)||0.001,tg=clamp(Math.pow(E.dem[i]*(1+E.sh[i])/S,0.7),0.45,2.2);
    E.m[i]+=0.06*(tg-E.m[i])+(rnd()-0.5)*0.03;E.m[i]=clamp(E.m[i],0.4,2.5);
    if(Math.abs(E.sh[i])>0.3&&!E._n){E._n=1;I.news('Küresel pazarda '+NODES[i].n.toLowerCase().replace(' fabrikası','').replace(' madeni','')+' fiyatları '+(E.sh[i]<0?'çöktü: aşırı arz':'fırladı: talep patlaması')+'.',4,[],'eco');}
    if(Math.abs(E.sh[i])<0.1)E._n=0;
  }
  // maden arama
  for(const x of m.expl)x.left--;
  for(const x of m.expl.filter(x=>x.left<=0)){const N=NODES[x.i],p=clamp(0.18+(DEPLIM[N.dep]||0.05)*1.5,0.15,0.6);
    if(rnd()<p){m.rs[x.i]=N.out*365*(6+rnd()*22);m.dep[N.dep]=true;E.c[me].rs[N.id]=m.rs[x.i];E.c[me].dep[N.dep]=true;I.news(nm(me)+', '+N.n.toLowerCase().replace(' madeni','').replace(' ocağı','')+' yatağı keşfetti.',5,[me],'eco');I.notify('Arama başarılı: '+N.n+' için yeni yatak bulundu.');}
    else I.notify('Arama sonuçsuz: '+N.n+' için işlenebilir yatak bulunamadı.');}
  m.expl=m.expl.filter(x=>x.left>0);
  // ajanlar
  for(const o of m.ops)o.left--;
  for(const o of m.ops.filter(o=>o.left<=0))agentDone(o);
  m.ops=m.ops.filter(o=>o.left>0);
  // kendi üretim zinciri
  for(let i=0;i<NT;i++){
    const N=NODES[i];m.rev[i]*=0.97;m.cost[i]*=0.97;m.stf[i]=Math.min(m.stf[i],m.st[i]);
    for(const b of m.q[i])b.left--;
    const dn=m.q[i].filter(b=>b.left<=0);
    if(dn.length){m.q[i]=m.q[i].filter(b=>b.left>0);
      for(const b of dn){const p0=m.p[i];if(p0===0){m.sh[i]=1;m.d[i]=Math.max(m.d[i],b.tr?150:0,Math.min(300,m.know[i]||0));}else m.sh[i]=(m.sh[i]*p0+b.k)/(p0+b.k);
        m.p[i]+=b.k;m.own[i]+=b.k;I.news(nm(me)+': '+N.n+' hizmete girdi'+(b.k>1?' (+'+b.k+')':'')+'.',p0===0?6:3,[me],'eco');I.notify(N.n+' hizmete girdi'+(b.k>1?' (+'+b.k+' tesis)':'')+'.');}}
    const pl=m.p[i];if(pl<=0)continue;
    if(isMine(i)&&m.rs[i]<=1e-6){if(!m.dead)m.dead={};if(!m.dead[i]){m.dead[i]=1;I.notify(N.n+': rezerv tükendi, üretim durdu.');}continue;}
    const y=yieldOf(m.d[i]),ut=m.ut[i];let units=pl*N.out*y*ut;
    if(isMine(i))units=Math.min(units,m.rs[i]);
    for(const [j,qy] of N.in){
      const need=units*qy;
      if(m.st[j]<need&&m.imp[j]){const got=importUnits(j,need-m.st[j],false,m.sh[i]);m.st[j]+=got;}
      units=Math.min(units,m.st[j]/qy);
    }
    for(const [j,qy] of N.in)m.st[j]-=units*qy;
    if(isMine(i))m.rs[i]-=units;
    let inv=0;
    if(LINES[N.id]){inv=units*m.armsh[i];for(const L of LINES[N.id])m.ln[L[0]]+=inv*L[3]*L[4];}
    m.st[i]+=units-inv;m.cum[i]+=units;m.d[i]+=1;m.prodDay[i]=units;
    const fix=pl*N.out*N.op*m.sh[i]*(0.4+0.6*ut);m.cash-=fix;m.cost[i]+=fix;
  }
  // yabancı ortaklıklardan gelen pay
  for(const k in m.fs){const [code,id]=k.split('>'),i=NI[id],sh=m.fs[k],e=E.c[code];if(!e||e.p[i]<=0)continue;
    if(embCut(me,code)||I.side2war(me,code)||bannedBy(code,me,i))continue;
    const N=NODES[i],u=sh*e.p[i]*N.out*yieldOf(e.d[i]);
    if(LINES[id]){for(const L of LINES[id])m.ln[L[0]]+=u*0.5*L[3]*L[4];}
    else if(isRaw(i)){m.st[i]+=u;m.stf[i]+=u;}
    else m.cash+=u*price(i)*0.12;
    m.know[i]+=sh*2;if(m.p[i]>0)m.d[i]+=sh*3;}
  // satış
  for(let i=0;i<NT;i++){
    const selling=isRaw(i)?m.sell[i]:1;
    if(selling&&m.st[i]>1e-6){
      const ban=m.ctl[i]?0.85:1,u=m.st[i],pr=salePrice(i,u)*ban,f=Math.min(m.stf[i],u),v=((u-f)*stake(i)+f)*pr;m.cash+=v;m.rev[i]+=v;m.st[i]=0;m.stf[i]=0;
    }
  }
  if(w.day%30===0){
    for(let i=0;i<NT;i++)if(m.ctl[i]&&m.p[i]>0){
      const L=C.filter(c=>c.code!==me&&I.rel(me,c.code)<45).sort((a,b)=>b.gdp-a.gdp).slice(0,6);
      for(const c of L)I.dRel(me,c.code,-3);
      if(L.length)I.news(nm(me)+', '+NODES[i].n.toLowerCase().replace(' fabrikası','')+' ihracatını kısıtladı; '+L.slice(0,3).map(c=>c.name).join(', ')+' tepki gösterdi.',6,[me].concat(L.slice(0,3).map(c=>c.code)),'eco');
    }
    for(const c in E.tv){if(E.tv[c]>200)I.dRel(me,c,Math.min(3,Math.floor(E.tv[c]/1500)+1));}E.tv={};
    // borç faizi
    if(I.debtFlows){const f=I.debtFlows();m.cash+=f.recv-f.pay;m.dbm=f.recv-f.pay;}
  }
  agStep(E,m,pc);
  if(m.cash<0){m.cash*=1+0.0004;if(w.day%30===0){hapAdd(-0.08);}}
  if(m.cash<-5000&&!m.warned){m.warned=1;I.news(nm(me)+' bütçe açığı büyüyor: uluslararası kurumlar uyarıda bulundu.',6,[me],'eco');I.notify('Bütçe açığı büyüyor: kasa eksiye düştü.');}
  if(m.cash>=0)m.warned=0;
  m.prof.push(m.cash-net0);if(m.prof.length>30)m.prof.shift();
  aiStep(E,w);
}
function agStep(E,m,pc){
  const A=m.ag,dm=demand(pc,A),sl=m.sl,w=W();
  // hava / hastalık
  if(m.wl>0){m.wl--;if(m.wl===0)m.w=[1,1,1,1,1];}
  else if(rnd()<0.0006*(0.5+hh(pc.code+'dr'))){m.wl=120;const k=Math.floor(rnd()*5);m.w=[0.85,0.85,0.85,0.85,0.85];m.w[k]=0.6;I.news(nm(pc.code)+'\'de kuraklık: tarım üretimi düşüyor.',6,[pc.code],'eco');I.notify('Kuraklık: tarım üretimi düşüyor.');}
  if(m.dis>0)m.dis--;else if(rnd()<0.0005*(1-0.8*m.vac)){m.dis=60;A.c*=0.94;A.s*=0.94;I.news(nm(pc.code)+'\'de hayvan hastalığı salgını: sürülerde kayıp.',6,[pc.code],'eco');I.notify('Hayvan hastalığı salgını: sürülerde kayıp.');}
  // dünya tarım fiyatları
  for(let k=0;k<COMS.length;k++){E.ash[k]*=0.99;if(rnd()<0.002)E.ash[k]=(rnd()<0.5?-1:1)*(0.15+rnd()*0.25);E.am[k]+=0.05*((1+E.ash[k])-E.am[k])+(rnd()-0.5)*0.02;E.am[k]=clamp(E.am[k],0.5,2.2);}
  // proje kuyruğu
  for(const p of m.proj)p.left--;
  while(m.proj.length&&m.proj.some(p=>p.left<=0)){const idx=m.proj.findIndex(p=>p.left<=0),p=m.proj.splice(idx,1)[0];
    if(p.k==='irr')A.ym[p.i]=Math.min(1.6,A.ym[p.i]+0.08);else if(p.k==='seed')A.ym[p.i]=Math.min(1.6,A.ym[p.i]+0.05);else if(p.k==='land')A.k[p.i]*=1.10;
    else if(p.k==='herdc')A.c*=1.05;else if(p.k==='herds')A.s*=1.05;else if(p.k==='vac')m.vac=Math.min(1,m.vac+0.34);
    I.news(nm(pc.code)+': '+p.t+' tamamlandı.',3,[pc.code],'eco');I.notify(p.t+' tamamlandı.');}
  const pr=produce(A,sl),feedOk=m.fi[1]>=0.8;
  let secW=0,secS=0;const W_={wheat:0.3,corn:0.1,rice:0.15,fruit:0.15,meat:0.15,milk:0.15};
  for(let k=0;k<COMS.length;k++){
    const id=COMS[k],wk=k<5?m.w[k]:1,prod=pr[id]*wk/365,d=dm[id]/365,p=COMP[id]*E.am[k];
    let have=prod;
    if(prod>d){ if(m.sellAg[k]){const v=(prod-d)*p*0.92*(0.7+0.3*m.access)*AGSH;m.cash+=v;} }
    else{ const need=d-prod; if(m.impAg[k]){const c=need*p*(1.12+0.35*(1-m.access))*AGSH;m.cash-=c;have=d;} }
    const cover=Math.min(1.5,d>0?have/d:1);m.fi[k]+=0.03*(cover-m.fi[k]);
    if(W_[id]!=null){secW+=W_[id];secS+=W_[id]*Math.min(1,m.fi[k]);}
  }
  m.food=secS/secW;
  if(m.fi.slice(0,5).every((v,k)=>k===3||v>=0.995)&&m.fi[5]>=0.995&&m.fi[6]>=0.995)m.adays++;else m.adays=0;
  // sürü dinamiği
  const b=[0.30,0.45],mt=[0.05+(feedOk?0:0.04),0.08+(feedOk?0:0.04)];
  A.c*=1+(b[0]-mt[0]-sl[0])/365;A.s*=1+(b[1]-mt[1]-sl[1])/365;
  // gıda krizi
  if(w.day%30===0){if(m.food<0.85){hapAdd(-0.12);I.news(nm(pc.code)+'\'de gıda kıtlığı: halk sokakta, hükümete baskı artıyor.',6,[pc.code],'eco');I.notify('Gıda kıtlığı: halkın memnuniyeti düşüyor.');}else if(m.food>=1&&E.hapd<0)hapAdd(0.03);}
}
const STRAT=NODES.filter(N=>N.st).map(N=>N.id);
function aiStep(E,w){
  if(w.day%30!==0)return;
  const me=w.player;
  for(const c of C){
    if(c.code===me)continue;const e=E.c[c.code];
    for(let i=0;i<NT;i++){
      const N=NODES[i];if(N.dep&&!e.dep[N.dep])continue;
      const gate=N.st?300:60;if(c.gdp<gate)continue;
      let pad=(e.p[i]>0?0.02:0.003*Math.sqrt(c.gdp)/30)*(E.m[i]>1.1?2:E.m[i]<0.8?0.2:1);
      if(N.in.some(([j])=>supplyOf(j)<=0))pad*=0.2;
      if(rnd()<pad){e.p[i]++;if(e.p[i]===1&&c.gdp>300&&N.st){I.news(nm(c.code)+' ilk '+N.n.toLowerCase().replace(' fabrikası','')+' yatırımını açıkladı: teknoloji yarışı kızışıyor.',5,[c.code],'eco');e.d[i]=0;}}
      else if(e.p[i]>0&&E.m[i]<0.7&&rnd()<0.01)e.p[i]--;
      if(e.p[i]>0)e.d[i]+=30;
    }
  }
  for(const c of C){if(c.code===me)continue;const e=E.c[c.code];for(let i=0;i<NT;i++){if(!isMine(i)||e.p[i]<=0)continue;const N=NODES[i];e.rs[N.id]-=e.p[i]*N.out*yieldOf(e.d[i])*30;if(e.rs[N.id]<=0){e.rs[N.id]=0;e.p[i]=0;e.dep[N.dep]=false;}}}
  // ihracat kısıtları (teknoloji gerilimi)
  for(const id of STRAT){const i=NI[id];
    for(const c of C){if(c.code===me||E.c[c.code].p[i]<2||c.gdp<200)continue;
      for(let t=0;t<3;t++){const b=C[Math.floor(rnd()*N)];if(b.code===c.code||b.gdp<80)continue;const k=c.code+'>'+b.code+'>'+id;
        if(!E.ban[k]&&I.rel(c.code,b.code)<=22&&rnd()<0.12){E.ban[k]=w.day;I.dRel(c.code,b.code,-4);I.news(nm(c.code)+', '+nm(b.code)+'\'e '+NODES[i].n.toLowerCase().replace(' fabrikası','').replace(' imalatı','')+' ihracatını yasakladı.',b.code===me?9:6,[c.code,b.code],'eco');}
        else if(E.ban[k]&&I.rel(c.code,b.code)>=40&&rnd()<0.25){delete E.ban[k];I.news(nm(c.code)+', '+nm(b.code)+'\'e yönelik teknoloji ihracat yasağını kaldırdı.',4,[c.code,b.code],'eco');}}}}
}
/* ---------- ARAYÜZ ---------- */
const css=document.createElement('style');css.textContent=`
.et{width:100%;border-collapse:collapse;font-size:14px;min-width:760px}.et th{font:600 11px 'Rajdhani',sans-serif;letter-spacing:.12em;color:var(--am);text-align:right;padding:4px 6px;border-bottom:1px solid var(--ln2)}
.et th:first-child,.et td:first-child{text-align:left}.et td{padding:5px 6px;text-align:right;border-bottom:1px solid rgba(255,255,255,.06);font-family:'Share Tech Mono',monospace;font-size:13px;vertical-align:middle}
.et td:first-child{font-family:'Rajdhani',sans-serif;font-weight:600;font-size:14px}.et .neg{color:var(--rd)}.et .pos{color:var(--gr)}.et .cat td{color:var(--am);letter-spacing:.14em;font-size:12px;padding-top:14px;text-align:left}
.eb{font:600 12px 'Rajdhani',sans-serif;letter-spacing:.08em;padding:4px 8px;margin:1px;background:rgba(63,224,240,.06);color:var(--tx);border:1px solid var(--ln2);cursor:pointer}
.eb:hover{background:rgba(63,224,240,.25)}.eb.on{background:var(--cy);color:#001}.eb.off{opacity:.55}.eb.big{font-size:15px;padding:9px 18px;background:var(--cy);color:#001;border-color:var(--cy)}.eb.big:hover{filter:brightness(1.15)}
.eb.am{border-color:var(--am);color:var(--am)}.eb.rd{border-color:var(--rd);color:var(--rd)}
.hv{opacity:0;transition:opacity .12s;white-space:nowrap}.et tr:hover .hv{opacity:1}@media (hover:none){.hv{opacity:1}}
.eh{font-size:13px;opacity:.8;margin:6px 0}#wmain{overflow-x:auto}.fsub{font-weight:400;opacity:.65;font-size:11px;display:block}
.fm{width:min(1000px,94%)!important;max-height:92%;overflow:auto}.fm.narrow{width:min(540px,92%)!important}.fm h3{margin:0 0 8px}.fm p{font-size:15px;margin:6px 0}
.fgrid{display:grid;grid-template-columns:300px 1fr;gap:16px}@media (max-width:760px){.fgrid{grid-template-columns:1fr}}
.flist{max-height:62vh;overflow:auto;border:1px solid var(--ln)}.flist .fc{padding:5px 10px;font:600 11px 'Rajdhani';letter-spacing:.14em;color:var(--am);background:rgba(255,178,61,.08);position:sticky;top:0}
.fr{display:flex;justify-content:space-between;gap:8px;padding:6px 10px;cursor:pointer;font-weight:600;font-size:14px;border-left:3px solid transparent}.fr:hover{background:rgba(63,224,240,.1)}.fr.sel{background:rgba(255,178,61,.16);border-left-color:var(--am)}
.fr small{font:11px 'Share Tech Mono';white-space:nowrap}.fr small.g{color:var(--gr)}.fr small.r{color:var(--rd)}.fr small.a{color:var(--am)}
.fd{font-size:14px;line-height:1.5}.fd .ok{color:var(--gr)}.fd .no{color:var(--rd)}.fd h4{margin:12px 0 4px!important}
.fd input[type=number]{width:90px;background:#06121f;color:var(--tx);border:1px solid var(--ln2);padding:4px 6px;font:14px 'Share Tech Mono'}.fd input[type=range]{width:100%}
.kv{display:flex;justify-content:space-between;border-bottom:1px solid rgba(255,255,255,.06);padding:2px 0}.kv b{font-family:'Share Tech Mono',monospace;font-weight:400}
`;
document.head.appendChild(css);
const pc=(x,d)=>f1(x*100,d==null?0:d)+'%';
const dq=(i,x)=>x*NODES[i].fq;
const dqs=(i,x)=>{const v=x*NODES[i].fq,a=Math.abs(v);return f1(v,a<10?2:a<100?1:0)+' '+NODES[i].du;};
const yr=(x,N)=>dqs(N.i,x);
const dpr=i=>{const N=NODES[i];if(N.val)return '—';const v=price(i)/N.fq*N.psc;return fmtN(v)+' $/'+N.base;};
const tog=(on,e,t1,t2)=>'<button class="eb '+(on?'on':'off')+'" data-e="'+e+'">'+(on?(t1||'EVET'):(t2||'HAYIR'))+'</button>';
function modal(html,btns,narrow){const m=document.getElementById('wmod');m.innerHTML='<div class="wm fm'+(narrow?' narrow':'')+'">'+html+'<div class="wb"></div></div>';const wb=m.querySelector('.wb');
  btns.forEach(([t,f,cls])=>{const b=document.createElement('button');b.className='btn ghost '+(cls||'');b.textContent=t;b.onclick=()=>{const r=f&&f(m);if(r===false)return;m.style.display='none';I.render();};wb.appendChild(b);});
  m.style.display='flex';return m;}
const note=(t)=>modal('<h3>BİLGİ</h3><p>'+t+'</p>',[['Tamam']],1);
function cards(me,m,c){
  const net=m.prof.length?m.prof.reduce((a,b)=>a+b,0)/m.prof.length:0;
  return '<div class="wgrid"><div class="wk"><small>KASA</small><b class="'+(m.cash<0?'neg':'')+'">'+mn(m.cash)+'</b></div><div class="wk"><small>GÜNLÜK NET (30 gün ort.)</small><b class="'+(net<0?'neg':'pos')+'">'+mn(net)+'</b></div><div class="wk"><small>GÜNLÜK YATIRIM BÜTÇESİ</small><b>'+mn(c.gdp*1000*0.01/365)+'</b></div><div class="wk"><small>PAZAR ERİŞİMİ</small><b>%'+Math.round(m.access*100)+'</b>'+I.bar(m.access,1,m.access<0.6?'var(--rd)':'var(--gr)')+'</div></div>';
}
/* ---------- FABRİKALAR ---------- */
function techHtml(sel,me){
  const E=ensure(),isMe=sel===me,m=E.me,src=isMe?m:E.c[sel],c=C[IDX[sel]];let h='';
  if(isMe){
    h+=cards(me,m,c);
    h+='<div style="margin:12px 0"><button class="eb big" data-e="newf|-1">+ YENİ FABRİKA KUR</button> <button class="eb" data-e="newf|-2">ŞARTLARI VE EKSİKLERİMİ GÖSTER</button></div>';
    h+='<p class="eh">Herkes aynı kurallarla oynar, seviye yok. Verim, tesisin çalıştığı gün sayısıyla artar. Satırın üzerine gelince <b>ÜRETİMİ DENETLE</b> ve <b>ÖZELLEŞTİR</b> düğmeleri çıkar. Fabrikaların ürünleri otomatik satılır; madenleri ve hammaddeleri dışarıdan alıp satmak için <b>MADEN</b> sekmesine bak. Başlangıç verileri yaklaşık model tahminidir.</p>';
  }else h+='<p class="eh">'+c.name+' için tahmini sanayi altyapısı (genel bilgilere dayalı model). Tesis sayısı kabaca göreceli büyüklüğü gösterir. <b>ORTAK OL</b> ile bu ülkenin tesislerinden pay alıp üretiminden (hammadde, silah, teknoloji ya da kâr) yararlanabilirsin.</p>';
  h+='<table class="et"><tr><th>FABRİKA</th><th>TESİS</th><th>VERİM</th>'+(isMe?'<th>ÜRETİM / YIL</th><th>KÂR / YIL</th><th>DEVLET PAYI</th><th></th>':'<th>DÜNYA PAYI</th><th>DURUM</th><th></th>')+'</tr>';
  let lastCat='',any=false;
  NODES.forEach((N,i)=>{
    if(isMine(i))return;
    const pl=src.p[i],q=isMe?m.q[i].reduce((a,b)=>a+b.k,0):0;if(pl<=0&&!q)return;
    if(N.cat!==lastCat){lastCat=N.cat;h+='<tr class="cat"><td colspan="7">'+CATS[N.cat]+'</td></tr>';}any=true;
    const y=yieldOf(src.d[i]),Sw=supplyOf(i)||1,my=pl*N.out*y,fac=FAC[sel]&&FAC[sel][N.id];
    let row='<tr title="'+N.n+'"><td>'+N.n+(fac?'<small class="fsub">'+fac+'</small>':'')+'</td><td>'+pl+(q?' <span style="color:var(--am)">(+'+q+')</span>':'')+'</td><td>'+(pl>0?pc(y):'—')+'</td>';
    if(isMe){
      const e=econ(i,pl);
      row+='<td>'+(pl>0?yr(e.prod,N):'—')+(m.ut[i]<1?'<small class="fsub">%'+Math.round(m.ut[i]*100)+' kapasite</small>':'')+'</td><td class="'+(e.profit<0?'neg':'pos')+'">'+(pl>0?mn(e.profit*m.sh[i]):'—')+'</td><td>%'+Math.round((pl>0?m.sh[i]:1)*100)+'</td>';
      row+='<td><span class="hv"><button class="eb" data-e="insp|'+i+'">ÜRETİMİ DENETLE</button>'+(pl>0?'<button class="eb am" data-e="priv|'+i+'">ÖZELLEŞTİR</button>':'')+'</span></td>';
    }else{
      const mine=m.fs[sel+'>'+N.id];
      row+='<td>'+pc(my/Sw,1)+'</td><td>'+(mine?'<span style="color:var(--gr)">ORTAĞIM %'+Math.round(mine*100)+'</span>':'—')+'</td><td><button class="eb" data-e="stk|'+sel+'|'+i+'">ORTAK OL</button></td>';
    }
    h+=row+'</tr>';
  });
  h+='</table>';
  if(!any)h+='<p class="wnote">'+(isMe?'Henüz fabrikan yok. "YENİ FABRİKA KUR" ile başla.':'Bu ülkede kayıtlı fabrika yok.')+'</p>';
  if(isMe){
    const fs=Object.keys(m.fs);
    h+='<h4 style="margin:16px 0 4px;color:var(--am);letter-spacing:.1em">YABANCI ORTAKLIKLARIM</h4>';
    if(!fs.length)h+='<div class="eh">Başka ülkelerin fabrikalarında payın yok. O ülkenin sayfasında FABRİKALAR sekmesinden ORTAK OL.</div>';
    else h+='<table class="et"><tr><th>ÜLKE / SEKTÖR</th><th>PAY</th><th>YILLIK PAYIN</th><th>KAZANÇ TÜRÜ</th><th></th></tr>'+fs.map(k=>{const [code,id]=k.split('>'),i=NI[id],N=NODES[i],e=E.c[code],u=e?m.fs[k]*e.p[i]*N.out*yieldOf(e.d[i])*365:0;
      const kind=LINES[id]?'Silah stoğu':isRaw(i)?'Hammadde stoğu':'Kâr payı + teknoloji deneyimi';
      return '<tr><td>'+fl(code)+' '+nm(code)+' · '+N.n+'</td><td>%'+Math.round(m.fs[k]*100)+'</td><td>'+(LINES[id]?f1(u*0.5*LINES[id][0][3]*LINES[id][0][4],0)+' (ilk hat)':isRaw(i)?yr(u,N):mn(u*price(i)*0.12))+'</td><td>'+kind+'</td><td><button class="eb rd" data-e="unstk|'+code+'|'+i+'">PAYI SAT</button></td></tr>';}).join('')+'</table>';
    h+='<h4 style="margin:16px 0 4px;color:var(--am);letter-spacing:.1em">TEDARİK BAĞIMLILIĞI (son dönem ithalat payları)</h4><div class="eh">';
    let any2=false;NODES.forEach((N,i)=>{const d=depShares(i);if(d.length){any2=true;h+='<div><b>'+N.n+':</b> '+d.slice(0,4).map(([c,s])=>nm(c)+' %'+Math.round(s*100)).join(' · ')+'</div>';}});
    if(!any2)h+='Henüz dışarıdan girdi almıyorsun.';
    const bans=Object.keys(E.ban).filter(k=>k.split('>')[1]===me);
    if(bans.length)h+='<div style="color:var(--rd);margin-top:6px"><b>Sana uygulanan ihracat yasakları:</b> '+bans.map(k=>{const [a,b,n]=k.split('>');return nm(a)+' → '+NODES[NI[n]].n.toLowerCase().replace(' fabrikası','');}).join(', ')+'</div>';
    h+='</div>';
  }
  return h;
}
/* ---------- MADEN VE HAMMADDE ---------- */
function mineHtml(sel,me){
  const E=ensure(),isMe=sel===me,m=E.me,c=C[IDX[sel]];let h='';
  if(!isMe){
    const it=m.intel[sel],op=m.ops.find(o=>o.c===sel);
    h+='<p class="eh">Bir ülkenin maden rezervlerini öğrenmek için ajan göndermelisin. Ajan yakalanırsa ilişkiniz bozulur.</p>';
    if(it){
      h+='<p class="eh" style="color:var(--am)">Ajan raporu: gün '+it.day+' ('+(W().day-it.day)+' gün önce). Rakamlar o günkü durumdur.</p><table class="et"><tr><th>KAYNAK</th><th>REZERV</th><th>OCAK</th><th>ÜRETİM / YIL</th></tr>';
      NODES.forEach((N,i)=>{if(!isMine(i))return;const r=it.rs[N.id];h+='<tr><td>'+N.n+'</td><td>'+(r.rs>0?yr(r.rs,N):'yok')+'</td><td>'+r.p+'</td><td>'+(r.p>0?yr(r.p*N.out*r.y*365,N):'—')+'</td></tr>';});
      h+='</table>';
    }else h+='<div class="mc2" style="border:1px solid var(--ln);padding:14px;margin:10px 0"><b>'+c.name+'</b> için kaynak bilgin yok.</div>';
    h+='<div style="margin:12px 0">'+(op?'<span class="eh">Ajan yolda: '+op.left+' gün kaldı.</span>':'<button class="eb big" data-e="agent|'+sel+'">AJAN GÖNDER</button> <span class="eh">Maliyet '+mn(AG_COST)+' · süre '+AG_DAYS+' gün · yakalanma riski ≈ %'+Math.round(agentRisk(sel)*100)+' (ilişki düştükçe artar)</span>')+'</div>';
    return h;
  }
  h+=cards(me,m,c);
  h+='<p class="eh">Burada kendi madenlerini, rezervlerini ve fabrikalara girdi olan hammaddeleri görürsün. <b>Fazlayı sat</b>: HAYIR ise üretim stokta birikir (inşaat malzemesi biriktirmek için). <b>Eksiği ithal et</b>: EVET ise fabrikaların malzeme bulamazsa otomatik dışarıdan alınır. İthalat ve ihracat yalnızca ham maddeler ve ara mallar içindir; fabrikaların kendisi alınıp satılamaz.</p>';
  h+='<table class="et"><tr><th>KAYNAK / MALZEME</th><th>REZERV</th><th>OCAK</th><th>ÜRETİM / YIL</th><th>TÜKETİM / YIL</th><th>STOK</th><th>FİYAT</th><th>FAZLAYI SAT</th><th>EKSİĞİ İTHAL ET</th><th></th></tr>';
  let lastCat='';
  NODES.forEach((N,i)=>{
    if(!isRaw(i))return;
    const cat=isMine(i)?'MADENLER':'HAMMADDELER VE ARA MALLAR';if(cat!==lastCat){lastCat=cat;h+='<tr class="cat"><td colspan="10">'+cat+'</td></tr>';}
    const pl=m.p[i],prod=(isMine(i)&&m.rs[i]<=0?0:pl*N.out*yieldOf(m.d[i])*m.ut[i]*365);
    let cons=0;NODES.forEach((N2,k)=>{for(const [j,q] of N2.in)if(j===i&&m.p[k]>0)cons+=m.p[k]*N2.out*yieldOf(m.d[k])*m.ut[k]*q*365;});
    const pr=price(i),yrs=isMine(i)&&prod>0?m.rs[i]/prod:0;
    h+='<tr><td>'+N.n+(FAC[me]&&FAC[me][N.id]&&isMine(i)?'<small class="fsub">'+FAC[me][N.id]+'</small>':'')+'</td>';
    h+='<td>'+(isMine(i)?(m.rs[i]>0?yr(m.rs[i],N)+'<small class="fsub">~'+f1(yrs,0)+' yıl</small>':'<span class="neg">yok</span>'):'—')+'</td><td>'+(isMine(i)?pl+(m.q[i].length?' <span style="color:var(--am)">(+'+m.q[i].reduce((a,b)=>a+b.k,0)+')</span>':''):pl+' tesis')+'</td>';
    h+='<td>'+(prod>0?yr(prod,N):'—')+'</td><td>'+(cons>0?yr(cons,N):'—')+'</td><td>'+dqs(i,m.st[i])+'</td><td>'+dpr(i)+' <small style="opacity:.6">('+(E.m[i]>=1?'+':'')+Math.round((E.m[i]-1)*100)+'%)</small></td>';
    h+='<td>'+tog(m.sell[i],'sell|'+i)+'</td><td>'+tog(m.imp[i],'imp|'+i)+'</td><td style="white-space:nowrap">';
    h+='<button class="eb" data-e="buy|'+i+'">AL</button><button class="eb" data-e="sellm|'+i+'">SAT</button>';
    if(isMine(i)){h+=m.rs[i]>0?'<button class="eb" data-e="newf|'+i+'">OCAK AÇ</button>':'<button class="eb am" data-e="expl|'+i+'">MADEN ARA</button>';}
    if(N.st)h+='<button class="eb '+(m.ctl[i]?'on':'off')+'" data-e="ctl|'+i+'" title="Rakip ülkelere ihracatı kes">KISIT</button>';
    h+='</td></tr>';
  });
  h+='</table><div class="eh">KISIT: o üründe rakip ülkelere (ilişki %45 altı) ihracatı keser; gelir ve ilişki bedeli vardır. MADEN ARA: ülkende henüz bilinmeyen yatak için arama yapar (süre 240 gün, başarı garanti değil).</div>';
  if(m.expl.length)h+='<div class="eh"><b>Devam eden aramalar:</b> '+m.expl.map(x=>NODES[x.i].n+' ('+x.left+' gün)').join(' · ')+'</div>';
  if(m.ops.length)h+='<div class="eh"><b>Yoldaki ajanlar:</b> '+m.ops.map(o=>nm(o.c)+' ('+o.left+' gün)').join(' · ')+'</div>';
  const ints=Object.keys(m.intel);
  if(ints.length)h+='<div class="eh"><b>Elindeki istihbarat raporları:</b> '+ints.map(k=>nm(k)).join(', ')+' (ülke sayfasında MADEN sekmesinden görürsün)</div>';
  return h;
}
/* ---------- TARIM ve HAYVANCILIK ---------- */
function foodCards(m,A,isMe,herd){
  if(!isMe)return '<div class="wgrid"><div class="wk"><small>BÜYÜKBAŞ</small><b>'+f1(A.c,2)+' mn baş</b></div><div class="wk"><small>KÜÇÜKBAŞ</small><b>'+f1(A.s,2)+' mn baş</b></div></div>';
  return '<div class="wgrid"><div class="wk"><small>GIDA GÜVENLİĞİ ENDEKSİ</small><b class="'+(m.food<0.85?'neg':'')+'">%'+Math.round(m.food*100)+'</b>'+I.bar(m.food,1,m.food<0.85?'var(--rd)':'var(--gr)')+'</div>'+(herd?'<div class="wk"><small>BÜYÜKBAŞ</small><b>'+f1(A.c,2)+' mn baş</b></div><div class="wk"><small>KÜÇÜKBAŞ</small><b>'+f1(A.s,2)+' mn baş</b></div><div class="wk"><small>VETERİNERLİK KORUMASI</small><b>%'+Math.round(m.vac*100)+'</b></div>':'')+'</div>'+(m.wl>0?'<p class="eh" style="color:var(--rd)">Kuraklık sürüyor ('+m.wl+' gün): verim düşük.</p>':'')+(herd&&m.dis>0?'<p class="eh" style="color:var(--rd)">Hayvan hastalığı salgını sürüyor.</p>':'');
}
function agTable(sel,me,ks){
  const E=ensure(),isMe=sel===me,c=C[IDX[sel]],m=E.me,A=isMe?m.ag:E.c[sel].ag,sl=isMe?m.sl:SLAUGH,dm=demand(c,A),pr=produce(A,sl);
  let h='<table class="et"><tr><th>ÜRÜN</th><th>ÜRETİM (mn t/yıl)</th><th>İÇ TALEP</th><th>NET</th>'+(isMe?'<th>FİYAT $/t</th><th>FAZLAYI SAT</th><th>AÇIĞI İTHAL ET</th><th>YATIRIM</th>':'')+'</tr>';
  ks.forEach(k=>{const id=COMS[k],p=pr[id]*(isMe&&k<5?m.w[k]:1),d=dm[id],net=p-d;
    h+='<tr><td>'+COMN[id]+'</td><td>'+f1(p,2)+'</td><td>'+f1(d,2)+'</td><td class="'+(net<0?'neg':'pos')+'">'+(net>=0?'+':'')+f1(net,2)+'</td>';
    if(isMe)h+='<td>'+fmtN(COMP[id]*E.am[k])+' <small style="opacity:.6">('+(E.am[k]>=1?'+':'')+Math.round((E.am[k]-1)*100)+'%)</small></td><td>'+tog(m.sellAg[k],'asell|'+k)+'</td><td>'+tog(m.impAg[k],'aimp|'+k)+'</td><td>'+(k<5?'<button class="eb" data-e="proj|irr|'+k+'">SULAMA</button><button class="eb" data-e="proj|land|'+k+'">ARAZİ</button><button class="eb" data-e="proj|seed|'+k+'">TOHUM</button>':'')+'</td>';
    h+='</tr>';});
  return h+'</table>';
}
function cropHtml(sel,me){
  const E=ensure(),isMe=sel===me,m=E.me,A=isMe?m.ag:E.c[sel].ag;let h=foodCards(m,A,isMe,false);
  if(!isMe)h+='<p class="eh">Tahmini tarım profili (genel bilgilere dayalı model).</p>';
  h+=agTable(sel,me,[0,1,2,3,4]);
  if(isMe){h+='<div class="eh">Fazlayı sat: HAYIR ise fazla ürün satılmaz. Açığı ithal et: HAYIR ise açık dışarıdan alınmaz ve gıda güvenliği düşer. Kıtlık halk memnuniyetini düşürür. Gelirler dünya fiyatına ve pazar erişimine bağlıdır.</div>';
    if(m.proj.length)h+='<div class="eh"><b>Devam eden projeler:</b> '+m.proj.map(p=>p.t+' ('+p.left+' gün)').join(' · ')+'</div>';}
  return h;
}
function herdHtml(sel,me){
  const E=ensure(),isMe=sel===me,m=E.me,A=isMe?m.ag:E.c[sel].ag,sl=isMe?m.sl:SLAUGH;let h=foodCards(m,A,isMe,true);
  if(!isMe)h+='<p class="eh">Tahmini hayvancılık profili (genel bilgilere dayalı model).</p>';
  h+=agTable(sel,me,[5,6]);
  if(isMe){
    h+='<div style="margin-top:12px"><b>Kesim oranı:</b> büyükbaş %'+Math.round(sl[0]*100)+' / küçükbaş %'+Math.round(sl[1]*100)+' <button class="eb" data-e="sl|0|-1">BÜYÜK −</button><button class="eb" data-e="sl|0|1">BÜYÜK +</button><button class="eb" data-e="sl|1|-1">KÜÇÜK −</button><button class="eb" data-e="sl|1|1">KÜÇÜK +</button></div>';
    h+='<div style="margin-top:8px"><b>Yatırımlar:</b> <button class="eb" data-e="proj|herdc|0">DAMIZLIK (büyükbaş)</button><button class="eb" data-e="proj|herds|0">DAMIZLIK (küçükbaş)</button><button class="eb" data-e="proj|vac|0">AŞI PROGRAMI</button></div>';
    h+='<div class="eh">Yüksek kesim oranı şimdi daha çok et verir ama sürüyü küçültür (doğum ~%30/%45, doğal kayıp ~%5/%8). Sürü yemi için mısır tüketir; yem yetersizse kayıplar artar. Aşı programı salgın riskini düşürür.</div>';
    if(m.proj.length)h+='<div class="eh"><b>Devam eden projeler:</b> '+m.proj.map(p=>p.t+' ('+p.left+' gün)').join(' · ')+'</div>';
  }
  return h;
}
/* ---------- SİLAH ÜRETİMİ ---------- */
function armsHtml(sel){
  const w=W();if(!w||!w.eco||sel!==w.player)return '';
  const m=ensure().me;let h='<h4 style="margin:0 0 6px">ÜRETİMDEN GELEN STOK</h4><div class="wgrid">';let any=false;
  for(const k in LINES){const i=NI[k];for(const L of LINES[k]){any=true;const yrly=m.p[i]*NODES[i].out*yieldOf(m.d[i])*m.ut[i]*365*m.armsh[i]*L[3]*L[4];
    h+='<div class="wk"><small>'+L[1].toUpperCase()+'</small><b>'+fmtN(m.ln[L[0]]||0)+'</b><div style="font:12px \'Share Tech Mono\';opacity:.7;margin-top:4px">+'+f1(yrly,yrly<10?1:0)+' / yıl</div></div>';}}
  h+='</div><div class="eh">Silah fabrikaların varsa üretimin bir kısmı (varsayılan %25) ordu envanterine girer. Oranı ve üretimi FABRİKALAR sekmesinde ÜRETİMİ DENETLE ile ayarlarsın. Başlangıç stoğu model tahminidir. Aşağıdaki liste ülkenin başlangıçtaki açık kaynak envanteridir.</div>';
  return any?h:'';
}
/* ---------- MODALLER ---------- */
function newfModal(pre){
  const m=ensure().me;let sel=pre>=0?pre:-1,K=1,partnerOn=false;
  const draw=()=>{
    const list=[];let last='';
    let L='';
    NODES.forEach((N,i)=>{const q=quote(i,1,null);let st,cl;
      if(q.msgs.some(x=>x.startsWith('Ülkende')))[st,cl]=['REZERV YOK','r'];else if(q.pre.some(p=>!p.ok))[st,cl]=['ŞART EKSİK','r'];else if(m.cash<q.cost)[st,cl]=['PARA YOK','a'];else if(!q.matOk&&!q.okBuy)[st,cl]=['MALZEME YOK','a'];else if(!q.matOk)[st,cl]=['MALZEME ALINIR','g'];else[st,cl]=['HAZIR','g'];
      if(N.cat!==last){last=N.cat;L+='<div class="fc">'+CATS[N.cat]+'</div>';}
      L+='<div class="fr'+(i===sel?' sel':'')+'" data-i="'+i+'"><span>'+N.n+(m.p[i]?' ('+m.p[i]+')':'')+'</span><small class="'+cl+'">'+st+'</small></div>';});
    let D='<p>Soldan kurmak istediğin sektörü seç. Şartlar ve eksik kaynaklar burada görünür.</p>';
    if(sel>=0){
      const N=NODES[sel],pt=bestPartner(sel),q=quote(sel,K,partnerOn&&pt?pt.c:null),e=econ(sel,K,0.4),e2=econ(sel,K,0.95),fac=FAC[W().player]&&FAC[W().player][N.id];
      D='<h3 style="margin:0">'+N.n+'</h3>'+(fac?'<div class="eh">Ülkendeki mevcut örnekler: '+fac+'</div>':'');
      D+='<h4>ÖN ŞARTLAR (sahip olman gereken fabrikalar)</h4>'+(q.pre.length?q.pre.map(p=>'<div class="'+(p.ok?'ok':'no')+'">'+(p.ok?'✔':'✗')+' '+NODES[p.j].n+(p.ok?'':' (önce kur)')+'</div>').join(''):'<div class="ok">Ön şart yok.</div>');
      if(isMine(sel))D+='<div class="'+(m.rs[sel]>0?'ok':'no')+'">'+(m.rs[sel]>0?'✔ Rezerv var: '+yr(m.rs[sel],N):'✗ Rezerv yok: önce MADEN sekmesinden arama yap')+'</div>';
      D+='<h4>İNŞAAT MALZEMELERİ (stokta olan / gereken)</h4>'+q.mat.map(x=>'<div class="kv"><span class="'+(x.ok?'ok':'no')+'">'+(x.ok?'✔':'✗')+' '+NODES[x.j].n.replace(' fabrikası','')+'</span><b>'+dqs(x.j,x.have)+' / '+dqs(x.j,x.need)+(x.ok?'':' · eksik '+dqs(x.j,x.short)+(x.bp?' ≈ '+mn(x.bp):''))+'</b></div>').join('');
      D+='<h4>ADET VE MALİYET</h4><div>Tesis sayısı: <input type="number" id="fk" min="1" max="20" value="'+K+'"></div>';
      D+='<div class="kv"><span>Yapım maliyeti</span><b>'+mn(q.cost)+'</b></div><div class="kv"><span>Süre</span><b>'+q.days+' gün</b></div>';
      D+='<div class="kv"><span>Eksik malzemenin pazar bedeli</span><b>'+(q.buyCost>0?(q.canBuy?mn(q.buyCost):'tedarikçi yok'):'—')+'</b></div>';
      D+='<div class="kv"><span>Kasa</span><b>'+mn(m.cash)+'</b></div>';
      D+='<div class="kv"><span>Tahmini yıllık kâr (ilk yıl, %40 verim)</span><b class="'+(e.profit<0?'no':'ok')+'">'+mn(e.profit)+'</b></div><div class="kv"><span>Tahmini yıllık kâr (olgun, %95 verim)</span><b class="'+(e2.profit<0?'no':'ok')+'">'+mn(e2.profit)+'</b></div>';
      if(q.first)D+='<div class="eh">İlk tesis: bilgi birikimi yok, %30 daha pahalı ve yavaş; verim %40 başlar.</div>';
      if(N.in.length)D+='<h4>GİRDİLERİ (tesis başına yıllık)</h4>'+N.in.map(([j,qq])=>'<div class="kv"><span>'+NODES[j].n.replace(' fabrikası','')+'</span><b>'+dqs(j,N.out*0.95*qq*365)+' · stok '+dqs(j,m.st[j])+(m.p[j]>0?' · kendi üretimin var':' · dışarıdan alınır')+'</b></div>').join('');
      if(pt)D+='<div style="margin-top:10px"><label><input type="checkbox" id="fpt"'+(partnerOn?' checked':'')+'> Teknoloji ortağı: <b>'+nm(pt.c)+'</b> (ilişki %'+pt.r+') — maliyet −%25, süre −%20, hazır deneyim; ortağa bağımlılık doğar</label></div>';
      q._ = 0;
      D+='<div class="eh" style="color:var(--rd)">'+q.msgs.join(' ')+'</div>';
    }
    const html='<h3>YENİ FABRİKA KUR</h3><div class="fgrid"><div class="flist">'+L+'</div><div class="fd">'+D+'</div></div>';
    const q2=sel>=0?quote(sel,K,partnerOn&&bestPartner(sel)?bestPartner(sel).c:null):null;
    const btns=[];
    if(q2){btns.push(['KUR',()=>{const r=build(sel,K,partnerOn&&bestPartner(sel)?bestPartner(sel).c:null,false);if(!r.ok){return false;}},'']);
      if(q2.okBuy)btns.push(['EKSİK MALZEMEYİ AL VE KUR',()=>{const r=build(sel,K,partnerOn&&bestPartner(sel)?bestPartner(sel).c:null,true);if(!r.ok)return false;},'']);}
    btns.push(['Kapat']);
    const mo=modal(html,btns);
    mo.querySelectorAll('.fr').forEach(r=>r.onclick=()=>{sel=+r.dataset.i;K=1;draw();});
    const fk=mo.querySelector('#fk');if(fk)fk.onchange=()=>{K=clamp(Math.round(+fk.value||1),1,20);draw();};
    const fp=mo.querySelector('#fpt');if(fp)fp.onchange=()=>{partnerOn=fp.checked;draw();};
    const wbs=mo.querySelectorAll('.wb button');
    if(q2){wbs[0].disabled=!q2.ok;wbs[0].style.opacity=q2.ok?1:.35;}
  };
  draw();
}
function inspModal(i){
  const m=ensure().me,N=NODES[i],pl=m.p[i];if(pl<=0)return note('Bu sektörde henüz tesisin yok.');
  const fac=FAC[W().player]&&FAC[W().player][N.id];
  const draw=()=>{
    const y=yieldOf(m.d[i]),e=econ(i,pl);
    let h='<h3>'+N.n.toUpperCase()+' — ÜRETİMİ DENETLE</h3>'+(fac?'<div class="eh">'+fac+'</div>':'');
    h+='<div class="fd"><div class="kv"><span>Tesis sayısı</span><b>'+pl+(m.q[i].length?' (+'+m.q[i].reduce((a,b)=>a+b.k,0)+' yolda)':'')+'</b></div><div class="kv"><span>Verim (deneyim)</span><b>%'+Math.round(y*100)+'</b></div><div class="kv"><span>Yıllık üretim (şu an)</span><b>'+yr(e.prod,N)+'</b></div><div class="kv"><span>Tam kapasite, tam verim</span><b>'+yr(pl*N.out*365,N)+'</b></div>';
    h+='<div class="kv"><span>Birim fiyat / birim maliyet</span><b>'+(N.val?'—':fmtN(e.pr/N.fq*N.psc)+' / '+fmtN(e.unitCost/N.fq*N.psc)+' $/'+N.base)+'</b></div><div class="kv"><span>Yıllık gelir (tahmini)</span><b>'+mn(e.rev)+'</b></div><div class="kv"><span>Yıllık gider (tahmini)</span><b>'+mn(e.cost)+'</b></div><div class="kv"><span>Yıllık kâr (tüm sektör)</span><b class="'+(e.profit<0?'no':'ok')+'">'+mn(e.profit)+'</b></div><div class="kv"><span>Devlet payı / devletin kârı</span><b>%'+Math.round(m.sh[i]*100)+' / '+mn(e.profit*m.sh[i])+'</b></div>';
    h+='<h4>ÜRETİM SEVİYESİ</h4><input type="range" id="ut" min="10" max="100" step="5" value="'+Math.round(m.ut[i]*100)+'"><div class="kv"><span>Kapasite kullanımı</span><b id="utv">%'+Math.round(m.ut[i]*100)+'</b></div><div class="eh">Üretimi azaltırsan gelir ve girdi gideri düşer; sabit giderler tam inmez.</div>';
    if(LINES[N.id]){h+='<h4>ORDU ENVANTERİNE AYRILAN PAY</h4><input type="range" id="ar" min="0" max="100" step="5" value="'+Math.round(m.armsh[i]*100)+'"><div class="kv"><span>Üretimin ordu payı</span><b id="arv">%'+Math.round(m.armsh[i]*100)+'</b></div>'+LINES[N.id].map(L=>'<div class="kv"><span>'+L[1]+' (yıllık, ordu payı)</span><b id="ln_'+L[0]+'">'+f1(e.prod*m.armsh[i]*L[3]*L[4],e.prod*m.armsh[i]*L[3]*L[4]<10?1:0)+' · stok '+fmtN(m.ln[L[0]]||0)+'</b></div>').join('')+'<div class="eh">Ordu payına ayrılan ürün satılmaz, gelir getirmez ama silah stoğunu artırır.</div>';}
    const kq=quote(i,1,null),inc=kq.cost;
    h+='<h4>KAPASİTE ARTIR</h4><div>Eklenecek tesis: <input type="number" id="ck" min="1" max="20" value="1"> <span id="cv"></span></div><div class="eh" id="ci"></div>';
    if(N.st)h+='<h4>İHRACAT DENETİMİ</h4><div>'+tog(m.ctl[i],'ctl|'+i,'KISITLI','SERBEST')+' <span class="eh">Kısıtlı: rakip ülkelere satış kesilir.</span></div>';
    h+='</div>';
    const mo=modal(h,[['Uygula',()=>{}],['Daha fazla tesis kur',()=>{setTimeout(()=>newfModal(i),0);return true;}],['Kapat']]);
    const ut=mo.querySelector('#ut');ut.oninput=()=>{m.ut[i]=+ut.value/100;mo.querySelector('#utv').textContent='%'+ut.value;};
    ut.onchange=()=>draw();
    const ar=mo.querySelector('#ar');if(ar)ar.oninput=()=>{m.armsh[i]=+ar.value/100;mo.querySelector('#arv').textContent='%'+ar.value;};if(ar)ar.onchange=()=>draw();
    const ck=mo.querySelector('#ck'),upd=()=>{const k=clamp(Math.round(+ck.value||1),1,20),q=quote(i,k,null),add=k*N.out*y*365*m.ut[i];mo.querySelector('#cv').textContent='→ +'+yr(add,N)+' / yıl';
      mo.querySelector('#ci').innerHTML='Maliyet <b>'+mn(q.cost)+'</b> · süre '+q.days+' gün · '+(q.ok?'<span class="ok">şartlar tamam</span>':'<span class="no">'+(q.msgs.join(' ')||'malzeme eksik: KUR ekranında gör')+'</span>');};
    ck.oninput=upd;upd();
  };draw();
}
function privModal(i){
  const m=ensure().me,N=NODES[i];if(m.p[i]<=0||m.sh[i]<=0.0001&&true){}
  let mode='sell',pct=50;
  const draw=()=>{
    let h='<h3>'+N.n.toUpperCase()+' — ÖZELLEŞTİR / KAMULAŞTIR</h3><div class="fd"><div class="kv"><span>Şu an devlet payı</span><b>%'+Math.round(m.sh[i]*100)+'</b></div><div class="kv"><span>Sektörün tahmini değeri (tamamı)</span><b>'+mn(valueOf(i))+'</b></div>';
    h+='<div style="margin:8px 0"><button class="eb '+(mode==='sell'?'on':'off')+'" data-m="sell">ÖZELLEŞTİR (sat)</button><button class="eb '+(mode==='buy'?'on':'off')+'" data-m="buy">KAMULAŞTIR (geri al)</button></div>';
    h+='<input type="range" id="pp" min="5" max="100" step="5" value="'+pct+'"><div class="kv"><span>'+(mode==='sell'?'Devlet payımın yüzde kaçı satılsın':'Özel kesimdeki payın yüzde kaçı alınsın')+'</span><b>%'+pct+'</b></div>';
    if(mode==='sell'){const q=privQuote(i,pct/100);h+='<div class="kv"><span>Kasaya girecek</span><b class="ok">'+mn(q.cash)+'</b></div><div class="kv"><span>Kalan devlet payı</span><b>%'+f1(q.after*100,1)+'</b></div><div class="kv"><span>Yıllık gelir/kâr kaybı (tahmini)</span><b>'+mn(q.lossYr)+'</b></div><div class="eh">Satış fiyatı değerin %92\'si. Sattığın payın kârı da zararı da artık özel sektöre aittir.</div>';}
    else{const q=natQuote(i,(1-m.sh[i])*pct/100);h+='<div class="kv"><span>Ödenecek bedel (değer +%25)</span><b>'+mn(q.cash)+'</b></div><div class="kv"><span>Yeni devlet payı</span><b>%'+f1(q.after*100,1)+'</b></div><div class="kv"><span>Kasa</span><b>'+mn(m.cash)+'</b></div>';}
    h+='</div>';
    const mo=modal(h,[[mode==='sell'?'Özelleştir':'Kamulaştır',()=>{const r=mode==='sell'?privatize(i,pct/100):nationalize(i,(1-m.sh[i])*pct/100);if(!r){return false;}}],['Vazgeç']],1);
    mo.querySelectorAll('[data-m]').forEach(b=>b.onclick=()=>{mode=b.dataset.m;draw();});
    const pp=mo.querySelector('#pp');pp.oninput=()=>{pct=+pp.value;};pp.onchange=()=>draw();
  };draw();
}
function stakeModal(code,i){
  const m=ensure().me,N=NODES[i];let pct=10;
  const draw=()=>{
    const q=stakeQuote(code,i,pct/100),e=ensure().c[code],kind=LINES[N.id]?'silah stoğuna eklenir':isRaw(i)?'senin hammadde stoğuna eklenir':'kâr payı olarak kasana girer, ayrıca teknoloji deneyimi kazanırsın';
    let h='<h3>'+nm(code).toUpperCase()+' — '+N.n.toUpperCase()+' ORTAKLIĞI</h3><div class="fd"><div class="kv"><span>Ülkedeki tesis sayısı</span><b>'+(e?e.p[i]:0)+'</b></div><div class="kv"><span>Şu anki payın</span><b>%'+Math.round((m.fs[code+'>'+N.id]||0)*100)+'</b></div><div class="kv"><span>Alabileceğin en fazla</span><b>%'+Math.round((q.room==null?0.49:q.room)*100)+'</b></div>';
    h+='<input type="range" id="sp" min="5" max="49" step="1" value="'+pct+'"><div class="kv"><span>Almak istediğin pay</span><b>%'+pct+'</b></div><div class="kv"><span>Ödenecek ücret</span><b>'+mn(q.cost)+'</b></div><div class="kv"><span>Yıllık getiri (üretiminden payın)</span><b>'+yr(q.perYear,N)+'</b></div><div class="eh">Bu getiri '+kind+'. İlişkiler bozulur, ambargo ya da savaş olursa getiri durur.</div><div class="eh" style="color:var(--rd)">'+q.msgs.join(' ')+'</div></div>';
    const mo=modal(h,[['Ortak ol',()=>{const r=buyStake(code,i,pct/100);if(!r.ok)return false;}],['Vazgeç']],1);
    const sp=mo.querySelector('#sp');sp.oninput=()=>{pct=+sp.value;};sp.onchange=()=>draw();
  };draw();
}
function tradeModal(i,mode){
  const m=ensure().me,N=NODES[i];let qI=Math.max(1e-6,N.out*3);   // iç birim
  const draw=()=>{
    let pr,sup=suppliers(i),ok=true,msg='';
    if(mode==='buy'){if(!sup.length){ok=false;msg='Satın alınabilecek tedarikçi yok: ilişkiler, ambargo ya da ihracat yasağı engelliyor.';}else pr=importPrice(i,sup.sort((a,b)=>b.w-a.w)[0].r);}
    else{pr=salePrice(i,qI)*(m.ctl[i]?0.85:1);if(m.st[i]<qI-1e-9){ok=false;msg='Stokta yeterli yok ('+dqs(i,m.st[i])+').';}}
    const tot=pr*qI;if(mode==='buy'&&ok&&m.cash<tot){ok=false;msg='Kasada yeterli para yok.';}
    const dv=Math.round(qI*N.fq*1e4)/1e4;
    const h='<h3>'+N.n.toUpperCase()+' — '+(mode==='buy'?'SATIN AL':'SAT')+'</h3><div class="fd"><div class="kv"><span>Stok</span><b>'+dqs(i,m.st[i])+'</b></div><div>Miktar ('+N.du+'): <input type="number" id="tq" min="0" step="any" value="'+dv+'"></div><div class="kv"><span>Birim fiyat</span><b>'+(pr&&!N.val?fmtN(pr/N.fq*N.psc)+' $/'+N.base:'—')+'</b></div><div class="kv"><span>Toplam</span><b>'+(pr?mn(tot):'—')+'</b></div><div class="eh" style="color:var(--rd)">'+msg+'</div></div>';
    const mo=modal(h,[[mode==='buy'?'Satın al':'Sat',()=>{if(!ok)return false;if(mode==='buy'){const got=importUnits(i,qI,true);m.st[i]+=got;}else{m.cash+=tot;m.rev[i]+=tot;m.st[i]-=qI;m.stf[i]=Math.min(m.stf[i],m.st[i]);}}],['Vazgeç']],1);
    const tq=mo.querySelector('#tq');tq.onchange=()=>{qI=Math.max(1e-9,(+tq.value||0)/N.fq);draw();};
  };draw();
}
function projModal(k,i){
  const m=ensure().me,A=m.ag;
  const T={irr:['Sulama yatırımı ('+COMN[COMS[i]]+')',15*A.k[i],120],land:['Yeni tarım arazisi ('+COMN[COMS[i]]+')',20*A.k[i],180],seed:['Tohum ıslahı ('+COMN[COMS[i]]+')',8*A.k[i],60],
    herdc:['Büyükbaş damızlık programı',A.c*0.05*1200,150],herds:['Küçükbaş damızlık programı',A.s*0.05*120,150],vac:['Aşı ve veterinerlik programı',(A.c+0.3*A.s)*8,90]}[k];
  modal('<h3>'+T[0].toUpperCase()+'</h3><p>Maliyet: <b>'+mn(T[1])+'</b> · süre: '+T[2]+' gün</p>',[['Başlat',()=>{if(m.cash<T[1])return false;m.cash-=T[1];m.proj.push({k,i,left:T[2],t:T[0]});}],['Vazgeç']],1);
}
function html(tab,sel){
  const w=W();if(!w)return '';ensure();
  try{
    if(tab==='tek')return techHtml(sel,w.player);
    if(tab==='maden')return mineHtml(sel,w.player);
    if(tab==='tarim')return cropHtml(sel,w.player);
    if(tab==='hay')return herdHtml(sel,w.player);
    return '';
  }catch(e){console.error(e);return '<p class="wnote">Ekonomi verisi gösterilemedi: '+e.message+'</p>';}
}
function bind(root){
  root.querySelectorAll('[data-e]').forEach(b=>b.onclick=()=>{
    const a=b.dataset.e.split('|'),E=ensure(),m=E.me;
    if(a[0]==='sell')m.sell[+a[1]]^=1;
    else if(a[0]==='imp')m.imp[+a[1]]^=1;
    else if(a[0]==='ctl')m.ctl[+a[1]]^=1;
    else if(a[0]==='asell')m.sellAg[+a[1]]^=1;
    else if(a[0]==='aimp')m.impAg[+a[1]]^=1;
    else if(a[0]==='sl'){const k=+a[1];m.sl[k]=clamp(m.sl[k]+0.05*+a[2],0.08,0.5);}
    else if(a[0]==='proj')return projModal(a[1],+a[2]);
    else if(a[0]==='newf')return newfModal(+a[1]);
    else if(a[0]==='insp')return inspModal(+a[1]);
    else if(a[0]==='priv')return privModal(+a[1]);
    else if(a[0]==='stk')return stakeModal(a[1],+a[2]);
    else if(a[0]==='unstk'){const code=a[1],i=+a[2],k=code+'>'+NODES[i].id,v=stakeVal(code,i)*(m.fs[k]||0)*0.85;
      return modal('<h3>PAYI SAT</h3><p>'+nm(code)+' · '+NODES[i].n+': payını yaklaşık <b>'+mn(v)+'</b> karşılığında geri satarsın.</p>',[['Sat',()=>{sellStake(code,i);}],['Vazgeç']],1);}
    else if(a[0]==='buy')return tradeModal(+a[1],'buy');
    else if(a[0]==='sellm')return tradeModal(+a[1],'sell');
    else if(a[0]==='expl'){const i=+a[1],c=exploreCost(i);
      return modal('<h3>MADEN ARAMA — '+NODES[i].n.toUpperCase()+'</h3><p>Maliyet: <b>'+mn(c)+'</b> · süre 240 gün. Başarı garanti değildir; bulunursa rezerv eklenir.</p>',[['Aramayı başlat',()=>{if(!explore(i))return false;}],['Vazgeç']],1);}
    else if(a[0]==='agent'){const code=a[1];
      return modal('<h3>AJAN GÖNDER — '+nm(code).toUpperCase()+'</h3><p>Ajan '+AG_DAYS+' gün sonra döner ve ülkenin maden rezervlerini getirir. Maliyet: <b>'+mn(AG_COST)+'</b>.<br>Yakalanma riski ≈ <b>%'+Math.round(agentRisk(code)*100)+'</b>. Yakalanırsa ilişkiniz −12 puan düşer ve haberlere çıkar.</p>',[['Ajanı gönder',()=>{if(!sendAgent(code))return false;}],['Vazgeç']],1);}
    I.render();
  });
}
G.eco={ensure,step,html,bind,NODES,state:()=>W()&&W().eco,quote,build,importUnits,suppliers,price,supplyOf,yieldOf,agStep,demand,produce,genAg,genTech,depShares,COMS,econ,privatize,nationalize,buyStake,stakeQuote,sendAgent,explore,LINES,isRaw,isMine};
const LNAME=(k)=>LINEN[k]||k;
window.GCecon={html,bind,step,ensure,armsHtml,LINEN,
  armsList:()=>{const m=ensure().me,o=[];for(const k in m.ln)if(m.ln[k]>=1)o.push({k,name:LINEN[k],n:Math.floor(m.ln[k])});for(const k in (m.xa||{}))if(m.xa[k]>=1)o.push({k:'x:'+k,name:k,n:Math.floor(m.xa[k])});return o;},
  armsAdd:(k,d)=>{const m=ensure().me;if(k.indexOf('x:')===0){m.xa=m.xa||{};const n=k.slice(2);m.xa[n]=Math.max(0,(m.xa[n]||0)+d);}else m.ln[k]=Math.max(0,(m.ln[k]||0)+d);},
  xa:()=>ensure().me.xa||{},
  goods:()=>{const m=ensure().me,o=[];NODES.forEach((N,i)=>{if(isRaw(i)&&m.st[i]*N.fq>=0.01)o.push({i,name:N.n,have:m.st[i]*N.fq,du:N.du,unit:N.val?0.001:price(i)/N.fq});});return o;},
  goodTake:(i,disp)=>{const m=ensure().me,N=NODES[i],q=disp/N.fq;if(m.st[i]<q)return false;m.st[i]-=q;return true;},cash:()=>{const E=ensure();return E?E.me.cash:0;},addCash:d=>{const E=ensure();if(E)E.me.cash+=d;}};
})();
