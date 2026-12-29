/* =========================================================
   NEON CPU SIMULATOR
   Frontend Controller
   C++ / WebAssembly Integration
   ========================================================= */

import createCpuModule from "./wasm/cpu_engine.js";

/* =========================================================
   1. DOM HELPERS
   ========================================================= */

const $ = (id) => document.getElementById(id);

const state = {
    module: null,
    cpu: null,
    engineReady: false,
    programLoaded: false,
    running: false,
    runTimer: null,
    runDelay: 650,
    program: [],
    executedInstructions: 0,
    lastInstruction: "",
    lastOperation: null,
    operationCounts: {
        alu: 0,
        memory: 0,
        control: 0
    },
    instructionCounts: {},
    selectedMemoryAddress: null
};

const SUPPORTED_OPCODES = [
    "LOADI", "LOAD", "STORE",
    "ADD", "SUB", "AND", "OR", "XOR",
    "NOT", "JMP", "JZ", "HALT"
];

const ALU_OPCODES = ["ADD", "SUB", "AND", "OR", "XOR", "NOT"];
const MEMORY_OPCODES = ["LOAD", "STORE"];
const CONTROL_OPCODES = ["JMP", "JZ", "HALT"];


/* =========================================================
   READY-MADE PROGRAM PRESETS
   ========================================================= */

const PROGRAM_PRESETS = {

    addition: `LOADI R0, 10
LOADI R1, 20
ADD R2, R0, R1
HALT`,

    subtraction: `LOADI R0, 30
LOADI R1, 12
SUB R2, R0, R1
HALT`,

    logic: `LOADI R0, 12
LOADI R1, 10
AND R2, R0, R1
OR R3, R0, R1
HALT`,

    not: `LOADI R0, 15
NOT R1, R0
HALT`,

    memory: `LOADI R0, 42
STORE R0, 10
LOAD R1, 10
HALT`,

    conditional: `LOADI R0, 5
LOADI R1, 5
SUB R2, R0, R1
JZ 5
LOADI R3, 99
HALT`,

    jump: `LOADI R0, 10
JMP 3
LOADI R0, 99
LOADI R1, 20
ADD R2, R0, R1
HALT`
};


/* =========================================================
   2. NOTIFICATIONS
   ========================================================= */

function notify(message, type = "info") {
    let container = $("notificationContainer");

    if (!container) {
        container = document.createElement("div");
        container.id = "notificationContainer";
        container.className = "notification-container";
        document.body.appendChild(container);
    }

    const item = document.createElement("div");
    item.className = `notification ${type}`;
    item.textContent = message;

    container.appendChild(item);

    window.setTimeout(() => {
        item.style.opacity = "0";
        item.style.transform = "translateX(15px)";

        window.setTimeout(() => item.remove(), 250);
    }, 3500);
}


/* =========================================================
   3. ENGINE INITIALIZATION
   ========================================================= */

async function initializeEngine() {
    setEngineStatus(false, "Loading WebAssembly...");

    try {
        state.module = await createCpuModule();

        if (!state.module || !state.module.CpuBridge) {
            throw new Error("CpuBridge was not found in the WebAssembly module.");
        }

        state.cpu = new state.module.CpuBridge();
        state.engineReady = true;

        setEngineStatus(true, "Engine Online");

        updateDashboard();
        updateRegisters();
        updateMemory();
        updateALU();
        updateExecutionState("IDLE", "Load a program to begin execution.");

        enableButton("loadProgramBtn", true);

        notify("CPU Engine initialized successfully.", "success");

    } catch (error) {
        console.error("CPU Engine initialization failed:", error);

        state.engineReady = false;
        setEngineStatus(false, "Engine Error");

        updateExecutionState(
            "ERROR",
            "Unable to initialize the CPU engine. Check the WebAssembly files."
        );

        notify(
            "Engine initialization failed. Check the browser Console.",
            "error"
        );
    }
}

function setEngineStatus(online, message) {
    const statusText = $("engineStatus");
    const statusDot = $("engineStatusDot");
    const sidebarText = $("sidebarStatusText");
    const sidebarDot = $("sidebarStatusDot");

    if (statusText) {
        statusText.textContent = message;
    }

    if (sidebarText) {
        sidebarText.textContent = online ? "ONLINE" : "OFFLINE";
    }

    [statusDot, sidebarDot].forEach(dot => {
        if (!dot) return;

        dot.classList.toggle("online", online);
        dot.classList.toggle("offline", !online);
    });
}


