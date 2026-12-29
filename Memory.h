
#ifndef MEMORY_H
#define MEMORY_H

#include <iostream>

class Memory {
private:
    static constexpr int MEMORY_SIZE = 256;
    static constexpr int MAX_VALUE = 255;

    int memory[MEMORY_SIZE];

public:
    Memory();

    bool isValidAddress(int address) const noexcept;
    bool isValidValue(int value) const noexcept;

    int read(int address) const;
    void write(int address, int value);

    void clear() noexcept;
    void displayMemory(std::ostream& output = std::cout) const;
};

#endif