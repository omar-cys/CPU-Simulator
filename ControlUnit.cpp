
#include "ControlUnit.h"

#include <algorithm>
#include <cctype>
#include <sstream>

// Constructor
ControlUnit::ControlUnit() {
    reset();
}

// Decode Instruction
void ControlUnit::decodeInstruction(const std::string& instruction) {
    currentOpcode.clear();

    std::stringstream ss(instruction);
    ss >> currentOpcode;

    std::transform(
        currentOpcode.begin(),
        currentOpcode.end(),
        currentOpcode.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::toupper(c));
        }
    );
}

// Execute Instruction
std::string ControlUnit::executeInstruction() {

    if (halted) {
        return "HALT";
    }

    if (currentOpcode == "HALT") {
        halt();
        return "HALT";
    }

    if (currentOpcode == "JZ") {
        return "JZ";
    }

    if (currentOpcode == "LOADI" ||
        currentOpcode == "LOAD" ||
        currentOpcode == "STORE" ||
        currentOpcode == "ADD" ||
        currentOpcode == "SUB" ||
        currentOpcode == "AND" ||
        currentOpcode == "OR" ||
        currentOpcode == "XOR" ||
        currentOpcode == "NOT" ||
        currentOpcode == "JMP") {

        return currentOpcode;
    }

    return "UNKNOWN";
}

// Update Zero Flag
void ControlUnit::setZeroFlag(bool value) {
    zeroFlag = value;
}

// Check Zero Flag
bool ControlUnit::checkCondition() const {
    return zeroFlag;
}

// Stop CPU
void ControlUnit::halt() {
    halted = true;
}

// Check if CPU is Halted
bool ControlUnit::isHalted() const {
    return halted;
}

// Get Current Opcode
std::string ControlUnit::getCurrentOpcode() const {
    return currentOpcode;
}

// Reset Control Unit
void ControlUnit::reset() {
    halted = false;
    currentOpcode.clear();
    zeroFlag = false;
}
