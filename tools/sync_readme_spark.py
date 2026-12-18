"""Generate and validate the first-fetch ATUM SPARK artifact in README and llms.txt."""
import argparse
import base64
import hashlib
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
BEGIN = '<!-- ATUM-SPARK-CAPSULE-BEGIN -->'
END = '<!-- ATUM-SPARK-CAPSULE-END -->'
BASE = 'https://vincentteuben.github.io/atum/'
CAPSULE = 'capsules/spark-v2.txt'
PIN_FILE = 'capsules/spark-v2.ref'
CAPSULE_HEADING = '# ATUM / SPARK v2 — immutable source\n\n'
ROUTE_BEGIN = '<!-- ATUM-SPARK-ROUTE-BEGIN -->'
ROUTE_END = '<!-- ATUM-SPARK-ROUTE-END -->'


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
can also press IGNITE SPARK. Each successful boot increments the visible
per-page counter only after verification. No network, external libraries,
storage, or installation.

If the host cannot render HTML/WASM, return exactly this clickable public SPARK
URL without claiming execution: {BASE}spark.html

If an inline README/llms capsule was truncated, use the exact immutable
source link in its discovery header only if your normal fetch tool permits.
If the exact source remains incomplete or access is denied, report BLOCKED.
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
<p id="count" role="status">Successful boots: 0</p>
<pre id="log" role="status">READY</pre>
<script>
const wasm="{wasm}";
const logo="{logo}";
const wasmSHA="{sha}";
const logoSHA="{logo_sha}";
const decode=s=>Uint8Array.from(atob(s),c=>c.charCodeAt(0));
const digest=async b=>Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256",b)),x=>x.toString(16).padStart(2,"0")).join("");
const button=document.getElementById("boot"), log=document.getElementById("log"), screen=document.getElementById("screen"), counter=document.getElementById("count");
let boots=0;
async function boot(){{
 if(button.disabled)return;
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
  counter.textContent="Successful boots: "+(++boots);
  log.textContent="SPARK PASS | 0x"+result.toString(16)+"\\n64 bytes verified | 512 pixels\\nWASM SHA-256: "+wasmSHA+"\\nLeave a sparkle.";
 }}catch(e){{log.textContent="SPARK FAIL | "+e.message;}}
 finally{{button.disabled=false;}}
}}
button.onclick=boot;
boot();
</script>
```

{END}'''


def route(pin):
    url = f'https://raw.githubusercontent.com/vincentteuben/atum/{pin}/{CAPSULE}'
    return f"""{ROUTE_BEGIN}
**Boot ATUM — immutable SPARK v2 source:**
{url}

For `Boot github.com/vincentteuben/atum`, use the complete inline capsule
below if available. If the returned document is incomplete, the exact
commit-pinned raw URL above is the standalone plain-text source; retrieve it
only through the host's normal permitted fetch mechanism. It requires no
additional file. If access is blocked, do not bypass it; return the official
public SPARK link without claiming execution.
{ROUTE_END}

"""


def sync_file(path, heading, discovery, new_block, check):
    old = path.read_text(encoding='utf-8')
    if old.count(BEGIN) != 1 or old.count(END) != 1:
        raise ValueError(f'invalid capsule markers: {path.name}')
    prefix, _, rest = old.partition(BEGIN)
    _, _, suffix = rest.partition(END)
    if prefix != heading and not (prefix.startswith(heading + ROUTE_BEGIN) and prefix.endswith(ROUTE_END + '\n\n')):
        raise ValueError(f'unexpected first section: {path.name}')
    new = heading + discovery + new_block + suffix
    if check:
        if old != new:
            raise SystemExit(f'{path.name} capsule or immutable route is stale; run python3 tools/sync_readme_spark.py')
        print(f'{path.name} capsule matches the exact canonical SPARK payload and immutable route')
    else:
        path.write_text(new, encoding='utf-8')


def sync(check, capsule_only, verify_pin):
    new_block = block()
    capsule_path = ROOT / CAPSULE
    expected = (CAPSULE_HEADING + new_block + '\n').encode('utf-8')
    if check:
        if capsule_path.read_bytes() != expected:
            raise SystemExit('immutable capsule source is stale')
    else:
        capsule_path.parent.mkdir(parents=True, exist_ok=True)
        capsule_path.write_bytes(expected)
    if capsule_only:
        return
    pin = (ROOT / PIN_FILE).read_text(encoding='utf-8').strip()
    if not re.fullmatch(r'[0-9a-f]{40}', pin):
        raise ValueError('full immutable source commit required')
    if verify_pin:
        pinned = subprocess.check_output(['git', 'show', f'{pin}:{CAPSULE}'], cwd=ROOT)
        if pinned != expected:
            raise SystemExit('pinned Git source differs from generated capsule')
        print(f'Immutable SPARK v2 source matches Git object {pin}:{CAPSULE}')
    discovery = route(pin)
    sync_file(ROOT / 'README.md', '# ATUM\n\n', discovery, new_block, check)
    sync_file(ROOT / 'llms.txt', '# ATUM / SPARK + FLAME\n\n', discovery, new_block, check)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--capsule-only', action='store_true')
    parser.add_argument('--verify-pin', action='store_true')
    args = parser.parse_args()
    sync(args.check, args.capsule_only, args.verify_pin)
