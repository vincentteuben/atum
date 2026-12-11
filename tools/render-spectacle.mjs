import {readFileSync,writeFileSync,mkdirSync} from "node:fs";
import {Script} from "node:vm";
import {gzipSync} from "node:zlib";
import {createHash} from "node:crypto";
import {renderInlineSpectacle} from "./spectacle-inline.mjs";
import {publishInlineBatches} from "./render-inline-batches.mjs";
const read=p=>readFileSync(p,"utf8");
const [wasm,launcher]=process.argv.slice(2);
if(!wasm||!launcher)throw Error("Usage: node tools/render-spectacle.mjs <pinned wasm> <pinned Demo boot.html>");
const bytes=readFileSync(wasm);
const sha256="1e797181258298f42d1ed83b24402102f79c11bec009cb98f6a1f829592f99f6";
if(bytes.length!==281856||createHash("sha256").update(bytes).digest("hex")!==sha256)throw Error("Pinned Spectacle WASM mismatch");
let h=2166136261;for(const b of bytes)h=Math.imul(h^b,16777619)>>>0;
const packed=gzipSync(bytes,{level:9}).toString("base64");
const m={schema:1,key:"spectacle-v1",kind:"spectacle",abi:1,bytes:bytes.length,sha256,fnv1a32:h.toString(16).padStart(8,"0"),gzipBase64Chars:packed.length};
const {makeTransfer}=new Script(read("transport/chunk-protocol.js")+"\n({makeTransfer})").runInNewContext();
const {manifest,packets}=makeTransfer(m,packed,1024);
const dir="transport/modules/spectacle-v1";
mkdirSync(dir,{recursive:true});mkdirSync("payload",{recursive:true});mkdirSync("demo",{recursive:true});
writeFileSync(dir+"/manifest.json",JSON.stringify(manifest,null,2)+"\n");
for(const p of packets)writeFileSync(dir+"/packet-"+String(p.index).padStart(3,"0")+".json",JSON.stringify(p)+"\n");
writeFileSync("payload/spectacle.gzip.b64",packed+"\n");
 // Publish indexed JSON batches without changing the existing packet format or module identity.
 for(let i=0;i<packets.length;i+=16){
  const first=String(i).padStart(3,"0"),last=String(Math.min(i+15,packets.length-1)).padStart(3,"0");
  writeFileSync(dir+"/batch-"+first+"-"+last+".json",JSON.stringify(packets.slice(i,i+16))+"\n");
 }

