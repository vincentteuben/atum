'use strict';
const assert=require('node:assert/strict');
const test=require('node:test');
const {PROVIDERS,selectProviders}=require('./llm_selection.cjs');
test('default preserves the historic three-provider matrix',()=>{
  assert.deepEqual(selectProviders(),PROVIDERS);
  assert.deepEqual(selectProviders('all'),PROVIDERS);
});
test('Gemini can run without ChatGPT or Claude',()=>{
  assert.deepEqual(selectProviders('Gemini'),['Gemini']);
});
test('ChatGPT and Gemini can run without Claude',()=>{
  assert.deepEqual(selectProviders('ChatGPT+Gemini'),['ChatGPT','Gemini']);
});
test('single provider choices and invalid selection fail closed',()=>{
  assert.deepEqual(selectProviders('ChatGPT'),['ChatGPT']);
  assert.deepEqual(selectProviders('Claude'),['Claude']);
  for(const selection of ['', 'Claude,Gemini', 'unknown', '../Gemini']){
    assert.throws(()=>selectProviders(selection),/Unsupported LLM provider selection/);
  }
});
