import sharp from 'sharp';
import fs from 'fs';
const ents=JSON.parse(fs.readFileSync('/tmp/cc/entities.json','utf8'));
const codes=[...new Set([...ents.map(e=>e.code),...ents.flatMap(e=>e.members||[]),'AET'])];
const out={};
for(const c of codes){
  const lc=c.toLowerCase();
  let p='/tmp/cc/node_modules/flag-icons/flags/4x3/'+lc+'.svg';
  if(!fs.existsSync(p))p='/tmp/cc/gen/'+lc+'.svg';
  const svg=fs.readFileSync(p);
  const th=await sharp(svg,{density:300}).resize(80,60,{fit:'fill'}).webp({quality:78,effort:4}).toBuffer();
  const he=await sharp(svg,{density:300}).resize(320,240,{fit:'fill'}).webp({quality:80,effort:4}).toBuffer();
  const pn=await sharp(svg,{density:300}).resize(128,96,{fit:'fill'}).png({compressionLevel:9,palette:true,quality:85}).toBuffer();
  fs.writeFileSync('/tmp/cc/out/png/'+c+'.png',pn);
  out[c]={t:'data:image/webp;base64,'+th.toString('base64'),h:'data:image/webp;base64,'+he.toString('base64')};
}
fs.writeFileSync('/tmp/cc/out/flags_data.js','window.GC_FLAGS='+JSON.stringify(out)+';');
console.log(codes.length);
