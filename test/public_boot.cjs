'use strict';
const assert=require('node:assert/strict');
const crypto=require('node:crypto');
const {PNG}=require('pngjs');
const {chromium,request}=require('playwright');
const BASE='https://vincentteuben.github.io/atum/';
const BITS=Buffer.from('0001800000118800000990000007e000000240000004200000081000001008000023c400004c320000b18d000145a2800233cc400407e0200ffffff000000000','hex');
const hash=b=>crypto.createHash('sha256').update(b).digest('hex');
const CONTEXT={viewport:{width:1280,height:900},storageState:{cookies:[],origins:[]},acceptDownloads:false};
async function manifest(api,base,revision){
  const r=await api.get(base+'boot.json',{timeout:15000,maxRedirects:0});
  assert.ok(r.ok(),'boot manifest HTTP '+r.status());
  const m=await r.json();
  assert.equal(m.schema,'atum.public-boot.v1');assert.equal(m.url,BASE);
  assert.match(m.source_commit,/^[a-f0-9]{40}$/);if(revision)assert.equal(m.source_commit,revision,'deployment revision');
  assert.deepEqual(m.stages,{SPARK:'spark.html',FLAME:'flame.html',BURNER:'burner.html'});
  for(const name of ['index.html','spark.html','flame.html','transfer.html','burner.html','burner.wasm','kernel.img','llms.txt','LICENSE','sitemap.xml']){
    const result=await api.get(base+name,{timeout:15000,maxRedirects:0});assert.ok(result.ok(),name+' HTTP '+result.status());
    const bytes=await result.body();assert.equal(bytes.length,m.files[name].bytes,name+' bytes');assert.equal(hash(bytes),m.files[name].sha256,name+' SHA-256');
  }
  return m;
}
async function checkedPage(page,url,m,name){
  const r=await page.goto(url,{waitUntil:'domcontentloaded',timeout:30000});
  assert.ok(r?.ok(),`${name} HTTP ${r?.status()}`);assert.equal(hash(await r.body()),m.files[name].sha256,name+' document digest');
}
async function spark(page){
  await page.getByRole('button',{name:'IGNITE SPARK',exact:true}).click();
  await page.waitForFunction(()=>document.querySelector('#log')?.textContent.includes('SPARK PASS | 0x1337'),null,{timeout:15000});
  assert.match(await page.locator('#log').innerText(),/64 bytes verified/);
  const uri=await page.locator('#screen').evaluate(e=>e.toDataURL('image/png'));
  const p=PNG.sync.read(Buffer.from(uri.split(',')[1],'base64'));assert.equal(p.width,32);assert.equal(p.height,16);
  for(let i=0;i<512;i++){const c=BITS[i>>3]&(128>>(i&7))?255:0;assert.deepEqual([...p.data.subarray(4*i,4*i+4)],[c,c,c,255],`pixel ${i}`);}
  return {magic:'0x1337',bytes:64,pixels:512,sha256:hash(p.data)};
}
async function burner(page){
  await page.getByRole('button',{name:'IGNITE BURNER',exact:true}).click();
  await page.waitForFunction(()=>document.querySelector('#log')?.textContent.includes('BURNER PASS'),null,{timeout:15000});
  assert.match(await page.locator('#log').innerText(),/Independent WASM kernel returned 42/);
  await page.reload({waitUntil:'domcontentloaded'});
  await page.getByRole('button',{name:'BOOT STORED KERNEL',exact:true}).click();
  await page.waitForFunction(()=>document.querySelector('#log')?.textContent.includes('BURNER PASS'),null,{timeout:15000});
  const log=await page.locator('#log').innerText();assert.match(log,/Stored byte read/);assert.match(log,/Independent WASM kernel returned 42/);
  return {kernelResult:42,reloadPersistence:true};
}
async function run(base,revision){
  const api=await request.newContext();let browser;
  try{
    const m=await manifest(api,base,revision);
    console.log('FETCH PASS | manifest and all 10 SHA-256 digests | '+m.source_commit);
    browser=await chromium.launch({headless:true});const context=await browser.newContext(CONTEXT);
    try{
      const page=await context.newPage();await checkedPage(page,base,m,'index.html');
      assert.equal(await page.locator('a#spark').getAttribute('href'),'spark.html');
      await checkedPage(page,base+'spark.html',m,'spark.html');console.log('SPARK PASS',await spark(page));
      await checkedPage(page,base+'burner.html',m,'burner.html');console.log('BURNER PASS',await burner(page));
    }finally{await context.close();}
  }finally{await api.dispose();await browser?.close();}
}
module.exports={BASE,CONTEXT,manifest,checkedPage,spark,burner,hash};
if(require.main===module)run(process.argv[2]||BASE,process.argv[3]).catch(e=>{console.error(e);process.exitCode=1;});
