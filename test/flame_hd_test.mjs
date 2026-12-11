import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { execFileSync } from "node:child_process";
const spark=Buffer.from(execFileSync(process.env.PYTHON||"python3",[
    "-c","from tools.check import logo_bytes; print(logo_bytes().hex())"
]).toString().trim(),"hex");
for(const path of process.argv.slice(2)){
    const html=readFileSync(path,"utf8");
    const m=await WebAssembly.compile(Buffer.from(html.match(/const wasm = "([^"]+)";/)[1],"base64"));
    assert.deepEqual(WebAssembly.Module.imports(m),[]);
    assert.deepEqual(Buffer.from(html.match(/const spark = "([^"]+)";/)[1],"base64"),spark);
    const e=(await WebAssembly.instantiate(m,{})).exports;
    const initial=new DataView(e.memory.buffer);
    assert.equal(initial.getUint16(e.atum_memory(),true),0);
    initial.setUint16(e.atum_memory(),0xdead,true);
    const bits=new Uint8Array(e.memory.buffer,e.atum_bitmap(),64);
    bits.set(spark.map(b=>b^255));
    assert.equal(e.atum_boot(),0x1337);
    assert.equal(initial.getUint16(e.atum_memory(),true),0x1337);
    assert.deepEqual(Buffer.from(bits),spark);
    for(const n of [4,1024,2048,1080*1080*4,2048*2048*4]){
        const src=e.__heap_base.value+16,dst=src+n+16,end=dst+n+16;
        const pages=Math.ceil((end-e.memory.buffer.byteLength)/65536);
        if(pages>0)e.memory.grow(pages);
        const a=new Uint8Array(e.memory.buffer);
        for(let i=0;i<n;i++)a[src+i]=(i*17+(i>>>8))&255;
        for(let i=0;i<n;i++)a[dst+i]=a[src+i]^255;
        const guards=[src-1,src+n,dst-1,dst+n];guards.forEach(i=>a[i]=0xa5);
        assert.equal(e.atum_flame_copy(dst,src,n),1);
        assert.deepEqual(a.subarray(dst,dst+n),a.subarray(src,src+n));
        for(let i=0;i<n;i++)assert.equal(a[src+i],(i*17+(i>>>8))&255);
        guards.forEach(i=>assert.equal(a[i],0xa5));
        assert.equal(new DataView(e.memory.buffer).getUint16(e.atum_memory(),true),0x1337);
    }
    console.log("FLAME HD PASS | "+path+" | 16 MiB max tested | real WASM");
}
