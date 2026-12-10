import {readFileSync,writeFileSync,mkdirSync} from "node:fs";
import {makeFixture,fnv,b64} from "../transport/fixture.mjs";
const read=p=>readFileSync(p,"utf8");
const base=JSON.parse(read("demo/atum.html").match(/new Uint8Array\((\[[\d,\s]+\])\)/)[1]);
const catalog=JSON.parse(read("transport/manifest.json"));
const template=read("transport/lab.html"),logo=read("design/atum.svg");
mkdirSync("dist/transport",{recursive:true});
for(const {size} of catalog.sizes){
 const a=makeFixture(size,base),data=b64(a);
 for(const mode of ["inline","chunked","local-control"]){
  const fixture=mode==="local-control"?null:JSON.parse(read("transport/fixtures/"+size+"-"+mode+".json"));
  const expected={schema:1,size,mode,fnv1a32:fnv(a),base64Chars:data.length,...(mode==="inline"?{payload:data}:{chunks:data.match(/.{1,1024}/g).map((text,index)=>({index,text}))})};
  if(fixture&&JSON.stringify(fixture)!==JSON.stringify(expected))throw Error("Fixture drift "+size+" "+mode);
  const html=template.replace("__LOGO__",logo).replace("__STAGE0__",JSON.stringify(base)).replace("__CATALOG__",JSON.stringify(catalog)).replace("__FIXTURE__",JSON.stringify(fixture)).replace("__SELECTION__",JSON.stringify({size,mode}));
  writeFileSync("dist/transport/lab-"+size+"-"+mode+".html",html);
 }
}
