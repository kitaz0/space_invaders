#pragma once
#include "space_invaders/cpu8080.h"
#include <span>
namespace PicoFrontend {
void initialize(std::span<const uint8_t> rom);
bool runHalfFrame(uint32_t interruptVector);
bool faulted();
std::span<const uint8_t> framebuffer();
const i8080::State8080& state();
} // namespace PicoFrontend
