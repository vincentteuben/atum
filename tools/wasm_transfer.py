"""Build the same bounded C receiver for a browser/LLM."""
import base64, os, re, subprocess, sys
from check import ROOT, logo_bytes

out = ROOT / ".pio" / "build" / sys.argv[1]
out.mkdir(parents=True, exist_ok=True)
wasm = out / "transfer.wasm"
subprocess.check_call([
    os.environ.get("CLANG", "clang"), "--target=wasm32", "-std=c11",
    "-O2", "-ffreestanding", "-nostdlib", "-Iinclude", "src/spark.c", "src/transfer.c",
    "-Wl,--no-entry", "-Wl,--export=atum_boot", "-Wl,--export=atum_memory",
    "-Wl,--export=atum_bitmap", "-Wl,--export=atum_receive", "-Wl,--export=atum_checksum",
    "-Wl,--export=__heap_base", "-Wl,--export-memory", "-Wl,--strip-all",
    "-o", str(wasm)
], cwd=ROOT)
encode = lambda b: base64.b64encode(b).decode("ascii")
html = (ROOT / "demo/transfer.html").read_text(encoding="utf-8")
html = re.sub(r'const wasm = "[^"]*";', 'const wasm = "' + encode(wasm.read_bytes()) + '";', html)
html = re.sub(r'const spark = "[^"]*";', 'const spark = "' + encode(logo_bytes()) + '";', html)
(out / "transfer.html").write_text(html, encoding="utf-8")
print(out / "transfer.html")