/* =========================================================
   4. BUTTON HELPERS
   ========================================================= */

function enableButton(id, enabled) {
    const button = $(id);

    if (button) {
        button.disabled = !enabled;
    }
}


/* =========================================================
   5. PROGRAM EDITOR
   ========================================================= */

function getEditorSource() {
    return $("codeEditor")?.value ?? "";
}

function getCleanProgram(source) {
    return source
        .split(/\r?\n/)
        .map(line => line.trim())
        .filter(line => line.length > 0);
}

function updateEditorInformation() {
    const source = getEditorSource();
    const lines = source.split(/\r?\n/).length;

    const count = $("characterCount");
    const lineNumbers = $("lineNumbers");

    if (count) {
        count.textContent = `${lines} LINES`;
    }

    if (lineNumbers) {
        lineNumbers.replaceChildren();

        for (let i = 1; i <= lines; i++) {
            const line = document.createElement("span");
            line.textContent = String(i);
            lineNumbers.appendChild(line);
        }
    }
}

function setEditorStatus(message, isError = false) {
    const element = $("editorStatus");

    if (!element) return;

    element.textContent = message;
    element.style.color = isError ? "#ff4567" : "#00f58a";
}


/* =========================================================
   6. ASSEMBLY VALIDATION
   ========================================================= */

function validateProgram(source) {
    const instructions = getCleanProgram(source);

    if (instructions.length === 0) {
        return {
            valid: false,
            error: "The program is empty."
        };
    }

    const parsedInstructions = [];

    for (let index = 0; index < instructions.length; index++) {
        const original = instructions[index];
        const instruction = original.toUpperCase();

        if (instruction.startsWith(";") || instruction.startsWith("//")) {
            return {
                valid: false,
                error: `Comments are not supported. Line ${index + 1}.`
            };
        }

        const match = instruction.match(/^([A-Z]+)(?:\s+(.*))?$/);

        if (!match) {
            return {
                valid: false,
                error: `Invalid instruction format at line ${index + 1}.`
            };
        }

        const opcode = match[1];
        const operandText = (match[2] || "").trim();

        if (!SUPPORTED_OPCODES.includes(opcode)) {
            return {
                valid: false,
                error: `Unknown instruction "${opcode}" at line ${index + 1}.`
            };
        }

        let operands = [];

        if (operandText.length > 0) {
            operands = operandText.split(",").map(item => item.trim());

            if (operands.some(item => item.length === 0)) {
                return {
                    valid: false,
                    error: `Empty operand at line ${index + 1}.`
                };
            }
        }

        const result = validateOperands(opcode, operands, index + 1);

        if (!result.valid) {
            return result;
        }

        parsedInstructions.push({
            opcode,
            operands,
            source: original
        });
    }

    for (let index = 0; index < parsedInstructions.length; index++) {
        const instruction = parsedInstructions[index];

        if (instruction.opcode === "JMP" || instruction.opcode === "JZ") {
            const address = Number(instruction.operands[0]);

            if (address < 0 || address >= parsedInstructions.length) {
                return {
                    valid: false,
                    error: `Jump address ${address} is outside the program at line ${index + 1}.`
                };
            }
        }
    }

    return {
        valid: true,
        instructions: parsedInstructions
    };
}

