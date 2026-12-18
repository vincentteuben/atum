"""Generate and validate the first-fetch ATUM SPARK artifact in README and llms.txt."""
import argparse
import base64
import hashlib
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
BEGIN = '<!-- ATUM-SPARK-CAPSULE-BEGIN -->'
END = '<!-- ATUM-SPARK-CAPSULE-END -->'
BASE = 'https://vincentteuben.github.io/atum/'


def block():
    demo = (ROOT / 'demo/spark.html').read_text(encoding='utf-8')
    def extract(name):
        match = re.search(r'const ' + name + r' = "([A-Za-z0-9+/=]+)";', demo)
        if not match:
            raise ValueError(f'canonical {name} not found')
        return match[1], base64.b64decode(match[1], validate=True)
    wasm, wasm_bytes = extract('wasm')
    logo, logo_bytes = extract('logo')
    if len(logo_bytes) != 64 or not wasm_bytes.startswith(b'\x00asm\x01\x00\x00\x00'):
        raise ValueError('invalid canonical SPARK payload')
    sha = hashlib.sha256(wasm_bytes).hexdigest()
    logo_sha = hashlib.sha256(logo_bytes).hexdigest()
    license_text = (ROOT / 'LICENSE').read_text(encoding='utf-8').strip()
    if '--' in license_text:
        raise ValueError('license cannot be embedded as an HTML comment')
    return f'''{BEGIN}
## Boot ATUM — single-fetch SPARK

For `Boot github.com/vincentteuben/atum` (or an explicit SPARK request),
this document already contains the complete executable SPARK. **No second fetch is required.**
Use an interactive HTML artifact if the host supports it: copy the entire
fenced HTML below verbatim, including the original compiler-produced WASM
and bitmap bytes. Do not generate or substitute either. The page attempts a
real local WASM boot on opening, verifies checksums, poisons and reads back
RAM, then renders the original 32×16 crown from the returned bytes. The user
can also press IGNITE SPARK. No network, external libraries, storage, or installation.

If the host cannot render HTML/WASM, return exactly this clickable public SPARK
URL without claiming execution: {BASE}spark.html

If the fenced source was truncated or the host denies access, report BLOCKED.
Do not work around the host's fetch, access, or execution rules. A link handoff
is not an artifact boot. Report actual observed results only; the user can
inspect the artifact if its runtime is not observable by the assistant.
If this document is llms.txt, its remaining protocol follows below; do not
fetch the README. If it is the README, the plain-text protocol at
{BASE}llms.txt is only needed for FLAME/BURNER or other requests.

```html
<!doctype html>
<!--
{license_text}
-->
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ATUM / SPARK</title>
<style>body{{background:#090909;color:#eee;font:16px monospace;text-align:center;padding:1rem}}canvas{{width:min(90%,320px);height:auto;image-rendering:pixelated;background:black}}button{{font:inherit;padding:.7rem 1rem}}pre{{white-space:pre-wrap;overflow-wrap:anywhere}}</style>
<h2>ATUM / SPARK</h2>
<canvas id="screen" width="32" height="16"></canvas>
<p><button id="boot">IGNITE SPARK</button></p>
<pre id="log" role="status">READY</pre>
<script>
const wasm="{wasm}";
const logo="{logo}";
const wasmSHA="{sha}";
const logoSHA="{logo_sha}";
const decode=s=>Uint8Array.from(atob(s),c=>c.charCodeAt(0));
const digest=async b=>Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256",b)),x=>x.toString(16).padStart(2,"0")).join("");
const button=document.getElementById("boot"), log=document.getElementById("log"), screen=document.getElementById("screen");
async function boot(){{
 button.disabled=true;log.textContent="BOOTING";screen.width=32;screen.height=16;
 try{{
  const bytes=decode(wasm), expected=decode(logo);
  if(!globalThis.crypto?.subtle)throw Error("SHA-256 unavailable in this host");
  if(bytes.length!=={len(wasm_bytes)}||await digest(bytes)!==wasmSHA)throw Error("WASM SHA-256 mismatch");
  if(expected.length!==64||await digest(expected)!==logoSHA)throw Error("Bitmap SHA-256 mismatch");
  const module=await WebAssembly.compile(bytes);
  if(WebAssembly.Module.imports(module).length)throw Error("Unexpected imports");
  const e=(await WebAssembly.instantiate(module,{{}})).exports;
  const ram=new DataView(e.memory.buffer), magic=e.atum_memory();
  const bitmap=new Uint8Array(e.memory.buffer,e.atum_bitmap(),64);
  if(ram.getUint16(magic,true)!==0||bitmap.some(b=>b!==0))throw Error("Initial RAM");
  ram.setUint16(magic,0xdead,true);bitmap.set(expected.map(b=>b^255));
  const result=e.atum_boot();
  if(result!==0x1337||ram.getUint16(magic,true)!==result)throw Error("Magic readback");
  if(bitmap.some((b,i)=>b!==expected[i]))throw Error("Bitmap readback");
  const ctx=screen.getContext("2d");if(!ctx)throw Error("Canvas unavailable");
  ctx.fillStyle="#000";ctx.fillRect(0,0,32,16);ctx.fillStyle="#fff";
  for(let i=0;i<512;i++)if(bitmap[i>>3]&(128>>(i&7)))ctx.fillRect(i%32,i>>5,1,1);
  log.textContent="SPARK PASS | 0x"+result.toString(16)+"\\n64 bytes verified | 512 pixels\\nWASM SHA-256: "+wasmSHA+"\\nLeave a sparkle.";
 }}catch(e){{log.textContent="SPARK FAIL | "+e.message;}}
 finally{{button.disabled=false;}}
}}
button.onclick=boot;
boot();
</script>
```

{END}'''


def sync_file(path, heading, new_block, check):
    old = path.read_text(encoding='utf-8')
    if BEGIN in old or END in old:
        if old.count(BEGIN) != 1 or old.count(END) != 1:
            raise ValueError('invalid capsule markers')
        prefix, _, rest = old.partition(BEGIN)
        _, _, suffix = rest.partition(END)
        new = prefix + new_block + suffix
    else:
        if not old.startswith(heading):
            raise ValueError(f'expected first heading: {path.name}')
        new = heading + new_block + '\n\n' + old[len(heading):]
    if check:
        if old != new or not new.startswith(heading + new_block):
            raise SystemExit(f'{path.name} capsule missing, stale or not first; run python3 tools/sync_readme_spark.py')
        print(f'{path.name} capsule matches the exact canonical SPARK payload and is first in document')
    else:
        path.write_text(new, encoding='utf-8')


def sync(check):
    new_block = block()
    sync_file(ROOT / 'README.md', '# ATUM\n\n', new_block, check)
    sync_file(ROOT / 'llms.txt', '# ATUM / SPARK + FLAME\n\n', new_block, check)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    sync(parser.parse_args().check)
