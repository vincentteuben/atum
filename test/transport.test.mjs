import assert from "node:assert/strict";
import {readFileSync,existsSync} from "node:fs";
import {Script,createContext} from "node:vm";
import {makeFixture,fnv} from "../transport/fixture.mjs";
const read=p=>readFileSync(p,"utf8");
const base=JSON.parse(read("demo/atum.html").match(/new Uint8Array\((\[[\d,\s]+\])\)/)[1]);
const manifest=JSON.parse(read("transport/manifest.json"));
async function run(html,mutate=x=>x){
 const script=mutate(html.match(/<script>([\s\S]*?)<\/script>/)[1]);
 const nodes=Object.fromEntries(["boot","log","result","mode"].map(id=>[id,{textContent:"",disabled:false}]));
 new Script(script).runInContext(createContext({document:{getElementById:id=>nodes[id]},WebAssembly,Uint8Array,Math,atob}));
 await nodes.boot.onclick();return nodes;
}
for(const {size,fnv1a32,base64Chars,chunks} of manifest.sizes){
 const canonical=makeFixture(size,base);assert.equal(canonical.length,size);assert.equal(fnv(canonical),fnv1a32);
 for(const mode of ["inline","chunked","local-control"]){
  const path="lab-"+size+"-"+mode+".html",html=read("dist/transport/"+path);
  if(existsSync("demo/"+path))assert.equal(read("demo/"+path),html);
  if(mode!=="local-control"){
   const f=JSON.parse(read("transport/fixtures/"+size+"-"+mode+".json"));
   if(mode==="chunked")assert.equal(f.chunks.length,chunks);
   const payload=mode==="inline"?f.payload:f.chunks.map(c=>c.text).join("");
   assert.equal(payload.length,base64Chars);assert.deepEqual(new Uint8Array(Buffer.from(payload,"base64")),canonical);
  }
  const nodes=await run(html);
  assert.equal(nodes.result.textContent,"0x1337",nodes.log.textContent);
  assert.ok(nodes.log.textContent.includes(mode==="local-control"?"LOCAL WASM EXECUTION ONLY":"EXACT TRANSPORT + REAL WASM EXECUTION"),nodes.log.textContent);
 }
 console.log("PASS | "+size+" bytes | inline / chunked / local control");
}
const inline=read("dist/transport/lab-1024-inline.html");
const missing=await run(inline,s=>s.replace(/const fixture = .*;/,"const fixture = null;"));
assert.match(missing.log.textContent,/FAIL.*PAYLOAD NOT ATTACHED/);
const corrupt=await run(inline,s=>s.replace(/"payload":"./,'"payload":"!'));
assert.match(corrupt.log.textContent,/FAIL.*Base64/);
const chunked=read("dist/transport/lab-4096-chunked.html");
const wrong=await run(chunked,s=>s.replace('"index":0','"index":1'));
assert.match(wrong.log.textContent,/FAIL.*Chunk/);
console.log("PASS | negative tests: missing, corrupt and misordered payloads");
