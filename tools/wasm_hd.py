"""Build the compact full-colour FLAME runner from the real C core."""
import base64, os, re, subprocess, sys
from check import ROOT, logo_bytes

out = ROOT / ".pio" / "build" / sys.argv[1]
out.mkdir(parents=True, exist_ok=True)
wasm = out / "flame.wasm"
subprocess.check_call([
    os.environ.get("CLANG", "clang"), "--target=wasm32", "-std=c11",
    "-O2", "-ffreestanding", "-nostdlib", "-Iinclude", "src/spark.c", "tools/flame_hd.c",
    "-Wl,--no-entry", "-Wl,--export=atum_boot", "-Wl,--export=atum_memory",
    "-Wl,--export=atum_bitmap", "-Wl,--export=atum_flame_copy",
    "-Wl,--export=__heap_base", "-Wl,--export-memory", "-Wl,--strip-all",
    "-o", str(wasm)
], cwd=ROOT)
encode = lambda b: base64.b64encode(b).decode("ascii")
html = (ROOT / "demo/flame.html").read_text(encoding="utf-8")
html = re.sub(r'const wasm = "[^"]*";', 'const wasm = "' + encode(wasm.read_bytes()) + '";', html)
html = re.sub(r'const spark = "[^"]*";', 'const spark = "' + encode(logo_bytes()) + '";', html)
(out / "flame.html").write_text(html, encoding="utf-8")
print(out / "flame.html")
