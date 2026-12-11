// Explicit adapter for pinned modules with host imports; existing zero-import APIs remain strict.
function createAtumAdaptedModuleStore(idb,subtle,validate){
 const store=createAtumStore(idb,subtle);
 if(typeof validate!=="function")throw Error("Explicit module adapter required");
 async function verify(m,data){
  if(!m||m.schema!==1||!/^[-a-zA-Z0-9_.:]{1,60}$/.test(m.key)||!Number.isSafeInteger(m.abi)||m.abi<0||typeof m.kind!=="string"||!Number.isSafeInteger(m.bytes)||m.bytes<=0||!/^[a-f0-9]{64}$/.test(m.sha256)||!/^[a-f0-9]{8}$/.test(m.fnv1a32))throw Error("Invalid manifest");
  if(!(data instanceof ArrayBuffer)&&!ArrayBuffer.isView(data))throw Error("Expected module bytes");
  const bytes=Uint8Array.from(data instanceof ArrayBuffer?new Uint8Array(data):new Uint8Array(data.buffer,data.byteOffset,data.byteLength));
  let h=2166136261;for(const b of bytes)h=Math.imul(h^b,16777619)>>>0;
  if(bytes.length!==m.bytes||h.toString(16).padStart(8,"0")!==m.fnv1a32)throw Error("Module integrity mismatch");
  if(!subtle)throw Error("SHA-256 unavailable");
  const hash=Array.from(new Uint8Array(await subtle.digest("SHA-256",bytes)),x=>x.toString(16).padStart(2,"0")).join("");
  if(hash!==m.sha256)throw Error("SHA-256 mismatch");
  const module=await WebAssembly.compile(bytes);
  const instance=await validate(module);
  return {bytes,instance};
 }
 async function load(m){
  const record=await store.read(m.key);if(!record)throw Error("Module not installed: "+m.key);
  for(const k of ["key","schema","abi","kind","bytes","fnv1a32","sha256"])if(record.manifest?.[k]!==m[k])throw Error("Stored manifest mismatch: "+k);
  return verify(m,record.bytes);
 }
 async function install(m,data){
  const pinned=Object.freeze({...m});
  const verified=await verify(pinned,data);
  const result=await store.transaction("readwrite",(s,done,fail)=>{
   const get=s.get(pinned.key);get.onsuccess=()=>{
    if(get.result!==undefined){
     if(get.result?.manifest?.sha256!==pinned.sha256){fail(Error("Module key occupied"));return}
     done("already installed");return;
    }
    const add=s.add({manifest:pinned,bytes:verified.bytes},pinned.key);add.onsuccess=()=>done("installed");
   };
  },true);
  return {result,...await load(pinned)};
 }
 async function installTransfer(transport,m){
  const encoded=await transport.assemble();
  const packed=Uint8Array.from(atob(encoded),x=>x.charCodeAt(0));
  if(typeof DecompressionStream!=="function")throw Error("GZIP unavailable");
  const bytes=new Uint8Array(await new Response(new Blob([packed]).stream().pipeThrough(new DecompressionStream("gzip"))).arrayBuffer());
  return install(m,bytes);
 }
 return {load,install,installTransfer};
}
