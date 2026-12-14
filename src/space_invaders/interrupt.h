#pragma once

#include "cpu8080.h"

namespace i8080 {

void generateInterrupt(State8080* state, uint32_t interrupt_num);
} // namespace i8080
