import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
const mod=await WebAssembly.compile(await readFile(process.argv[2]??'.pio/build/wasm/atum.wasm'));
assert.deepEqual(WebAssembly.Module.imports(mod),[]);
const {exports:w}=await WebAssembly.instantiate(mod,{});
w.__wasm_call_ctors(); assert.equal(w.os_boot(),1);
assert.equal(w.os_update(),1);
const pix=new Uint16Array(w.memory.buffer,w.display_framebuffer(),1280*720);
const at=(x,y)=>pix[y*1280+x];
const green=0x1347,red=0xe1a6; // quantized ARGB colors
function rgb565(c){return ((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31);}
assert.equal(at(660,380),rgb565(0xff14683c));
assert.equal(at(780,380),rgb565(0xffe53636));
w.host_tick(1000); assert.equal(w.os_update(),0); assert.equal(w.audio_take(),0);
w.touch_set(1,660,380,1); w.touch_set(1,660,380,0);
for(let i=0;i<3;i++){w.host_tick(140);assert.equal(w.os_update(),1);}
assert.equal(at(780,380),rgb565(0xff14683c));
assert.equal(w.audio_take(),4410); assert.equal(w.audio_rate(),44100);
const pcm=new Int16Array(w.memory.buffer,w.audio_buffer(),4410);
let rises=0; for(let i=1;i<pcm.length;++i) if(pcm[i-1]<=0&&pcm[i]>0) ++rises;
assert.ok(rises>=18&&rises<=21);
w.touch_set(2,700,400,1); w.touch_set(2,700,250,2); w.touch_set(2,700,250,0);
w.host_tick(140); assert.equal(w.os_update(),1);
assert.equal(at(780,340),rgb565(0xff14683c));
console.log('PASS Snake boot, KEHMRA pixels, timing, fruit, PCM and swipe');
