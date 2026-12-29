
#ifndef CONTROLUNIT_H
#define CONTROLUNIT_H

#include <string>

class ControlUnit {
private:
    bool halted;
    std::string currentOpcode;
    bool zeroFlag;

public:
    ControlUnit();

    void decodeInstruction(const std::string& instruction);

    std::string executeInstruction();

    void setZeroFlag(bool flag);
    bool checkCondition() const;

    void halt();
    bool isHalted() const;

    std::string getCurrentOpcode() const;

    void reset();
};

#endif