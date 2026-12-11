"""Dependency-free PNG decoder for the pinned 1-bit fixture + native test."""
import os, pathlib, struct, subprocess, tempfile, zlib
ROOT = pathlib.Path(__file__).resolve().parents[1]

def logo_bytes():
    data = (ROOT / 'design/spark_logo_32x16_1BPP.PNG').read_bytes()
    assert data[:8] == b'\x89PNG\r\n\x1a\n'
    pos, compressed = 8, b''
    while pos < len(data):
        n = struct.unpack_from('>I', data, pos)[0]
        tag, body = data[pos+4:pos+8], data[pos+8:pos+8+n]
        assert zlib.crc32(tag + body) == struct.unpack_from('>I', data, pos+8+n)[0]
        if tag == b'IHDR': assert struct.unpack('>IIBBBBB', body) == (32,16,1,0,0,0,0)
        if tag == b'IDAT': compressed += body
        pos += n + 12
    rows = zlib.decompress(compressed)
    assert len(rows) == 80
    result, prev = bytearray(), [0]*4
    for y in range(16):
        mode, row = rows[y*5], list(rows[y*5+1:y*5+5])
        assert mode in (0,1,2,3,4)
        for x in range(4):
            a, b, c = (row[x-1] if x else 0), prev[x], (prev[x-1] if x else 0)
            p = a+b-c
            pa,pb,pc = abs(p-a),abs(p-b),abs(p-c)
            paeth = a if pa <= pb and pa <= pc else b if pb <= pc else c
            row[x] = (row[x] + (0,a,b,(a+b)//2,paeth)[mode]) & 255
        result.extend(row)
        prev = row
    return bytes(result)

if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as tmp:
        fixture = pathlib.Path(tmp) / 'logo.bin'
        fixture.write_bytes(logo_bytes())
        exe = pathlib.Path(tmp) / 'test.exe'
        subprocess.run([os.environ.get('CC','gcc'),'-std=c11','-Wall','-Wextra','-Werror','-O2','-Iinclude','src/spark.c','test/spark_test.c','-o',str(exe)],cwd=ROOT,check=True)
        subprocess.run([str(exe),str(fixture)],check=True)
        subprocess.run([os.environ.get('CC','gcc'),'-std=c11','-Wall','-Wextra','-Werror','-O2','-Iinclude','src/spark.c','src/flame.c','test/flame_test.c','-o',str(exe)],cwd=ROOT,check=True)
        subprocess.run([str(exe),str(fixture)],check=True)
        subprocess.run([os.environ.get('CC','gcc'),'-std=c11','-Wall','-Wextra','-Werror','-O2','-Iinclude','src/transfer.c','src/transfer_test_run.c','test/transfer_test.c','-o',str(exe)],cwd=ROOT,check=True)
        subprocess.run([str(exe)],check=True)
        if os.name in ('posix', 'nt'):
            image = pathlib.Path(tmp) / 'kernel.img'
            subprocess.run([os.sys.executable, str(ROOT / 'tools/build_kernel.py'), str(image)], check=True)
            subprocess.run([os.environ.get('CXX','g++'),'-std=c++11','-Wall','-Wextra','-Werror','-O2','-DATUM_BURNER_WINDOWS' if os.name == 'nt' else '-DATUM_BURNER_NULL','-Iinclude','src/target/windows/bootloader.cpp' if os.name == 'nt' else 'src/target/posix/bootloader.cpp','test/bootloader_test.cpp','-o',str(exe)],cwd=ROOT,check=True)
            persistent = pathlib.Path(tmp) / 'burner.nv'
            subprocess.run([str(exe),'write',str(persistent),str(image)],check=True)
            subprocess.run([str(exe),'read',str(persistent),str(image)],check=True)
            subprocess.run([os.sys.executable, str(ROOT / 'tools/build_kernel.py'), str(image), '--context'], check=True)
            subprocess.run([os.environ.get('CXX','g++'),'-std=c++11','-Wall','-Wextra','-Werror','-O2','-DATUM_BURNER_WINDOWS' if os.name == 'nt' else '-DATUM_BURNER_NULL','-Iinclude','src/target/windows/bootloader.cpp' if os.name == 'nt' else 'src/target/posix/bootloader.cpp','test/boot_context_test.cpp','-o',str(exe)],cwd=ROOT,check=True)
            subprocess.run([str(exe),str(persistent),str(image)],check=True)