function validateOperands(opcode, operands, lineNumber) {
    const registerPattern = /^R[0-3]$/;
    const numberPattern = /^\d+$/;

    const invalid = () => ({
        valid: false,
        error: `Invalid operands for ${opcode} at line ${lineNumber}.`
    });

    const validRegister = value => registerPattern.test(value);
    const validNumber = value =>
        numberPattern.test(value) &&
        Number(value) >= 0 &&
        Number(value) <= 255;

    switch (opcode) {
        case "LOADI":
            if (
                operands.length !== 2 ||
                !validRegister(operands[0]) ||
                !validNumber(operands[1])
            ) return invalid();
            break;

        case "LOAD":
        case "STORE":
            if (
                operands.length !== 2 ||
                !validRegister(operands[0]) ||
                !validNumber(operands[1])
            ) return invalid();
            break;

        case "ADD":
        case "SUB":
        case "AND":
        case "OR":
        case "XOR":
            if (
                operands.length !== 3 ||
                !operands.every(validRegister)
            ) return invalid();
            break;

        case "NOT":
            if (
                operands.length !== 2 ||
                !operands.every(validRegister)
            ) return invalid();
            break;

        case "JMP":
        case "JZ":
            if (
                operands.length !== 1 ||
                !validNumber(operands[0])
            ) return invalid();
            break;

        case "HALT":
            if (operands.length !== 0) return invalid();
            break;
    }

    return { valid: true };
}


/* =========================================================
   7. LOAD PROGRAM
   ========================================================= */

function loadProgram() {
    if (!state.engineReady || !state.cpu) {
        notify("CPU Engine is not ready yet.", "error");
        return;
    }

    stopRunLoop();

    const validation = validateProgram(getEditorSource());

    if (!validation.valid) {
        state.programLoaded = false;

        setEditorStatus(validation.error, true);

        updateExecutionState("ERROR", validation.error);

        notify(validation.error, "error");

        enableButton("stepBtn", false);
        enableButton("runBtn", false);
        enableButton("pauseBtn", false);
        enableButton("resetBtn", false);

        return;
    }

    try {
        state.cpu.loadProgram(getEditorSource());

        if (state.cpu.hasError()) {
            throw new Error(state.cpu.getLastError());
        }

        state.program = validation.instructions;
        state.programLoaded = true;

        resetStatistics();

        state.executedInstructions = 0;
        state.lastInstruction = "";
        state.lastOperation = null;

        setEditorStatus("Program loaded successfully.");

        updateDashboard();
        updateRegisters();
        updateMemory();
        updateALU();
        updateArchitecture(null);
        updateExecutionState("READY", "Program loaded. Ready to execute.");

        enableButton("stepBtn", true);
        enableButton("runBtn", true);
        enableButton("pauseBtn", false);
        enableButton("resetBtn", true);

        notify(
            `${state.program.length} instructions loaded successfully.`,
            "success"
        );

    } catch (error) {
        console.error("Program loading error:", error);

        state.programLoaded = false;

        setEditorStatus(error.message, true);
        notify(error.message, "error");
    }
}


/* =========================================================
   8. RESET STATISTICS
   ========================================================= */

function resetStatistics() {
    state.operationCounts = {
        alu: 0,
        memory: 0,
        control: 0
    };

    state.instructionCounts = {};

    state.executedInstructions = 0;

    updateAnalytics();
}


/* =========================================================
   9. SINGLE STEP EXECUTION
   ========================================================= */

function executeStep() {
    if (!state.engineReady || !state.programLoaded || !state.cpu) {
        return false;
    }

    if (!state.cpu.isRunning()) {
        handleCpuStop();
        return false;
    }

    const previousPC = state.cpu.getPC();
    const instruction = state.program[previousPC];

    if (!instruction) {
        handleCpuStop();
        return false;
    }

    const previousRegisters = [0, 1, 2, 3].map(index =>
        state.cpu.getRegisterValue(index)
    );

    const previousFlag = state.cpu.getZeroFlag();

    try {
        const result = state.cpu.step();

        if (state.cpu.hasError()) {
            throw new Error(state.cpu.getLastError());
        }

        const currentRegisters = [0, 1, 2, 3].map(index =>
            state.cpu.getRegisterValue(index)
        );

        const changedRegister = currentRegisters.findIndex(
            (value, index) => value !== previousRegisters[index]
        );

        state.executedInstructions++;
        state.lastInstruction = instruction.source;
        state.lastOperation = buildOperationDetails(
            instruction,
            previousRegisters,
            currentRegisters,
            previousFlag
        );

        updateInstructionStatistics(instruction.opcode);

        updateDashboard();
        updateRegisters(changedRegister);
        updateMemory();
        updateALU();
        updateArchitecture(instruction.opcode);
        updateAnalytics();

        const halted = state.cpu.isHalted();
        const completed = state.cpu.isCompleted();
        const running = state.cpu.isRunning();

        if (halted) {
            updateExecutionState("HALTED", "The HALT instruction stopped the processor.");
            handleCpuStop();
            return false;
        }

        if (completed || !running) {
            updateExecutionState("COMPLETED", "All program instructions have finished.");
            handleCpuStop();
            return false;
        }

        updateExecutionState("RUNNING", "The CPU is executing instructions.");

        return result || running;

    } catch (error) {
        console.error("Execution error:", error);

        stopRunLoop();

        updateExecutionState("ERROR", error.message);

        notify(error.message, "error");

        return false;
    }
}

