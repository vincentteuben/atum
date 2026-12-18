'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs/promises');
const os=require('node:os');
const path=require('node:path');
const {pathToFileURL}=require('node:url');
const {createHash,webcrypto}=require('node:crypto');
const vm=require('node:vm');
const ROOT=path.resolve(__dirname,'..');
const BITS=Buffer.from('0001800000118800000990000007e000000240000004200000081000001008000023c400004c320000b18d000145a2800233cc400407e0200ffffff000000000','hex');
const sha=b=>createHash('sha256').update(b).digest('hex');

async function sources(){
 const readme=await fs.readFile(path.join(ROOT,'README.md'),'utf8');
 const protocol=await fs.readFile(path.join(ROOT,'llms.txt'),'utf8');
 const demo=await fs.readFile(path.join(ROOT,'demo/spark.html'),'utf8');
 assert.ok(readme.startsWith('# ATUM\n\n<!-- ATUM-SPARK-CAPSULE-BEGIN -->'));
 assert.ok(protocol.startsWith('# ATUM / SPARK + FLAME\n\n<!-- ATUM-SPARK-CAPSULE-BEGIN -->'));
 const capsule=s=>s.split('<!-- ATUM-SPARK-CAPSULE-BEGIN -->')[1].split('<!-- ATUM-SPARK-CAPSULE-END -->')[0];
 const block=capsule(readme);
 assert.equal(capsule(protocol),block,'llms.txt and README capsule must be identical');
 // Execute the llms.txt capsule itself, not just the README copy.
 const html=capsule(protocol).match(/```html\n([\s\S]*?)\n```/)[1];
 assert.ok(html.length<6000,'single-fetch capsule size budget');
 const extract=(src,name)=>src.match(new RegExp('const '+name+'\\s*=\\s*"([A-Za-z0-9+/=]+)";'))[1];
 for(const name of ['wasm','logo']){
  const embedded=extract(html,name),canonical=extract(demo,name);
  assert.equal(embedded,canonical,`${name} differs from original demo`);
  const bytes=Buffer.from(embedded,'base64');
  assert.ok(html.includes('const '+name+'SHA="'+sha(bytes)+'";'),`${name} digest differs`);
  if(name==='logo')assert.deepEqual(bytes,BITS);
 }
 const wasm=extract(html,'wasm');
 const corrupt=html.replace(wasm,(wasm[0]==='A'?'B':'A')+wasm.slice(1));
 assert.notEqual(corrupt,html);
 return {html,corrupt,wasmSHA:sha(Buffer.from(wasm,'base64'))};
}
function expectedPixels(){return Array.from({length:512},(_,i)=>BITS[i>>3]&(128>>(i&7))?255:0);}
// Unit-level DOM/canvas harness for the exact embedded script; real WASM & SHA.
async function vmRun(html){
 const pixels=new Uint8Array(512),log={textContent:'READY'},button={disabled:false};
 const ctx={fillStyle:'#000',fillRect(x,y,w,h){for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)pixels[j*32+i]=this.fillStyle==='#fff'?255:0;}};
 const screen={width:32,height:16,getContext(){return ctx;}};
 const sandbox={WebAssembly,crypto:webcrypto,atob,Uint8Array,DataView,Array,document:{getElementById:id=>({boot:button,log,screen})[id]}};
 await vm.runInNewContext(html.match(/<script>([\s\S]*?)<\/script>/)[1],sandbox,{timeout:1000});
 return {log:log.textContent,pixels:[...pixels]};
}
async function browserRun({html,corrupt,wasmSHA}){
 const {chromium}=require('playwright');const {PNG}=require('pngjs');
 const dir=await fs.mkdtemp(path.join(os.tmpdir(),'atum-readme-spark-'));
 const files=[path.join(dir,'spark.html'),path.join(dir,'corrupt.html')];
 await Promise.all([fs.writeFile(files[0],html),fs.writeFile(files[1],corrupt)]);
 const browser=await chromium.launch({headless:true});
 try{
  const context=await browser.newContext({offline:true});
  const requests=[];context.on('request',r=>{if(/^https?:/.test(r.url()))requests.push(r.url());});
  await context.route(/^https?:\/\//,route=>route.abort());
  const page=await context.newPage();
  await page.goto(pathToFileURL(files[0]).href);
  await page.waitForFunction(()=>document.querySelector('#log')?.textContent.includes('SPARK PASS | 0x1337'),null,{timeout:15000});
  const result=await page.locator('#log').innerText();
  assert.match(result,/64 bytes verified \| 512 pixels/);assert.ok(result.includes(wasmSHA));
  const uri=await page.locator('#screen').evaluate(e=>e.toDataURL('image/png'));
  const p=PNG.sync.read(Buffer.from(uri.split(',')[1],'base64'));assert.equal(p.width,32);assert.equal(p.height,16);
  for(const [i,c] of expectedPixels().entries())assert.deepEqual([...p.data.subarray(4*i,4*i+4)],[c,c,c,255],`pixel ${i}`);
  await page.goto(pathToFileURL(files[1]).href);
  await page.waitForFunction(()=>document.querySelector('#log')?.textContent==='SPARK FAIL | WASM SHA-256 mismatch',null,{timeout:15000});
  assert.deepEqual(requests,[],'capsule made a network request');
  console.log('README/llms.txt SPARK BROWSER PASS | offline | original WASM SHA-256 | 0x1337 | 64 bytes | pixel-exact 512/512 | corrupt payload rejected');
  await context.close();
 }finally{await browser.close();await fs.rm(dir,{recursive:true,force:true});}
}
async function main(){
 const src=await sources();const good=await vmRun(src.html);assert.match(good.log,/SPARK PASS \| 0x1337/);assert.ok(good.log.includes(src.wasmSHA));assert.deepEqual(good.pixels,expectedPixels());
 const bad=await vmRun(src.corrupt);assert.equal(bad.log,'SPARK FAIL | WASM SHA-256 mismatch');assert.ok(bad.pixels.every(x=>x===0));
 console.log('README/llms.txt SPARK WASM/DOM harness PASS | original payload | 0x1337 | 64 bytes | 512 pixel oracle | corrupt payload rejected');
 if(!process.argv.includes('--vm-only'))await browserRun(src);
}
main().catch(e=>{console.error(e);process.exitCode=1;});
