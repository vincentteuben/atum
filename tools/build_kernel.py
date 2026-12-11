"""Compile an independent flat native test kernel and wrap it in a boot image."""
import os, pathlib, struct, subprocess, sys, tempfile, zlib
root = pathlib.Path(__file__).resolve().parents[1]
output = pathlib.Path(sys.argv[1])
version = 2 if sys.argv[2:] == ['--context'] else 1
assert len(sys.argv) == 2 or version == 2
output.parent.mkdir(parents=True, exist_ok=True)
cc = os.environ.get('CC', 'gcc')
machine = subprocess.check_output([cc, '-dumpmachine'], text=True).strip()
arch = (3 if 'mingw' in machine or 'windows' in machine else 1) if machine.startswith('x86_64') else 2 if machine.startswith('aarch64') else 0
if not arch:
    raise SystemExit('Unsupported native kernel architecture: ' + machine)
with tempfile.TemporaryDirectory() as tmp:
    obj = pathlib.Path(tmp) / 'kernel.o'
    raw = pathlib.Path(tmp) / 'kernel.bin'
    subprocess.run([cc, '-c', '-Os', '-ffreestanding', '-fPIC',
                    '-fno-stack-protector', '-fno-asynchronous-unwind-tables',
                    '-fno-unwind-tables', *(['-fcf-protection=none'] if arch in (1, 3) else []),
                    str(root / ('kernel/context.c' if version == 2 else 'kernel/hello.c')), '-o', str(obj)], check=True)
    subprocess.run([os.environ.get('OBJCOPY', 'objcopy'), '-O', 'binary',
                    '-j', '.text', str(obj), str(raw)], check=True)
    payload = raw.read_bytes()
    assert payload
    output.write_bytes(struct.pack('<4sHHIII', b'BOOT', version, arch, len(payload),
                                   0, zlib.crc32(payload)) + payload)
