export function renderInlineSpectacle(html,packed){
 if(!/^[A-Za-z0-9+/]+={0,2}$/.test(packed)||packed.length!==130348)throw Error("Invalid pinned inline payload");
 const replace=(a,b)=>{if(!html.includes(a))throw Error("Inline launcher contract changed: "+a.slice(0,70));html=html.replace(a,()=>b)};
 replace("One tap downloads the public pinned module, verifies it and plays. Manual packet transport is optional.","One tap verifies the embedded public module, saves it and plays. No network or clipboard required.");
 const start=html.indexOf('$("direct").onclick=()=>run(async()=>{'),end=html.indexOf('$("retry").onclick=auto;',start);
 if(start<0||end<0)throw Error("Missing direct transport section");
 html=html.slice(0,start)+`$("direct").onclick=()=>run(async()=>{
 $("message").textContent="Verifying embedded SPECTACLE…";
 const value=${JSON.stringify(packed)};
 const packets=transport.parse(value);
 const p=await transport.accept(packets);show(p);
 const loaded=await modules.installTransfer(transport,expected.module);await launch(loaded.instance);
});
`+html.slice(end);
 if(/\bfetch\s*\(/.test(html))throw Error("Unexpected network in inline launcher");
 return html;
}
