
#include <emscripten/bind.h>

#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>

#include "CPU.h"

class CpuBridge {
private:
    CPU cpu;

public:
    CpuBridge() = default;

    void loadProgram(const std::string& source) {
        std::vector<std::string> instructions;
        std::istringstream input(source);
        std::string line;

        while (std::getline(input, line)) {
            const auto first = std::find_if_not(
                line.begin(), line.end(),
                [](unsigned char ch) { return std::isspace(ch); }
            );

            if (first == line.end()) {
                continue;
            }

            const auto last = std::find_if_not(
                line.rbegin(), line.rend(),
                [](unsigned char ch) { return std::isspace(ch); }
            ).base();

            instructions.emplace_back(first, last);
        }

        cpu.loadProgram(instructions);
    }

    bool step() {
        return cpu.step();
    }

    void reset() {
        cpu.reset();
    }

    void halt() {
        cpu.halt();
    }

    int getPC() const {
        return cpu.getPC();
    }

    std::string getIR() const {
        return cpu.getIR();
    }

    bool isRunning() const {
        return cpu.isRunning();
    }

    bool isHalted() const {
        return cpu.isHalted();
    }

    bool isCompleted() const {
        return cpu.isCompleted();
    }

    int getProgramSize() const {
        return cpu.getProgramSize();
    }

    int getRegisterValue(int index) const {
        return cpu.getRegisterValue(index);
    }

    int getMemoryValue(int address) const {
        return cpu.getMemoryValue(address);
    }

    bool getZeroFlag() const {
        return cpu.getZeroFlag();
    }

    bool hasError() const {
        return cpu.hasError();
    }

    std::string getLastError() const {
        return cpu.getLastError();
    }

    void clearError() {
        cpu.clearError();
    }
};

EMSCRIPTEN_BINDINGS(cpu_simulator_module) {
    emscripten::class_<CpuBridge>("CpuBridge")
        .constructor<>()
        .function("loadProgram", &CpuBridge::loadProgram)
        .function("step", &CpuBridge::step)
        .function("reset", &CpuBridge::reset)
        .function("halt", &CpuBridge::halt)
        .function("getPC", &CpuBridge::getPC)
        .function("getIR", &CpuBridge::getIR)
        .function("isRunning", &CpuBridge::isRunning)
        .function("isHalted", &CpuBridge::isHalted)
        .function("isCompleted", &CpuBridge::isCompleted)
        .function("getProgramSize", &CpuBridge::getProgramSize)
        .function("getRegisterValue", &CpuBridge::getRegisterValue)
        .function("getMemoryValue", &CpuBridge::getMemoryValue)
        .function("getZeroFlag", &CpuBridge::getZeroFlag)
        .function("hasError", &CpuBridge::hasError)
        .function("getLastError", &CpuBridge::getLastError)
        .function("clearError", &CpuBridge::clearError);
}
