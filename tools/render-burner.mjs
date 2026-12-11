import {readFileSync,writeFileSync,mkdirSync} from "node:fs";
const read=p=>readFileSync(p,"utf8");
const fixture=JSON.stringify(JSON.parse(read("transport/burner-v1.json")));
const core=["storage/write-core.js","storage/install.js","transport/chunk-protocol.js","storage/chunk-transport.js"].map(read).join("\n");
const html=read("web/burner.html").replace("__FIXTURE__",()=>fixture).replace("__CORE__",()=>core);
mkdirSync("dist",{recursive:true});writeFileSync("dist/burner.html",html);
