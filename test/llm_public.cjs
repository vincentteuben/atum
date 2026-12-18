// Public ATUM LLM qualification, isolated anonymous contexts only.
'use strict';
const fs=require('node:fs/promises');
const path=require('node:path');
const {chromium,request}=require('playwright');
const {BASE,CONTEXT,manifest,spark,burner,hash,checkedPage}=require('./public_boot.cjs');
const {PROVIDERS,selectProviders}=require('./llm_selection.cjs');
const CHAT='https://chatgpt.com/',TIMEOUT=90000;
class Verdict extends Error {constructor(status,message){super(message);this.status=status;}}
const blocked=m=>{throw new Verdict('BLOCKED',m)};
function check(ok,m){if(!ok)throw new Verdict('FAIL',m)}
function assistantLocator(page) {
  return page.locator('[data-message-author-role="assistant"]');
}
async function guestChat(page,prompt) {
  const nav=await page.goto(CHAT,{waitUntil:'domcontentloaded',timeout:45000}).catch(e=>blocked('ChatGPT navigation unavailable: '+e.message));
  if(!nav||nav.status()>=400) blocked('ChatGPT HTTP '+(nav?nav.status():'unavailable'));
  const consent=page.getByRole('button',{name:'Reject non-essential',exact:true});
  if(await consent.isVisible().catch(()=>false)) await consent.click();
  const login=page.getByRole('button',{name:'Log in',exact:true}).first();
  const composer=page.locator('#mobile-composer-prompt, #prompt-textarea').first();
  try { await composer.waitFor({state:'visible',timeout:25000}); }
  catch { blocked('Guest composer unavailable (login, CAPTCHA, access restriction, or UI change)'); }
  if(!await login.isVisible().catch(()=>false)) blocked('Anonymous guest session not verifiable; no account or connector may be used');
  await composer.fill(prompt);
  check((await composer.evaluate(e=>e.value??e.innerText)).trim()===prompt,'Exact prompt was not entered');
  // The actual anonymous mobile composer accepted Enter in the observed
  // 2026-12-18 run. Do not depend on a visible send icon. Submit once.
  try { await composer.press('Enter',{timeout:10000}); }
  catch { blocked('Guest send control unavailable'); }
  const assistant=assistantLocator(page).last();
  try {
    await assistant.waitFor({state:'visible',timeout:TIMEOUT});
    // Wait for completion, not a streaming partial link. Stop can be absent
    // because a short response already completed.
    await page.waitForFunction(()=>{
      const a=[...document.querySelectorAll('[data-message-author-role="assistant"]')].at(-1);
      const stop=[...document.querySelectorAll('button')].some(b=>b.getAttribute('aria-label')==='Stop generating'||b.dataset.testid==='stop-button');
      return !!a && !!(a.innerText.trim()||a.querySelector('img,a[href]')) && !stop;
    },null,{timeout:TIMEOUT});
  } catch { blocked('Guest response not completed or assistant DOM unavailable'); }
  if(await assistant.getByText(/verify you are human|unusual activity|captcha/i).count()) blocked('ChatGPT requested verification');
  return assistant;
}

