#ifndef VM_H
#define VM_H

//               ___________________________________________                    
//              /                                          /|                   
//             /           VIRTUAL MACHINE                / |                   
//            /__________________________________________/  |                   
//            |                                          |  |                   
//            |   +----------------------------------+   |  |                   
//            |   | > RUN                            |   |  |                   
//            |   | Hello World!                     |   |  |                   
//            |   | > _                              |   |  |                   
//            |   +----------------------------------+   |  |                   
//            |                                          |  |                   
//            |   [ CPU ]   [ RAM ]   [ I/O ]    (*)    | /                     
//            |__________________________________________|/                     
//                       |__________________|                                   
//                   ____|__________________|____                               
//
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
constexpr uint16_t OP_PRINT = 0x0001;
constexpr uint16_t OP_TIME_GET = 0x0002;
constexpr uint16_t OP_TIME_SET = 0x0003;
#else
#define OP_PRINT    ((uint16_t)0x0001)
#define OP_TIME_GET ((uint16_t)0x0002)
#define OP_TIME_SET ((uint16_t)0x0003)
#endif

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

class VM {
public:
    static constexpr size_t MAX_STRING = 65535;

    bool execute(const uint8_t* code, size_t size);

    void print(const char* text);
    const char* time_get() const;
    bool time_set(const char* value);

    // Default instance used by the native C API and command-line runner.
    static VM& instance();
    // Shared string validation for bytecode producers and the VM.
    static bool valid_utf8(const char* data, size_t size);

private:
    char clock_time[6] = "00:00";
    char text[MAX_STRING + 1] = {};

    static uint16_t read_u16(const uint8_t* code, size_t& pc);
    bool read_string(const uint8_t* code, size_t code_size, size_t& pc);
};
#endif

#endif // VM_H
