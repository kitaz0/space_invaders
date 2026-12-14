#include "cpu8080.h"

#include "diagnostics.h"
#include "io.h"
#include "control.h"
#include <algorithm>
#include <cstddef>

namespace i8080 {

constexpr size_t numOpCodes = 256;

// Array to hold cycle counts for each opcode
uint32_t gOpcodeCycles[numOpCodes] = {
    0, 4, 7, 4, 0, 4, 4, 4, 0, 10, 10, 4,  0, 4, 4, 4, // 0x00 to 0x0F
    4, 4, 7, 7, 4, 4, 4, 4, 7, 10, 10, 10, 7, 7, 7, 7, // 0x10 to 0x1F
    4, 4, 7, 7, 4, 4, 4, 4, 4, 10, 10, 10, 4, 4, 4, 4, // 0x20 to 0x2F
    4, 7, 7, 7, 7, 7, 7, 7, 7, 10, 10, 10, 7, 7, 7, 7, // 0x30 to 0x3F
    4, 4, 7, 7, 4, 4, 4, 4, 4, 10, 10, 10, 4, 4, 4, 4, // 0x40 to 0x4F
    4, 7, 7, 7, 7, 7, 7, 7, 7, 10, 10, 10, 7, 7, 7, 7, // 0x50 to 0x5F
    4, 4, 7, 7, 4, 4, 4, 4, 4, 10, 10, 10, 4, 4, 4, 4, // 0x60 to 0x6F
    4, 7, 7, 7, 7, 7, 7, 7, 7, 10, 10, 10, 7, 7, 7, 7, // 0x70 to 0x7F
    4, 4, 7, 7, 4, 4, 4, 4, 4, 10, 10, 10, 4, 4, 4, 4, // 0x80 to 0x8F
    4, 7, 7, 7, 7, 7, 7, 7, 7, 10, 10, 10, 7, 7, 7, 7, // 0x90 to 0x9F
    4, 4, 7, 7, 4, 4, 4, 4, 4, 10, 10, 10, 4, 4, 4, 4, // 0xA0 to 0xAF
    4, 7, 7, 7, 7, 7, 7, 7, 7, 10, 10, 10, 7, 7, 7, 7, // 0xB0 to 0xBF
    4, 4, 7, 7, 4, 4, 4, 4, 4, 10, 10, 10, 4, 4, 4, 4, // 0xC0 to 0xCF
    4, 7, 7, 7, 7, 7, 7, 7, 7, 10, 10, 10, 7, 7, 7, 7, // 0xD0 to 0xDF
    4, 4, 7, 7, 4, 4, 4, 4, 4, 10, 10, 10, 4, 4, 4, 4, // 0xE0 to 0xEF
    4, 7, 7, 7, 7, 7, 7, 7, 7, 10, 10, 10, 7, 7, 7, 7  // 0xF0 to 0xFF
};

std::span<uint8_t> _getFrameBuffer(State8080* state) {
    // framebuffer: 0x2400 - 0x3FFF
    auto frameBufferBegin = state->memory.begin() + 0x2400;
    auto frameBufferEnd = state->memory.begin() + 0x4000;
    return std::span(frameBufferBegin, frameBufferEnd);
}

// condition code helpers

/*
 * byte		the byte we want to test parity on
 *
 * returns	1 if byte has even parity
 *			0 else
 */
static inline uint8_t parity(uint8_t byte) {
    // Implementation idea from
    // https://stackoverflow.com/questions/21617970/how-can-i-check-if-a-value-has-even-parity-of-bits-or-odd
    // answer from TypeIA

    // Notation: Label the bits from a to h, where a is the MSB and h the LSB (we work with 8 bits)

    // Input: ( a b c d e f g h ) xor ( 0 0 0 0 a b c d )
    // Output: ( a b c d ae bf cg dh )
    byte ^= byte >> 4;

    // Input: ( a b c d ae bf cg dh ) xor ( 0 0 a b c d ae bf )
    // Output: ( a b ac bd ace bdf aceg bdfh )
    byte ^= byte >> 2;

    // Input: ( a b ac bd ace bdf aceg bdfh ) xor ( 0 a b ac bd ace bdf aceg )
    // Output: ( a ab abc abcd abcde abcdef abcdefg abcdefgh )
    byte ^= byte >> 1;

    // Note: With this scheme, we have acccumlated all 8 bits xor'ed in the least significant bit
    // Since we want to return 1 when it is even, we have to negate first before we mask with 0x1
    return (~byte) & 0x1;
}

/*
 * *state	ptr to the current state of the emulated cpu
 * answer	the result of the emulated instruction
 *
 * Updates Z, S, P, AC
 */
static inline void updateCC_Z_S_P_AC(State8080* state, uint16_t answer) {
    state->cc.z = ((answer & 0xffff) == 0);
    state->cc.s = ((answer & 0x80) != 0);
    state->cc.p = parity(answer & 0xff);

    // TODO: support ac flag
}

/*
 * Note: Only use for 8 bit arithmetic! Use updateCC_CYX for 16 bit arithmetic!
 *
 * *state	ptr to the current state of the emulated cpu
 * answer	the result of the emulated instruction
 *
 * Updates CY
 */
static inline void updateCC_CY(State8080* state, uint16_t answer) {
    state->cc.cy = (answer > 0xff);
}

static inline void updateCC_CCYX(State8080* state, uint32_t answer) {
    state->cc.cy = (answer > 0xffff);
}

/*
 * *state	ptr to the current state of the emulated cpu
 * answer	the result of the emulated instruction
 *
 * Updates all flags
 */
static inline void updateCC(State8080* state, uint16_t answer) {
    updateCC_Z_S_P_AC(state, answer);
    updateCC_CY(state, answer);
}

// paired registers helpers
#define i8080WORD(hi, lo) (((hi) << 8) | (lo))
#define i8080HI(word) (((word) >> 8) & 0xff)
#define i8080LO(word) ((word) & 0xff)

static inline uint16_t i8080GetBC(State8080* state) {
    return i8080WORD(state->b, state->c);
}
static inline uint16_t i8080GetDE(State8080* state) {
    auto de = i8080WORD(state->d, state->e);
    return i8080WORD(state->d, state->e);
}
static inline uint16_t i8080GetHL(State8080* state) {
    return i8080WORD(state->h, state->l);
}
static inline uint16_t i8080GetPSW(State8080* state) {
    return i8080WORD(state->a, state->cc.flags);
}

static inline void i8080SetBC(State8080* state, uint16_t value) {
    state->b = i8080HI(value);
    state->c = i8080LO(value);
}
static inline void i8080SetDE(State8080* state, uint16_t value) {
    state->d = i8080HI(value);
    state->e = i8080LO(value);
}
static inline void i8080SetHL(State8080* state, uint16_t value) {
    state->h = i8080HI(value);
    state->l = i8080LO(value);
}
static inline void i8080SetPSW(State8080* state, uint16_t value) {
    state->a = i8080HI(value);
    state->cc.flags = i8080LO(value);
}

// memory access helpers
static inline uint8_t i8080RB(State8080* state, uint16_t addr) {
    return state->memory[addr];
}
static inline void i8080WB(State8080* state, uint16_t addr, uint8_t value) {
    if (addr < 0x1fff) {
        LOG_ERROR(Common::Logger::Class::Interpreter,
                  "Access violation. Tried to write rom at address: 0x{:04x}", addr);
        togglePauseResume();
    }

    state->memory[addr] = value;
}
static inline uint16_t i8080RW(State8080* state, uint16_t addr) {
    uint8_t lo = state->memory[addr + 0];
    uint8_t hi = state->memory[addr + 1];
    return i8080WORD(hi, lo);
}
static inline void i8080WW(State8080* state, uint16_t addr, uint16_t value) {
    if (addr < 0x1fff) {
        LOG_ERROR(Common::Logger::Class::Interpreter,
                  "Access violation. Tried to write rom at address: 0x{:04x}", addr);
        togglePauseResume();
    }

    state->memory[addr + 0] = i8080LO(value);
    state->memory[addr + 1] = i8080HI(value);
}

static inline uint8_t i8080GetNextByte(State8080* state) {
    return i8080RB(state, state->pc++);
}
static inline uint16_t i8080GetNextWord(State8080* state) {
    uint8_t lo = i8080RB(state, state->pc++);
    uint8_t hi = i8080RB(state, state->pc++);

    return i8080WORD(hi, lo);
}

/*
OPCODES

Instructions can be classified as
    Arithmetic Group
    Branch Group
    Logical Group
    IO and Special Group
    Stack Group
Instructions can have 3 different forms
     register
     immediate
     memory
*/

// ARITHMETIC
static inline uint8_t i8080DCR(State8080* state, uint8_t value) {
    uint8_t result = value - 1;
    updateCC_Z_S_P_AC(state, result);
    return result;
}
static inline uint8_t i8080INR(State8080* state, uint8_t value) {
    uint8_t result = value + 1;
    updateCC_Z_S_P_AC(state, result);
    return result;
}
static inline void i8080ADD(State8080* state, uint8_t value) {
    uint16_t result = static_cast<uint16_t>(state->a) + static_cast<uint16_t>(value);
    state->a = static_cast<uint8_t>(result & 0xffff);
    updateCC(state, result);
}
static inline void i8080ADC(State8080* state, uint8_t value) {
    uint16_t result = static_cast<uint16_t>(state->a) + static_cast<uint16_t>(value) +
                      static_cast<uint16_t>(state->cc.cy);
    state->a = static_cast<uint8_t>(result & 0xffff);
    updateCC(state, result);
}
static inline void i8080SBI(State8080* state) {
    uint16_t result = static_cast<uint16_t>(state->a) -
                      static_cast<uint16_t>(i8080GetNextByte(state)) -
                      static_cast<uint16_t>(state->cc.cy);
    state->a = static_cast<uint8_t>(result & 0xffff);
    updateCC(state, result);
}
static inline uint16_t i8080DAD(State8080* state, uint16_t value) {
    uint32_t result = static_cast<uint32_t>(i8080GetHL(state)) + static_cast<uint32_t>(value);
    updateCC_CCYX(state, result);
    return static_cast<uint16_t>(result & 0xffff);
}
static inline void i8080SUI(State8080* state) {
    uint16_t result =
        static_cast<uint16_t>(state->a) - static_cast<uint16_t>(i8080GetNextByte(state));
    state->a = static_cast<uint8_t>(result & 0xffff);
    updateCC(state, result);
}
static inline void i8080CMP(State8080* state, uint8_t value) {
    uint16_t result = static_cast<uint16_t>(state->a) - static_cast<uint16_t>(value);
    updateCC(state, result);
}
static inline void i8080DAA(State8080* state) {
    // NOTE: only a quick fix. It doesnt use auxilliary carrry at all, but a correct implementation
    // should be!
    if ((state->a & 0xf) > 9)
        state->a += 6;
    if ((state->a & 0xf0) > 0x90) {
        uint16_t res = (uint16_t)state->a + 0x60;
        state->a = res & 0xff;
        updateCC(state, res);
    }
}

// LOGICAL
static inline void i8080ANA(State8080* state, uint8_t value) {
    state->a = state->a & value;
    updateCC(state, state->a);
}
static inline void i8080ORA(State8080* state, uint8_t value) {
    state->a = state->a | value;
    updateCC(state, state->a);
}
static inline void i8080XRA(State8080* state, uint8_t value) {
    state->a = state->a ^ value;
    updateCC(state, state->a);
}

static inline uint8_t i8080RRC(State8080* state) {
    // bit 0 is least significant bit, or lsb in short
    uint8_t prevLsb = state->a & 0x01;

    // CY = prev bit 0
    state->cc.cy = prevLsb;

    // rotate right circular
    uint8_t result = state->a >> 1;
    // new bit 7 = prev bit 0
    result |= (prevLsb << 7);

    return result;
}
static inline uint8_t i8080RLC(State8080* state) {
    // bit 7 is most significant bit, or msb in short
    uint8_t prevMsb = (state->a & 0x80) >> 7;

    // CY = prev bit 7
    state->cc.cy = prevMsb;

    // rotate left circular;
    uint8_t result = state->a << 1;
    // new bit 0 = prev bit 7
    result |= prevMsb;

    return result;
}
static inline void i8080RAR(State8080* state) {
    uint8_t lsb = state->a & 0x1;

    state->a = state->a >> 1;
    state->a = state->a | (state->cc.cy << 7);
    state->cc.cy = lsb;
}
static inline void i8080RAL(State8080* state) {
    uint8_t msb = (state->a >> 7) & 0x1;

    state->a = state->a << 1;
    state->a = state->a | state->cc.cy;
    state->cc.cy = msb;
}

// MEM
static inline void i8080XCHG(State8080* state) {
    std::swap(state->h, state->d);
    std::swap(state->l, state->e);
}
static inline void i8080XHTL(State8080* state) {
    uint16_t topStack = i8080RW(state, state->sp);
    state->h = i8080HI(topStack);
    state->l = i8080LO(topStack);

    i8080WB(state, state->sp + 0, state->l);
    i8080WB(state, state->sp + 1, state->h);
}

// STACK
static inline uint16_t i8080POP(State8080* state) {
    uint16_t result = i8080RW(state, state->sp);
    state->sp += 2;
    return result;
}
static inline void i8080PUSH(State8080* state, uint16_t value) {
    state->sp -= 2;
    i8080WW(state, state->sp, value);
}

// BRANCH
static inline void i8080CALL(State8080* state, uint16_t addr) {
    i8080PUSH(state, state->pc);
    state->pc = addr;
}
static inline void i8080CALL_COND(State8080* state, bool condition) {
    if (condition) {
        i8080CALL(state, i8080GetNextWord(state));
    } else {
        state->pc += 2;
    }
}
static inline void i8080RET_COND(State8080* state, bool condition) {
    if (condition) {
        state->pc = i8080POP(state);
    }
}
static inline void i8080JMP_COND(State8080* state, bool condition) {
    if (condition) {
        uint16_t addr = i8080GetNextWord(state);
        state->pc = addr;
    } else {
        // a jmp instruction takes up 3 byte, and the operand (here: address) takes up 2 bytes
        // since emulateOp automatically skips one byte per instruction, we have to skip the
        // remainder manually
        state->pc += 2;
    }
}

void unimplementedInstruction(State8080* state) {
    // pc will have advanced one, so undo that
    LOG_ERROR(Common::Logger::Class::Interpreter, "Error: Unimplemented instruction: 0x{:02x}",
              i8080RB(state, state->pc - 1));
    togglePauseResume();
}

// IO and periphery
// ---

// INFO https://computerarcheology.com/Arcade/SpaceInvaders/Code.html
// COMPARE https://bluishcoder.co.nz/js8080/
// COMPARE https://8080.cakers.io/
uint32_t emulate8080Op(State8080* state) {
    ////// Interesting: the routine kicking of the loop from 0x1439 to 0x1433 is
    ////// for drawing a sprite. Pausing at 0x1446 (after the loop) enables you to pause
    ////// after drawing a sprite!
    // if (state->pc == 0x1446)
    //     togglePauseResume();

    //// draws the space ships representing a try at the bottom-left corner
    // if (state->pc == 0x19f5)
    //     togglePauseResume();

    // clears the score table
    // if (state->pc == 0x09e4)
    // togglePauseResume();

    uint8_t opcode = i8080GetNextByte(state);

    switch (opcode) {
    case 0x00:
        // "NOP";
        break;

    case 0x01:
        // std::format("LXI\tB, #${:02x}{:02x}", code[2], code[1]);
        i8080SetBC(state, i8080GetNextWord(state));
        break;
    case 0x11:
        // std::format("LXI\tD, #${:02x}{:02x}", code[2], code[1]);
        i8080SetDE(state, i8080GetNextWord(state));
        break;
    case 0x21:
        // std::format("LXI\tH, #${:02x}{:02x}", code[2], code[1]);
        i8080SetHL(state, i8080GetNextWord(state));
        break;
    case 0x31:
        // std::format("LXI\tSP, #${:02x}{:02x}", code[2], code[1]);
        state->sp = i8080GetNextWord(state);
        break;

    case 0x0a:
        // "LDAX\tB";
        state->a = i8080RW(state, i8080GetBC(state));
        break;
    case 0x1a:
        // "LDAX\tD";
        state->a = i8080RW(state, i8080GetDE(state));
        break;

    case 0x02:
        // "STAX\tB";
        i8080WB(state, i8080GetBC(state), state->a);
        break;
    case 0x12:
        // "STAX\tD";
        i8080WB(state, i8080GetDE(state), state->a);
        break;

    case 0x03:
        // "INX\tB";
        i8080SetBC(state, i8080GetBC(state) + 1);
        break;
    case 0x13:
        // "INX\tD";
        i8080SetDE(state, i8080GetDE(state) + 1);
        break;
    case 0x23:
        // "INX\tH";
        i8080SetHL(state, i8080GetHL(state) + 1);
        break;
    case 0x33:
        // "INX\tSP";
        state->sp += 1;
        break;

    case 0x04:
        // "INR\tB";
        state->b = i8080INR(state, state->b);
        break;
    case 0x0c:
        // "INR\tC";
        state->c = i8080INR(state, state->c);
        break;
    case 0x14:
        // "INR\tD";
        state->d = i8080INR(state, state->d);
        break;
    case 0x1c:
        // "INR\tE";
        state->e = i8080INR(state, state->e);
        break;
    case 0x24:
        // "INR\tH";
        state->h = i8080INR(state, state->h);
        break;
    case 0x2c:
        // "INR\tL";
        state->l = i8080INR(state, state->l);
        break;
    case 0x34:
        // "INR\tM";
        {
            uint16_t targetAddress = i8080GetHL(state);
            uint8_t value = i8080INR(state, i8080RB(state, targetAddress));
            i8080WB(state, targetAddress, value);
        }
        break;
    case 0x3c:
        // "INR\tA";
        state->a = i8080INR(state, state->a);
        break;

    case 0x05:
        // "DCR\tB";
        state->b = i8080DCR(state, state->b);
        break;
    case 0x0d:
        // "DCR\tC";
        state->c = i8080DCR(state, state->c);
        break;
    case 0x15:
        // "DCR\tD";
        state->d = i8080DCR(state, state->d);
        break;
    case 0x1d:
        // "DCR\tE";
        state->e = i8080DCR(state, state->e);
        break;
    case 0x25:
        // "DCR\tH";
        state->h = i8080DCR(state, state->h);
        break;
    case 0x2d:
        // "DCR\tL";
        state->l = i8080DCR(state, state->l);
        break;
    case 0x35:
        // "DCR\tM";
        {
            uint16_t targetAddress = i8080GetHL(state);
            uint8_t value = i8080DCR(state, i8080RB(state, targetAddress));
            i8080WB(state, targetAddress, value);
        }
        break;
    case 0x3d:
        // "DCR\tA";
        state->a = i8080DCR(state, state->a);
        break;

    case 0x06:
        // std::format("MVI\tB, #${:02x}", code[1]);
        state->b = i8080GetNextByte(state);
        break;
    case 0x0e:
        // std::format("MVI\tC, #${:02x}", code[1]);
        state->c = i8080GetNextByte(state);
        break;
    case 0x16:
        // std::format("MVI\tD, #${:02x}", code[1]);
        state->d = i8080GetNextByte(state);
        break;
    case 0x1e:
        // std::format("MVI\tE, #${:02x}", code[1]);
        state->e = i8080GetNextByte(state);
        break;
    case 0x26:
        // std::format("MVI\tH, #${:02x}", code[1]);
        state->h = i8080GetNextByte(state);
        break;
    case 0x2e:
        // std::format("MVI\tL, #${:02x}", code[1]);
        state->l = i8080GetNextByte(state);
        break;
    case 0x36:
        // std::format("MVI\tM, #${:02x}", code[1]);
        i8080WB(state, i8080GetHL(state), i8080GetNextByte(state));
        break;
    case 0x3e:
        // std::format("MVI\tA, #${:02x}", code[1]);
        state->a = i8080GetNextByte(state);
        break;

    case 0x07:
        // "RLC";
        state->a = i8080RLC(state);
        break;
    case 0x0f:
        // "RRC";
        state->a = i8080RRC(state);
        break;
    case 0x17:
        // "RAL";
        i8080RAL(state);
        break;
    case 0x1f:
        // "RAR";
        i8080RAR(state);
        break;

    case 0x09:
        // "DAD\tB";
        i8080SetHL(state, i8080DAD(state, i8080GetBC(state)));
        break;
    case 0x19:
        // "DAD\tD";
        i8080SetHL(state, i8080DAD(state, i8080GetDE(state)));
        break;
    case 0x29:
        // "DAD\tH";
        i8080SetHL(state, i8080DAD(state, i8080GetHL(state)));
        break;
    case 0x39:
        // "DAD\tSP";
        i8080SetHL(state, i8080DAD(state, state->sp));
        break;

    case 0x0b:
        // "DCX\tB";
        i8080SetBC(state, i8080GetBC(state) - 1);
        break;
    case 0x1b:
        // "DCX\tD";
        i8080SetDE(state, i8080GetDE(state) - 1);
        break;
    case 0x2b:
        // "DCX\tH";
        i8080SetHL(state, i8080GetHL(state) - 1);
        break;
    case 0x3b:
        // "DCX\tSP";
        state->sp -= 1;
        break;

    case 0x22:
        // std::format("SHLD\t#${:02x}{:02x}", code[2], code[1]);
        i8080WW(state, i8080GetNextWord(state), i8080GetHL(state));
        break;
    case 0x2a:
        // std::format("LHLD\t#${:02x}{:02x}", code[2], code[1]);
        i8080SetHL(state, i8080RW(state, i8080GetNextWord(state)));
        break;
    case 0xe3:
        // "XTHL";
        i8080XHTL(state);
        break;
    case 0xe9:
        // "PCHL";
        i8080SetHL(state, state->pc);
        break;
    case 0xf9:
        // "SPHL";
        state->sp = i8080GetHL(state);
        break;

    case 0x27:
        // "DAA";
        i8080DAA(state);
        break;

    case 0x2f:
        // "CMA";
        state->a = ~state->a;
        break;
    case 0x3f:
        // "CMC";
        state->cc.cy = (state->cc.cy + 1) & 0x1;
        break;
    case 0x37:
        // "STC";
        state->cc.cy = 1;
        break;

    case 0x32:
        // std::format("STA\t#${:02x}{:02x}", code[2], code[1]);
        i8080WB(state, i8080GetNextWord(state), state->a);
        break;
    case 0x3a:
        // std::format("LDA\t#${:02x}{:02x}", code[2], code[1]);
        state->a = i8080RB(state, i8080GetNextWord(state));
        break;

    case 0x40:
        // "MOV\tB, B";
        state->b = state->b;
        break;
    case 0x41:
        // "MOV\tB, C";
        state->b = state->c;
        break;
    case 0x42:
        // "MOV\tB, D";
        state->b = state->d;
        break;
    case 0x43:
        // "MOV\tB, E";
        state->b = state->e;
        break;
    case 0x44:
        // "MOV\tB, H";
        state->b = state->h;
        break;
    case 0x45:
        // "MOV\tB, L";
        state->b = state->l;
        break;
    case 0x46:
        // "MOV\tB, M";
        state->b = i8080RB(state, i8080GetHL(state));
        break;
    case 0x47:
        // "MOV\tB, A";
        state->b = state->a;
        break;
    case 0x48:
        // "MOV\tC, B";
        state->c = state->b;
        break;
    case 0x49:
        // "MOV\tC, C";
        state->c = state->c;
        break;
    case 0x4a:
        // "MOV\tC, D";
        state->c = state->d;
        break;
    case 0x4b:
        // "MOV\tC, E";
        state->c = state->e;
        break;
    case 0x4c:
        // "MOV\tC, H";
        state->c = state->h;
        break;
    case 0x4d:
        // "MOV\tC, L";
        state->c = state->l;
        break;
    case 0x4e:
        // "MOV\tC, M";
        state->c = i8080RB(state, i8080GetHL(state));
        break;
    case 0x4f:
        // "MOV\tC, A";
        state->c = state->a;
        break;
    case 0x50:
        // "MOV\tD, B";
        state->d = state->b;
        break;
    case 0x51:
        // "MOV\tD, C";
        state->d = state->c;
        break;
    case 0x52:
        // "MOV\tD, D";
        state->d = state->d;
        break;
    case 0x53:
        // "MOV\tD, E";
        state->d = state->e;
        break;
    case 0x54:
        // "MOV\tD, H";
        state->d = state->h;
        break;
    case 0x55:
        // "MOV\tD, L";
        state->d = state->l;
        break;
    case 0x56:
        // "MOV\tD, M";
        state->d = i8080RB(state, i8080GetHL(state));
        break;
    case 0x57:
        // "MOV\tD, A";
        state->d = state->a;
        break;
    case 0x58:
        // "MOV\tE, B";
        state->e = state->b;
        break;
    case 0x59:
        // "MOV\tE, C";
        state->e = state->c;
        break;
    case 0x5a:
        // "MOV\tE, D";
        state->e = state->d;
        break;
    case 0x5b:
        // "MOV\tE, E";
        state->e = state->e;
        break;
    case 0x5c:
        // "MOV\tE, H";
        state->e = state->h;
        break;
    case 0x5d:
        // "MOV\tE, L";
        state->e = state->l;
        break;
    case 0x5e:
        // "MOV\tE, M";
        state->e = i8080RB(state, i8080GetHL(state));
        break;
    case 0x5f:
        // "MOV\tE, A";
        state->e = state->a;
        break;
    case 0x60:
        // "MOV\tH, B";
        state->h = state->b;
        break;
    case 0x61:
        // "MOV\tH, C";
        state->h = state->c;
        break;
    case 0x62:
        // "MOV\tH, D";
        state->h = state->d;
        break;
    case 0x63:
        // "MOV\tH, E";
        state->h = state->e;
        break;
    case 0x64:
        // "MOV\tH, H";
        state->h = state->h;
        break;
    case 0x65:
        // "MOV\tH, L";
        state->h = state->l;
        break;
    case 0x66:
        // "MOV\tH, M";
        state->h = i8080RB(state, i8080GetHL(state));
        break;
    case 0x67:
        // "MOV\tH, A";
        state->h = state->a;
        break;
    case 0x68:
        // "MOV\tL, B";
        state->l = state->b;
        break;
    case 0x69:
        // "MOV\tL, C";
        state->l = state->c;
        break;
    case 0x6a:
        // "MOV\tL, D";
        state->l = state->d;
        break;
    case 0x6b:
        // "MOV\tL, E";
        state->l = state->e;
        break;
    case 0x6c:
        // "MOV\tL, H";
        state->l = state->h;
        break;
    case 0x6d:
        // "MOV\tL, L";
        state->l = state->l;
        break;
    case 0x6e:
        // "MOV\tL, M";
        state->l = i8080RB(state, i8080GetHL(state));
        break;
    case 0x6f:
        // "MOV\tL, A";
        state->l = state->a;
        break;
    case 0x70:
        // "MOV\tM, B";
        i8080WB(state, i8080GetHL(state), state->b);
        break;
    case 0x71:
        // "MOV\tM, C";
        i8080WB(state, i8080GetHL(state), state->c);
        break;
    case 0x72:
        // "MOV\tM, D";
        i8080WB(state, i8080GetHL(state), state->d);
        break;
    case 0x73:
        // "MOV\tM, E";
        i8080WB(state, i8080GetHL(state), state->e);
        break;
    case 0x74:
        // "MOV\tM, H";
        i8080WB(state, i8080GetHL(state), state->h);
        break;
    case 0x75:
        // "MOV\tM, L";
        i8080WB(state, i8080GetHL(state), state->l);
        break;
    case 0x77:
        // "MOV\tM, A";
        i8080WB(state, i8080GetHL(state), state->a);
        break;

    case 0x76:
        // "HLT";
        unimplementedInstruction(state);
        break;

    case 0x78:
        // "MOV\tA, B";
        state->a = state->b;
        break;
    case 0x79:
        // "MOV\tA, C";
        state->a = state->c;
        break;
    case 0x7a:
        // "MOV\tA, D";
        state->a = state->d;
        break;
    case 0x7b:
        // "MOV\tA, E";
        state->a = state->e;
        break;
    case 0x7c:
        // "MOV\tA, H";
        state->a = state->h;
        break;
    case 0x7d:
        // "MOV\tA, L";
        state->a = state->l;
        break;
    case 0x7e:
        // "MOV\tA, M";
        state->a = i8080RB(state, i8080GetHL(state));
        break;
    case 0x7f:
        // "MOV\tA, A";
        state->a = state->a;
        break;

    case 0x80:
        // "ADD\tB";
        i8080ADD(state, state->b);
        break;
    case 0x81:
        // "ADD\tC";
        i8080ADD(state, state->c);
        break;
    case 0x82:
        // "ADD\tD";
        i8080ADD(state, state->d);
        break;
    case 0x83:
        // "ADD\tE";
        i8080ADD(state, state->e);
        break;
    case 0x84:
        // "ADD\tH";
        i8080ADD(state, state->h);
        break;
    case 0x85:
        // "ADD\tL";
        i8080ADD(state, state->l);
        break;
    case 0x86:
        // "ADD\tM";
        i8080ADD(state, i8080RB(state, i8080GetHL(state)));
        break;
    case 0x87:
        // "ADD\tA";
        i8080ADD(state, state->a);
        break;
    case 0xc6:
        // std::format("ADI\t#${:02x}", code[1]);
        i8080ADD(state, i8080GetNextByte(state));
        break;

    case 0x88:
        // "ADC\tB";
        i8080ADC(state, state->b);
        break;
    case 0x89:
        // "ADC\tC";
        i8080ADC(state, state->c);
        break;
    case 0x8a:
        // "ADC\tD";
        i8080ADC(state, state->d);
        break;
    case 0x8b:
        // "ADC\tE";
        i8080ADC(state, state->e);
        break;
    case 0x8c:
        // "ADC\tH";
        i8080ADC(state, state->h);
        break;
    case 0x8d:
        // "ADC\tL";
        i8080ADC(state, state->l);
        break;
    case 0x8e:
        // "ADC\tM";
        i8080ADC(state, i8080GetHL(state));
        break;
    case 0x8f:
        // "ADC\tA";
        i8080ADC(state, state->a);
        break;
    case 0x90:
        // "SUB\tB";
        i8080ADD(state, -state->b);
        break;
    case 0x91:
        // "SUB\tC";
        i8080ADD(state, -state->c);
        break;
    case 0x92:
        // "SUB\tD";
        i8080ADD(state, -state->d);
        break;
    case 0x93:
        // "SUB\tE";
        i8080ADD(state, -state->e);
        break;
    case 0x94:
        // "SUB\tH";
        i8080ADD(state, -state->h);
        break;
    case 0x95:
        // "SUB\tL";
        i8080ADD(state, -state->l);
        break;
    case 0x96:
        // "SUB\tM";
        i8080ADD(state, -i8080RB(state, i8080GetHL(state)));
        break;
    case 0x97:
        // "SUB\tA";
        i8080ADD(state, -state->a);
        break;
    case 0xd6:
        // std::format("SUI\t#${:02x}", code[1]);
        i8080SUI(state);
        break;
    case 0xde:
        // std::format("SBI\t#${:02x}", code[1]);
        i8080SBI(state);
        break;

    case 0x98:
        // "SBB\tB";
        unimplementedInstruction(state);
        break;
    case 0x99:
        // "SBB\tC";
        unimplementedInstruction(state);
        break;
    case 0x9a:
        // "SBB\tD";
        unimplementedInstruction(state);
        break;
    case 0x9b:
        // "SBB\tE";
        unimplementedInstruction(state);
        break;
    case 0x9c:
        // "SBB\tH";
        unimplementedInstruction(state);
        break;
    case 0x9d:
        // "SBB\tL";
        unimplementedInstruction(state);
        break;
    case 0x9e:
        // "SBB\tM";
        unimplementedInstruction(state);
        break;
    case 0x9f:
        // "SBB\tA";
        unimplementedInstruction(state);
        break;

    case 0xa0:
        // "ANA\tB";
        i8080ANA(state, state->b);
        break;
    case 0xa1:
        // "ANA\tC";
        i8080ANA(state, state->c);
        break;
    case 0xa2:
        // "ANA\tD";
        i8080ANA(state, state->d);
        break;
    case 0xa3:
        // "ANA\tE";
        i8080ANA(state, state->e);
        break;
    case 0xa4:
        // "ANA\tH";
        i8080ANA(state, state->h);
        break;
    case 0xa5:
        // "ANA\tL";
        i8080ANA(state, state->l);
        break;
    case 0xa6:
        // "ANA\tM";
        i8080ANA(state, i8080RB(state, i8080GetHL(state)));
        break;
    case 0xa7:
        // "ANA\tA";
        i8080ANA(state, state->a);
        break;
    case 0xe6:
        // std::format("ANI\t#${:02x}", code[1]);
        i8080ANA(state, i8080GetNextByte(state));
        break;

    case 0xa8:
        // "XRA\tB";
        i8080XRA(state, state->b);
        break;
    case 0xa9:
        // "XRA\tC";
        i8080XRA(state, state->c);
        break;
    case 0xaa:
        // "XRA\tD";
        i8080XRA(state, state->d);
        break;
    case 0xab:
        // "XRA\tE";
        i8080XRA(state, state->e);
        break;
    case 0xac:
        // "XRA\tH";
        i8080XRA(state, state->h);
        break;
    case 0xad:
        // "XRA\tL";
        i8080XRA(state, state->l);
        break;
    case 0xae:
        // "XRA\tM";
        i8080XRA(state, i8080RB(state, i8080GetHL(state)));
        break;
    case 0xaf:
        // "XRA\tA";
        i8080XRA(state, state->a);
        break;
    case 0xee:
        // std::format("XRI\t#${:02x}", code[1]);
        i8080XRA(state, i8080GetNextByte(state));
        break;

    case 0xb0:
        // "ORA\tB";
        i8080ORA(state, state->b);
        break;
    case 0xb1:
        // "ORA\tC";
        i8080ORA(state, state->c);
        break;
    case 0xb2:
        // "ORA\tD";
        i8080ORA(state, state->d);
        break;
    case 0xb3:
        // "ORA\tE";
        i8080ORA(state, state->e);
        break;
    case 0xb4:
        // "ORA\tH";
        i8080ORA(state, state->h);
        break;
    case 0xb5:
        // "ORA\tL";
        i8080ORA(state, state->l);
        break;
    case 0xb6:
        // "ORA\tM";
        i8080ORA(state, i8080RB(state, i8080GetHL(state)));
        break;
    case 0xb7:
        // "ORA\tA";
        i8080ORA(state, state->a);
        break;
    case 0xf6:
        // std::format("ORI\t#${:02x}", code[1]);
        i8080ORA(state, i8080GetNextByte(state));
        break;

    case 0xb8:
        // "CMP\tB";
        i8080CMP(state, state->b);
        break;
    case 0xb9:
        // "CMP\tC";
        i8080CMP(state, state->c);
        break;
    case 0xba:
        // "CMP\tD";
        i8080CMP(state, state->d);
        break;
    case 0xbb:
        // "CMP\tE";
        i8080CMP(state, state->e);
        break;
    case 0xbc:
        // "CMP\tH";
        i8080CMP(state, state->h);
        break;
    case 0xbd:
        // "CMP\tL";
        i8080CMP(state, state->l);
        break;
    case 0xbe:
        // "CMP\tM";
        i8080CMP(state, i8080RB(state, i8080GetHL(state)));
        break;
    case 0xbf:
        // "CMP\tA";
        i8080CMP(state, state->a);
        break;
    case 0xfe:
        // std::format("CPI\t#${:02x}", code[1]);
        i8080CMP(state, i8080GetNextByte(state));
        break;

    case 0xc0:
        // "RNZ";
        i8080RET_COND(state, !state->cc.z);
        break;
    case 0xc8:
        // "RZ";
        i8080RET_COND(state, state->cc.z);
        break;
    case 0xc9:
        // "RET";
        state->pc = i8080POP(state);
        break;
    case 0xd0:
        // "RNC";
        i8080RET_COND(state, !state->cc.cy);
        break;
    case 0xd8:
        // "RC";
        i8080RET_COND(state, state->cc.cy);
        break;
    case 0xe0:
        // "RPO";
        i8080RET_COND(state, !state->cc.p);
        break;
    case 0xe8:
        // "RPE";
        i8080RET_COND(state, state->cc.p);
        break;
    case 0xf0:
        // "RP";
        i8080RET_COND(state, !state->cc.s);
        break;
    case 0xf8:
        // "RM";
        i8080RET_COND(state, state->cc.s);
        break;

    case 0xc1:
        // "POP\tB";
        i8080SetBC(state, i8080POP(state));
        break;
    case 0xd1:
        // "POP\tD";
        i8080SetDE(state, i8080POP(state));
        break;
    case 0xe1:
        // "POP\tH";
        i8080SetHL(state, i8080POP(state));
        break;
    case 0xf1:
        // "POP\tPSW";
        i8080SetPSW(state, i8080POP(state));
        break;

    case 0xc2:
        // std::format("JNZ\t#${:02x}{:02x}", code[2], code[1]);
        i8080JMP_COND(state, !state->cc.z);
        break;
    case 0xc3:
        // std::format("JMP\t#${:02x}{:02x}", code[2], code[1]);
        state->pc = i8080GetNextWord(state);
        break;
    case 0xca:
        // std::format("JZ\t#${:02x}{:02x}", code[2], code[1]);
        i8080JMP_COND(state, state->cc.z);
        break;
    case 0xd2:
        // std::format("JNC\t#${:02x}{:02x}", code[2], code[1]);
        i8080JMP_COND(state, !state->cc.cy);
        break;
    case 0xda:
        // std::format("JC\t#${:02x}{:02x}", code[2], code[1]);
        i8080JMP_COND(state, state->cc.cy);
        break;
    case 0xe2:
        // std::format("JPO\t#${:02x}{:02x}", code[2], code[1]);
        i8080JMP_COND(state, !state->cc.p);
        break;
    case 0xea:
        // std::format("JPE\t#${:02x}{:02x}", code[2], code[1]);
        i8080JMP_COND(state, state->cc.p);
        break;
    case 0xf2:
        // std::format("JP\t#${:02x}{:02x}", code[2], code[1]);
        i8080JMP_COND(state, !state->cc.s);
        break;
    case 0xfa:
        // std::format("JM\t#${:02x}{:02x}", code[2], code[1]);
        i8080JMP_COND(state, state->cc.s);
        break;

    case 0xc5:
        // "PUSH\tB";
        i8080PUSH(state, i8080GetBC(state));
        break;
    case 0xd5:
        // "PUSH\tD";
        i8080PUSH(state, i8080GetDE(state));
        break;
    case 0xe5:
        // "PUSH\tH";
        i8080PUSH(state, i8080GetHL(state));
        break;
    case 0xf5:
        // "PUSH\tPSW";
        i8080PUSH(state, i8080GetPSW(state));
        break;

    case 0xc7:
        // "RST\t0";
        i8080CALL(state, 0x0);
        break;
    case 0xcf:
        // "RST\t1";
        i8080CALL(state, 0x8);
        break;
    case 0xd7:
        // "RST\t2";
        i8080CALL(state, 0x10);
        break;
    case 0xdf:
        // "RST\t3";
        i8080CALL(state, 0x18);
        break;
    case 0xe7:
        // "RST\t4";
        i8080CALL(state, 0x20);
        break;
    case 0xef:
        // "RST\t5";
        i8080CALL(state, 0x28);
        break;
    case 0xf7:
        // "RST\t6";
        i8080CALL(state, 0x30);
        break;
    case 0xff:
        // "RST\t7";
        i8080CALL(state, 0x38);
        break;

    case 0xc4:
        // std::format("CNZ\t#${:02x}{:02x}", code[2], code[1]);
        i8080CALL_COND(state, !state->cc.z);
        break;
    case 0xcc:
        // std::format("CZ\t#${:02x}{:02x}", code[2], code[1]);
        i8080CALL_COND(state, state->cc.z);
        break;
    case 0xcd:
        // std::format("CALL\t#${:02x}{:02x}", code[2], code[1]);
        i8080CALL(state, i8080GetNextWord(state));
        break;
    case 0xd4:
        // std::format("CNC\t#${:02x}{:02x}", code[2], code[1]);
        i8080CALL_COND(state, !state->cc.cy);
        break;
    case 0xdc:
        // std::format("CC\t#${:02x}{:02x}", code[2], code[1]);
        i8080CALL_COND(state, state->cc.cy);
        break;
    case 0xe4:
        // std::format("CPO\t#${:02x}{:02x}", code[2], code[1]);
        i8080CALL_COND(state, !state->cc.p);
        break;
    case 0xec:
        // std::format("CPE\t#${:02x}{:02x}", code[2], code[1]);
        i8080CALL_COND(state, state->cc.p);
        break;
    case 0xf4:
        // std::format("CP\t#${:02x}{:02x}", code[2], code[1]);
        i8080CALL_COND(state, !state->cc.s);
        break;
    case 0xfc:
        // std::format("CM\t#${:02x}{:02x}", code[2], code[1]);
        i8080CALL_COND(state, state->cc.s);
        break;

    case 0xce:
        // std::format("ACI\t#${:02x}", code[1]);
        unimplementedInstruction(state);
        break;

    case 0xd3:
        // std::format("OUT\t#${:02x}", code[1]);
        writeOutputPort(i8080GetNextByte(state), state->a);
        break;
    case 0xdb:
        // std::format("IN\t#${:02x}", code[1]);
        state->a = readInputPort(i8080GetNextByte(state));
        break;

    case 0xeb:
        // "XCHG";
        i8080XCHG(state);
        break;

    case 0xf3:
        // "DI";
        state->int_enable = 0;
        break;
    case 0xfb:
        // "EI";
        state->int_enable = 1;
        break;

    // undocumented NOPS???
    case 0x08:
        // "ERROR - This should not happen";
        unimplementedInstruction(state);
        break;
    case 0x10:
        // "ERROR - This should not happen";
        unimplementedInstruction(state);
        break;
    case 0x18:
        // "ERROR - This should not happen";
        unimplementedInstruction(state);
        break;
    case 0x20:
        // "ERROR - This should not happen";
        unimplementedInstruction(state);
        break;
    case 0x28:
        // "ERROR - This should not happen";
        unimplementedInstruction(state);
        break;
    case 0x30:
        // "ERROR - This should not happen";
        unimplementedInstruction(state);
        break;
    case 0x38:
        // "ERROR - This should not happen";
        unimplementedInstruction(state);
        break;

    // undocumented JMP
    case 0xcb:
        // "ERROR - This should not happen";
        unimplementedInstruction(state);
        break;

    // undocumented RET
    case 0xd9:
        // "ERROR - This should not happen";
        unimplementedInstruction(state);
        break;

    // undocumented CALL???
    case 0xdd:
        // "ERROR - This should not happen";
        unimplementedInstruction(state);
        break;
    case 0xed:
        // "ERROR - This should not happen";
        unimplementedInstruction(state);
        break;
    case 0xfd:
        // "ERROR - This should not happen";
        unimplementedInstruction(state);
        break;
    }

    return gOpcodeCycles[opcode];
}

} // namespace i8080