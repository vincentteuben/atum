import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {Script} from "node:vm";
import {webcrypto,createHash} from "node:crypto";
import {gunzipSync} from "node:zlib";
const read=p=>readFileSync(p,"utf8");
const dir="transport/modules/spectacle-v1";
const expected=JSON.parse(read(dir+"/manifest.json"));
const packets=expected.chunks.map(c=>JSON.parse(read(dir+"/packet-"+String(c.index).padStart(3,"0")+".json")));
const packed=read("payload/spectacle.gzip.b64").trim();
assert.equal(packets.map(p=>p.data).join(""),packed);
assert.equal(packed.length,expected.totalChars);
const binary=gunzipSync(Buffer.from(packed,"base64"));
assert.equal(binary.length,expected.module.bytes);
assert.equal(createHash("sha256").update(binary).digest("hex"),expected.module.sha256);
const batches=[];
for(let i=0;i<packets.length;i+=16){
 const name="batch-"+String(i).padStart(3,"0")+"-"+String(Math.min(i+15,packets.length-1)).padStart(3,"0")+".json";
 const batch=JSON.parse(read(dir+"/"+name));
 assert.deepEqual(batch,packets.slice(i,i+16));batches.push(batch);
}
const source=read("demo/spectacle-managed.html").match(/<script>([\s\S]*?)<\/script>/)[1];
const program=new Script(source);
const data=new Map([["stage0-v1",{bytes:new Uint8Array(67)}]]);
let writes=0,frames=0,clipboardReads=0,networkReads=0,networkMode="valid";
const mock={open(name){
 assert.equal(name,"ATUM_BOOT");
 const req={};queueMicrotask(()=>{
  req.result={close(){},transaction(store,mode){
   assert.equal(store,"modules");
   let aborted=false,pending=0,scheduled=false;
   const finish=()=>{if(!pending&&!scheduled&&!aborted){scheduled=true;queueMicrotask(()=>{if(!aborted)tx.oncomplete()})}};
   const request=fn=>{const r={};pending++;queueMicrotask(()=>{if(aborted)return;r.result=fn();r.onsuccess?.();pending--;finish()});return r};
   const tx={abort(){aborted=true;tx.onabort()},objectStore(){return {
    get(k){return request(()=>structuredClone(data.get(k)))},
    add(v,k){assert.equal(mode,"readwrite");return request(()=>{assert.ok(!data.has(k));data.set(k,structuredClone(v));writes++;return k})},
    put(v,k){assert.equal(mode,"readwrite");return request(()=>{data.set(k,structuredClone(v));writes++;return k})}
   }}};
   return tx
  }};req.onsuccess()
 });return req
}};
let clipboard="";
async function mount(launcher=program, allowNetwork=true){
 const nodes={};
 const document={getElementById(id){return nodes[id]??={value:"",textContent:"",style:{},hidden:true,disabled:true,
  getContext(){return {createImageData(w,h){assert.equal(w,1280);assert.equal(h,720);return {data:new Uint8ClampedArray(w*h*4)}},putImageData(img){assert.equal(img.data.length,1280*720*4);assert.ok(img.data.some((v,i)=>i%4!==3&&v!==0));frames++}}}
 }}};
 document.getElementById("packet");
 await launcher.runInNewContext({document,indexedDB:mock,WebAssembly,Uint8Array,ArrayBuffer,Blob,Response,DecompressionStream,atob,crypto:webcrypto,performance,DataView,navigator:{clipboard:{async readText(){clipboardReads++;return clipboard}}},requestAnimationFrame(){},fetch:allowNetwork?async(url,options)=>{networkReads++;assert.match(url,/^https:\/\/raw\.githubusercontent\.com\/vincentteuben\/atum\/[a-f0-9]{40}\/payload\/spectacle\.gzip\.b64$/);assert.equal(options.credentials,"omit");assert.equal(options.redirect,"error");if(networkMode==="blocked")throw Error("Network blocked");return {ok:true,text:async()=>networkMode==="corrupt"?packed.slice(0,-4):packed}}:undefined});
 return nodes;
}
let ui=await mount();assert.match(ui.count.textContent,/^0 \/ 128/);assert.equal(writes,0);assert.equal(clipboardReads,0);
const save=async v=>{ui.packet.value=typeof v==="string"?v:JSON.stringify(v);await ui.save.onclick()};
await save(packed.slice(0,100));assert.match(ui.message.textContent,/length mismatch/);assert.equal(writes,0);
await save({...packets[0],data:(packets[0].data[0]==="A"?"B":"A")+packets[0].data.slice(1)});assert.match(ui.message.textContent,/integrity/);assert.equal(writes,0);
await save(packets[0]);assert.match(ui.count.textContent,/^1 \/ 128/);
clipboard=JSON.stringify(packets.slice(1,5));const before=writes;await ui.paste.onclick();assert.equal(clipboardReads,1);assert.equal(writes,before);await ui.save.onclick();assert.match(ui.count.textContent,/^5 \/ 128/);
const staged=writes;ui=await mount();assert.match(ui.count.textContent,/^5 \/ 128/);assert.equal(writes,staged);assert.equal(ui.finish.disabled,true);
await save(packets.slice(0,5));assert.equal(writes,staged);
for(const [i,batch] of batches.entries()){await save(batch);assert.match(ui.count.textContent,new RegExp("^"+Math.min((i+1)*16,packets.length)+" / "+packets.length));}
assert.equal(ui.finish.disabled,false);await ui.finish.onclick();
assert.match(ui.status.textContent,/SHA-256 PASS/);assert.ok(frames>0);
assert.deepEqual(Buffer.from(data.get("spectacle-v1").bytes),binary);
assert.equal(data.get("stage0-v1").bytes.length,67);
const installed=writes,first=frames;ui=await mount();assert.match(ui.status.textContent,/SHA-256 PASS/);assert.equal(writes,installed);assert.ok(frames>first);
console.log("PASS | Android 1+4 path, 16-packet batches, corruption rejection, resume, duplicate, explicit install, authentic RGB565 frame and read-only reboot (mock host)");

