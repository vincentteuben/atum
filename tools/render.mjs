import { readFileSync, writeFileSync } from 'node:fs';
const [input, output] = process.argv.slice(2);
if (!input || !output) throw new Error('usage: node tools/render.mjs INPUT.wasm OUTPUT.html');
const bytes = readFileSync(input);
const logo = readFileSync(new URL('../design/atum.svg', import.meta.url), 'utf8');
const template = readFileSync(new URL('../web/bootstrap.html', import.meta.url), 'utf8');
writeFileSync(output, template.replace('__WASM_BYTES__', JSON.stringify([...bytes])).replace('__LOGO__', logo));
