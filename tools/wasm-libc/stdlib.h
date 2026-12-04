#pragma once
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
void* atum_realloc(void*,size_t);
void* atum_calloc(size_t,size_t);
void atum_free(void*);
void atum_qsort(void*,size_t,size_t,int(*)(const void*,const void*));
#ifdef __cplusplus
}
#endif
#define realloc atum_realloc
#define calloc atum_calloc
#define free atum_free
#define qsort atum_qsort
