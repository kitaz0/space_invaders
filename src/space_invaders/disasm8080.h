#pragma once

#include <cstdint>
#include <span>
#include <string>

namespace i8080 {

std::string dissamble8080Op(std::span<uint8_t> codebuffer, uint16_t pc);
} // namespace i8080
