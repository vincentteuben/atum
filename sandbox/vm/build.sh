#!/bin/sh
set -eu
cd "$(dirname "$0")"
python3 - "$@" <<'PY'
from pathlib import Path
import functools
import os
import shutil
import subprocess
import sys
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer

root = Path.cwd()
out = root / '.build'
out.mkdir(exist_ok=True)
subprocess.run([
    os.environ.get('VM_CLANGXX', 'clang++'),
    '--target=wasm32-unknown-unknown', '-std=c++17', '-O2',
    '-ffreestanding', '-fno-exceptions', '-fno-rtti', '-nostdlib',
    '-Wl,--no-entry', '-Wl,--export=vm_run', '-Wl,--export-memory',
    '-Wl,--allow-undefined', str(root / 'vm.cpp'), '-o', str(out / 'vm.wasm')
], check=True)
shutil.copyfile(root / 'index.html', out / 'index.html')
print('Built .build/vm.wasm', flush=True)
if '--build-only' not in sys.argv[1:]:
    class Handler(SimpleHTTPRequestHandler):
        extensions_map = dict(SimpleHTTPRequestHandler.extensions_map,
                              **{'.wasm': 'application/wasm'})
    handler = functools.partial(Handler, directory=str(out))
    with ThreadingHTTPServer(('127.0.0.1', 8080), handler) as server:
        print('Open http://127.0.0.1:8080/ in your browser (Ctrl+C to stop)', flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
PY
