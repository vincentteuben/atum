// Installer API: call only from explicit user-requested installation flow.
function createAtumInstaller(idb,subtle){
 const store=createAtumStore(idb,subtle);
 async function install(manifest,data,validate=()=>{}){
  const pinned=Object.freeze({...manifest});
  const verified=await store.verify(pinned,data);
  await validate(verified.module);
  const candidate={manifest:{...pinned},bytes:verified.bytes};
  // Atomic add-or-keep. Never overwrite another revision or an existing record.
  const outcome=await store.transaction("readwrite",(s,done,fail)=>{
   const get=s.get(pinned.key);
   get.onsuccess=()=>{
    if(get.result!==undefined){
     if(get.result?.manifest?.sha256!==pinned.sha256){fail(Error("Module key already occupied: "+pinned.key));return}
     done("already installed");return;
    }
    const add=s.add(candidate,pinned.key);add.onsuccess=()=>done("installed");
   };
  },true);
  await store.load(pinned.key,pinned);
  return outcome;
 }
 return {install,read:store.read,exists:store.exists,list:store.list,load:store.load};
}
