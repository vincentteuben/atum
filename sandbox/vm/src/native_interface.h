#ifndef NATIVE_INTERFACE_H
#define NATIVE_INTERFACE_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// 0x0001 PRINT
void print(const char* text);

// 0x0002 TIME GET
const char* time_get(void);

// 0x0003 TIME SET
bool time_set(const char* value);

#ifdef __cplusplus
}
#endif

#endif // NATIVE_INTERFACE_H
