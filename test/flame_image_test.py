"""Verify every presented pixel and reject corrupted/truncated/oversized fixtures."""
import pathlib, subprocess, sys, tempfile
root = pathlib.Path(__file__).resolve().parents[1]
program = pathlib.Path(sys.argv[1]).resolve()
source = root / 'design/flame_logo_512x512_RGB565.bin'
raw = source.read_bytes()
assert len(raw) == 524288
expected = bytearray()
for i in range(0, len(raw), 2):
    p = raw[i] | raw[i+1] << 8
    r,g,b = p >> 11, (p >> 5) & 63, p & 31
    expected.extend(((r<<3)|(r>>2), (g<<2)|(g>>4), (b<<3)|(b>>2)))
with tempfile.TemporaryDirectory() as tmp:
    out = pathlib.Path(tmp) / 'flame.ppm'
    inp = pathlib.Path(tmp) / 'bad.bin'
    subprocess.run([str(program),str(source),str(out)],check=True)
    assert out.read_bytes() == b'P6\n512 512\n255\n' + expected
    for bad in (raw[:-1], raw+b'\0', bytes([raw[0]^1])+raw[1:]):
        inp.write_bytes(bad)
        out.unlink(missing_ok=True)
        r = subprocess.run([str(program),str(inp),str(out)],capture_output=True)
        assert r.returncode != 0 and not out.exists()
print("FLAME IMAGE TEST PASS | 262144 exact RGB pixels; corrupt/short/long rejected")
