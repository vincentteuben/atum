import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { execFileSync } from "node:child_process";
const expected = Buffer.from(execFileSync(process.env.PYTHON || "python3", [
    "-c", "from tools.check import logo_bytes; print(logo_bytes().hex())"
]).toString().trim(), "hex");
assert.equal(expected.length,64);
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
    }
    console.log("WASM PASS | "+path);
}
