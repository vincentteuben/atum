import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { execFileSync } from "node:child_process";
const expected = Buffer.from(execFileSync(process.env.PYTHON || "python3", [
    "-c", "from tools.check import logo_bytes; print(logo_bytes().hex())"
]).toString().trim(), "hex");
assert.equal(expected.length,64);
function flameExpected(logo, size) {
    return Uint8Array.from({length:size}, (_,i) => {
        const row = (i >> 4) - (size === 2048 ? 32 : 0);
        if (row < 0 || row >= 64) return 0;
        const b = logo[(row >> 2)*4 + ((i % 16) >> 2)];
        const shift = 6 - 2*(i % 4);
        return ((b >> shift) & 2 ? 240 : 0) | ((b >> shift) & 1 ? 15 : 0);
    });
}

for (const path of process.argv.slice(2)) {
    const html = readFileSync(path,"utf8");
    const bytes = Buffer.from(html.match(/const wasm = "([^"]+)";/)[1],"base64");
    assert.deepEqual(Buffer.from(html.match(/const logo = "([^"]+)";/)[1],"base64"),expected);
    const module = await WebAssembly.compile(bytes);
    assert.deepEqual(WebAssembly.Module.imports(module),[]);
    for (let instance=0;instance<2;instance++) {
        const e = (await WebAssembly.instantiate(module,{})).exports;
        const ram = new DataView(e.memory.buffer);
        const magic = e.atum_memory();
        const bitmap = new Uint8Array(e.memory.buffer,e.atum_bitmap(),64);
        assert.equal(ram.getUint16(magic,true),0);
        assert.deepEqual([...bitmap],Array(64).fill(0));
        for (let pass=0;pass<3;pass++) {
            ram.setUint16(magic,0xdead+pass,true);
            bitmap.set(expected.map(b=>b^255));
            assert.equal(e.atum_boot(),0x1337);
            assert.equal(ram.getUint16(magic,true),0x1337);
            assert.deepEqual(Buffer.from(bitmap),expected);
        }
        for (const size of [1024,2048]) {
            const oracle = flameExpected(expected,size);
            const ptr = e.atum_flame_ram();
            const mem = new Uint8Array(e.memory.buffer);
            const data = mem.subarray(ptr,ptr+size);
            mem[ptr-1]=0xa5; mem[ptr+size]=0x5a;
            data.set(oracle.map(b=>b^255));
            assert.equal(e.atum_flame(size,1000),1000);
            assert.deepEqual(data,oracle);
            assert.equal(mem[ptr-1],0xa5);
            assert.equal(mem[ptr+size],0x5a);
            assert.equal(e.atum_flame(size,1000),0);
            data[size-1]^=1;
            assert.equal(e.atum_flame(size,1000),1000);
            assert.deepEqual(data,oracle);
        }
        assert.equal(e.atum_flame(1023,1000),0);
        assert.equal(e.atum_flame(1024,1001),0);
    }
    console.log("WASM PASS | "+path);
}
