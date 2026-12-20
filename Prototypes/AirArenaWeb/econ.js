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
  if(N.op==null){if(!N.in.length)N.op=0.4*N.p;else{N.p=Math.max(N.p,inc/0.65);N.op=0.88*N.p-inc;}}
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
const yieldOf=age=>0.4+0.55*(1-Math.exp(-age/300));   // deneyim arttıkça verim artar (öğrenme eğrisi)
const MAT_AGE=2500;
// gdp (mlr $) eşiği ve bölen: elle girilmemiş ülkelerde tesis sayısı = sqrt(gdp)/bölen × (0.4..1.4)
const FILL={steel:[60,16],device:[150,25],battery:[500,40],cement:[20,14],plastic:[60,22],pharma:[150,30],garment:[30,18],foodproc:[10,14],yarn:[60,25],autoparts:[150,28],car:[300,40],tile:[60,25],glass:[80,28],whitegoods:[200,35],machinery:[150,30],cable:[100,30],fert:[50,25],defense:[300,45],aerospace:[500,60],shipyard:[100,35],solar:[400,50],wind:[400,50],refinery:[60,25],petchem:[150,35],commercial:[300,60],rail:[300,60]};
const DEPLIM={quartz:0.35,iron:0.15,lithium:0.06,coal:0.25,copper:0.08,bauxite:0.08,boron:0.02,chrome:0.03,oil:0.15,marble:0.3};
/* ülke için başlangıç tesisleri */
function genTech(c,ci){
  const p=new Array(NT).fill(0),d=new Array(NT).fill(0),dep={};
  NODES.forEach((N,i)=>{
    const cur=CUR[N.id]||{};let n=cur[c.code]||0;
    if(!n&&FILL[N.id]&&c.gdp>FILL[N.id][0]&&!(c.code in cur)&&hh(c.code+N.id+'f')>(N.id==='shipyard'?0.6:0.1))n=Math.round(Math.sqrt(c.gdp)/FILL[N.id][1]*(0.4+hh(c.code+N.id)));
    if(N.dep){const lim=DEPLIM[N.dep];dep[N.dep]=n>0||hh(c.code+'dep'+N.dep)<lim;if(!n&&dep[N.dep]&&hh(c.code+N.id+'n')<0.5&&c.gdp>20)n=1;}
    p[i]=n;d[i]=n>0?MAT_AGE:0;
  });
  return {p,d,dep};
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
  if(w.eco&&w.eco.ver===2&&w.eco.player===w.player)return w.eco;
  const E={ver:2,player:w.player,c:{},m:[],dem:[],sh:[],am:COMS.map(()=>1),ash:COMS.map(()=>0),dbn:{},ban:{},last:0,tv:{},hapd:0,news:0};
  C.forEach((c,i)=>{const t=genTech(c,i);E.c[c.code]={p:t.p,d:t.d,dep:t.dep,ag:genAg(c)};});
  // dünya talebi: başlangıç arzının biraz üstü
  NODES.forEach((N,i)=>{let S=0;for(const c of C){const e=E.c[c.code];S+=e.p[i]*N.out*yieldOf(e.d[i]);}E.dem.push(S*1.03||1);E.m.push(1);E.sh.push(0);});
  const pc=C[IDX[w.player]],e=E.c[w.player];
  E.me={cash:Math.max(400,pc.res*1000*0.12),p:e.p.slice(),d:e.d.slice(),dep:e.dep,q:NODES.map(()=>[]),st:NODES.map(()=>0),sell:NODES.map(N=>N.id!=='litho'&&N.id!=='lithium'?1:0),auto:NODES.map(()=>1),ctl:NODES.map(()=>0),
    cum:NODES.map(()=>0),own:NODES.map(()=>0),rev:NODES.map(()=>0),cost:NODES.map(()=>0),prof:[],ag:JSON.parse(JSON.stringify(e.ag)),sl:SLAUGH.slice(),sellAg:COMS.map(()=>1),impAg:COMS.map(()=>1),
    w:[1,1,1,1,1],wl:0,dis:0,vac:0.3,proj:[],fi:COMS.map(()=>1),food:1,ctr:{},done:{},m0:null,adays:0,access:1,paid:0,sup:{}};
  E.me.ag0={c:E.me.ag.c,s:E.me.ag.s};{const pr0=produce(E.me.ag,E.me.sl),dm0=demand(pc,E.me.ag);if(['wheat','corn','rice','fruit','meat','milk'].every(k=>pr0[k]>=dm0[k]))E.me.adays=30;}
  w.eco=E;for(const s of missionState())if(s.st.every(Boolean))E.me.done[s.M.id]=-1;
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
const LEG=0.08;   // başlangıçtaki (özel sektör) tesislerden devletin bütçeye alabildiği pay
function stake(i){const m=W().eco.me,p=m.p[i];return p<=0?1:(m.own[i]+LEG*Math.max(0,p-m.own[i]))/p;}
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
/* ---------- İNŞAAT ---------- */
function quote(i,partner){
  const E=W().eco,m=E.me,N=NODES[i],first=m.p[i]===0&&!m.q[i].length&&m.d[i]===0;
  let cost=N.bc*(first?1.6:1)*(1+0.04*Math.min(10,m.p[i])),days=Math.round(N.bd*(first?1.3:1));
  if(partner){cost*=0.75;days=Math.round(days*0.8);}
  const o={cost,days,first,msgs:[]};
  if(N.dep&&!m.dep[N.dep])o.msgs.push('Bu hammaddenin yatağı ülkede yok: ithal etmek zorundasın.');
  if(m.cash<cost)o.msgs.push('Kasada yeterli para yok ('+mn(cost)+' gerekir).');
  if(N.req)for(const k in N.req){const j=NI[k];if(m.st[j]<N.req[k])o.msgs.push(N.req[k]+' adet '+NODES[j].n.toLowerCase()+' gerekir (stok: '+f1(m.st[j],1)+').');}
  o.ok=!o.msgs.length;return o;
}
function bestPartner(i){
  const E=W().eco,me=W().player;let best=null;
  for(const c of C){if(c.code===me)continue;const e=E.c[c.code];if(e.p[i]<=0||embCut(me,c.code)||bannedBy(c.code,me,i)||I.side2war(me,c.code))continue;const r=I.rel(me,c.code);if(r<60)continue;const sc=e.p[i]*r;if(!best||sc>best.sc)best={c:c.code,sc,r};}
  return best;
}
function build(i,partner){
  const E=W().eco,m=E.me,q=quote(i,partner);if(!q.ok)return q;
  m.cash-=q.cost;m.cost[i]+=q.cost;const N=NODES[i];
  if(N.req)for(const k in N.req)m.st[NI[k]]-=N.req[k];
  m.q[i].push({left:q.days,tr:partner||''});
  I.news(nm(W().player)+', '+N.n.toLowerCase()+' yatırımına başladı'+(partner?' ('+nm(partner)+' ile teknoloji ortaklığı)':'')+'.',q.first?6:3,[W().player].concat(partner?[partner]:[]),'eco');
  if(partner){I.dRel(W().player,partner,2);}
  return q;
}
/* ---------- GÖREVLER ---------- */
const MISSIONS=[
 {id:'chip',n:'Mikroçip Yolu',d:'Kendi mikroçip üretimine geç: silisyumdan wafere, waferden çipe.',reward:[800,0.15],steps:[
  ['Silisyum hammaddesi: kuvars madeni kur ya da ithal et',m=>m.p[NI.quartz]>0||m.cum[NI.quartz]>0||(m.sup.quartz&&1)],
  ['Silisyum arıtma tesisi kur',m=>m.p[NI.si]>0],['Wafer fabrikası kur',m=>m.p[NI.wafer]>0],
  ['Litografi makinesi edin (stokta en az 2 ya da mikroçip fabrikası)',m=>m.st[NI.litho]>=2||m.p[NI.chip]>0||m.q[NI.chip].length>0],
  ['Mikroçip fabrikasını kur',m=>m.p[NI.chip]>0],['Çip verimini %75 üzerine çıkar',m=>m.p[NI.chip]>0&&yieldOf(m.d[NI.chip])>=0.75]]},
 {id:'bat',n:'Batarya Bağımsızlığı',d:'Elektrikli ürünler için hücre üretimini yerlileştir.',reward:[300,0.1],steps:[
  ['Lityum tedarik et (maden ya da ithalat)',m=>m.p[NI.lithium]>0||(m.sup.lithium&&1)],['Çelik üretimi sağla',m=>m.p[NI.steel]>0],['Batarya hücre fabrikası kur',m=>m.p[NI.battery]>0]]},
 {id:'steel',n:'Çelik Gücü',d:'Demir cevherinden çeliğe yerli zincir.',reward:[200,0.05],steps:[['Demir cevheri madeni kur ya da ithal et',m=>m.p[NI.iron]>0||(m.sup.iron&&1)],['Çelik üretimini 20 tesise çıkar',m=>m.p[NI.steel]>=20]]},
 {id:'dev',n:'Elektronik İhracatçısı',d:'Çip + batarya + çelik ile cihaz üret ve sat.',reward:[500,0.1],steps:[['Devlet eliyle yeni bir elektronik cihaz montaj tesisi kur',m=>m.own[NI.device]>0],['Toplam 2.000 parti cihaz üret',m=>m.cum[NI.device]>=2000]]},
 {id:'food',n:'Gıdada Kendine Yeterlilik',d:'Buğday, pirinç, mısır, et ve sütte iç talebi karşıla.',reward:[250,0.2],steps:[['Gıda güvenliği endeksi %100 üstü (30 gün üst üste)',m=>m.adays>=30]]},
 {id:'herd',n:'Hayvancılık Atılımı',d:'Sürüyü büyüt, hastalık riskini düşür.',reward:[200,0.1],steps:[['Büyükbaş sürüsünü %30 artır',m=>m.ag.c>=m.ag0.c*1.3],['Aşı/veterinerlik programını tamamla (%100)',m=>m.vac>=0.99]]},
 {id:'oto',n:'Yerli Otomobil',d:'Yan sanayiden otomobile uzanan yerli üretim hattı.',reward:[600,0.1],steps:[['Devlet eliyle otomobil fabrikası kur',m=>m.own[NI.car]>0],['Otomobil verimini %80 üzerine çıkar',m=>m.own[NI.car]>0&&yieldOf(m.d[NI.car])>=0.8]]},
 {id:'sav',n:'Savunma ve Havacılık Atılımı',d:'Kendi silah sistemi ve uçak yan sanayi üretimine geç.',reward:[700,0.1],steps:[['Devlet eliyle savunma sanayi tesisi kur',m=>m.own[NI.defense]>0],['Devlet eliyle havacılık fabrikası kur',m=>m.own[NI.aerospace]>0]]},
 {id:'enj',n:'Enerji Bağımsızlığı',d:'Ham petrolden rafineriye ve petrokimyaya yerli zincir.',reward:[500,0.1],steps:[['Ham petrol: saha işlet ya da ithal et',m=>m.p[NI.oil]>0||(m.sup.oil&&1)],['Devlet eliyle rafineri kur',m=>m.own[NI.refinery]>0],['Devlet eliyle petrokimya tesisi kur',m=>m.own[NI.petchem]>0]]},
 {id:'grn',n:'Yeşil Dönüşüm',d:'Yenilenebilir enerji ekipmanı üret.',reward:[400,0.1],steps:[['Devlet eliyle güneş paneli fabrikası kur',m=>m.own[NI.solar]>0],['Devlet eliyle rüzgâr türbini fabrikası kur',m=>m.own[NI.wind]>0]]},
 {id:'div',n:'Tedarik Çeşitlendirme',d:'Hiçbir stratejik girdide tek ülkeye %70\'ten fazla bağımlı olma.',reward:[300,0.1],steps:[['Çip, wafer ve litografi dışalımını tek ülkeye %70 altında tut',m=>{for(const id of ['chip','wafer','litho','si']){const d=depShares(NI[id]);if(d.length&&d[0][1]>0.7&&m.p[NI[id]]===0)return false;}return true;}]]}
];
function depShares(i){const m=W().eco.me,s=m.sup[i]||{},t=Object.values(s).reduce((a,b)=>a+b,0);if(!t)return [];return Object.entries(s).map(([c,v])=>[c,v/t]).sort((a,b)=>b[1]-a[1]);}
function missionState(){const m=W().eco.me;return MISSIONS.map(M=>({M,st:M.steps.map(s=>!!s[1](m)),done:!!m.done[M.id]}));}
/* ---------- GÜNLÜK ADIM ---------- */
function step(){
  const E=ensure();if(!E)return;const w=W(),m=E.me,me=w.player,pc=C[IDX[me]];
  // bütçe
  const bud=pc.gdp*1000*0.01/365;m.cash+=bud;
  m.access=accessFor(me);
  const net0=m.cash;
  // dünya fiyatı
  for(let i=0;i<NT;i++){
    E.dem[i]*=1+0.04/365;if(rnd()<0.003)E.sh[i]=(rnd()<0.5?-1:1)*(0.15+rnd()*0.2);E.sh[i]*=0.985;
    const S=supplyOf(i)||0.001,tg=clamp(Math.pow(E.dem[i]*(1+E.sh[i])/S,0.7),0.45,2.2);
    E.m[i]+=0.06*(tg-E.m[i])+(rnd()-0.5)*0.03;E.m[i]=clamp(E.m[i],0.4,2.5);
    if(Math.abs(E.sh[i])>0.3&&!E._n){E._n=1;I.news('Küresel pazarda '+NODES[i].n.toLowerCase().replace(' fabrikası','').replace(' madeni','')+' fiyatları '+(E.sh[i]<0?'çöktü: aşırı arz':'fırladı: talep patlaması')+'.',4,[],'eco');}
    if(Math.abs(E.sh[i])<0.1)E._n=0;
  }
  // kendi üretim zinciri
  for(let i=0;i<NT;i++){
    const N=NODES[i];m.rev[i]*=0.97;m.cost[i]*=0.97;
    // yapım kuyruğu
    for(const b of m.q[i])b.left--;
    while(m.q[i].length&&m.q[i][0].left<=0){const b=m.q[i].shift();if(m.p[i]===0&&b.tr)m.d[i]=Math.max(m.d[i],150);m.p[i]++;m.own[i]++;I.news(nm(me)+': '+N.n+' hizmete girdi.',m.p[i]===1?6:3,[me],'eco');}
    const pl=m.p[i];if(pl<=0)continue;
    const y=yieldOf(m.d[i]);let units=pl*N.out*y;
    for(const [j,qy] of N.in){
      const need=units*qy;
      if(m.st[j]<need&&m.auto[i]){const got=importUnits(j,need-m.st[j],false,stake(i));m.st[j]+=got;}
      units=Math.min(units,m.st[j]/qy);
    }
    for(const [j,qy] of N.in)m.st[j]-=units*qy;
    m.st[i]+=units;m.cum[i]+=units;m.d[i]+=1;
    const fix=pl*N.out*N.op*stake(i);m.cash-=fix;m.cost[i]+=fix;
  }
  for(let i=0;i<NT;i++){
    if(m.sell[i]&&m.st[i]>1e-6){
      let ban=m.ctl[i]?0.85:1;const u=m.st[i],pr=salePrice(i,u)*ban,v=u*pr*stake(i);m.cash+=v;m.rev[i]+=v;m.st[i]=0;
      // ihracatla ticaret bağları güçlenir
    }
  }
  // ihracat kısıtı: kısıtlanan ülkelerle gerilim
  if(w.day%30===0){
    for(let i=0;i<NT;i++)if(m.ctl[i]&&m.p[i]>0){
      const L=C.filter(c=>c.code!==me&&I.rel(me,c.code)<45).sort((a,b)=>b.gdp-a.gdp).slice(0,6);
      for(const c of L)I.dRel(me,c.code,-3);
      if(L.length)I.news(nm(me)+', '+NODES[i].n.toLowerCase().replace(' fabrikası','')+' ihracatını kısıtladı; '+L.slice(0,3).map(c=>c.name).join(', ')+' tepki gösterdi.',6,[me].concat(L.slice(0,3).map(c=>c.code)),'eco');
    }
    // ticaret ortaklarıyla ilişki: karşılıklı bağımlılık gerilimi azaltır
    for(const c in E.tv){if(E.tv[c]>200)I.dRel(me,c,Math.min(3,Math.floor(E.tv[c]/1500)+1));}E.tv={};
  }
  agStep(E,m,pc);
  // borç faizi ve kamuoyu
  if(m.cash<0){m.cash*=1+0.0004;if(w.day%30===0){hapAdd(-0.08);}}
  if(m.cash<-5000&&!m.warned){m.warned=1;I.news(nm(me)+' bütçe açığı büyüyor: uluslararası kurumlar uyarıda bulundu.',6,[me],'eco');}
  if(m.cash>=0)m.warned=0;
  m.prof.push(m.cash-net0);if(m.prof.length>30)m.prof.shift();
  aiStep(E,w);
  // görev ödülleri
  for(const s of missionState())if(m.done[s.M.id]==null&&s.st.every(Boolean)){const M=s.M;m.done[M.id]=w.day;m.cash+=M.reward[0];hapAdd(M.reward[1]);I.news(nm(me)+' "'+M.n+'" hedefini tamamladı.',7,[me],'eco');I.toast&&I.toast('GÖREV TAMAM: '+M.n);}
}
function agStep(E,m,pc){
  const A=m.ag,dm=demand(pc,A),sl=m.sl,w=W();
  // hava / hastalık
  if(m.wl>0){m.wl--;if(m.wl===0)m.w=[1,1,1,1,1];}
  else if(rnd()<0.0006*(0.5+hh(pc.code+'dr'))){m.wl=120;const k=Math.floor(rnd()*5);m.w=[0.85,0.85,0.85,0.85,0.85];m.w[k]=0.6;I.news(nm(pc.code)+'\'de kuraklık: tarım üretimi düşüyor.',6,[pc.code],'eco');}
  if(m.dis>0)m.dis--;else if(rnd()<0.0005*(1-0.8*m.vac)){m.dis=60;A.c*=0.94;A.s*=0.94;I.news(nm(pc.code)+'\'de hayvan hastalığı salgını: sürülerde kayıp.',6,[pc.code],'eco');}
  // dünya tarım fiyatları
  for(let k=0;k<COMS.length;k++){E.ash[k]*=0.99;if(rnd()<0.002)E.ash[k]=(rnd()<0.5?-1:1)*(0.15+rnd()*0.25);E.am[k]+=0.05*((1+E.ash[k])-E.am[k])+(rnd()-0.5)*0.02;E.am[k]=clamp(E.am[k],0.5,2.2);}
  // proje kuyruğu
  for(const p of m.proj)p.left--;
  while(m.proj.length&&m.proj.some(p=>p.left<=0)){const idx=m.proj.findIndex(p=>p.left<=0),p=m.proj.splice(idx,1)[0];
    if(p.k==='irr')A.ym[p.i]=Math.min(1.6,A.ym[p.i]+0.08);else if(p.k==='seed')A.ym[p.i]=Math.min(1.6,A.ym[p.i]+0.05);else if(p.k==='land')A.k[p.i]*=1.10;
    else if(p.k==='herdc')A.c*=1.05;else if(p.k==='herds')A.s*=1.05;else if(p.k==='vac')m.vac=Math.min(1,m.vac+0.34);
    I.news(nm(pc.code)+': '+p.t+' tamamlandı.',3,[pc.code],'eco');}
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
  if(w.day%30===0){if(m.food<0.85){hapAdd(-0.12);I.news(nm(pc.code)+'\'de gıda kıtlığı: halk sokakta, hükümete baskı artıyor.',6,[pc.code],'eco');}else if(m.food>=1&&E.hapd<0)hapAdd(0.03);}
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
  // ihracat kısıtları (teknoloji gerilimi)
  for(const id of STRAT){const i=NI[id];
    for(const c of C){if(c.code===me||E.c[c.code].p[i]<2||c.gdp<200)continue;
      for(let t=0;t<3;t++){const b=C[Math.floor(rnd()*N)];if(b.code===c.code||b.gdp<80)continue;const k=c.code+'>'+b.code+'>'+id;
        if(!E.ban[k]&&I.rel(c.code,b.code)<=22&&rnd()<0.12){E.ban[k]=w.day;I.dRel(c.code,b.code,-4);I.news(nm(c.code)+', '+nm(b.code)+'\'e '+NODES[i].n.toLowerCase().replace(' fabrikası','').replace(' imalatı','')+' ihracatını yasakladı.',b.code===me?9:6,[c.code,b.code],'eco');}
        else if(E.ban[k]&&I.rel(c.code,b.code)>=40&&rnd()<0.25){delete E.ban[k];I.news(nm(c.code)+', '+nm(b.code)+'\'e yönelik teknoloji ihracat yasağını kaldırdı.',4,[c.code,b.code],'eco');}}}}
}
/* ---------- ARAYÜZ ---------- */
let SHOWINFO=null;
const css=document.createElement('style');css.textContent=`
.et{width:100%;border-collapse:collapse;font-size:14px}.et th{font:600 11px 'Rajdhani',sans-serif;letter-spacing:.12em;color:var(--am);text-align:right;padding:4px 6px;border-bottom:1px solid var(--ln2)}
.et th:first-child,.et td:first-child{text-align:left}.et td{padding:5px 6px;text-align:right;border-bottom:1px solid rgba(255,255,255,.06);font-family:'Share Tech Mono',monospace;font-size:13px}
.et td:first-child{font-family:'Rajdhani',sans-serif;font-weight:600;font-size:14px}.et .neg{color:var(--rd)}.et .pos{color:var(--gr)}
.eb{font:600 12px 'Rajdhani',sans-serif;letter-spacing:.08em;padding:4px 8px;margin:1px;background:rgba(63,224,240,.06);color:var(--tx);border:1px solid var(--ln2);cursor:pointer}
.eb:hover{background:rgba(63,224,240,.25)}.eb.on{background:var(--cy);color:#001}.eb.off{opacity:.45}
.mc2{border:1px solid var(--ln);padding:10px 14px;margin:8px 0;background:rgba(0,0,0,.2)}.mc2.ok{border-color:var(--gr)}
.mc2 h4{margin:0 0 4px;letter-spacing:.1em;color:var(--am)}.mc2 .s{font-size:14px;margin:2px 0}.mc2 .s.d{color:var(--gr)}.mc2 .s.n{color:var(--tx);opacity:.75}
.et{min-width:760px}#wmain{overflow-x:auto}.eh{font-size:13px;opacity:.8;margin:6px 0}`;
document.head.appendChild(css);
const pc=(x,d)=>f1(x*100,d==null?0:d)+'%';
function techHtml(sel,me){
  const E=ensure(),isMe=sel===me,m=E.me,src=isMe?m:E.c[sel];
  const c=C[IDX[sel]];let h='';
  if(isMe){
    const net=m.prof.length?m.prof.reduce((a,b)=>a+b,0)/m.prof.length:0;
    h+='<div class="wgrid"><div class="wk"><small>KASA</small><b class="'+(m.cash<0?'neg':'')+'">'+mn(m.cash)+'</b></div><div class="wk"><small>GÜNLÜK NET (30 gün ort.)</small><b class="'+(net<0?'neg':'pos')+'">'+mn(net)+'</b></div><div class="wk"><small>GÜNLÜK YATIRIM BÜTÇESİ</small><b>'+mn(c.gdp*1000*0.01/365)+'</b></div><div class="wk"><small>PAZAR ERİŞİMİ</small><b>%'+Math.round(m.access*100)+'</b>'+I.bar(m.access,1,m.access<0.6?'var(--rd)':'var(--gr)')+'</div></div>';
    h+='<p class="eh">Seviye yok: herkes aynı kurallarla oynar. Verim, tesisin çalıştığı gün sayısıyla (deneyim) artar. Fiyatlar dünya arz-talebine göre oynar; sattığın her şey maliyetini çıkarmayabilir. Başlangıç verileri yaklaşık model tahminidir.</p>';
  }else h+='<p class="eh">'+c.name+' için tahmini sanayi altyapısı (herkese açık genel bilgilere dayalı model). Tesis sayısı kabaca göreceli büyüklüğü gösterir.</p>';
  h+='<table class="et"><tr><th>SEKTÖR</th><th>TESİS</th><th>VERİM</th><th>DÜNYA PAYI</th>'+(isMe?'<th>STOK</th><th>FİYAT</th><th>KÂR/GÜN</th><th>SAT</th><th>İTHAL</th><th>İŞLEM</th>':'<th>NET DURUM</th>')+'</tr>';
  let lastCat='';
  NODES.forEach((N,i)=>{
    if(N.cat!==lastCat){lastCat=N.cat;h+='<tr><td colspan="'+(isMe?11:5)+'" style="color:var(--am);letter-spacing:.14em;font-size:12px;padding-top:12px">'+CATS[N.cat]+'</td></tr>';}
    const pl=src.p[i],y=pl>0||isMe?yieldOf(src.d[i]):0,Sw=supplyOf(i)||1,my=pl*N.out*yieldOf(src.d[i]);
    let row='<tr><td>'+N.n+((FAC[sel]&&FAC[sel][N.id])?'<br><small style="font-weight:400;opacity:.65;font-size:11px">'+FAC[sel][N.id]+'</small>':'')+'</td><td>'+pl+(isMe&&m.q[i].length?' <span style="color:var(--am)">(+'+m.q[i].length+')</span>':'')+'</td><td>'+(pl>0?pc(y):'—')+'</td><td>'+(pl>0?pc(my/Sw,1):'—')+'</td>';
    if(isMe){
      const pr=price(i),inc=N.in.reduce((a,[j,q])=>a+q*importPrice(j,60),0),unit=pr*(1-0.1)-inc,prof=pl>0?(pl*N.out*y*unit-pl*N.out*N.op)*stake(i):0;
      row+='<td>'+f1(m.st[i],1)+'</td><td>'+f1(pr,pr<1?3:1)+' <small style="opacity:.6">('+(E.m[i]>=1?'+':'')+Math.round((E.m[i]-1)*100)+'%)</small></td><td class="'+(prof<0?'neg':pl>0?'pos':'')+'">'+(pl>0?f1(prof,1):'—')+'</td>';
      row+='<td><button class="eb '+(m.sell[i]?'on':'off')+'" data-e="sell|'+i+'">'+(m.sell[i]?'AÇIK':'KAPALI')+'</button></td><td>'+(N.in.length?'<button class="eb '+(m.auto[i]?'on':'off')+'" data-e="auto|'+i+'">'+(m.auto[i]?'AÇIK':'KAPALI')+'</button>':'—')+'</td>';
      row+='<td>'+(N.dep&&!m.dep[N.dep]?'<small style="opacity:.6">yatak yok</small> ':'')+'<button class="eb" data-e="build|'+i+'">KUR</button><button class="eb" data-e="partner|'+i+'">ORTAKLA</button><button class="eb" data-e="buy|'+i+'">AL</button>'+(N.st?'<button class="eb '+(m.ctl[i]?'on':'off')+'" data-e="ctl|'+i+'" title="Rakip ülkelere ihracatı kes">KISIT</button>':'')+'</td>';
    }else{
      const sh=c.gdp/C.reduce((a,x)=>a+x.gdp,0),dm=E.dem[i]*sh*(0.6+0.8*hh(sel+N.id)),net=my-dm;
      row+='<td class="'+(net<0?'neg':'pos')+'">'+(my===0&&net>=0?'—':(net<0?'ithalatçı':'ihracatçı'))+'</td>';
    }
    h+=row+'</tr>';
  });
  h+='</table>';
  if(isMe){
    h+='<h4 style="margin:14px 0 4px;color:var(--am);letter-spacing:.1em">TEDARİK BAĞIMLILIĞI (son dönem ithalat payları)</h4><div class="eh">';
    let any=false;NODES.forEach((N,i)=>{const d=depShares(i);if(d.length){any=true;h+='<div><b>'+N.n+':</b> '+d.slice(0,4).map(([c,s])=>nm(c)+' %'+Math.round(s*100)).join(' · ')+'</div>';}});
    if(!any)h+='Henüz dışarıdan girdi almıyorsun.';
    const bans=Object.keys(E.ban).filter(k=>k.split('>')[1]===me);
    if(bans.length)h+='<div style="color:var(--rd);margin-top:6px"><b>Sana uygulanan ihracat yasakları:</b> '+bans.map(k=>{const [a,b,n]=k.split('>');return nm(a)+' → '+NODES[NI[n]].n.toLowerCase().replace(' fabrikası','');}).join(', ')+'</div>';
    h+='</div><div class="eh">KUR: tesis inşa et (ilk tesis daha pahalı ve yavaş, bilgi birikimi yok). ORTAKLA: ilişkisi iyi (%60+) bir ülkeyle teknoloji ortaklığı, daha ucuz/hızlı ve hazır deneyimle ama o ülkeye bağımlılık doğurur. AL: yurtdışından doğrudan satın al (ör. litografi makinesi). KISIT: o üründe rakip ülkelere (ilişki %45 altı) ihracatı kes: gelir ve ilişki bedeli vardır.</div>';
  }
  return h;
}
function agHtml(sel,me){
  const E=ensure(),isMe=sel===me,c=C[IDX[sel]],m=E.me,A=isMe?m.ag:E.c[sel].ag,sl=isMe?m.sl:SLAUGH,dm=demand(c,A),pr=produce(A,sl);
  let h='';
  if(isMe){h+='<div class="wgrid"><div class="wk"><small>GIDA GÜVENLİĞİ ENDEKSİ</small><b class="'+(m.food<0.85?'neg':'')+'">%'+Math.round(m.food*100)+'</b>'+I.bar(m.food,1,m.food<0.85?'var(--rd)':'var(--gr)')+'</div><div class="wk"><small>BÜYÜKBAŞ</small><b>'+f1(A.c,2)+' mn baş</b></div><div class="wk"><small>KÜÇÜKBAŞ</small><b>'+f1(A.s,2)+' mn baş</b></div><div class="wk"><small>VETERİNERLİK KORUMASI</small><b>%'+Math.round(m.vac*100)+'</b></div></div>';
    if(m.wl>0)h+='<p class="eh" style="color:var(--rd)">Kuraklık sürüyor ('+m.wl+' gün): verim düşük.</p>';
    if(m.dis>0)h+='<p class="eh" style="color:var(--rd)">Hayvan hastalığı salgını sürüyor.</p>';
  }else h+='<div class="wgrid"><div class="wk"><small>BÜYÜKBAŞ</small><b>'+f1(A.c,2)+' mn baş</b></div><div class="wk"><small>KÜÇÜKBAŞ</small><b>'+f1(A.s,2)+' mn baş</b></div></div><p class="eh">Tahmini tarım profili (genel bilgilere dayalı model).</p>';
  h+='<table class="et"><tr><th>ÜRÜN</th><th>ÜRETİM (mn t/yıl)</th><th>İÇ TALEP</th><th>NET</th>'+(isMe?'<th>FİYAT $/t</th><th>İHRACAT</th><th>İTHALAT</th><th>YATIRIM</th>':'')+'</tr>';
  COMS.forEach((id,k)=>{
    const p=pr[id]*(isMe&&k<5?m.w[k]:1),d=dm[id],net=p-d;
    h+='<tr><td>'+COMN[id]+'</td><td>'+f1(p,2)+'</td><td>'+f1(d,2)+'</td><td class="'+(net<0?'neg':'pos')+'">'+(net>=0?'+':'')+f1(net,2)+'</td>';
    if(isMe)h+='<td>'+fmtN(COMP[id]*E.am[k])+' <small style="opacity:.6">('+(E.am[k]>=1?'+':'')+Math.round((E.am[k]-1)*100)+'%)</small></td><td><button class="eb '+(m.sellAg[k]?'on':'off')+'" data-e="asell|'+k+'">'+(m.sellAg[k]?'AÇIK':'KAPALI')+'</button></td><td><button class="eb '+(m.impAg[k]?'on':'off')+'" data-e="aimp|'+k+'">'+(m.impAg[k]?'AÇIK':'KAPALI')+'</button></td><td>'+(k<5?'<button class="eb" data-e="proj|irr|'+k+'">SULAMA</button><button class="eb" data-e="proj|land|'+k+'">ARAZİ</button><button class="eb" data-e="proj|seed|'+k+'">TOHUM</button>':'')+'</td>';
    h+='</tr>';
  });
  h+='</table>';
  if(isMe){
    h+='<div style="margin-top:12px"><b>Hayvancılık:</b> kesim oranı büyükbaş %'+Math.round(sl[0]*100)+' / küçükbaş %'+Math.round(sl[1]*100)+' <button class="eb" data-e="sl|0|-1">BÜYÜK −</button><button class="eb" data-e="sl|0|1">BÜYÜK +</button><button class="eb" data-e="sl|1|-1">KÜÇÜK −</button><button class="eb" data-e="sl|1|1">KÜÇÜK +</button> <button class="eb" data-e="proj|herdc|0">DAMIZLIK (büyükbaş)</button><button class="eb" data-e="proj|herds|0">DAMIZLIK (küçükbaş)</button><button class="eb" data-e="proj|vac|0">AŞI PROGRAMI</button></div>';
    h+='<div class="eh">Yüksek kesim oranı şimdi daha çok et verir ama sürüyü küçültür (doğum ~%30/%45, doğal kayıp ~%5/%8). Sürü yemi mısır talebini artırır; yem yetersizse kayıplar artar. İhracat/ithalat anahtarları kapalıysa fazla satılmaz, açık ise açıklar dışarıdan alınır. Kıtlık halk memnuniyetini düşürür. Tüm ihracat gelirleri dünya fiyatına ve pazar erişimine bağlıdır.</div>';
    if(m.proj.length)h+='<div class="eh"><b>Devam eden projeler:</b> '+m.proj.map(p=>p.t+' ('+p.left+' gün)').join(' · ')+'</div>';
  }
  return h;
}
function missionHtml(sel,me){
  if(sel!==me)return '<p class="wnote">Görevler yalnızca kendi ülken için gösterilir. Kendi ülkeni seç.</p>';
  const E=ensure(),m=E.me;let h='<p class="eh">Görevler sana yol gösterir; zorunlu değil. Adımları kendi kararınla (kur, ithal et, ortaklık yap) tamamlarsın. Tamamlanan görev ödül verir, ama ödülden fazlasına mal olabilir.</p>';
  for(const s of missionState()){
    h+='<div class="mc2 '+(s.done?'ok':'')+'"><h4>'+s.M.n+(s.done?(m.done[s.M.id]===-1?' · BAŞLANGIÇTA ZATEN TAMAM':' · TAMAMLANDI'):'')+'</h4><div class="eh">'+s.M.d+' Ödül: '+mn(s.M.reward[0])+', halk memnuniyeti +'+s.M.reward[1]+'</div>'+s.M.steps.map((st,k)=>'<div class="s '+(s.st[k]?'d':'n')+'">'+(s.st[k]?'✔ ':'○ ')+st[0]+'</div>').join('')+'</div>';
  }
  return h;
}
function html(tab,sel){
  const w=W();if(!w)return '';const E=ensure();
  try{
    if(tab==='tek')return techHtml(sel,w.player);
    if(tab==='tarim')return agHtml(sel,w.player);
    return missionHtml(sel,w.player);
  }catch(e){console.error(e);return '<p class="wnote">Ekonomi verisi gösterilemedi: '+e.message+'</p>';}
}
function ask(title,body,btns){I.alertBox(title,body,btns);}
function bind(root){
  root.querySelectorAll('[data-e]').forEach(b=>b.onclick=()=>{
    const a=b.dataset.e.split('|'),E=ensure(),m=E.me;
    if(a[0]==='sell')m.sell[+a[1]]^=1;
    else if(a[0]==='auto')m.auto[+a[1]]^=1;
    else if(a[0]==='ctl')m.ctl[+a[1]]^=1;
    else if(a[0]==='asell')m.sellAg[+a[1]]^=1;
    else if(a[0]==='aimp')m.impAg[+a[1]]^=1;
    else if(a[0]==='sl'){const k=+a[1];m.sl[k]=clamp(m.sl[k]+0.05*+a[2],0.08,0.5);}
    else if(a[0]==='build'){const i=+a[1],q=quote(i,null);
      if(!q.ok)return ask(NODES[i].n,q.msgs.join('<br>')+'<br>Maliyet: '+mn(q.cost)+' · '+q.days+' gün',[['Tamam',()=>{}]]);
      return ask(NODES[i].n+' kur','Maliyet: <b>'+mn(q.cost)+'</b> · süre: '+q.days+' gün'+(q.first?'<br>İlk tesis: bilgi birikimi yok, daha pahalı ve yavaş; verim düşük başlar (%40).':'')+(NODES[i].req?'<br>Gerekli: '+Object.entries(NODES[i].req).map(([k,v])=>v+' '+NODES[NI[k]].n.toLowerCase()).join(', ')+' (stoktan düşer)':''),[['Kur',()=>{build(i,null);I.render();}],['Vazgeç',()=>{}]]);}
    else if(a[0]==='partner'){const i=+a[1],p=bestPartner(i);
      if(!p)return ask('Ortaklık','Bu alanda ilişkisi %60 üstünde, ambargosuz ve tecrübeli bir ortak ülke bulunamadı. İlişkileri geliştir ya da kendi başına kur.',[['Tamam',()=>{}]]);
      const q=quote(i,p.c);
      if(!q.ok)return ask(NODES[i].n,q.msgs.join('<br>'),[['Tamam',()=>{}]]);
      return ask(NODES[i].n+' · '+nm(p.c)+' ile ortaklık','Ortak: <b>'+nm(p.c)+'</b> (ilişki %'+p.r+')<br>Maliyet: <b>'+mn(q.cost)+'</b> · süre: '+q.days+' gün · verim hazır deneyimle başlar.<br>Dikkat: teknoloji ve parça tedariği ortağa bağımlı kalır; ilişkiler bozulursa risk doğar.',[['Ortaklığı başlat',()=>{build(i,p.c);I.render();}],['Vazgeç',()=>{}]]);}
    else if(a[0]==='buy'){const i=+a[1],n=NODES[i],unitN=n.out<1?1:Math.max(1,Math.round(n.out*3));const sup=suppliers(i);
      if(!sup.length)return ask(n.n,'Satın alınabilecek tedarikçi yok: ilişkiler, ambargo ya da ihracat yasağı engelliyor.',[['Tamam',()=>{}]]);
      const r=sup.sort((x,y)=>y.w-x.w)[0].r,pr=importPrice(i,r);
      return ask(n.n+' satın al',unitN+' '+n.u+' · yaklaşık birim '+f1(pr,pr<1?3:1)+' mn $ · toplam <b>'+mn(pr*unitN)+'</b>',[['Satın al',()=>{const got=importUnits(i,unitN,true);m.st[i]+=got;I.render();}],['Vazgeç',()=>{}]]);}
    else if(a[0]==='proj'){const k=a[1],i=+a[2],A=m.ag;
      const T={irr:['Sulama yatırımı ('+COMN[COMS[i]]+')',15*A.k[i],120],land:['Yeni tarım arazisi ('+COMN[COMS[i]]+')',20*A.k[i],180],seed:['Tohum ıslahı ('+COMN[COMS[i]]+')',8*A.k[i],60],
        herdc:['Büyükbaş damızlık programı',A.c*0.05*1200,150],herds:['Küçükbaş damızlık programı',A.s*0.05*120,150],vac:['Aşı ve veterinerlik programı',(A.c+0.3*A.s)*8,90]}[k];
      return ask(T[0],'Maliyet: <b>'+mn(T[1])+'</b> · süre: '+T[2]+' gün',[['Başlat',()=>{if(m.cash<T[1]){return;}m.cash-=T[1];m.proj.push({k,i,left:T[2],t:T[0]});I.render();}],['Vazgeç',()=>{}]]);}
    I.render();
  });
}
G.eco={ensure,step,html,bind,NODES,missions:()=>missionState().map(s=>({id:s.M.id,done:s.done,steps:s.st})),state:()=>W()&&W().eco,quote,build,importUnits,suppliers,price,supplyOf,yieldOf,agStep,demand,produce,genAg,genTech,depShares,COMS};
window.GCecon={html,bind,step,ensure};
})();
