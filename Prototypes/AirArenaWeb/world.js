/* ===== DÜNYA KOMUTA MERKEZİ: siyaset simülasyonu (web prototipi) =====
   Veri: GC_WORLD (world_data.js). Hepsi YAKLASIK/MODEL tahmini; gizli veri yok. */
(function(){
'use strict';
const WD=window.GC_WORLD,GF=window.GC_FLAGS||{};if(!WD)return;
const C=WD.countries,IDX={};C.forEach((c,i)=>{IDX[c.code]=i;});
const N=C.length;
const TRU=s=>String(s).toLocaleUpperCase('tr-TR'),TRL=s=>String(s).toLocaleLowerCase('tr-TR');
const $=id=>document.getElementById(id);
const clamp=(v,a,b)=>Math.max(a,Math.min(b,v));
let seed=12345;const rnd=()=>{seed=(seed*1664525+1013904223)>>>0;return seed/4294967296;};
const fmtN=n=>String(Math.round(n)).replace(/\B(?=(\d{3})+(?!\d))/g,'.');
const usd=bn=>bn>=1000?(bn/1000).toFixed(2).replace('.',',')+' tr $':bn>=1?fmtN(bn)+' mlr $':fmtN(bn*1000)+' mn $';
/* ---- ilişki matrisi (kurallardan) ---- */
const reg=c=>(c.region||'').split(' / ')[0];
const blocOf={};for(const k in WD.blocs)for(const x of WD.blocs[k])(blocOf[x]=blocOf[x]||[]).push(k);
const WEST=new Set(WD.west),EAST=new Set(WD.east);
const BONUS={NATO:18,EU:8,ASEAN:12,ARAB:12,GCC:15,AFR:8,CSTO:20,BRICS:8,MERC:10};
function pj(x,y){const k=x<y?x+y:y+x;let h=2166136261;for(let i=0;i<k.length;i++){h^=k.charCodeAt(i);h=Math.imul(h,16777619);}return ((h>>>0)%25)-12;}
const base=new Int8Array(N*N);
for(let i=0;i<N;i++)for(let j=i+1;j<N;j++){
  const a=C[i],b=C[j];let s=50;
  const ba=blocOf[a.code]||[],bb=blocOf[b.code]||[];for(const k of ba)if(bb.includes(k))s+=BONUS[k]||5;
  const wa=WEST.has(a.code),wb=WEST.has(b.code),ea=EAST.has(a.code),eb=EAST.has(b.code);
  if(wa&&wb)s+=8;if((wa&&eb)||(wb&&ea))s-=25;if(ea&&eb)s+=12;
  if(reg(a)===reg(b))s+=6;
  s+=pj(a.code,b.code);
  base[i*N+j]=base[j*N+i]=clamp(s,5,95);
}
for(const [x,y,d] of WD.rival){const i=IDX[x],j=IDX[y];if(i==null||j==null)continue;const v=clamp(base[i*N+j]+d,3,97);base[i*N+j]=base[j*N+i]=v;}
/* ---- durum ---- */
let W=null;
const DAY0=Date.UTC(2026,11,16);
function newState(player){return{v:1,player,day:0,delta:{},emb:{},agr:{},wars:[],ults:[],news:[],pins:[],nid:1,wid:1,patches:[],ceasefires:0,auto:false};}
const key=(a,b)=>a<b?a+'|'+b:b+'|'+a;
function rel(a,b){if(a===b)return 100;const i=IDX[a],j=IDX[b];return clamp(base[i*N+j]+(W.delta[key(a,b)]||0),0,100);}
function dRel(a,b,d){const k=key(a,b);W.delta[k]=clamp((W.delta[k]||0)+d,-95,95);}
const dateOf=d=>{const t=new Date(DAY0+d*864e5);return t.getUTCDate().toString().padStart(2,'0')+'.'+(t.getUTCMonth()+1).toString().padStart(2,'0')+'.'+t.getUTCFullYear();};
const nm=c=>(C[IDX[c]]||{name:c}).name;
const fl=c=>'<img class="fi" alt="" src="'+(GF[c]?GF[c].t:'')+'">';
const flc=c=>'<span class="nf" data-nc="'+c+'" title="'+((C[IDX[c]]||{}).name||c)+'">'+fl(c)+'</span>';
/* askerî güç indeksi (tahmini) */
const power=c=>{const e=C[IDX[c]];let p=Math.sqrt(e.gdp)*0.8;if(e.arms){for(const [t,n] of e.arms.air)p+=n*0.5;for(const [t,n] of e.arms.sea)p+=n*1.2;for(const [t,n] of e.arms.land)p+=n*0.05;}return p;};
/* ---- haberler ---- */
function news(text,imp,codes,type){if(W.player&&codes&&codes.includes(W.player)&&text.indexOf(nm(W.player))!==0)notify(text,codes);W.news.unshift({id:W.nid++,day:W.day,text,imp,codes:codes||[],type:type||'dip'});if(W.news.length>600)W.news.length=600;if(imp>=8&&!W.pins.includes(W.nid-1))W.pins.unshift(W.nid-1);W.pins=W.pins.slice(0,6);}
const allies=(x,th)=>C.filter(c=>c.code!==x&&rel(c.code,x)>=th).map(c=>c.code);
/* ---- diplomasi eylemleri ---- */
function embargo(a,b,why,silent){
  const k=a+'>'+b;if(W.emb[k])return;W.emb[k]=W.day;dRel(a,b,-15);
  const big=Math.max(C[IDX[a]].gdp,C[IDX[b]].gdp);
  news(nm(a)+', '+nm(b)+'\'ye ambargo/yaptırım uyguladı'+(why?' ('+why+')':'')+'.',big>2000?8:big>300?6:4,[a,b],'embargo');
  if(silent)return;
  for(const z of allies(a,78).slice(0,4)){if(z!==b&&rel(z,b)<55&&rng()<0.5&&!W.emb[z+'>'+b]){embargo(z,b,nm(a)+' ile dayanışma',true);}}
}
function rng(){return rnd();}
function agree(a,b){W.agr[key(a,b)]=W.day;dRel(a,b,8);const big=C[IDX[a]].gdp+C[IDX[b]].gdp;news(nm(a)+' ve '+nm(b)+' ticaret/savunma iş birliği anlaşması imzaladı.',big>4000?7:3,[a,b],'agree');}
function declareWar(a,b,reason){
  if(W.wars.some(w=>!w.end&&((w.a===a&&w.b===b)||(w.a===b&&w.b===a))))return null;
  const w={id:W.wid++,a,b,sa:[a],sb:[b],start:W.day,dur:14+Math.floor(rnd()*7),pa:0,pb:0,kills:{a:0,b:0},end:null,off:null};
  W.wars.push(w);dRel(a,b,-60);
  news('SAVAŞ: '+nm(a)+', '+nm(b)+'\'ye savaş açtı'+(reason?' ('+reason+')':'')+'.',10,[a,b],'war');
  for(const z of allies(b,82).slice(0,3)){if(z!==a&&rel(z,a)<60&&!w.sb.includes(z)){w.sb.push(z);embargo(z,a,'müttefik tepkisi',true);news(nm(z)+', '+nm(b)+' yanında savaşa katıldı.',8,[z,a,b],'war');}}
  for(const z of allies(a,85).slice(0,2)){if(z!==b&&!w.sa.includes(z)&&rnd()<0.5){w.sa.push(z);news(nm(z)+', '+nm(a)+' yanında savaşa katıldı.',7,[z,a,b],'war');}}
  for(const z of allies(b,70).slice(0,6)){if(!w.sb.includes(z)&&rel(z,a)<60)embargo(z,a,'savaş tepkisi',true);}
  return w;
}
function side(w,c){return w.sa.includes(c)?'a':w.sb.includes(c)?'b':null;}
function warPow(w,s){return (s==='a'?w.sa:w.sb).reduce((t,c)=>t+power(c),0);}
function endWar(w,how){
  w.end=W.day;w.how=how;
  const sc=w.pa-w.pb;const win=sc>0?'a':sc<0?'b':null;
  const nmw=x=>w[x==='a'?'a':'b'];
  if(how==='ateşkes'){news('ATEŞKES: '+nm(w.a)+' ve '+nm(w.b)+' ateşkes imzaladı.',9,[w.a,w.b],'ceasefire');dRel(w.a,w.b,25);}
  else{news('SAVAŞ SONA ERDİ: '+(win?nm(nmw(win))+' üstünlük sağladı':'sonuç belirsiz')+' ('+nm(w.a)+' '+Math.round(w.pa)+' - '+Math.round(w.pb)+' '+nm(w.b)+').',9,[w.a,w.b],'war');dRel(w.a,w.b,15);}
  if(W.player&&(side(w,W.player))&&window.GCgame&&GCgame.warId()===w.id)GCgame.endWar(how);
}
function offerCeasefire(w,fromPlayer){
  if(w.end)return false;
  const behind=w.pa<w.pb?'a':'b';const lead=Math.abs(w.pa-w.pb)/(Math.max(w.pa,w.pb)+10);
  const pl=W.player;const ps=side(w,pl);
  // karsi taraf kabul: geride kalan daha cok kabul eder
  const opp=ps==='a'?'b':'a';const p=(opp===behind?0.45+lead:0.12)+(W.day-w.start)*0.02;
  if(fromPlayer){if(rnd()<p||W.day-w.start>=w.dur-2){endWar(w,'ateşkes');return true;}news(nm(w.a===pl?w.b:w.a)+', ateşkes teklifini reddetti.',5,[w.a,w.b],'ceasefire');return false;}
  return true;
}
/* ---- günlük adım ---- */
function stepDay(){
  W.day++;
  // diplomasi: rastgele olaylar (ağırlıklı)
  const events=40+Math.floor(rnd()*20);
  for(let n=0;n<events;n++){
    const ai=pickWeighted(),bi=Math.floor(rnd()*N);if(ai===bi)continue;
    const a=C[ai].code,b=C[bi].code,r=rel(a,b),k=key(a,b);
    if(side2war(a,b))continue;
    if(r>=66&&!W.agr[k]&&rnd()<0.18)agree(a,b);
    else if(r<=26&&!W.emb[a+'>'+b]&&rnd()<0.2&&C[ai].gdp>150)embargo(a,b,'siyasi gerginlik');
    else if(r<=14&&W.emb[a+'>'+b]&&!W.ults.some(u=>u.from===a&&u.to===b)&&rnd()<0.04&&aiWars()<2){ultimatum(a,b);}
    else if(rnd()<0.12){const up=rnd()<0.55;dRel(a,b,up?3:-3);if(C[ai].gdp>400&&C[bi].gdp>400)news(nm(a)+' ve '+nm(b)+(up?' arasında üst düzey temas: ilişkiler ısındı.':' arasında diplomatik gerginlik: ilişkiler soğudu.'),3,[a,b],'dip');}
  }
  // ultimatom süresi
  for(const u of W.ults.filter(x=>!x.done&&x.deadline<=W.day)){u.done=true;resolveUlt(u);}
  // savaşlar
  for(const w of W.wars.filter(x=>!x.end)){
    const pa=warPow(w,'a'),pb=warPow(w,'b');
    w.pa+=(pa/(pa+pb))*rnd()*10+(w.kills.a||0)*0.8;w.pb+=(pb/(pa+pb))*rnd()*10+(w.kills.b||0)*0.8;w.kills={a:0,b:0};
    if(W.day-w.start>=w.dur){endWar(w,'süre doldu');continue;}
    const behind=w.pa<w.pb?w.a:w.b;
    if(W.day-w.start>=3&&!side(w,W.player)&&Math.abs(w.pa-w.pb)>12&&rnd()<0.2){endWar(w,'ateşkes');}
    else if(side(w,W.player)&&W.day-w.start>=3&&rnd()<0.12&&!w.off){w.off=W.day;news(nm(behind===w.a?w.a:w.b)+' ateşkes teklif etti. Savaşlar ekranından cevap verebilirsin.',8,[w.a,w.b],'ceasefire');}
  }
  try{diploStep();}catch(e){console.error(e);}
  if(window.GCecon){try{GCecon.step();}catch(e){console.error(e);}}
  autoSave();
}
const aiWars=()=>W.wars.filter(w=>!w.end&&!side(w,W.player)).length;
const side2war=(a,b)=>W.wars.some(w=>!w.end&&w.sa.includes(a)&&w.sb.includes(b)||!w.end&&w.sb.includes(a)&&w.sa.includes(b));
let cum=null;function pickWeighted(){if(!cum){cum=[];let t=0;for(const c of C){t+=Math.pow(c.gdp,0.4);cum.push(t);}}const x=rnd()*cum[cum.length-1];let lo=0,hi=cum.length-1;while(lo<hi){const m=(lo+hi)>>1;if(cum[m]<x)lo=m+1;else hi=m;}return lo;}
function ultimatum(a,b,demand){
  W.ults.push({id:W.nid++,from:a,to:b,deadline:W.day+3,done:false,demand:demand||'siyasi taleplerin kabulü'});
  news('ULTİMATOM: '+nm(a)+', '+nm(b)+'\'ye 3 gün süreli ultimatom verdi.',9,[a,b],'ult');
  if(b===W.player)alertBox('ULTİMATOM','<b>'+nm(a)+'</b> sana 3 gün süreli ultimatom verdi. Kabul edersen ilişki düzelmez ama savaştan kaçınırsın.',[['Kabul et',()=>{const u=W.ults.find(x=>x.from===a&&x.to===b&&!x.done);if(u){u.done=true;dRel(a,b,-10);news(nm(b)+', ultimatomu kabul etti.',7,[a,b],'ult');}}],['Reddet',()=>{const u=W.ults.find(x=>x.from===a&&x.to===b&&!x.done);if(u){u.done=true;rejected(u);}}]]);
}
function rejected(u){news(nm(u.to)+', ultimatomu reddetti.',8,[u.from,u.to],'ult');if(rel(u.from,u.to)<30||power(u.from)>power(u.to)*0.8)declareWar(u.from,u.to,'ultimatom reddedildi');else dRel(u.from,u.to,-10);}
function resolveUlt(u){
  if(u.to===W.player){rejected(u);return;}
  const stronger=power(u.from)>power(u.to)*1.3;
  if(stronger&&rnd()<0.6){news(nm(u.to)+', '+nm(u.from)+' ultimatomunu kabul etti.',7,[u.from,u.to],'ult');dRel(u.from,u.to,-8);}else rejected(u);
}
/* ---- kayıt ---- */
function autoSave(){try{localStorage.setItem('gcworld',JSON.stringify(W));}catch(e){}}
function load(){try{const s=JSON.parse(localStorage.getItem('gcworld')||'null');if(s&&s.v===1)return s;}catch(e){}return null;}
/* ---- haftalık yama ---- */
function applyPatch(){
  const P=window.GC_PATCH;if(!P||!P.id||W.patches.includes(P.id))return;
  for(const e of P.events||[]){if(!IDX[e.a]||!IDX[e.b])continue;dRel(e.a,e.b,e.delta||0);if(e.agreement)W.agr[key(e.a,e.b)]=W.day;if(e.embargo)W.emb[e.a+'>'+e.b]=W.day;news((e.text||'')+' [haftalık güncelleme]',e.imp||5,[e.a,e.b],'patch');}
  W.patches.push(P.id);
}
/* ---- arayüz ---- */
let sel=null,tab='genel',sub='air',scr='country',q='',newsFilter='';
function alertBox(title,html,btns){const m=$('wmod');m.innerHTML='<div class="wm"><h3>'+title+'</h3><p>'+html+'</p><div class="wb"></div></div>';const wb=m.querySelector('.wb');for(const [t,f] of btns){const b=document.createElement('button');b.className='btn ghost';b.textContent=t;b.onclick=()=>{m.style.display='none';f();render();};wb.appendChild(b);}m.style.display='flex';}
function relCol(r){return r>=70?'var(--gr)':r>=45?'var(--am)':'var(--rd)';}
function list(){
  const t=TRL(q.trim());const L=C.filter(c=>!t||TRL(c.name).includes(t)||TRL(c.code).includes(t)).sort((a,b)=>rel(W.player,b.code)-rel(W.player,a.code)||a.name.localeCompare(b.name,'tr'));
  $('wlist').innerHTML=L.map(c=>{const r=c.code===W.player?100:rel(W.player,c.code);return '<div class="wr'+(c.code===sel?' sel':'')+'" data-c="'+c.code+'">'+fl(c.code)+'<span class="wn">'+c.name+'</span><span class="wp" style="color:'+relCol(r)+'">'+(c.code===W.player?'SEN':'%'+r)+'</span></div>';}).join('');
  $('wlist').querySelectorAll('.wr').forEach(el=>el.onclick=()=>{sel=el.dataset.c;scr='country';render();});
}
const bar=(v,max,col)=>'<div class="wbar"><i style="width:'+clamp(v/max*100,2,100)+'%;background:'+(col||'var(--cy)')+'"></i></div>';
const est=(c)=>'<div class="wnote">'+(c.src||'')+' · tahmini değerlerdir</div>';
function debtModel(a){ // a'nın dış borcunun alacaklıları (model)
  const e=C[IDX[a]];const items=[];let tot=0;
  for(const c of C){if(c.code===a)continue;const w=Math.sqrt(c.gdp)*Math.max(0.1,rel(a,c.code)/50)*(c.res>0?1:0.3);items.push([c.code,w]);tot+=w;}
  items.sort((x,y)=>y[1]-x[1]);const top=items.slice(0,8);
  return top.map(([c,w])=>[c,e.ext*0.55*w/tot]);
}
const KNOWN={'US':{'JP':1080,'CN':760,'GB':700,'CA':330,'IN':240}};
const dadj=(a,b)=>(W.dadj&&W.dadj[a+'>'+b])||0,drate=(a,b)=>0.01+((W.drate&&W.drate[a+'>'+b])||0);
function creditors(a){W.dbase=W.dbase||{};if(!W.dbase[a])W.dbase[a]=(KNOWN[a]?Object.entries(KNOWN[a]):debtModel(a)).map(([c,v])=>[c,+v.toFixed(3)]);const base=W.dbase[a];const out=base.map(([c,v])=>[c,Math.max(0,v+dadj(a,c))]);if(W.dadj)for(const k in W.dadj){const [x,y]=k.split('>');if(x===a&&!base.some(b=>b[0]===y))out.push([y,Math.max(0,W.dadj[k])]);}return out.filter(x=>x[1]>0.001);}
function owedBy(c){const res=[];for(const d of C){if(d.code===c)continue;const cr=creditors(d.code).find(x=>x[0]===c);if(cr)res.push([d.code,cr[1]]);}return res.sort((x,y)=>y[1]-x[1]).slice(0,8);}
function debtFlows(){const me=W.player;let pay=0,recv=0;for(const [c,v] of creditors(me))pay+=v*1000*drate(me,c)/12;for(const [d,v] of owedBy(me))recv+=v*1000*drate(d,me)/12;return {pay,recv};}
function debtBlock(me,sel){
  const mine=creditors(me).find(x=>x[0]===sel),his=creditors(sel).find(x=>x[0]===me),f=debtFlows();
  let h='<h4 style="margin:18px 0 8px">BORÇ İLİŞKİLERİ</h4><div class="wgrid"><div class="wk"><small>BENİM ONA BORCUM</small><b>'+(mine?usd(mine[1]):'—')+'</b></div><div class="wk"><small>ONDAN ALACAĞIM</small><b>'+(his?usd(his[1]):'—')+'</b></div>'+(sel===me?'<div class="wk"><small>AYLIK FAİZ YÜKÜ</small><b>'+fmtN(f.pay)+' mn $</b></div><div class="wk"><small>AYLIK FAİZ GELİRİ</small><b>'+fmtN(f.recv)+' mn $</b></div>':'')+'</div>';
  if(sel===me)h+='<div class="wact"><button class="btn ghost" data-a="loan">Borç iste</button></div>';
  if(sel!==me){h+='<div class="wact">'+(mine?'<button class="btn ghost" data-a="dpay">Borç öde</button>':'')+(his?'<button class="btn ghost" data-a="dask">Ödeme talep et</button><button class="btn ghost" data-a="drate">Faiz arttır (şu an %'+(drate(sel,me)*100).toFixed(0)+')</button>':'')+'</div><div style="height:12px"></div>'+((!mine&&!his)?'<p class="wnote">Bu ülkeyle borç ilişkin yok.</p>':'');}
  const cr=creditors(sel).slice(0,sel===me?20:8),ow=owedBy(sel);const bt=(a,x,t)=>sel===me?'<button class="btn ghost" style="padding:2px 9px;font-size:12px;margin-left:10px" data-a2="'+a+'|'+x+'">'+t+'</button>':'';
  h+='<div class="w2"><div><h4>'+(sel===me?'BORÇLU OLDUĞUM ÜLKELER':'ONUN BORÇLU OLDUĞU ÜLKELER')+'</h4>'+cr.map(([x,v])=>'<div class="wl" data-c="'+x+'">'+fl(x)+'<span>'+nm(x)+'</span><b>'+usd(v)+'</b>'+bt('dpay',x,'Borç öde')+'</div>').join('')+'</div><div><h4>'+(sel===me?'BANA BORÇLU ÜLKELER':'ONDAN ALACAKLI ÜLKELER')+'</h4>'+(ow.length?ow.map(([x,v])=>'<div class="wl" data-c="'+x+'">'+fl(x)+'<span>'+nm(x)+'</span><b>'+usd(v)+'</b>'+bt('dask',x,'Ödeme talep et')+'</div>').join(''):'<p class="wnote">Kayıt yok.</p>')+'</div></div><div class="wnote">Borç dağılımı MODEL tahminidir (ülke büyüklüğü ve ilişkiden); ABD için bilinen Hazine tahvili sahipliği kullanıldı. Dolar cinsinden. Taban faiz %1; faiz arttırınca aylık ödeme/gelir artar.</div>';
  return h;
}
function debtAct(kind,t){
  const me=W.player;t=t||sel;if(!window.GCecon)return;
  const mine=(creditors(me).find(x=>x[0]===t)||[0,0])[1],his=(creditors(t).find(x=>x[0]===me)||[0,0])[1],cash=GCecon.cash();
  const box=(title,body,ok,lab,slider)=>{const m=$('wmod');m.innerHTML='<div class="wm"><h3>'+title+'</h3><p>'+body+'</p>'+(slider?'<input type="range" id="dsl" min="10" max="100" step="10" value="50" style="width:100%"><div id="dsv" style="font:15px \'Share Tech Mono\';margin:4px 0"></div>':'')+'<div class="wb"></div></div>';
    const wb=m.querySelector('.wb');const upd=()=>{const sl=m.querySelector('#dsl');if(sl)m.querySelector('#dsv').innerHTML=slider(+sl.value/100);};const sl=m.querySelector('#dsl');if(sl){sl.oninput=upd;upd();}
    [[lab,()=>ok(sl?+sl.value/100:1)],['Vazgeç',()=>{}]].forEach(([tx,f])=>{const b=document.createElement('button');b.className='btn ghost';b.textContent=tx;b.onclick=()=>{m.style.display='none';f();render();};wb.appendChild(b);});m.style.display='flex';};
  if(kind==='dpay'){const mx=Math.min(mine,cash/1000);if(mx<=0.001)return alertBox('BORÇ ÖDE','Ödeyecek borç ya da yeterli kasa yok.',[['Tamam',()=>{}]]);
    box('BORÇ ÖDE — '+nm(t).toUpperCase(),'Ona borcun: <b>'+usd(mine)+'</b>. Ödeme kasadan düşer, ilişki iyileşir.',f=>{const a=mx*f;W.dadj=W.dadj||{};W.dadj[me+'>'+t]=(W.dadj[me+'>'+t]||0)-a;GCecon.addCash(-a*1000);dRel(me,t,Math.min(6,Math.ceil(a/2)));news(nm(me)+', '+nm(t)+'\'e olan borcunun '+usd(a)+'\'lik kısmını ödedi.',4,[me,t],'dip');},'Öde',f=>'Ödenecek: <b>'+usd(mx*f)+'</b> · kasadan: '+fmtN(mx*f*1000)+' mn $');}
  else if(kind==='dask'){const r=rel(me,t);
    box('ÖDEME TALEBİ — '+nm(t).toUpperCase(),'Sana borcu: <b>'+usd(his)+'</b>. Talep edersen kabul etme ihtimali ilişkine bağlıdır; reddederse ilişki bozulur.',f=>{const a=his*f,p=clamp(0.15+r/100*0.5-f*0.25,0.05,0.85);W.dadj=W.dadj||{};
      if(rnd()<p){W.dadj[t+'>'+me]=(W.dadj[t+'>'+me]||0)-a;GCecon.addCash(a*1000);dRel(me,t,-4);news(nm(t)+', '+nm(me)+'\'e olan borcunun '+usd(a)+'\'lik kısmını ödedi.',5,[me,t],'dip');}
      else{dRel(me,t,-8);news(nm(t)+', '+nm(me)+'\'in borç ödeme talebini reddetti.',5,[me,t],'dip');}},'Talep et',f=>'Talep: <b>'+usd(his*f)+'</b> · kabul ihtimali ≈ %'+Math.round(clamp(0.15+r/100*0.5-f*0.25,0.05,0.85)*100));}
  else if(kind==='drate'){const cur=(W.drate&&W.drate[t+'>'+me])||0;if(cur>=0.08)return alertBox('FAİZ','Faiz zaten azami seviyede.',[['Tamam',()=>{}]]);
    alertBox('FAİZ ARTTIR — '+nm(t).toUpperCase(),nm(t)+'\'in sana olan borcunun faizini 1 puan arttırırsın (şu an %'+((0.01+cur)*100).toFixed(0)+'). Aylık faiz gelirin artar ama ilişki −3 düşer.',[['Faizi arttır',()=>{W.drate=W.drate||{};W.drate[t+'>'+me]=cur+0.01;dRel(me,t,-3);news(nm(me)+', '+nm(t)+'\'den alacağının faizini arttırdı.',4,[me,t],'dip');}],['Vazgeç',()=>{}]]);}
}
function pg(){
  const c=C[IDX[sel]],me=W.player,r=sel===me?100:rel(me,sel);
  const at=side2war(me,sel);const em1=W.emb[me+'>'+sel],em2=W.emb[sel+'>'+me],ag=W.agr[key(me,sel)];
  let h='<div class="wh">'+'<img class="wfl" alt="" src="'+(GF[sel]?GF[sel].h:'')+'"><div><h2>'+TRU(c.name)+'</h2><div class="wmeta"><span class="chip"><b>KOD</b>'+c.code+'</span><span class="chip"><b>BAŞKENT</b>'+c.cap+'</span><span class="chip am">'+TRU(c.region)+'</span></div><div class="wmeta pchips">'+powChips(sel)+'</div></div>';
  h+='<div class="wrel"><small>'+(sel===me?'SENİN ÜLKEN':'SENİNLE İLİŞKİ')+'</small>'+(sel===me?'':'<b style="color:'+relCol(r)+'">%'+r+'</b>')+(sel===me?'':bar(r,100,relCol(r)))+'<div class="wtags">'+(ag?'<span>ANLAŞMA</span>':'')+(em1?'<span class="rd">SEN → AMBARGO</span>':'')+(em2?'<span class="rd">ONDAN AMBARGO</span>':'')+(at?'<span class="rd">SAVAŞTA</span>':'')+'</div></div></div>';
  h+='<div class="wtabs">'+[['genel','GENEL'],['eko','EKONOMİ'],['tek','FABRİKALAR'],['maden','MADEN'],['tarim','TARIM'],['hay','HAYVANCILIK'],['silah','SİLAHLAR'],['iliski','İLİŞKİLER']].map(t=>'<button class="'+(tab===t[0]?'on':'')+'" data-t="'+t[0]+'">'+t[1]+'</button>').join('')+'</div><div class="wbody">';
  if(tab==='genel'){
    h+='<div class="wgrid"><div class="wk"><small>GSYH</small><b>'+usd(c.gdp)+'</b></div><div class="wk"><small>NÜFUS</small><b>'+c.pop.toLocaleString('tr-TR')+' mn</b></div><div class="wk"><small>KİŞİ BAŞI GELİR</small><b>'+fmtN(c.gdp*1e3/c.pop)+' $</b></div><div class="wk"><small>HALK MUTLULUĞU</small><b>'+c.hap.toFixed(1)+' / 10</b></div><div class="wk"><small>EĞİTİM ENDEKSİ</small><b>'+c.edu.toFixed(2)+'</b></div><div class="wk"><small>ASKERÎ GÜÇ ENDEKSİ</small><b>'+Math.round(power(sel))+'</b></div></div>'+est(c);
    if(sel!==me){h+='<div class="wact"><button class="btn ghost" data-a="agree">Anlaşma öner</button><button class="btn ghost" data-a="aid">Yardım gönder</button><button class="btn ghost" data-a="inv">Birliğe davet et</button><button class="btn ghost" data-a="emb">Ambargo koy</button><button class="btn ghost" data-a="ult">Ultimatom ver</button><button class="btn ghost rd" data-a="war">Savaş ilan et</button></div>';}else h+='<div class="wact"><button class="btn ghost" data-a="areq">Yardım talep et</button></div>';
  }else if(tab==='eko'){
    const tot=c.gdp*c.pdebt/100,intd=Math.max(0,tot-c.ext*0.4);
    h+='<div class="wgrid"><div class="wk"><small>DIŞ BORÇ</small><b>'+usd(c.ext)+'</b>'+bar(c.ext,c.gdp*1.5)+'</div><div class="wk"><small>İÇ BORÇ (tahmini)</small><b>'+usd(intd)+'</b>'+bar(intd,c.gdp*1.2)+'</div><div class="wk"><small>KAMU BORCU / GSYH</small><b>%'+c.pdebt+'</b>'+bar(c.pdebt,200,'var(--am)')+'</div><div class="wk"><small>MERKEZ BANKASI REZERVİ</small><b>'+usd(c.res)+'</b>'+bar(c.res,c.gdp*0.4,'var(--gr)')+'</div><div class="wk"><small>KURUMLAR VERGİSİ</small><b>%'+c.tax[0]+'</b></div><div class="wk"><small>KDV</small><b>%'+c.tax[1]+'</b></div><div class="wk"><small>EN YÜKSEK GELİR VERGİSİ</small><b>%'+c.tax[2]+'</b></div></div>'+est(c)+debtBlock(me,sel);
  }else if(tab==='silah'){
    h+=(window.GCecon?GCecon.armsHtml(sel):'');
    if(sel!==me)h+='<div class="wact" style="margin:0 0 10px"><button class="btn ghost" data-a="asell">Silah satış teklifi gönder</button></div>';
    h+='<div class="wsub">'+[['air','HAVA'],['sea','DENİZ'],['land','KARA']].map(t=>'<button class="'+(sub===t[0]?'on':'')+'" data-s="'+t[0]+'">'+t[1]+'</button>').join('')+'</div>';
    const arr=c.arms&&c.arms[sub];
    if(!c.arms)h+='<p class="wnote">Bu ülke için açık kaynak envanter verisi henüz eklenmedi (küçük/kaynağı bulunamayan ülke).</p>';
    else if(!arr.length)h+='<p class="wnote">Bu kategoride kayıtlı varlık yok.</p>';
    else{const mx=Math.max(...arr.map(x=>x[1]));h+=armRows(arr,mx,sel,sub)+'<div class="wnote">Yaklaşık adetler, herkese açık bilgi; kesin değildir. Kaynak notu: '+(c.armsSrc||'')+'</div>';}
  }else if(tab==='iliski'){
    const L=C.filter(x=>x.code!==sel).map(x=>[x.code,rel(sel,x.code)]).sort((a,b)=>b[1]-a[1]);
    const col=(arr,t)=>'<div><h4>'+t+'</h4>'+arr.map(([x,v])=>'<div class="wl" data-c="'+x+'">'+fl(x)+'<span>'+nm(x)+'</span><b style="color:'+relCol(v)+'">%'+v+'</b></div>').join('')+'</div>';
    h+='<div class="w2">'+col(L.slice(0,10),'EN İYİ 10')+col(L.slice(-10).reverse(),'EN KÖTÜ 10')+'</div>';
  }else if(tab==='tek'||tab==='maden'||tab==='tarim'||tab==='hay'){h+=window.GCecon?GCecon.html(tab,sel):'';
  }
  h+='</div>';return h;
}
let newsTab='news';
const ntabs=()=>'<div class="wsub" style="margin:0 0 10px"><button class="'+(newsTab==='news'?'on':'')+'" data-nt="news">HABERLER</button><button class="'+(newsTab==='notes'?'on':'')+'" data-nt="notes">BİLDİRİMLER'+(W.unread?' <i>'+W.unread+'</i>':'')+'</button></div>';
function notesScr(){
  W.unread=0;const L=W.notes||[];
  return '<div class="wnh">'+ntabs()+'<button class="btn ghost" id="wtg" style="padding:6px 12px">Ekran baloncukları: '+(W.toast===false?'KAPALI':'AÇIK')+'</button></div><p class="wnote">Senin ülkenle ilgili gelişmeler burada tarihli olarak kalır. Açıksa sağ altta 3 saniyelik küçük bildirim de görünür.</p>'+(L.length?L.map(n=>'<div class="wn2 t-dip"><small>'+dateOf(n.day)+'</small><span>'+n.text+'</span><div class="wf">'+(n.codes||[]).slice(0,3).map(flc).join('')+'</div></div>').join(''):'<p class="wnote">Henüz bildirim yok.</p>');
}
function toast(t){let b=$('wtoast');if(!b){b=document.createElement('div');b.id='wtoast';document.body.appendChild(b);}
  const d=document.createElement('div');d.className='wtt';d.textContent=t;b.appendChild(d);while(b.children.length>4)b.removeChild(b.firstChild);setTimeout(()=>{d.style.opacity='0';setTimeout(()=>d.remove(),400);},3000);}
function notify(text,codes){if(!W)return;W.notes=W.notes||[];W.notes.unshift({day:W.day,text,codes:codes||[]});if(W.notes.length>400)W.notes.length=400;W.unread=(W.unread||0)+1;if(W.toast!==false)toast(text);}
(function(){const st=document.createElement('style');st.textContent='#wtoast{position:fixed;right:18px;bottom:18px;z-index:30;display:flex;flex-direction:column;gap:8px;pointer-events:none;max-width:min(380px,86vw)}.wtt{background:#071524;border:1px solid var(--am);border-left:4px solid var(--am);color:var(--tx);padding:10px 14px;font:600 15px Rajdhani,sans-serif;box-shadow:0 6px 24px rgba(0,0,0,.6);transition:opacity .4s;animation:wti .25s}@keyframes wti{from{transform:translateX(30px);opacity:0}}.nf{cursor:pointer}.nf:hover .fi{outline:2px solid var(--cy)}.wpl{cursor:pointer}.wpl:hover{opacity:.8}';document.head.appendChild(st);})();
function newsScr(){
  const f=newsFilter,L=W.news.filter(n=>!f||n.codes.includes(f));
  const pins=W.pins.map(id=>W.news.find(n=>n.id===id)).filter(n=>n&&(!f||n.codes.includes(f)));
  const row=n=>'<div class="wn2 t-'+n.type+'"><small>'+dateOf(n.day)+(n.imp>=8?' · ÖNEMLİ':'')+'</small><span>'+n.text+'</span><div class="wf">'+n.codes.slice(0,3).map(flc).join('')+'</div></div>';
  if(newsTab==='notes')return notesScr();
  return '<div class="wnh">'+ntabs()+'<select id="wnf"><option value="">Tüm ülkeler</option>'+C.slice().sort((a,b)=>a.name.localeCompare(b.name,'tr')).map(c=>'<option value="'+c.code+'"'+(c.code===f?' selected':'')+'>'+c.name+'</option>').join('')+'</select></div>'+(pins.length?'<div class="wpin"><h4>📌 SABİTLENEN</h4>'+pins.map(row).join('')+'</div>':'')+'<div class="wnl">'+(L.filter(n=>!pins.includes(n)).map(row).join('')||'<p class="wnote">Henüz haber yok. Günü ilerlet.</p>')+'</div>';
}
function warScr(){
  const A=W.wars.filter(w=>!w.end),E=W.wars.filter(w=>w.end).slice(-5).reverse(),me=W.player;
  const card=w=>{const mx=Math.max(w.pa,w.pb,10),left=Math.max(0,w.start+w.dur-W.day),ps=side(w,me),ra=GCgame.warId()===w.id;
    return '<div class="ww"><div class="wwh">'+fl(w.a)+'<b>'+nm(w.a)+'</b><span>vs</span>'+fl(w.b)+'<b>'+nm(w.b)+'</b>'+(w.end?'<em>'+w.how+'</em>':'<em>'+left+' gün kaldı</em>')+'</div><div class="wsc"><span>'+Math.round(w.pa)+'</span>'+bar(w.pa,mx,'var(--cy)')+bar(w.pb,mx,'var(--rd)')+'<span>'+Math.round(w.pb)+'</span></div><div class="wnote">Taraflar: '+w.sa.map(nm).join(', ')+' / '+w.sb.map(nm).join(', ')+'</div>'+(w.end?'':'<div class="wact"><span class="wgm">Katılım: <button class="btn ghost'+((window.GCwarGame||'air')==='air'?' on':'')+'" data-wg="air">✈ HAVA</button><button class="btn ghost'+(window.GCwarGame==='tank'?' on':'')+'" data-wg="tank">TANK</button></span><button class="btn ghost" data-j="'+w.id+'|'+(ps||'a')+'">'+(ra?'Çatışmaya dön':'Savaşa katıl'+(ps?'':' ('+nm(w.a)+' yanında)'))+'</button>'+(ps?'':'<button class="btn ghost" data-j="'+w.id+'|b">'+nm(w.b)+' yanında katıl</button>')+'<button class="btn ghost" data-c="'+w.id+'">Ateşkes teklif et</button>'+(w.off&&ps?'<button class="btn ghost" data-k="'+w.id+'">Ateşkes teklifini kabul et</button>':'')+'</div>')+'</div>';};
  return '<div class="wnh"><h3>SAVAŞLAR</h3></div>'+(A.length?A.map(card).join(''):'<p class="wnote">Aktif savaş yok.</p>')+(E.length?'<h4>SON BİTENLER</h4>'+E.map(card).join(''):'');
}
function render(){
  if(!W)return;
  $('wtop').innerHTML='<div class="wpl">'+fl(W.player)+'<b>'+TRU(nm(W.player))+'</b></div><div class="wdate">GÜN '+W.day+' · '+dateOf(W.day)+'</div><div class="wbtn"><button data-d="1">+1 GÜN</button><button data-d="7">+1 HAFTA</button><button data-d="a" class="'+(W.auto?'on':'')+'">'+(W.auto?'⏸ OTOMATİK':'▶ OTOMATİK')+'</button></div><div class="wnav"><button data-s="country" class="'+(scr==='country'?'on':'')+'">ÜLKELER</button><button data-s="news" class="'+(scr==='news'?'on':'')+'">HABERLER'+(W.unread?' <i class="rd">'+W.unread+'</i>':(W.news.filter(n=>n.day>=W.day-1).length?' <i>'+W.news.filter(n=>n.day>=W.day-1).length+'</i>':''))+'</button><button data-s="union" class="'+(scr==='union'?'on':'')+'">BİRLİK</button><button data-s="war" class="'+(scr==='war'?'on':'')+'">SAVAŞLAR'+(W.wars.some(w=>!w.end)?' <i class="rd">'+W.wars.filter(w=>!w.end).length+'</i>':'')+'</button><button data-s="arena">ARENA</button><button data-s="menu">MENÜ</button></div>';
  {const pl=$('wtop').querySelector('.wpl');if(pl){pl.title='Kendi ülkene dön';pl.onclick=()=>{sel=W.player;scr='country';render();};}}
  $('wtop').querySelectorAll('[data-d]').forEach(b=>b.onclick=()=>{if(b.dataset.d==='a'){W.auto=!W.auto;render();return;}for(let i=0;i<+b.dataset.d;i++)stepDay();render();list();});
  $('wtop').querySelectorAll('[data-s]').forEach(b=>b.onclick=()=>{const s=b.dataset.s;if(s==='arena'){GCgame.openArena();return;}if(s==='menu'){alertBox('MENÜ','Dünya durumu otomatik kaydedilir.',[['Ülkeyi değiştir',()=>{GCworld.close();GCgame.showCC();}],['Yeni dünya başlat',()=>{const p=W.player;GCworld.reset();GCworld.open(p);}],['Kapat',()=>{}]]);return;}scr=s;render();});
  list();
  const m=$('wmain');
  if(scr==='news'){m.innerHTML=newsScr();const f=$('wnf');if(f)f.onchange=()=>{newsFilter=f.value;render();};
    m.querySelectorAll('[data-nt]').forEach(b=>b.onclick=()=>{newsTab=b.dataset.nt;render();});
    m.querySelectorAll('[data-nc]').forEach(b=>b.onclick=()=>{sel=b.dataset.nc;scr='country';tab='genel';render();});
    const tg=$('wtg');if(tg)tg.onclick=()=>{W.toast=(W.toast===false);render();};}
  else if(scr==='union'){m.innerHTML=unionScr();unionBind(m);m.querySelectorAll('[data-nc]').forEach(b=>b.onclick=()=>{sel=b.dataset.nc;scr='country';tab='genel';render();});}
  else if(scr==='war'){m.innerHTML=warScr();
    m.querySelectorAll('[data-j]').forEach(b=>b.onclick=()=>{const [id,s]=b.dataset.j.split('|');const w=W.wars.find(x=>x.id==+id);if(!side(w,W.player)){(s==='a'?w.sa:w.sb).push(W.player);news(nm(W.player)+', '+nm(s==='a'?w.a:w.b)+' yanında savaşa katıldı.',8,[W.player,w.a,w.b],'war');}{const sd=side(w,W.player),mine=sd==='a'?w.sa:w.sb,opp=sd==='a'?w.sb:w.sa;const pr=warPow(w,sd)/Math.max(1,warPow(w,sd==='a'?'b':'a'));GCgame.joinWar({id:w.id,side:sd,a:w.a,b:w.b,dur:w.dur*12,na:clamp(2+mine.length-1+(pr<0.8?1:0),2,5),ne:clamp(5+opp.length-1+(pr<0.8?1:0),5,10),game:window.GCwarGame||'air'});}$('wc').style.display='none';});
    m.querySelectorAll('[data-wg]').forEach(b=>b.onclick=()=>{window.GCwarGame=b.dataset.wg;render();});
    m.querySelectorAll('[data-c]').forEach(b=>b.onclick=()=>{const w=W.wars.find(x=>x.id==+b.dataset.c);if(!offerCeasefire(w,true)){}render();});
    m.querySelectorAll('[data-k]').forEach(b=>b.onclick=()=>{const w=W.wars.find(x=>x.id==+b.dataset.k);endWar(w,'ateşkes');render();});
  }else{
    if(!sel)sel=W.player;m.innerHTML=pg();
    m.querySelectorAll('.wtabs button').forEach(b=>b.onclick=()=>{tab=b.dataset.t;render();});
    m.querySelectorAll('.wsub button').forEach(b=>b.onclick=()=>{sub=b.dataset.s;render();});
    m.querySelectorAll('.wl').forEach(b=>b.onclick=()=>{sel=b.dataset.c;render();});
    m.querySelectorAll('[data-a]').forEach(b=>b.onclick=()=>act(b.dataset.a));
    m.querySelectorAll('[data-a2]').forEach(b=>b.onclick=e=>{e.stopPropagation();const [a,x,sb,ix]=b.dataset.a2.split('|');if(a==='abuy')armBuy(x,sb,+ix);else debtAct(a,x);});
    if(window.GCecon)GCecon.bind(m);
  }
}
function act(a){
  const me=W.player,t=sel;
  if(a==='dpay'||a==='dask'||a==='drate'){debtAct(a,t);return;}
  if(a==='aid')return aidSend(t);if(a==='areq')return aidReq();if(a==='loan')return loanAsk(t);if(a==='inv')return inviteModal(t);if(a==='asell')return armSell(t);
  if(a==='agree'){if(rel(me,t)>=55&&!W.emb[t+'>'+me]){agree(me,t);}else{dRel(me,t,-2);news(nm(t)+', '+nm(me)+' anlaşma önerisini reddetti.',3,[me,t],'dip');}}
  else if(a==='emb')embargo(me,t,'oyuncu kararı');
  else if(a==='ult'){ultimatum(me,t,'oyuncu talepleri');}
  else if(a==='war'){alertBox('SAVAŞ İLANI',nm(t)+'\'ye savaş açmak ilişkileri ve müttefik tepkilerini etkiler. Emin misin?',[['Savaş ilan et',()=>{declareWar(me,t,'oyuncu kararı');scr='war';}],['Vazgeç',()=>{}]]);}
  render();
}
/* ---- YARDIM, SİLAH TİCARETİ, BORÇ TALEBİ, BİRLİKLER ---- */
const cashNow=()=>window.GCecon?GCecon.cash():0,cashAdd=d=>{if(window.GCecon)GCecon.addCash(d);};
const mnS=x=>Math.abs(x)>=1000?(x/1000).toFixed(2).replace('.',',')+' mlr $':fmtN(x)+' mn $';
function gbox(html,btns){const m=$('wmod');m.innerHTML='<div class="wm" style="width:min(580px,92%);max-height:90%;overflow:auto">'+html+'<div class="wb"></div></div>';const wb=m.querySelector('.wb');
  btns.forEach(([t,f])=>{const b=document.createElement('button');b.className='btn ghost';b.textContent=t;b.onclick=()=>{const r=f?f(m):undefined;if(r===false)return;m.style.display='none';render();};wb.appendChild(b);});m.style.display='flex';return m;}
(function(){const st=document.createElement('style');st.textContent='.wm select,.wm input[type=number]{background:#06121f;color:var(--tx);border:1px solid var(--ln2);padding:5px 8px;font:600 15px Rajdhani,sans-serif;max-width:100%}.wm label{display:block;margin:8px 0 2px;font:600 12px Rajdhani;letter-spacing:.14em;color:var(--mu)}.wm .res{font-size:15px;margin:8px 0;line-height:1.45}.wm .res .ok{color:var(--gr)}.wm .res .no{color:var(--rd)}.rowb{float:right}.rowb .btn{padding:2px 9px;font-size:12px;margin-left:4px}.pchips .chip b{margin-right:5px}';document.head.appendChild(st);})();
const UP={rifle:0.001,ammo:0.0005,missile:1.5,armor:5,uav:2,jet:40,heli:15,warship:500},UPC={air:45,sea:600,land:6};
const opts=(arr,sel)=>arr.map(([v,t])=>'<option value="'+v+'"'+(v===sel?' selected':'')+'>'+t+'</option>').join('');
const countryOpts=(pre,all)=>(all?'<option value="*">Tüm ülkeler</option>':'')+C.filter(c=>c.code!==W.player).sort((a,b)=>rel(W.player,b.code)-rel(W.player,a.code)).map(c=>'<option value="'+c.code+'"'+(c.code===pre?' selected':'')+'>'+c.name+' (%'+rel(W.player,c.code)+')</option>').join('');
const blocked=(a,b)=>W.emb[a+'>'+b]||W.emb[b+'>'+a]?'Ambargo var.':side2war(a,b)?'Savaş halindesiniz.':'';
const adjA=(c,n)=>(W.aadj&&W.aadj[c+'|'+n])||0;
function aidRel(code,v){const g=C[IDX[code]].gdp;return clamp(Math.round(2+6*Math.sqrt(v/(g*1000*0.002+1))),1,12);}
/* ---- güç yüzdesi ---- */
let _mx=null;function maxes(){if(!_mx)_mx={p:Math.max(...C.map(c=>power(c.code))),g:Math.max(...C.map(c=>c.gdp))};return _mx;}
function unionsOf(c){return Object.values(unions()).filter(u=>u.members.includes(c));}
function powChips(c){const mx=maxes(),e=C[IDX[c]];const u=unionsOf(c);
  return '<span class="chip"><b>ASKERİ GÜÇ</b>%'+Math.max(1,Math.round(power(c)/mx.p*100))+'</span><span class="chip"><b>EKONOMİK GÜÇ</b>%'+Math.max(1,Math.round(e.gdp/mx.g*100))+'</span><span class="chip am"><b>BİRLİK</b>'+(u.length?u.map(x=>x.name).join(', '):'yok')+'</span>';}
/* ---- yardım gönder ---- */
function aidSend(code){
  const goods=window.GCecon?GCecon.goods():[],arms=window.GCecon?GCecon.armsList():[];
  const m=gbox('<h3>YARDIM GÖNDER — '+nm(code).toUpperCase()+'</h3><label>TÜR</label><select id="at"><option value="cash">Para</option>'+(goods.length?'<option value="good">Hammadde</option>':'')+(arms.length?'<option value="arm">Silah</option>':'')+'</select><label>KALEM</label><select id="ai"></select><label>MİKTAR</label><input type="number" id="aq" min="0" step="any" value="100"><div class="res" id="ar"></div>',
   [['Gönder',m=>{const r=calc();if(!r.ok)return false;r.do();news(nm(W.player)+', '+nm(code)+'\'e yardım gönderdi ('+r.txt+').',4,[W.player,code],'agree');}],['Vazgeç']]);
  const t=m.querySelector('#at'),i=m.querySelector('#ai'),q=m.querySelector('#aq'),res=m.querySelector('#ar');
  function fill(){const k=t.value;i.innerHTML=k==='cash'?'<option value="0">Devlet kasası (mn $)</option>':k==='good'?opts(goods.map((g,j)=>[j,g.name+' — elde '+g.have.toFixed(2)+' '+g.du]),0):opts(arms.map((a,j)=>[j,a.name+' — elde '+fmtN(a.n)]),0);}
  function calc(){const k=t.value,idx=+i.value||0,n=+q.value||0;let v=0,ok=n>0,txt='',fn=()=>{},msg='';const bl=blocked(W.player,code);if(bl){ok=false;msg=bl;}
    if(k==='cash'){if(n>cashNow()){ok=false;msg='Kasada yeterli para yok.';}v=n;txt=mnS(n);fn=()=>cashAdd(-n);}
    else if(k==='good'){const g=goods[idx];if(!g||n>g.have){ok=false;msg='Stokta yeterli yok.';}else{v=n*g.unit;txt=n+' '+g.du+' '+g.name.toLowerCase();fn=()=>GCecon.goodTake(g.i,n);}}
    else{const a=arms[idx];if(!a||n>a.n){ok=false;msg='Envanterde yeterli yok.';}else{const u=UP[a.k]||UPC.land;v=n*u;txt=fmtN(n)+' '+a.name.toLowerCase();fn=()=>GCecon.armsAdd(a.k,-n);}}
    const dr=ok?aidRel(code,v):0;res.innerHTML=ok?'Yaklaşık değer: <b>'+mnS(v)+'</b><br><span class="ok">İlişkiye etkisi: +'+dr+'</span>':'<span class="no">'+msg+'</span>';
    return {ok,txt,do:()=>{fn();dRel(W.player,code,dr);}};}
  t.onchange=()=>{fill();calc();};i.onchange=calc;q.oninput=calc;fill();calc();
}
/* ---- yardım talep et ---- */
function aidReq(){
  const lines=[['para','Para (mn $)'],['rifle','Piyade tüfeği'],['ammo','Mühimmat ve bomba'],['missile','Füze'],['armor','Zırhlı araç ve tank'],['uav','İHA / SİHA'],['jet','Savaş ve eğitim uçağı'],['heli','Helikopter'],['warship','Savaş gemisi']];
  gbox('<h3>YARDIM TALEP ET</h3><label>NE İSTİYORSUN</label><select id="rk">'+opts(lines,'para')+'</select><label>MİKTAR (toplam)</label><input type="number" id="rq" min="1" value="500"><label>KİMDEN</label><select id="rc">'+countryOpts(sel!==W.player?sel:null,true)+'</select><div class="res">Ülkeler gücüne ve seninle ilişkine göre kabul ya da reddeder. Veren ülkelerle ilişkin güçlenir.</div>',
   [['Talebi gönder',m=>{const k=m.querySelector('#rk').value,q=+m.querySelector('#rq').value||0,c=m.querySelector('#rc').value;if(q<=0)return false;aidResolve(k,q,c);return false;}],['Vazgeç']]);
}
function aidResolve(k,q,c){
  const me=W.player,targets=c==='*'?C.filter(x=>x.code!==me):[C[IDX[c]]];let got=0,givers=[],refuse=0;
  const wsum=targets.reduce((a,x)=>a+x.gdp,0);
  for(const t of targets){if(blocked(me,t.code)){refuse++;continue;}const r=rel(me,t.code),p=clamp((r-45)/55,0,0.85)*(c==='*'?0.6:1);if(rnd()>=p){refuse++;continue;}
    const cap=k==='para'?t.gdp*1000*0.003:Math.max(1,t.gdp*(UP[k]?0.4/UP[k]:1)*0.05);
    const share=c==='*'?q*t.gdp/wsum*2:q;let g=Math.min(share,cap)*(0.6+0.4*rnd());if(g<=0)continue;
    if(k==='para'){g=Math.round(g);cashAdd(g);got+=g;}else{g=Math.floor(g);if(g<1)continue;GCecon.armsAdd(k,g);got+=g;}
    givers.push(t.code);dRel(me,t.code,k==='para'?aidRel(t.code,g):clamp(2+Math.round(g*(UP[k]||5)/500),2,8));}
  const nmk=k==='para'?'':(GCecon.LINEN[k]||k).toLowerCase();
  const txt=givers.length?'<span class="ok">'+givers.length+' ülke yardım etti</span>: toplam <b>'+(k==='para'?mnS(got):fmtN(got)+' '+nmk)+'</b>. '+(givers.length<=6?givers.map(nm).join(', ')+'.':'')+'<br>'+refuse+' ülke reddetti.':'<span class="no">Hiçbir ülke yardım etmedi.</span>';
  if(givers.length)news(nm(me)+' yardım talep etti; '+givers.length+' ülke yanıt verdi.',4,[me].concat(givers.slice(0,2)),'agree');
  gbox('<h3>YARDIM TALEBİ SONUCU</h3><div class="res">'+txt+'</div>',[['Tamam']]);
}
/* ---- silah ticareti ---- */
function armBuy(code,sub,idx){
  const c=C[IDX[code]],it=c.arms[sub][idx],have=it[1]+adjA(code,it[0]),u=UPC[sub],cap=Math.max(1,Math.floor(have*0.15));
  gbox('<h3>SİLAH ALIM TALEBİ — '+nm(code).toUpperCase()+'</h3><div class="res">'+it[0]+' · ülkede yaklaşık '+fmtN(have)+' adet. Tahmini birim fiyat '+mnS(u)+'. Talebin doğrudan satın alma değildir: ülke kabul etmeyebilir ya da daha azını verebilir.</div><label>İSTENEN ADET</label><input type="number" id="bq" min="1" value="'+Math.min(cap,10)+'"><div class="res" id="bt"></div>',
   [['Talep gönder',m=>{const q=Math.max(1,Math.floor(+m.querySelector('#bq').value||1)),bl=blocked(W.player,code),r=rel(W.player,code);
     if(q*u>cashNow()){m.querySelector('#bt').innerHTML='<span class="no">Kasada yeterli para yok.</span>';return false;}
     let msg='';
     if(bl){msg=bl;}else if(r<50)msg=nm(code)+' ilişkiler yeterince iyi olmadığı için silah satmayı reddetti.';
     else if(rnd()>clamp((r-45)/50,0.05,0.9))msg=nm(code)+' talebi reddetti: "stratejik envanterimizi satmıyoruz".';
     if(msg){dRel(W.player,code,-1);notify(msg,[code]);news(nm(code)+', '+nm(W.player)+'\'in silah alım talebini reddetti.',3,[W.player,code],'dip');gbox('<h3>TALEP REDDEDİLDİ</h3><div class="res no">'+msg+'</div>',[['Tamam']]);return false;}
     const g=Math.min(q,cap);cashAdd(-g*u);W.aadj=W.aadj||{};W.aadj[code+'|'+it[0]]=(W.aadj[code+'|'+it[0]]||0)-g;GCecon.armsAdd('x:'+it[0],g);dRel(W.player,code,2);
     const tx=nm(code)+' talebi kabul etti: '+g+' adet '+it[0]+' ('+mnS(g*u)+')'+(g<q?' — istediğinden az verdi':'')+'.';news(tx,4,[W.player,code],'agree');notify(tx,[code]);gbox('<h3>TALEP KABUL EDİLDİ</h3><div class="res ok">'+tx+'</div>',[['Tamam']]);return false;}],['Vazgeç']]);
}
function armSell(code){
  const arms=GCecon.armsList();if(!arms.length)return gbox('<h3>SİLAH SATIŞI</h3><div class="res">Satacak silah stoğun yok. FABRİKALAR sekmesinde silah üretimi yap.</div>',[['Tamam']]);
  gbox('<h3>SİLAH SATIŞ TEKLİFİ — '+nm(code).toUpperCase()+'</h3><label>KALEM</label><select id="sk">'+opts(arms.map((a,j)=>[j,a.name+' — elde '+fmtN(a.n)]),0)+'</select><label>ADET</label><input type="number" id="sq" min="1" value="10"><div class="res">Ülke teklifi kabul etmeyebilir. Kabul ederse tahmini piyasa fiyatını öder.</div>',
   [['Teklif gönder',m=>{const a=arms[+m.querySelector('#sk').value],q=Math.floor(+m.querySelector('#sq').value||0);if(q<1||q>a.n)return false;const bl=blocked(W.player,code),r=rel(W.player,code);
     let msg='';if(bl)msg=bl;else if(r<40||rnd()>clamp((r-30)/55,0.05,0.9))msg=nm(code)+' teklifi reddetti.';
     if(msg){dRel(W.player,code,-1);gbox('<h3>TEKLİF REDDEDİLDİ</h3><div class="res no">'+msg+'</div>',[['Tamam']]);return false;}
     const u=(UP[a.k]||UPC.land)*0.9,v=q*u;GCecon.armsAdd(a.k,-q);cashAdd(v);dRel(W.player,code,1);const tx=nm(code)+' teklifi kabul etti: '+q+' adet '+a.name.toLowerCase()+' → '+mnS(v)+'.';news(tx,3,[W.player,code],'agree');gbox('<h3>TEKLİF KABUL EDİLDİ</h3><div class="res ok">'+tx+'</div>',[['Tamam']]);return false;}],['Vazgeç']]);
}
function armRows(arr,mx,code,sub){const me=W.player;
  let h=arr.map((x,idx)=>{const n=x[1]+adjA(code,x[0]);return '<div class="wa"><span>'+x[0]+'</span>'+bar(n,mx,'var(--am)')+'<b>'+fmtN(n)+'</b>'+(code!==me?'<span class="rowb" style="width:auto"><button class="btn ghost" data-a2="abuy|'+code+'|'+sub+'|'+idx+'">ALIM TALEBİ</button></span>':'')+'</div>';}).join('');
  if(code===me&&window.GCecon){const xa=GCecon.xa();const ks=Object.keys(xa).filter(k=>xa[k]>=1);if(ks.length)h+='<h4 style="margin-top:14px">SATIN ALINAN / ALINAN YARDIM</h4>'+ks.map(k=>'<div class="wa"><span>'+k+'</span><b>'+fmtN(xa[k])+'</b></div>').join('');}
  return h;}
/* ---- borç iste ---- */
function loanAsk(pre){
  gbox('<h3>BORÇ İSTE</h3><label>ÜLKE</label><select id="lc">'+countryOpts(pre&&pre!==W.player?pre:null,false)+'</select><label>MİKTAR (mlr $)</label><input type="number" id="lq" min="0.1" step="0.1" value="5"><div class="res">Ülke; gücüne ve seninle ilişkine göre kabul ya da reddeder. Kabul ederse faiz şartları teklif edilir ve pazarlık yapabilirsin.</div>',
   [['Talep gönder',m=>{const code=m.querySelector('#lc').value,amt=+m.querySelector('#lq').value||0;if(amt<=0)return false;loanEval(code,amt);return false;}],['Vazgeç']]);
}
function loanEval(code,amt){
  const me=W.player,c=C[IDX[code]],r=rel(me,code),bl=blocked(me,code);let msg='';
  if(bl)msg=bl;else if(r<35)msg=nm(code)+' ilişkilerin kötü olduğu için borç vermeyi reddetti.';
  const cap=c.gdp*0.02+c.res*0.05;
  if(!msg&&cap<0.2)msg=nm(code)+'\'in borç verecek kadar kaynağı yok.';
  if(!msg&&rnd()>clamp((r-25)/60+0.15,0.05,0.95))msg=nm(code)+' talebi değerlendirdi ve reddetti.';
  if(msg){dRel(me,code,-1);notify(msg,[code]);return gbox('<h3>BORÇ TALEBİ REDDEDİLDİ</h3><div class="res no">'+msg+'</div>',[['Tamam']]);}
  const give=Math.min(amt,cap),cc=C[IDX[me]];let rate=clamp(0.025+(70-r)/100*0.07+cc.pdebt/3000,0.015,0.18),round=0;
  const offer=()=>gbox('<h3>BORÇ TEKLİFİ — '+nm(code).toUpperCase()+'</h3><div class="res"><b>'+nm(code)+'</b> sana <b>'+usd(give)+'</b> borç verebilir'+(give<amt?' (istediğinden az: gücü yetmiyor)':'')+'.<br>Yıllık faiz: <b>%'+(rate*100).toFixed(2)+'</b> · ilişki %'+r+'<br>Yıllık faiz yükü: '+mnS(give*1000*rate)+'</div>',
    [['Kabul et',()=>{const pay=(drate(me,code)-0.01);const old=dvOwed(me,code);W.dadj=W.dadj||{};W.drate=W.drate||{};const nr=((old*(0.01+pay)+give*rate)/(old+give))-0.01;W.dadj[me+'>'+code]=(W.dadj[me+'>'+code]||0)+give;W.drate[me+'>'+code]=nr;cashAdd(give*1000);dRel(me,code,2);news(nm(code)+', '+nm(me)+'\'e '+usd(give)+' borç verdi (faiz %'+(rate*100).toFixed(1)+').',5,[me,code],'agree');}],
     ['Pazarlık yap',()=>{round++;const p=clamp(0.62-0.12*round+(r-50)/200,0.08,0.85);if(rnd()<p){rate=Math.max(0.01,rate-0.005);setTimeout(offer,0);return true;}
       if(rnd()<0.4){dRel(me,code,-1);setTimeout(()=>gbox('<h3>TEKLİF GERİ ÇEKİLDİ</h3><div class="res no">'+nm(code)+' pazarlığı kabul etmedi ve teklifini geri çekti.</div>',[['Tamam']]),0);return true;}
       rate+=0.0025;setTimeout(()=>{offer();},0);return true;}],['Vazgeç']]);
  offer();
}
const dvOwed=(a,b)=>{const x=creditors(a).find(z=>z[0]===b);return x?x[1]:0;};
/* ---- birlikler ---- */
function unions(){
  if(!W.un){W.un={};const nmB={NATO:'NATO',EU:'Avrupa Birliği',ASEAN:'ASEAN',ARAB:'Arap Birliği',GCC:'Körfez İşbirliği Konseyi',AFR:'Afrika Birliği',CSTO:'CSTO',BRICS:'BRICS',MERC:'MERCOSUR'};
    for(const k in WD.blocs){if(!nmB[k])continue;const mem=WD.blocs[k].filter(x=>IDX[x]!=null);if(mem.length<3)continue;W.un[k]={id:k,name:nmB[k],founder:null,members:mem.slice(),cash:mem.length*40,arms:{},armsV:mem.length*150,req:0,pl:{}};}
    W.unid=1;W.inv=W.inv||[];}
  return W.un;
}
function unionCreate(){
  gbox('<h3>BİRLİK OLUŞTUR</h3><label>BİRLİĞİN ADI</label><input type="text" id="un" maxlength="28" style="width:100%;background:#06121f;color:var(--tx);border:1px solid var(--ln2);padding:6px;font:600 16px Rajdhani" value="'+nm(W.player)+' Dayanışma Birliği"><label>ÜYE BAŞINA YILLIK AİDAT (mn $)</label><input type="number" id="ur" min="0" value="100"><div class="res">Kurduktan sonra birlik sayfasından ülkeleri davet edersin. Aidatlar ve yardımlar birlik kasasında birikir.</div>',
   [['Oluştur',m=>{const name=(m.querySelector('#un').value||'').trim()||'Yeni Birlik',req=Math.max(0,+m.querySelector('#ur').value||0);const id='U'+(W.unid++);unions()[id]={id,name,founder:W.player,members:[W.player],cash:0,arms:{},armsV:0,req,pl:{}};news(nm(W.player)+', "'+name+'" adlı birliği kurdu.',6,[W.player],'agree');scr='union';}],['Vazgeç']]);
}
function unionInvite(uid,code){
  const u=unions()[uid],me=W.player;if(!u||u.members.includes(code))return;const r=rel(me,code),bl=blocked(me,code);
  const rivals=unionsOf(code).filter(x=>x.members.some(y=>rel(y,me)<30)).length;
  let ok=!bl&&r>=55&&!rivals&&rnd()<clamp((r-40)/45,0.05,0.9);
  if(ok){u.members.push(code);dRel(me,code,3);const tx=nm(code)+' "'+u.name+'" birliğine katıldı.';news(tx,5,[me,code],'agree');notify(tx,[code]);gbox('<h3>DAVET KABUL EDİLDİ</h3><div class="res ok">'+tx+'</div>',[['Tamam']]);}
  else{dRel(me,code,-1);const tx=nm(code)+' "'+u.name+'" birliğine katılma davetini reddetti.';news(tx,3,[me,code],'dip');notify(tx,[code]);gbox('<h3>DAVET REDDEDİLDİ</h3><div class="res no">'+tx+'</div>',[['Tamam']]);}
}
function inviteModal(pre){
  const mine=Object.values(unions()).filter(u=>u.founder===W.player);
  if(!mine.length)return gbox('<h3>BİRLİĞE DAVET</h3><div class="res">Henüz kendi birliğin yok. BİRLİK sayfasından birlik oluştur.</div>',[['Tamam']]);
  gbox('<h3>BİRLİĞE DAVET ET</h3><label>BİRLİK</label><select id="iu">'+opts(mine.map(u=>[u.id,u.name]),mine[0].id)+'</select><label>ÜLKE</label><select id="ic">'+countryOpts(pre&&pre!==W.player?pre:null,false)+'</select>',
   [['Davet gönder',m=>{unionInvite(m.querySelector('#iu').value,m.querySelector('#ic').value);return false;}],['Vazgeç']]);
}
function pledgeModal(uid){
  const u=unions()[uid],me=W.player,arms=GCecon.armsList(),p=u.pl[me]||{cash:0,k:'',q:0};
  gbox('<h3>YILLIK YARDIM — '+u.name.toUpperCase()+'</h3><div class="res">Üye başına zorunlu aidat: <b>'+mnS(u.req)+'</b> / yıl. Ek olarak her yıl yapacağın yardımı belirle (aylık kesilir).</div><label>EK PARA (mn $ / yıl)</label><input type="number" id="pc" min="0" value="'+p.cash+'"><label>SİLAH</label><select id="pk"><option value="">Silah yok</option>'+opts(arms.map(a=>[a.k,a.name]),p.k)+'</select><label>SİLAH ADEDİ / YIL</label><input type="number" id="pq" min="0" value="'+p.q+'">',
   [['Kaydet',m=>{u.pl[me]={cash:Math.max(0,+m.querySelector('#pc').value||0),k:m.querySelector('#pk').value,q:Math.max(0,Math.floor(+m.querySelector('#pq').value||0))};}],['Vazgeç']],1);
}
function unionScr(){
  const me=W.player,all=Object.values(unions()),mine=all.filter(u=>u.members.includes(me));
  let h='<div class="wnh"><h3>BİRLİKLER</h3><button class="btn ghost" data-u="create">+ Birlik oluştur</button></div>';
  if(W.inv&&W.inv.length)h+='<p class="wnote">Bekleyen davet: '+W.inv.map(i=>unions()[i.u]?unions()[i.u].name:'').join(', ')+'</p>';
  if(!mine.length)h+='<p class="wnote">Hiçbir birliğe üye değilsin. Kendi birliğini kurabilir ya da gelen davetleri kabul edebilirsin.</p>';
  const card=u=>{const founder=u.founder===me;
    return '<div class="ww"><div class="wwh"><b>'+u.name.toUpperCase()+'</b><em>'+u.members.length+' üye'+(founder?' · kurucu sensin':'')+'</em></div><div class="wgrid" style="margin:10px 0"><div class="wk"><small>BİRLİK KASASI (PARA)</small><b>'+mnS(u.cash)+'</b></div><div class="wk"><small>BİRİKEN SİLAH (DEĞER)</small><b>'+mnS(u.armsV)+'</b></div><div class="wk"><small>ÜYE AİDATI / YIL</small><b>'+mnS(u.req)+'</b></div></div>'
      +(Object.keys(u.arms).length?'<div class="wnote">Silah stoğu: '+Object.entries(u.arms).map(([k,v])=>fmtN(v)+' '+k).join(' · ')+'</div>':'')
      +'<div class="wf" style="flex-wrap:wrap;gap:6px;margin:8px 0">'+u.members.map(x=>'<span class="nf" data-nc="'+x+'" title="'+nm(x)+'">'+fl(x)+'</span>').join('')+'</div>'
      +(u.members.includes(me)?'<div class="wact" style="margin-top:6px"><button class="btn ghost" data-u="pledge|'+u.id+'">Yıllık yardımı belirle</button>'+(founder?'<button class="btn ghost" data-u="inv|'+u.id+'">Ülke davet et</button><button class="btn ghost rd" data-u="close|'+u.id+'">Birliği kapat</button>':'')+'<button class="btn ghost rd" data-u="leave|'+u.id+'">Birlikten ayrıl</button></div>':'')+'</div>';};
  h+=mine.map(card).join('');
  const others=all.filter(u=>!u.members.includes(me));
  if(others.length)h+='<h4 style="margin-top:16px">DİĞER BİRLİKLER</h4>'+others.map(card).join('');
  return h;
}
function unionBind(m){
  m.querySelectorAll('[data-u]').forEach(b=>b.onclick=()=>{const [a,id]=b.dataset.u.split('|'),u=id?unions()[id]:null,me=W.player;
    if(a==='create')unionCreate();else if(a==='pledge')pledgeModal(id);else if(a==='inv')inviteModal();
    else if(a==='leave'){u.members=u.members.filter(x=>x!==me);if(!u.members.length)delete W.un[id];else if(u.founder===me)u.founder=u.members[0];news(nm(me)+', "'+u.name+'" birliğinden ayrıldı.',5,[me],'dip');render();}
    else if(a==='close'){gbox('<h3>BİRLİĞİ KAPAT</h3><div class="res">Kasadaki para üyelere dağıtılmaz, birlik dağılır. Emin misin?</div>',[['Kapat',()=>{delete W.un[id];news(nm(me)+', "'+u.name+'" birliğini feshetti.',5,[me],'dip');}],['Vazgeç']]);}});
}
function diploStep(){
  if(!W.un)unions();const me=W.player;
  if(W.day%30!==0)return;
  for(const u of Object.values(W.un)){
    for(const x of u.members){if(x===me){const p=u.pl&&u.pl[me]||{cash:0,q:0},due=u.req/12+(p.cash||0)/12;if(due>0){const pay=Math.min(due,Math.max(0,cashNow()));cashAdd(-pay);u.cash+=pay;if(pay<due*0.99)notify('Birlik aidatı tam ödenemedi: kasa yetersiz.');}
        if(p.k&&p.q>0){const arms=GCecon.armsList().find(a=>a.k===p.k),q=Math.min(Math.ceil(p.q/12),arms?arms.n:0);if(q>0){GCecon.armsAdd(p.k,-q);const nmk=arms.name;u.arms[nmk]=(u.arms[nmk]||0)+q;u.armsV+=q*(UP[p.k]||UPC.land);}}}
      else{const c=C[IDX[x]];u.cash+=Math.max(u.req/12,c.gdp*1000*0.00015/12);u.armsV+=c.gdp*1000*0.0001/12;}}
    if(W.day%360===0&&u.members.includes(me))for(const x of u.members)if(x!==me)dRel(me,x,1);
  }
  // davetler
  W.inv=(W.inv||[]).filter(i=>W.day-i.day<90);
  if(rnd()<0.3&&!window.GCgame_busy){const cand=Object.values(W.un).filter(u=>!u.members.includes(me)&&!W.inv.some(i=>i.u===u.id)&&u.members.length>2);
    for(const u of cand.sort(()=>rnd()-0.5)){const avg=u.members.reduce((a,x)=>a+rel(me,x),0)/u.members.length;if(avg>=58&&!u.members.some(x=>blocked(me,x))){W.inv.push({u:u.id,day:W.day});
      const tx=u.name+' seni birliğe katılmaya davet ediyor.';news(tx,6,[me].concat(u.members.slice(0,2)),'agree');notify(tx);
      alertBox('BİRLİK DAVETİ','<b>'+u.name+'</b> ('+u.members.length+' üye) seni birliğe davet ediyor. Katılırsan birlik kasasına aidat ödemen gerekebilir.',[['Katıl',()=>{u.members.push(me);W.inv=W.inv.filter(i=>i.u!==u.id);for(const x of u.members.slice(0,6))dRel(me,x,2);news(nm(me)+', '+u.name+' birliğine katıldı.',6,[me],'agree');}],['Reddet',()=>{W.inv=W.inv.filter(i=>i.u!==u.id);dRel(me,u.members[0],-1);}]]);break;}}}
}

/* ---- dış API ---- */
window.GCworld={
  open(player){if(!W||(player&&W.player!==player)){const s=load();W=(s&&s.player===player)?s:newState(player);}sel=W.player;scr='country';tab='genel';$('wc').style.display='flex';applyPatch();render();},
  close(){$('wc').style.display='none';},
  addKills(warId,kills,deaths){const w=W&&W.wars.find(x=>x.id===warId&&!x.end);if(!w)return;const s=side(w,W.player);if(!s)return;w.kills[s]+=kills;w.kills[s==='a'?'b':'a']+=deaths;},
  msg(t,h){alertBox(t,h,[['Tamam',()=>{}]]);},
  has(c){return IDX[c]!=null;},
  timeUp(id,k,d){const w=W&&W.wars.find(x=>x.id===id&&!x.end);if(!w)return;const s=side(w,W.player);if(s){w.kills[s]+=k;w.kills[s==='a'?'b':'a']+=d;w.pa+=w.kills.a*2;w.pb+=w.kills.b*2;w.kills={a:0,b:0};}endWar(w,'süre doldu');},
  state(){return W;},reset(){try{localStorage.removeItem('gcworld');}catch(e){}W=null;},
  _i:{C,IDX,W:()=>W,rel,dRel,news,nm,fl,usd,fmtN,TRU,clamp,bar,side2war,render:()=>render(),alertBox,notify,debtFlows},
  _debug:{creditors,owedBy,stepDay,declareWar,embargo,rel,ultimatum,offerCeasefire,endWar,C,IDX,power,creditors,owedBy,agree}
};
setInterval(()=>{if(W&&W.auto&&$('wc').style.display!=='none'){stepDay();render();}},6000);
$('wq').addEventListener('input',e=>{q=e.target.value;list();});
})();
