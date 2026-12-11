// Generic synchronous browser target. No application knowledge or network access.
function atumStore(storage, name) {
    const CAP=1024*1024, PAGE=4096, cache=new Map();
    const key=p=>name+":"+p;
    let available=false;
    try {
        const k=name+":probe";
        storage.setItem(k,"1"); available=storage.getItem(k)==="1"; storage.removeItem(k);
    } catch(_) {}
    function page(p) {
        if(cache.has(p)) return cache.get(p);
        const s=storage.getItem(key(p));
        const a=s===null?new Uint8Array(PAGE):Uint8Array.from(atob(s),c=>c.charCodeAt(0));
        if(a.length!==PAGE) throw Error("Invalid storage page");
        cache.set(p,a);return a;
    }
    function commit(p,a) {
        storage.setItem(key(p),btoa(String.fromCharCode(...a)));
        cache.set(p,a);
    }
    return {
        capacity:()=>available?CAP:0,
        read(a) { try{return available&&a>=0&&a<CAP?page(a>>>12)[a%PAGE]:-1}catch(_){return -1} },
        write(a,v) {
            if(!available||a<0||a>=CAP||v<0||v>255)return 0;
            try {const p=a>>>12,n=page(p).slice();n[a%PAGE]=v;commit(p,n);return 1}catch(_){return 0}
        },
        // Explicit host-side installer; same persistent address space. Not a
        // new Bootloader method. Page batching avoids one storage flush per byte.
        install(address,bytes) {
            if(!available||!Number.isInteger(address)||address<0||address>CAP||bytes.length>CAP-address)return false;
            try {
                for(let i=0;i<bytes.length;) {
                    const a=address+i,p=a>>>12,off=a%PAGE,n=page(p).slice();
                    const count=Math.min(PAGE-off,bytes.length-i);
                    n.set(bytes.subarray(i,i+count),off);commit(p,n);i+=count;
                }
                return true;
            }catch(_){return false}
        }
    };
}
function atumBootloader(wasm, store, invoke) {
    let e, loaded=null;
    const run=invoke||function(bytes) {
        const module=new WebAssembly.Module(bytes);
        if(WebAssembly.Module.imports(module).length)throw Error("Kernel imports require an explicit host adapter");
        const instance=new WebAssembly.Instance(module,{});
        if(typeof instance.exports.kernel!=="function")throw Error("Missing kernel entry");
        return {result:instance.exports.kernel(),instance};
    };
    const imports={atum:{
        capacity:store.capacity,
        read:store.read,
        write:store.write,
        execute(ptr,size,resultPtr) {
            try {
                const bytes=new Uint8Array(e.memory.buffer,ptr,size).slice();
                const outcome=run(bytes);
                if(!Number.isInteger(outcome.result)||outcome.result<-2147483648||outcome.result>2147483647)return 0;
                new DataView(e.memory.buffer).setInt32(resultPtr,outcome.result,true);
                loaded=outcome.instance;return 1;
            }catch(_){return 0}
        }
    }};
    e=new WebAssembly.Instance(new WebAssembly.Module(wasm),imports).exports;
    return {
        tx:e.burner_tx, rx:e.burner_rx, capacity:e.burner_capacity,
        write:e.burner_write, read:e.burner_read,
        boot(address) {loaded=null;if(!e.burner_boot(address))return null;return {result:e.burner_result(),instance:loaded}}
    };
}
