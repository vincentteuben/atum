"""Build the same C core for a standalone browser / LLM WASM host."""
import base64, os, pathlib, re, subprocess, sys
from check import ROOT, logo_bytes

name = sys.argv[1]
assert name in ("ipad", "llm")
out = ROOT / ".pio" / "build" / name
out.mkdir(parents=True, exist_ok=True)
wasm = out / "spark.wasm"
subprocess.check_call([
    os.environ.get("CLANG", "clang"), "--target=wasm32", "-std=c11",
    "-O2", "-ffreestanding", "-nostdlib", "-Iinclude", "src/spark.c", "src/flame.c", "tools/wasm_flame.c",
    "-Wl,--no-entry", "-Wl,--export=atum_boot", "-Wl,--export=atum_memory",
    "-Wl,--export=atum_bitmap", "-Wl,--export=atum_flame",
    "-Wl,--export=atum_flame_ram", "-Wl,--export-memory", "-Wl,--strip-all",
    "-o", str(wasm)
], cwd=ROOT)
encode = lambda b: base64.b64encode(b).decode("ascii")
html = (ROOT / "demo/spark.html").read_text(encoding="utf-8")
html = re.sub(r'const wasm = "[^"]*";', 'const wasm = "' + encode(wasm.read_bytes()) + '";', html)
html = re.sub(r'const logo = "[^"]*";', 'const logo = "' + encode(logo_bytes()) + '";', html)
(out / "spark.html").write_text(html, encoding="utf-8")
print(out / "spark.html")

subprocess.check_call([sys.executable, str(ROOT / "tools/wasm_hd.py"), name], cwd=ROOT)

subprocess.check_call([sys.executable, str(ROOT / "tools/wasm_transfer.py"), name], cwd=ROOT)

subprocess.check_call(["sh",str(ROOT / "tools/build_wasm_burner.sh"),str(out)],cwd=ROOT)
