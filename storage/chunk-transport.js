// The transfer manifest is pinned by the caller, never by an incoming packet.
function createChunkTransport(idb,subtle,expected){
 const store=createAtumStore(idb,subtle);
 const {module:m,chunks,id,chunkChars,totalChars}=expected;
 if(expected.schema!==1||expected.codec!=="gzip+base64"||!/^[-a-zA-Z0-9_.:]{1,60}$/.test(m?.key)||!/^[a-f0-9]{64}$/.test(m.sha256)||!Number.isSafeInteger(chunkChars)||chunkChars<4||chunkChars>16384||chunkChars%4||id!==m.key+":"+m.sha256+":"+chunkChars||!Number.isSafeInteger(totalChars)||totalChars<=0||totalChars!==m.gzipBase64Chars||!Array.isArray(chunks)||chunks.length!==Math.ceil(totalChars/chunkChars)||chunks.some((c,i)=>c.index!==i||c.chars!==Math.min(chunkChars,totalChars-i*chunkChars)||!/^[a-f0-9]{8}$/.test(c.fnv1a32)))throw Error("Invalid transfer manifest");
 const key="transfer:"+id;
 const empty=()=>({schema:1,transfer:id,parts:{}});
 function validate(p){
  if(!p||p.transfer!==id||!Number.isSafeInteger(p.index)||p.index<0||p.index>=chunks.length||typeof p.data!=="string")throw Error("Invalid packet identity");
  const c=chunks[p.index];
  if(p.data.length!==c.chars||!(/^[A-Za-z0-9+/]+={0,2}$/).test(p.data)||chunkFNV(p.data)!==c.fnv1a32)throw Error("Packet integrity mismatch: "+p.index);
  if(p.index!==chunks.length-1&&p.data.includes("="))throw Error("Unexpected Base64 padding");
  return p;
 }
 function state(record){
  const r=record===undefined?empty():record;
  if(r.schema!==1||r.transfer!==id||!r.parts||typeof r.parts!=="object"||Array.isArray(r.parts))throw Error("Invalid staging record");
  for(const [i,data] of Object.entries(r.parts)){
   if(String(Number(i))!==i)throw Error("Invalid staged index");
   validate({transfer:id,index:Number(i),data});
  }
  return r;
 }
 function progress(record){
  const r=state(record),missing=chunks.filter(c=>!Object.hasOwn(r.parts,c.index)).map(c=>c.index);
  return {received:chunks.length-missing.length,total:chunks.length,missing,complete:missing.length===0};
 }
 async function status(){return progress(await store.read(key))}
 function parse(text){
  const s=text.trim();
  if(!s)throw Error("Paste packet JSON or the original full gzip Base64");
  if(s[0]==="{"||s[0]==="["){
   const v=JSON.parse(s);return (Array.isArray(v)?v:[v]).map(validate);
  }
  const raw=s.replace(/\s/g,"");
  if(raw.length!==totalChars)throw Error("Full Base64 length mismatch; use indexed JSON for partial packets");
  return chunks.map(c=>validate({transfer:id,index:c.index,data:raw.slice(c.index*chunkChars,c.index*chunkChars+c.chars)}));
 }
 async function accept(packets){
  if(!Array.isArray(packets)||!packets.length)throw Error("No packets");
  const incoming=packets.map(p=>({...validate(p)}));
  return store.transaction("readwrite",(s,done,fail)=>{
   const get=s.get(key);
   get.onsuccess=()=>{try{
    const r=state(get.result);let changed=false;
    for(const p of incoming){
     if(Object.hasOwn(r.parts,p.index)){
      if(r.parts[p.index]!==p.data)throw Error("Conflicting packet: "+p.index);
     }else{r.parts[p.index]=p.data;changed=true}
    }
    const result=progress(r);
    if(!changed){done(result);return}
    const put=s.put(r,key);put.onsuccess=()=>done(result);
   }catch(e){fail(e)}};
  },true);
 }
 async function assemble(){
  const r=state(await store.read(key));
  const p=progress(r);if(!p.complete)throw Error("Missing packets: "+p.missing.join(", "));
  const encoded=chunks.map(c=>r.parts[c.index]).join("");
  if(encoded.length!==totalChars)throw Error("Assembled length mismatch");
  return encoded;
 }
 async function install(validateAbi=()=>{}){
  const encoded=await assemble();
  const packed=Uint8Array.from(atob(encoded),x=>x.charCodeAt(0));
  if(typeof DecompressionStream!=="function")throw Error("GZIP unavailable");
  const bytes=new Uint8Array(await new Response(new Blob([packed]).stream().pipeThrough(new DecompressionStream("gzip"))).arrayBuffer());
  return createAtumInstaller(idb,subtle).install(m,bytes,validateAbi);
 }
 return {status,parse,accept,assemble,install};
}