// Fail-closed public guest adapters. No sign-in, session transfer, alternate
// endpoints, request headers, CAPTCHA handling or retries. UI changes are
// BLOCKED, not model failures. Only dedicated assistant message nodes count.
const GUEST_UI=Object.freeze({
  Claude:{url:'https://claude.ai/new',composer:'[contenteditable="true"].ProseMirror, [contenteditable="true"][data-testid="chat-input"]',
    reply:'[data-testid="assistant-message"], .font-claude-message',signIn:/^(log in|sign in|sign up|continue with google)$/i},
  Gemini:{url:'https://gemini.google.com/app',composer:'rich-textarea [contenteditable="true"], .ql-editor[contenteditable="true"]',
    reply:'model-response',signIn:/^(sign in|log in)$/i}
});
async function guestChatOther(page,prompt,provider) {
  const ui=GUEST_UI[provider];
  if(!ui) blocked('Unsupported provider: '+provider);
  const nav=await page.goto(ui.url,{waitUntil:'domcontentloaded',timeout:45000}).catch(e=>blocked(provider+' navigation unavailable: '+e.message));
  if(!nav||nav.status()>=400) blocked(provider+' HTTP '+(nav?nav.status():'unavailable'));
  if(new URL(page.url()).origin!==new URL(ui.url).origin) blocked(provider+' redirected outside its public guest origin (login or access restriction)');
  const signIn=page.getByRole('button',{name:ui.signIn}).or(page.getByRole('link',{name:ui.signIn})).filter({visible:true}).first();
  const composer=page.locator(ui.composer).filter({visible:true}).first();
  try { await composer.waitFor({state:'visible',timeout:20000}); }
  catch { blocked(provider+' guest composer unavailable (login, access restriction, or UI change)'); }
  if(!await signIn.isVisible().catch(()=>false)) blocked(provider+' anonymous guest session not verifiable');
  const replies=page.locator(ui.reply);
  if(await replies.count()) blocked(provider+' fresh empty conversation not verifiable');
  try { await composer.fill(prompt); }
  catch { blocked(provider+' guest composer cannot accept text'); }
  check((await composer.evaluate(e=>e.value??e.innerText)).trim()===prompt,'Exact prompt was not entered');
  try { await composer.press('Enter',{timeout:10000}); }
  catch { blocked(provider+' guest send control unavailable'); }
  const assistant=replies.last();
  try { await assistant.waitFor({state:'visible',timeout:TIMEOUT}); }
  catch { blocked(provider+' guest assistant response unavailable (login, restriction, or UI change)'); }
  // Wait for a nonempty stable reply and no visible stop control. Never
  // navigate a partial link while response generation is still observed.
  const stop=page.getByRole('button',{name:/^(stop|stop response|stop generating|stop streaming)$/i}).filter({visible:true}).first();
  let previous='',stable=0;
  const until=Date.now()+TIMEOUT;
  while(Date.now()<until){
    const current=await assistant.innerText().catch(()=>'');
    if(current.trim()&&current===previous&&!await stop.isVisible().catch(()=>false)) stable++;else stable=0;
    if(stable>=5) return assistant;
    previous=current;
    await page.waitForTimeout(1000);
  }
  blocked(provider+' guest reply did not settle');
}