function buildOperationDetails(
    instruction,
    previousRegisters,
    currentRegisters,
    previousFlag
) {
    const opcode = instruction.opcode;
    const operands = instruction.operands;

    let operandA = 0;
    let operandB = 0;
    let result = 0;

    if (ALU_OPCODES.includes(opcode)) {
        const sourceA = operands[1];

        if (sourceA && /^R[0-3]$/.test(sourceA)) {
            operandA = previousRegisters[Number(sourceA[1])];
        }

        if (operands[2] && /^R[0-3]$/.test(operands[2])) {
            operandB = previousRegisters[Number(operands[2][1])];
        }

        const destination = operands[0];

        if (destination && /^R[0-3]$/.test(destination)) {
            result = currentRegisters[Number(destination[1])];
        }
    }

    return {
        opcode,
        operandA,
        operandB,
        result,
        zeroFlagBefore: previousFlag
    };
}


/* =========================================================
   10. RUN / PAUSE
   ========================================================= */

function runProgram() {
    if (!state.programLoaded || !state.cpu) {
        notify("Load a program before running it.", "error");
        return;
    }

    if (!state.cpu.isRunning()) {
        notify("The CPU is not in a runnable state. Reset the program first.", "error");
        return;
    }

    if (state.running) return;

    state.running = true;

    enableButton("runBtn", false);
    enableButton("stepBtn", false);
    enableButton("pauseBtn", true);

    updateExecutionState("RUNNING", "The CPU is executing instructions.");

    scheduleNextStep();
}

function scheduleNextStep() {
    if (!state.running) return;

    state.runTimer = window.setTimeout(() => {
        if (!state.running) return;

        const continues = executeStep();

        if (continues && state.running && state.cpu?.isRunning()) {
            scheduleNextStep();
        } else {
            stopRunLoop();
        }
    }, state.runDelay);
}

function pauseProgram() {
    if (!state.running) return;

    stopRunLoop();

    if (state.cpu?.isRunning()) {
        updateExecutionState("PAUSED", "Execution paused. You can resume or step.");
    }

    enableButton("runBtn", state.cpu?.isRunning() ?? false);
    enableButton("stepBtn", state.cpu?.isRunning() ?? false);

    notify("Execution paused.", "info");
}

function stopRunLoop() {
    state.running = false;

    if (state.runTimer !== null) {
        window.clearTimeout(state.runTimer);
        state.runTimer = null;
    }

    enableButton("pauseBtn", false);
}


/* =========================================================
   11. RESET PROGRAM
   ========================================================= */

function resetProgram() {
    if (!state.cpu || !state.programLoaded) return;

    stopRunLoop();

    try {
        state.cpu.reset();

        if (state.cpu.hasError()) {
            throw new Error(state.cpu.getLastError());
        }

        resetStatistics();

        state.executedInstructions = 0;
        state.lastInstruction = "";
        state.lastOperation = null;

        updateDashboard();
        updateRegisters();
        updateMemory();
        updateALU();
        updateArchitecture(null);

        updateExecutionState(
            "READY",
            "Program reset. Ready to execute from the beginning."
        );

        const last = $("lastInstruction");

        if (last) {
            last.textContent = "Waiting for execution...";
        }

        enableButton("stepBtn", true);
        enableButton("runBtn", true);
        enableButton("pauseBtn", false);
        enableButton("resetBtn", true);

        setEditorStatus("Program reset successfully.");

        notify("CPU reset successfully.", "success");

    } catch (error) {
        console.error("Reset error:", error);
        notify(error.message, "error");
    }
}


