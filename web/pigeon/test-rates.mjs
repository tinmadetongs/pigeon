// SPDX-License-Identifier: GPL-3.0-only
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {packClips,sourcePieces,storedPad} from './rates.js';
import {component,imaDecode,replaceKit,encodedPad,inspect} from './bank.js';
import {saveChops,songChops} from './editing.js';
import {Device} from './device.js';
const clips=[11025,16537,22050,33075].map(storageHz=>({storageHz})),segments=clips.map((_,i)=>({a:i*44100,b:(i+1)*44100}));
const pcm=new Float32Array(176400);for(let i=0;i<pcm.length;i+=1000)pcm[i]=.2;
// The editing proxy has no 12.5 kHz content. Only a native wide source
// can deliver this calibration signal through the higher-rate encoder.
clips[3].wide=Float32Array.from({length:88200},(_,i)=>.4*Math.sin(2*Math.PI*12500*i/44100));
const {encoded,layout}=packClips(pcm,segments,clips,0,'MIXED');
assert.deepEqual(layout.slice(0,4).map(c=>c.b-c.a),[22050,33075,44100,66150]);
layout[0].bus=6;
const image=saveChops(encoded,1,layout),c=songChops(image,1),s=component(image,1);
assert.ok(Math.abs(inspect(image).songs[0].seconds-8)<0.0001);
assert.equal(c[0].bus,6);assert.deepEqual(c.slice(0,4).map(x=>x.rateId||0),[2,1,0,5]);
for(const cut of c)assert.equal(cut.rateId||0,c[cut.a<22050?0:cut.a<55125?1:cut.a<99225?2:3].rateId||0);
assert.deepEqual(sourcePieces({pcm:imaDecode(s.song,s.h[6]),rate:22050},c).map(x=>x.pcm.length),[44100,44100,44100,44100]);
let bank=replaceKit(image,clips.map(x=>storedPad(pcm.subarray(0,44100),x.storageHz,x.wide)));
bank=replaceKit(bank,[0,1,2,3].map(i=>encodedPad(bank,i)));
assert.deepEqual([0,1,2,3].map(i=>encodedPad(bank,i).rate),[16384,24576,32768,49152]);
const native=imaDecode(s.song,s.h[6]).subarray(c[3].a);
const projection=native.reduce((sum,x,i)=>sum+x*Math.sin(2*Math.PI*12500*i/33075),0)*2/native.length;
assert.ok(projection>.2,"wide source lost its upper frequencies");
console.log("Decoded loader 12.5 kHz amplitude",projection);
const calls=[],old=new Device(async([cmd])=>{calls.push(cmd);return cmd===90?[75,3,0,64,29,0,32,0,0,3]:[75,5,63]});
await assert.rejects(old.writeBank(bank),/Mixed-rate/);assert.deepEqual(calls,[90,98]);
fs.mkdirSync(new URL('../../build/ko-fixtures/',import.meta.url),{recursive:true});
fs.writeFileSync(new URL('../../build/ko-fixtures/rates.kob',import.meta.url),bank);
console.log('Mixed clip lengths, storage, slicing, bus 6, pads, old-device guard and preview duration passed');
