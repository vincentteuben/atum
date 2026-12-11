import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {Script} from "node:vm";
for(const path of process.argv.slice(2)){
    const html=readFileSync(path,"utf8"), nodes=new Map();
    const get=id=>{if(!nodes.has(id))nodes.set(id,{value:"",textContent:""});return nodes.get(id);};
    const ctx={document:{getElementById:get},WebAssembly,Uint8Array,DataView,atob,performance};
    new Script(html.match(/<script>([\s\S]*?)<\/script>/)[1]).runInNewContext(ctx);
    await get("ignite").onclick();assert.match(get("log").textContent,/FLAME PASS \| 524288 bytes/);
    const data=Uint8Array.from([0,1,128,255,42,99]);
    let h=2166136261;for(const b of data)h=Math.imul(h^b,16777619)>>>0;
    get("size").value="6";get("hash").value=h.toString(16).padStart(8,"0");
    await get("start").onclick();assert.equal(get("progress").textContent,"0 / 6 bytes");
    get("chunk").value=Buffer.from(data.subarray(0,3)).toString("base64");await get("append").onclick();assert.equal(get("progress").textContent,"3 / 6 bytes");
    get("chunk").value="AAAAAA==";await get("append").onclick();assert.match(get("progress").textContent,/FAIL.*length/);
    get("chunk").value=Buffer.from(data.subarray(3)).toString("base64");await get("append").onclick();assert.match(get("progress").textContent,/EXTERNAL TRANSFER PASS \| 6 bytes/);
    await get("start").onclick();get("chunk").value="AAAAAAA A";await get("append").onclick();assert.match(get("progress").textContent,/FAIL.*Checksum mismatch/);
    await get("start").onclick();get("file").files=[new Blob([data])];await get("file").onchange();assert.match(get("progress").textContent,/EXTERNAL TRANSFER PASS/);
    console.log("TRANSFER WASM PASS | "+path+" | 512 KiB and external input (mock DOM)");
}
