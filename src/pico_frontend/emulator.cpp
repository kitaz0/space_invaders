#include "emulator.h"
#include "space_invaders/interrupt.h"
#include "space_invaders/io.h"
#include <algorithm>
#include <cstdio>

namespace {
// MCU execution state stays independent of the desktop debugger and its settings.
struct EmbeddedEmulatorState {
    i8080::State8080 cpu{};
    bool faulted = false;
    uint64_t halfFrames = 0;
    uint64_t executedCycles = 0;
};

EmbeddedEmulatorState machine;
} // namespace

namespace i8080 {
void togglePauseResume() {
    // CPU calls this for an unsupported instruction or a ROM write.
    machine.faulted = true;
    std::printf("CPU stopped: PC=%04x SP=%04x\n", unsigned(machine.cpu.pc),
                unsigned(machine.cpu.sp));
}
} // namespace i8080

namespace PicoFrontend {
void initialize(std::span<const uint8_t> rom) {
    machine.cpu = {};
    machine.cpu.memory.resize(65536,
                              0); // One allocation at startup; no per-instruction allocation.
    machine.faulted = rom.empty() || rom.size() != 8192;
    if (!machine.faulted)
        std::copy(rom.begin(), rom.end(), machine.cpu.memory.begin());
    machine.halfFrames = machine.executedCycles = 0;
    for (uint8_t port = 0; port < 4; ++port)
        i8080::clearInputPort(port, 0xff);
    i8080::writeOutputPort(2, 0);
    i8080::writeOutputPort(4, 0);
    i8080::writeOutputPort(4, 0);
    i8080::writeInputPort(0, 0x0e);
    i8080::writeInputPort(1, 0x08);
}

bool runHalfFrame(uint32_t interruptVector) {
    // Initial approximation: 2 MHz, 120 alternating interrupt opportunities/sec.
    // Retain instruction overshoot rather than accumulating rounding drift.
    const uint64_t target = (++machine.halfFrames * 2000000ull) / 120;
    while (!machine.faulted && machine.executedCycles < target) {
        const uint32_t cycles = i8080::emulate8080Op(&machine.cpu);
        machine.executedCycles +=
            std::max<uint32_t>(cycles, 4); // Existing table contains zero-cycle NOPs.
    }
    if (!machine.faulted && machine.cpu.int_enable) {
        i8080::generateInterrupt(&machine.cpu, interruptVector);
        machine.executedCycles += 11;
    }
    return !machine.faulted;
}
bool faulted() {
    return machine.faulted;
}
std::span<const uint8_t> framebuffer() {
    return i8080::_getFrameBuffer(&machine.cpu);
}
const i8080::State8080& state() {
    return machine.cpu;
}
} // namespace PicoFrontend
