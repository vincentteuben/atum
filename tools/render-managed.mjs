import {readFileSync,writeFileSync,mkdirSync} from "node:fs";
const read=p=>readFileSync(p,"utf8");
const manifest={...JSON.parse(read("payload/manifest.json")),key:"raith-v1"};
const packed=read("payload/raith-crown.gzip.b64").trim();
if(packed.length!==manifest.gzipBase64Chars)throw Error("Transport size mismatch");
const fill=(s,values)=>s.replace(/__([A-Z_]+)__/g,(all,key)=>Object.hasOwn(values,key)?values[key]:all);
mkdirSync("dist",{recursive:true});
writeFileSync("dist/raith-managed.html",fill(read("web/raith-managed.html"),{MANIFEST:JSON.stringify(manifest),BOOTSTRAP:read("storage/bootstrap.js")}));
for(const mode of ["inline","file","network"])writeFileSync("dist/raith-install-"+mode+".html",fill(read("web/module-install.html"),{MANIFEST:JSON.stringify(manifest),MODE:JSON.stringify(mode),INLINE:JSON.stringify(mode==="inline"?packed:null),WRITE_CORE:read("storage/write-core.js"),INSTALL_API:read("storage/install.js"),ABI_CHECK:read("storage/raith-abi.js")}));
