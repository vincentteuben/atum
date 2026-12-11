# ATUM design archive

- `spark_logo_32x16_1BPP.PNG` and `.bin`: exact 64-byte SPARK ROM bitmap, MSB first, white = 1.
- `flame_logo_128x64_1BPP.*`: exact 1024-byte FLAME bitmap, fourfold SPARK enlargement.
- `flame_logo_128x128_1BPP.*`: exact 2048-byte FLAME bitmap, vertically centred.
- `flame_logo_512x512_RGB565.*`: pinned 524288-byte little-endian RGB565 fixture (FNV-1a `c956eba4`) and lossless 8-bit RGB PNG preview of the decoded fixture.
- `atum.svg`: restored historical gold vector logo; `atum.PNG` is its raster preview, not a boot fixture.

The PNG previews are ordinary image files; the raw files have no headers. Existing boot assets and source are unchanged.
