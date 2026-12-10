// ATUM module store: transaction core for explicit installation.
function createAtumStore(idb, subtle){
 const DB="ATUM_BOOT", STORE="modules";
 function open(allowCreate=false){
  return new Promise((resolve,reject)=>{
   const req=idb.open(DB);let aborted=false,blocked=false;
   req.onupgradeneeded=()=>{if(!allowCreate||blocked){aborted=true;req.transaction.abort()}else req.result.createObjectStore(STORE)};
   req.onerror=()=>reject(aborted?Error(DB+" missing; creation aborted"):req.error||Error("Storage unavailable"));
   req.onblocked=()=>{blocked=true;reject(Error("Storage blocked"))};
   req.onsuccess=()=>{if(blocked)req.result.close();else resolve(req.result)};
  });
 }
 async function transaction(mode,operation,allowCreate=false){
  const db=await open(allowCreate);
  try{return await new Promise((resolve,reject)=>{
   const tx=db.transaction(STORE,mode);
   let result, failure;
   tx.oncomplete=()=>resolve(result);
   tx.onerror=tx.onabort=()=>reject(failure||tx.error||Error("Storage transaction failed"));
   try{operation(tx.objectStore(STORE),v=>{result=v},e=>{failure=e;tx.abort()})}catch(e){failure=e;tx.abort()}
  })}finally{db.close()}
 }
 function validKey(key){if(typeof key!=="string"||!/^[-a-zA-Z0-9_.:]{1,160}$/.test(key))throw Error("Invalid module key")}
 async function read(key){validKey(key);return transaction("readonly",(s,done)=>{const r=s.get(key);r.onsuccess=()=>done(r.result)})}
 async function exists(key){return (await read(key))!==undefined}
 async function list(){return transaction("readonly",(s,done)=>{const r=s.getAllKeys();r.onsuccess=()=>done(r.result)})}
 function asBytes(v){
  if(v instanceof ArrayBuffer)return new Uint8Array(v);
  if(ArrayBuffer.isView(v))return new Uint8Array(v.buffer,v.byteOffset,v.byteLength);
  throw Error("Expected binary module bytes");
 }
 function fnv32(b){let h=2166136261;for(const x of b)h=Math.imul(h^x,16777619)>>>0;return h.toString(16).padStart(8,"0")}
 function checkManifest(m){
  if(!m||m.schema!==1||!Number.isSafeInteger(m.bytes)||m.bytes<=0||!Number.isSafeInteger(m.abi)||m.abi<0||typeof m.kind!=="string"||!/^[a-f0-9]{64}$/.test(m.sha256)||!/^[a-f0-9]{8}$/.test(m.fnv1a32))throw Error("Invalid module manifest");
  validKey(m.key);
 }
 async function verify(m,data){
  checkManifest(m);const bytes=Uint8Array.from(asBytes(data));
  if(bytes.length!==m.bytes||fnv32(bytes)!==m.fnv1a32)throw Error("Module integrity mismatch: "+m.key);
  if(!subtle)throw Error("SHA-256 unavailable");
  const digest=Array.from(new Uint8Array(await subtle.digest("SHA-256",bytes)),x=>x.toString(16).padStart(2,"0")).join("");
  if(digest!==m.sha256)throw Error("SHA-256 mismatch: "+m.key);
  const module=await WebAssembly.compile(bytes);
  if(WebAssembly.Module.imports(module).length)throw Error("Unexpected module imports");
  return {bytes,module};
 }
 async function load(key,expected){
  checkManifest(expected);if(key!==expected.key)throw Error("Module key mismatch");
  const record=await read(key);if(!record)throw Error("Module not installed: "+key);
  for(const k of ["key","schema","abi","kind","bytes","fnv1a32","sha256"])if(record.manifest?.[k]!==expected[k])throw Error("Stored manifest mismatch: "+k);
  return verify(expected,record.bytes);
 }
 return {read,exists,list,load,verify,transaction};
}
