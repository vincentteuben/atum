import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {gunzipSync} from "node:zlib";
import {webcrypto} from "node:crypto";
import {Script} from "node:vm";
const read=p=>readFileSync(p,"utf8");
const manifest=JSON.parse(read("payload/manifest.json"));
const bytes=new Uint8Array(gunzipSync(Buffer.from(read("payload/raith-crown.gzip.b64").trim(),"base64")));
const stage0=new Uint8Array(JSON.parse(read("demo/raith-network.html").match(/const stage0 = new Uint8Array\((\[[\d,\s]+\])\)/)[1]));
const html=read("demo/raith-persistent.html");
const source=html.match(/<script>([\s\S]*?)<\/script>/)[1];
assert.doesNotMatch(source,/\bfetch\(|\batob\(|new Uint8Array\(\[|readwrite|createObjectStore/);
async function run({missingStage=false,missingRaith=false,badStage=false,badRaith=false}={}){
 const calls=[],nodes={},draws=[];
 const records={"ATUM_BOOT":{modules:{"stage0-v1":{bytes:badStage?new Uint8Array(stage0.length):stage0}}},"RAITH_GPU":{runtime:{["crown-abi1:"+manifest.sha256]:{manifest,bytes:badRaith?new Uint8Array(bytes.length):bytes}}}};
 if(missingStage)delete records.ATUM_BOOT;
 if(missingRaith)delete records.RAITH_GPU;
 const indexedDB={open(name){
  const req={};queueMicrotask(()=>{
   if(!records[name]){req.transaction={abort(){calls.push("abort-create:"+name);req.onerror()}};req.onupgradeneeded();return}
   req.result={close(){calls.push("close:"+name)},transaction(store,mode){
    assert.equal(mode,"readonly");calls.push(name+"/"+store);
    const tx={objectStore(s){assert.equal(s,store);return {get(key){const get={};queueMicrotask(()=>{get.result=records[name][store][key];get.onsuccess();tx.oncomplete()});return get}}}};return tx
   }};req.onsuccess()
  });return req
 }};
 const document={getElementById(id){return nodes[id]??=( {style:{},textContent:"",getContext(){return {createImageData(w,h){return {data:new Uint8ClampedArray(w*h*4)}},putImageData(img){draws.push(img.data)}}}} )}};
 const script=new Script(source);
 script.runInNewContext({document,indexedDB,WebAssembly,Uint8Array,ArrayBuffer,Blob,crypto:webcrypto,performance,requestAnimationFrame:()=>1,cancelAnimationFrame:()=>{},console});
 for(let i=0;i<200&&!/FAIL \||REAL KEHMRA FIRST FRAME/.test(nodes.status.textContent);i++)await new Promise(r=>setTimeout(r,5));
 return {calls,nodes,draws}
}
const ok=await run();
assert.match(ok.nodes.status.textContent,/PASS \| ATUM STAGE 0/);
assert.match(ok.nodes.status.textContent,/REAL KEHMRA FIRST FRAME/);
assert.equal(ok.nodes.magic.textContent,"0x1337");assert.equal(ok.draws.length,1);
assert.ok(ok.draws[0].some((x,i)=>i%4!==3&&x!==ok.draws[0][0]));
assert.deepEqual(ok.calls,["ATUM_BOOT/modules","close:ATUM_BOOT","RAITH_GPU/runtime","close:RAITH_GPU"]);
for(const options of [{missingStage:true},{missingRaith:true},{badStage:true},{badRaith:true}]){
 const r=await run(options);assert.match(r.nodes.status.textContent,/FAIL \|/);assert.equal(r.draws.length,0);
 if(options.missingStage||options.badStage)assert.ok(!r.calls.includes("RAITH_GPU/runtime"));
 if(options.missingStage)assert.ok(r.calls.includes("abort-create:ATUM_BOOT"));
 if(options.missingRaith)assert.ok(r.calls.includes("abort-create:RAITH_GPU"));
}
console.log("PASS | persistent read-only boot, actual WASM crown, missing/corrupt records, no writes");
