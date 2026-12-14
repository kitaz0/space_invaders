#include "io.h"

#include "diagnostics.h"

#include <array>

namespace i8080 {

constexpr size_t numInputPorts = 4;
// there are actually only 5 output ports used, but starting from 0x2 ...
constexpr size_t numOutputPorts = 7;

namespace {
// Arcade peripherals are shared by the CPU and the active frontend.
struct ArcadeIoState {
    std::array<uint8_t, numInputPorts> inputs{};
    std::array<uint16_t, numOutputPorts> outputs{};
};

ArcadeIoState arcadeIo;
} // namespace

void clearInputPort(uint8_t inputNum, uint8_t value) {
    arcadeIo.inputs[inputNum] = arcadeIo.inputs[inputNum] & (~value);
}

void writeInputPort(uint8_t inputNum, uint8_t value) {
    arcadeIo.inputs[inputNum] = arcadeIo.inputs[inputNum] | value;
}

/* https://computerarcheology.com/Arcade/SpaceInvaders/Hardware.html
INPUT

Port 0
 bit 0 DIP4 (Seems to be self-test-request read at power up)
 bit 1 Always 1
 bit 2 Always 1
 bit 3 Always 1
 bit 4 Fire
 bit 5 Left
 bit 6 Right
 bit 7 ? tied to demux port 7 ?

Port 1
 bit 0 = CREDIT (1 if deposit)
 bit 1 = 2P start (1 if pressed)
 bit 2 = 1P start (1 if pressed)
 bit 3 = Always 1
 bit 4 = 1P shot (1 if pressed)
 bit 5 = 1P left (1 if pressed)
 bit 6 = 1P right (1 if pressed)
 bit 7 = Not connected

Port 2
 bit 0 = DIP3 00 = 3 ships  10 = 5 ships
 bit 1 = DIP5 01 = 4 ships  11 = 6 ships
 bit 2 = Tilt
 bit 3 = DIP6 0 = extra ship at 1500, 1 = extra ship at 1000
 bit 4 = P2 shot (1 if pressed)
 bit 5 = P2 left (1 if pressed)
 bit 6 = P2 right (1 if pressed)
 bit 7 = DIP7 Coin info displayed in demo screen 0=ON

Port 3
  bit 0-7 Shift register data
*/
uint8_t readInputPort(uint8_t inputNum) {
    if (inputNum == 0x3) {
        // write result to input port 0x3. Also take shift amount set in output port 0x2 into
        // account
        auto shiftReg = arcadeIo.outputs[0x4];
        auto shiftAmount = arcadeIo.outputs[0x2];
        arcadeIo.inputs[0x3] = static_cast<uint8_t>(((shiftReg << shiftAmount) & 0xff00) >> 8);
        return arcadeIo.inputs[0x3];
    }

    // Avoid formatting and queuing a console message on every emulated IN.
    return arcadeIo.inputs[inputNum];
}

/* https://computerarcheology.com/Arcade/SpaceInvaders/Hardware.html

OUTPUT

Port 2:
 bit 0,1,2 Shift amount

Port 3: (discrete sounds)
 bit 0=UFO (repeats)        SX0 0.raw
 bit 1=Shot                 SX1 1.raw
 bit 2=Flash (player die)   SX2 2.raw
 bit 3=Invader die          SX3 3.raw
 bit 4=Extended play        SX4
 bit 5= AMP enable          SX5
 bit 6= NC (not wired)
 bit 7= NC (not wired)

Port 4: (discrete sounds)
 bit 0-7 shift data (LSB on 1st write, MSB on 2nd)

Port 5:
 bit 0=Fleet movement 1     SX6 4.raw
 bit 1=Fleet movement 2     SX7 5.raw
 bit 2=Fleet movement 3     SX8 6.raw
 bit 3=Fleet movement 4     SX9 7.raw
 bit 4=UFO Hit              SX10 8.raw
 bit 5= NC (Cocktail mode control ... to flip screen)
 bit 6= NC (not wired)
 bit 7= NC (not wired)

Port 6:
 Watchdog ... read or write to reset
*/
void writeOutputPort(uint8_t outputNum, uint8_t accumulator) {

    switch (outputNum) {
    case 0x0:
        // nothing
        break;
    case 0x1:
        // nothing
        break;
    case 0x2:
        // shift amount
        arcadeIo.outputs[outputNum] = accumulator & 0x7;
        break;
    case 0x3:
        break;
    case 0x4: {
        // update the 16_bit shift register
        uint16_t& shiftReg = arcadeIo.outputs[0x4];
        shiftReg = shiftReg >> 8;
        shiftReg = shiftReg | (static_cast<uint16_t>(accumulator) << 8);
    } break;
    case 0x5:
        break;
    case 0x6:
        break;
    default:
        break;
    }
}

} // namespace i8080