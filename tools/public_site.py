"""Stage only canonical ATUM files. Publish generated burner only after tests."""
import argparse
import base64
import hashlib
import json
from pathlib import Path
import re
import shutil

ROOT = Path(__file__).resolve().parents[1]
BASE = 'https://vincentteuben.github.io/atum/'


def stage(target, revision, build):
    if not re.fullmatch(r'[0-9a-f]{40}', revision):
        raise ValueError('full Git commit required')
    target.mkdir(parents=True, exist_ok=False)
    files = {
        'index.html': ROOT/'web/public-index.html',
        'spark.html': ROOT/'demo/spark.html',
        'flame.html': ROOT/'demo/flame.html',
        'transfer.html': ROOT/'demo/transfer.html',
        'burner.html': build/'burner.html',
        'burner.wasm': build/'burner.wasm',
        'kernel.img': build/'kernel.img',
        'llms.txt': ROOT/'llms.txt',
        'LICENSE': ROOT/'LICENSE',
    }
    for name, source in files.items():
        if not source.is_file() or source.is_symlink() or source.stat().st_size == 0:
            raise ValueError(f'canonical source missing: {source}')
        shutil.copyfile(source, target/name)
    # The published burner must be the exact compiled bytes (not a template).
    html = (target/'burner.html').read_text()
    for variable, file in [('wasm', 'burner.wasm'), ('image', 'kernel.img')]:
        match = re.search(r'const '+variable+r'=Uint8Array\.from\(atob\("([A-Za-z0-9+/=]+)"\)', html)
        if not match or base64.b64decode(match[1], validate=True) != (target/file).read_bytes():
            raise ValueError(f'embedded {variable} does not match compiled {file}')
    pages = ['index.html', 'spark.html', 'flame.html', 'burner.html', 'transfer.html']
    xml = '<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n'
    xml += ''.join(f'  <url><loc>{BASE}{"" if p == "index.html" else p}</loc></url>\n' for p in pages)
    (target/'sitemap.xml').write_text(xml+'</urlset>\n')
    manifest = {'schema': 'atum.public-boot.v1', 'source_commit': revision, 'url': BASE,
                'stages': {'SPARK': 'spark.html', 'FLAME': 'flame.html', 'BURNER': 'burner.html'},
                'files': {p.name: {'sha256': hashlib.sha256(p.read_bytes()).hexdigest(), 'bytes': p.stat().st_size}
                          for p in sorted(target.iterdir()) if p.is_file()}}
    (target/'boot.json').write_text(json.dumps(manifest, indent=2)+'\n')
    print(f'ATUM public stage | {revision} | {len(manifest["files"])} files')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--commit', required=True)
    parser.add_argument('--build', type=Path, default=ROOT/'.pio/build/llm')
    args = parser.parse_args()
    stage(args.output, args.commit, args.build)
