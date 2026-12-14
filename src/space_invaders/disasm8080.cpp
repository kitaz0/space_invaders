#include "disasm8080.h"

#include <format>
#include <iostream>
#include <sstream>

namespace i8080 {

/*
 * *codebuffer	is a valid pointer to a 8080 assembly code
 * pc			is the current offset into the code
 *
 * returns		disassembly as string
 */
std::string dissamble8080Op(std::span<uint8_t> codebuffer, uint16_t pc) {
    uint8_t* code = &codebuffer[pc];
    uint32_t opbytes = 1;
    std::stringstream disasm;
    // 8 bit registers: A, B, C, D, E, H, L
    // stack pointer SP, program counter PC
    disasm << std::format("{:04x}\t", pc);

    switch (*code) {
    case 0x00:
        disasm << "NOP";
        break;
    case 0x01:
        disasm << std::format("LXI\tB, #${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0x02:
        disasm << "STAX\tB";
        break;
    case 0x03:
        disasm << "INX\tB";
        break;
    case 0x04:
        disasm << "INR\tB";
        break;
    case 0x05:
        disasm << "DCR\tB";
        break;
    case 0x06:
        disasm << std::format("MVI\tB, #${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0x07:
        disasm << "RLC";
        break;
    case 0x08:
        disasm << "ERROR - This should not happen";
        break;
    case 0x09:
        disasm << "DAD\tB";
        break;
    case 0x0a:
        disasm << "LDAX\tB";
        break;
    case 0x0b:
        disasm << "DCX\tB";
        break;
    case 0x0c:
        disasm << "INR\tC";
        break;
    case 0x0d:
        disasm << "DCR\tC";
        break;
    case 0x0e:
        disasm << std::format("MVI\tC, #${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0x0f:
        disasm << "RRC";
        break;
    case 0x10:
        disasm << "ERROR - This should not happen";
        break;
    case 0x11:
        disasm << std::format("LXI\tD, #${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0x12:
        disasm << "STAX\tD";
        break;
    case 0x13:
        disasm << "INX\tD";
        break;
    case 0x14:
        disasm << "INR\tD";
        break;
    case 0x15:
        disasm << "DCR\tD";
        break;
    case 0x16:
        disasm << std::format("MVI\tD, #${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0x17:
        disasm << "RAL";
        break;
    case 0x18:
        disasm << "ERROR - This should not happen";
        break;
    case 0x19:
        disasm << "DAD\tD";
        break;
    case 0x1a:
        disasm << "LDAX\tD";
        break;
    case 0x1b:
        disasm << "DCX\tD";
        break;
    case 0x1c:
        disasm << "INR\tE";
        break;
    case 0x1d:
        disasm << "DCR\tE";
        break;
    case 0x1e:
        disasm << std::format("MVI\tE, #${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0x1f:
        disasm << "RAR";
        break;
    case 0x20:
        disasm << "ERROR - This should not happen";
        break;
    case 0x21:
        disasm << std::format("LXI\tH, #${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0x22:
        disasm << std::format("SHLD\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0x23:
        disasm << "INX\tH";
        break;
    case 0x24:
        disasm << "INR\tH";
        break;
    case 0x25:
        disasm << "DCR\tH";
        break;
    case 0x26:
        disasm << std::format("MVI\tH, #${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0x27:
        disasm << "DAA";
        break;
    case 0x28:
        disasm << "ERROR - This should not happen";
        break;
    case 0x29:
        disasm << "DAD\tH";
        break;
    case 0x2a:
        disasm << std::format("LHLD\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0x2b:
        disasm << "DCX\tH";
        break;
    case 0x2c:
        disasm << "INR\tL";
        break;
    case 0x2d:
        disasm << "DCR\tL";
        break;
    case 0x2e:
        disasm << std::format("MVI\tL, #${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0x2f:
        disasm << "CMA";
        break;
    case 0x30:
        disasm << "ERROR - This should not happen";
        break;
    case 0x31:
        disasm << std::format("LXI\tSP, #${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0x32:
        disasm << std::format("STA\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0x33:
        disasm << "INX\tSP";
        break;
    case 0x34:
        disasm << "INR\tM";
        break;
    case 0x35:
        disasm << "DCR\tM";
        break;
    case 0x36:
        disasm << std::format("MVI\tM, #${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0x37:
        disasm << "STC";
        break;
    case 0x38:
        disasm << "ERROR - This should not happen";
        break;
    case 0x39:
        disasm << "DAD\tSP";
        break;
    case 0x3a:
        disasm << std::format("LDA\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0x3b:
        disasm << "DCX\tSP";
        break;
    case 0x3c:
        disasm << "INR\tA";
        break;
    case 0x3d:
        disasm << "DCR\tA";
        break;
    case 0x3e:
        disasm << std::format("MVI\tA, #${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0x3f:
        disasm << "CMC";
        break;
    case 0x40:
        disasm << "MOV\tB, B";
        break;
    case 0x41:
        disasm << "MOV\tB, C";
        break;
    case 0x42:
        disasm << "MOV\tB, D";
        break;
    case 0x43:
        disasm << "MOV\tB, E";
        break;
    case 0x44:
        disasm << "MOV\tB, H";
        break;
    case 0x45:
        disasm << "MOV\tB, L";
        break;
    case 0x46:
        disasm << "MOV\tB, M";
        break;
    case 0x47:
        disasm << "MOV\tB, A";
        break;
    case 0x48:
        disasm << "MOV\tC, B";
        break;
    case 0x49:
        disasm << "MOV\tC, C";
        break;
    case 0x4a:
        disasm << "MOV\tC, D";
        break;
    case 0x4b:
        disasm << "MOV\tC, E";
        break;
    case 0x4c:
        disasm << "MOV\tC, H";
        break;
    case 0x4d:
        disasm << "MOV\tC, L";
        break;
    case 0x4e:
        disasm << "MOV\tC, M";
        break;
    case 0x4f:
        disasm << "MOV\tC, A";
        break;
    case 0x50:
        disasm << "MOV\tD, B";
        break;
    case 0x51:
        disasm << "MOV\tD, C";
        break;
    case 0x52:
        disasm << "MOV\tD, D";
        break;
    case 0x53:
        disasm << "MOV\tD, E";
        break;
    case 0x54:
        disasm << "MOV\tD, H";
        break;
    case 0x55:
        disasm << "MOV\tD, L";
        break;
    case 0x56:
        disasm << "MOV\tD, M";
        break;
    case 0x57:
        disasm << "MOV\tD, A";
        break;
    case 0x58:
        disasm << "MOV\tE, B";
        break;
    case 0x59:
        disasm << "MOV\tE, C";
        break;
    case 0x5a:
        disasm << "MOV\tE, D";
        break;
    case 0x5b:
        disasm << "MOV\tE, E";
        break;
    case 0x5c:
        disasm << "MOV\tE, H";
        break;
    case 0x5d:
        disasm << "MOV\tE, L";
        break;
    case 0x5e:
        disasm << "MOV\tE, M";
        break;
    case 0x5f:
        disasm << "MOV\tE, A";
        break;
    case 0x60:
        disasm << "MOV\tH, B";
        break;
    case 0x61:
        disasm << "MOV\tH, C";
        break;
    case 0x62:
        disasm << "MOV\tH, D";
        break;
    case 0x63:
        disasm << "MOV\tH, E";
        break;
    case 0x64:
        disasm << "MOV\tH, H";
        break;
    case 0x65:
        disasm << "MOV\tH, L";
        break;
    case 0x66:
        disasm << "MOV\tH, M";
        break;
    case 0x67:
        disasm << "MOV\tH, A";
        break;
    case 0x68:
        disasm << "MOV\tL, B";
        break;
    case 0x69:
        disasm << "MOV\tL, C";
        break;
    case 0x6a:
        disasm << "MOV\tL, D";
        break;
    case 0x6b:
        disasm << "MOV\tL, E";
        break;
    case 0x6c:
        disasm << "MOV\tL, H";
        break;
    case 0x6d:
        disasm << "MOV\tL, L";
        break;
    case 0x6e:
        disasm << "MOV\tL, M";
        break;
    case 0x6f:
        disasm << "MOV\tL, A";
        break;
    case 0x70:
        disasm << "MOV\tM, B";
        break;
    case 0x71:
        disasm << "MOV\tM, C";
        break;
    case 0x72:
        disasm << "MOV\tM, D";
        break;
    case 0x73:
        disasm << "MOV\tM, E";
        break;
    case 0x74:
        disasm << "MOV\tM, H";
        break;
    case 0x75:
        disasm << "MOV\tM, L";
        break;
    case 0x76:
        disasm << "HLT";
        break;
    case 0x77:
        disasm << "MOV\tM, A";
        break;
    case 0x78:
        disasm << "MOV\tA, B";
        break;
    case 0x79:
        disasm << "MOV\tA, C";
        break;
    case 0x7a:
        disasm << "MOV\tA, D";
        break;
    case 0x7b:
        disasm << "MOV\tA, E";
        break;
    case 0x7c:
        disasm << "MOV\tA, H";
        break;
    case 0x7d:
        disasm << "MOV\tA, L";
        break;
    case 0x7e:
        disasm << "MOV\tA, M";
        break;
    case 0x7f:
        disasm << "MOV\tA, A";
        break;
    case 0x80:
        disasm << "ADD\tB";
        break;
    case 0x81:
        disasm << "ADD\tC";
        break;
    case 0x82:
        disasm << "ADD\tD";
        break;
    case 0x83:
        disasm << "ADD\tE";
        break;
    case 0x84:
        disasm << "ADD\tH";
        break;
    case 0x85:
        disasm << "ADD\tL";
        break;
    case 0x86:
        disasm << "ADD\tM";
        break;
    case 0x87:
        disasm << "ADD\tA";
        break;
    case 0x88:
        disasm << "ADC\tB";
        break;
    case 0x89:
        disasm << "ADC\tC";
        break;
    case 0x8a:
        disasm << "ADC\tD";
        break;
    case 0x8b:
        disasm << "ADC\tE";
        break;
    case 0x8c:
        disasm << "ADC\tH";
        break;
    case 0x8d:
        disasm << "ADC\tL";
        break;
    case 0x8e:
        disasm << "ADC\tM";
        break;
    case 0x8f:
        disasm << "ADC\tA";
        break;
    case 0x90:
        disasm << "SUB\tB";
        break;
    case 0x91:
        disasm << "SUB\tC";
        break;
    case 0x92:
        disasm << "SUB\tD";
        break;
    case 0x93:
        disasm << "SUB\tE";
        break;
    case 0x94:
        disasm << "SUB\tH";
        break;
    case 0x95:
        disasm << "SUB\tL";
        break;
    case 0x96:
        disasm << "SUB\tM";
        break;
    case 0x97:
        disasm << "SUB\tA";
        break;
    case 0x98:
        disasm << "SBB\tB";
        break;
    case 0x99:
        disasm << "SBB\tC";
        break;
    case 0x9a:
        disasm << "SBB\tD";
        break;
    case 0x9b:
        disasm << "SBB\tE";
        break;
    case 0x9c:
        disasm << "SBB\tH";
        break;
    case 0x9d:
        disasm << "SBB\tL";
        break;
    case 0x9e:
        disasm << "SBB\tM";
        break;
    case 0x9f:
        disasm << "SBB\tA";
        break;
    case 0xa0:
        disasm << "ANA\tB";
        break;
    case 0xa1:
        disasm << "ANA\tC";
        break;
    case 0xa2:
        disasm << "ANA\tD";
        break;
    case 0xa3:
        disasm << "ANA\tE";
        break;
    case 0xa4:
        disasm << "ANA\tH";
        break;
    case 0xa5:
        disasm << "ANA\tL";
        break;
    case 0xa6:
        disasm << "ANA\tM";
        break;
    case 0xa7:
        disasm << "ANA\tA";
        break;
    case 0xa8:
        disasm << "XRA\tB";
        break;
    case 0xa9:
        disasm << "XRA\tC";
        break;
    case 0xaa:
        disasm << "XRA\tD";
        break;
    case 0xab:
        disasm << "XRA\tE";
        break;
    case 0xac:
        disasm << "XRA\tH";
        break;
    case 0xad:
        disasm << "XRA\tL";
        break;
    case 0xae:
        disasm << "XRA\tM";
        break;
    case 0xaf:
        disasm << "XRA\tA";
        break;
    case 0xb0:
        disasm << "ORA\tB";
        break;
    case 0xb1:
        disasm << "ORA\tC";
        break;
    case 0xb2:
        disasm << "ORA\tD";
        break;
    case 0xb3:
        disasm << "ORA\tE";
        break;
    case 0xb4:
        disasm << "ORA\tH";
        break;
    case 0xb5:
        disasm << "ORA\tL";
        break;
    case 0xb6:
        disasm << "ORA\tM";
        break;
    case 0xb7:
        disasm << "ORA\tA";
        break;
    case 0xb8:
        disasm << "CMP\tB";
        break;
    case 0xb9:
        disasm << "CMP\tC";
        break;
    case 0xba:
        disasm << "CMP\tD";
        break;
    case 0xbb:
        disasm << "CMP\tE";
        break;
    case 0xbc:
        disasm << "CMP\tH";
        break;
    case 0xbd:
        disasm << "CMP\tL";
        break;
    case 0xbe:
        disasm << "CMP\tM";
        break;
    case 0xbf:
        disasm << "CMP\tA";
        break;
    case 0xc0:
        disasm << "RNZ";
        break;
    case 0xc1:
        disasm << "POP\tB";
        break;
    case 0xc2:
        disasm << std::format("JNZ\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xc3:
        disasm << std::format("JMP\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xc4:
        disasm << std::format("CNZ\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xc5:
        disasm << "PUSH\tB";
        break;
    case 0xc6:
        disasm << std::format("ADI\t#${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0xc7:
        disasm << "RST\t0";
        break;
    case 0xc8:
        disasm << "RZ";
        break;
    case 0xc9:
        disasm << "RET";
        break;
    case 0xca:
        disasm << std::format("JZ\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xcb:
        disasm << "ERROR - This should not happen";
        break;
    case 0xcc:
        disasm << std::format("CZ\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xcd:
        disasm << std::format("CALL\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xce:
        disasm << std::format("ACI\t#${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0xcf:
        disasm << "RST\t1";
        break;
    case 0xd0:
        disasm << "RNC";
        break;
    case 0xd1:
        disasm << "POP\tD";
        break;
    case 0xd2:
        disasm << std::format("JNC\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xd3:
        disasm << std::format("OUT\t#${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0xd4:
        disasm << std::format("CNC\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xd5:
        disasm << "PUSH\tD";
        break;
    case 0xd6:
        disasm << std::format("SUI\t#${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0xd7:
        disasm << "RST\t2";
        break;
    case 0xd8:
        disasm << "RC";
        break;
    case 0xd9:
        disasm << "ERROR - This should not happen";
        break;
    case 0xda:
        disasm << std::format("JC\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xdb:
        disasm << std::format("IN\t#${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0xdc:
        disasm << std::format("CC\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xdd:
        disasm << "ERROR - This should not happen";
        break;
    case 0xde:
        disasm << std::format("SBI\t#${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0xdf:
        disasm << "RST\t3";
        break;
    case 0xe0:
        disasm << "RPO";
        break;
    case 0xe1:
        disasm << "POP\tH";
        break;
    case 0xe2:
        disasm << std::format("JPO\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xe3:
        disasm << "XTHL";
        break;
    case 0xe4:
        disasm << std::format("CPO\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xe5:
        disasm << "PUSH\tH";
        break;
    case 0xe6:
        disasm << std::format("ANI\t#${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0xe7:
        disasm << "RST\t4";
        break;
    case 0xe8:
        disasm << "RPE";
        break;
    case 0xe9:
        disasm << "PCHL";
        break;
    case 0xea:
        disasm << std::format("JPE\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xeb:
        disasm << "XCHG";
        break;
    case 0xec:
        disasm << std::format("CPE\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xed:
        disasm << "ERROR - This should not happen";
        break;
    case 0xee:
        disasm << std::format("XRI\t#${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0xef:
        disasm << "RST\t5";
        break;
    case 0xf0:
        disasm << "RP";
        break;
    case 0xf1:
        disasm << "POP\tPSW";
        break;
    case 0xf2:
        disasm << std::format("JP\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xf3:
        disasm << "DI";
        break;
    case 0xf4:
        disasm << std::format("CP\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xf5:
        disasm << "PUSH\tPSW";
        break;
    case 0xf6:
        disasm << std::format("ORI\t#${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0xf7:
        disasm << "RST\t6";
        break;
    case 0xf8:
        disasm << "RM";
        break;
    case 0xf9:
        disasm << "SPHL";
        break;
    case 0xfa:
        disasm << std::format("JM\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xfb:
        disasm << "EI";
        break;
    case 0xfc:
        disasm << std::format("CM\t#${:02x}{:02x}", code[2], code[1]);
        opbytes = 3;
        break;
    case 0xfd:
        disasm << "ERROR - This should not happen";
        break;
    case 0xfe:
        disasm << std::format("CPI\t#${:02x}", code[1]);
        opbytes = 2;
        break;
    case 0xff:
        disasm << "RST\t7";
        break;
    }

    // For debugging
    // std::cout << disasm.str() << std::endl;
    return disasm.str();
}

} // namespace i8080