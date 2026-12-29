
#include <iostream>
#include <vector>
#include <string>

#include "CPU.h"

int main() {
    CPU cpu;

    const std::vector<std::string> program = {
        "LOADI R0, 10",
        "LOADI R1, 20",
        "ADD R2, R0, R1",
        "HALT"
    };

    cpu.loadProgram(program);

    std::cout << "================================\n";
    std::cout << "       CPU SIMULATOR\n";
    std::cout << "================================\n\n";

    std::cout << "Program loaded successfully.\n";
    std::cout << "Starting execution...\n\n";

    cpu.run();

    std::cout << "========== EXECUTION RESULTS ==========\n";

    std::cout << "R0: " << cpu.getRegisterValue(0) << '\n';
    std::cout << "R1: " << cpu.getRegisterValue(1) << '\n';
    std::cout << "R2: " << cpu.getRegisterValue(2) << '\n';
    std::cout << "R3: " << cpu.getRegisterValue(3) << '\n';

    std::cout << "PC: " << cpu.getPC() << '\n';
    std::cout << "IR: " << cpu.getIR() << '\n';
    std::cout << "Zero Flag: "
              << (cpu.getZeroFlag() ? "TRUE" : "FALSE") << '\n';

    std::cout << "\n========== CPU STATUS ==========\n";

    if (cpu.hasError()) {
        std::cout << "Status: ERROR\n";
        std::cout << "Message: " << cpu.getLastError() << '\n';
    }
    else if (cpu.isHalted()) {
        std::cout << "Status: HALTED\n";
    }
    else if (cpu.isCompleted()) {
        std::cout << "Status: COMPLETED\n";
    }
    else if (cpu.isRunning()) {
        std::cout << "Status: RUNNING\n";
    }

    std::cout << "\n================================\n";
    std::cout << "       END OF EXECUTION\n";
    std::cout << "================================\n";

    return cpu.hasError() ? 1 : 0;
}
