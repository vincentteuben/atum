function checkPocketOS(module){
 const e=new WebAssembly.Instance(module,{}).exports;
 initPocketOS(e);
}
function initPocketOS(e){
 for(const n of ["boot","tick","framebuffer","width","height","touch","command_buffer","command","console_count","console_line"])if(typeof e[n]!=="function")throw Error("Missing export "+n);
 if(!(e.memory instanceof WebAssembly.Memory)||e.boot()!==0x1337||e.width()!==368||e.height()!==448)throw Error("PocketOS ABI mismatch");
 const p=e.framebuffer();if(p<0||p%2||p+368*448*2>e.memory.buffer.byteLength)throw Error("Invalid framebuffer");
 return e;
}
