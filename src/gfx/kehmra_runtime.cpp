// Scratch arena used exclusively by one synchronous KEHMRA execution.
#if defined(__wasm__)
#include <stddef.h>
#include <stdint.h>
alignas(16) static unsigned char scratch[512*1024];
static size_t used=0;
void kehmra_scratch_reset() { used=0; }

extern "C" void* memcpy(void* dst,const void* src,size_t n)
{
    volatile unsigned char* d=(unsigned char*)dst;
    const volatile unsigned char* s=(const unsigned char*)src;
    for(size_t i=0;i<n;++i) d[i]=s[i];
    return dst;
}
extern "C" void* memset(void* dst,int c,size_t n)
{
    volatile unsigned char* d=(unsigned char*)dst;
    for(size_t i=0;i<n;++i) d[i]=(unsigned char)c;
    return dst;
}
extern "C" size_t strlen(const char* s)
{
    size_t n=0; while(s[n]) ++n; return n;
}
extern "C" void* atum_realloc(void* ptr,size_t n)
{
    if(!n) return nullptr;
    size_t previous=ptr?*((size_t*)((unsigned char*)ptr-16)):0;
    if(ptr && n<=previous) return ptr;
    if(n>sizeof(scratch)-16 || used>sizeof(scratch)-16-n) return nullptr;
    size_t padded=(n+15)&~size_t(15);
    if(padded>sizeof(scratch)-16-used) return nullptr;
    unsigned char* p=scratch+used;
    *(size_t*)p=n;
    used+=16+padded;
    if(ptr) memcpy(p+16,ptr,previous);
    return p+16;
}
extern "C" void atum_free(void*) {} // whole arena released at next frame
extern "C" void* atum_calloc(size_t n,size_t size)
{
    if(size && n>SIZE_MAX/size) return nullptr;
    void* p=atum_realloc(nullptr,n*size);
    if(p) memset(p,0,n*size);
    return p;
}
extern "C" void atum_qsort(void* p,size_t count,size_t size,int(*cmp)(const void*,const void*))
{
    // In-place insertion sort; KEHMRA's small ellipse edge lists are the POC workload.
    auto* a=(unsigned char*)p;
    for(size_t i=1;i<count;++i) {
        size_t j=i;
        while(j && cmp(a+(j-1)*size,a+j*size)>0) {
            for(size_t b=0;b<size;++b) {
                unsigned char t=a[(j-1)*size+b];
                a[(j-1)*size+b]=a[j*size+b]; a[j*size+b]=t;
            }
            --j;
        }
    }
}
#else
void kehmra_scratch_reset() {}
#endif
