
#include "Registers.h"

#include <stdexcept>

// Constructor
Registers::Registers() {
    reset();
}

// Check register index
bool Registers::isValidRegister(int index) const noexcept {
    return index >= 0 && index < REGISTER_COUNT;
}

// Check value range
bool Registers::isValidValue(int value) const noexcept {
    return value >= 0 && value <= MAX_VALUE;
}

// Read register
int Registers::read(int index) const {
    if (!isValidRegister(index)) {
        throw std::out_of_range("Registers: Invalid register index.");
    }

    return registers[index];
}

// Write register
void Registers::write(int index, int value) {
    if (!isValidRegister(index)) {
        throw std::out_of_range("Registers: Invalid register index.");
    }

    if (!isValidValue(value)) {
        throw std::out_of_range(
            "Registers: Value must be between 0 and 255."
        );
    }

    registers[index] = value;
}

// Reset all registers
void Registers::reset() noexcept {
    for (int i = 0; i < REGISTER_COUNT; ++i) {
        registers[i] = 0;
    }
}

// Display registers
void Registers::displayRegisters(std::ostream& output) const {
    for (int i = 0; i < REGISTER_COUNT; ++i) {
        output << "R" << i << ": " << registers[i] << '\n';
    }
}
