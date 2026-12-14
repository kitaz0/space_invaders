#pragma once

#include "common/ringbuffer.h"

#include "cpu8080.h"

#include <filesystem>
#include <string>
#include <thread>

namespace i8080 {
// operations
bool init(const std::filesystem::path& filePath);

/*
 * @returns the number of cycles required for executing the next instruction
 */
uint32_t tick();
bool isPaused();
uint32_t injectVBlankInterrupt(uint32_t interruptNum);
void reset();

bool shouldStep();
void stepNextInstruction();
void togglePauseResume();

struct StateView {
    uint8_t a;
    uint8_t b;
    uint8_t c;
    uint8_t d;
    uint8_t e;
    uint8_t h;
    uint8_t l;
    uint16_t sp;
    uint16_t pc;
    ConditionCodes cc;
    uint8_t int_enable;
};

// get data
struct RecentStates {
    StateView prev;
    StateView rec;
};
RecentStates getRecentStates();
std::span<const uint8_t> getMemory();
bool isSpeedLimited();
void setSpeedLimited(bool limited);
bool isDisassemblyCaptureEnabled();
void setDisassemblyCaptureEnabled(bool enabled);
uint64_t getResetGeneration();
std::span<uint8_t> getFramebuffer();

Common::Ringbuffer<std::string>& getDisassembly();

} // namespace i8080