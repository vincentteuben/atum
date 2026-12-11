import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {Script} from "node:vm";
import {webcrypto,createHash} from "node:crypto";
import {gunzipSync} from "node:zlib";
const read=p=>readFileSync(p,"utf8");
const fixture=JSON.parse(read("transport/burner-v1.json"));
const bytes=gunzipSync(Buffer.from(fixture.packets.map(p=>p.data).join(""),"base64"));
assert.equal(bytes.length,67);
assert.equal(createHash("sha256").update(bytes).digest("hex"),fixture.manifest.module.sha256);
assert.equal(new WebAssembly.Instance(await WebAssembly.compile(bytes)).exports.atum_boot(),0x1337);
const html=read("demo/burner.html");assert.equal(html,read("dist/burner.html"));
const source=html.match(/<script>([\s\S]*?)<\/script>/)[1];new Script(source);
assert.doesNotMatch(source,/\bfetch\(/);
const dbs=new Map();
const idb={open(name){
 assert.match(name,/^ATUM_BURNER_/);
 const req={};queueMicrotask(()=>{
 const fresh=!dbs.has(name);if(fresh)dbs.set(name,new Map());const data=dbs.get(name);
 req.result={createObjectStore(s){assert.equal(s,"modules")},close(){},transaction(s,mode){
 assert.equal(s,"modules");let pending=0,aborted=false,scheduled=false;
 const finish=()=>{if(!pending&&!aborted&&!scheduled){scheduled=true;queueMicrotask(()=>{if(!aborted)tx.oncomplete()})}};
 const request=fn=>{const r={};pending++;queueMicrotask(()=>{if(aborted)return;r.result=fn();r.onsuccess?.();pending--;finish()});return r};
 const tx={abort(){aborted=true;tx.onabort()},objectStore(){return {get:k=>request(()=>structuredClone(data.get(k))),put:(v,k)=>request(()=>{assert.equal(mode,"readwrite");data.set(k,structuredClone(v));return k}),add:(v,k)=>request(()=>{assert.equal(mode,"readwrite");assert.ok(!data.has(k));data.set(k,structuredClone(v));return k})}}};return tx
 }};
 if(fresh)req.onupgradeneeded();req.onsuccess();
 });return req},deleteDatabase(name){assert.match(name,/^ATUM_BURNER_/);const req={};queueMicrotask(()=>{dbs.delete(name);req.onsuccess()});return req}};
async function run(source){
 const nodes={"burner-run":{disabled:false},"burner-log":{textContent:""},"burner-canvas":{setPointerCapture(){},hasPointerCapture(){},getContext(){let img;return {createImageData(w,h){return {data:new Uint8ClampedArray(w*h*4)}},putImageData(v){img=v},getImageData(){return {data:img.data.slice(0,4)}}}}}};
 new Script(source).runInNewContext({document:{getElementById:id=>nodes[id]},indexedDB:idb,crypto:webcrypto,WebAssembly,Uint8Array,Uint16Array,ArrayBuffer,Blob,Response,DecompressionStream,atob,TextEncoder,TextDecoder,performance,setTimeout,clearTimeout,requestAnimationFrame:cb=>setTimeout(()=>cb(performance.now()),1),cancelAnimationFrame:clearTimeout});
 assert.equal(dbs.size,0);await nodes["burner-run"].onclick();assert.equal(nodes["burner-run"].disabled,false);assert.equal(dbs.size,0);return nodes["burner-log"].textContent;
}
const good=await run(source);assert.match(good,/BURNER PASS/);assert.match(good,/4\/4 packets/);assert.match(good,/SCRATCH CLEANUP PASS/);
const bad=await run(source.replace(JSON.stringify(fixture.packets[1].data),JSON.stringify("X"+fixture.packets[1].data.slice(1))));assert.match(bad,/BURNER FAIL/);assert.match(bad,/SCRATCH CLEANUP PASS/);
console.log("PASS | BURNER real WASM and gzip, production chunk/install APIs, isolated mocked IDB, corruption rejection, mocked canvas; physical host acceptance pending");
