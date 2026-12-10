import {readFileSync,writeFileSync,mkdirSync} from "node:fs";
const read=p=>readFileSync(p,"utf8");
const manifest=JSON.parse(read("payload/manifest.json"));
const stage0=JSON.parse(read("demo/atum.html").match(/new Uint8Array\((\[[\d,\s]+\])\)/)[1]);
const packed=read("payload/raith-crown.gzip.b64").trim();
const template=read("web/raith-stage1.html");
mkdirSync("dist",{recursive:true});
for(const [name,inline] of [["inline",packed],["network",null]]){
 const html=template.replace("__LOGO__",read("design/atum.svg")).replace("__STAGE0__",JSON.stringify(stage0)).replace("__MANIFEST__",JSON.stringify(manifest)).replace("__INLINE__",JSON.stringify(inline));
 writeFileSync("dist/raith-"+name+".html",html);
}
