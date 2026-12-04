"""Build and run the freestanding ATUM WASM target with standard Python."""
import argparse
import functools
import os
from pathlib import Path
import shutil
import subprocess
import sys
import webbrowser
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_BUILD = ROOT / '.pio' / 'build' / 'wasm'


def build(output):
    compiler = os.environ.get('ATUM_CLANGXX', 'clang++')
    if not shutil.which(compiler):
        raise SystemExit('Clang++ not found. Install LLVM with wasm-ld, or set ATUM_CLANGXX.')
    output.mkdir(parents=True, exist_ok=True)
    sources = sorted((ROOT / 'src').rglob('*.cpp'))
    command = [compiler, '--target=wasm32-unknown-unknown', '-std=c++17', '-O2',
               '-ffreestanding', '-fno-exceptions', '-fno-rtti', '-nostdlib',
               '-I' + str(ROOT / 'tools' / 'wasm-libc'),
               '-I' + str(ROOT / 'src'), '-I' + str(ROOT / 'src' / 'os'),
               '-Wl,--no-entry', '-Wl,--export=__wasm_call_ctors', '-Wl,--export=os_boot',
               '-Wl,--export=display_width', '-Wl,--export=display_height',
               '-Wl,--export=display_framebuffer', '-Wl,--export=touch_set',
               '-Wl,--export=os_update', '-Wl,--export-memory',
               *['-Wl,--export=' + name for name in ('clock_sync','host_tick','audio_take','audio_rate',
                  'audio_buffer','command_buffer_capacity','command_buffer','command_exec')],
               *[str(source) for source in sources], '-o', str(output / 'atum.wasm')]
    subprocess.run(command, check=True)
    shutil.copyfile(ROOT / 'targets' / 'wasm' / 'index.html', output / 'index.html')
    print(f'Built {output / "atum.wasm"}', flush=True)


class Handler(SimpleHTTPRequestHandler):
    extensions_map = dict(SimpleHTTPRequestHandler.extensions_map, **{'.wasm': 'application/wasm'})


def serve(output, port, open_browser):
    if not (output / 'atum.wasm').is_file() or not (output / 'index.html').is_file():
        raise SystemExit('Build ATUM before serving it.')
    handler = functools.partial(Handler, directory=str(output))
    with ThreadingHTTPServer(('127.0.0.1', port), handler) as server:
        url = f'http://127.0.0.1:{server.server_port}/'
        print(f'ATUM: {url} (Ctrl+C to stop)', flush=True)
        if open_browser:
            try:
                if not webbrowser.open(url):
                    print('Open the URL above manually.', flush=True)
            except webbrowser.Error:
                print('Open the URL above manually.', flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['build', 'run', 'serve'])
    parser.add_argument('--build-dir', type=Path, default=DEFAULT_BUILD)
    parser.add_argument('--port', type=int, default=0, help='0 selects a free port')
    parser.add_argument('--no-browser', action='store_true')
    args = parser.parse_args()
    output = args.build_dir.resolve()
    if args.action in ('build', 'run'):
        build(output)
    if args.action in ('run', 'serve'):
        serve(output, args.port, not args.no_browser)


if __name__ == '__main__':
    try:
        main()
    except (OSError, subprocess.CalledProcessError) as error:
        print(f'ATUM: {error}', file=sys.stderr)
        sys.exit(1)