/* =========================================================
   12. CPU STOP HANDLER
   ========================================================= */

function handleCpuStop() {
    stopRunLoop();

    const halted = state.cpu?.isHalted();
    const completed = state.cpu?.isCompleted();

    enableButton("stepBtn", false);
    enableButton("runBtn", false);
    enableButton("pauseBtn", false);
    enableButton("resetBtn", true);

    if (halted) {
        updateExecutionState("HALTED", "Processor halted by HALT instruction.");
    } else if (completed) {
        updateExecutionState("COMPLETED", "Program execution completed.");
    }
}


/* =========================================================
   13. DASHBOARD
   ========================================================= */

function updateDashboard() {
    if (!state.cpu) return;

    const pc = state.cpu.getPC();
    const programSize = state.cpu.getProgramSize();
    const zeroFlag = state.cpu.getZeroFlag();

    setText("pcMetric", String(pc).padStart(2, "0"));
    setText("instructionMetric", String(programSize).padStart(2, "0"));

    setText("zeroFlagMetric", zeroFlag ? "1" : "0");
    setText(
        "zeroFlagDescription",
        zeroFlag ? "Zero condition active" : "Condition flag inactive"
    );

    setText("monitorPC", pc);
    setText("monitorIR", state.cpu.getIR() || "---");
    setText("monitorProgramSize", programSize);
    setText("monitorZeroFlag", zeroFlag ? "1" : "0");

    const percentage = programSize > 0
        ? Math.min(100, Math.round((pc / programSize) * 100))
        : 0;

    setText("progressPercentage", `${percentage}%`);

    const progress = $("executionProgressBar");

    if (progress) {
        progress.style.width = `${percentage}%`;
    }

    setText(
        "lastInstruction",
        state.lastInstruction || "Waiting for execution..."
    );
}


/* =========================================================
   14. EXECUTION STATE
   ========================================================= */

function updateExecutionState(status, description) {
    const stateElement = $("executionState");

    if (stateElement) {
        stateElement.textContent = status;
        stateElement.dataset.state = status.toLowerCase();
    }

    setText("executionDescription", description);

    const statusElement = $("datapathStatus");

    if (statusElement) {
        statusElement.textContent = description;
    }
}


/* =========================================================
   15. REGISTERS
   ========================================================= */

function updateRegisters(changedRegister = -1) {
    if (!state.cpu) return;

    for (let index = 0; index < 4; index++) {
        const value = state.cpu.getRegisterValue(index);

        setText(`registerValue${index}`, value);

        const bar = $(`registerBar${index}`);

        if (bar) {
            bar.style.width = `${(value / 255) * 100}%`;
        }

        const row = document.querySelector(
            `.register-row[data-register="${index}"]`
        );

        if (row) {
            row.classList.toggle("changed", index === changedRegister);
        }
    }
}


/* =========================================================
   16. ALU MONITOR
   ========================================================= */

function updateALU() {
    if (!state.cpu) return;

    const operation = state.lastOperation;

    if (!operation || !ALU_OPCODES.includes(operation.opcode)) {
        setText("aluOperation", "---");
        setText("operandA", "0");
        setText("operandB", "0");
        setText("aluResult", "0");
    } else {
        setText("aluOperation", operation.opcode);
        setText("operandA", operation.operandA);
        setText("operandB", operation.operandB);
        setText("aluResult", operation.result);
    }

    setText(
        "aluZeroFlag",
        state.cpu.getZeroFlag() ? "1" : "0"
    );
}


/* =========================================================
   17. MEMORY EXPLORER
   ========================================================= */

function createMemoryGrid() {
    const grid = $("memoryGrid");

    if (!grid) return;

    const fragment = document.createDocumentFragment();

    for (let address = 0; address < 256; address++) {
        const cell = document.createElement("button");

        cell.type = "button";
        cell.className = "memory-cell";
        cell.dataset.address = String(address);

        const addressLabel = document.createElement("span");
        addressLabel.className = "memory-address";
        addressLabel.textContent = address.toString().padStart(3, "0");

        const valueLabel = document.createElement("strong");
        valueLabel.className = "memory-value";
        valueLabel.textContent = "0";

        cell.append(addressLabel, valueLabel);

        cell.addEventListener("click", () => {
            inspectMemoryAddress(address);
        });

        fragment.appendChild(cell);
    }

    grid.replaceChildren(fragment);
}

