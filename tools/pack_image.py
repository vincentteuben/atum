"""Wrap trusted target-specific bytes in the generic ATUM image-v1 header."""
import pathlib, struct, sys, zlib
machine = int(sys.argv[1])
payload = pathlib.Path(sys.argv[2]).read_bytes()
entry = int(sys.argv[4], 0) if len(sys.argv) > 4 else 0
assert machine in (1, 2, 3, 4)
assert 0 < len(payload) <= 1024*1024-20
assert 0 <= entry < len(payload) and (machine != 4 or entry == 0)
pathlib.Path(sys.argv[3]).write_bytes(struct.pack('<4sHHIII', b'BOOT', 1, machine,
    len(payload), entry, zlib.crc32(payload)) + payload)
