import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {Script,createContext} from "node:vm";
import {performance} from "node:perf_hooks";
import {webcrypto} from "node:crypto";
const html=readFileSync("demo/flame.html","utf8");
const original=html.match(/<script>([\s\S]*?)<\/script>/)[1];
async function run(script){
 const nodes={"flame-run":{disabled:false},"flame-log":{textContent:""}};
 const sandbox={document:{getElementById:id=>nodes[id]},performance,WebAssembly,Uint8Array,Math,atob,crypto:webcrypto};
 new Script(script).runInContext(createContext(sandbox));
 await nodes["flame-run"].onclick();
 assert.equal(nodes["flame-run"].disabled,false);
 return nodes["flame-log"].textContent;
}
const good=await run(original);
assert.match(good,/Boot 0x1337/);
assert.match(good,/SPARK PASS/);
assert.match(good,/INLINE TRANSPORT PASS/);
assert.match(good,/LOCAL CONTROL PASS/);
assert.match(good,/INDEXEDDB SKIP/);
assert.match(good,/FLAME PARTIAL/);
const bad=await run(original.replace(/"payload":"./,'"payload":"B'));
assert.match(bad,/INLINE TRANSPORT FAIL: Fixture checksum mismatch/);
assert.match(bad,/FLAME FAIL/);
console.log("PASS | FLAME real WASM, original inline fixture, local benchmark, corrupt fixture rejection; IndexedDB/device acceptance not covered");