function updateMemory() {
    if (!state.cpu) return;

    const grid = $("memoryGrid");

    if (!grid) return;

    for (let address = 0; address < 256; address++) {
        const cell = grid.querySelector(
            `.memory-cell[data-address="${address}"]`
        );

        if (!cell) continue;

        const value = state.cpu.getMemoryValue(address);

        const valueElement = cell.querySelector(".memory-value");

        if (valueElement) {
            valueElement.textContent = String(value);
        }

        cell.classList.toggle("memory-active", value !== 0);
        cell.classList.toggle("memory-empty", value === 0);
        cell.classList.toggle(
            "selected",
            state.selectedMemoryAddress === address
        );
    }
}

function inspectMemoryAddress(address) {
    if (!state.cpu || address < 0 || address > 255) return;

    state.selectedMemoryAddress = address;

    const value = state.cpu.getMemoryValue(address);

    setText(
        "memorySearchResult",
        `Address ${address} contains value ${value}.`
    );

    if ($("memoryAddressInput")) {
        $("memoryAddressInput").value = address;
    }

    updateMemory();
}

function searchMemory() {
    const input = $("memoryAddressInput");

    if (!input) return;

    const address = Number(input.value);

    if (!Number.isInteger(address) || address < 0 || address > 255) {
        notify("Enter a valid memory address between 0 and 255.", "error");
        return;
    }

    inspectMemoryAddress(address);
}


/* =========================================================
   18. ARCHITECTURE VISUALIZATION
   ========================================================= */

function updateArchitecture(opcode) {
    const components = {
        control: document.querySelector(".control-component"),
        registers: document.querySelector(".registers-component"),
        alu: document.querySelector(".alu-component"),
        memory: document.querySelector(".memory-component")
    };

    Object.values(components).forEach(component => {
        if (component) component.classList.remove("active");
    });

    if (!opcode) return;

    if (components.control) {
        components.control.classList.add("active");
    }

    if (
        ["LOADI", "ADD", "SUB", "AND", "OR", "XOR", "NOT"].includes(opcode)
    ) {
        components.registers?.classList.add("active");
    }

    if (ALU_OPCODES.includes(opcode)) {
        components.alu?.classList.add("active");
    }

    if (MEMORY_OPCODES.includes(opcode)) {
        components.memory?.classList.add("active");
    }

    if (opcode === "JMP" || opcode === "JZ" || opcode === "HALT") {
        components.control?.classList.add("active");
    }

    setText("datapathStatus", `Executing ${opcode}`);
}


/* =========================================================
   19. EXECUTION ANALYTICS
   ========================================================= */

function updateInstructionStatistics(opcode) {
    state.instructionCounts[opcode] =
        (state.instructionCounts[opcode] || 0) + 1;

    if (ALU_OPCODES.includes(opcode)) {
        state.operationCounts.alu++;
    }

    if (MEMORY_OPCODES.includes(opcode)) {
        state.operationCounts.memory++;
    }

    if (CONTROL_OPCODES.includes(opcode)) {
        state.operationCounts.control++;
    }
}

function updateAnalytics() {
    setText("ast", state.executedInstructions);
    setText("aal", state.operationCounts.alu);
    setText("amem", state.operationCounts.memory);
    setText("actrl", state.operationCounts.control);

    const bars = $("bars");

    if (!bars) return;

    bars.replaceChildren();

    const entries = Object.entries(state.instructionCounts);

    if (entries.length === 0) {
        bars.textContent = "Run a program to collect instruction statistics.";
        return;
    }

    const maximum = Math.max(...entries.map(([, count]) => count), 1);

    entries.forEach(([opcode, count]) => {
        const row = document.createElement("div");
        row.className = "analytics-row";

        const label = document.createElement("span");
        label.textContent = opcode;

        const track = document.createElement("div");
        track.className = "analytics-track";

        const fill = document.createElement("div");
        fill.className = "analytics-fill";
        fill.style.width = `${(count / maximum) * 100}%`;

        const value = document.createElement("strong");
        value.textContent = String(count);

        track.appendChild(fill);
        row.append(label, track, value);
        bars.appendChild(row);
    });
}


