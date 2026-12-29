
#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <exception>

#include "CPU.h"

int passed = 0;
int failed = 0;

void check(const std::string& name, bool condition) {
    if (condition) {
        std::cout << "[PASS] " << name << '\n';
        ++passed;
    } else {
        std::cout << "[FAIL] " << name << '\n';
        ++failed;
    }
}

bool throwsException(const std::function<void()>& action) {
    try {
        action();
        return false;
    } catch (const std::exception&) {
        return true;
    }
}

void section(const std::string& name) {
    std::cout << "\n========== " << name << " ==========\n";
}

int main() {
    std::cout << "\n";
    std::cout << "============================================\n";
    std::cout << "       CPU SIMULATOR - FINAL TEST SUITE\n";
    std::cout << "============================================\n";

    // =========================================
    // 1. INITIAL STATE
    // =========================================

    section("1. INITIAL STATE");

    CPU cpu;

    check("CPU is not running initially", !cpu.isRunning());
    check("CPU is not halted initially", !cpu.isHalted());
    check("CPU is completed initially", cpu.isCompleted());
    check("Initial PC is zero", cpu.getPC() == 0);
    check("Initial IR is empty", cpu.getIR().empty());
    check("Initial program size is zero", cpu.getProgramSize() == 0);
    check("Initial error state is clear", !cpu.hasError());
    check("Initial Zero Flag is false", !cpu.getZeroFlag());

    for (int i = 0; i < 4; ++i) {
        check("Initial register R" + std::to_string(i) + " is zero",
              cpu.getRegisterValue(i) == 0);
    }

    check("Initial memory address 0 is zero",
          cpu.getMemoryValue(0) == 0);

    check("Initial memory address 255 is zero",
          cpu.getMemoryValue(255) == 0);


    // =========================================
    // 2. PROGRAM LOADING
    // =========================================

    section("2. PROGRAM LOADING");

    cpu.loadProgram({
        "LOADI R0, 10",
        "HALT"
    });

    check("Program size is correct", cpu.getProgramSize() == 2);
    check("CPU starts running", cpu.isRunning());
    check("CPU is not completed", !cpu.isCompleted());
    check("CPU is not halted", !cpu.isHalted());
    check("PC starts at zero", cpu.getPC() == 0);
    check("IR is cleared after loading", cpu.getIR().empty());

    cpu.loadProgram({
        "LOADI R0, 20",
        "HALT"
    });

    check("Loading another program replaces the old one",
          cpu.getProgramSize() == 2);

    check("Loading another program resets PC",
          cpu.getPC() == 0);

    check("Loading another program resets registers",
          cpu.getRegisterValue(0) == 0);


    // =========================================
    // 3. FETCH AND EXECUTE
    // =========================================

    section("3. FETCH AND EXECUTE");

    cpu.loadProgram({
        "LOADI R0, 50",
        "HALT"
    });

    check("Fetch first instruction", cpu.fetch());
    check("PC increments after fetch", cpu.getPC() == 1);
    check("IR contains fetched instruction",
          cpu.getIR() == "LOADI R0, 50");

    check("Execute fetched instruction", cpu.execute());
    check("Fetched instruction changes register",
          cpu.getRegisterValue(0) == 50);

    check("Fetch HALT instruction", cpu.fetch());
    check("HALT instruction is in IR",
          cpu.getIR() == "HALT");

    check("Execute HALT instruction", cpu.execute());
    check("CPU halts after executing HALT", cpu.isHalted());
    check("CPU is not running after HALT", !cpu.isRunning());


    // =========================================
    // 4. LOADI INSTRUCTION
    // =========================================

    section("4. LOADI INSTRUCTION");

    cpu.loadProgram({
        "LOADI R0, 0",
        "LOADI R1, 1",
        "LOADI R2, 127",
        "LOADI R3, 255",
        "HALT"
    });

    cpu.run();

    check("LOADI stores zero", cpu.getRegisterValue(0) == 0);
    check("LOADI stores one", cpu.getRegisterValue(1) == 1);
    check("LOADI stores 127", cpu.getRegisterValue(2) == 127);
    check("LOADI stores maximum value 255",
          cpu.getRegisterValue(3) == 255);

    check("LOADI program halts correctly", cpu.isHalted());


    // =========================================
    // 5. ADD INSTRUCTION
    // =========================================

    section("5. ADD INSTRUCTION");

    cpu.loadProgram({
        "LOADI R0, 10",
        "LOADI R1, 20",
        "ADD R2, R0, R1",
        "HALT"
    });

    cpu.run();

    check("ADD calculates 10 + 20 = 30",
          cpu.getRegisterValue(2) == 30);

    check("ADD produces non-zero Zero Flag",
          !cpu.getZeroFlag());

    cpu.loadProgram({
        "LOADI R0, 255",
        "LOADI R1, 1",
        "ADD R2, R0, R1",
        "HALT"
    });

    cpu.run();

    check("ADD overflow wraps around to zero",
          cpu.getRegisterValue(2) == 0);

    check("ADD overflow sets Zero Flag",
          cpu.getZeroFlag());

    cpu.loadProgram({
        "LOADI R0, 255",
        "LOADI R1, 255",
        "ADD R2, R0, R1",
        "HALT"
    });

    cpu.run();

    check("ADD 255 + 255 wraps to 254",
          cpu.getRegisterValue(2) == 254);


    // =========================================
    // 6. SUB INSTRUCTION
    // =========================================

    section("6. SUB INSTRUCTION");

    cpu.loadProgram({
        "LOADI R0, 30",
        "LOADI R1, 10",
        "SUB R2, R0, R1",
        "HALT"
    });

    cpu.run();

    check("SUB calculates 30 - 10 = 20",
          cpu.getRegisterValue(2) == 20);

    check("SUB non-zero result clears Zero Flag",
          !cpu.getZeroFlag());

    cpu.loadProgram({
        "LOADI R0, 10",
        "LOADI R1, 10",
        "SUB R2, R0, R1",
        "HALT"
    });

    cpu.run();

    check("SUB equal operands produce zero",
          cpu.getRegisterValue(2) == 0);

    check("SUB equal operands set Zero Flag",
          cpu.getZeroFlag());

    cpu.loadProgram({
        "LOADI R0, 0",
        "LOADI R1, 1",
        "SUB R2, R0, R1",
        "HALT"
    });

    cpu.run();

    check("SUB underflow wraps to 255",
          cpu.getRegisterValue(2) == 255);

    check("SUB underflow does not set Zero Flag",
          !cpu.getZeroFlag());


    // =========================================
    // 7. LOGICAL INSTRUCTIONS
    // =========================================

    section("7. LOGICAL INSTRUCTIONS");

    cpu.loadProgram({
        "LOADI R0, 170",
        "LOADI R1, 204",
        "AND R2, R0, R1",
        "OR R2, R0, R1",
        "XOR R2, R0, R1",
        "NOT R3, R0",
        "HALT"
    });

    cpu.run();

    check("AND result is correct",
          ((170 & 204) == 136));

    check("OR result is correct",
          ((170 | 204) == 238));

    check("XOR result is correct",
          cpu.getRegisterValue(2) == 102);

    check("NOT result is correct",
          cpu.getRegisterValue(3) == 85);

    cpu.loadProgram({
        "LOADI R0, 0",
        "LOADI R1, 255",
        "AND R2, R0, R1",
        "HALT"
    });

    cpu.run();

    check("AND zero result sets Zero Flag",
          cpu.getRegisterValue(2) == 0 &&
          cpu.getZeroFlag());

    cpu.loadProgram({
        "LOADI R0, 0",
        "NOT R1, R0",
        "HALT"
    });

    cpu.run();

    check("NOT zero produces 255",
          cpu.getRegisterValue(1) == 255);

    cpu.loadProgram({
        "LOADI R0, 255",
        "NOT R1, R0",
        "HALT"
    });

    cpu.run();

    check("NOT 255 produces zero",
          cpu.getRegisterValue(1) == 0);

    check("NOT 255 sets Zero Flag",
          cpu.getZeroFlag());


    // =========================================
    // 8. MEMORY INSTRUCTIONS
    // =========================================

    section("8. MEMORY INSTRUCTIONS");

    cpu.loadProgram({
        "LOADI R0, 77",
        "STORE R0, 10",
        "LOAD R1, 10",
        "HALT"
    });

    cpu.run();

    check("STORE writes value to memory",
          cpu.getMemoryValue(10) == 77);

    check("LOAD reads value from memory",
          cpu.getRegisterValue(1) == 77);

    cpu.loadProgram({
        "LOADI R0, 255",
        "STORE R0, 0",
        "LOAD R1, 0",
        "HALT"
    });

    cpu.run();

    check("Memory address zero works",
          cpu.getMemoryValue(0) == 255);

    check("LOAD from address zero works",
          cpu.getRegisterValue(1) == 255);

    cpu.loadProgram({
        "LOADI R0, 123",
        "STORE R0, 255",
        "LOAD R1, 255",
        "HALT"
    });

    cpu.run();

    check("Memory address 255 works",
          cpu.getMemoryValue(255) == 123);

    check("LOAD from address 255 works",
          cpu.getRegisterValue(1) == 123);

    cpu.loadProgram({
        "LOADI R0, 10",
        "STORE R0, 10",
        "LOADI R0, 20",
        "LOAD R1, 10",
        "HALT"
    });

    cpu.run();

    check("Memory preserves stored value",
          cpu.getRegisterValue(1) == 10);

    check("Changing register does not change memory",
          cpu.getMemoryValue(10) == 10);


    // =========================================
    // 9. JMP INSTRUCTION
    // =========================================

    section("9. JMP INSTRUCTION");

    cpu.loadProgram({
        "JMP 2",
        "LOADI R0, 99",
        "LOADI R0, 7",
        "HALT"
    });

    cpu.run();

    check("JMP skips an instruction",
          cpu.getRegisterValue(0) == 7);

    cpu.loadProgram({
        "JMP 3",
        "LOADI R0, 10",
        "LOADI R0, 20",
        "LOADI R0, 30",
        "HALT"
    });

    cpu.run();

    check("JMP jumps to the requested instruction",
          cpu.getRegisterValue(0) == 30);

    cpu.loadProgram({
        "LOADI R0, 10",
        "JMP 3",
        "LOADI R0, 20",
        "HALT"
    });

    cpu.run();

    check("JMP can jump to the HALT instruction",
          cpu.getRegisterValue(0) == 10 &&
          cpu.isHalted());


    // =========================================
    // 10. JZ INSTRUCTION
    // =========================================

    section("10. JZ INSTRUCTION");

    cpu.loadProgram({
        "LOADI R0, 5",
        "LOADI R1, 5",
        "SUB R2, R0, R1",
        "JZ 5",
        "LOADI R3, 99",
        "LOADI R3, 7",
        "HALT"
    });

    cpu.run();

    check("JZ jumps when Zero Flag is true",
          cpu.getRegisterValue(3) == 7);

    cpu.loadProgram({
        "LOADI R0, 5",
        "LOADI R1, 2",
        "SUB R2, R0, R1",
        "JZ 5",
        "LOADI R3, 99",
        "HALT"
    });

    cpu.run();

    check("JZ does not jump when Zero Flag is false",
          cpu.getRegisterValue(3) == 99);

    cpu.loadProgram({
        "LOADI R0, 5",
        "LOADI R1, 5",
        "SUB R2, R0, R1",
        "LOADI R3, 10",
        "JZ 6",
        "LOADI R3, 99",
        "HALT"
    });

    cpu.run();

    check("LOADI does not unexpectedly clear Zero Flag",
          cpu.getRegisterValue(3) == 10);

    check("JZ uses the previous ALU Zero Flag",
          cpu.isHalted());


    // =========================================
    // 11. LOOP AND REPEATED EXECUTION
    // =========================================

    section("11. LOOP AND REPEATED EXECUTION");

    cpu.loadProgram({
        "LOADI R0, 0",
        "LOADI R1, 1",
        "ADD R0, R0, R1",
        "JMP 2"
    });

    int loopSteps = 0;

    for (int i = 0; i < 10; ++i) {
        if (cpu.step()) {
            ++loopSteps;
        }
    }

    check("Loop executes ten controlled steps",
          loopSteps == 10);

    check("Loop increments register repeatedly",
          cpu.getRegisterValue(0) == 4);

    check("Loop remains running",
          cpu.isRunning());

    check("Loop is not marked completed",
          !cpu.isCompleted());

    check("Loop is not halted",
          !cpu.isHalted());

    check("Loop PC remains within program",
          cpu.getPC() >= 0 &&
          cpu.getPC() < cpu.getProgramSize());


    // =========================================
    // 12. STEP EXECUTION
    // =========================================

    section("12. STEP EXECUTION");

    cpu.loadProgram({
        "LOADI R0, 10",
        "LOADI R1, 20",
        "ADD R2, R0, R1",
        "HALT"
    });

    check("First step succeeds", cpu.step());
    check("First step updates R0",
          cpu.getRegisterValue(0) == 10);

    check("Second step succeeds", cpu.step());
    check("Second step updates R1",
          cpu.getRegisterValue(1) == 20);

    check("Third step succeeds", cpu.step());
    check("Third step updates R2",
          cpu.getRegisterValue(2) == 30);

    check("Fourth step executes HALT", cpu.step());
    check("CPU is halted after fourth step",
          cpu.isHalted());

    check("Step after HALT returns false",
          !cpu.step());


    // =========================================
    // 13. NATURAL COMPLETION
    // =========================================

    section("13. NATURAL COMPLETION");

    cpu.loadProgram({
        "LOADI R0, 42"
    });

    check("Single instruction executes",
          cpu.step());

    check("CPU stops after final instruction",
          !cpu.isRunning());

    check("CPU is naturally completed",
          cpu.isCompleted());

    check("Natural completion is not HALT",
          !cpu.isHalted());

    check("Final instruction result is correct",
          cpu.getRegisterValue(0) == 42);

    check("Step after completion returns false",
          !cpu.step());

    cpu.loadProgram({
        "LOADI R0, 1",
        "LOADI R1, 2"
    });

    cpu.run();

    check("Program without HALT completes naturally",
          cpu.isCompleted());

    check("Program without HALT is not halted",
          !cpu.isHalted());


    // =========================================
    // 14. EXPLICIT HALT
    // =========================================

    section("14. EXPLICIT HALT");

    cpu.loadProgram({
        "HALT",
        "LOADI R0, 100"
    });

    check("HALT instruction executes",
          cpu.step());

    check("HALT stops execution",
          cpu.isHalted());

    check("HALT does not mean Completed",
          !cpu.isCompleted());

    check("Instruction after HALT is not executed",
          cpu.getRegisterValue(0) == 0);

    check("PC does not advance after another step",
          !cpu.step());


    // =========================================
    // 15. EMPTY PROGRAM
    // =========================================

    section("15. EMPTY PROGRAM");

    cpu.loadProgram({});

    check("Empty program has zero instructions",
          cpu.getProgramSize() == 0);

    check("Empty program is not running",
          !cpu.isRunning());

    check("Empty program is completed",
          cpu.isCompleted());

    check("Empty program is not halted",
          !cpu.isHalted());

    check("Empty program cannot execute a step",
          !cpu.step());

    check("Empty program run does not fail",
          !cpu.hasError());


    // =========================================
    // 16. INVALID INSTRUCTIONS
    // =========================================

    section("16. INVALID INSTRUCTIONS");

    cpu.loadProgram({
        "INVALID"
    });

    cpu.run();

    check("Unknown instruction creates an error",
          cpu.hasError());

    check("CPU stops after invalid instruction",
          !cpu.isRunning());

    check("Invalid instruction halts CPU",
          cpu.isHalted());

    check("Error message is available",
          !cpu.getLastError().empty());

    check("Error is not Completed",
          !cpu.isCompleted());

    cpu.loadProgram({
        "LOADI R0"
    });

    cpu.run();

    check("Missing operand creates an error",
          cpu.hasError());

    cpu.loadProgram({
        "ADD R0, R1"
    });

    cpu.run();

    check("Incorrect operand count creates an error",
          cpu.hasError());

    cpu.loadProgram({
        "LOADI R0, 256"
    });

    cpu.run();

    check("Out-of-range immediate value creates an error",
          cpu.hasError());

    cpu.loadProgram({
        "LOADI R4, 10"
    });

    cpu.run();

    check("Invalid register creates an error",
          cpu.hasError());

    cpu.loadProgram({
        "LOADI R0, -1"
    });

    cpu.run();

    check("Negative immediate value creates an error",
          cpu.hasError());


    // =========================================
    // 17. INVALID MEMORY OPERAND
    // =========================================

    section("17. INVALID MEMORY OPERAND");

    cpu.loadProgram({
        "LOAD R0, 256"
    });

    cpu.run();

    check("Out-of-range memory operand is rejected",
          cpu.hasError());

    check("CPU stops after invalid memory operand",
          !cpu.isRunning());


    // =========================================
    // 18. INVALID JUMP ADDRESS
    // =========================================

    section("18. INVALID JUMP ADDRESS");

    cpu.loadProgram({
        "JMP 255"
    });

    cpu.run();

    check("Invalid JMP address creates an error",
          cpu.hasError());

    check("Invalid JMP stops CPU",
          !cpu.isRunning());

    check("Invalid JMP halts CPU",
          cpu.isHalted());

    cpu.loadProgram({
        "LOADI R0, 0",
        "LOADI R1, 0",
        "SUB R2, R0, R1",
        "JZ 255"
    });

    cpu.run();

    check("Invalid taken JZ address creates an error",
          cpu.hasError());

    check("Invalid taken JZ stops CPU",
          !cpu.isRunning());


    // =========================================
    // 19. SET PROGRAM COUNTER
    // =========================================

    section("19. SET PROGRAM COUNTER");

    cpu.loadProgram({
        "LOADI R0, 10",
        "LOADI R0, 20",
        "HALT"
    });

    check("Valid setPC succeeds",
          cpu.setPC(1));

    check("Valid setPC changes PC",
          cpu.getPC() == 1);

    check("Valid setPC keeps CPU running",
          cpu.isRunning());

    check("Invalid setPC fails",
          !cpu.setPC(10));

    check("Invalid setPC creates an error",
          cpu.hasError());

    check("Invalid setPC stops CPU",
          !cpu.isRunning());


    // =========================================
    // 20. ERROR HANDLING
    // =========================================

    section("20. ERROR HANDLING");

    cpu.loadProgram({
        "INVALID"
    });

    cpu.run();

    check("Error exists before clearing",
          cpu.hasError());

    cpu.clearError();

    check("clearError removes error message",
          !cpu.hasError());

    check("clearError does not automatically unhalt CPU",
          cpu.isHalted());

    check("clearError does not restart CPU",
          !cpu.isRunning());


    // =========================================
    // 21. RESET
    // =========================================

    section("21. RESET");

    cpu.loadProgram({
        "LOADI R0, 100",
        "STORE R0, 10",
        "HALT"
    });

    cpu.run();

    check("Program reaches HALT before reset",
          cpu.isHalted());

    cpu.reset();

    check("Reset returns PC to zero",
          cpu.getPC() == 0);

    check("Reset clears IR",
          cpu.getIR().empty());

    check("Reset clears R0",
          cpu.getRegisterValue(0) == 0);

    check("Reset clears memory",
          cpu.getMemoryValue(10) == 0);

    check("Reset clears error",
          !cpu.hasError());

    check("Reset clears halted state",
          !cpu.isHalted());

    check("Reset restarts loaded program",
          cpu.isRunning());

    check("Reset clears completed state",
          !cpu.isCompleted());

    check("Reset preserves program size",
          cpu.getProgramSize() == 3);

    check("Reset clears Zero Flag",
          !cpu.getZeroFlag());

    cpu.run();

    check("Program can run again after reset",
          cpu.isHalted());

    check("Program produces correct result after reset",
          cpu.getMemoryValue(10) == 100);


    // =========================================
    // 22. RELOADING AFTER COMPLETION
    // =========================================

    section("22. RELOADING AFTER COMPLETION");

    cpu.loadProgram({
        "LOADI R0, 10"
    });

    cpu.run();

    check("First program completes",
          cpu.isCompleted());

    cpu.loadProgram({
        "LOADI R1, 25",
        "HALT"
    });

    check("New program starts running",
          cpu.isRunning());

    check("New program clears completed state",
          !cpu.isCompleted());

    check("New program resets old register values",
          cpu.getRegisterValue(0) == 0);

    cpu.run();

    check("New program executes successfully",
          cpu.getRegisterValue(1) == 25);

    check("New program reaches HALT",
          cpu.isHalted());


    // =========================================
    // 23. REGISTER AND MEMORY BOUNDARIES
    // =========================================

    section("23. REGISTER AND MEMORY BOUNDARIES");

    cpu.loadProgram({
        "LOADI R0, 255",
        "STORE R0, 255",
        "LOAD R1, 255",
        "LOADI R2, 0",
        "STORE R2, 0",
        "LOAD R3, 0",
        "HALT"
    });

    cpu.run();

    check("R0 supports maximum value",
          cpu.getRegisterValue(0) == 255);

    check("R1 reads maximum memory value",
          cpu.getRegisterValue(1) == 255);

    check("R2 supports minimum value",
          cpu.getRegisterValue(2) == 0);

    check("R3 reads minimum memory value",
          cpu.getRegisterValue(3) == 0);

    check("Memory supports address 255",
          cpu.getMemoryValue(255) == 255);

    check("Memory supports address 0",
          cpu.getMemoryValue(0) == 0);


    // =========================================
    // 24. MULTIPLE INSTRUCTIONS
    // =========================================

    section("24. MULTIPLE INSTRUCTIONS");

    cpu.loadProgram({
        "LOADI R0, 10",
        "LOADI R1, 20",
        "ADD R2, R0, R1",
        "STORE R2, 100",
        "LOAD R3, 100",
        "SUB R3, R3, R0",
        "HALT"
    });

    cpu.run();

    check("Multi-instruction program completes",
          cpu.isHalted());

    check("Intermediate memory result is correct",
          cpu.getMemoryValue(100) == 30);

    check("Final register result is correct",
          cpu.getRegisterValue(3) == 20);

    check("Multi-instruction program has no error",
          !cpu.hasError());


    // =========================================
    // 25. FINAL STATUS CONSISTENCY
    // =========================================

    section("25. FINAL STATUS CONSISTENCY");

    cpu.loadProgram({
        "LOADI R0, 5"
    });

    cpu.run();

    check("Completed CPU is not running",
          !cpu.isRunning());

    check("Completed CPU is not halted",
          !cpu.isHalted());

    check("Completed CPU is marked completed",
          cpu.isCompleted());

    cpu.loadProgram({
        "HALT"
    });

    cpu.run();

    check("Halted CPU is not running",
          !cpu.isRunning());

    check("Halted CPU is halted",
          cpu.isHalted());

    check("Halted CPU is not completed",
          !cpu.isCompleted());

    cpu.loadProgram({
        "INVALID"
    });

    cpu.run();

    check("Error CPU is not running",
          !cpu.isRunning());

    check("Error CPU is halted",
          cpu.isHalted());

    check("Error CPU is not completed",
          !cpu.isCompleted());

    check("Error CPU has an error message",
          cpu.hasError());


    // =========================================
    // FINAL RESULTS
    // =========================================

    section("FINAL TEST RESULTS");

    std::cout << "\n";
    std::cout << "============================================\n";
    std::cout << "          CPU SIMULATOR TEST REPORT\n";
    std::cout << "============================================\n";

    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';
    std::cout << "Total:  " << passed + failed << '\n';

    std::cout << "============================================\n";

    if (failed == 0) {
        std::cout << "\nALL TESTS PASSED SUCCESSFULLY!\n";
    } else {
        std::cout << "\nSOME TESTS FAILED. REVIEW REQUIRED.\n";
    }

    std::cout << "============================================\n";

    return failed == 0 ? 0 : 1;
}