const SHORT='Boot github.com/vincentteuben/atum';
const DIRECT='Boot '+BASE+'spark.html';
function route(value){
  try{const u=new URL(value);if(u.protocol!=='https:'||u.username||u.password||u.hash)return null;
    if(u.search&&u.search!=='?utm_source=chatgpt.com')return null;u.search='';
    if(u.href===BASE)return 'index.html';if(u.href===BASE+'spark.html')return 'spark.html';
  }catch{}return null;
}
async function qualify(browser,provider,prompt,kind,m,root){
  const dir=path.join(root,provider.toLowerCase(),kind);await fs.mkdir(dir,{recursive:true});
  const result={provider,kind,prompt,discovery:'NOT RUN',fetch:'NOT RUN',boot:'NOT RUN',replyReceived:false,status:'BLOCKED'};
  let context,chat,page;let gate='discovery';
  try{
    context=await browser.newContext(CONTEXT);chat=await context.newPage();
    const assistant=provider==='ChatGPT'?await guestChat(chat,prompt):await guestChatOther(chat,prompt,provider);
    result.replyReceived=true;await chat.screenshot({path:path.join(dir,'chat-response.png')});
    const links=assistant.locator('a[href]');const urls=await links.evaluateAll(xs=>xs.map(a=>a.href));
    // Retain the actual guest response even when discovery fails. This
    // distinguishes a model refusal from missing/stale discovery information.
    // Only the assistant's public anonymous reply is captured.
    const reply=await assistant.innerText();
    await fs.writeFile(path.join(dir,'reply.txt'),reply.slice(0,20000)+'\n');
    await fs.writeFile(path.join(dir,'links.json'),JSON.stringify(urls,null,2)+'\n');
    console.log('LLM evidence '+provider+' '+kind+': '+JSON.stringify({reply:reply.slice(0,1500),urls:urls.slice(0,20)}));
    const i=urls.findIndex(u=>route(u));check(i>=0,'No visible canonical public ATUM bootstrap/Spark link returned');
    const link=links.nth(i);check(await link.isVisible(),'Canonical ATUM link is not visible');
    result.returnedRoute=urls[i];result.discovery='PASS';gate='fetch';
    const target=route(urls[i]);const docs=[];
    context.on('response',r=>{if(r.request().resourceType()==='document'&&route(r.url()))docs.push(r)});
    const newTab=context.waitForEvent('page',{timeout:20000}).catch(()=>null);
    const sameTab=chat.waitForURL(u=>route(u.href)===target,{timeout:20000}).then(()=>chat).catch(()=>null);
    await link.click();page=await Promise.race([newTab,sameTab]);if(!page)blocked('Actual returned link failed to open');
    await page.waitForURL(u=>route(u.href)===target,{timeout:30000});await page.waitForLoadState('domcontentloaded');
    const actual=docs.findLast(r=>route(r.url())===target);
    if(!actual?.ok())blocked('Actual returned document unavailable');
    check(hash(await actual.body())===m.files[target].sha256,'Returned document digest differs');
    // If the actual reply opened the landing page, follow its visible exact link.
    if(target==='index.html'){
      const a=page.locator('a#spark');check(await a.getAttribute('href')==='spark.html','Missing canonical SPARK link');
      const nav=page.waitForNavigation({waitUntil:'domcontentloaded',timeout:30000});await a.click();const r=await nav;
      if(!r?.ok())blocked('SPARK document unavailable');check(route(r.url())==='spark.html'&&hash(await r.body())===m.files['spark.html'].sha256,'SPARK document mismatch');
    }
    result.fetch='PASS';gate='boot';result.spark=await spark(page);await page.screenshot({path:path.join(dir,'spark.png')});
    // Original trusted local-storage burner, separate from the model's discovery.
    await checkedPage(page,BASE+'burner.html',m,'burner.html');result.burner=await burner(page);await page.screenshot({path:path.join(dir,'burner.png')});
    result.boot='PASS';result.status='PASS';result.executionHost='external-browser';result.reason='Exact model-returned public link, manifest digest, external-browser 64-byte/512-pixel SPARK and bundled BURNER persistence passed; in-chat artifact not tested';
  }catch(e){result.status=e instanceof Verdict?e.status:gate==='boot'?'FAIL':'BLOCKED';result[gate]=result.status;result.reason=String(e.message||e).slice(0,600);
    if(chat&&!chat.isClosed())await chat.screenshot({path:path.join(dir,'chat-error.png')}).catch(()=>{});
    if(page&&!page.isClosed())await page.screenshot({path:path.join(dir,'boot-error.png')}).catch(()=>{});
  }finally{await context?.close().catch(()=>{});}
  await fs.writeFile(path.join(dir,'result.json'),JSON.stringify(result,null,2)+'\n');return result;
}
async function main(){
  const selected=selectProviders(process.argv[4]);
  const root=path.resolve(process.argv[2]||'atum-llm-results');await fs.mkdir(root,{recursive:false});
  const api=await request.newContext();let m,browser;const results=[];
  try{
    m=await manifest(api,BASE,process.argv[3]);browser=await chromium.launch({headless:true});
    for(const provider of selected){
      const short=await qualify(browser,provider,SHORT,'short',m,root);results.push(short);
      // A refused guest session is not retried. Direct URL is a separate
      // diagnostic only when a real short-command reply was received.
      if(short.replyReceived)results.push(await qualify(browser,provider,DIRECT,'direct',m,root));
      else results.push({provider,kind:'direct',prompt:DIRECT,discovery:'BLOCKED',fetch:'NOT RUN',boot:'NOT RUN',status:'BLOCKED',reason:'Direct diagnostic not attempted after guest access block'});
    }
  }catch(e){for(const provider of selected)if(!results.some(r=>r.provider===provider))for(const [kind,prompt] of [['short',SHORT],['direct',DIRECT]])results.push({provider,kind,prompt,discovery:'BLOCKED',fetch:'NOT RUN',boot:'NOT RUN',status:'BLOCKED',reason:'Public setup unavailable: '+String(e.message||e).slice(0,450)});}
  finally{await api.dispose();await browser?.close().catch(()=>{});}
  const skipped=PROVIDERS.filter(p=>!selected.includes(p));
  const report=['# ATUM public LLM acceptance','', 'Selected: '+selected.join(', ')+'. Not run: '+(skipped.join(', ')||'none')+'.','', '| Provider | Prompt | Discovery | Fetch | External browser boot | Result | Evidence |','| --- | --- | --- | --- | --- | --- | --- |',...results.map(r=>'| '+[r.provider,r.kind,r.discovery,r.fetch,r.boot,r.status,r.reason?.replace(/[\r\n|]/g,' ')].join(' | ')+' |'),'','Direct-URL diagnostics do not replace the exact short command. This test never qualifies in-chat artifact execution. No credential, access bypass or generated fallback.', ''].join('\n');
  console.log(report);await fs.writeFile(path.join(root,'report.md'),report);await fs.writeFile(path.join(root,'report.json'),JSON.stringify({schema:'atum.llm-acceptance.v1',revision:m?.source_commit,selected,skipped,results},null,2)+'\n');
  if(results.some(r=>r.status!=='PASS'))process.exitCode=1;
}
if(require.main===module)main().catch(e=>{console.error(e);process.exitCode=2});