/* =========================================================
   20. NAVIGATION
   ========================================================= */

function initializeNavigation() {
    const links = document.querySelectorAll(".nav-link");

    links.forEach(link => {
        link.addEventListener("click", () => {
            links.forEach(item => item.classList.remove("active"));
            link.classList.add("active");
        });
    });

    const sections = document.querySelectorAll(
    "#dashboard, #instruction-reference, #about"
);

    if (!("IntersectionObserver" in window)) return;

    const observer = new IntersectionObserver(entries => {
        const visible = entries
            .filter(entry => entry.isIntersecting)
            .sort((a, b) => b.intersectionRatio - a.intersectionRatio)[0];

        if (!visible) return;

        links.forEach(link => {
            link.classList.toggle(
                "active",
                link.getAttribute("href") === `#${visible.target.id}`
            );
        });
    }, {
        rootMargin: "-15% 0px -65% 0px",
        threshold: [0, 0.2, 0.5]
    });

    sections.forEach(section => observer.observe(section));
}


/* =========================================================
   21. INSTRUCTION REFERENCE
   ========================================================= */


function initializeInstructionReference() {
    const cards = document.querySelectorAll(".instruction-card");

    const modal = $("instructionModal");
    const overlay = $("instructionModalOverlay");
    const closeButton = $("closeInstructionModal");

    const instructionData = {
        LOADI: {
            description: "Load an immediate value directly into a register.",
            example: "LOADI R0, 10",
            behavior: "The value 10 is stored directly in register R0."
        },
        LOAD: {
            description: "Read a value from a memory address into a register.",
            example: "LOAD R1, 10",
            behavior: "The value stored at memory address 10 is copied into R1."
        },
        STORE: {
            description: "Write a register value into a memory address.",
            example: "STORE R0, 10",
            behavior: "The current value of R0 is written to memory address 10."
        },
        ADD: {
            description: "Add two source registers and store the result in a destination register.",
            example: "LOADI R0, 10\nLOADI R1, 20\nADD R2, R0, R1",
            behavior: "R0 and R1 are added, and the result is stored in R2."
        },
        SUB: {
            description: "Subtract the second source register from the first.",
            example: "LOADI R0, 30\nLOADI R1, 12\nSUB R2, R0, R1",
            behavior: "R1 is subtracted from R0, and the result is stored in R2."
        },
        AND: {
            description: "Perform a bitwise AND operation on two source registers.",
            example: "LOADI R0, 12\nLOADI R1, 10\nAND R2, R0, R1",
            behavior: "The bitwise AND result is stored in R2."
        },
        OR: {
            description: "Perform a bitwise OR operation on two source registers.",
            example: "LOADI R0, 12\nLOADI R1, 10\nOR R2, R0, R1",
            behavior: "The bitwise OR result is stored in R2."
        },
        XOR: {
            description: "Perform a bitwise XOR operation on two source registers.",
            example: "LOADI R0, 12\nLOADI R1, 10\nXOR R2, R0, R1",
            behavior: "The bitwise XOR result is stored in R2."
        },
        NOT: {
            description: "Invert the bits of a source register.",
            example: "LOADI R0, 15\nNOT R1, R0",
            behavior: "The inverted value of R0 is stored in R1."
        },
        JMP: {
    description: "Jump unconditionally to a specified instruction address.",
    example: "LOADI R0, 1\nJMP 3\nLOADI R0, 99\nLOADI R0, 42",
    behavior: "Execution jumps directly to instruction index 3. The instruction at index 2 is skipped. Addresses are zero-based."
},
        JZ: {
    description: "Jump to a specified instruction address only when the Zero Flag is set.",
    example: "LOADI R0, 5\nLOADI R1, 5\nSUB R2, R0, R1\nJZ 5\nLOADI R3, 99\nLOADI R3, 42",
    behavior: "The subtraction produces zero and sets the Zero Flag. JZ then jumps to instruction index 5, skipping the instruction at index 4."
},
        HALT: {
            description: "Stop CPU program execution.",
            example: "HALT",
            behavior: "The processor stops executing the current program."
        }
    };

    function closeModal() {
        modal.classList.remove("active");
        modal.setAttribute("aria-hidden", "true");
        document.body.style.overflow = "";
    }

    function openModal(opcode, syntax) {
        const data = instructionData[opcode];

        if (!data || !modal) return;

        $("modalInstructionName").textContent = opcode;
        $("modalInstructionSyntax").textContent = syntax;
        $("modalInstructionDescription").textContent = data.description;
        $("modalInstructionExample").textContent = data.example;
        $("modalInstructionBehavior").textContent = data.behavior;

        modal.classList.add("active");
        modal.setAttribute("aria-hidden", "false");
        document.body.style.overflow = "hidden";

        closeButton?.focus();
    }

    cards.forEach(card => {
        card.style.cursor = "pointer";

        card.addEventListener("click", () => {
            const opcode = card.querySelector("strong")?.textContent.trim();
            const syntax = card.querySelector("code")?.textContent.trim();

            if (!opcode || !syntax) return;

            openModal(opcode, syntax);
        });
    });

    closeButton?.addEventListener("click", closeModal);
    overlay?.addEventListener("click", closeModal);

    document.addEventListener("keydown", event => {
        if (event.key === "Escape" && modal?.classList.contains("active")) {
            closeModal();
        }
    });
}
/* =========================================================
   22. EVENT LISTENERS
   ========================================================= */