let html=read(launcher);
const replace=(a,b)=>{if(!html.includes(a))throw Error("Demo launcher contract changed: "+a.slice(0,70));html=html.replace(a,()=>b)};
const section=(a,b,replacement)=>{const start=html.indexOf(a),end=html.indexOf(b,start+1);if(start<0||end<0)throw Error("Demo section missing "+a);html=html.slice(0,start)+replacement+html.slice(end)};
section('<a href=', '<button id="retry">', `<button id="direct" style="display:block;width:100%;box-sizing:border-box;min-height:54px;margin:8px 0;padding:14px 10px;border:1px solid #86efac;border-radius:8px;font:700 16px system-ui;touch-action:manipulation;cursor:pointer;background:#166534;color:#fff;">Install &amp; play SPECTACLE</button>
<p>One tap downloads the public pinned module, verifies it and plays. Manual packet transport is optional.</p>
<p>Manual fallback: paste verified packet JSON, an array of packets, or the complete original gzip Base64.</p>
<progress id="chunks" value="0" max="${packets.length}"></progress><p id="count"></p>
<textarea id="packet" rows="4" style="width:100%;box-sizing:border-box" spellcheck="false" autocapitalize="off" autocomplete="off"></textarea>
<button id="paste">Paste from clipboard</button>
<button id="save">Verify &amp; save packets</button>
<button id="finish">Install verified module &amp; play</button>
`);
replace('const DB="SPECTACLE_DEMO",STORE="modules",KEY=PIN.sha256;', 'const expected='+JSON.stringify(manifest)+';\n'+["storage/write-core.js","transport/chunk-protocol.js","storage/chunk-transport.js","storage/adapted-module.js"].map(read).join("\n"));
replace("async function bootSpectacle(bytes){\n const mod=await WebAssembly.compile(bytes);","async function bootSpectacle(mod){");
section("async function verify(bytes)","let running=false,busy=false;",`const transport=createChunkTransport(indexedDB,globalThis.crypto?.subtle,expected);
const modules=createAtumAdaptedModuleStore(indexedDB,globalThis.crypto?.subtle,async mod=>{
 const e=await bootSpectacle(mod);
 if(e.demo_duration()!==PIN.duration)throw Error("Unexpected show duration");
 if(e.demo_frame(1)!==0)throw Error("Native first frame failed");
 const p=e.demo_pixels();if(!Number.isInteger(p)||p<0||p+PIN.width*PIN.height*2>e.memory.buffer.byteLength)throw Error("Invalid framebuffer");
 return e;
});
`);
section("async function launch(bytes,remember){"," const cv=", "async function launch(e){\n const saved=true;\n");
section("async function auto(){","return auto();",`function show(p){
 $("chunks").max=p.total;$("chunks").value=p.received;
 $("count").textContent=p.received+" / "+p.total+" · missing: "+p.missing.join(", ");
 $("finish").disabled=!p.complete;
}
async function refresh(){
 try{show(await transport.status())}catch(err){
  if(String(err.message).includes("ATUM_BOOT missing; creation aborted"))show({total:expected.chunks.length,received:0,missing:expected.chunks.map(c=>c.index),complete:false});
  else throw err;
 }
}
async function run(fn){
 if(busy||running)return;busy=true;
 try{await fn()}catch(err){fail(err)}finally{busy=false}
}
async function auto(){
 return run(async()=>{
  try{const loaded=await modules.load(expected.module);await launch(loaded.instance)}
  catch(err){fail(err);await refresh()}
 });
}
$("paste").disabled=typeof navigator.clipboard?.readText!=="function";
$("paste").onclick=()=>run(async()=>{const value=await navigator.clipboard.readText();transport.parse(value);$("packet").value=value});
$("save").onclick=()=>run(async()=>{const p=await transport.accept(transport.parse($("packet").value));$("packet").value="";show(p);$("message").textContent="Verified packets saved"});
$("finish").onclick=()=>run(async()=>{const loaded=await modules.installTransfer(transport,expected.module);await launch(loaded.instance)});
$("direct").onclick=()=>run(async()=>{
 if(typeof fetch!=="function")throw Error("Direct network unavailable in this host; use manual transport");
 $("message").textContent="Loading verified SPECTACLE…";
 const response=await fetch("https://raw.githubusercontent.com/vincentteuben/atum/b634375f41496c37164a37af443dd4d847836a82/payload/spectacle.gzip.b64",{credentials:"omit",redirect:"error",cache:"no-store"});
 if(!response.ok)throw Error("SPECTACLE download failed: HTTP "+response.status);
 const value=await response.text();
 const packets=transport.parse(value);
 const p=await transport.accept(packets);show(p);
 const loaded=await modules.installTransfer(transport,expected.module);await launch(loaded.instance);
});
$("retry").onclick=auto;
`);
replace("Looking for verified Demo module...","Looking for ATUM spectacle-v1...");
// Explicit touch controls: embedded hosts may reset native button styling.
replace("<div id=\"install\" hidden>","<div id=\"install\" hidden style=\"width:100%;max-width:520px;box-sizing:border-box\">");
replace("<progress id=\"chunks\"","<progress style=\"width:100%;height:16px;accent-color:#86efac\" id=\"chunks\"");
replace("<p id=\"count\"></p>","<p id=\"count\" style=\"overflow-wrap:anywhere;font-size:13px;margin:8px 0\"></p>");
replace("style=\"width:100%;box-sizing:border-box\" spellcheck","style=\"display:block;width:100%;box-sizing:border-box;min-height:96px;padding:10px;border:1px solid #b7a16d;border-radius:8px;background:#17121f;color:#ffe4ad;font:16px monospace\" spellcheck");
replace("<button id=\"paste\">","<button id=\"paste\" style=\"display:block;width:100%;box-sizing:border-box;min-height:48px;margin:8px 0;padding:12px 10px;border:1px solid #b7a16d;border-radius:8px;font:600 15px system-ui;line-height:1.35;white-space:normal;touch-action:manipulation;cursor:pointer;background:#302638;color:#ffe4ad;\">");
replace("<button id=\"save\">","<button id=\"save\" style=\"display:block;width:100%;box-sizing:border-box;min-height:48px;margin:8px 0;padding:12px 10px;border:1px solid #b7a16d;border-radius:8px;font:600 15px system-ui;line-height:1.35;white-space:normal;touch-action:manipulation;cursor:pointer;background:#e5cc98;color:#17101e;border-color:#e5cc98;\">");
replace("<button id=\"finish\">","<button id=\"finish\" disabled style=\"display:block;width:100%;box-sizing:border-box;min-height:48px;margin:8px 0;padding:12px 10px;border:1px solid #b7a16d;border-radius:8px;font:600 15px system-ui;line-height:1.35;white-space:normal;touch-action:manipulation;cursor:pointer;background:#166534;color:#fff;border-color:#86efac;opacity:.45;\">");
replace("<button id=\"retry\">","<button id=\"retry\" style=\"display:block;width:100%;box-sizing:border-box;min-height:48px;margin:8px 0;padding:12px 10px;border:1px solid #b7a16d;border-radius:8px;font:600 15px system-ui;line-height:1.35;white-space:normal;touch-action:manipulation;cursor:pointer;background:#302638;color:#ffe4ad;\">");
replace("<button id=\"pause\" disabled>","<button id=\"pause\" disabled style=\"min-height:44px;padding:8px 12px;border:1px solid #a48e62;border-radius:7px;background:#302638;color:#ffe4ad;font:600 13px system-ui;touch-action:manipulation;\">");
replace("<button id=\"reset\" disabled>","<button id=\"reset\" disabled style=\"min-height:44px;padding:8px 12px;border:1px solid #a48e62;border-radius:7px;background:#302638;color:#ffe4ad;font:600 13px system-ui;touch-action:manipulation;\">");
replace("<select id=\"chapter\" disabled>","<select id=\"chapter\" disabled style=\"min-height:44px;padding:8px 12px;border:1px solid #a48e62;border-radius:7px;background:#302638;color:#ffe4ad;font:600 13px system-ui;touch-action:manipulation;max-width:100%\">");
replace("$(\"count\").textContent=p.received+\" / \"+p.total+\" · missing: \"+p.missing.join(\", \");","$(\"count\").textContent=p.received+\" / \"+p.total+(p.complete?\" · Ready to install\":\" · Next missing: \"+p.missing[0]+\" (\"+p.missing.length+\" remaining)\");\n $(\"count\").title=p.complete?\"\":p.missing.join(\", \");");
replace("$(\"finish\").disabled=!p.complete;","$(\"finish\").disabled=!p.complete;$(\"finish\").style.opacity=p.complete?\"1\":\".45\";");
replace("$(\"paste\").disabled=typeof navigator.clipboard?.readText!==\"function\";","$(\"paste\").disabled=typeof navigator.clipboard?.readText!==\"function\";\n $(\"paste\").style.opacity=$(\"paste\").disabled?\".45\":\"1\";");
const script=html.match(/<script>([\s\S]*?)<\/script>/)[1];
new Script(script);
if(typeUnsafe(html))throw Error("Unexpected transport");
function typeUnsafe(s){return /type="file"|SPECTACLE_DEMO/.test(s)||(s.match(/\bfetch\(/g)||[]).length!==1;}
writeFileSync("demo/spectacle-managed.html",html);
const inline=renderInlineSpectacle(html,packed);
new Script(inline.match(/<script>([\s\S]*?)<\/script>/)[1]);
writeFileSync("demo/spectacle-inline.html",inline);
publishInlineBatches(manifest,packets,dir);
// Execute the exact adapter against the authentic binary and render a real frame.
const runtime=script.split("// BEGIN RUNTIME")[1].split("// END RUNTIME")[0];
const boot=new Script(runtime+"\nbootSpectacle").runInNewContext({WebAssembly,DataView,performance});
const e=await boot(await WebAssembly.compile(bytes));
if(e.demo_duration()!==120||e.demo_frame(1)!==0||e.demo_pixels()+1280*720*2>e.memory.buffer.byteLength)throw Error("Native frame check failed");
console.log("PASS | authentic Spectacle WASM, "+packets.length+" packets, ABI and first frame");

// Exercise the generated launcher with a fresh mock host and the real payload.
await import("../test/spectacle-transport.test.mjs");
