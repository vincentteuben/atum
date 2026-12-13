"""Wrap trusted target-specific bytes in ATUM BOOT format.

The CLI version argument (1=no context, 2=context) selects the calling
convention. Native output is always v3/v4 with header+payload CRC.
WASM remains v1, fixed entry zero.
"""
import pathlib
import struct
import sys
import zlib


def pack(machine, payload, entry=0, version=1):
    if machine not in (1, 2, 3, 4, 5):
        raise ValueError("Unsupported machine")
    if version not in (1, 2) or (machine == 4 and version != 1):
        raise ValueError("Unsupported entry ABI")
    if not 0 < len(payload) <= 1024 * 1024 - 20:
        raise ValueError("Invalid image size")
    if not 0 <= entry < len(payload) or (machine == 4 and entry != 0):
        raise ValueError("Invalid entry")
    if machine in (2, 5) and entry % 4:
        raise ValueError("Unaligned entry")
    wire_version = version if machine == 4 else version + 2
    prefix = struct.pack('<4sHHII', b'BOOT', wire_version, machine, len(payload), entry)
    checksum = zlib.crc32(payload) if machine == 4 else zlib.crc32(payload, zlib.crc32(prefix))
    return prefix + struct.pack('<I', checksum) + payload


if __name__ == '__main__':
    machine = int(sys.argv[1])
    payload = pathlib.Path(sys.argv[2]).read_bytes()
    entry = int(sys.argv[4], 0) if len(sys.argv) > 4 else 0
    version = int(sys.argv[5]) if len(sys.argv) > 5 else 1
    pathlib.Path(sys.argv[3]).write_bytes(pack(machine, payload, entry, version))
