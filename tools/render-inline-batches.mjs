import {readFileSync,writeFileSync,mkdirSync} from "node:fs";
import {Script} from "node:vm";
export function renderInlineBatch(manifest,packets,core){
 const {module:m,id,chunkChars,totalChars,chunks}=manifest;
 if(!packets.length||packets.length>4||packets.some((p,i)=>p.transfer!==id||p.index!==packets[0].index+i||p.data.length!==chunks[p.index]?.chars))throw Error("Invalid inline batch");
 const first=packets[0].index,last=packets.at(-1).index;
 const hash=chunks.map(c=>c.fnv1a32).join("");
 const data=packets.map(p=>p.data).join("");
 return `<div style="background:#080510;color:#e5cc98;padding:14px;border-radius:12px;font:15px system-ui">
<strong>ATUM · ${m.key}</strong>
<p>Inline packets ${first}–${last} · ${chunks.length} total</p>
<button id="save" style="width:100%;min-height:48px;background:#166534;color:white;border:1px solid #86efac;border-radius:8px;font:bold 16px system-ui">Verify &amp; save packets ${first}–${last}</button>
<p id="status" role="status">Ready · explicit click required</p>
</div>
<script>
(()=>{
const m=${JSON.stringify(m)},id=${JSON.stringify(id)},chunkChars=${chunkChars},totalChars=${totalChars},hash=${JSON.stringify(hash)};
const chunks=Array.from({length:Math.ceil(totalChars/chunkChars)},(_,index)=>({index,chars:Math.min(chunkChars,totalChars-index*chunkChars),fnv1a32:hash.slice(index*8,index*8+8)}));
const expected={schema:1,codec:"gzip+base64",id,chunkChars,totalChars,module:m,chunks};
${core}
const first=${first},last=${last},payload=${JSON.stringify(data)};
const status=document.getElementById("status"),button=document.getElementById("save");
button.onclick=async()=>{
 button.disabled=true;
 try{
  const transport=createChunkTransport(indexedDB,globalThis.crypto?.subtle,expected);
  const packets=chunks.slice(first,last+1).map(c=>({transfer:id,index:c.index,data:payload.slice((c.index-first)*chunkChars,(c.index-first)*chunkChars+c.chars)}));
  if(payload.length!==packets.reduce((n,p)=>n+p.data.length,0))throw Error("Inline payload length mismatch");
  const p=await transport.accept(packets);
  status.textContent=p.received+" / "+p.total+(p.complete?" · Ready for explicit module installation":" · Next missing: "+p.missing[0]);
 }catch(e){status.textContent="FAIL: "+(e.message||e)}
 finally{button.disabled=false}
};
})();
</script>
`;
}
export function publishInlineBatches(manifest,packets,dir){
 const core=["storage/write-core.js","transport/chunk-protocol.js","storage/chunk-transport.js"].map(p=>readFileSync(p,"utf8")).join("\n");
 mkdirSync(dir,{recursive:true});
 for(let i=0;i<packets.length;i+=4){
  const batch=packets.slice(i,i+4),html=renderInlineBatch(manifest,batch,core);
  new Script(html.match(/<script>([\s\S]*?)<\/script>/)[1]);
  writeFileSync(dir+"/inline-"+String(i).padStart(3,"0")+"-"+String(i+batch.length-1).padStart(3,"0")+".html",html);
 }
}
