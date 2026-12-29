
#include "ALU.h"

#include <stdexcept>

namespace {
    constexpr int MAX_VALUE = 255;
    constexpr int MODULO = 256;

    bool isValidOperand(int value) {
        return value >= 0 && value <= MAX_VALUE;
    }

    void validateOperands(int a, int b) {
        if (!isValidOperand(a) || !isValidOperand(b)) {
            throw std::invalid_argument("ALU: Operand must be between 0 and 255.");
        }
    }
}

// Constructor
ALU::ALU() : zeroFlag(false) {
}

// Addition
int ALU::add(int a, int b) {
    validateOperands(a, b);

    int result = (a + b) % MODULO;

    zeroFlag = (result == 0);

    return result;
}

// Subtraction
int ALU::subtract(int a, int b) {
    validateOperands(a, b);

    int result = (a - b + MODULO) % MODULO;

    zeroFlag = (result == 0);

    return result;
}

// Bitwise AND
int ALU::AND(int a, int b) {
    validateOperands(a, b);

    int result = a & b;

    zeroFlag = (result == 0);

    return result;
}

// Bitwise OR
int ALU::OR(int a, int b) {
    validateOperands(a, b);

    int result = a | b;

    zeroFlag = (result == 0);

    return result;
}

// Bitwise XOR
int ALU::XOR(int a, int b) {
    validateOperands(a, b);

    int result = a ^ b;

    zeroFlag = (result == 0);

    return result;
}

// Bitwise NOT
int ALU::NOT(int a) {
    if (!isValidOperand(a)) {
        throw std::invalid_argument(
            "ALU: Operand must be between 0 and 255."
        );
    }

    int result = (~a) & MAX_VALUE;

    zeroFlag = (result == 0);

    return result;
}

// Get Zero Flag
bool ALU::getZeroFlag() const {
    return zeroFlag;
}
