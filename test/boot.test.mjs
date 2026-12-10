import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
async function verify(bytes) {
  const module=await WebAssembly.compile(bytes);
  assert.equal(WebAssembly.Module.imports(module).length,0);
  const instance=await WebAssembly.instantiate(module,{});
  assert.equal(typeof instance.exports.atum_boot,'function');
  assert.equal(instance.exports.atum_boot(),0x1337);
  console.log('PASS | '+bytes.length+' bytes | real WASM returned 0x1337');
}
function embedded(path) {
  const html=readFileSync(path,'utf8');
  return new Uint8Array(JSON.parse(html.match(/new Uint8Array\((\[[\d,\s]+\])\)/)[1]));
}
const compiled=readFileSync('dist/atum.wasm');
await verify(compiled);
assert.deepEqual([...embedded('dist/atum.html')],[...compiled]);
await verify(embedded('dist/atum.html'));
await verify(embedded('demo/atum.html'));

await verify(embedded('demo/atum-install.html'));
