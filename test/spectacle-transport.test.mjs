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
let writes=0,frames=0,clipboardReads=0;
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
async function mount(){
 const nodes={};
 const document={getElementById(id){return nodes[id]??={value:"",textContent:"",style:{},hidden:true,disabled:true,
  getContext(){return {createImageData(w,h){assert.equal(w,1280);assert.equal(h,720);return {data:new Uint8ClampedArray(w*h*4)}},putImageData(img){assert.equal(img.data.length,1280*720*4);assert.ok(img.data.some((v,i)=>i%4!==3&&v!==0));frames++}}}
 }}};
 document.getElementById("packet");
 await program.runInNewContext({document,indexedDB:mock,WebAssembly,Uint8Array,ArrayBuffer,Blob,Response,DecompressionStream,atob,crypto:webcrypto,performance,DataView,navigator:{clipboard:{async readText(){clipboardReads++;return clipboard}}},requestAnimationFrame(){}});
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
