// Generic, deterministic packetization of an existing gzip Base64 payload.
function chunkFNV(text){
 let h=2166136261;for(let i=0;i<text.length;i++)h=Math.imul(h^text.charCodeAt(i),16777619)>>>0;
 return h.toString(16).padStart(8,"0");
}
function makeTransfer(module,packed,chunkChars=1024){
 if(typeof packed!=="string"||!packed.length||packed.length%4||!/^[A-Za-z0-9+/]+={0,2}$/.test(packed))throw Error("Invalid gzip Base64");
 if(!Number.isSafeInteger(chunkChars)||chunkChars<4||chunkChars>16384||chunkChars%4)throw Error("Invalid chunk size");
 if(!/^[-a-zA-Z0-9_.:]{1,60}$/.test(module.key)||!/^[a-f0-9]{64}$/.test(module.sha256)||module.gzipBase64Chars!==packed.length)throw Error("Invalid module transport manifest");
 const id=module.key+":"+module.sha256+":"+chunkChars;
 const packets=[],chunks=[];
 for(let pos=0;pos<packed.length;pos+=chunkChars){
  const index=packets.length,data=packed.slice(pos,pos+chunkChars);
  packets.push({transfer:id,index,data});chunks.push({index,chars:data.length,fnv1a32:chunkFNV(data)});
 }
 return {manifest:{schema:1,codec:"gzip+base64",id,chunkChars,totalChars:packed.length,module,chunks},packets};
}
