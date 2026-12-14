#pragma once

#include <cstdint>

namespace i8080 {
// necessary, otherwise input won't be recognized ...
void clearInputPort(uint8_t inputNum, uint8_t value);
void writeInputPort(uint8_t inputNum, uint8_t value);

// called by the cpu
uint8_t readInputPort(uint8_t inputNum);
void writeOutputPort(uint8_t outputNum, uint8_t accumulator);
} // namespace i8080