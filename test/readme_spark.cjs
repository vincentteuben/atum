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
 const standalone=await fs.readFile(path.join(ROOT,'capsules/spark-v2.txt'),'utf8');
 const pin=(await fs.readFile(path.join(ROOT,'capsules/spark-v2.ref'),'utf8')).trim();
 const url='https://raw.githubusercontent.com/vincentteuben/atum/'+pin+'/capsules/spark-v2.txt';
 assert.match(pin,/^[a-f0-9]{40}$/);
 const demo=await fs.readFile(path.join(ROOT,'demo/spark.html'),'utf8');
 assert.ok(readme.startsWith('# ATUM\n\n<!-- ATUM-SPARK-ROUTE-BEGIN -->'));
 assert.ok(protocol.startsWith('# ATUM / SPARK + FLAME\n\n<!-- ATUM-SPARK-ROUTE-BEGIN -->'));
 for(const source of [readme,protocol])assert.ok(source.split('<!-- ATUM-SPARK-CAPSULE-BEGIN -->')[0].includes(url),'immutable route must precede inline capsule');
 const capsule=s=>s.split('<!-- ATUM-SPARK-CAPSULE-BEGIN -->')[1].split('<!-- ATUM-SPARK-CAPSULE-END -->')[0];
 const block=capsule(readme);
 assert.equal(capsule(protocol),block,'llms.txt and README capsule must be identical');
 assert.equal(capsule(standalone),block,'immutable standalone capsule must match both documents');
 // Execute the immutable standalone capsule after proving both documents match it.
 const html=capsule(standalone).match(/```html\n([\s\S]*?)\n```/)[1];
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
 const pixels=new Uint8Array(512),log={textContent:'READY'},button={disabled:false},count={textContent:'Successful boots: 0'};
 const ctx={fillStyle:'#000',fillRect(x,y,w,h){for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)pixels[j*32+i]=this.fillStyle==='#fff'?255:0;}};
 const screen={width:32,height:16,getContext(){return ctx;}};
 const sandbox={WebAssembly,crypto:webcrypto,atob,Uint8Array,DataView,Array,document:{getElementById:id=>({boot:button,log,screen,count})[id]}};
 await vm.runInNewContext(html.match(/<script>([\s\S]*?)<\/script>/)[1],sandbox,{timeout:1000});
 const first={log:log.textContent,pixels:[...pixels],count:count.textContent};
 await button.onclick();
 return {first,second:{log:log.textContent,pixels:[...pixels],count:count.textContent}};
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
  assert.equal(await page.locator('#count').innerText(),'Successful boots: 1');
  for(const n of [2,3]){
   await page.getByRole('button',{name:'IGNITE SPARK',exact:true}).click();
   await page.waitForFunction(n=>document.querySelector('#count')?.textContent==='Successful boots: '+n,n,{timeout:15000});
   assert.match(await page.locator('#log').innerText(),/SPARK PASS \| 0x1337/);
  }
  const result=await page.locator('#log').innerText();
  assert.match(result,/64 bytes verified \| 512 pixels/);assert.ok(result.includes(wasmSHA));
  const uri=await page.locator('#screen').evaluate(e=>e.toDataURL('image/png'));
  const p=PNG.sync.read(Buffer.from(uri.split(',')[1],'base64'));assert.equal(p.width,32);assert.equal(p.height,16);
  for(const [i,c] of expectedPixels().entries())assert.deepEqual([...p.data.subarray(4*i,4*i+4)],[c,c,c,255],`pixel ${i}`);
  await page.goto(pathToFileURL(files[1]).href);
  await page.waitForFunction(()=>document.querySelector('#log')?.textContent==='SPARK FAIL | WASM SHA-256 mismatch',null,{timeout:15000});
  assert.equal(await page.locator('#count').innerText(),'Successful boots: 0');
  await page.getByRole('button',{name:'IGNITE SPARK',exact:true}).click();
  await page.waitForFunction(()=>document.querySelector('#log')?.textContent==='SPARK FAIL | WASM SHA-256 mismatch',null,{timeout:15000});
  assert.equal(await page.locator('#count').innerText(),'Successful boots: 0');
  assert.deepEqual(requests,[],'capsule made a network request');
  console.log('README/llms.txt SPARK BROWSER PASS | offline | original WASM SHA-256 | 0x1337 | 64 bytes | pixel-exact 512/512 | boot counter 1/2/3 | corrupt payload stays 0');
  await context.close();
 }finally{await browser.close();await fs.rm(dir,{recursive:true,force:true});}
}
async function main(){
 const src=await sources();const good=await vmRun(src.html);
 for(const [i,result] of [good.first,good.second].entries()){assert.match(result.log,/SPARK PASS \| 0x1337/);assert.ok(result.log.includes(src.wasmSHA));assert.deepEqual(result.pixels,expectedPixels());assert.equal(result.count,'Successful boots: '+(i+1));}
 const bad=await vmRun(src.corrupt);for(const result of [bad.first,bad.second]){assert.equal(result.log,'SPARK FAIL | WASM SHA-256 mismatch');assert.ok(result.pixels.every(x=>x===0));assert.equal(result.count,'Successful boots: 0');}
 console.log('README/llms.txt SPARK WASM/DOM harness PASS | original payload | 0x1337 | 64 bytes | 512 pixel oracle | boot counter 1/2 | corrupt payload stays 0');
 if(!process.argv.includes('--vm-only'))await browserRun(src);
}
main().catch(e=>{console.error(e);process.exitCode=1;});
