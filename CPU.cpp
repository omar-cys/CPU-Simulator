
#include "CPU.h"

#include <stdexcept>
#include <exception>

// Constructor
CPU::CPU() {
    reset();
}

// Load program instructions
void CPU::loadProgram(const std::vector<std::string>& instructions) {
    Program = instructions;
    reset();

    if (Program.empty()) {
        completed = true;
    }
}

// Fetch current instruction
bool CPU::fetch() {
    if (!running || controlUnit.isHalted()) {
        return false;
    }

    if (PC < 0 || PC >= static_cast<int>(Program.size())) {
        running = false;
        completed = true;
        return false;
    }

    IR = Program[PC];
    PC++;

    return true;
}

// Reset CPU state
void CPU::reset() {
    PC = 0;
    IR.clear();
    lastError.clear();

    running = !Program.empty();
    completed = Program.empty();

    alu = ALU();
    registers.reset();
    memory.clear();
    decoder.reset();
    controlUnit.reset();
}

// Set CPU error
void CPU::setError(const std::string& message) {
    lastError = message;
    halt();
}

// Stop CPU explicitly
void CPU::halt() {
    running = false;
    completed = false;
    controlUnit.halt();
}

// Execute current instruction
bool CPU::execute() {
    if (!running || controlUnit.isHalted()) {
        return false;
    }

    try {
        // Decode instruction
        if (!decoder.decode(IR)) {
            setError(decoder.getErrorMessage());
            return false;
        }

        // Send opcode to Control Unit
        controlUnit.decodeInstruction(decoder.getOpcode());

        std::string operation = controlUnit.executeInstruction();

        // HALT
        if (operation == "HALT") {
            halt();
            return true;
        }

        // JZ
        if (operation == "JZ") {
            if (controlUnit.checkCondition()) {
                int address = std::stoi(decoder.getOperand(0));

                if (!setPC(address)) {
                    return false;
                }
            }

            return true;
        }

        // Unknown instruction
        if (operation == "UNKNOWN") {
            setError("Unknown instruction.");
            return false;
        }

        // LOADI
        if (operation == "LOADI") {
            int destination = decoder.getOperand(0)[1] - '0';
            int value = std::stoi(decoder.getOperand(1));

            registers.write(destination, value);
            return true;
        }

        // JMP
        if (operation == "JMP") {
            int address = std::stoi(decoder.getOperand(0));
            return setPC(address);
        }

        // LOAD
        if (operation == "LOAD") {
            int destination = decoder.getOperand(0)[1] - '0';
            int address = std::stoi(decoder.getOperand(1));

            int value = memory.read(address);
            registers.write(destination, value);

            return true;
        }

        // STORE
        if (operation == "STORE") {
            int source = decoder.getOperand(0)[1] - '0';
            int address = std::stoi(decoder.getOperand(1));

            int value = registers.read(source);
            memory.write(address, value);

            return true;
        }

        // ADD
        if (operation == "ADD") {
            int destination = decoder.getOperand(0)[1] - '0';
            int source1 = decoder.getOperand(1)[1] - '0';
            int source2 = decoder.getOperand(2)[1] - '0';

            int result = alu.add(
                registers.read(source1),
                registers.read(source2)
            );

            registers.write(destination, result);
            controlUnit.setZeroFlag(alu.getZeroFlag());

            return true;
        }

        // SUB
        if (operation == "SUB") {
            int destination = decoder.getOperand(0)[1] - '0';
            int source1 = decoder.getOperand(1)[1] - '0';
            int source2 = decoder.getOperand(2)[1] - '0';

            int result = alu.subtract(
                registers.read(source1),
                registers.read(source2)
            );

            registers.write(destination, result);
            controlUnit.setZeroFlag(alu.getZeroFlag());

            return true;
        }

        // AND
        if (operation == "AND") {
            int destination = decoder.getOperand(0)[1] - '0';
            int source1 = decoder.getOperand(1)[1] - '0';
            int source2 = decoder.getOperand(2)[1] - '0';

            int result = alu.AND(
                registers.read(source1),
                registers.read(source2)
            );

            registers.write(destination, result);
            controlUnit.setZeroFlag(alu.getZeroFlag());

            return true;
        }

        // OR
        if (operation == "OR") {
            int destination = decoder.getOperand(0)[1] - '0';
            int source1 = decoder.getOperand(1)[1] - '0';
            int source2 = decoder.getOperand(2)[1] - '0';

            int result = alu.OR(
                registers.read(source1),
                registers.read(source2)
            );

            registers.write(destination, result);
            controlUnit.setZeroFlag(alu.getZeroFlag());

            return true;
        }

        // XOR
        if (operation == "XOR") {
            int destination = decoder.getOperand(0)[1] - '0';
            int source1 = decoder.getOperand(1)[1] - '0';
            int source2 = decoder.getOperand(2)[1] - '0';

            int result = alu.XOR(
                registers.read(source1),
                registers.read(source2)
            );

            registers.write(destination, result);
            controlUnit.setZeroFlag(alu.getZeroFlag());

            return true;
        }

        // NOT
        if (operation == "NOT") {
            int destination = decoder.getOperand(0)[1] - '0';
            int source = decoder.getOperand(1)[1] - '0';

            int result = alu.NOT(registers.read(source));

            registers.write(destination, result);
            controlUnit.setZeroFlag(alu.getZeroFlag());

            return true;
        }

        setError("Unsupported instruction.");
        return false;
    }
    catch (const std::exception& error) {
        setError(std::string("Execution error: ") + error.what());
        return false;
    }
}

// Execute one instruction
bool CPU::step() {
    if (!running || controlUnit.isHalted()) {
        return false;
    }

    if (!fetch()) {
        return false;
    }

    bool success = execute();

    if (success && running && !controlUnit.isHalted()
        && PC >= static_cast<int>(Program.size())) {

        running = false;
        completed = true;
    }

    return success;
}

// Execute complete program
void CPU::run() {
    while (running && !controlUnit.isHalted()) {
        if (!step()) {
            break;
        }
    }
}

// Get Program Counter
int CPU::getPC() const {
    return PC;
}

// Get Instruction Register
std::string CPU::getIR() const {
    return IR;
}

// Check CPU status
bool CPU::isRunning() const {
    return running;
}

// Check if CPU is halted
bool CPU::isHalted() const {
    return controlUnit.isHalted();
}

// Check if program completed naturally
bool CPU::isCompleted() const {
    return completed;
}

// Get Program size
int CPU::getProgramSize() const {
    return static_cast<int>(Program.size());
}

// Get register value
int CPU::getRegisterValue(int index) const {
    return registers.read(index);
}

// Get memory value
int CPU::getMemoryValue(int address) const {
    return memory.read(address);
}

// Get Zero Flag
bool CPU::getZeroFlag() const {
    return alu.getZeroFlag();
}

// Set Program Counter
bool CPU::setPC(int address) {
    if (address < 0 || address >= static_cast<int>(Program.size())) {
        setError("Invalid jump address: " + std::to_string(address));
        return false;
    }

    PC = address;
    running = true;
    completed = false;

    return true;
}

// Check if an error occurred
bool CPU::hasError() const {
    return !lastError.empty();
}

// Get last error
std::string CPU::getLastError() const {
    return lastError;
}

// Clear last error
void CPU::clearError() {
    lastError.clear();
}
