#include "main.h"

#include "cpu8080.h"
#include "disasm8080.h"
#include "interrupt.h"
#include "io.h"

#include "common/log.h"
#include "common/stopwatch.h"

#include <chrono>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <vector>

// int main(int argc, char** argv) {
//     std::cout << "Number of arguments: " << argc << std::endl;
//     std::cout << "Name of executable: " << argv[0] << std::endl;
//
//     // Specify the file path (passed in as command line argument)
//     std::filesystem::path filePath = argv[1];
//
//     i8080::run(filePath);
// }

namespace i8080 {
// forward declaration
void _reset();

namespace {
// Desktop execution and debugger state, owned by this frontend module.
struct DesktopEmulatorState {
    State8080 cpu{};
    std::streamsize romSize = 0;
    bool paused = true;
    bool speedLimited = true;
    bool captureDisassembly = false;
    bool stepNextInstruction = false;
    uint64_t resetGeneration = 0;
    Common::Ringbuffer<std::string> disassembly;
    RecentStates recentStates{};
};

DesktopEmulatorState machine;
} // namespace

bool init(const std::filesystem::path& filePath) {
    LOG_INFO(Common::Logger::Class::Interpreter, "Init interpreter");

    // Load the ROM
    std::ifstream file(filePath, std::ios::binary | std::ios::ate);
    if (!file) {
        LOG_ERROR(Common::Logger::Class::Interpreter, "Failed to open file: ", filePath.string());
        return false;
    }

    // Get the size of the file
    // std::streamsize fileSize = file.tellg();
    machine.romSize = file.tellg();
    file.seekg(0, std::ios::beg);

    // Create a buffer of the appropriate size
    // 8080 can address 16 bit addresses
    auto memoryTotalSize = 0x10000;
    machine.cpu.memory.resize(memoryTotalSize);

    // Read the file into the buffer
    if (file.read(reinterpret_cast<char*>(machine.cpu.memory.data()), machine.romSize)) {
        std::cout << "File read successfully." << std::endl;
        // Process the buffer here
    } else {
        std::cerr << "Failed to read file." << std::endl;
    }

    // initialize state
    _reset();

    // initialize debugging info
    machine.recentStates.rec.a = machine.cpu.a;
    machine.recentStates.rec.b = machine.cpu.b;
    machine.recentStates.rec.c = machine.cpu.c;
    machine.recentStates.rec.d = machine.cpu.d;
    machine.recentStates.rec.e = machine.cpu.e;
    machine.recentStates.rec.h = machine.cpu.h;
    machine.recentStates.rec.l = machine.cpu.l;
    machine.recentStates.rec.sp = machine.cpu.sp;
    machine.recentStates.rec.pc = machine.cpu.pc;
    machine.recentStates.rec.cc = machine.cpu.cc;
    machine.recentStates.rec.int_enable = machine.cpu.int_enable;

    machine.recentStates.prev = machine.recentStates.rec;

    // update disassembly
    machine.disassembly = Common::Ringbuffer<std::string>(1000);

    return true;
}

uint32_t tick() {
    // static Common::Stopwatch sStopwatch;

    // sStopwatch.start();

    if (machine.paused) {
        if (!machine.stepNextInstruction) {
            return 0;
        }

        machine.stepNextInstruction = false;
    }

    if (machine.cpu.pc >= machine.romSize) {
        LOG_ERROR(Common::Logger::Class::Interpreter, "Error: Access violation");
        machine.paused = true;
        return 0;
    }

    // sStopwatch.start();
    if (machine.captureDisassembly || machine.paused)
        machine.disassembly.push_back(dissamble8080Op(machine.cpu.memory, machine.cpu.pc));
    // float time = sStopwatch.stop();
    // LOG_DEBUG(Common::Logger::Class::Interpreter, "disassembly took {}s", time);

    // sStopwatch.start();
    uint32_t numCycles = 0;
    numCycles = emulate8080Op(&machine.cpu);
    // float time = sStopwatch.stop();
    // LOG_DEBUG(Common::Logger::Class::Interpreter, "emulateOp took {}s", time);

    //// For debugging
    // std::stringstream ss;
    // ss << "\t";
    // ss << std::format("{}", machine.cpu.cc.z ? 'z' : '.');
    // ss << std::format("{}", machine.cpu.cc.s ? 's' : '.');
    // ss << std::format("{}", machine.cpu.cc.p ? 'p' : '.');
    // ss << std::format("{}", machine.cpu.cc.cy ? 'c' : '.');
    // ss << std::format("{}", machine.cpu.cc.ac ? 'a' : '.');
    // ss << std::format(" A ${:02x} B ${:02x} C ${:02x} D ${:02x} E ${:02x} H ${:02x} L ${:02x}"
    //                   " SP ${:04x} PC ${:04x} \n",
    //                   machine.cpu.a, machine.cpu.b, machine.cpu.c, machine.cpu.d, machine.cpu.e,
    //                   machine.cpu.h, machine.cpu.l, machine.cpu.sp, machine.cpu.pc);

    // std::cout << ss.str() << std::endl;

    // update debugInfo
    machine.recentStates.prev = machine.recentStates.rec;

    machine.recentStates.rec.a = machine.cpu.a;
    machine.recentStates.rec.b = machine.cpu.b;
    machine.recentStates.rec.c = machine.cpu.c;
    machine.recentStates.rec.d = machine.cpu.d;
    machine.recentStates.rec.e = machine.cpu.e;
    machine.recentStates.rec.h = machine.cpu.h;
    machine.recentStates.rec.l = machine.cpu.l;
    machine.recentStates.rec.sp = machine.cpu.sp;
    machine.recentStates.rec.pc = machine.cpu.pc;
    machine.recentStates.rec.cc = machine.cpu.cc;
    machine.recentStates.rec.int_enable = machine.cpu.int_enable;

    // float time = sStopwatch.stop();
    // LOG_DEBUG(Common::Logger::Class::Interpreter, "tick took {}s", time);

    return numCycles;
}

bool isPaused() {
    return machine.paused;
}

uint32_t injectVBlankInterrupt(uint32_t interruptNum) {
    if (machine.cpu.int_enable) {
        generateInterrupt(&machine.cpu, interruptNum);
        return 11;
    }
    return 0;
}

RecentStates getRecentStates() {
    return machine.recentStates;
}

std::span<const uint8_t> getMemory() {
    return machine.cpu.memory;
}
bool isSpeedLimited() {
    return machine.speedLimited;
}
void setSpeedLimited(bool limited) {
    machine.speedLimited = limited;
}
bool isDisassemblyCaptureEnabled() {
    return machine.captureDisassembly;
}
void setDisassemblyCaptureEnabled(bool enabled) {
    machine.captureDisassembly = enabled;
}
uint64_t getResetGeneration() {
    return machine.resetGeneration;
}
std::span<uint8_t> getFramebuffer() {
    return _getFrameBuffer(&machine.cpu);
}

void reset() {

    if (!machine.paused) {
        return;
    }
    _reset();
}

void _reset() {
    ++machine.resetGeneration;
    machine.stepNextInstruction = false;
    machine.recentStates = {};
    machine.disassembly = Common::Ringbuffer<std::string>(1000);
    for (uint8_t port = 0; port < 4; ++port)
        clearInputPort(port, 0xff);
    writeInputPort(0, 0x0e);
    writeInputPort(1, 0x08);
    writeOutputPort(2, 0);
    writeOutputPort(4, 0);
    writeOutputPort(4, 0);

    // clear gpu state
    machine.cpu.a = 0;
    machine.cpu.b = 0;
    machine.cpu.c = 0;
    machine.cpu.d = 0;
    machine.cpu.e = 0;
    machine.cpu.h = 0;
    machine.cpu.l = 0;
    machine.cpu.sp = 0;
    machine.cpu.pc = 0;
    machine.cpu.cc = {0, 0, 0, 0, 0, 0};
    machine.cpu.int_enable = 0;

    // clear memory
    std::fill(machine.cpu.memory.begin() + machine.romSize, machine.cpu.memory.end(), 0);
}

bool shouldStep() {
    return machine.stepNextInstruction;
}

void stepNextInstruction() {
    machine.stepNextInstruction = true;
}

void togglePauseResume() {
    machine.paused = !machine.paused;
}

Common::Ringbuffer<std::string>& getDisassembly() {
    return machine.disassembly;
}

} // namespace i8080
