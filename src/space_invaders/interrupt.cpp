#include "interrupt.h"

namespace i8080 {

static void push(State8080* state, uint8_t pc_hi, uint8_t pc_lo) {
    state->memory[state->sp - 2] = pc_lo;
    state->memory[state->sp - 1] = pc_hi;
    state->sp -= 2;
}

void generateInterrupt(State8080* state, uint32_t interrupt_num) {
    // perform "PUSH PC"
    push(state, (state->pc & 0xff00) >> 8, (state->pc & 0xff));

    // Set the pc to low memory vector.
    // This is identical to an "RST interrupt_num" instruction.
    state->pc = 8 * interrupt_num;

    // the game seems to expect that interrupts are disabled when processing an interrupt
    // since they always use EI at the end of handling an interrupt
    state->int_enable = 0;
}
} // namespace i8080
