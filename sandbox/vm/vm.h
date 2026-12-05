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

class VM
{
public:
    VM();

    bool load(const uint8_t* code, size_t size);

    void reset();
    void start();
    void stop();

    bool step();

    bool isRunning() const;

private:
    const uint8_t* code;
    size_t codeSize;
    size_t pc;

    bool running;
};
#endif

#endif // VM_H
