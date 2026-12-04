import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';

const path = process.argv[2] ?? '.pio/build/wasm/atum.wasm';
const module = await WebAssembly.compile(await readFile(path));
assert.deepEqual(WebAssembly.Module.imports(module), []);
const { exports: w } = await WebAssembly.instantiate(module, {});
w.__wasm_call_ctors();
assert.equal(w.os_boot(), 1);
assert.equal(w.os_boot(), 1);
function exec(line) {
    const bytes=new TextEncoder().encode(line);
    new Uint8Array(w.memory.buffer,w.command_buffer(),w.command_buffer_capacity()).set(bytes);
    const ptr=w.command_exec(bytes.length);
    const memory=new Uint8Array(w.memory.buffer);
    return new TextDecoder().decode(memory.subarray(ptr,memory.indexOf(0,ptr)));
}
assert.equal(exec('APP START hello_touch'),'OK');
const width = w.display_width(), height = w.display_height();
assert.equal(width, 1280);
assert.equal(height, 720);
const pixels = new Uint16Array(w.memory.buffer, w.display_framebuffer(), width * height);
const pixel = (x, y) => pixels[y * width + x];
function frame(x, y, blackCount = 4096) {
    assert.equal(w.os_update(), 1);
    assert.equal(pixel(x, y), 0);
    assert.equal(pixels.reduce((n, p) => n + (p === 0), 0), blackCount);
    assert.ok(pixels.every(p => p === 0 || p === 0xffff));
    assert.equal(w.os_update(), 0);
}
frame(640, 360);
w.touch_set(1, 200, 200, 1);
frame(200, 200);
w.touch_set(2, 400, 400, 1);
w.touch_set(2, 500, 500, 2);
assert.equal(w.os_update(), 0);
w.touch_set(1, 800, 400, 2);
frame(800, 400);
assert.equal(pixel(200, 200), 0xffff);
w.touch_set(1, 900, 500, 0);
frame(900, 500);
w.touch_set(1, 600, 300, 2);
assert.equal(w.os_update(), 0);
w.touch_set(3, 100, 100, 1);
w.touch_set(3, 120, 120, 0);
frame(120, 120); // down + up between ticks
w.touch_set(4, -10, -20, 1);
frame(0, 0, 1024);
w.touch_set(4, 500, 500, 3);
assert.equal(w.os_update(), 0);
w.touch_set(5, 2000, 2000, 1);
frame(1279, 719, 1089);
console.log('PASS: boot, registry, framebuffer, drag, release, ownership, clipping, cancellation and dirty frames');