function initializeEventListeners() {
    $("loadProgramBtn")?.addEventListener("click", loadProgram);

$("programPresets")?.addEventListener("change", event => {
    const selectedPreset = event.target.value;

    if (!selectedPreset) return;

    const program = PROGRAM_PRESETS[selectedPreset];

    if (!program) return;

    // Stop any previous continuous execution.
    stopRunLoop();

    // Put the selected program inside the editor.
    $("codeEditor").value = program;

    // Require the user to load the newly selected program.
    state.programLoaded = false;

    updateEditorInformation();

    setEditorStatus("Preset selected. Load the program to execute.");

    updateExecutionState(
        "IDLE",
        "Ready-made program selected. Load it to begin execution."
    );

    enableButton("stepBtn", false);
    enableButton("runBtn", false);
    enableButton("pauseBtn", false);
    enableButton("resetBtn", false);

    notify("Ready-made program loaded into the editor.", "success");
});

    $("stepBtn")?.addEventListener("click", executeStep);
    $("runBtn")?.addEventListener("click", runProgram);
    $("pauseBtn")?.addEventListener("click", pauseProgram);
    $("resetBtn")?.addEventListener("click", resetProgram);

    $("searchMemoryBtn")?.addEventListener("click", searchMemory);

    $("memoryAddressInput")?.addEventListener("keydown", event => {
        if (event.key === "Enter") {
            searchMemory();
        }
    });

    $("codeEditor")?.addEventListener("input", () => {
        updateEditorInformation();

        if (state.programLoaded) {
            setEditorStatus("Program changed. Load it again before execution.");
        } else {
            setEditorStatus("Ready to write your program.");
        }
    });

    $("codeEditor")?.addEventListener("keydown", event => {
        if (event.key === "Tab") {
            event.preventDefault();

            const editor = event.currentTarget;
            const start = editor.selectionStart;
            const end = editor.selectionEnd;

            editor.setRangeText("    ", start, end, "end");
            updateEditorInformation();
        }
    });

    window.addEventListener("beforeunload", stopRunLoop);
}


/* =========================================================
   23. TEXT HELPER
   ========================================================= */

function setText(id, value) {
    const element = $(id);

    if (element) {
        element.textContent = String(value);
    }
}


/* =========================================================
   24. INITIALIZATION
   ========================================================= */

function initializeInterface() {
    updateEditorInformation();

    createMemoryGrid();

    initializeNavigation();
    initializeInstructionReference();
    initializeEventListeners();

    enableButton("loadProgramBtn", false);
    enableButton("stepBtn", false);
    enableButton("runBtn", false);
    enableButton("pauseBtn", false);
    enableButton("resetBtn", false);

    updateAnalytics();
    updateExecutionState("IDLE", "Waiting for CPU Engine...");
}

initializeInterface();
initializeEngine();