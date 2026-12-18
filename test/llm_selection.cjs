'use strict';
const PROVIDERS=Object.freeze(['ChatGPT','Claude','Gemini']);
function selectProviders(selection='all'){
  if(selection==='all')return [...PROVIDERS];
  if(selection==='ChatGPT+Gemini')return ['ChatGPT','Gemini'];
  if(PROVIDERS.includes(selection))return [selection];
  throw new Error('Unsupported LLM provider selection: '+selection);
}
module.exports={PROVIDERS,selectProviders};
