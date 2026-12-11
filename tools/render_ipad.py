"""Package the locally compiled WASM without spawning a subprocess."""
import base64
import re
from check import ROOT, logo_bytes

out = ROOT / ".pio" / "build" / "ipad"
encode = lambda data: base64.b64encode(data).decode("ascii")
for name in ("spark", "flame", "transfer"):
    source = (ROOT / "demo" / (name + ".html")).read_text(encoding="utf-8")
    wasm = encode((out / (name + ".wasm")).read_bytes())
    source, n = re.subn(r'const wasm = "[^"]*";', 'const wasm = "' + wasm + '";', source)
    assert n == 1
    key = "logo" if name == "spark" else "spark"
    source, n = re.subn(r'const ' + key + r' = "[^"]*";',
                        'const ' + key + ' = "' + encode(logo_bytes()) + '";', source)
    assert n == 1
    (out / (name + ".html")).write_text(source, encoding="utf-8")

# A local browser boot executes the memory probe immediately; the retry button remains.
# The shared interactive/LLM runner still requires an explicit click.
page = (out / "flame.html").read_text(encoding="utf-8")
assert page.count("button.onclick=ignite;") == 1
page = page.replace("button.onclick=ignite;",
                    "button.onclick=ignite;\nrequestAnimationFrame(() => ignite());")
page = page.replace("</html>", '<p><a style="color:#aaa" href="transfer.html">Binary transfer test</a> · <a style="color:#ffb52c" href="burner.html">BURNER</a></p>\n</html>')
(out / "index.html").write_text(page, encoding="utf-8")
