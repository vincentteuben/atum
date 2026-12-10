function checkRaith(module){
 const e=new WebAssembly.Instance(module,{}).exports;
 for(const n of ["__wasm_call_ctors","llm_version","llm_width","llm_height","llm_crown","llm_pixels","llm_input","llm_input_capacity","llm_rasta_line","llm_bitmap_text","llm_vector_text","llm_keys","llm_key_state","llm_reset_input","llm_pointer","llm_contact_count","llm_contact"])if(typeof e[n]!=="function")throw Error("Missing export "+n);
 e.__wasm_call_ctors();
 if(e.llm_version()!==1||e.llm_width()!==800||e.llm_height()!==480||e.llm_input_capacity()!==1025||!(e.memory instanceof WebAssembly.Memory))throw Error("RAITH ABI mismatch");
}