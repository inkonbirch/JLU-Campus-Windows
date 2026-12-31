const fs=require('fs'),L=require('lucide'),sharp=require('sharp');
const names='Settings Sunrise MoonStar Plug Eye EyeOff Power UserRound LockKeyhole EthernetPort Globe Monitor PanelBottom Info Copy CircleHelp AppWindow Sun ChevronDown ChevronRight X ArrowLeft Check Wifi Heart RefreshCw ExternalLink'.split(' ');
function ico(buffers,sizes){
 const b=Buffer.alloc(6+16*sizes.length);b[2]=1;b[4]=sizes.length;
 let pos=b.length;
 buffers.forEach((buf,i)=>{const j=6+i*16;b[j]=b[j+1]=sizes[i]%256;b[j+4]=1;b[j+6]=32;b.writeUInt32LE(buf.length,j+8);b.writeUInt32LE(pos,j+12);pos+=buf.length});
 return Buffer.concat([b,...buffers])
}
(async()=>{
let parts=[];
const colors=['#192531','#536373','#006abe','#ffffff','#f1f4fb','#b7c4d3','#83cdfd','#0b2338'];
for(let j=0;j<colors.length;j++)for(let i=0;i<names.length;i++){
 const svg='<svg width="64" height="64" viewBox="0 0 24 24" fill="none" stroke="'+colors[j]+'" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round">'+L[names[i]].map(([t,a])=>'<'+t+' '+Object.entries(a).map(([k,v])=>k+'="'+v+'"').join(' ')+'/>').join('')+'</svg>';
 parts.push({input:Buffer.from(svg),left:i*64,top:j*64});
}
await sharp({create:{width:names.length*64,height:512,channels:4,background:'#00000000'}}).composite(parts).png().toFile('symbols.png');
fs.writeFileSync('icons.h','#pragma once\nnamespace glyph {enum Icon {'+names.join(',')+'};}\n');
let sizes=[16,20,24,32,40,48,64,128,256];
let a=await Promise.all(sizes.map(n=>sharp('icon.png').resize(n,n).png().toBuffer()));
fs.writeFileSync('JLU.ico',ico(a,sizes));
for(let k=0;k<6;k++){
 const c=k<3?'#16191b':'#ffffff', m=k%3, slash='<path d="M3 3L19 19" stroke-linecap="round" fill="none" ';
 const fig='<path fill-rule="evenodd" d="M2.4 7.15L10.25 3.12Q11 2.73 11.75 3.12L19.6 7.15Q21 8.95 19.15 8.95H2.85Q1 8.95 2.4 7.15ZM9.78 6.35a1.22 1.22 0 1 0 2.44 0a1.22 1.22 0 1 0-2.44 0Z"/><path stroke="'+c+'" stroke-width="2" stroke-linecap="round" d="M3 18h16'+(m==1?'':'M5 11v4m4-4v4m4-4v4m4-4v4')+'"/>'+(m==1?'<circle cx="6" cy="13" r="1.5"/><circle cx="11" cy="13" r="1.5"/><circle cx="16" cy="13" r="1.5"/>':'');
 let images=await Promise.all(sizes.slice(0,7).map(n=>sharp(Buffer.from('<svg width="'+n+'" height="'+n+'" viewBox="0 0 22 22" xmlns="http://www.w3.org/2000/svg" fill="'+c+'"><defs><mask id="hole"><rect width="22" height="22" fill="white"/>'+slash+'stroke="black" stroke-width="4"/></mask></defs>'+(m==0?'<g mask="url(#hole)">'+fig+'</g>'+slash+'stroke="'+c+'" stroke-width="1.95"/>':fig)+'</svg>')).png().toBuffer()));
 fs.writeFileSync('tray'+k+'.ico',ico(images,sizes.slice(0,7)));
}
})();
