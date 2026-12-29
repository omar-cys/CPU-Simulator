
#include "Memory.h"

#include <stdexcept>

// Constructor
Memory::Memory() {
    clear();
}

// Validate memory address
bool Memory::isValidAddress(int address) const noexcept {
    return address >= 0 && address < MEMORY_SIZE;
}

// Validate stored value
bool Memory::isValidValue(int value) const noexcept {
    return value >= 0 && value <= MAX_VALUE;
}

// Read memory
int Memory::read(int address) const {
    if (!isValidAddress(address)) {
        throw std::out_of_range("Memory: Invalid address.");
    }

    return memory[address];
}

// Write memory
void Memory::write(int address, int value) {
    if (!isValidAddress(address)) {
        throw std::out_of_range("Memory: Invalid address.");
    }

    if (!isValidValue(value)) {
        throw std::out_of_range(
            "Memory: Value must be between 0 and 255."
        );
    }

    memory[address] = value;
}

// Clear memory
void Memory::clear() noexcept {
    for (int i = 0; i < MEMORY_SIZE; ++i) {
        memory[i] = 0;
    }
}

// Display memory
void Memory::displayMemory(std::ostream& output) const {
    for (int i = 0; i < MEMORY_SIZE; ++i) {
        if (memory[i] != 0) {
            output << "Address " << i
                   << ": " << memory[i] << '\n';
        }
    }
}
