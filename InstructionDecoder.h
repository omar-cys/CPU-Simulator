
#ifndef INSTRUCTIONDECODER_H
#define INSTRUCTIONDECODER_H

#include <string>

class InstructionDecoder {
private:
    std::string opcode;
    std::string operands[3];
    int operandCount;
    bool valid;
    std::string errorMessage;

public:
    InstructionDecoder();

    bool decode(const std::string& instruction);

    std::string getOpcode() const;
    std::string getOperand(int index) const;
    int getOperandCount() const;
    bool isValid() const;
    std::string getErrorMessage() const;

    void reset();
};

#endif
