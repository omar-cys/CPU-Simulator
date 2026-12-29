
#ifndef CPU_H
#define CPU_H

#include <string>
#include <vector>

#include "ALU.h"
#include "Registers.h"
#include "Memory.h"
#include "InstructionDecoder.h"
#include "ControlUnit.h"

class CPU {
private:
    std::vector<std::string> Program;

    int PC;
    std::string IR;

    bool running;
    bool completed;

    std::string lastError;

    ALU alu;
    Registers registers;
    Memory memory;
    InstructionDecoder decoder;
    ControlUnit controlUnit;

    void setError(const std::string& message);

public:
    CPU();

    void loadProgram(const std::vector<std::string>& instructions);

    bool fetch();
    bool execute();
    bool step();
    void run();

    void reset();
    void halt();

    int getPC() const;
    std::string getIR() const;

    bool isRunning() const;
    bool isHalted() const;
    bool isCompleted() const;

    int getProgramSize() const;

    int getRegisterValue(int index) const;
    int getMemoryValue(int address) const;

    bool getZeroFlag() const;

    bool setPC(int address);

    bool hasError() const;
    std::string getLastError() const;
    void clearError();
};

#endif