assert.equal(networkReads,0);
data.delete("spectacle-v1");data.delete("transfer:"+expected.id);
ui=await mount();const emptyWrites=writes;assert.equal(networkReads,0);
networkMode="blocked";await ui.direct.onclick();assert.match(ui.message.textContent,/Network blocked/);assert.equal(writes,emptyWrites);
networkMode="corrupt";await ui.direct.onclick();assert.match(ui.message.textContent,/length mismatch/);assert.equal(writes,emptyWrites);
networkMode="valid";await ui.direct.onclick();assert.match(ui.status.textContent,/SHA-256 PASS/);
assert.deepEqual(Buffer.from(data.get("spectacle-v1").bytes),binary);
const directWrites=writes,directReads=networkReads;ui=await mount();assert.match(ui.status.textContent,/SHA-256 PASS/);assert.equal(writes,directWrites);assert.equal(networkReads,directReads);
console.log("PASS | one-click explicit direct install/play, blocked/corrupt network fails closed, warm launch does not fetch");

const inlineSource=read("demo/spectacle-inline.html").match(/<script>([\s\S]*?)<\/script>/)[1];
assert.ok(!/\bfetch\s*\(/.test(inlineSource));
assert.ok(inlineSource.includes(JSON.stringify(packed)));
const offline=new Script(inlineSource);
data.delete("spectacle-v1");data.delete("transfer:"+expected.id);
let offlineUI=await mount(offline,false);
const offlineWrites=writes,offlineReads=networkReads;
assert.equal(writes,offlineWrites);
assert.match(offlineUI.count.textContent,/^0 \/ 128/);
const corruptPacked=(packed[0]==="A"?"B":"A")+packed.slice(1);
const corruptInline=new Script(inlineSource.replace(JSON.stringify(packed),JSON.stringify(corruptPacked)));
let corruptUI=await mount(corruptInline,false);
await corruptUI.direct.onclick();
assert.match(corruptUI.message.textContent,/integrity/);
assert.equal(writes,offlineWrites);
offlineUI.packet.value=JSON.stringify(packets.slice(0,5));
await offlineUI.save.onclick();
assert.match(offlineUI.count.textContent,/^5 \/ 128/);
await offlineUI.direct.onclick();
assert.match(offlineUI.status.textContent,/SHA-256 PASS/);
assert.deepEqual(Buffer.from(data.get("spectacle-v1").bytes),binary);
assert.equal(networkReads,offlineReads);
const warmWrites=writes;
offlineUI=await mount(offline,false);
assert.match(offlineUI.status.textContent,/SHA-256 PASS/);
assert.equal(writes,warmWrites);
assert.equal(networkReads,offlineReads);
console.log("PASS | offline embedded one-click install, corruption rejection, resume and read-only reboot without network (mock host)");

data.delete("spectacle-v1");data.delete("transfer:"+expected.id);
ui=await mount();await save(packets.slice(0,5));
const inlineReads=networkReads,inlineClipboard=clipboardReads;
for(let i=4;i<packets.length;i+=4){
 const name="inline-"+String(i).padStart(3,"0")+"-"+String(Math.min(i+3,packets.length-1)).padStart(3,"0")+".html";
 const src=read(dir+"/"+name).match(/<script>([\s\S]*?)<\/script>/)[1];
 assert.ok(!/\bfetch\s*\(/.test(src));
 const btn={disabled:false},status={textContent:""},before=writes;
 const context={document:{getElementById:id=>id==="save"?btn:status},indexedDB:mock,WebAssembly,Uint8Array,ArrayBuffer,crypto:webcrypto};
 new Script(src).runInNewContext(context);
 assert.equal(writes,before);
 if(i===4){
  const original=packets[i].data;
  const changed=(original[0]==="A"?"B":"A")+original.slice(1);
  new Script(src.replace(original,changed)).runInNewContext(context);
  await btn.onclick();assert.match(status.textContent,/integrity/);assert.equal(writes,before);
  new Script(src).runInNewContext(context);
 }
 await btn.onclick();assert.match(status.textContent,new RegExp("^"+Math.min(i+4,packets.length)+" / "+packets.length));
 const once=writes;await btn.onclick();assert.equal(writes,once);
}
ui=await mount();assert.match(ui.count.textContent,/^128 \/ 128/);await ui.finish.onclick();
assert.match(ui.status.textContent,/SHA-256 PASS/);
assert.deepEqual(Buffer.from(data.get("spectacle-v1").bytes),binary);
assert.equal(networkReads,inlineReads);assert.equal(clipboardReads,inlineClipboard);
const afterBatches=writes;ui=await mount();assert.match(ui.status.textContent,/SHA-256 PASS/);assert.equal(writes,afterBatches);
console.log("PASS | 4-packet embedded Android transport, iPad staging compatibility, corruption, resume, duplicate and authentic native reboot");
