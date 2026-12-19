// SPDX-License-Identifier: GPL-3.0-only
// UI timelines run at 22050. Stored positions always count native frames.
import {makeSong,imaEncode,normalize,SIZE,HEAD} from './bank.js';
import {mergedChops} from './audio-assembly.js';
import {songChops} from './editing.js';
export const rates=[22050,16537.5,11025,16000,8000,33075];
export const rateOf=(c,base=22050)=>c?.rateId ? rates[c.rateId] : base===16537?16537.5:base;
export function rateMenu(value,mp3=false){
 const select=document.createElement('select');
 if(mp3)select.add(new Option('MP3 · 22.050 kHz','0'));
 for(const hz of [33075,22050,16537,11025])select.add(new Option((hz/1000).toFixed(3)+' kHz · IMA',String(hz)));
 select.value=String(value??(mp3?0:22050));return select;
}
// Hann-windowed lowpass at 85% of the lower Nyquist. Cache polyphase kernels.
export function convert(pcm,from,to){
 if(from===to)return pcm;
 if((from!==44100&&!rates.includes(from))||(to!==44100&&!rates.includes(to)))throw Error('Unsupported source or target rate');
 const n=Math.round(pcm.length*to/from),out=new Float32Array(n);
 const kernels=new Map(),cut=.85*Math.min(1,to/from);
 for(let i=0;i<n;i++){
  const pos=i*from/to,at=Math.floor(pos),phase=Math.round((pos-at)*2048);
  let h=kernels.get(phase);
  if(!h){
   h=new Float64Array(32);let sum=0;
   for(let k=0;k<32;k++){
    const x=k-15-phase/2048,t=Math.PI*x;
    h[k]=(x?Math.sin(cut*t)/t:cut)*(.5-.5*Math.cos(2*Math.PI*k/31));sum+=h[k];
   }
   for(let k=0;k<32;k++)h[k]/=sum;
   kernels.set(phase,h);
  }
  let v=0;
  for(let k=0;k<32;k++)v+=h[k]*pcm[Math.min(pcm.length-1,Math.max(0,at+k-15))];
  out[i]=Math.max(-1,Math.min(1,v));
 }
 return out;
}
export function storedPad(pcm,hz,wide){
 const rate=rateOf(null,hz),converted=rate===33075&&wide?convert(wide,44100,rate):convert(pcm,22050,rate);
 if(converted.length<2)throw Error('Hit is too short at this rate');
 return {encoded:imaEncode(normalize(converted)),count:converted.length,rate:Math.round(rate*65536/44100)};
}
export function imaSong(pcm,name,hz=22050){
 const samples=Int16Array.from(pcm,x=>Math.max(-32768,Math.min(32767,Math.round(x*32767))));
 return makeSong(samples,{data:imaEncode(samples),frames:0,skip:0,rate:Math.floor(hz)},name);
}
export function packClips(pcm,segments,clips,start,name){
 let total=0;const pieces=[],sections=[];
 for(const [i,segment] of segments.entries()){
  const a=Math.max(0,segment.a-start),b=Math.min(pcm.length,segment.b-start);
  if(b<=a)continue;
  const hz=rateOf(null,clips[i].storageHz||22050),id=rates.indexOf(hz);
  let piece;
  const clip=clips[i];
  if(hz===33075 && clip.wide){
   // Trim the high-bandwidth source using the timeline coordinates, never
   // encode a 33 kHz clip from the 22 kHz editing proxy.
   const sourceHz=clip.wideHz||44100, scale=sourceHz/22050;
   const base=Math.round((clip.start||0)*22050),lo=base+a+start-segment.a;
   const raw=clip.wide.slice(Math.round(lo*scale),Math.round((lo+b-a)*scale));
   const gain=10**((clip.gainDb??0)/20),edge=Math.min(Math.round((clip.fadeMs??0)*sourceHz/1000),Math.floor((segment.b-segment.a)*scale/2));
   for(let j=0;j<raw.length;j++){
    const at=Math.round((lo-base)*scale)+j;
    const ramp=edge?Math.max(0,Math.min(1,at/edge,((segment.b-segment.a)*scale-1-at)/edge)):1;
    raw[j]=Math.max(-1,Math.min(1,raw[j]*gain*ramp));
   }
   piece=convert(raw,sourceHz,hz);
  }else piece=convert(pcm.subarray(a,b),22050,hz);
  if(piece.length<64)throw Error('Keep at least 64 stored samples per clip. Adjust the trim or rate.');
  if(total+piece.length>(SIZE-HEAD)*2)throw Error('Selected rates exceed the CROW sample pool.');
  sections.push({a:total,b:total+piece.length,pitch:0,flags:0,rateId:id});
  pieces.push(piece);total+=piece.length;
 }
 if(!total||sections.length>32)throw Error('Choose 1–32 clips for a mixed-rate song.');
 const native=new Float32Array(total);
 pieces.forEach((piece,i)=>native.set(piece,sections[i].a));
 const uniform=sections.every(c=>c.rateId===sections[0].rateId);
 const encoded=imaSong(native,name,uniform?rates[sections[0].rateId]:22050);
 if(uniform)for(const c of sections)c.rateId=0;
 const layout=sections.length===1?sections:mergedChops(sections,songChops(encoded,1)).map(c=>({...c,rateId:sections.find(s=>c.a>=s.a&&c.b<=s.b).rateId}));
 return {encoded,layout};
}
// Reconstruct the physical recording once. Duplicate pads and overlapping
// slices must never duplicate the underlying timeline.
export function sourcePieces(audio,chops){
 const pieces=[];let end=0;
 const add=(a,b,hz)=>{
  if(b<=a)return;
  const last=pieces.at(-1);
  if(last?.hz===hz)last.b=b;else pieces.push({a,b,hz});
 };
 for(const c of [...chops].filter(c=>!c.empty&&c.rateId).sort((x,y)=>x.a-y.a)){
  if(c.a>end)add(end,c.a,rateOf(null,audio.rate));
  add(Math.max(end,c.a),c.b,rateOf(c));end=Math.max(end,c.b);
 }
 add(end,audio.pcm.length,rateOf(null,audio.rate));
 return pieces.map(({a,b,hz})=>({pcm:convert(audio.pcm.subarray(a,b),hz,22050),wide:hz===33075?audio.pcm.subarray(a,b):undefined,wideHz:hz,storageHz:Math.floor(hz)}));
}
