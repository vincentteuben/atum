#include "vm.h"
#include "basic_compiler.h"
#include "native_interface.h"
#include "host_interface.h"
#include <stdio.h>
#include <string.h>
static uint8_t source[1024*1024], code[1024*1024];
static bool read_file(const char* name, uint8_t* data, size_t& n) {
    FILE* f = fopen(name,"rb"); if (!f) return false;
    n = fread(data,1,sizeof code,f); bool ok = !ferror(f) && fgetc(f) == EOF && !ferror(f); fclose(f); return ok;
}
static bool write_file(const char* name, const uint8_t* data, size_t n) {
    FILE* f = fopen(name,"wb"); if (!f) return false;
    bool ok = fwrite(data,1,n,f) == n; return fclose(f) == 0 && ok;
}
int main(int argc, char** argv) {
    bool hash = false; int i = 1;
    for (; i < argc; ++i) {
        if (!strcmp(argv[i],"--fixture")) { for (unsigned j=0;j<1234;++j) c_incr_timer(); c_set_keymap(KEY_A); c_set_mouseclick(MOUSE_DOWN,123,234); }
        else if (!strcmp(argv[i],"--hash")) hash = true;
        else break;
    }
    size_t n = 0, size = 0; BasicCompiler compiler;
    if (argc-i == 2 && !strcmp(argv[i],"--bytecode")) {
        if (!read_file(argv[i+1],code,size)) return 1;
    } else if (argc-i == 3 && !strcmp(argv[i],"--compile")) {
        return read_file(argv[i+1],source,n) && compiler.compile(source,n,code,sizeof code,size) && write_file(argv[i+2],code,size) ? 0 : 1;
    } else if (argc-i == 2 && !strcmp(argv[i],"--hex")) {
        if (!read_file(argv[i+1],source,n) || !compiler.compile(source,n,code,sizeof code,size)) return 1;
        for (size_t j=0;j<size;++j) printf("%s%02X",j?" ":"",unsigned(code[j]));
        puts(""); return 0;
    } else if (argc-i == 1 && argv[i][0] != '-') {
        if (!read_file(argv[i],source,n) || !compiler.compile(source,n,code,sizeof code,size)) return 1;
    } else { fprintf(stderr,"Usage: raith [--fixture] [--hash] file.BAS | --bytecode file.bin | --compile file.BAS file.bin | --hex file.BAS\n"); return 2; }
    VM vm; if (!vm.load(code,size)) return 1; vm.start(); while (vm.isRunning()) if (!vm.step()) return 1;
    if (hash) { uint32_t h=2166136261u; for (int j=0;j<video_fb_size();++j) h=(h^video_fb_ptr()[j])*16777619u; printf("%08lX\n",(unsigned long)h); }
    return 0;
}
