import base64, pathlib, sys
root=pathlib.Path(__file__).resolve().parents[1]
out=pathlib.Path(sys.argv[1])
def enc(name): return base64.b64encode((out/name).read_bytes()).decode('ascii')
page=(root/'web/burner.html').read_text()
page=page.replace('__RUNTIME__',(root/'web/burner.js').read_text()).replace('__BURNER__',enc('burner.wasm')).replace('__KERNEL__',enc('kernel.img'))
(out/'burner.html').write_text(page)
