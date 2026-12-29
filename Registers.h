
#ifndef REGISTERS_H
#define REGISTERS_H

#include <iostream>

class Registers {
private:
    static constexpr int REGISTER_COUNT = 4;
    static constexpr int MAX_VALUE = 255;

    int registers[REGISTER_COUNT];

public:
    Registers();

    bool isValidRegister(int index) const noexcept;
    bool isValidValue(int value) const noexcept;

    int read(int index) const;
    void write(int index, int value);

    void reset() noexcept;
    void displayRegisters(std::ostream& output = std::cout) const;
};

#endif