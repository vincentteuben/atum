#!/bin/sh
# Build and serve ATUM from the repository root (a-Shell friendly).
python3 tools/wasm.py run --port 8080 --no-browser "$@"
