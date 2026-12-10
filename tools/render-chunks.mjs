import {readFileSync,writeFileSync,mkdirSync} from "node:fs";
import {Script} from "node:vm";
import {gzipSync} from "node:zlib";
import {createHash} from "node:crypto";
const read=p=>readFileSync(p,"utf8");
const {makeTransfer,chunkFNV}=new Script(read("transport/chunk-protocol.js")+"\n({makeTransfer,chunkFNV})").runInNewContext();
const args=process.argv.slice(2);
let module,packed,dir;
if(args.length){
 if(args.length!==5)throw Error("Usage: node tools/render-chunks.mjs <wasm> <key> <kind> <abi> <output-dir>");
 const [file,key,kind,abi,out]=args;
 const bytes=readFileSync(file);
 let h=2166136261;for(const b of bytes)h=Math.imul(h^b,16777619)>>>0;
 packed=gzipSync(bytes,{level:9}).toString("base64");
 module={schema:1,key,kind,abi:Number(abi),bytes:bytes.length,sha256:createHash("sha256").update(bytes).digest("hex"),fnv1a32:h.toString(16).padStart(8,"0"),gzipBase64Chars:packed.length};
 if(!Number.isSafeInteger(module.abi)||module.abi<0||!kind||!WebAssembly.validate(bytes))throw Error("Invalid WASM or ABI");
 dir=out;
}else{
 module={...JSON.parse(read("payload/manifest.json")),key:"raith-v1"};
 packed=read("payload/raith-crown.gzip.b64").trim();dir="dist/chunks/raith-v1";
}
const result=makeTransfer(module,packed,1024);
mkdirSync(dir,{recursive:true});
writeFileSync(dir+"/manifest.json",JSON.stringify(result.manifest,null,2)+"\n");
for(const p of result.packets)writeFileSync(dir+"/packet-"+String(p.index).padStart(3,"0")+".json",JSON.stringify(p)+"\n");
if(!args.length){
 const values={TRANSFER:JSON.stringify(result.manifest),WRITE_CORE:read("storage/write-core.js"),INSTALL_API:read("storage/install.js"),PROTOCOL:read("transport/chunk-protocol.js"),CHUNK_CORE:read("storage/chunk-transport.js"),ABI_CHECK:read("storage/raith-abi.js")};
 const html=read("web/chunk-installer.html").replace(/__([A-Z_]+)__/g,(all,k)=>Object.hasOwn(values,k)?values[k]:all);
 writeFileSync("dist/raith-install-chunked.html",html);
}
