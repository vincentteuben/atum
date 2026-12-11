import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {Script} from "node:vm";
import {webcrypto} from "node:crypto";
const read=p=>readFileSync(p,"utf8");
const dir="transport/modules/pocketos-v1";
const expected=JSON.parse(read(dir+"/manifest.json"));
const packets=expected.chunks.map(c=>JSON.parse(read(dir+"/packet-"+String(c.index).padStart(3,"0")+".json")));
const packed=read("payload/pocketos.gzip.b64").trim();
assert.equal(packets.map(p=>p.data).join(""),packed);
assert.equal(read("demo/pocketos-install-chunked.html"),read("dist/pocketos-install-chunked.html"));
const source=read("demo/pocketos-install-chunked.html").match(/<script>([\s\S]*?)<\/script>/)[1];
new Script(source);assert.doesNotMatch(source,/\bfetch\(/);assert.ok(!source.includes(packets[0].data));
const data=new Map([["stage0-v1",{bytes:new Uint8Array(67)}]]);
let writes=0,opens=0;
const mock={open(name){
 assert.equal(name,"ATUM_BOOT");opens++;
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
const ctx={indexedDB:mock,WebAssembly,Uint8Array,ArrayBuffer,Blob,crypto:webcrypto,Response,DecompressionStream,atob,expected};
const apiCode=["storage/write-core.js","storage/install.js","transport/chunk-protocol.js","storage/chunk-transport.js","storage/pocketos-abi.js"].map(read).join("\n");
const fresh=()=>new Script(apiCode+"\n({transport:createChunkTransport(indexedDB,crypto.subtle,expected),checkPocketOS})").runInNewContext(ctx);
let {transport:t,checkPocketOS}=fresh();
assert.equal((await t.status()).received,0);assert.equal(writes,0);
const before=opens;
await assert.rejects(t.accept([{...packets[0],data:"X"+packets[0].data.slice(1)}]),/integrity/);
assert.equal(opens,before);assert.equal(writes,0);
await assert.rejects(t.accept([{...packets[0],transfer:"wrong"}]),/identity/);
await assert.rejects(t.install(checkPocketOS),/Missing packets/);assert.equal(writes,0);
await t.accept([packets[5],packets[0]]);assert.equal(writes,1);
await t.accept([packets[0]]);assert.equal(writes,1);
({transport:t,checkPocketOS}=fresh());assert.equal((await t.status()).received,2);
assert.equal(t.parse(JSON.stringify(packets[1])).length,1);assert.equal(t.parse(packed).length,packets.length);
await t.accept(packets.slice().reverse());assert.equal((await t.status()).complete,true);
assert.equal(await t.assemble(),packed);assert.equal(await t.install(checkPocketOS),"installed");
assert.equal(data.get("pocketos-v1").bytes.length,expected.module.bytes);assert.equal(data.get("stage0-v1").bytes.length,67);
const w=writes;assert.equal(await t.install(checkPocketOS),"already installed");assert.equal(writes,w);
console.log("PASS | exact chunks, out-of-order/resume, duplicate, corrupt/missing rejection, genuine PocketOS installation and readback");

// Exercise actual collector handlers against the already populated mock store.
const nodes={};let clipboardReads=0;
const document={getElementById(id){return nodes[id]??={value:"",textContent:"",disabled:false}}};
new Script(source).runInNewContext({...ctx,document,navigator:{clipboard:{async readText(){clipboardReads++;return packed}}},performance});
const settled=async()=>{for(let i=0;i<200&&nodes.refresh.disabled;i++)await new Promise(r=>setTimeout(r,5));assert.equal(nodes.refresh.disabled,false)};
await settled();assert.equal(clipboardReads,0);
const beforeUi=writes;await nodes.paste.onclick();assert.equal(clipboardReads,1);assert.equal(nodes.input.value,packed);assert.equal(writes,beforeUi);
await nodes["save-install"].onclick();assert.match(nodes.status.textContent,/PASS \| already installed/);assert.equal(writes,beforeUi);
console.log("PASS | explicit clipboard input, combined save/install, no writes on mount or import");

const managed=read("demo/pocketos-managed.html");
assert.equal(managed,read("dist/pocketos-managed.html"));
const script=managed.match(/<script>([\s\S]*?)<\/script>/)[1];
assert.doesNotMatch(script,/\bfetch\(|\batob\(|readwrite|createObjectStore/);
const stage=new Uint8Array([0,97,115,109,1,0,0,0,1,5,1,96,0,1,127,3,2,1,0,5,3,1,0,2,6,8,1,127,1,65,128,136,4,11,7,22,2,6,109,101,109,111,114,121,2,0,9,97,116,117,109,95,98,111,111,116,0,0,10,7,1,5,0,65,183,38,11]);
data.set("stage0-v1",{bytes:stage});
async function launch(){
 const nodes={},draws=[];const document={getElementById(id){return nodes[id]??={style:{},textContent:"",getContext(){return {createImageData(w,h){return {data:new Uint8ClampedArray(w*h*4)}},putImageData(img){draws.push(img.data)}}}}}};
 new Script(script).runInNewContext({...ctx,document,performance,TextEncoder,TextDecoder,requestAnimationFrame:()=>1,cancelAnimationFrame:()=>{}});
 for(let i=0;i<200&&!/FAIL \||REAL POCKETOS FIRST FRAME/.test(nodes.status.textContent);i++)await new Promise(r=>setTimeout(r,5));
 return {nodes,draws}
}
const beforeBoot=writes;const ok=await launch();assert.match(ok.nodes.status.textContent,/REAL POCKETOS FIRST FRAME/);assert.match(ok.nodes.state.textContent,/0x1337/);assert.equal(ok.draws.length,1);assert.equal(writes,beforeBoot);
const saved=data.get("pocketos-v1");data.set("pocketos-v1",{...saved,bytes:new Uint8Array(saved.bytes.length)});
const bad=await launch();assert.match(bad.nodes.status.textContent,/FAIL \|/);assert.equal(bad.draws.length,0);assert.equal(writes,beforeBoot);
console.log("PASS | managed ATUM + PocketOS read-only first frame, corrupt module fails closed");
