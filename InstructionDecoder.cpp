
#include "InstructionDecoder.h"

#include <sstream>
#include <algorithm>
#include <cctype>

// Helper functions
namespace {

    std::string trim(const std::string& value) {
        const std::string whitespace = " \t\r\n";

        size_t start = value.find_first_not_of(whitespace);

        if (start == std::string::npos) {
            return "";
        }

        size_t end = value.find_last_not_of(whitespace);

        return value.substr(start, end - start + 1);
    }

    bool isRegister(const std::string& value) {
        return value.size() == 2 &&
               value[0] == 'R' &&
               value[1] >= '0' &&
               value[1] <= '3';
    }

    bool isNumber(const std::string& value) {
        if (value.empty()) {
            return false;
        }

        int number = 0;

        for (char c : value) {
            if (!std::isdigit(static_cast<unsigned char>(c))) {
                return false;
            }

            int digit = c - '0';

            if (number > (255 - digit) / 10) {
                return false;
            }

            number = number * 10 + digit;
        }

        return true;
    }

}

// Constructor
InstructionDecoder::InstructionDecoder() {
    reset();
}

// Reset Decoder
void InstructionDecoder::reset() {
    opcode.clear();

    for (int i = 0; i < 3; i++) {
        operands[i].clear();
    }

    operandCount = 0;
    valid = false;
    errorMessage.clear();
}

// Decode Instruction
bool InstructionDecoder::decode(const std::string& instruction) {

    reset();

    auto fail = [this](const std::string& message) {
        reset();
        errorMessage = message;
        return false;
    };

    std::string cleaned = instruction;

    // Convert instruction to uppercase
    std::transform(
        cleaned.begin(),
        cleaned.end(),
        cleaned.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::toupper(c));
        }
    );

    std::stringstream ss(cleaned);

    if (!(ss >> opcode)) {
        return fail("Empty instruction.");
    }

    std::string remaining;
    std::getline(ss, remaining);

    remaining = trim(remaining);

    // Reject a trailing comma
    if (!remaining.empty() && remaining.back() == ',') {
        return fail("Empty operand.");
    }

    // Read operands only if they exist
    if (!remaining.empty()) {

        std::stringstream operandStream(remaining);
        std::string token;

        while (std::getline(operandStream, token, ',')) {

            token = trim(token);

            if (token.empty()) {
                return fail("Empty operand.");
            }

            if (operandCount >= 3) {
                return fail("Too many operands.");
            }

            operands[operandCount++] = token;
        }
    }

    bool correct = false;

    // LOADI
    if (opcode == "LOADI") {

        correct = operandCount == 2 &&
                  isRegister(operands[0]) &&
                  isNumber(operands[1]);

    }

    // LOAD and STORE
    else if (opcode == "LOAD" || opcode == "STORE") {

        correct = operandCount == 2 &&
                  isRegister(operands[0]) &&
                  isNumber(operands[1]);

    }

    // Arithmetic and logical instructions
    else if (
        opcode == "ADD" ||
        opcode == "SUB" ||
        opcode == "AND" ||
        opcode == "OR" ||
        opcode == "XOR"
    ) {

        correct = operandCount == 3 &&
                  isRegister(operands[0]) &&
                  isRegister(operands[1]) &&
                  isRegister(operands[2]);

    }

    // NOT
    else if (opcode == "NOT") {

        correct = operandCount == 2 &&
                  isRegister(operands[0]) &&
                  isRegister(operands[1]);

    }

    // Jump instructions
    else if (opcode == "JMP" || opcode == "JZ") {

        correct = operandCount == 1 &&
                  isNumber(operands[0]);

    }

    // HALT
    else if (opcode == "HALT") {

        correct = operandCount == 0;

    }

    // Unknown instruction
    else {

        return fail("Unknown instruction: " + opcode);

    }

    if (!correct) {
        return fail(
            "Invalid operands or operand count for: " + opcode
        );
    }

    valid = true;

    return true;
}

// Get Opcode
std::string InstructionDecoder::getOpcode() const {
    return opcode;
}

// Get Operand
std::string InstructionDecoder::getOperand(int index) const {

    if (index < 0 || index >= operandCount) {
        return "";
    }

    return operands[index];
}

// Get Operand Count
int InstructionDecoder::getOperandCount() const {
    return operandCount;
}

// Check Validity
bool InstructionDecoder::isValid() const {
    return valid;
}

// Get Error Message
std::string InstructionDecoder::getErrorMessage() const {
    return errorMessage;
}
