#pragma once

#include <cstdint>
#include <vector>
#include <span>

namespace i8080 {

// bitfield: the number after colon ':' indicates how much bits each variable takes!
union ConditionCodes {
    struct {
        uint8_t z : 1;   // Zero result.
        uint8_t s : 1;   // Sign bit of the result.
        uint8_t p : 1;   // Even parity.
        uint8_t cy : 1;  // Carry or borrow.
        uint8_t ac : 1;  // Auxiliary carry for BCD arithmetic.
        uint8_t pad : 3; // Padding to one byte.
    };

    uint8_t flags;
};

/*
 * Beware:
 * Instructions may use pairs of registers. As convention, only following combinations occur
 *	BC
 *	DE
 *	HL
 *	PSW (A register + condition flags)
 */
struct State8080 {
    uint8_t a; // acts as accumulator
    uint8_t b;
    uint8_t c;
    uint8_t d;
    uint8_t e;
    uint8_t h;
    uint8_t l;
    uint16_t sp; // stack pointer
    uint16_t pc; // program counter
    std::vector<uint8_t> memory;
    ConditionCodes cc;
    uint8_t int_enable; // interrupt enabled
};

/*
 * @returns the number of cycles required to execute the next instruction
 */
uint32_t emulate8080Op(State8080* state);

std::span<uint8_t> _getFrameBuffer(State8080* state);

} // namespace i8080